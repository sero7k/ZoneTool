#include <std_include.hpp>
#include "shader_join.hpp"
#include "shader_join/dead_code.hpp"
#include "shader_join/light_cone.hpp"
#include "shader_join/surface_light.hpp"

namespace zonetool::t7::converter::h1::shader_join
{
	namespace
	{
		using alys::shader::shader_object;
		using alys::shader::detail::instruction_t;
		using alys::shader::detail::operand_t;
		namespace detail = alys::shader::detail;

		constexpr std::uint32_t input_signature = 'NGSI';
		constexpr std::uint32_t max_samplers = 16;
		constexpr auto dielectric_specular = 0.04f;
		constexpr auto unknown_gloss = 0.15f; // below a decal
		constexpr auto visibility_scale = 2.038686f; // sqrt(1.03906 / 0.25), H1's and BO3's factors
		constexpr auto transmission_model = 2.0f / 3.0f; // alpha of the specular target
		constexpr auto typical_albedo = 0.2f;
		constexpr auto typical_gloss = 0.7f; // of the normal target, 0.4
		constexpr auto least_light = 1.0f / 8192.0f;
		constexpr auto white_level = 24.0f; // of the exposed scene, the end of BO3's tone curve

		constexpr std::uint32_t saturate_control = 1u << (13 - 11); // of the opcode controls

		enum file : std::uint32_t
		{
			temp = D3D10_SB_OPERAND_TYPE_TEMP,
			input = D3D10_SB_OPERAND_TYPE_INPUT,
		};

		bool is_declaration(const std::uint32_t opcode)
		{
			return (opcode >= D3D10_SB_OPCODE_DCL_RESOURCE && opcode <= D3D10_SB_OPCODE_DCL_GLOBAL_FLAGS)
				|| (opcode >= D3D11_SB_OPCODE_DCL_STREAM && opcode <= D3D11_SB_OPCODE_DCL_RESOURCE_STRUCTURED)
				|| opcode == D3D10_SB_OPCODE_CUSTOMDATA;
		}

		std::uint32_t& index_of(operand_t& operand)
		{
			return operand.indices[0].value.uint32;
		}

		std::uint32_t declared_slot(const instruction_t& instruction)
		{
			return instruction.operands.at(0).indices[0].value.uint32;
		}

		std::uint32_t declared_rows(const instruction_t& instruction)
		{
			return instruction.operands.at(0).indices[1].value.uint32;
		}

		operand_t dest(const std::uint32_t reg, const std::uint32_t mask)
		{
			return detail::create_operand(temp, mask, {reg});
		}

		operand_t source(const std::uint32_t type, const std::uint32_t reg, const std::string& components,
			const std::uint32_t modifier = D3D10_SB_OPERAND_MODIFIER_NONE)
		{
			auto operand = detail::create_operand(type, components, {reg});
			if (modifier != D3D10_SB_OPERAND_MODIFIER_NONE)
			{
				operand.extensions.push_back({D3D10_SB_EXTENDED_OPERAND_MODIFIER, static_cast<std::uint8_t>(modifier), 0, 0});
			}

			return operand;
		}

		operand_t reg(const std::uint32_t index, const std::string& components)
		{
			return source(temp, index, components);
		}

		operand_t negated(const std::uint32_t index, const std::string& components)
		{
			return source(temp, index, components, D3D10_SB_OPERAND_MODIFIER_NEG);
		}

		operand_t literal(const float x, const float y, const float z, const float w)
		{
			return detail::create_literal_operand(x, y, z, w);
		}

		operand_t literal(const float value)
		{
			return literal(value, value, value, value);
		}

		operand_t select(const std::array<float, 4>& row, const operand_t& constant)
		{
			const auto count = constant.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE ? 1u : 4u;
			std::array<float, 4> values{};
			for (auto i = 0u; i < values.size(); i++)
			{
				values[i] = row[constant.components.names[i % count]];
				for (const auto& extension : constant.extensions)
				{
					values[i] = extension.modifier & D3D10_SB_OPERAND_MODIFIER_ABS ? std::abs(values[i]) : values[i];
					values[i] = extension.modifier & D3D10_SB_OPERAND_MODIFIER_NEG ? -values[i] : values[i];
				}
			}

			return literal(values[0], values[1], values[2], values[3]);
		}

		instruction_t make(const std::uint32_t opcode, std::vector<operand_t> operands, const bool saturate = false)
		{
			auto instruction = detail::create_instruction(opcode);
			if (saturate)
			{
				instruction.opcode.controls |= saturate_control;
			}

			instruction.operands = std::move(operands);
			read_written_components(instruction);
			return instruction;
		}

		class code
		{
		public:
			std::vector<instruction_t> list;

			void op(const std::uint32_t opcode, std::vector<operand_t> operands, const bool saturate = false)
			{
				this->list.push_back(make(opcode, std::move(operands), saturate));
			}

			void mov(const std::uint32_t to, const std::uint32_t mask, const operand_t& value)
			{
				this->op(D3D10_SB_OPCODE_MOV, {dest(to, mask), value});
			}

			void mul(const std::uint32_t to, const std::uint32_t mask, const operand_t& a, const operand_t& b, const bool saturate = false)
			{
				this->op(D3D10_SB_OPCODE_MUL, {dest(to, mask), a, b}, saturate);
			}

			void add(const std::uint32_t to, const std::uint32_t mask, const operand_t& a, const operand_t& b)
			{
				this->op(D3D10_SB_OPCODE_ADD, {dest(to, mask), a, b});
			}

			void mad(const std::uint32_t to, const std::uint32_t mask, const operand_t& a, const operand_t& b, const operand_t& c)
			{
				this->op(D3D10_SB_OPCODE_MAD, {dest(to, mask), a, b, c});
			}

			void bitangent(const std::uint32_t to, const std::uint32_t normal, const std::uint32_t tangent)
			{
				this->mul(to, 7, source(input, normal, "zxyz"), source(input, tangent, "yzxy"));
				this->mad(to, 7, source(input, normal, "yzxy"), source(input, tangent, "zxyz"), negated(to, "xyzx"));
				this->mul(to, 7, reg(to, "xyzx"), source(input, tangent, "wwww"));
			}

			void power(const std::uint32_t to, const std::uint32_t mask, const operand_t& value, const float exponent)
			{
				this->op(D3D10_SB_OPCODE_LOG, {dest(to, mask), value});
				this->mul(to, mask, reg(to, "xyzw"), literal(exponent));
				this->op(D3D10_SB_OPCODE_EXP, {dest(to, mask), reg(to, "xyzw")});
			}
		};

		bool is_flow_begin(const std::uint32_t opcode)
		{
			return opcode == D3D10_SB_OPCODE_IF || opcode == D3D10_SB_OPCODE_LOOP || opcode == D3D10_SB_OPCODE_SWITCH;
		}

		bool is_flow_end(const std::uint32_t opcode)
		{
			return opcode == D3D10_SB_OPCODE_ENDIF || opcode == D3D10_SB_OPCODE_ENDLOOP || opcode == D3D10_SB_OPCODE_ENDSWITCH;
		}

		std::vector<instruction_t> remove_unused_declarations(const std::vector<instruction_t>& instructions)
		{
			std::uint32_t temp_count = 0;
			std::vector<instruction_t> declarations, code;
			for (const auto& instruction : instructions)
			{
				if (instruction.opcode.type == D3D10_SB_OPCODE_DCL_TEMPS)
				{
					temp_count = instruction.operands[0].custom.u.value;
				}

				if (instruction.opcode.type != D3D10_SB_OPCODE_RET)
				{
					(is_declaration(instruction.opcode.type) ? declarations : code).push_back(instruction);
				}
			}

			const auto swap_outputs = [&](const std::uint32_t from, const std::uint32_t to, const std::int32_t offset)
			{
				for (auto& instruction : code)
				{
					for (auto& operand : instruction.operands)
					{
						auto& slot = index_of(operand);
						if (operand.type == from && (from == D3D10_SB_OPERAND_TYPE_OUTPUT || slot >= temp_count))
						{
							operand.type = static_cast<decltype(operand.type)>(to);
							slot += offset;
						}
					}
				}
			};

			const auto count = static_cast<std::int32_t>(temp_count);
			swap_outputs(D3D10_SB_OPERAND_TYPE_OUTPUT, D3D10_SB_OPERAND_TYPE_TEMP, count);
			code = remove_dead_code(code, {{temp_count, 15}, {temp_count + 1, 15}, {temp_count + 2, 15}, {temp_count + 3, 15}, {temp_count + 4, 15}});
			swap_outputs(D3D10_SB_OPERAND_TYPE_TEMP, D3D10_SB_OPERAND_TYPE_OUTPUT, -count);

			std::set<std::pair<std::uint32_t, std::uint32_t>> used;
			for (auto& instruction : code)
			{
				for (auto& operand : instruction.operands)
				{
					for_each_operand(operand, [&](const operand_t& value) { used.emplace(value.type, value.indices[0].value.uint32); });
				}
			}

			const auto reads_indexable = std::ranges::any_of(used, [](const auto& entry) { return entry.first == D3D10_SB_OPERAND_TYPE_INDEXABLE_TEMP; });
			std::vector<instruction_t> result;
			for (const auto& instruction : declarations)
			{
				const auto reads_slot = instruction.opcode.type == D3D10_SB_OPCODE_DCL_RESOURCE || instruction.opcode.type == D3D11_SB_OPCODE_DCL_RESOURCE_STRUCTURED
					|| instruction.opcode.type == D3D10_SB_OPCODE_DCL_SAMPLER || instruction.opcode.type == D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER
					|| instruction.opcode.type == D3D10_SB_OPCODE_DCL_INPUT_PS || instruction.opcode.type == D3D10_SB_OPCODE_DCL_INPUT_PS_SIV
					|| instruction.opcode.type == D3D10_SB_OPCODE_DCL_INPUT_PS_SGV;
				const auto is_used = instruction.opcode.type == D3D10_SB_OPCODE_CUSTOMDATA
					? std::ranges::any_of(used, [](const auto& entry) { return entry.first == D3D10_SB_OPERAND_TYPE_IMMEDIATE_CONSTANT_BUFFER; })
					: instruction.opcode.type == D3D10_SB_OPCODE_DCL_INDEXABLE_TEMP ? reads_indexable
					: !reads_slot || used.contains({instruction.operands[0].type, declared_slot(instruction)});
				if (is_used)
				{
					result.push_back(instruction);
				}
			}

			result.insert(result.end(), code.begin(), code.end());
			return result;
		}

		struct surface_input
		{
			std::string name;
			std::uint32_t index;
			std::uint32_t mask;
			std::uint32_t shift;
		};

		bool is_name(const std::string& name, const std::string_view expected)
		{
			return utils::string::to_lower(name) == utils::string::to_lower(std::string(expected));
		}

		class joiner
		{
		public:
			joiner(const std::string& surface, const std::string& light, const light_slots& slots, const options& opt)
				: surface_(shader_object::parse(surface)), light_(shader_object::parse(light)), slots_(slots), options_(opt)
			{
			}

			result run()
			{
				this->read_light();
				this->read_surface();
				this->result_.constants_rows += (this->options_.exposure ? 1 : 0) + (this->options_.emission || this->options_.falloff ? 1 : 0);
				this->remove_unused();
				this->split_pixel_parity();
				this->write_inputs();
				if (this->options_.cloud_shadows)
				{
					shade_live_sun(this->light_.get_instructions(), this->cloud_);
				}

				this->shade_model();
				this->use_surface_light();
				if (this->options_.map_probes)
				{
					read_light_cones(this->light_.get_instructions(), this->cone_);
				}

				if (this->options_.lights && !fade_lights(this->light_.get_instructions(), *this->options_.lights, this->fade_))
				{
					throw std::runtime_error("a pass with several lights has none");
				}

				this->decode();
				if (this->options_.over_gun)
				{
					this->write_cover();
				}
				this->assemble();
				this->result_.bytecode = this->light_.serialize();
				return std::move(this->result_);
			}

		private:
			shader_object surface_;
			shader_object light_;
			light_slots slots_;
			options options_;
			result result_;

			std::set<std::uint32_t> used_textures_;
			std::set<std::uint32_t> used_samplers_;
			std::set<std::uint32_t> light_samplers_;
			std::map<std::pair<std::string, std::uint32_t>, std::uint32_t> light_inputs_;
			std::optional<std::pair<std::uint32_t, std::uint32_t>> depth_fog_; // TECHNIQUE_LIT_DFOG lerps from a fog color with the w of another input
			std::map<std::uint32_t, std::uint32_t> input_masks_;

			std::set<std::uint32_t> flat_inputs_;
			std::map<std::uint32_t, std::vector<surface_input>> surface_inputs_;
			std::set<std::uint32_t> read_inputs_;
			bool reads_face_ = false;
			instruction_t face_declaration_; // H1 fronts are clockwise too (0x1405DE7B0)
			bool reads_position_ = false;
			instruction_t position_declaration_;

