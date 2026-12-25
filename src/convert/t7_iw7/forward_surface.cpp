#include <std_include.hpp>
#include "include.hpp"
#include "forward_surface.hpp"
#include "shader_eval.hpp"
#include "gpu_eval.hpp"

#include <shader-tool/shader.hpp>
#include <utils/string.hpp>

namespace zonetool::t7
{
	namespace converter::iw7::forward_surface
	{
		namespace
		{
			using alys::shader::shader_object;
			namespace detail = alys::shader::detail;

			constexpr std::uint32_t chunk_rdef = 'FEDR';
			constexpr std::uint32_t chunk_osgn = 'NGSO';
			constexpr std::uint32_t chunk_shex = 'XEHS';

			constexpr const char* override_names[] = { "debugColorOverride", "debugAlphaOverride", "debugNormalOverride",
				"debugSpecularOverride", "debugGlossOverride", "debugOcclusionOverride" };
			static_assert(std::size(override_names) == static_cast<std::size_t>(role::count));
			constexpr const char* role_names[] = { "albedo", "alpha", "normal", "specular", "gloss", "occlusion" };
			static_assert(std::size(role_names) == static_cast<std::size_t>(role::count));

			constexpr std::uint32_t role_count = static_cast<std::uint32_t>(role::count);

			std::uint32_t read_u32(const std::uint8_t* data, const std::size_t size, const std::size_t at)
			{
				if (at + 4 > size)
				{
					throw std::runtime_error("read past the end of the shader container");
				}
				std::uint32_t value;
				std::memcpy(&value, data + at, 4);
				return value;
			}

			std::optional<std::string> find_chunk(const std::uint8_t* data, const std::size_t size, const std::uint32_t fourcc)
			{
				const auto count = read_u32(data, size, 28);
				for (auto i = 0u; i < count; i++)
				{
					const auto offset = read_u32(data, size, 32 + i * 4);
					if (read_u32(data, size, offset) != fourcc)
					{
						continue;
					}
					const auto length = read_u32(data, size, offset + 4);
					if (static_cast<std::size_t>(offset) + 8 + length > size)
					{
						throw std::runtime_error("a shader chunk runs past its container");
					}
					return std::string(reinterpret_cast<const char*>(data) + offset, 8 + length);
				}
				return std::nullopt;
			}

			bool is_block_start(const std::uint32_t opcode)
			{
				return opcode == D3D10_SB_OPCODE_IF || opcode == D3D10_SB_OPCODE_LOOP || opcode == D3D10_SB_OPCODE_SWITCH;
			}

			bool is_block_end(const std::uint32_t opcode)
			{
				return opcode == D3D10_SB_OPCODE_ENDIF || opcode == D3D10_SB_OPCODE_ENDLOOP || opcode == D3D10_SB_OPCODE_ENDSWITCH;
			}

			bool is_declaration(const std::uint32_t opcode)
			{
				return opcode == D3D10_SB_OPCODE_CUSTOMDATA
					|| (opcode >= D3D10_SB_OPCODE_DCL_RESOURCE && opcode <= D3D10_SB_OPCODE_DCL_GLOBAL_FLAGS)
					|| (opcode >= D3D11_SB_OPCODE_DCL_STREAM && opcode <= D3D11_SB_OPCODE_DCL_RESOURCE_STRUCTURED)
					|| opcode == D3D11_SB_OPCODE_DCL_GS_INSTANCE_COUNT;
			}

			std::vector<std::uint32_t> components_of(const detail::operand_t& dest)
			{
				std::vector<std::uint32_t> out;
				if (dest.components.type != D3D10_SB_OPERAND_4_COMPONENT
					|| dest.components.selection_mode != D3D10_SB_OPERAND_4_COMPONENT_MASK_MODE)
				{
					return out;
				}
				const auto mask = dest.components.mask ? dest.components.mask : 0xFu;
				for (auto c = 0u; c < 4; c++)
				{
					if (mask & (1u << c))
					{
						out.push_back(c);
					}
				}
				return out;
			}

			std::optional<std::uint32_t> weight_register(const detail::operand_t& op, const std::uint32_t slot)
			{
				if (op.type != D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER || op.dimension != 2 || !op.extensions.empty()
					|| op.indices[0].representation != D3D10_SB_OPERAND_INDEX_IMMEDIATE32
					|| op.indices[1].representation != D3D10_SB_OPERAND_INDEX_IMMEDIATE32 || op.indices[0].value.uint32 != slot
					|| op.components.type != D3D10_SB_OPERAND_4_COMPONENT)
				{
					return std::nullopt;
				}
				constexpr auto w = static_cast<std::uint8_t>(D3D10_SB_4_COMPONENT_W);
				const auto& c = op.components;
				const auto all_w = c.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE ? c.names[0] == w
					: c.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SWIZZLE_MODE && c.names[0] == w && c.names[1] == w && c.names[2] == w && c.names[3] == w;
				if (!all_w)
				{
					return std::nullopt;
				}
				return op.indices[1].value.uint32;
			}

			detail::instruction_t mov(const detail::operand_t& dest, const detail::operand_t& source)
			{
				auto ins = detail::create_instruction(D3D10_SB_OPCODE_MOV);
				ins.operands.push_back(dest);
				ins.operands.push_back(source);
				return ins;
			}

			std::string swizzle_of(const std::vector<std::uint32_t>& components)
			{
				std::string out;
				for (const auto c : components)
				{
					out.push_back("xyzw"[c]);
				}
				return out;
			}

			std::optional<std::pair<std::uint32_t, std::uint32_t>> scalar_temp(const detail::operand_t& op)
			{
				if (op.type != D3D10_SB_OPERAND_TYPE_TEMP || op.dimension != 1 || !op.extensions.empty()
					|| op.components.type != D3D10_SB_OPERAND_4_COMPONENT)
				{
					return std::nullopt;
				}
				const auto& c = op.components;
				const auto replicated = c.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE
					|| (c.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SWIZZLE_MODE && c.names[0] == c.names[1]
						&& c.names[0] == c.names[2] && c.names[0] == c.names[3]);
				if (!replicated)
				{
					return std::nullopt;
				}
				return std::make_pair(op.indices[0].value.uint32, static_cast<std::uint32_t>(c.names[0]));
			}

			std::optional<float> literal_component(const detail::operand_t& op, const std::uint32_t component)
			{
				if (op.type != D3D10_SB_OPERAND_TYPE_IMMEDIATE32 || !op.extensions.empty())
				{
					return std::nullopt;
				}
				if (op.components.type == D3D10_SB_OPERAND_1_COMPONENT)
				{
					return op.immediate_values[0].float32;
				}
				if (op.components.type == D3D10_SB_OPERAND_4_COMPONENT && component < 4)
				{
					return op.immediate_values[component].float32;
				}
				return std::nullopt;
			}

			using scalar = std::pair<std::uint32_t, std::uint32_t>;

			bool writes(const detail::instruction_t& ins, const scalar& s)
			{
				if (ins.operands.empty())
				{
					return false;
				}
				const auto& dest = ins.operands[0];
				if (dest.type != D3D10_SB_OPERAND_TYPE_TEMP || dest.dimension != 1 || dest.indices[0].value.uint32 != s.first)
				{
					return false;
				}
				const auto comps = components_of(dest);
				return std::ranges::find(comps, s.second) != comps.end();
			}

			std::optional<scalar> one_minus_source(const std::vector<detail::instruction_t>& instructions, const std::size_t at,
				const scalar& s, std::size_t* where = nullptr)
			{
				for (auto i = at; i-- > 0;)
				{
					const auto& ins = instructions[i];
					if (!writes(ins, s))
					{
						continue;
					}
					if (ins.opcode.type != D3D10_SB_OPCODE_ADD || ins.operands.size() != 3 || components_of(ins.operands[0]).size() != 1)
					{
						return std::nullopt;
					}
					const auto negated = [](const detail::operand_t& op) -> std::optional<scalar>
					{
						if (op.type != D3D10_SB_OPERAND_TYPE_TEMP || op.extensions.size() != 1
							|| op.extensions[0].type != D3D10_SB_EXTENDED_OPERAND_MODIFIER
							|| op.extensions[0].modifier != D3D10_SB_OPERAND_MODIFIER_NEG)
						{
							return std::nullopt;
						}
						auto plain = op;
						plain.extensions.clear();
						return scalar_temp(plain);
					};
					const auto one = [&](const detail::operand_t& op)
					{
						const auto v = literal_component(op, s.second);
						return v && *v == 1.0f;
					};
					std::optional<scalar> x;
					if (one(ins.operands[2]))
					{
						x = negated(ins.operands[1]);
					}
					else if (one(ins.operands[1]))
					{
						x = negated(ins.operands[2]);
					}
					if (x && where)
					{
						*where = i;
					}
					return x;
				}
				return std::nullopt;
			}