			std::uint32_t light_temps_ = 0;
			std::uint32_t surface_temps_ = 0;
			std::uint32_t temps_ = 0;
			std::uint32_t inputs_ = 0;
			std::uint32_t face_ = 0;
			std::uint32_t position_ = 0;
			std::uint32_t targets_ = 0;
			std::uint32_t work_ = 0;
			std::uint32_t color_ = 0;
			std::uint32_t occlusion_ = 0;
			std::uint32_t resolved_ = 0;
			std::uint32_t cone_ = 0; // of a light image
			std::uint32_t fade_ = 0; // of a light
			std::uint32_t cloud_ = 0;
			std::uint32_t probe_fade_ = 0;
			std::uint32_t cover_ = 0; // alpha of the surface, what is left of the gun, what is hidden, discarded
			std::uint32_t gun_ = 0;
			std::uint32_t other_temps_ = 0;
			std::uint32_t other_targets_ = 0;
			std::uint32_t other_position_ = 0;
			std::uint32_t end_ = 0;
			std::uint32_t front_share_ = 0;
			std::uint32_t back_share_ = 0;
			std::optional<light_registers> surface_light_;

			std::vector<instruction_t> declarations_;
			code inputs_code_;
			std::vector<instruction_t> body_;
			std::vector<instruction_t> other_body_;
			code decode_code_;

			bool is_material_slot(const std::uint32_t slot) const
			{
				return slot == this->slots_.color || slot == this->slots_.normal || slot == this->slots_.specular || slot == this->slots_.occlusion;
			}

			void read_light_samplers(const instruction_t& instruction) // without those of the replaced textures
			{
				if (is_declaration(instruction.opcode.type))
				{
					return;
				}

				const auto is_replaced = std::ranges::any_of(instruction.operands, [this](const operand_t& operand)
				{
					return operand.type == D3D10_SB_OPERAND_TYPE_RESOURCE && this->is_material_slot(operand.indices[0].value.uint32);
				});
				for (const auto& operand : instruction.operands)
				{
					if (!is_replaced && operand.type == D3D10_SB_OPERAND_TYPE_SAMPLER)
					{
						this->light_samplers_.insert(operand.indices[0].value.uint32);
					}
				}
			}

			void read_light()
			{
				this->result_.constants_row = this->options_.constants_row;
				this->used_textures_ = this->options_.bound_textures;
				this->used_samplers_ = this->options_.bound_samplers;
				for (const auto& instruction : this->light_.get_instructions())
				{
					switch (instruction.opcode.type)
					{
					case D3D10_SB_OPCODE_DCL_TEMPS:
						this->light_temps_ = instruction.operands[0].custom.u.value;
						break;
					case D3D10_SB_OPCODE_DCL_RESOURCE:
					case D3D11_SB_OPCODE_DCL_RESOURCE_STRUCTURED:
					case D3D11_SB_OPCODE_DCL_RESOURCE_RAW:
						if (this->options_.over_gun || !this->is_material_slot(declared_slot(instruction)))
						{
							this->used_textures_.insert(declared_slot(instruction));
						}
						break;
					case D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER:
						if (declared_slot(instruction) == material_buffer)
						{
							if (declared_rows(instruction) > this->options_.constants_row)
							{
								throw std::runtime_error("the light shader has more material constants than expected");
							}
						}
						break;
					default:
						this->read_light_samplers(instruction);
						break;
					}
				}

				this->used_samplers_.insert(this->light_samplers_.begin(), this->light_samplers_.end());
				for (const auto& element : this->light_.get_signature(input_signature))
				{
					this->light_inputs_[{element.name, element.semantic_index}] = element.register_;
				}

				const auto color = this->light_inputs_.find({"TEXCOORD", 25u});
				const auto amount = this->light_inputs_.find({"TEXCOORD", 1u});
				if (color != this->light_inputs_.end() && amount != this->light_inputs_.end() && !this->light_inputs_.contains({"TEXCOORD", 26u})
					&& std::ranges::any_of(this->light_.get_signature(input_signature), [&](const auto& element)
					{
						return element.register_ == amount->second && element.semantic_index == 1 && (element.mask & 8);
					}))
				{
					this->depth_fog_ = {color->second, amount->second};
				}
			}

			std::uint32_t take_slot(std::set<std::uint32_t>& used, const std::uint32_t limit) const
			{
				std::uint32_t slot = 0;
				while (used.contains(slot))
				{
					slot++;
				}

				if (slot >= limit)
				{
					throw std::runtime_error("no free shader slot");
				}

				used.insert(slot);
				return slot;
			}

			void read_surface()
			{
				if (this->options_.forward)
				{
					this->surface_.get_instructions() = remove_unused_declarations(this->surface_.get_instructions());
				}

				for (const auto& element : this->surface_.get_signature(input_signature))
				{
					if (!element.rw_mask)
					{
						continue;
					}

					this->surface_inputs_[element.register_].push_back({element.name, element.semantic_index, element.mask,
						static_cast<std::uint32_t>(std::countr_zero(static_cast<std::uint32_t>(element.mask)))});
				}

				for (const auto& instruction : this->surface_.get_instructions())
				{
					if (instruction.opcode.type == D3D10_SB_OPCODE_DCL_TEMPS)
					{
						this->surface_temps_ = instruction.operands[0].custom.u.value;
					}
				}

				this->temps_ = this->light_temps_;
				this->inputs_ = this->temps_ + this->surface_temps_;
				this->face_ = this->inputs_ + 16;
				this->position_ = this->face_ + 1;
				this->targets_ = this->position_ + 1;
				this->work_ = this->targets_ + (this->options_.screen_reflection ? 5 : 4);
				this->color_ = this->work_ + 3;
				this->occlusion_ = this->color_ + 1;
				this->resolved_ = this->occlusion_ + 1;
				this->cone_ = this->resolved_ + 9;
				this->fade_ = this->cone_ + 1;
				this->cloud_ = this->fade_ + 1;
				this->cover_ = this->cloud_ + 1;
				this->gun_ = this->cover_ + 1;
				this->end_ = this->options_.over_gun ? this->gun_ + 2 : this->cover_;
				this->probe_fade_ = this->end_;
				this->end_ += this->options_.probe_fade ? 4 : 0;

				auto depth = 0;
				auto open_blocks = 0;
				auto returned = false;
				for (auto instruction : this->surface_.get_instructions())
				{
					const auto opcode = instruction.opcode.type;
					if (is_declaration(opcode))
					{
						this->declare(instruction);
						continue;
					}

					if (opcode == D3D10_SB_OPCODE_RET)
					{
						returned = depth > 0;
						if (depth > 1)
						{
							throw std::runtime_error("the surface shader returns inside nested flow control");
						}
						continue;
					}

					if (is_flow_begin(opcode))
					{
						depth++;
					}
					else if (is_flow_end(opcode))
					{
						depth--;
						if (returned)
						{
							returned = false;
							open_blocks++;
							this->body_.push_back(make(D3D10_SB_OPCODE_ELSE, {}));
							continue;
						}
					}

					if (opcode == D3D10_SB_OPCODE_RETC)
					{
						throw std::runtime_error("the surface shader returns early");
					}

					this->replace_scene_load(instruction);
					this->replace_buffer_load(instruction);
					const auto gun_map = this->get_gun_map(instruction);
					const auto srgb = this->srgb_components(instruction);
					for (auto& operand : instruction.operands)
					{
						for_each_operand(operand, [this](operand_t& value) { this->remap(value); });
					}

					if (this->options_.over_gun && opcode == D3D10_SB_OPCODE_DISCARD)
					{
						this->keep_gun(instruction);
						continue;
					}

					this->body_.push_back(instruction);
					if (gun_map)
					{
						this->convert_gun_map(this->body_.back(), *gun_map);
					}
					if (srgb)
					{
						this->linearize(instruction.operands[0].indices[0].value.uint32, srgb);
					}
				}

				for (auto i = 0; i < open_blocks; i++)
				{
					this->body_.push_back(make(D3D10_SB_OPCODE_ENDIF, {}));
				}
			}

			std::optional<std::uint32_t> get_gun_map(const instruction_t& instruction) const
			{
				for (const auto& operand : instruction.operands)
				{
					const auto is_gun_map = operand.type == D3D10_SB_OPERAND_TYPE_RESOURCE && this->options_.over_gun
						&& (operand.indices[0].value.uint32 == this->options_.gun_normal || operand.indices[0].value.uint32 == this->options_.gun_gloss);
					if (is_gun_map && instruction.opcode.type != D3D10_SB_OPCODE_RESINFO)
					{
						return operand.indices[0].value.uint32;
					}
				}

				return {};
			}

			void convert_gun_map(instruction_t& instruction, const std::uint32_t slot)
			{
				const auto to = instruction.operands[0].indices[0].value.uint32;
				const auto mask = instruction.operands[0].components.mask;
				auto& texture = *std::ranges::find(instruction.operands, D3D10_SB_OPERAND_TYPE_RESOURCE, [](const operand_t& operand) { return static_cast<D3D10_SB_OPERAND_TYPE>(operand.type); });
				code convert;
				if (slot == this->options_.gun_gloss)
				{
					for (auto& name : texture.components.names)
					{
						name = D3D10_SB_4_COMPONENT_W;
					}
					convert.mul(to, mask, reg(to, "xyzw"), literal(16.0f / 17.0f)); // 2^(16 g) to 2^(17 g)
				}
				else // x of H1 is the bitangent, both are signed
				{
					std::uint32_t variance = 0;
					for (auto i = 0u; i < 4; i++)
					{
						auto& name = texture.components.names[i];
						variance |= name >= D3D10_SB_4_COMPONENT_Z ? mask & (1u << i) : 0;
						name = static_cast<std::uint8_t>(name == D3D10_SB_4_COMPONENT_X ? D3D10_SB_4_COMPONENT_Y : D3D10_SB_4_COMPONENT_X);
					}
					convert.mad(to, mask, reg(to, "xyzw"), literal(1.0f / 1.9921875f), literal(1.0f / 1.9921875f));
					if (variance)
					{
						convert.mov(to, variance, literal(0.0f));
					}
				}

				this->body_.insert(this->body_.end(), convert.list.begin(), convert.list.end());
			}

			void keep_gun(const instruction_t& discard)
			{
				const auto if_not_zero = (discard.opcode.controls >> (18 - 11)) & 1;
				const auto keep = reg(this->cover_, "wwww"), hidden = literal(1.0f);
				this->body_.push_back(make(D3D10_SB_OPCODE_MOVC, {dest(this->cover_, 8), discard.operands[0], if_not_zero ? hidden : keep, if_not_zero ? keep : hidden}));
			}

			void write_cover()
			{
				const auto emission = this->targets_ + 3;
				auto& c = this->decode_code_;
				const auto alpha = this->options_.blend || this->options_.decal ? reg(this->color_, "wwww") : literal(1.0f);
				c.op(D3D10_SB_OPCODE_MOVC, {dest(this->cover_, 1), reg(this->cover_, "wwww"), literal(0.0f), alpha}, true);
				c.mov(this->cover_, 4, reg(this->cover_, "xxxx"));
				if (this->adds_emission())
				{
					c.op(D3D10_SB_OPCODE_MOVC, {dest(emission, 7), reg(this->cover_, "wwww"), literal(0.0f), reg(emission, "xyzx")});
					if (this->options_.blend && !this->options_.alpha_holds_glow && this->options_.glow_scale)
					{
						this->add_glow_cover(c, this->cover_, 4);
					}
				}
				c.add(this->cover_, 2, negated(this->cover_, "zzzz"), literal(1.0f));
				if (this->options_.adds_glow)
				{
					c.mov(this->cover_, 2, literal(1.0f));
				}
			}

			void add_glow_cover(code& c, const std::uint32_t alpha, const std::uint32_t component) const // the glow hides a part of the background (9dea4b99ce)
			{
				const auto emission = this->targets_ + 3, brightness = this->work_;
				const auto [row, scale] = *this->options_.glow_scale;
				const auto hdr_scale = detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, std::string(4, scale), {material_buffer, this->result_.constants_row + row});
				c.op(D3D10_SB_OPCODE_DP3, {dest(brightness, 2), reg(emission, "xyzx"), literal(0.299f, 0.587f, 0.114f, 0.0f)});
				c.op(D3D10_SB_OPCODE_MAX, {dest(brightness, 4), hdr_scale, literal(1.0f)});
				c.op(D3D10_SB_OPCODE_MOVC, {dest(brightness, 4), reg(emission, "wwww"), hdr_scale, reg(brightness, "zzzz")});
				c.op(D3D10_SB_OPCODE_DIV, {dest(brightness, 2), reg(brightness, "yyyy"), reg(brightness, "zzzz")}, true);
				c.op(D3D10_SB_OPCODE_ADD, {dest(alpha, component), reg(alpha, component == 8 ? "wwww" : "zzzz"), reg(brightness, "yyyy")}, true);
			}