			bool is_one_minus(const std::vector<detail::instruction_t>& instructions, const std::size_t at, const scalar& s)
			{
				return one_minus_source(instructions, at, s).has_value();
			}

			std::optional<float> constant_specular(const std::vector<detail::instruction_t>& instructions)
			{
				std::optional<float> found;
				auto count = 0;
				auto depth = 0;
				for (std::size_t i = 0; i < instructions.size(); i++)
				{
					const auto& ins = instructions[i];
					if (is_block_end(ins.opcode.type))
					{
						depth--;
					}
					if (depth == 0 && ins.opcode.type == D3D10_SB_OPCODE_MAD && ins.operands.size() == 4)
					{
						const auto& dest = ins.operands[0];
						const auto& decal = ins.operands[3];
						const auto weight = scalar_temp(ins.operands[1]);
						const auto mask = components_of(dest);
						const auto c = mask.size() == 3 ? literal_component(ins.operands[2], mask[0]) : std::nullopt;
						const auto rgb = ins.operands[2].components.type == D3D10_SB_OPERAND_4_COMPONENT && c
							&& *literal_component(ins.operands[2], mask[1]) == *c && *literal_component(ins.operands[2], mask[2]) == *c;
						if (dest.type == D3D10_SB_OPERAND_TYPE_TEMP
							&& weight && rgb && *c > 0.0f && *c < 1.0f && decal.type == D3D10_SB_OPERAND_TYPE_TEMP
							&& decal.extensions.empty() && is_one_minus(instructions, i, *weight))
						{
							found = *c;
							count++;
						}
					}
					if (is_block_start(ins.opcode.type))
					{
						depth++;
					}
				}
				return count == 1 ? found : std::nullopt;
			}

			std::optional<std::size_t> specular_tint_anchor(const std::vector<detail::instruction_t>& instructions, const std::uint32_t slot,
				const std::uint32_t reg)
			{
				const auto is_tint = [&](const detail::operand_t& op)
				{
					const auto& c = op.components;
					return op.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && op.dimension == 2 && op.extensions.empty()
						&& op.indices[0].representation == D3D10_SB_OPERAND_INDEX_IMMEDIATE32
						&& op.indices[1].representation == D3D10_SB_OPERAND_INDEX_IMMEDIATE32 && op.indices[0].value.uint32 == slot
						&& op.indices[1].value.uint32 == reg && c.type == D3D10_SB_OPERAND_4_COMPONENT
						&& c.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SWIZZLE_MODE && c.names[0] == 0 && c.names[1] == 1 && c.names[2] == 2;
				};
				std::optional<std::size_t> found;
				auto count = 0;
				auto depth = 0;
				for (std::size_t i = 0; i < instructions.size(); i++)
				{
					const auto& ins = instructions[i];
					if (is_block_end(ins.opcode.type))
					{
						depth--;
					}
					if (depth == 0 && ins.opcode.type == D3D10_SB_OPCODE_MUL && ins.operands.size() == 3
						&& !(ins.opcode.controls & (D3D10_SB_INSTRUCTION_SATURATE_MASK >> 11))
						&& ins.operands[0].type == D3D10_SB_OPERAND_TYPE_TEMP
						&& components_of(ins.operands[0]) == std::vector<std::uint32_t>{ 0, 1, 2 }
						&& (is_tint(ins.operands[1]) || is_tint(ins.operands[2])))
					{
						found = i;
						count++;
					}
					if (is_block_start(ins.opcode.type))
					{
						depth++;
					}
				}
				return count == 1 ? found : std::nullopt;
			}

			std::optional<std::size_t> find_scope_crush(const shader_eval::program& parsed, const std::vector<detail::instruction_t>& instructions,
				const std::size_t from, const detail::operand_t& color) // after the debug override
			{
				const auto* globals = parsed.find_cbuffer("$Globals");
				const auto* binding = parsed.find_binding("$Globals", 0);
				const auto crush = globals ? std::ranges::find(globals->variables, "scopeCrush", &shader_eval::cbuffer_variable::name)
					: std::vector<shader_eval::cbuffer_variable>::const_iterator{};
				if (!binding || !globals || crush == globals->variables.end() || color.type != D3D10_SB_OPERAND_TYPE_TEMP)
				{
					return {};
				}

				const auto is_crush = [&](const detail::operand_t& op)
				{
					return op.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && op.dimension == 2 && op.indices[0].value.uint32 == binding->bind_point
						&& op.indices[1].representation == D3D10_SB_OPERAND_INDEX_IMMEDIATE32 && op.indices[1].value.uint32 == crush->offset / 16;
				};
				auto reads_crush = false;
				for (auto i = from + 1; i < instructions.size(); i++)
				{
					const auto& ins = instructions[i];
					if (is_block_start(ins.opcode.type) || is_block_end(ins.opcode.type) || ins.operands.empty())
					{
						return {};
					}

					const auto reads = std::any_of(ins.operands.begin() + 1, ins.operands.end(), is_crush);
					const auto& to = ins.operands[0];
					if (reads_crush && !reads && to.type == D3D10_SB_OPERAND_TYPE_TEMP && to.indices[0].value.uint32 == color.indices[0].value.uint32
						&& components_of(to) == components_of(color))
					{
						return i;
					}
					reads_crush |= reads;
				}
				return {};
			}

			std::optional<std::pair<std::size_t, detail::operand_t>> gloss_power_anchor(const std::vector<detail::instruction_t>& instructions,
				const std::uint32_t scene_slot, const std::uint32_t* override_registers, const std::size_t override_count)
			{
				const auto from_override = [&](const std::size_t at, const scalar& g)
				{
					for (auto k = at; k-- > 0;)
					{
						if (!writes(instructions[k], g))
						{
							continue;
						}
						for (std::size_t o = 1; o < instructions[k].operands.size(); o++)
						{
							const auto& op = instructions[k].operands[o];
							if (op.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && op.dimension == 2
								&& op.indices[0].representation == D3D10_SB_OPERAND_INDEX_IMMEDIATE32
								&& op.indices[1].representation == D3D10_SB_OPERAND_INDEX_IMMEDIATE32 && op.indices[0].value.uint32 == scene_slot
								&& std::find(override_registers, override_registers + override_count, op.indices[1].value.uint32)
									!= override_registers + override_count)
							{
								return true;
							}
						}
						return false;
					}
					return false;
				};
				std::optional<std::pair<std::size_t, detail::operand_t>> found;
				auto count = 0;
				auto depth = 0;
				for (std::size_t i = 0; i + 1 < instructions.size(); i++)
				{
					const auto& ins = instructions[i];
					if (is_block_end(ins.opcode.type))
					{
						depth--;
					}
					if (depth == 0 && ins.opcode.type == D3D10_SB_OPCODE_MUL && ins.operands.size() == 3
						&& !(ins.opcode.controls & (D3D10_SB_INSTRUCTION_SATURATE_MASK >> 11))
						&& ins.operands[0].type == D3D10_SB_OPERAND_TYPE_TEMP && components_of(ins.operands[0]).size() == 1)
					{
						const scalar t{ ins.operands[0].indices[0].value.uint32, components_of(ins.operands[0])[0] };
						const auto seventeen = [&](const detail::operand_t& op)
						{
							const auto v = literal_component(op, t.second);
							return v && *v == 17.0f;
						};
						const auto g = seventeen(ins.operands[2]) ? &ins.operands[1] : seventeen(ins.operands[1]) ? &ins.operands[2] : nullptr;
						const auto& next = instructions[i + 1];
						const auto exp_reads = next.opcode.type == D3D10_SB_OPCODE_EXP && next.operands.size() == 2 && scalar_temp(next.operands[1])
							&& *scalar_temp(next.operands[1]) == t;
						if (g && scalar_temp(*g) && exp_reads && !from_override(i, *scalar_temp(*g)))
						{
							found = std::make_pair(i, *g);
							count++;
						}
					}
					if (is_block_start(ins.opcode.type))
					{
						depth++;
					}
				}
				return count == 1 ? found : std::nullopt;
			}