			void declare(instruction_t instruction)
			{
				switch (instruction.opcode.type)
				{
				case D3D10_SB_OPCODE_DCL_INPUT_PS_SIV:
					this->reads_position_ = true;
					this->position_declaration_ = instruction;
					break;
				case D3D10_SB_OPCODE_DCL_INPUT_PS_SGV:
					this->reads_face_ = true;
					this->face_declaration_ = instruction;
					break;
				case D3D10_SB_OPCODE_DCL_INPUT_PS:
					this->read_inputs_.insert(declared_slot(instruction));
					if (instruction.opcode.controls == D3D10_SB_INTERPOLATION_CONSTANT)
					{
						this->flat_inputs_.insert(declared_slot(instruction));
					}
					break;
				case D3D10_SB_OPCODE_DCL_RESOURCE:
				{
					const auto slot = declared_slot(instruction);
					if (slot == this->options_.resolved_normal || slot == this->options_.scene_depth)
					{
						break;
					}
					index_of(instruction.operands[0]) = this->result_.textures[slot] = this->take_slot(this->used_textures_, 128);
					this->declarations_.push_back(instruction);
					break;
				}
				case D3D10_SB_OPCODE_DCL_SAMPLER:
				{
					const auto slot = declared_slot(instruction);
					if (this->used_samplers_.size() == max_samplers && !this->result_.samplers.empty())
					{
						this->result_.samplers[slot] = this->result_.samplers.rbegin()->second;
						this->result_.shares_sampler = true;
						break;
					}

					index_of(instruction.operands[0]) = this->result_.samplers[slot] = this->take_slot(this->used_samplers_, max_samplers);
					this->declarations_.push_back(instruction);
					break;
				}
				case D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER:
					if (declared_slot(instruction) == 0)
					{
						this->result_.constants_rows = declared_rows(instruction) + (this->options_.weapon_buffer ? weapon_value_rows : 0);
					}
					break;
				case D3D11_SB_OPCODE_DCL_RESOURCE_STRUCTURED:
					if (this->options_.zero_buffers.contains(declared_slot(instruction)) || this->options_.weapon_buffer == declared_slot(instruction))
					{
						break;
					}
					throw std::runtime_error("the surface shader reads a scene buffer");
				case D3D10_SB_OPCODE_CUSTOMDATA:
				case D3D10_SB_OPCODE_DCL_INDEXABLE_TEMP:
				case D3D11_SB_OPCODE_DCL_RESOURCE_RAW:
					throw std::runtime_error("the surface shader has indexed data");
				default:
					break;
				}
			}

			const surface_input* find_input(const std::uint32_t slot) const
			{
				const auto found = this->surface_inputs_.find(slot);
				return found == this->surface_inputs_.end() ? nullptr : &found->second.front();
			}

			void remap(operand_t& operand) const
			{
				auto& slot = index_of(operand);
				switch (operand.type)
				{
				case D3D10_SB_OPERAND_TYPE_TEMP:
					slot += this->temps_;
					break;
				case D3D10_SB_OPERAND_TYPE_RESOURCE:
					slot = this->result_.textures.at(slot);
					break;
				case D3D10_SB_OPERAND_TYPE_SAMPLER:
					slot = this->result_.samplers.at(slot);
					break;
				case D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER:
					if (operand.indices[1].extra_operand)
					{
						throw std::runtime_error("the surface shader indexes its constants");
					}
					if (this->options_.exposure == std::pair(slot, operand.indices[1].value.uint32))
					{
						slot = material_buffer;
						operand.indices[1].value.uint32 = this->result_.constants_row + this->result_.constants_rows;
						break;
					}
					if (const auto code_constant = this->options_.code_constants.find({slot, operand.indices[1].value.uint32}); code_constant != this->options_.code_constants.end())
					{
						slot = code_buffer;
						operand.indices[1].value.uint32 = code_constant->second;
						break;
					}
					if (slot != 0)
					{
						const auto fixed = this->options_.fixed_constants.find({slot, operand.indices[1].value.uint32});
						if (fixed == this->options_.fixed_constants.end())
						{
							throw std::runtime_error(std::format("the surface shader reads scene constant cb{}[{}]", slot, operand.indices[1].value.uint32));
						}
						operand = select(fixed->second, operand);
						break;
					}
					slot = material_buffer;
					operand.indices[1].value.uint32 += this->result_.constants_row;
					break;
				case D3D10_SB_OPERAND_TYPE_OUTPUT:
					operand.type = temp;
					slot += this->targets_;
					break;
				case D3D10_SB_OPERAND_TYPE_INPUT:
				{
					const auto* element = this->find_input(slot);
					operand.type = temp;
					if (element && is_name(element->name, "SV_IsFrontFace"))
					{
						slot = this->face_;
					}
					else if (element && is_name(element->name, "SV_Position"))
					{
						slot = this->position_;
					}
					else
					{
						slot += this->inputs_;
					}
					break;
				}
				default:
					break;
				}
			}

			void replace_scene_load(instruction_t& instruction) const
			{
				if (instruction.opcode.type != D3D10_SB_OPCODE_LD)
				{
					return;
				}

				auto value = instruction.operands.at(2);
				if (value.type == D3D10_SB_OPERAND_TYPE_RESOURCE && value.indices[0].value.uint32 == this->options_.scene_depth)
				{
					instruction = make(D3D10_SB_OPCODE_MOV, {instruction.operands[0], literal(0.0f)}); // nothing behind the surface
					return;
				}

				if (value.type != D3D10_SB_OPERAND_TYPE_RESOURCE || value.indices[0].value.uint32 != this->options_.resolved_normal)
				{
					return;
				}

				value.type = temp;
				index_of(value) = this->resolved_ - this->temps_;
				instruction = make(D3D10_SB_OPCODE_MOV, {instruction.operands[0], value});
			}

			bool reads_script_value(const instruction_t& instruction, const std::uint32_t slot) const
			{
				const auto& offset = instruction.operands.at(2);
				return this->options_.script_value && this->options_.script_value->first == slot && offset.type == D3D10_SB_OPERAND_TYPE_IMMEDIATE32
					&& offset.immediate_values[0].uint32 == 0 && instruction.operands.at(3).components.names[0] == 0;
			}

			void replace_buffer_load(instruction_t& instruction) const
			{
				if (instruction.opcode.type != D3D11_SB_OPCODE_LD_STRUCTURED)
				{
					return;
				}

				const auto slot = instruction.operands.at(3).indices[0].value.uint32;
				if (this->options_.zero_buffers.contains(slot))
				{
					const auto value = this->reads_script_value(instruction, slot) ? this->options_.script_value->second : 0.0f;
					instruction = make(D3D10_SB_OPCODE_MOV, {instruction.operands[0], literal(value)});
				}
				else if (this->options_.weapon_buffer == slot)
				{
					const auto& offset = instruction.operands[2];
					const auto position = offset.type == D3D10_SB_OPERAND_TYPE_IMMEDIATE32 ? offset.immediate_values[0].uint32 - weapon_values_offset : ~0u;
					const auto row = position / sizeof(vec4_t);
					const auto first_component = position % sizeof(vec4_t) / sizeof(float);
					auto components = instruction.operands[3].components;
					for (auto& component : components.names)
					{
						component = static_cast<std::remove_reference_t<decltype(component)>>(std::min<std::size_t>(component + first_component, D3D10_SB_4_COMPONENT_W));
					}

					if (row >= weapon_value_rows)
					{
						throw std::runtime_error("the surface shader reads another weapon value");
					}

					auto value = detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, "xyzw",
						{0, static_cast<std::uint32_t>(this->result_.constants_rows - weapon_value_rows + row)});
					value.components = components;
					instruction = make(D3D10_SB_OPCODE_MOV, {instruction.operands[0], value});
				}
			}

			std::uint32_t srgb_components(const instruction_t& instruction)
			{
				const operand_t* texture = nullptr;
				const operand_t* sampler = nullptr;
				for (const auto& operand : instruction.operands)
				{
					texture = operand.type == D3D10_SB_OPERAND_TYPE_RESOURCE ? &operand : texture;
					sampler = operand.type == D3D10_SB_OPERAND_TYPE_SAMPLER ? &operand : sampler;
				}

				if (!texture)
				{
					return 0;
				}

				const auto slot = texture->indices[0].value.uint32;
				if (sampler)
				{
					this->result_.sampler_of_texture.try_emplace(slot, sampler->indices[0].value.uint32);
				}

				if (!this->options_.srgb_textures.contains(slot) || instruction.opcode.type == D3D10_SB_OPCODE_RESINFO)
				{
					return 0;
				}

				std::uint32_t mask = 0;
				const auto written = instruction.operands[0].components.mask;
				for (auto i = 0u; i < 4; i++)
				{
					if ((written & (1u << i)) && texture->components.names[i] != D3D10_SB_4_COMPONENT_W)
					{
						mask |= 1u << i;
					}
				}

				return mask;
			}

			void linearize(const std::uint32_t value, const std::uint32_t mask)
			{
				const auto low = this->work_, high = this->work_ + 1, test = this->work_ + 2;
				code linear;
				linear.mul(low, mask, reg(value, "xyzw"), literal(1.0f / 12.92f));
				linear.mad(high, mask, reg(value, "xyzw"), literal(1.0f / 1.055f), literal(0.055f / 1.055f));
				linear.power(high, mask, reg(high, "xyzw"), 2.4f);
				linear.op(D3D10_SB_OPCODE_GE, {dest(test, mask), literal(0.04045f), reg(value, "xyzw")});
				linear.op(D3D10_SB_OPCODE_MOVC, {dest(value, mask), reg(test, "xyzw"), reg(low, "xyzw"), reg(high, "xyzw")});
				this->body_.insert(this->body_.end(), linear.list.begin(), linear.list.end());
			}

			bool reads_temp(instruction_t instruction, const std::uint32_t index) const
			{
				auto found = false;
				for (auto i = 1u; i < instruction.operands.size(); i++)
				{
					for_each_operand(instruction.operands[i], [&](const operand_t& operand)
					{
						found |= operand.type == temp && operand.indices[0].value.uint32 == index;
					});
				}

				return found;
			}

			std::vector<instruction_t>::iterator find_parity_block()
			{
				auto depth = 0;
				auto block = this->body_.begin();
				for (auto it = this->body_.begin(); it != this->body_.end(); ++it)
				{
					const auto opcode = it->opcode.type;
					if (depth == 0)
					{
						block = it;
					}

					if (this->reads_temp(*it, this->position_))
					{
						return block;
					}

					if (is_flow_begin(opcode))
					{
						depth++;
					}
					else if (is_flow_end(opcode))
					{
						depth--;
					}
				}

				return this->body_.end();
			}