			std::optional<float> folded_specular(const std::vector<detail::instruction_t>& instructions)
			{
				const auto replicated = [](const detail::operand_t& op) -> std::optional<float>
				{
					const auto c = literal_component(op, 0);
					if (op.components.type != D3D10_SB_OPERAND_4_COMPONENT || !c || *literal_component(op, 1) != *c
						|| *literal_component(op, 2) != *c || *literal_component(op, 3) != 0.0f)
					{
						return std::nullopt;
					}
					return c;
				};
				std::optional<float> found;
				auto count = 0;
				auto depth = 0;
				for (std::size_t i = 0; i + 1 < instructions.size(); i++)
				{
					const auto& ins = instructions[i];
					if (is_block_end(ins.opcode.type))
					{
						depth--;
					}
					const auto& next = instructions[i + 1];
					if (depth == 0 && ins.opcode.type == D3D10_SB_OPCODE_MUL && ins.operands.size() == 3
						&& next.opcode.type == D3D10_SB_OPCODE_MAD && next.operands.size() == 4)
					{
						const auto& t = ins.operands[0];
						const auto one_minus = replicated(ins.operands[2]);
						const auto c = replicated(next.operands[2]);
						const auto& addend = next.operands[3];
						const auto sum = t.type == D3D10_SB_OPERAND_TYPE_TEMP && components_of(t) == std::vector<std::uint32_t>{ 0, 1, 2 }
							&& components_of(next.operands[0]) == std::vector<std::uint32_t>{ 0, 1, 2 } && addend.type == D3D10_SB_OPERAND_TYPE_TEMP
							&& addend.extensions.empty() && addend.indices[0].value.uint32 == t.indices[0].value.uint32;
						if (sum && one_minus && c && *c > 0.0f && *c < 1.0f && std::fabs(*one_minus + *c - 1.0f) < 1e-6f)
						{
							found = *c;
							count++;
						}
					}
					if (is_block_start(ins.opcode.type))
					{
						depth++;
					}
				}
				return count == 1 ? found : std::nullopt;
			}

			bool normalised_next(const std::vector<detail::instruction_t>& instructions, const std::size_t at, const detail::operand_t& dest)
			{
				if (at + 1 >= instructions.size())
				{
					return false;
				}
				const auto& ins = instructions[at + 1];
				if (ins.opcode.type != D3D10_SB_OPCODE_DP3 || ins.operands.size() != 3)
				{
					return false;
				}
				const auto comps = components_of(dest);
				const auto same = [&](const detail::operand_t& op)
				{
					if (op.type != D3D10_SB_OPERAND_TYPE_TEMP || op.dimension != 1 || !op.extensions.empty()
						|| op.indices[0].value.uint32 != dest.indices[0].value.uint32 || op.components.type != D3D10_SB_OPERAND_4_COMPONENT
						|| op.components.selection_mode != D3D10_SB_OPERAND_4_COMPONENT_SWIZZLE_MODE)
					{
						return false;
					}
					for (auto k = 0u; k < 3; k++)
					{
						if (op.components.names[k] != comps[k])
						{
							return false;
						}
					}
					return true;
				};
				return comps.size() == 3 && same(ins.operands[1]) && same(ins.operands[2]);
			}

			struct decal_blend
			{
				bool found = false;
				std::size_t index = 0;
				detail::operand_t dest{};
				detail::operand_t value{};
			};

			struct decal_blends
			{
				decal_blend albedo, alpha, normal, gloss;
			};

			std::optional<decal_blends> blends_of(const std::vector<detail::instruction_t>& instructions, const std::vector<int>& depth_of,
				const scalar& w, const scalar& c, const std::size_t w_at, std::uint32_t& count)
			{
				decal_blends out{};
				count = 0;
				for (auto i = w_at + 1; i < instructions.size() && !writes(instructions[i], w); i++)
				{
					const auto& ins = instructions[i];
					if (depth_of[i] != 0 || ins.opcode.type != D3D10_SB_OPCODE_MAD || ins.operands.size() != 4)
					{
						continue;
					}
					auto m = 0u;
					for (auto k = 1u; k <= 2; k++)
					{
						if (scalar_temp(ins.operands[k]) == w)
						{
							m = m ? 3u : k;
						}
					}
					if (!m)
					{
						continue;
					}
					const auto& dest = ins.operands[0];
					const auto comps = components_of(dest);
					if (m == 3 || dest.type != D3D10_SB_OPERAND_TYPE_TEMP || dest.dimension != 1 || !dest.extensions.empty())
					{
						return std::nullopt;
					}
					count++;
					const auto& value = ins.operands[3 - m];
					decal_blend* blend = nullptr;
					if (comps.size() == 1)
					{
						blend = scalar_temp(ins.operands[3]) == c ? &out.alpha : &out.gloss;
					}
					else if (comps.size() == 3)
					{
						if (value.type == D3D10_SB_OPERAND_TYPE_IMMEDIATE32)
						{
							continue;
						}
						blend = normalised_next(instructions, i, dest) ? &out.normal : &out.albedo;
					}
					else
					{
						return std::nullopt;
					}
					if (blend->found)
					{
						return std::nullopt;
					}
					*blend = { true, i, dest, value };
				}
				if (!out.alpha.found)
				{
					return std::nullopt;
				}
				return out;
			}

			std::optional<decal_blends> find_decal_blends(const std::vector<detail::instruction_t>& instructions)
			{
				struct candidate
				{
					scalar w;
					scalar c;
					std::size_t w_at;
				};
				std::vector<candidate> alpha_blends;
				std::vector<int> depth_of(instructions.size());
				auto depth = 0;
				for (std::size_t i = 0; i < instructions.size(); i++)
				{
					const auto& ins = instructions[i];
					if (is_block_end(ins.opcode.type))
					{
						depth--;
					}
					depth_of[i] = depth;
					if (depth == 0 && ins.opcode.type == D3D10_SB_OPCODE_MAD && ins.operands.size() == 4
						&& ins.operands[0].type == D3D10_SB_OPERAND_TYPE_TEMP && components_of(ins.operands[0]).size() == 1)
					{
						if (const auto addend = scalar_temp(ins.operands[3]))
						{
							for (auto m = 1u; m <= 2; m++)
							{
								const auto w = scalar_temp(ins.operands[m]);
								std::size_t w_at = 0;
								const auto c = w ? one_minus_source(instructions, i, *w, &w_at) : std::nullopt;
								if (c && *c == *addend)
								{
									alpha_blends.push_back({ *w, *c, w_at });
								}
							}
						}
					}
					if (is_block_start(ins.opcode.type))
					{
						depth++;
					}
				}

				std::optional<decal_blends> found;
				auto matches = 0;
				for (const auto& a : alpha_blends)
				{
					std::uint32_t count = 0;
					const auto blends = depth_of[a.w_at] == 0 ? blends_of(instructions, depth_of, a.w, a.c, a.w_at, count) : std::nullopt;
					if (blends && count >= 2)
					{
						found = blends;
						matches++;
					}
				}
				return matches == 1 ? found : std::nullopt;
			}

			struct opened_program
			{
				shader_object obj;
				std::string rdef;
			};

			opened_program open(const std::uint8_t* data, const std::size_t size) // the writer must give back the program it read before anything is changed
			{
				const std::string original(reinterpret_cast<const char*>(data), size);
				opened_program out{ shader_object::parse(original), {} };
				const auto rdef = find_chunk(data, size, chunk_rdef);
				const auto shex = find_chunk(data, size, chunk_shex);
				if (!rdef || !shex)
				{
					throw std::runtime_error("the program has no RDEF or SHEX chunk");
				}
				out.rdef = *rdef;
				auto copy = out.obj;
				copy.get_unknown_chunks()[chunk_rdef] = out.rdef;
				const auto again = copy.serialize();
				const auto again_shex = find_chunk(reinterpret_cast<const std::uint8_t*>(again.data()), again.size(), chunk_shex);
				if (!again_shex || *again_shex != *shex)
				{
					throw std::runtime_error("the shader writer does not reproduce the program");
				}
				return out;
			}

			std::string close(opened_program& program)
			{
				program.obj.get_unknown_chunks()[chunk_rdef] = program.rdef;
				auto bytes = program.obj.serialize();
				const auto* p = reinterpret_cast<const std::uint8_t*>(bytes.data());
				std::array<std::uint32_t, 4> stored;
				std::memcpy(stored.data(), p + 4, 16);
				if (gpu_eval::container_checksum(p, bytes.size()) != stored)
				{
					throw std::runtime_error("the cut program's container checksum does not verify");
				}
				return bytes;
			}