			operand_t last_constant(const std::string& components) const
			{
				return detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, components,
					{material_buffer, this->result_.constants_row + this->result_.constants_rows - 1});
			}

			bool adds_emission() const
			{
				return this->options_.emission && this->slots_.normal;
			}

			bool darkens() const
			{
				return this->options_.multiplies && this->slots_.normal;
			}

			bool bends_normal() const
			{
				return this->options_.bends_normal && this->slots_.normal;
			}

			void read_typical_surface() // the surface below is not known
			{
				auto& c = this->decode_code_;
				const auto albedo = this->targets_, normal = this->targets_ + 1, specular = this->targets_ + 2;
				c.mov(albedo, 7, literal(typical_albedo));
				c.mov(albedo, 8, reg(normal, "wwww"));
				c.mov(normal, 4, literal(typical_gloss));
				for (const auto target : {specular, this->other_targets_ + 2})
				{
					if (target == specular || this->reads_position_)
					{
						const auto has_occlusion = target == specular && this->options_.targets & 4;
						c.mov(target, has_occlusion ? 11 : 15, literal(dielectric_specular, 0.5f, 1.0f, 0.0f)); // no chroma
					}
				}
			}

			void scale_light(std::vector<instruction_t>& out, const std::uint32_t flat, const std::uint32_t bent) const
			{
				const auto alpha = this->targets_ + 3;
				code c;
				if (this->options_.single_light)
				{
					c.mov(bent, 7, literal(1.0f));
				}
				else
				{
					c.add(bent, 7, reg(bent, "xyzx"), literal(least_light));
					c.add(flat, 7, reg(flat, "xyzx"), literal(least_light));
					c.op(D3D10_SB_OPCODE_DIV, {dest(bent, 7), reg(bent, "xyzx"), reg(flat, "xyzx")});
					c.add(bent, 7, reg(bent, "xyzx"), literal(-1.0f));
					c.mad(bent, 7, reg(bent, "xyzx"), reg(alpha, "xxxx"), literal(1.0f));
				}
				c.mov(bent, 8, literal(1.0f));
				c.op(D3D10_SB_OPCODE_MOV, {detail::create_operand(D3D10_SB_OPERAND_TYPE_OUTPUT, 15u, {0u}), reg(bent, "xyzw")});
				out.insert(out.end(), c.list.begin(), c.list.end());
			}

			void read_darkening()
			{
				auto& c = this->decode_code_;
				const auto albedo = this->targets_, normal = this->targets_ + 1, amount = this->targets_ + 3;
				c.op(D3D10_SB_OPCODE_DP3, {dest(amount, 1), reg(albedo, "xyzx"), literal(0.299f, 0.587f, 0.114f, 0.0f)}, true);
				c.add(amount, 1, negated(amount, "xxxx"), literal(1.0f));
				c.mov(albedo, 7, literal(0.0f));
				c.mov(albedo, 8, this->options_.targets & 2 ? reg(normal, "wwww") : reg(amount, "xxxx"));
			}

			void darken(std::vector<instruction_t>& out, const std::uint32_t color) const // BO3 covers the light with alpha and hides the color below by its own amount
			{
				const auto amount = this->targets_ + 3;
				code c;
				if (!(this->options_.targets & 2))
				{
					c.mov(color, 7, literal(0.0f));
				}
				for (const auto semantic : {17u, 26u})
				{
					if (const auto fog = this->light_inputs_.find({"TEXCOORD", semantic}); fog != this->light_inputs_.end())
					{
						c.add(amount, 2, reg(amount, "xxxx"), this->options_.targets & 2 ? negated(color, "wwww") : literal(0.0f));
						c.mad(color, 7, source(input, fog->second, "xyzx"), reg(amount, "yyyy"), reg(color, "xyzx"));
						c.op(D3D10_SB_OPCODE_MAX, {dest(color, 7), reg(color, "xyzx"), literal(0.0f)});
						c.mov(color, 8, reg(amount, "xxxx"));
					}
				}
				if (this->depth_fog_)
				{
					c.op(D3D10_SB_OPCODE_MOV, {dest(amount, 4), source(input, this->depth_fog_->second, "wwww")}, true);
					c.add(amount, 4, negated(amount, "zzzz"), literal(1.0f));
					c.add(amount, 2, reg(amount, "xxxx"), this->options_.targets & 2 ? negated(color, "wwww") : literal(0.0f));
					c.mul(amount, 2, reg(amount, "yyyy"), reg(amount, "zzzz"));
					c.mad(color, 7, source(input, this->depth_fog_->first, "xyzx"), reg(amount, "yyyy"), reg(color, "xyzx"));
					c.op(D3D10_SB_OPCODE_MAX, {dest(color, 7), reg(color, "xyzx"), literal(0.0f)});
					c.mov(color, 8, reg(amount, "xxxx"));
				}
				c.op(D3D10_SB_OPCODE_MOV, {detail::create_operand(D3D10_SB_OPERAND_TYPE_OUTPUT, 15u, {0u}), reg(color, "xyzw")});
				out.insert(out.end(), c.list.begin(), c.list.end());
			}

			void remove_fog_light(code& c, const std::uint32_t color, const std::uint32_t work) const // the surface below has it
			{
				if (this->depth_fog_)
				{
					c.op(D3D10_SB_OPCODE_MOV, {dest(work, 8), source(input, this->depth_fog_->second, "wwww")}, true);
					c.add(work, 8, negated(work, "wwww"), literal(1.0f));
					c.mul(work, 8, reg(work, "wwww"), reg(color, "wwww"));
					c.mad(color, 7, source(input, this->depth_fog_->first, "xyzx", D3D10_SB_OPERAND_MODIFIER_NEG), reg(work, "wwww"), reg(color, "xyzx"));
				}
				else if (const auto fog = this->light_inputs_.find({"TEXCOORD", 26u}); fog != this->light_inputs_.end())
				{
					c.mad(color, 7, source(input, fog->second, "xyzx", D3D10_SB_OPERAND_MODIFIER_NEG), reg(color, "wwww"), reg(color, "xyzx"));
				}
			}

			void add_emission(std::vector<instruction_t>& out, const std::uint32_t color) const
			{
				const auto emission = this->targets_ + 3, brightness = this->work_;
				const auto scale = [this](const std::string& component) { return this->last_constant(component); };

				const auto scene = this->options_.scene_glow ? std::optional(detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, "xxxx",
					{code_buffer, *this->options_.scene_glow})) : std::nullopt;

				code c;
				if (!this->options_.over_gun && this->options_.blend && !this->options_.alpha_holds_glow && this->options_.glow_scale)
				{
					this->add_glow_cover(c, color, 8);
				}
				if (scene)
				{
					c.mul(brightness, 2, scale("xxxx"), this->options_.exposed_glow ? *scene : literal(1.0f));
					c.mul(brightness, 4, scale("yyyy"), *scene);
				}
				const auto full = scene ? reg(brightness, "yyyy") : scale("xxxx");
				const auto least = scene ? reg(brightness, "zzzz") : scale("yyyy");
				c.op(D3D10_SB_OPCODE_DP3, {dest(brightness, 1), reg(this->options_.only_emission ? emission : color, "xyzx"), literal(0.299f, 0.587f, 0.114f, 0.0f)});
				if (this->options_.only_emission)
				{
					c.mul(brightness, 1, reg(brightness, "xxxx"), full);
				}
				c.op(D3D10_SB_OPCODE_MAX, {dest(brightness, 1), reg(brightness, "xxxx"), least});
				c.op(D3D10_SB_OPCODE_MOVC, {dest(brightness, 1), reg(emission, "wwww"), reg(brightness, "xxxx"), full});
				c.mul(emission, 7, reg(emission, "xyzx"), reg(brightness, "xxxx"));
				if (this->options_.alpha_scales_glow)
				{
					c.mul(emission, 7, reg(emission, "xyzx"), this->options_.over_gun ? reg(this->cover_, "zzzz") : reg(color, "wwww"));
				}
				c.mul(brightness, 8, least, literal(white_level));
				c.op(D3D10_SB_OPCODE_MIN, {dest(emission, 7), reg(emission, "xyzx"), reg(brightness, "wwww")}); // the veil of H1 would show the rest
				if (this->options_.adds_glow && !this->options_.over_gun)
				{
					this->remove_fog_light(c, color, brightness);
					c.mov(color, 8, literal(0.0f));
				}
				if (this->depth_fog_ && !this->options_.no_fog)
				{
					c.op(D3D10_SB_OPCODE_MOV, {dest(brightness, 1), source(input, this->depth_fog_->second, "wwww")}, true);
					c.mul(emission, 7, reg(emission, "xyzx"), reg(brightness, "xxxx"));
				}
				for (const auto semantic : {16u, 25u})
				{
					if (const auto fog = this->light_inputs_.find({"TEXCOORD", semantic}); fog != this->light_inputs_.end() && !this->depth_fog_ && !this->options_.no_fog)
					{
						c.mul(emission, 7, reg(emission, "xyzx"), source(input, fog->second, "xyzx"));
					}
				}
				c.add(color, 7, reg(color, "xyzx"), reg(emission, "xyzx"));
				c.op(D3D10_SB_OPCODE_MAX, {dest(color, 7), reg(color, "xyzx"), literal(0.0f)}); // NaN becomes 0
				c.op(D3D10_SB_OPCODE_MIN, {dest(color, 7), reg(color, "xyzx"), literal(65504.0f)});
				c.op(D3D10_SB_OPCODE_MOV, {detail::create_operand(D3D10_SB_OPERAND_TYPE_OUTPUT, 15u, {0u}), reg(color, "xyzw")});
				out.insert(out.end(), c.list.begin(), c.list.end());
			}

			void remove_unused()
			{
				live_registers live;
				if (this->slots_.color)
				{
					live[this->targets_] = 15;
				}
				if (this->slots_.color && this->options_.transmission)
				{
					live[this->targets_ + 2] = 15;
				}
				if (this->slots_.normal)
				{
					live[this->targets_ + 1] = 15;
				}
				if (this->slots_.specular)
				{
					live[this->targets_ + 1] = 15;
					live[this->targets_ + 2] = 15;
				}
				if (this->slots_.occlusion)
				{
					live[this->targets_ + 2] |= 12;
				}
				if (this->options_.over_gun)
				{
					live[this->cover_] = 8;
				}
				if (this->adds_emission())
				{
					live[this->targets_ + 3] = 15;
					if (this->options_.scene_glow)
					{
						this->result_.code_constants.insert(*this->options_.scene_glow);
					}
				}

				if (this->options_.own_lobes)
				{
					live[this->targets_ + 3] = 15;
				}

				if (this->options_.screen_reflection)
				{
					live[this->targets_ + 4] = 15;
				}

				this->body_ = remove_dead_code(this->body_, live);
				for (auto& instruction : this->body_)
				{
					for (auto& operand : instruction.operands)
					{
						for_each_operand(operand, [this](operand_t& value)
						{
							if (value.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && index_of(value) == code_buffer)
							{
								this->result_.code_constants.insert(value.indices[1].value.uint32);
							}
						});
					}
				}
				this->reads_position_ = std::ranges::any_of(this->body_, [this](const instruction_t& instruction)
				{
					return this->reads_temp(instruction, this->position_);
				});
			}

			operand_t read_position()
			{
				for (auto& element : this->light_.get_signatures()[input_signature])
				{
					if (!is_name(element.name, "SV_Position"))
					{
						continue;
					}

					element.rw_mask = 15;
					auto& instructions = this->light_.get_instructions();
					const auto declared = std::ranges::find(instructions, D3D10_SB_OPCODE_DCL_INPUT_PS_SIV, [](const instruction_t& instruction) { return instruction.opcode.type; });
					if (declared == instructions.end())
					{
						index_of(this->position_declaration_.operands.at(0)) = element.register_;
						this->declarations_.insert(this->declarations_.begin(), this->position_declaration_);
					}
					else
					{
						declared->operands[0].components.mask = 15;
					}
					return source(input, element.register_, "xyzw");
				}

				throw std::runtime_error("the light shader has no position");
			}

			void split_pixel_parity() // BO3 writes one specular chroma per pixel
			{
				if (!this->reads_position_)
				{
					return;
				}

				if (this->options_.forward)
				{
					this->reads_position_ = false;
					this->inputs_code_.mov(this->position_, 15, this->options_.scene_position ? this->read_position() : literal(0.5f, 0.5f, 1.0f, 1.0f));
					return;
				}

				this->other_temps_ = this->end_;
				this->other_targets_ = this->other_temps_ + this->surface_temps_;
				this->other_position_ = this->other_targets_ + 4;
				this->end_ = this->other_position_ + 1;

				const auto block = this->find_parity_block();
				const auto is_temp = [this](const std::uint32_t index) { return index >= this->temps_ && index < this->inputs_; };
				const auto is_target = [this](const std::uint32_t index) { return index >= this->targets_ && index < this->work_; };

				std::set<std::uint32_t> shared;
				for (auto it = block; it != this->body_.end(); ++it)
				{
					auto copy = *it;
					for (auto& operand : copy.operands)
					{
						for_each_operand(operand, [&](operand_t& value)
						{
							auto& index = index_of(value);
							if (value.type != temp)
							{
								return;
							}

							if (is_temp(index))
							{
								shared.insert(index);
								index += this->other_temps_ - this->temps_;
							}
							else if (is_target(index))
							{
								shared.insert(index);
								index += this->other_targets_ - this->targets_;
							}
							else if (index == this->position_)
							{
								index = this->other_position_;
							}
						});
					}

					this->other_body_.push_back(copy);
				}

				code copies;
				for (const auto index : shared)
				{
					copies.mov(is_temp(index) ? index + this->other_temps_ - this->temps_ : index + this->other_targets_ - this->targets_, 15, reg(index, "xyzw"));
				}

				this->body_.insert(block, copies.list.begin(), copies.list.end());
				this->inputs_code_.mov(this->position_, 15, literal(0.5f, 0.5f, 0.0f, 1.0f));
				this->inputs_code_.mov(this->other_position_, 15, literal(1.5f, 0.5f, 0.0f, 1.0f));
			}

			std::optional<std::uint32_t> light_input(const std::string& name, const std::uint32_t index, const std::uint32_t mask)
			{
				const auto found = this->light_inputs_.find({name, index});
				if (found == this->light_inputs_.end())
				{
					return {};
				}

				this->input_masks_[found->second] |= mask;
				return found->second;
			}

			void write_input(const surface_input& element, const std::uint32_t to, const bool flat)
			{
				const auto put = [&](const std::uint32_t type, const std::uint32_t from, const std::string_view components)
				{
					for (auto i = 0u; i < components.size(); i++)
					{
						if (element.mask & (1u << (element.shift + i)))
						{
							this->inputs_code_.mov(to, 1u << (element.shift + i), source(type, from, std::string(4, components[i])));
						}
					}
				};
				const auto put_default = [&](const std::array<float, 4>& value)
				{
					for (auto i = 0u; element.shift + i < 4; i++)
					{
						if (element.mask & (1u << (element.shift + i)))
						{
							this->inputs_code_.mov(to, 1u << (element.shift + i), literal(value[i]));
						}
					}
				};

				const auto scratch = this->work_;
				const auto is_position = is_name(element.name, "OFFPOSITION") || (is_name(element.name, "TEXCOORD") && (element.index == 10 || (element.index == 9 && element.mask == 7)));
				if (is_name(element.name, "COLOR"))
				{
					const auto color = this->light_input("COLOR", 0, element.index ? 8 : 15);
					if (!color)
					{
						put_default({1.0f, 1.0f, 1.0f, 1.0f});
					}
					else if (element.index)
					{
						put(input, *color, "w");
					}
					else
					{
						this->inputs_code_.power(scratch, 7, source(input, *color, "xyzx", D3D10_SB_OPERAND_MODIFIER_ABS), 2.2f); // T7 vertex shader
						this->inputs_code_.mov(scratch, 8, source(input, *color, "wwww"));
						put(temp, scratch, "xyzw");
					}
				}
				else if (is_name(element.name, "TEXCOORD") && (element.index == 0 || (element.index == 9 && this->options_.layer_uv)))
				{
					if (const auto uv = this->light_input("TEXCOORD", 0, 3))
					{
						put(input, *uv, "xy");
						return;
					}

					const auto u = this->light_input("TEXCOORD", 1, 8); // models pack the coordinate
					const auto v = this->light_input("TEXCOORD", 5, 8);
					if (!u || !v)
					{
						throw std::runtime_error("the light shader has no texture coordinate");
					}
					this->inputs_code_.mov(scratch, 1, source(input, *u, "wwww"));
					this->inputs_code_.mov(scratch, 2, source(input, *v, "wwww"));
					put(temp, scratch, "xy");
				}
				else if (is_name(element.name, "TEXCOORD") && element.index <= 3)
				{
					const auto normal = this->light_input("TEXCOORD", 1, 7);
					const auto tangent = this->light_input("TEXCOORD", 2, 15);
					if (!normal || !tangent)
					{
						put_default({element.index == 2 ? 1.0f : 0.0f, element.index == 3 ? 1.0f : 0.0f, element.index == 1 ? 1.0f : 0.0f, 0.0f});
					}
					else if (element.index == 3)
					{
						this->inputs_code_.bitangent(scratch, *normal, *tangent);
						put(temp, scratch, "xyz");
					}
					else
					{
						put(input, element.index == 1 ? *normal : *tangent, "xyz");
					}
				}
				else if (is_name(element.name, "UVOFFSETS"))
				{
					put_default({}); // frac(instance origin * 0.1), 0 for the world
				}
				else if (is_position && this->light_input("TEXCOORD", 5, 7)) // from the eye
				{
					put(input, *this->light_input("TEXCOORD", 5, 7), "xyz");
				}
				else if (is_name(element.name, "TEXCOORD") && element.index == 9 && this->options_.falloff)
				{
					this->inputs_code_.mov(to, 3, this->last_constant("zwzz"));
				}
				else if ((is_name(element.name, "TEXCOORD") && element.index == 9 && this->options_.script_pair) || (flat && !this->options_.zero_buffers.empty()))
				{
					put_default({}); // not set by a script, or an index into a zero buffer
				}
				else if (is_position) // straight on, like the default normal
				{
					put_default({0.0f, 0.0f, -1.0f, 0.0f});
				}
				else if (!is_name(element.name, "SV_Position"))
				{
					throw std::runtime_error(std::format("no H1 value for the surface input {}{}", element.name, element.index));
				}
			}

			void write_resolved_normal() // G-buffer normal under a decal
			{
				const auto normal = this->light_input("TEXCOORD", 1, 7);
				if (!normal)
				{
					this->inputs_code_.mov(this->resolved_, 15, literal(0.5f, 0.5f, 0.001466f, 0.0f));
					return;
				}

				auto& c = this->inputs_code_;
				const auto dots = this->work_, axis = this->work_ + 1, turned = this->work_ + 2;
				const auto n = [&](const std::string& components) { return source(input, *normal, components); };
				for (const auto& [mask, sign] : std::initializer_list<std::pair<std::uint32_t, std::array<float, 3>>>{
					{1, {1.0f, 1.0f, 1.0f}}, {2, {1.0f, -1.0f, -1.0f}}, {4, {-1.0f, 1.0f, -1.0f}}, {8, {-1.0f, -1.0f, 1.0f}}})
				{
					c.op(D3D10_SB_OPCODE_DP3, {dest(dots, mask), n("xyzx"), literal(sign[0], sign[1], sign[2], 0.0f)});
				}

				c.mov(axis, 15, literal(1.0f, 1.0f, 1.0f, 0.0f));
				c.mov(turned, 1, reg(dots, "xxxx"));
				const auto pick = [&](const std::string& component, const std::array<float, 3>& sign, const float basis)
				{
					c.op(D3D10_SB_OPCODE_LT, {dest(turned, 2), reg(turned, "xxxx"), reg(dots, component)});
					c.op(D3D10_SB_OPCODE_MOVC, {dest(axis, 15), reg(turned, "yyyy"), literal(sign[0], sign[1], sign[2], basis / 3.0f), reg(axis, "xyzw")});
					c.op(D3D10_SB_OPCODE_MAX, {dest(turned, 1), reg(turned, "xxxx"), reg(dots, component)});
				};
				pick("yyyy", {1.0f, -1.0f, -1.0f}, 1.0f);
				pick("zzzz", {-1.0f, 1.0f, -1.0f}, 2.0f);
				pick("wwww", {-1.0f, -1.0f, 1.0f}, 3.0f);

				c.mul(turned, 7, n("xyzx"), reg(axis, "xyzx"));
				c.op(D3D10_SB_OPCODE_DP3, {dest(dots, 1), reg(turned, "xyzx"), literal(0.408248f, -0.816497f, 0.408248f, 0.0f)});
				c.op(D3D10_SB_OPCODE_DP3, {dest(dots, 2), reg(turned, "xyzx"), literal(-0.707107f, 0.0f, 0.707107f, 0.0f)});
				c.op(D3D10_SB_OPCODE_DP3, {dest(dots, 4), reg(turned, "xyzx"), literal(0.57735f, 0.57735f, 0.57735f, 0.0f)});
				c.add(dots, 4, reg(dots, "zzzz"), literal(1.0f));
				c.op(D3D10_SB_OPCODE_RSQ, {dest(dots, 4), reg(dots, "zzzz")});
				c.mul(dots, 3, reg(dots, "xyxx"), reg(dots, "zzzz"));
				c.mad(this->resolved_, 3, reg(dots, "xyxx"), literal(1.0f / 1.7f), literal(0.5f));
				c.mov(this->resolved_, 4, literal(0.001466f)); // 0 is no surface
				c.mov(this->resolved_, 8, reg(axis, "wwww"));
			}

			bool uses_resolved_normal() const
			{
				return this->options_.resolved_normal || !(this->options_.targets & 2) || !this->options_.writes_normal;
			}

			void write_missing_targets() // of a color only decal
			{
				if (!(this->options_.targets & 1))
				{
					this->inputs_code_.mov(this->targets_, 15, literal(0.0f));
				}
				if (!(this->options_.targets & 2))
				{
					this->inputs_code_.mov(this->targets_ + 1, 3, reg(this->resolved_, "xyxx"));
					this->inputs_code_.mov(this->targets_ + 1, 12, literal(0.0f, 0.0f, unknown_gloss, 1.0f));
				}
				if (!(this->options_.targets & 4))
				{
					this->inputs_code_.mov(this->targets_ + 2, 15, literal(dielectric_specular, 0.5f, 1.0f, 1.0f));
				}
			}

			void write_inputs()
			{
				if (this->options_.over_gun)
				{
					this->inputs_code_.mov(this->cover_, 8, literal(0.0f));
				}

				if (this->uses_resolved_normal())
				{
					this->write_resolved_normal();
				}

				this->write_missing_targets();

				for (const auto slot : this->read_inputs_)
				{
					for (const auto& element : this->surface_inputs_.at(slot))
					{
						this->write_input(element, this->inputs_ + slot, this->flat_inputs_.contains(slot));
					}
				}

				if (this->reads_face_)
				{
					auto& signature = this->light_.get_signatures()[input_signature];
					std::uint32_t slot = 0;
					for (const auto& element : signature)
					{
						slot = std::max(slot, element.register_ + 1);
					}

					signature.push_back({"SV_IsFrontFace", 0, 0, alys::shader::FFACE, alys::shader::format_uint, slot, 1, 1});
					index_of(this->face_declaration_.operands.at(0)) = slot;
					this->declarations_.insert(this->declarations_.begin(), this->face_declaration_);
					this->inputs_code_.mov(this->face_, 15, source(input, slot, "xxxx"));
				}
			}

			void decode_normal(const std::uint32_t target)
			{
				auto& c = this->decode_code_;
				const auto p = this->work_, n = this->work_ + 1, axis = this->work_ + 2;
				c.mad(p, 3, reg(target, "xyxx"), literal(1.7f), literal(-0.85f));
				c.op(D3D10_SB_OPCODE_DP2, {dest(p, 4), reg(p, "xyxx"), reg(p, "xyxx")});
				c.add(p, 8, negated(p, "zzzz"), literal(2.0f));
				c.op(D3D10_SB_OPCODE_MAX, {dest(p, 8), reg(p, "wwww"), literal(0.0f)});
				c.op(D3D10_SB_OPCODE_SQRT, {dest(p, 8), reg(p, "wwww")});
				c.mul(p, 3, reg(p, "xyxx"), reg(p, "wwww"));
				c.mul(p, 3, reg(p, "xyxx"), literal(0.408248f, 0.707107f, 0.0f, 0.0f));
				c.mad(p, 4, reg(p, "zzzz"), literal(-0.57735f), literal(0.57735f));
				c.add(n, 5, reg(p, "zzzz"), reg(p, "xxxx"));
				c.add(n, 1, reg(n, "xxxx"), negated(p, "yyyy"));
				c.add(n, 4, reg(n, "zzzz"), reg(p, "yyyy"));
				c.mad(n, 2, reg(p, "xxxx"), literal(-2.0f), reg(p, "zzzz"));

				if (!this->options_.decal || this->uses_resolved_normal())
				{
					c.mad(axis, 8, reg(this->options_.decal ? this->resolved_ : target, "wwww"), literal(3.0f), literal(0.5f));
					c.op(D3D10_SB_OPCODE_ROUND_NI, {dest(axis, 8), reg(axis, "wwww")});
					c.op(D3D10_SB_OPCODE_EQ, {dest(axis, 7), reg(axis, "wwww"), literal(1.0f, 2.0f, 3.0f, 0.0f)});
					const auto flip = [&](const std::uint32_t mask, const std::string& component, const std::string& a, const std::string& b)
					{
						c.op(D3D10_SB_OPCODE_OR, {dest(axis, 8), reg(axis, a), reg(axis, b)});
						c.op(D3D10_SB_OPCODE_MOVC, {dest(n, mask), reg(axis, "wwww"), negated(n, component), reg(n, component)});
					};
					flip(1, "xxxx", "yyyy", "zzzz");
					flip(2, "yyyy", "xxxx", "zzzz");
					flip(4, "zzzz", "xxxx", "yyyy");
				}

				c.op(D3D10_SB_OPCODE_DP3, {dest(n, 8), reg(n, "xyzx"), reg(n, "xyzx")});
				c.op(D3D10_SB_OPCODE_RSQ, {dest(n, 8), reg(n, "wwww")});
				c.mul(n, 7, reg(n, "xyzx"), reg(n, "wwww"));
			}

			void decode_colored_specular(const std::uint32_t target)
			{
				auto& c = this->decode_code_;
				const auto chroma = this->work_ + 2;
				if (this->reads_position_)
				{
					const auto other = this->other_targets_ + 2;
					c.mad(chroma, 1, reg(target, "yyyy"), literal(2.0f), literal(-1.0f));
					c.mad(chroma, 2, reg(other, "yyyy"), literal(2.0f), literal(-1.0f));
					c.mad(chroma, 4, reg(chroma, "yyyy"), literal(-0.5f), reg(target, "xxxx"));
					c.mad(target, 2, reg(chroma, "yyyy"), literal(0.5f), reg(target, "xxxx"));
					c.mad(target, 1, reg(chroma, "xxxx"), literal(0.5f), reg(chroma, "zzzz"));
					c.mad(target, 4, reg(chroma, "xxxx"), literal(-0.5f), reg(chroma, "zzzz"));
					c.op(D3D10_SB_OPCODE_MAX, {dest(target, 7), reg(target, "xyzx"), literal(0.0f)});
				}
				else
				{
					c.mov(target, 7, reg(target, "xxxx"));
				}
			}

			void decode_specular(const std::uint32_t target, const std::uint32_t gloss)
			{
				auto& c = this->decode_code_;
				const auto chroma = this->work_ + 2;
				if (this->options_.transmission)
				{
					c.mov(target, 4, literal(dielectric_specular)); // it held the occlusion
				}
				else
				{
					this->decode_colored_specular(target);
				}

				c.op(D3D10_SB_OPCODE_SQRT, {dest(target, 7), reg(target, "xyzx")});
				c.op(D3D10_SB_OPCODE_GE, {dest(chroma, 1), reg(gloss, "zzzz"), literal(0.5f)});
				c.op(D3D10_SB_OPCODE_MOVC, {dest(chroma, 1), reg(chroma, "xxxx"), literal(-0.5f), literal(-0.001466f)});
				c.add(chroma, 1, reg(chroma, "xxxx"), reg(gloss, "zzzz"));
				c.mul(target, 8, reg(chroma, "xxxx"), literal(2.009823f * 17.0f / 16.0f), true); // 2^(17 g) to 2^(16 g)
			}

			void project_normal(const std::uint32_t target, const std::uint32_t world_normal)
			{
				const auto vertex_normal = this->light_input("TEXCOORD", 1, 7);
				const auto vertex_tangent = this->light_input("TEXCOORD", 2, 15);
				if (!vertex_normal || !vertex_tangent)
				{
					throw std::runtime_error("the light shader has no tangent space");
				}

				auto& c = this->decode_code_;
				const auto bitangent = this->work_;
				c.bitangent(bitangent, *vertex_normal, *vertex_tangent);
				c.op(D3D10_SB_OPCODE_DP3, {dest(target, 1), reg(world_normal, "xyzx"), reg(bitangent, "xyzx")});
				c.op(D3D10_SB_OPCODE_DP3, {dest(target, 2), reg(world_normal, "xyzx"), source(input, *vertex_tangent, "xyzx")});
				c.mov(target, 12, literal(0.0f, 0.0f, 0.0f, 1.0f));
			}

			std::optional<instruction_t> find_texture_declaration(const std::uint32_t dimension)
			{
				for (const auto& instruction : this->light_.get_instructions())
				{
					if (instruction.opcode.type == D3D10_SB_OPCODE_DCL_RESOURCE && (instruction.opcode.controls & 0x1F) == dimension)
					{
						return instruction;
					}
				}

				return {};
			}

			void shade_model()
			{
				const auto view = this->light_input("TEXCOORD", 5, 7);
				const auto sun = this->options_.model_cloud && view ? find_model_sun(this->light_.get_instructions()) : std::nullopt;
				if (!sun)
				{
					return;
				}

				const auto& cloud = *this->options_.model_cloud;
				cloud_registers registers{this->cloud_, *view, detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, "xyzx", {code_buffer, this->options_.eye_row}), 0};
				if (cloud.has_image)
				{
					auto declaration = this->find_texture_declaration(D3D10_SB_RESOURCE_DIMENSION_TEXTURE2D); // the shadow map
					if (!declaration)
					{
						return;
					}

					registers.texture = this->take_slot(this->used_textures_, 128);
					index_of(declaration->operands[0]) = registers.texture;
					this->declarations_.push_back(*declaration);
					this->result_.cloud_texture = registers.texture;
					this->result_.code_constants.insert(this->options_.eye_row);
				}

				shade_model_sun(this->light_.get_instructions(), *sun, cloud, registers);
			}

			void use_surface_light()
			{
				if (this->options_.over_gun || this->bends_normal() || !this->slots_.normal || !this->slots_.specular || !this->light_inputs_.contains({"TEXCOORD", 5}))
				{
					return;
				}

				light_registers registers{this->resolved_ + 1, this->resolved_ + 2, this->resolved_ + 3, this->resolved_ + 4,
					this->resolved_ + 5, this->resolved_ + 6, this->resolved_ + 7, this->resolved_ + 8, *this->light_input("TEXCOORD", 5, 7),
					detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, "xyzx", {code_buffer, this->options_.eye_row}),
					this->options_.screen_reflection ? std::optional(this->targets_ + 4) : std::nullopt, {}, this->options_.map_probes, !this->options_.transmission};
				auto cube = this->options_.probe_fade ? this->find_texture_declaration(D3D10_SB_RESOURCE_DIMENSION_TEXTURECUBE) : std::nullopt;
				if (cube)
				{
					auto& fade = registers.fade.emplace(this->take_slot(this->used_textures_, 128), this->probe_fade_);
					for (auto i = 0u; i < probe_fade_rows; i++)
					{
						fade.planes.push_back(detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, "xyzw", {material_buffer, this->result_.constants_row + this->result_.constants_rows + i}));
					}
				}

				if (auto light = use_bo3_light(this->light_.get_instructions(), registers))
				{
					if (this->options_.map_probes)
					{
						this->result_.code_constants.insert(this->options_.eye_row);
					}

					this->light_.get_instructions() = std::move(*light);
					this->surface_light_ = registers;
					this->result_.has_bo3_light = true;
					if (cube)
					{
						index_of(cube->operands[0]) = registers.fade->texture;
						this->declarations_.push_back(*cube);
						this->result_.fade_texture = registers.fade->texture;
					}
				}
			}

			void write_reflection_limit(const std::uint32_t specular, const std::uint32_t facing) // 546f6b1eda, the cubes have it for N.V 0.5
			{
				auto& c = this->decode_code_;
				const auto limit = this->surface_light_->limit;
				c.mad(limit, 1, reg(specular, "wwww"), literal(-16.0f / 17.0f), literal(1.0f));
				c.mad(limit, 2, reg(limit, "xxxx"), literal(-10.0f), literal(6.85741f));
				c.mad(limit, 4, reg(limit, "xxxx"), literal(-50.397625f), literal(-5.0f));
				c.mad(limit, 4, reg(limit, "zzzz"), reg(limit, "xxxx"), literal(7.085f));
				c.op(D3D10_SB_OPCODE_EXP, {dest(limit, 6), reg(limit, "xyzw")});
				c.mul(limit, 6, reg(limit, "xyzw"), literal(0.0f, 9.13681f, 9.70809f, 0.0f));
				c.op(D3D10_SB_OPCODE_MAX, {dest(limit, 2), reg(limit, "yyyy"), reg(limit, "zzzz")});
				c.mul(limit, 1, reg(limit, "yyyy"), reg(facing, "yyyy"));
				c.mul(limit, 2, reg(limit, "yyyy"), literal(0.5f));
				c.op(D3D10_SB_OPCODE_MAX, {dest(limit, 3), reg(limit, "xyxx"), literal(1.26816f)});
			}

			void write_surface_light(const std::uint32_t specular, const std::uint32_t world_normal)
			{
				if (!this->surface_light_)
				{
					return;
				}

				auto& c = this->decode_code_;
				const auto brdf = this->surface_light_->brdf, surface = this->surface_light_->surface, scratch = this->surface_light_->scratch;
				const auto view = *this->light_input("TEXCOORD", 5, 7); // from the eye
				c.op(D3D10_SB_OPCODE_DP3, {dest(scratch, 1), source(input, view, "xyzx"), source(input, view, "xyzx")});
				c.op(D3D10_SB_OPCODE_RSQ, {dest(scratch, 1), reg(scratch, "xxxx")});
				c.op(D3D10_SB_OPCODE_DP3, {dest(scratch, 2), reg(world_normal, "xyzx"), source(input, view, "xyzx", D3D10_SB_OPERAND_MODIFIER_NEG)});
				c.mul(scratch, 2, reg(scratch, "yyyy"), reg(scratch, "xxxx"), true);
				c.mad(surface, 2, reg(scratch, "yyyy"), literal(-0.5f), literal(1.0f));

				c.mul(brdf, 1, reg(specular, "wwww"), literal(16.0f));
				c.op(D3D10_SB_OPCODE_EXP, {dest(brdf, 1), reg(brdf, "xxxx")});
				c.add(brdf, 1, reg(brdf, "xxxx"), literal(2.0f));
				c.op(D3D10_SB_OPCODE_DIV, {dest(brdf, 1), literal(2.0f), reg(brdf, "xxxx")});
				c.op(D3D10_SB_OPCODE_SQRT, {dest(brdf, 1), reg(brdf, "xxxx")});

				c.op(D3D10_SB_OPCODE_SQRT, {dest(scratch, 4), reg(brdf, "xxxx")});
				c.mad(scratch, 4, reg(scratch, "zzzz"), literal(0.5f), literal(0.5f));
				c.mul(scratch, 4, reg(scratch, "zzzz"), reg(scratch, "zzzz"));
				c.mul(brdf, 4, reg(scratch, "zzzz"), literal(0.5f * visibility_scale));
				c.add(brdf, 2, negated(brdf, "zzzz"), literal(visibility_scale));

				c.add(brdf, 8, reg(surface, "xxxx"), reg(scratch, "yyyy"));
				c.op(D3D10_SB_OPCODE_LOG, {dest(brdf, 8), reg(brdf, "wwww")});
				c.mul(brdf, 8, reg(brdf, "wwww"), reg(brdf, "xxxx"));
				c.op(D3D10_SB_OPCODE_EXP, {dest(brdf, 8), reg(brdf, "wwww")});
				c.add(brdf, 8, reg(brdf, "wwww"), reg(surface, "xxxx"));
				c.op(D3D10_SB_OPCODE_ADD, {dest(brdf, 8), reg(brdf, "wwww"), literal(-1.0f)}, true);
				c.mov(this->occlusion_, 15, literal(1.0f));
				if (this->options_.map_probes)
				{
					this->write_reflection_limit(specular, scratch);
				}

				c.mul(scratch, 7, reg(specular, "xyzx"), reg(specular, "xyzx")); // H1 takes the specular part from the diffuse light
				if (this->options_.decal || this->options_.blend)
				{
					c.mul(scratch, 7, reg(scratch, "xyzx"), reg(this->color_, "wwww"));
				}
				c.add(scratch, 7, negated(scratch, "xyzx"), literal(1.0f));
				c.op(D3D10_SB_OPCODE_MAX, {dest(scratch, 7), reg(scratch, "xyzx"), literal(1.0f / 1024.0f)});
				c.op(D3D10_SB_OPCODE_RSQ, {dest(scratch, 7), reg(scratch, "xyzx")});
				c.mul(this->color_, 7, reg(this->color_, "xyzx"), reg(scratch, "xyzx"));
			}

			void decode_forward()
			{
				auto& c = this->decode_code_;
				const auto albedo = this->targets_, normal = this->targets_ + 1, specular = this->targets_ + 2, world_normal = this->work_ + 1;
				c.op(D3D10_SB_OPCODE_MOV, {dest(albedo, 15), reg(albedo, "xyzw")}, true);
				c.op(D3D10_SB_OPCODE_SQRT, {dest(this->color_, 7), reg(albedo, "xyzx")});
				c.mov(this->color_, 8, reg(albedo, "wwww"));

				if (this->options_.specular_boost)
				{
					c.op(D3D10_SB_OPCODE_MAX, {dest(specular, 15), reg(specular, "xyzw"), literal(0.0f)});
				}
				else
				{
					c.op(D3D10_SB_OPCODE_MOV, {dest(specular, 15), reg(specular, "xyzw")}, true);
				}
				c.op(D3D10_SB_OPCODE_SQRT, {dest(specular, 15), reg(specular, "xyzw")});
				c.mov(this->occlusion_, 15, reg(specular, "wwww"));
				if (this->surface_light_)
				{
					c.mul(this->surface_light_->surface, 1, reg(specular, "wwww"), reg(specular, "wwww"));
				}
				c.mul(specular, 8, reg(normal, "wwww"), literal(17.0f / 16.0f), true); // 2^(17 g) to 2^(16 g)

				if (this->slots_.normal)
				{
					c.mov(world_normal, 7, reg(normal, "xyzx"));
					this->write_surface_light(specular, world_normal);
					this->project_normal(normal, world_normal);
				}
			}

			void replace_unwritten(const std::uint32_t normal, const std::uint32_t specular) // the write mask of BO3 keeps them out
			{
				auto& c = this->decode_code_;
				if (!this->options_.writes_normal)
				{
					c.mov(normal, 3, reg(this->resolved_, "xyxx"));
				}

				if (!this->options_.writes_gloss)
				{
					c.mov(normal, 4, literal(unknown_gloss));
				}

				if (!this->options_.writes_specular)
				{
					c.mov(specular, 3, literal(dielectric_specular, 0.5f, 0.0f, 0.0f));
					if (this->reads_position_)
					{
						c.mov(this->other_targets_ + 2, 3, literal(dielectric_specular, 0.5f, 0.0f, 0.0f));
					}
				}
			}

			void decode()
			{
				if (this->options_.forward)
				{
					this->decode_forward();
					return;
				}

				auto& c = this->decode_code_;
				const auto albedo = this->targets_, normal = this->targets_ + 1, specular = this->targets_ + 2;
				const auto store = [&](const std::uint32_t target)
				{
					c.op(D3D10_SB_OPCODE_MOV, {dest(target, 15), reg(target, "xyzw")}, true); // unorm targets, NaN to 0
				};
				for (const auto target : {albedo, normal, specular})
				{
					store(target);
				}
				if (this->reads_position_)
				{
					store(this->other_targets_ + 2);
				}

				if (this->darkens())
				{
					this->read_darkening();
				}

				if (this->options_.decal)
				{
					const auto unpremultiply = [&](const std::uint32_t target)
					{
						c.op(D3D10_SB_OPCODE_MAX, {dest(this->work_, 8), reg(target, "wwww"), literal(1.0f / 1024.0f)});
						c.op(D3D10_SB_OPCODE_DIV, {dest(target, 7), reg(target, "xyzx"), reg(this->work_, "wwww")});
					};
					for (const auto target : {albedo, normal, specular})
					{
						unpremultiply(target);
					}
					if (this->reads_position_)
					{
						unpremultiply(this->other_targets_ + 2);
					}
				}

				this->replace_unwritten(normal, specular);

				if (this->bends_normal())
				{
					c.mov(this->targets_ + 3, 1, reg(normal, "wwww"));
					this->read_typical_surface();
				}

				if (this->options_.transmission)
				{
					this->decode_colored_specular(specular);
					this->front_share_ = this->end_++;
					this->back_share_ = this->end_++;
					c.mov(this->front_share_, 7, reg(albedo, "xyzx"));
					c.add(albedo, 7, reg(albedo, "xyzx"), reg(specular, "xyzx"));
					c.op(D3D10_SB_OPCODE_MAX, {dest(this->back_share_, 7), reg(albedo, "xyzx"), literal(1.0f / 1024.0f)});
					c.op(D3D10_SB_OPCODE_DIV, {dest(this->front_share_, 7), reg(this->front_share_, "xyzx"), reg(this->back_share_, "xyzx")});
					c.op(D3D10_SB_OPCODE_DIV, {dest(this->back_share_, 7), reg(specular, "xyzx"), reg(this->back_share_, "xyzx")});
					if (!(this->options_.targets & 1))
					{
						c.mov(albedo, 8, reg(specular, "wwww"));
					}
					c.mov(specular, 7, literal(dielectric_specular));
				}

				if (this->options_.transmission || !this->options_.writes_occlusion)
				{
					c.mov(specular, 4, literal(1.0f));
				}

				c.op(D3D10_SB_OPCODE_MAX, {dest(this->color_, 7), reg(albedo, "xyzx"), literal(0.0f)});
				c.op(D3D10_SB_OPCODE_SQRT, {dest(this->color_, 7), reg(this->color_, "xyzx")});
				c.mov(this->color_, 8, reg(albedo, "wwww"));

				if (this->surface_light_)
				{
					c.op(D3D10_SB_OPCODE_MAX, {dest(this->surface_light_->surface, 1), reg(specular, "zzzz"), literal(0.0f)});
				}

				if (this->slots_.occlusion)
				{
					c.op(D3D10_SB_OPCODE_MAX, {dest(this->occlusion_, 15), reg(specular, "zzzz"), literal(0.0f)});
					c.op(D3D10_SB_OPCODE_SQRT, {dest(this->occlusion_, 15), reg(this->occlusion_, "xyzw")});
				}

				if (this->slots_.normal)
				{
					this->decode_normal(normal);
					if (this->slots_.specular)
					{
						this->decode_specular(specular, normal);
						this->write_surface_light(specular, this->work_ + 1);
					}

					this->project_normal(normal, this->work_ + 1);
				}
			}

			static bool reads_scalar(const operand_t& operand, const operand_t& scalar)
			{
				const auto& components = operand.components;
				const auto count = components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE ? 1u : 4u;
				const auto component = static_cast<std::uint32_t>(std::countr_zero(static_cast<std::uint32_t>(scalar.components.mask)));
				return operand.type == temp && operand.indices[0].value.uint32 == scalar.indices[0].value.uint32
					&& std::all_of(components.names, components.names + count, [&](const auto name) { return name == component; });
			}

			static std::size_t find_diffuse_light(const std::vector<instruction_t>& light, const std::size_t dot)
			{
				const auto& scalar = light[dot].operands[0];
				auto found = light.size();
				auto is_specular = false;
				for (auto i = dot + 1; i < light.size(); i++)
				{
					const auto& operands = light[i].operands;
					if (light[i].opcode.type == D3D10_SB_OPCODE_MUL && reads_scalar(operands[1], scalar))
					{
						const auto is_color = std::popcount(static_cast<std::uint32_t>(operands[0].components.mask)) == 3;
						if (is_color && operands[2].type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER)
						{
							return i;
						}
						is_specular |= reads_scalar(operands[2], scalar);
						found = is_color && found == light.size() ? i : found;
					}

					const auto overwrites = !operands.empty() && operands[0].type == temp && operands[0].indices[0].value.uint32 == scalar.indices[0].value.uint32
						&& (operands[0].components.mask & scalar.components.mask);
					if (overwrites)
					{
						break;
					}
				}

				return is_specular ? light.size() : found;
			}

			void split_transmitted_light(std::vector<instruction_t>& light) // BO3 lights the scatter color from behind
			{
				for (std::size_t i = 0; i < light.size(); i++)
				{
					if (light[i].opcode.type != D3D10_SB_OPCODE_DP3 || !(light[i].opcode.controls & saturate_control))
					{
						continue;
					}

					const auto diffuse = find_diffuse_light(light, i);
					if (diffuse == light.size())
					{
						continue;
					}

					const auto share = this->end_++;
					const auto to_color = light[diffuse].operands[0], color = light[diffuse].operands[2];
					auto shared = reg(share, "xyzx");
					shared.components = color.components;

					code split, facing;
					split.mul(share, 7, reg(this->front_share_, "xyzx"), light[diffuse].operands[1]);
					split.mad(share, 7, reg(this->back_share_, "xyzx"), reg(share, "wwww"), reg(share, "xyzx"));
					split.op(D3D10_SB_OPCODE_MUL, {to_color, shared, color});
					facing.op(D3D10_SB_OPCODE_DP3, {dest(share, 8), light[i].operands[1], light[i].operands[2]});
					facing.op(D3D10_SB_OPCODE_MOV, {dest(share, 8), negated(share, "wwww")}, true);

					light.erase(light.begin() + diffuse);
					light.insert(light.begin() + diffuse, split.list.begin(), split.list.end());
					light.insert(light.begin() + i, facing.list.begin(), facing.list.end());
					i += facing.list.size();
				}
			}

			std::optional<std::uint32_t> replacement(const std::uint32_t slot) const
			{
				if (slot == this->slots_.color)
				{
					return this->color_;
				}
				if (slot == this->slots_.normal)
				{
					return this->targets_ + 1;
				}
				if (slot == this->slots_.specular)
				{
					return this->targets_ + 2;
				}
				if (slot == this->slots_.occlusion)
				{
					return this->occlusion_;
				}

				return {};
			}

			void replace_samples(instruction_t& instruction) const
			{
				for (auto& operand : instruction.operands)
				{
					if (operand.type != D3D10_SB_OPERAND_TYPE_RESOURCE)
					{
						continue;
					}

					const auto value = this->replacement(operand.indices[0].value.uint32);
					if (!value)
					{
						return;
					}

					if (instruction.opcode.type != D3D10_SB_OPCODE_SAMPLE)
					{
						throw std::runtime_error("the light shader reads a material texture without a plain sample");
					}

					auto from = operand;
					from.type = temp;
					index_of(from) = *value;
					instruction = make(D3D10_SB_OPCODE_MOV, {instruction.operands[0], from});
					return;
				}
			}

			bool cover_sample(const instruction_t& instruction, std::vector<instruction_t>& out) const
			{
				const auto texture = std::ranges::find_if(instruction.operands, [this](const operand_t& operand)
				{
					return operand.type == D3D10_SB_OPERAND_TYPE_RESOURCE && this->replacement(operand.indices[0].value.uint32);
				});
				if (texture == instruction.operands.end())
				{
					return false;
				}
				if (instruction.opcode.type != D3D10_SB_OPCODE_SAMPLE)
				{
					throw std::runtime_error("the light shader reads a material texture without a plain sample");
				}

				const auto slot = texture->indices[0].value.uint32;
				if (slot == this->slots_.occlusion)
				{
					out.push_back(instruction);
					return true;
				}

				const auto mask = instruction.operands[0].components.mask;
				auto squared = 0u; // colors are stored as square roots
				for (auto i = 0u; i < 4 && slot != this->slots_.normal; i++)
				{
					squared |= texture->components.names[i] != D3D10_SB_4_COMPONENT_W ? mask & (1u << i) : 0;
				}
				const auto plain = slot == this->slots_.color ? 0 : mask & ~squared;

				auto camo = *texture;
				camo.type = temp;
				index_of(camo) = *this->replacement(slot);
				const auto gun = this->gun_, added = this->gun_ + 1;

				auto sample = instruction;
				sample.operands[0] = dest(gun, mask);
				code c;
				c.list.push_back(sample);
				if (squared)
				{
					c.mul(gun, squared, reg(gun, "xyzw"), reg(gun, "xyzw"));
					c.mul(gun, squared, reg(gun, "xyzw"), reg(this->cover_, "yyyy"));
					c.mul(added, squared, camo, camo);
					c.mad(gun, squared, reg(added, "xyzw"), reg(this->cover_, "xxxx"), reg(gun, "xyzw"));
					c.op(D3D10_SB_OPCODE_SQRT, {dest(gun, squared), reg(gun, "xyzw")});
				}
				if (plain)
				{
					c.add(added, plain, camo, negated(gun, "xyzw"));
					c.mad(gun, plain, reg(added, "xyzw"), reg(this->cover_, "xxxx"), reg(gun, "xyzw"));
				}
				c.op(D3D10_SB_OPCODE_MOV, {instruction.operands[0], reg(gun, "xyzw")});
				out.insert(out.end(), c.list.begin(), c.list.end());
				return true;
			}

			void replace_vertex_color(instruction_t& instruction) const
			{
				const auto color = this->light_inputs_.find({"COLOR", 0});
				if (color == this->light_inputs_.end())
				{
					return;
				}

				for (auto i = 1u; i < instruction.operands.size(); i++)
				{
					auto& operand = instruction.operands[i];
					if (operand.type == input && operand.indices[0].value.uint32 == color->second)
					{
						operand = literal(1.0f);
					}
				}
			}

			void keep_diffuse_positive(instruction_t& instruction) const // 1 - specular
			{
				if (instruction.opcode.type != D3D10_SB_OPCODE_MAD || instruction.operands[3].type != D3D10_SB_OPERAND_TYPE_IMMEDIATE32
					|| instruction.operands[1].extensions.empty() || (instruction.operands[0].components.mask & 7) != 7)
				{
					return;
				}

				const auto& value = instruction.operands[3];
				if (std::ranges::all_of(std::array{0, 1, 2}, [&](const int i) { return value.immediate_values[i].float32 == 1.0f; }))
				{
					instruction = make(D3D10_SB_OPCODE_MAD, instruction.operands, true);
				}
			}

			void remove_background(instruction_t& instruction) const // of an additive surface
			{
				const auto writes_alpha = !instruction.operands.empty() && instruction.operands[0].type == D3D10_SB_OPERAND_TYPE_OUTPUT
					&& instruction.operands[0].components.mask == 8;
				if (writes_alpha)
				{
					instruction = make(D3D10_SB_OPCODE_MOV, {instruction.operands[0], literal(0.0f)});
					return;
				}

				for (const auto semantic : {17u, this->depth_fog_ ? 25u : 26u})
				{
					const auto fog = this->light_inputs_.find({"TEXCOORD", semantic});
					for (auto i = 1u; fog != this->light_inputs_.end() && i < instruction.operands.size(); i++)
					{
						auto& operand = instruction.operands[i];
						if (operand.type == input && operand.indices[0].value.uint32 == fog->second)
						{
							operand = literal(0.0f);
						}
					}
				}
			}

			void declare_inputs(std::vector<instruction_t>& out)
			{
				for (auto& instruction : out)
				{
					if (instruction.opcode.type != D3D10_SB_OPCODE_DCL_INPUT_PS)
					{
						continue;
					}

					const auto needed = this->input_masks_.find(declared_slot(instruction));
					if (needed != this->input_masks_.end())
					{
						instruction.operands[0].components.mask |= needed->second;
						this->input_masks_.erase(needed);
					}
				}

				for (const auto& [slot, mask] : this->input_masks_)
				{
					auto instruction = make(D3D10_SB_OPCODE_DCL_INPUT_PS, {detail::create_operand(input, mask, {slot})});
					instruction.opcode.controls = D3D10_SB_INTERPOLATION_LINEAR_CENTROID;
					out.push_back(instruction);
				}
			}

			static bool is_reflected_light(const std::vector<instruction_t>& light, const std::size_t first) // N.H, its lobe
			{
				constexpr std::array<std::uint32_t, 6> opcodes{D3D10_SB_OPCODE_DP3, D3D10_SB_OPCODE_MUL, D3D10_SB_OPCODE_MAD, D3D10_SB_OPCODE_MAD, D3D10_SB_OPCODE_MUL, D3D10_SB_OPCODE_DIV};
				return first + opcodes.size() <= light.size() && std::ranges::equal(opcodes, std::span(light).subspan(first, opcodes.size()), {}, {},
					[](const instruction_t& instruction) { return instruction.opcode.type; }) && light[first + 5].operands[1].type == temp;
			}

			static bool is_result(const operand_t& operand, const operand_t& result)
			{
				return operand.type == temp && operand.indices[0].value.uint32 == result.indices[0].value.uint32
					&& result.components.mask == 1u << operand.components.names[0];
			}

			static void remove_visibility(std::vector<instruction_t>& light, const std::size_t lobe)
			{
				const auto& result = light[lobe].operands[0];
				for (auto i = lobe + 1; i < light.size(); i++)
				{
					const auto& product = light[i];
					if (product.opcode.type != D3D10_SB_OPCODE_MUL || (!is_result(product.operands[1], result) && !is_result(product.operands[2], result)))
					{
						continue;
					}

					const auto& visibility = product.operands[is_result(product.operands[1], result) ? 2 : 1];
					for (auto j = i; j-- > 0;)
					{
						if (light[j].opcode.type == D3D11_SB_OPCODE_RCP && is_result(visibility, light[j].operands[0]))
						{
							light[j] = make(D3D10_SB_OPCODE_MOV, {light[j].operands[0], literal(1.0f)});
							return;
						}
					}
					break;
				}

				throw std::runtime_error("a reflected light has no visibility");
			}

			void use_own_lobes(std::vector<instruction_t>& light) // bd5193e3b2: lobes * N.H / (4 V.H), Fresnel of N.V
			{
				const auto lobes = this->targets_ + 3, dots = this->end_, work = this->end_ + 1;
				const auto view = this->light_input("TEXCOORD", 5, 7); // from the eye
				for (std::size_t i = 0; i < light.size(); i++)
				{
					if (!is_reflected_light(light, i))
					{
						continue;
					}

					const auto normal = light[i].operands[1], half = light[i].operands[2];
					code c;
					c.op(D3D10_SB_OPCODE_DP3, {dest(work, 1), source(input, view.value(), "xyzx"), source(input, *view, "xyzx")});
					c.op(D3D10_SB_OPCODE_RSQ, {dest(work, 1), reg(work, "xxxx")});
					c.op(D3D10_SB_OPCODE_DP3, {dest(dots, 1), half, source(input, *view, "xyzx", D3D10_SB_OPERAND_MODIFIER_NEG)});
					c.op(D3D10_SB_OPCODE_DP3, {dest(dots, 2), normal, source(input, *view, "xyzx", D3D10_SB_OPERAND_MODIFIER_NEG)});
					c.mul(dots, 3, reg(dots, "xyxx"), reg(work, "xxxx"), true);
					c.op(D3D10_SB_OPCODE_DP3, {dest(dots, 4), normal, half}, true);

					c.add(work, 3, literal(1.0f), negated(dots, "xyxx"));
					c.mul(work, 12, reg(work, "xxxy"), reg(work, "xxxy"));
					c.mul(work, 12, reg(work, "xxzw"), reg(work, "xxzw"));
					c.mul(work, 3, reg(work, "xyxx"), reg(work, "zwzz"));
					c.mul(work, 4, reg(this->color_, "wwww"), reg(this->color_, "wwww")); // edge of the H1 Fresnel: m + a * (m + 1)
					c.op(D3D10_SB_OPCODE_DIV, {dest(work, 4), literal(0.6f), reg(work, "zzzz")});
					c.op(D3D10_SB_OPCODE_MIN, {dest(work, 4), reg(work, "zzzz"), literal(1.0f)});
					c.add(work, 8, reg(this->color_, "wwww"), literal(1.0f));
					c.mad(work, 4, reg(work, "zzzz"), reg(work, "wwww"), reg(this->color_, "wwww"));
					c.mad(work, 4, reg(work, "zzzz"), reg(this->color_, "wwww"), literal(-0.02f));
					c.mad(work, 1, reg(work, "xxxx"), reg(work, "zzzz"), literal(0.02f));
					c.mad(work, 2, reg(work, "yyyy"), literal(0.98f), literal(0.02f));
					c.op(D3D10_SB_OPCODE_DIV, {dest(dots, 8), reg(work, "yyyy"), reg(work, "xxxx")});

					c.mul(work, 4, reg(dots, "zzzz"), reg(dots, "zzzz"));
					c.add(work, 3, reg(lobes, "xyxx"), literal(-1.0f));
					c.mad(work, 3, reg(work, "zzzz"), reg(work, "xyxx"), literal(1.0f));
					c.mul(work, 3, reg(work, "xyxx"), reg(work, "xyxx"));
					c.op(D3D10_SB_OPCODE_MAX, {dest(work, 3), reg(work, "xyxx"), literal(1e-12f)});
					c.op(D3D10_SB_OPCODE_DIV, {dest(work, 3), reg(lobes, "xyxx"), reg(work, "xyxx")});
					c.op(D3D10_SB_OPCODE_DP2, {dest(work, 1), reg(work, "xyxx"), reg(lobes, "zwzz")});
					c.mul(work, 1, reg(work, "xxxx"), reg(dots, "zzzz"));
					c.mul(work, 1, reg(work, "xxxx"), reg(dots, "wwww"));
					c.op(D3D10_SB_OPCODE_MAX, {dest(dots, 1), reg(dots, "xxxx"), literal(1e-4f)});
					c.mul(dots, 1, reg(dots, "xxxx"), literal(4.0f));
					c.op(D3D10_SB_OPCODE_DIV, {dest(work, 1), reg(work, "xxxx"), reg(dots, "xxxx")});

					remove_visibility(light, i + 5);
					light[i + 5] = make(D3D10_SB_OPCODE_MOV, {light[i + 5].operands[0], reg(work, "xxxx")});
					light.insert(light.begin() + i, c.list.begin(), c.list.end());
					i += c.list.size() + 5;
				}
				this->end_ += 2;
			}

			void assemble()
			{
				auto& light = this->light_.get_instructions();
				if (this->options_.own_lobes)
				{
					this->use_own_lobes(light);
				}

				if (this->options_.transmission)
				{
					this->split_transmitted_light(light);
				}

				for (auto& element : this->light_.get_signature(input_signature))
				{
					if (const auto needed = this->input_masks_.find(element.register_); needed != this->input_masks_.end())
					{
						if (needed->second & ~static_cast<std::uint32_t>(element.mask))
						{
							throw std::runtime_error(std::format("the light shader input {}{} is too narrow", element.name, element.semantic_index));
						}
						element.rw_mask |= static_cast<std::uint8_t>(needed->second);
					}
				}

				std::vector<instruction_t> out;
				std::size_t at = 0;
				auto declares_material_buffer = false;
				const auto material_rows = this->result_.constants_row + this->result_.constants_rows + (this->result_.fade_texture ? probe_fade_rows : 0);
				auto declares_code_buffer = false;
				const auto code_rows = this->result_.code_constants.empty() ? 0 : *this->result_.code_constants.rbegin() + 1;
				std::optional<instruction_t> temps;
				for (; at < light.size() && is_declaration(light[at].opcode.type); at++)
				{
					auto instruction = light[at];
					switch (instruction.opcode.type)
					{
					case D3D10_SB_OPCODE_DCL_RESOURCE:
						if (!this->options_.over_gun && this->is_material_slot(declared_slot(instruction)))
						{
							continue;
						}
						break;
					case D3D10_SB_OPCODE_DCL_SAMPLER:
						if (!this->light_samplers_.contains(declared_slot(instruction)))
						{
							continue;
						}
						break;
					case D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER:
						if (declared_slot(instruction) == material_buffer)
						{
							declares_material_buffer = true;
							instruction.operands[0].indices[1].value.uint32 = material_rows;
						}
						if (declared_slot(instruction) == code_buffer)
						{
							declares_code_buffer = true;
							auto& rows = instruction.operands[0].indices[1].value.uint32;
							rows = std::max(rows, code_rows);
						}
						break;
					case D3D10_SB_OPCODE_DCL_TEMPS:
						temps = instruction;
						continue;
					default:
						break;
					}

					out.push_back(instruction);
				}

				if (!declares_material_buffer && material_rows > this->result_.constants_row)
				{
					out.push_back(make(D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER,
						{detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, "xyzw", {material_buffer, material_rows})}));
				}

				if (!declares_code_buffer && code_rows)
				{
					out.push_back(make(D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER,
						{detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, "xyzw", {code_buffer, code_rows})}));
				}

				this->declare_inputs(out);
				out.insert(out.end(), this->declarations_.begin(), this->declarations_.end());
				if (!temps)
				{
					operand_t count{};
					count.custom.is_custom = true;
					temps = make(D3D10_SB_OPCODE_DCL_TEMPS, {count});
				}
				const auto final_color = this->end_;
				const auto keeps_color = this->adds_emission() || this->darkens() || this->bends_normal();
				temps->operands[0].custom.u.value = this->end_ + (this->bends_normal() ? 2 : keeps_color ? 1 : 0);
				out.push_back(*temps);

				for (const auto* part : {&this->inputs_code_.list, &this->body_, &this->other_body_, &this->decode_code_.list})
				{
					out.insert(out.end(), part->begin(), part->end());
				}

				const auto light_begin = at;
				auto is_flat = false;
				for (; at < light.size(); at++)
				{
					auto instruction = light[at];
					if (keeps_color)
					{
						if (instruction.opcode.type == D3D10_SB_OPCODE_RET && this->bends_normal())
						{
							if (!is_flat && !this->options_.single_light)
							{
								is_flat = true;
								out.push_back(make(D3D10_SB_OPCODE_MOV, {dest(final_color + 1, 15), reg(final_color, "xyzw")}));
								out.push_back(make(D3D10_SB_OPCODE_MOV, {dest(this->targets_ + 1, 15), literal(0.0f, 0.0f, 0.0f, 1.0f)}));
								out.push_back(make(D3D10_SB_OPCODE_MOV, {dest(this->occlusion_, 15), literal(1.0f)}));
								at = light_begin - 1;
								continue;
							}
							this->scale_light(out, final_color, final_color + 1);
						}
						else if (instruction.opcode.type == D3D10_SB_OPCODE_RET)
						{
							this->adds_emission() ? this->add_emission(out, final_color) : this->darken(out, final_color);
						}
						if ((this->options_.only_emission || this->options_.blend) && instruction.opcode.type == D3D10_SB_OPCODE_DISCARD)
						{
							continue; // glows with alpha 0
						}
						for (auto& operand : instruction.operands)
						{
							if (operand.type == D3D10_SB_OPERAND_TYPE_OUTPUT && index_of(operand) == 0)
							{
								operand.type = temp;
								index_of(operand) = final_color;
							}
						}
					}
					if (this->options_.over_gun && this->cover_sample(instruction, out))
					{
						continue;
					}
					this->replace_samples(instruction);
					this->replace_vertex_color(instruction);
					if (this->options_.specular_boost)
					{
						this->keep_diffuse_positive(instruction);
					}
					if (this->options_.additive)
					{
						this->remove_background(instruction);
					}
					out.push_back(instruction);
				}

				light = std::move(out);
			}
		};
	}

	bool discards(const std::string& program)
	{
		return std::ranges::any_of(shader_object::parse(program).get_instructions(), [](const instruction_t& instruction)
		{
			return instruction.opcode.type == D3D10_SB_OPCODE_DISCARD;
		});
	}

	bool has_transmission(const std::string& program)
	{
		return std::ranges::any_of(shader_object::parse(program).get_instructions(), [](const instruction_t& instruction)
		{
			if (instruction.opcode.type != D3D10_SB_OPCODE_MOV || instruction.operands[0].type != D3D10_SB_OPERAND_TYPE_OUTPUT
				|| instruction.operands[0].indices[0].value.uint32 != 2 || !(instruction.operands[0].components.mask & 8))
			{
				return false;
			}

			const auto& value = instruction.operands[1];
			const auto alpha = value.immediate_values[value.components.type == D3D10_SB_OPERAND_1_COMPONENT ? 0 : 3].float32;
			return value.type == D3D10_SB_OPERAND_TYPE_IMMEDIATE32 && std::fabs(alpha - transmission_model) < 0.01f;
		});
	}

	result join(const std::string& surface, const std::string& light, const light_slots& slots, const options& opt)
	{
		return joiner(surface, light, slots, opt).run();
	}
}