			struct label
			{
				bool found = false;
				std::size_t index = 0;
				detail::operand_t dest{};
			};

			struct source
			{
				enum class kind
				{
					none,
					label,
					decal_blend,
					literal,
					branched, // written in both branches of the camo switch
				};

				kind how = kind::none;
				std::size_t index = 0;
				detail::operand_t dest{};
				detail::operand_t value{};
				float literal[4]{};
			};

			struct emission_source
			{
				std::size_t index;
				detail::operand_t color;
				detail::operand_t relative;
			};

			std::optional<emission_source> find_emission(const shader_eval::program& parsed, const std::vector<detail::instruction_t>& instructions) // movc color, relativeHDR, color * brightness, color
			{
				const auto* globals = parsed.find_cbuffer("$Globals");
				const auto* binding = parsed.find_binding("$Globals", 0);
				if (!globals || !binding)
				{
					return {};
				}
				const auto variable = std::ranges::find(globals->variables, "relativeHDR", &shader_eval::cbuffer_variable::name);
				if (variable == globals->variables.end())
				{
					return {};
				}

				const auto row = variable->offset / 16;
				const auto component = variable->offset % 16 / 4;
				std::vector<int> depth_of(instructions.size());
				std::optional<std::size_t> at;
				auto depth = 0;
				for (std::size_t i = 0; i < instructions.size(); i++)
				{
					const auto& ins = instructions[i];
					depth -= is_block_end(ins.opcode.type) ? 1 : 0;
					depth_of[i] = depth;
					depth += is_block_start(ins.opcode.type) ? 1 : 0;
					if (ins.opcode.type != D3D10_SB_OPCODE_MOVC)
					{
						continue;
					}
					const auto& flag = ins.operands[1];
					if (flag.type != D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER || flag.dimension != 2 || flag.indices[0].value.uint32 != binding->bind_point
						|| flag.indices[1].value.uint32 != row || static_cast<std::uint32_t>(flag.components.names[0]) != component)
					{
						continue;
					}
					if (at || depth_of[i] != 0)
					{
						return {};
					}
					at = i;
				}
				if (!at)
				{
					return {};
				}

				const auto& color = instructions[*at].operands[3];
				const auto components = components_of(instructions[*at].operands[0]);
				if (color.type != D3D10_SB_OPERAND_TYPE_TEMP || !color.extensions.empty() || components.size() < 3)
				{
					return {};
				}
				std::vector<std::uint32_t> from;
				for (auto c = 0u; c < 3; c++)
				{
					from.push_back(static_cast<std::uint32_t>(color.components.names[components[c]]));
				}

				const auto temp = color.indices[0].value.uint32;
				for (auto i = *at; i-- > 0;)
				{
					const auto written = std::ranges::count_if(from, [&](const std::uint32_t c) { return writes(instructions[i], { temp, c }); });
					if (written == 0)
					{
						continue;
					}
					if (written != 3 || depth_of[i] != 0)
					{
						return {};
					}
					return emission_source{ i, detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, swizzle_of(from), { temp }), instructions[*at].operands[1] };
				}
				return {};
			}

			std::optional<std::size_t> find_final_alpha(const std::vector<detail::instruction_t>& instructions) // no value: ready after the light loops
			{
				std::optional<scalar> alpha;
				for (const auto& ins : instructions)
				{
					if (is_declaration(ins.opcode.type) || ins.operands.empty() || ins.operands[0].type != D3D10_SB_OPERAND_TYPE_OUTPUT
						|| ins.operands[0].indices[0].value.uint32 != 0 || !(ins.operands[0].components.mask & 8))
					{
						continue;
					}
					const auto& value = ins.operands.back(); // mov, or movc of the program that sorts its fragments
					if (alpha || (ins.opcode.type != D3D10_SB_OPCODE_MOV && ins.opcode.type != D3D10_SB_OPCODE_MOVC)
						|| value.type != D3D10_SB_OPERAND_TYPE_TEMP || !value.extensions.empty())
					{
						return {};
					}
					alpha = scalar{ value.indices[0].value.uint32, static_cast<std::uint32_t>(value.components.names[3]) };
				}

				std::optional<std::size_t> last;
				auto depth = 0;
				auto top_level = false;
				auto loops = false;
				auto after_loop = false;
				for (std::size_t i = 0; alpha && i < instructions.size(); i++)
				{
					const auto& ins = instructions[i];
					depth -= is_block_end(ins.opcode.type) ? 1 : 0;
					if (!is_declaration(ins.opcode.type) && writes(ins, *alpha))
					{
						last = i;
						top_level = depth == 0 && components_of(ins.operands[0]).size() == 1;
						after_loop = loops;
					}
					depth += is_block_start(ins.opcode.type) ? 1 : 0;
					loops |= ins.opcode.type == D3D10_SB_OPCODE_LOOP;
				}
				return top_level && !after_loop ? last : std::nullopt;
			}

			bool writes_only_final_alpha(const detail::instruction_t& ins)
			{
				return !is_declaration(ins.opcode.type) && !ins.operands.empty() && ins.operands[0].type == D3D10_SB_OPERAND_TYPE_OUTPUT
					&& ins.operands[0].indices[0].value.uint32 == 0 && ins.operands[0].components.mask == 8;
			}

			std::optional<std::size_t> find_branched_final_alpha(const std::vector<detail::instruction_t>& instructions)
			{
				std::optional<std::size_t> last;
				for (std::size_t i = 0; i < instructions.size(); i++)
				{
					if (writes_only_final_alpha(instructions[i]))
					{
						last = i;
					}
				}

				return last;
			}

			struct camo_alpha // mask * (surface + glow), mask * surface * input, or mask * surface
			{
				scalar mask;
				std::size_t surface;
				std::optional<detail::operand_t> hdr_scale;
				std::optional<detail::operand_t> input;
			};

			std::uint32_t component_of(const detail::operand_t& value, const std::uint32_t written)
			{
				const auto single = value.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE;
				return static_cast<std::uint32_t>(value.components.names[single ? 0 : written]);
			}

			std::optional<scalar> scalar_of(const detail::operand_t& value, const std::uint32_t written)
			{
				if (value.type != D3D10_SB_OPERAND_TYPE_TEMP || !value.extensions.empty())
				{
					return {};
				}
				return scalar{ value.indices[0].value.uint32, component_of(value, written) };
			}

			std::vector<std::size_t> find_writers(const std::vector<detail::instruction_t>& instructions, const std::size_t end, const std::optional<scalar>& value)
			{
				std::vector<std::size_t> writers;
				for (std::size_t i = 0; value && i < end; i++)
				{
					if (!is_declaration(instructions[i].opcode.type) && writes(instructions[i], *value))
					{
						writers.push_back(i);
					}
				}
				return writers;
			}

			std::optional<detail::operand_t> find_hdr_scale(const shader_eval::program& parsed)
			{
				const auto* globals = parsed.find_cbuffer("$Globals");
				const auto* binding = parsed.find_binding("$Globals", 0);
				if (!globals || !binding)
				{
					return {};
				}
				const auto variable = std::ranges::find(globals->variables, "hdrScale", &shader_eval::cbuffer_variable::name);
				if (variable == globals->variables.end())
				{
					return {};
				}
				return detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, std::string(4, "xyzw"[variable->offset % 16 / 4]),
					{ binding->bind_point, variable->offset / 16 });
			}

			std::optional<camo_alpha> find_camo_alpha(const shader_eval::program& parsed, const std::vector<detail::instruction_t>& instructions)
			{
				const auto end = find_branched_final_alpha(instructions);
				if (!end || instructions[*end].opcode.type != D3D10_SB_OPCODE_MUL)
				{
					return {};
				}

				const auto mask = scalar_of(instructions[*end].operands[1], 3);
				std::vector<std::uint32_t> mask_writers;
				for (const auto i : find_writers(instructions, *end, mask))
				{
					if (const auto type = static_cast<std::uint32_t>(instructions[i].opcode.type); type != D3D11_SB_OPCODE_LD_STRUCTURED)
					{
						mask_writers.push_back(type);
					}
				}
				const auto sums = find_writers(instructions, *end, scalar_of(instructions[*end].operands[2], 3));
				if (mask_writers != std::vector<std::uint32_t>{ D3D10_SB_OPCODE_DP3, D3D10_SB_OPCODE_MOV } || sums.empty())
				{
					return {};
				}

				const auto& sum = instructions[sums.back()];
				const auto written = components_of(sum.operands[0]);
				if (written.size() != 1)
				{
					return {};
				}

				camo_alpha result{ *mask };
				auto surface = scalar_of(sum.operands[1], written[0]);
				if (sum.opcode.type == D3D10_SB_OPCODE_ADD)
				{
					surface = scalar_of(sum.operands[2], written[0]);
					result.hdr_scale = find_hdr_scale(parsed);
					const auto glows = find_writers(instructions, sums.back(), scalar_of(sum.operands[1], written[0]));
					if (!result.hdr_scale || glows.empty() || instructions[glows.back()].opcode.type != D3D10_SB_OPCODE_DP3)
					{
						return {};
					}
				}
				else if (sum.opcode.type == D3D10_SB_OPCODE_MUL && sum.operands[2].type == D3D10_SB_OPERAND_TYPE_INPUT)
				{
					result.input = detail::create_operand(D3D10_SB_OPERAND_TYPE_INPUT, std::string(4, "xyzw"[component_of(sum.operands[2], written[0])]),
						{ sum.operands[2].indices[0].value.uint32 });
				}
				else if (sum.opcode.type == D3D10_SB_OPCODE_MAD && sum.operands[1].type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER) // the debug override is its last writer
				{
					result.surface = sums.back();
					return result;
				}
				else
				{
					return {};
				}

				const auto writers = find_writers(instructions, sums.back(), surface);
				if (writers.empty() || components_of(instructions[writers.back()].operands[0]).size() != 1)
				{
					return {};
				}
				result.surface = writers.back();
				return result;
			}

			struct specular_boost // brightness = lerp(1, sparkle, mask * facing), scales the reflected light at the end
			{
				std::size_t first;
				std::size_t last;
				std::size_t view; // mul view, 1 / length, input
			};

			bool reads_constant(const detail::instruction_t& ins, const std::uint32_t slot, const std::uint32_t row)
			{
				return std::ranges::any_of(ins.operands, [&](const detail::operand_t& value)
				{
					return value.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && value.dimension == 2 && value.indices[0].value.uint32 == slot
						&& value.indices[1].value.uint32 == row;
				});
			}

			std::optional<specular_boost> find_specular_boost(const shader_eval::program& parsed, const std::vector<detail::instruction_t>& instructions)
			{
				const auto* globals = parsed.find_cbuffer("$Globals");
				const auto* binding = parsed.find_binding("$Globals", 0);
				if (!globals || !binding)
				{
					return {};
				}
				const auto boost = std::ranges::find(globals->variables, "specularBoost", &shader_eval::cbuffer_variable::name);
				const auto scale = std::ranges::find(globals->variables, "twinkleScale", &shader_eval::cbuffer_variable::name);
				if (boost == globals->variables.end() || scale == globals->variables.end())
				{
					return {};
				}

				const auto reads = [&](const shader_eval::cbuffer_variable& variable)
				{
					return std::ranges::find_if(instructions, [&](const detail::instruction_t& ins)
					{
						return !is_declaration(ins.opcode.type) && reads_constant(ins, binding->bind_point, variable.offset / 16);
					});
				};
				const auto first = reads(*scale);
				const auto last = std::find_if(first, instructions.end(), [](const detail::instruction_t& ins)
				{
					return ins.opcode.type == D3D10_SB_OPCODE_MAD && components_of(ins.operands[0]).size() == 1 && ins.operands[1].type == D3D10_SB_OPERAND_TYPE_TEMP
						&& ins.operands[2].type == D3D10_SB_OPERAND_TYPE_TEMP && ins.operands[3].type == D3D10_SB_OPERAND_TYPE_IMMEDIATE32
						&& ins.operands.at(0).indices[0].value.uint32 == ins.operands[2].indices[0].value.uint32;
				});
				const auto facing = std::find_if(first, last, [](const detail::instruction_t& ins) { return ins.opcode.type == D3D10_SB_OPCODE_DP3; });
				if (last == instructions.end() || facing == last)
				{
					return {};
				}

				const auto begin = static_cast<std::size_t>(first - instructions.begin());
				const auto writers = find_writers(instructions, begin, scalar_of(facing->operands[2], 0));
				if (writers.empty() || instructions[writers.back()].opcode.type != D3D10_SB_OPCODE_MUL
					|| instructions[writers.back()].operands[2].type != D3D10_SB_OPERAND_TYPE_INPUT)
				{
					return {};
				}
				return specular_boost{ begin, static_cast<std::size_t>(last - instructions.begin()), writers.back() };
			}

			struct block
			{
				std::size_t first;
				std::size_t last;
				std::size_t otherwise; // else, or last

				bool holds(const std::size_t i) const
				{
					return i >= first && i <= last && (i <= otherwise || i == last);
				}
			};

			std::vector<block> find_decal_loops(const shader_eval::program& parsed, const std::vector<detail::instruction_t>& instructions) // bullet decals of the tile
			{
				const auto* binding = parsed.find_binding("visibleDecals", 2);
				if (!binding)
				{
					return {};
				}

				std::vector<block> result;
				std::size_t first = 0;
				std::size_t otherwise = 0;
				auto depth = 0;
				auto reads = false;
				for (std::size_t i = 0; i < instructions.size(); i++)
				{
					const auto& ins = instructions[i];
					if (is_declaration(ins.opcode.type))
					{
						continue;
					}
					if (is_block_start(ins.opcode.type) && depth++ == 0)
					{
						first = i;
						otherwise = 0;
						reads = false;
					}
					if (ins.opcode.type == D3D10_SB_OPCODE_ELSE && depth == 1)
					{
						otherwise = i;
					}
					reads |= std::ranges::any_of(ins.operands, [&](const detail::operand_t& operand)
					{
						return operand.type == D3D10_SB_OPERAND_TYPE_RESOURCE && operand.indices[0].value.uint32 == binding->bind_point;
					});
					if (is_block_end(ins.opcode.type) && --depth == 0 && reads)
					{
						result.push_back({ first, i, otherwise ? otherwise : i });
					}
				}
				return result;
			}

			surface_program make(const std::uint8_t* data, const std::size_t size, const bool with_emission)
			{
				surface_program result{};
				if (size < 32 || std::memcmp(data, "DXBC", 4) != 0)
				{
					throw std::runtime_error("not a DXBC container");
				}

				const auto parsed = shader_eval::program::parse(data, size);
				const auto* scene = parsed->find_cbuffer("PerSceneConsts");
				std::optional<std::uint32_t> slot;
				for (const auto& b : parsed->bindings())
				{
					if (b.input_type == 0 && b.name == "PerSceneConsts")
					{
						slot = b.bind_point;
					}
				}
				if (!scene || !slot)
				{
					throw std::runtime_error("the permutation has no PerSceneConsts buffer");
				}
				std::uint32_t override_register[role_count];
				for (auto r = 0u; r < role_count; r++)
				{
					const shader_eval::cbuffer_variable* found = nullptr;
					for (const auto& v : scene->variables)
					{
						if (v.name == override_names[r])
						{
							found = &v;
						}
					}
					if (!found || found->offset % 16 != 0)
					{
						throw std::runtime_error(utils::string::va("PerSceneConsts has no %s", override_names[r]));
					}
					override_register[r] = found->offset / 16;
				}

				auto opened = open(data, size);
				auto& obj = opened.obj;

				constexpr auto occlusion = static_cast<std::uint32_t>(role::occlusion);
				label labels[role_count]{};
				auto conditional_occlusion = false;
				auto& instructions = obj.get_instructions();
				std::optional<std::size_t> temps_at, output_at, code_at;
				std::uint32_t declared_targets = 0;
				std::vector<std::uint32_t> blocks;
				for (std::size_t i = 0; i < instructions.size(); i++)
				{
					const auto& ins = instructions[i];
					const auto type = ins.opcode.type;
					if (is_block_end(type))
					{
						blocks.pop_back();
					}
					if (type == D3D10_SB_OPCODE_DCL_TEMPS)
					{
						temps_at = i;
					}
					if (type == D3D10_SB_OPCODE_DCL_OUTPUT || type == D3D10_SB_OPCODE_DCL_OUTPUT_SIV || type == D3D10_SB_OPCODE_DCL_OUTPUT_SGV)
					{
						const auto& o = ins.operands[0];
						const auto target = o.indices[0].value.uint32;
						if (type != D3D10_SB_OPCODE_DCL_OUTPUT || o.type != D3D10_SB_OPERAND_TYPE_OUTPUT || target > 2 || (declared_targets & (1u << target)))
						{
							throw std::runtime_error("the permutation writes more than render targets 0-2");
						}
						declared_targets |= 1u << target;
						output_at = output_at ? output_at : i;
					}
					if (!code_at && !is_declaration(type))
					{
						code_at = i;
					}
					if (type == D3D10_SB_OPCODE_MAD && ins.operands.size() == 4)
					{
						if (const auto reg = weight_register(ins.operands[1], *slot))
						{
							for (auto r = 0u; r < role_count; r++)
							{
								if (override_register[r] != *reg)
								{
									continue;
								}
								const auto in_ifs = std::ranges::all_of(blocks, [](const std::uint32_t b) { return b == D3D10_SB_OPCODE_IF; });
								if (!blocks.empty() && (r != occlusion || !in_ifs))
								{
									throw std::runtime_error(utils::string::va("the %s blend sits inside control flow", override_names[r]));
								}
								if (labels[r].found)
								{
									throw std::runtime_error(utils::string::va("%s blends two values", override_names[r]));
								}
								labels[r] = { true, i, ins.operands[0] };
								conditional_occlusion |= !blocks.empty();
							}
						}
					}
					if (is_block_start(type))
					{
						blocks.push_back(type);
					}
				}
				result.conditional_occlusion = conditional_occlusion;

				constexpr auto specular = static_cast<std::uint32_t>(role::specular);
				source sources[role_count]{};
				const auto set_literal = [&](const std::uint32_t r, const float x, const float y, const float z, const float w)
				{
					sources[r].how = source::kind::literal;
					sources[r].literal[0] = x;
					sources[r].literal[1] = y;
					sources[r].literal[2] = z;
					sources[r].literal[3] = w;
					result.literal |= 1u << r;
				};
				for (auto r = 0u; r < role_count; r++)
				{
					if (labels[r].found)
					{
						sources[r] = { source::kind::label, labels[r].index, labels[r].dest };
						result.labelled |= 1u << r;
					}
				}
				if (!labels[specular].found)
				{
					result.constant_specular = constant_specular(instructions);
					if (!result.constant_specular)
					{
						result.constant_specular = folded_specular(instructions);
					}
					if (result.constant_specular)
					{
						const auto c = *result.constant_specular;
						set_literal(specular, c, c, c, 0.0f);
					}
				}

				if (std::ranges::any_of(sources, [](const source& s) { return s.how == source::kind::none; }))
				{
					if (const auto blends = find_decal_blends(instructions))
					{
						const std::pair<role, const decal_blend*> blended[] = { { role::albedo, &blends->albedo },
							{ role::alpha, &blends->alpha }, { role::normal, &blends->normal }, { role::gloss, &blends->gloss } };
						for (const auto& [r, b] : blended)
						{
							const auto index = static_cast<std::uint32_t>(r);
							if (sources[index].how == source::kind::none && b->found)
							{
								sources[index] = { source::kind::decal_blend, b->index, b->dest, b->value };
								result.from_decal_blend |= 1u << index;
							}
						}

						constexpr auto albedo = static_cast<std::uint32_t>(role::albedo);
						if (sources[albedo].how == source::kind::none && !blends->albedo.found)
						{
							set_literal(albedo, 0.0f, 0.0f, 0.0f, 0.0f);
						}

						if (sources[occlusion].how == source::kind::none && result.labelled == 0)
						{
							set_literal(occlusion, 1.0f, 1.0f, 1.0f, 1.0f);
						}
					}
				}

				constexpr auto gloss = static_cast<std::uint32_t>(role::gloss);
				if (sources[specular].how == source::kind::none)
				{
					const auto* globals = parsed->find_cbuffer("$Globals");
					std::optional<std::uint32_t> globals_slot;
					for (const auto& b : parsed->bindings())
					{
						if (b.input_type == 0 && b.name == "$Globals")
						{
							globals_slot = b.bind_point;
						}
					}
					const shader_eval::cbuffer_variable* tint = nullptr;
					for (const auto& v : globals ? globals->variables : std::vector<shader_eval::cbuffer_variable>{})
					{
						if (v.name == "specColorTint")
						{
							tint = &v;
						}
					}
					if (globals_slot && tint && tint->offset % 16 == 0)
					{
						if (const auto at = specular_tint_anchor(instructions, *globals_slot, tint->offset / 16))
						{
							sources[specular] = { source::kind::label, *at, instructions[*at].operands[0] };
							result.anchored |= 1u << specular;
						}
					}
				}
				if (sources[gloss].how == source::kind::none)
				{
					if (const auto at = gloss_power_anchor(instructions, *slot, override_register, role_count))
					{
						sources[gloss] = { source::kind::decal_blend, at->first, instructions[at->first].operands[0], at->second };
						result.anchored |= 1u << gloss;
					}
				}

				const auto emission = with_emission ? find_emission(*parsed, instructions) : std::nullopt;
				if (emission && !result.labelled && !result.from_decal_blend && !result.anchored)
				{
					for (const auto r : { role::albedo, role::alpha, role::specular, role::gloss })
					{
						set_literal(static_cast<std::uint32_t>(r), 0.0f, 0.0f, 0.0f, 0.0f);
					}
					set_literal(static_cast<std::uint32_t>(role::normal), 0.0f, 0.0f, 1.0f, 0.0f);
					set_literal(occlusion, 1.0f, 1.0f, 1.0f, 1.0f);
					result.only_emission = true;
				}
				if (const auto at = emission ? find_final_alpha(instructions) : std::nullopt)
				{
					sources[static_cast<std::uint32_t>(role::alpha)] = { source::kind::label, *at, instructions[*at].operands[0] };
					result.final_alpha = true;
				}
				if (const auto at = with_emission && labels[specular].found ? find_scope_crush(*parsed, instructions, labels[specular].index, labels[specular].dest) : std::nullopt)
				{
					sources[specular] = { source::kind::label, *at, instructions[*at].operands[0] };
				}
				constexpr auto alpha = static_cast<std::uint32_t>(role::alpha);
				const auto camo = !result.final_alpha ? find_camo_alpha(*parsed, instructions) : std::nullopt;
				if (camo)
				{
					sources[alpha] = { source::kind::label, camo->surface, instructions[camo->surface].operands[0] };
					result.final_alpha = true;
				}
				if (const auto at = emission && sources[alpha].how == source::kind::none ? find_branched_final_alpha(instructions) : std::nullopt)
				{
					sources[alpha] = { source::kind::branched, *at, instructions[*at].operands[0] };
					result.final_alpha = true;
				}
				const auto boost = find_specular_boost(*parsed, instructions);
				const auto decals = emission ? find_decal_loops(*parsed, instructions) : std::vector<block>();
				result.emission = emission.has_value();
				const auto target_count = emission ? 4u : 3u;

				std::string missing;
				std::size_t last = emission ? emission->index : 0;
				for (auto r = 0u; r < role_count; r++)
				{
					const auto& s = sources[r];
					if (s.how == source::kind::label || s.how == source::kind::decal_blend || s.how == source::kind::branched)
					{
						const auto want = r == static_cast<std::uint32_t>(role::alpha) || r == static_cast<std::uint32_t>(role::gloss)
							|| r == occlusion ? 1u : 3u;
						if (components_of(s.dest).size() != want || s.dest.dimension != 1 || !s.dest.extensions.empty())
						{
							throw std::runtime_error(utils::string::va("the %s blend writes %zu components", role_names[r],
								components_of(s.dest).size()));
						}
						last = std::max(last, s.index);
					}
					else if (s.how == source::kind::none)
					{
						missing += missing.empty() ? role_names[r] : std::string(", ") + role_names[r];
					}
				}
				if (!missing.empty())
				{
					result.reason = "the debug-override permutation gives no " + missing + " (no debug-override blend, no forward decal blend)";
					return result;
				}
				if (!temps_at || !output_at)
				{
					throw std::runtime_error("the permutation declares no temps or no render target");
				}
				for (std::size_t i = 0; i <= last; i++)
				{
					if (instructions[i].opcode.type == D3D10_SB_OPCODE_RET || instructions[i].opcode.type == D3D10_SB_OPCODE_RETC)
					{
						throw std::runtime_error("the permutation returns before its last surface value");
					}
				}

				const auto first_temp = instructions[*temps_at].operands[0].custom.u.value;
				if (!(declared_targets & 1u) || !code_at)
				{
					throw std::runtime_error("the permutation declares no render target 0 or has no code");
				}
				std::vector<detail::instruction_t> out;
				std::vector<D3D10_SB_OPCODE_TYPE> open_blocks;
				const auto keep_emission = [&](const std::size_t i)
				{
					if (emission && emission->index == i)
					{
						out.push_back(mov(detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, 0x7u, { first_temp + role_count }), emission->color));
					}
				};
				for (std::size_t i = 0; i <= last; i++)
				{
					if (i > 0)
					{
						keep_emission(i - 1);
					}
					if (std::ranges::any_of(decals, [&](const block& loop) { return loop.holds(i); }))
					{
						continue;
					}
					auto ins = instructions[i];
					if (ins.opcode.type == D3D10_SB_OPCODE_IF)
					{
						open_blocks.push_back(D3D10_SB_OPCODE_ENDIF);
					}
					else if (ins.opcode.type == D3D10_SB_OPCODE_LOOP)
					{
						open_blocks.push_back(D3D10_SB_OPCODE_ENDLOOP);
					}
					else if (ins.opcode.type == D3D10_SB_OPCODE_SWITCH)
					{
						open_blocks.push_back(D3D10_SB_OPCODE_ENDSWITCH);
					}
					else if (is_block_end(ins.opcode.type) && !open_blocks.empty())
					{
						open_blocks.pop_back();
					}
					if (i == *temps_at)
					{
						ins.operands[0].custom.u.value = first_temp + role_count + (emission ? 1 : 0) + (camo ? 1 : 0);
					}
					if (i == *code_at && conditional_occlusion)
					{
						auto to = labels[occlusion].dest;
						to.type = D3D10_SB_OPERAND_TYPE_TEMP;
						to.indices[0].value.uint32 = first_temp + occlusion;
						out.push_back(mov(to, detail::create_literal_operand(1.0f, 1.0f, 1.0f, 1.0f)));
					}
					for (auto r = 0u; r < role_count; r++)
					{
						const auto& s = sources[r];
						if (s.how == source::kind::decal_blend && s.index == i)
						{
							auto to = s.dest;
							to.indices[0].value.uint32 = first_temp + r;
							out.push_back(mov(to, s.value));
						}
					}
					auto labelled_role = role_count;
					for (auto r = 0u; r < role_count; r++)
					{
						if (sources[r].how == source::kind::label && sources[r].index == i)
						{
							labelled_role = r;
						}
					}
					if (sources[alpha].how == source::kind::branched && writes_only_final_alpha(ins))
					{
						labelled_role = alpha;
					}
					if (labelled_role == role_count)
					{
						out.push_back(std::move(ins));
						if (i == *output_at)
						{
							for (auto target = 1u; target < target_count; target++)
							{
								if (!(declared_targets & (1u << target)))
								{
									out.push_back(instructions[i]);
									out.back().operands[0].indices[0].value.uint32 = target;
								}
							}
						}
						continue;
					}

					const auto& dest = sources[labelled_role].dest;
					const auto temp = first_temp + labelled_role;
					if (dest.type == D3D10_SB_OPERAND_TYPE_OUTPUT)
					{
						ins.operands[0].type = D3D10_SB_OPERAND_TYPE_TEMP;
						ins.operands[0].indices[0].value.uint32 = temp;
						out.push_back(std::move(ins));
					}
					else if (dest.type == D3D10_SB_OPERAND_TYPE_TEMP)
					{
						out.push_back(std::move(ins));
						auto to = dest;
						to.indices[0].value.uint32 = temp;
						out.push_back(mov(to, detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, std::string("xyzw"), { dest.indices[0].value.uint32 })));
					}
					else
					{
						throw std::runtime_error(utils::string::va("the %s blend writes neither a temp nor an output", override_names[labelled_role]));
					}
				}

				keep_emission(last);
				while (!open_blocks.empty())
				{
					out.push_back(detail::create_instruction(open_blocks.back()));
					open_blocks.pop_back();
				}

				if (camo)
				{
					const auto value_of = [](const std::uint32_t temp, const std::string& swizzle)
					{
						return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, swizzle, { temp });
					};
					const auto put_into = [&](const D3D10_SB_OPCODE_TYPE type, const std::uint32_t temp, const std::uint32_t written, const std::vector<detail::operand_t>& values, const bool saturate = false)
					{
						auto ins = detail::create_instruction(type);
						ins.opcode.controls |= saturate ? D3D10_SB_INSTRUCTION_SATURATE_MASK >> 11 : 0;
						ins.operands.push_back(detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, written, { temp }));
						ins.operands.insert(ins.operands.end(), values.begin(), values.end());
						out.push_back(std::move(ins));
					};

					const auto written = 1u << components_of(sources[alpha].dest)[0];
					const auto surface = value_of(first_temp + alpha, std::string(4, "xyzw"[components_of(sources[alpha].dest)[0]]));
					const auto light = first_temp + role_count, glow = light + 1;
					if (camo->hdr_scale)
					{
						put_into(D3D10_SB_OPCODE_DP3, glow, 1, { value_of(light, "xyzx"), detail::create_literal_operand(0.299f, 0.587f, 0.114f, 0.0f) });
						put_into(D3D10_SB_OPCODE_MAX, glow, 2, { *camo->hdr_scale, detail::create_literal_operand(1.0f, 1.0f, 1.0f, 1.0f) });
						put_into(D3D10_SB_OPCODE_MOVC, glow, 2, { emission->relative, *camo->hdr_scale, value_of(glow, "yyyy") });
						put_into(D3D10_SB_OPCODE_DIV, glow, 1, { value_of(glow, "xxxx"), value_of(glow, "yyyy") }, true);
						put_into(D3D10_SB_OPCODE_ADD, first_temp + alpha, written, { surface, value_of(glow, "xxxx") });
					}
					else if (camo->input)
					{
						put_into(D3D10_SB_OPCODE_MUL, first_temp + alpha, written, { surface, *camo->input });
					}
					put_into(D3D10_SB_OPCODE_MUL, first_temp + alpha, written, { surface, value_of(camo->mask.first, std::string(4, "xyzw"[camo->mask.second])) });
				}

				if (boost && sources[specular].how != source::kind::literal)
				{
					const auto& view = instructions[boost->view];
					const auto length = scalar_of(view.operands[1], 0);
					if (!length)
					{
						throw std::runtime_error("the view direction of the specular boost has no length");
					}
					const auto single = detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, 1u << length->second, { length->first });
					const auto& towards = view.operands[2];
					auto squared = detail::create_instruction(D3D10_SB_OPCODE_DP3);
					squared.operands = std::vector<detail::operand_t>{ single, towards, towards };
					out.push_back(squared);
					auto inverse = detail::create_instruction(D3D10_SB_OPCODE_RSQ);
					inverse.operands = std::vector<detail::operand_t>{ single, view.operands[1] };
					out.push_back(inverse);
					out.push_back(view);
					out.insert(out.end(), instructions.begin() + boost->first, instructions.begin() + boost->last + 1);

					const auto& brightness = instructions[boost->last].operands[0];
					auto to = sources[specular].dest;
					to.type = D3D10_SB_OPERAND_TYPE_TEMP;
					to.indices[0].value.uint32 = first_temp + specular;
					auto scale = detail::create_instruction(D3D10_SB_OPCODE_MUL);
					scale.operands = std::vector<detail::operand_t>{ to, detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, std::string("xyzw"), { first_temp + specular }),
						detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, std::string(4, "xyzw"[components_of(brightness)[0]]), { brightness.indices[0].value.uint32 }) };
					out.push_back(scale);
					result.specular_boost = true;
				}

				const auto put = [&](const role r, const std::uint32_t target, const std::uint32_t mask)
				{
					const auto index = static_cast<std::uint32_t>(r);
					const auto& s = sources[index];
					const auto to = detail::create_operand(D3D10_SB_OPERAND_TYPE_OUTPUT, mask, { target });
					if (s.how == source::kind::literal)
					{
						out.push_back(mov(to, detail::create_literal_operand(s.literal[0], s.literal[1], s.literal[2], s.literal[3])));
						return;
					}
					out.push_back(mov(to, detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, swizzle_of(components_of(s.dest)), { first_temp + index })));
				};
				put(role::albedo, 0, 0x7);
				put(role::alpha, 0, 0x8);
				put(role::normal, 1, 0x7);
				put(role::gloss, 1, 0x8);
				put(role::specular, 2, 0x7);
				put(role::occlusion, 2, 0x8);
				if (emission)
				{
					out.push_back(mov(detail::create_operand(D3D10_SB_OPERAND_TYPE_OUTPUT, 0x7u, { 3u }),
						detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, std::string("xyzx"), { first_temp + role_count })));
					out.push_back(mov(detail::create_operand(D3D10_SB_OPERAND_TYPE_OUTPUT, 0x8u, { 3u }), emission->relative));
				}
				out.push_back(detail::create_instruction(D3D10_SB_OPCODE_RET));

				for (auto& ins : out)
				{
					if (ins.opcode.type == D3D10_SB_OPCODE_DCL_OUTPUT)
					{
						ins.operands[0].components.mask = 0xF;
					}
				}

				auto& osgn = obj.get_signatures()[chunk_osgn];
				std::uint32_t signed_targets = 0;
				for (auto& element : osgn)
				{
					if (_stricmp(element.name.data(), "SV_TARGET") || element.register_ != element.semantic_index || element.register_ > 2
						|| !(declared_targets & (1u << element.register_)) || (signed_targets & (1u << element.register_)))
					{
						throw std::runtime_error("the permutation's output signature is not render targets 0-2 as declared");
					}
					signed_targets |= 1u << element.register_;
					element.mask = 0xF;
				}
				if (signed_targets != declared_targets)
				{
					throw std::runtime_error("the permutation's output signature is not render targets 0-2 as declared");
				}
				const auto template_element = osgn.front();
				for (auto target = 1u; target < target_count; target++)
				{
					if (!(signed_targets & (1u << target)))
					{
						auto element = template_element;
						element.semantic_index = target;
						element.register_ = target;
						osgn.push_back(element);
					}
				}
				std::ranges::sort(osgn, [](const auto& a, const auto& b) { return a.register_ < b.register_; });

				instructions = std::move(out);
				const auto bytes = close(opened);
				const auto* p = reinterpret_cast<const std::uint8_t*>(bytes.data());
				const auto cut = shader_eval::program::parse(p, bytes.size());
				auto targets = 0u;
				for (const auto& e : cut->outputs())
				{
					if (!_stricmp(e.semantic.data(), "SV_TARGET") && e.semantic_index < target_count && e.reg == e.semantic_index && e.mask == 0xF)
					{
						targets |= 1u << e.semantic_index;
					}
				}
				if (targets != (1u << target_count) - 1)
				{
					throw std::runtime_error("the cut program does not declare its render targets");
				}

				result.bytecode.assign(p, p + bytes.size());
				result.cut_at = static_cast<std::uint32_t>(last + 1);
				return result;
			}

			surface_program make_coverage(const std::uint8_t* data, const std::size_t size)
			{
				surface_program result{};
				if (size < 32 || std::memcmp(data, "DXBC", 4) != 0)
				{
					throw std::runtime_error("not a DXBC container");
				}
				auto opened = open(data, size);
				auto& instructions = opened.obj.get_instructions();

				std::vector<int> depth_of(instructions.size());
				std::optional<std::size_t> discard_at;
				auto discards = 0;
				auto depth = 0;
				for (std::size_t i = 0; i < instructions.size(); i++)
				{
					const auto type = instructions[i].opcode.type;
					if (is_block_end(type))
					{
						depth--;
					}
					depth_of[i] = depth;
					if (type == D3D10_SB_OPCODE_DISCARD)
					{
						discards++;
						discard_at = depth == 0 ? std::optional<std::size_t>(i) : discard_at;
					}
					if (is_block_start(type))
					{
						depth++;
					}
				}
				if (discards != 1 || !discard_at)
				{
					result.reason = "the program does not discard exactly once, at the top level";
					return result;
				}

				const auto& discard = instructions[*discard_at];
				const auto condition = discard.operands.empty() ? std::nullopt : scalar_temp(discard.operands[0]);
				std::optional<std::size_t> lt_at;
				for (auto i = *discard_at; condition && i-- > 0;)
				{
					if (writes(instructions[i], *condition))
					{
						lt_at = i;
						break;
					}
				}
				const auto* lt = lt_at ? &instructions[*lt_at] : nullptr;
				const auto threshold = lt && lt->operands.size() == 3 ? literal_component(lt->operands[2], condition->second) : std::nullopt;
				const auto value = lt && lt->operands.size() == 3 ? scalar_temp(lt->operands[1]) : std::nullopt;
				if (!(discard.opcode.controls & 0x80) || !lt || lt->opcode.type != D3D10_SB_OPCODE_LT || depth_of[*lt_at] != 0 || !threshold
					|| *threshold != 0.5f || !value)
				{
					result.reason = "the discard is not `discard_nz c` of `lt c, coverage, l(0.5)`";
					return result;
				}

				std::vector<detail::instruction_t> out(instructions.begin(), instructions.begin() + static_cast<std::ptrdiff_t>(*lt_at));
				out.push_back(mov(detail::create_operand(D3D10_SB_OPERAND_TYPE_OUTPUT, 0xFu, { 0u }),
					detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, std::string(4, "xyzw"[value->second]), { value->first })));
				out.push_back(detail::create_instruction(D3D10_SB_OPCODE_RET));
				auto target0 = false;
				for (auto& ins : out)
				{
					if (ins.opcode.type == D3D10_SB_OPCODE_DCL_OUTPUT && ins.operands[0].type == D3D10_SB_OPERAND_TYPE_OUTPUT
						&& ins.operands[0].indices[0].value.uint32 == 0)
					{
						ins.operands[0].components.mask = 0xF;
						target0 = true;
					}
				}
				auto signed0 = false;
				for (auto& element : opened.obj.get_signatures()[chunk_osgn])
				{
					if (!_stricmp(element.name.data(), "SV_TARGET") && element.register_ == 0 && element.semantic_index == 0)
					{
						element.mask = 0xF;
						signed0 = true;
					}
				}
				if (!target0 || !signed0)
				{
					result.reason = "the program has no render target 0";
					return result;
				}

				instructions = std::move(out);
				const auto bytes = close(opened);
				const auto* p = reinterpret_cast<const std::uint8_t*>(bytes.data());
				const auto cut = shader_eval::program::parse(p, bytes.size());
				const auto written = std::ranges::any_of(cut->outputs(), [](const shader_eval::signature_desc& e)
				{
					return !_stricmp(e.semantic.data(), "SV_TARGET") && e.semantic_index == 0 && e.reg == 0 && e.mask == 0xF;
				});
				if (!written)
				{
					throw std::runtime_error("the cut program does not declare render target 0");
				}
				result.bytecode.assign(p, p + bytes.size());
				result.cut_at = static_cast<std::uint32_t>(*lt_at);
				return result;
			}

			std::mutex mutex;
			std::unordered_map<const std::uint8_t*, std::unique_ptr<surface_program>> programs;
			std::unordered_map<const std::uint8_t*, std::unique_ptr<surface_program>> emission_programs;
			std::unordered_map<const std::uint8_t*, std::unique_ptr<surface_program>> coverage_programs;
		}

		void clear()
		{
			std::lock_guard _(mutex);
			programs.clear();
			emission_programs.clear();
			coverage_programs.clear();
		}

		const surface_program& get(const std::uint8_t* bytecode, const std::size_t size, const bool emission)
		{
			std::lock_guard _(mutex);
			auto& entry = (emission ? emission_programs : programs)[bytecode];
			if (!entry)
			{
				entry = std::make_unique<surface_program>();
				try
				{
					*entry = make(bytecode, size, emission);
				}
				catch (const std::exception& e)
				{
					*entry = {};
					entry->reason = e.what();
				}
			}
			return *entry;
		}

		const surface_program& coverage(const std::uint8_t* bytecode, const std::size_t size)
		{
			std::lock_guard _(mutex);
			auto& entry = coverage_programs[bytecode];
			if (!entry)
			{
				entry = std::make_unique<surface_program>();
				try
				{
					*entry = make_coverage(bytecode, size);
				}
				catch (const std::exception& e)
				{
					*entry = {};
					entry->reason = e.what();
				}
			}
			return *entry;
		}
	}
}
