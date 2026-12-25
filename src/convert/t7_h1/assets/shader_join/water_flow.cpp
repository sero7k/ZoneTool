#include <std_include.hpp>
#include "water_flow.hpp"

#include <shader-tool/shader.hpp>
#include <t7_iw7/shader_eval.hpp>

namespace zonetool::t7::converter::h1::shader_join
{
	namespace
	{
		namespace shader_eval = zonetool::t7::converter::iw7::shader_eval;
		namespace detail = alys::shader::detail;
		using alys::shader::shader_object;
		using detail::instruction_t;
		using detail::operand_t;

		enum binding_type : std::uint32_t
		{
			binding_buffer = 0,
			binding_texture = 2,
			binding_sampler = 3,
		};

		bool is_declaration(const instruction_t& instruction)
		{
			const auto opcode = instruction.opcode.type;
			return (opcode >= D3D10_SB_OPCODE_DCL_RESOURCE && opcode <= D3D10_SB_OPCODE_DCL_GLOBAL_FLAGS)
				|| (opcode >= D3D11_SB_OPCODE_DCL_STREAM && opcode <= D3D11_SB_OPCODE_DCL_RESOURCE_STRUCTURED) || opcode == D3D10_SB_OPCODE_CUSTOMDATA;
		}

		bool is_flow_begin(const std::uint32_t opcode)
		{
			return opcode == D3D10_SB_OPCODE_IF || opcode == D3D10_SB_OPCODE_LOOP || opcode == D3D10_SB_OPCODE_SWITCH;
		}

		bool is_flow_end(const std::uint32_t opcode)
		{
			return opcode == D3D10_SB_OPCODE_ENDIF || opcode == D3D10_SB_OPCODE_ENDLOOP || opcode == D3D10_SB_OPCODE_ENDSWITCH;
		}

		std::uint32_t get_index(const operand_t& operand)
		{
			return operand.indices[0].value.uint32;
		}

		operand_t negate(operand_t operand)
		{
			operand.extensions.push_back({D3D10_SB_EXTENDED_OPERAND_MODIFIER, static_cast<std::uint8_t>(D3D10_SB_OPERAND_MODIFIER_NEG), 0, 0});
			return operand;
		}

		operand_t literal(const float x, const float y, const float z, const float w)
		{
			return detail::create_literal_operand(x, y, z, w);
		}

		operand_t literal(const float value)
		{
			return literal(value, value, value, value);
		}

		operand_t read(const std::uint32_t index, const std::string& components)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, components, {index});
		}

		operand_t write(const std::uint32_t index, const std::uint32_t mask)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_TEMP, mask, {index});
		}

		operand_t target(const std::uint32_t index, const std::uint32_t mask)
		{
			return detail::create_operand(D3D10_SB_OPERAND_TYPE_OUTPUT, mask, {index});
		}

		class water_shader
		{
		public:
			explicit water_shader(const std::string& program)
				: shader_(shader_object::parse(program)), source_(shader_eval::program::parse(reinterpret_cast<const std::uint8_t*>(program.data()), program.size()))
			{
				for (const auto& instruction : this->shader_.get_instructions())
				{
					(is_declaration(instruction) ? this->declarations_ : this->body_).push_back(instruction);
				}
			}

			std::uint32_t add_temp()
			{
				return this->temps().operands[0].custom.u.value++;
			}

			void op(const std::uint32_t opcode, std::vector<operand_t> operands, const bool saturate = false)
			{
				auto instruction = detail::create_instruction(opcode);
				instruction.opcode.controls |= saturate ? 1u << (13 - 11) : 0u;
				instruction.operands = std::move(operands);
				this->body_.push_back(std::move(instruction));
			}

			void if_nonzero(const operand_t& value)
			{
				this->op(D3D10_SB_OPCODE_IF, {value});
				this->body_.back().opcode.controls |= 1u << (18 - 11);
			}

			void sample(const std::uint32_t to, const std::uint32_t mask, const operand_t& uv, const char* texture, const std::string& components, const char* sampler)
			{
				auto state = detail::create_operand(D3D10_SB_OPERAND_TYPE_SAMPLER, 0u, {this->find_slot(sampler, binding_sampler)});
				state.components.type = D3D10_SB_OPERAND_0_COMPONENT;
				this->op(D3D10_SB_OPCODE_SAMPLE, {write(to, mask), uv, detail::create_operand(D3D10_SB_OPERAND_TYPE_RESOURCE, components, {this->find_slot(texture, binding_texture)}), state});
			}

			operand_t texture(const char* name) const
			{
				return detail::create_operand(D3D10_SB_OPERAND_TYPE_RESOURCE, "xyzw", {this->find_slot(name, binding_texture)});
			}

			operand_t constant(const char* name, std::string components, const char* buffer = "$Globals") const
			{
				const auto* desc = this->source_->find_cbuffer(buffer);
				for (auto i = 0u; desc && i < desc->variables.size(); i++)
				{
					const auto& variable = desc->variables[i];
					if (variable.name != name)
					{
						continue;
					}

					for (auto& component : components)
					{
						component = "xyzw"[std::string_view("xyzw").find(component) + variable.offset % 16 / 4];
					}
					return detail::create_operand(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, components,
						{this->find_slot(buffer, binding_buffer), variable.offset / 16});
				}

				throw std::runtime_error(std::format("the water shader has no constant \"{}\"", name));
			}

			operand_t scene(const char* name, const std::string& components) const
			{
				return this->constant(name, components, "PerSceneConsts");
			}

			operand_t input(const char* semantic, const std::uint32_t index, std::string components) const
			{
				const auto* element = this->source_->find_input(semantic, index);
				if (!element)
				{
					throw std::runtime_error(std::format("the water shader has no input {}{}", semantic, index));
				}

				for (auto& component : components)
				{
					component = "xyzw"[std::string_view("xyzw").find(component) + std::countr_zero(element->mask)];
				}
				return detail::create_operand(D3D10_SB_OPERAND_TYPE_INPUT, components, {element->reg});
			}

			std::uint32_t keep_normal() // the forward decals come before it, the light after it
			{
				const auto face = get_index(this->input("SV_IsFrontFace", 0, "x"));
				const auto globals = this->find_slot("$Globals", binding_buffer);
				auto first = this->body_.end();
				auto depth = 0;
				for (auto it = this->body_.begin(); it != this->body_.end(); ++it)
				{
					depth += is_flow_begin(it->opcode.type) ? 1 : is_flow_end(it->opcode.type) ? -1 : 0;
					if (depth != 0)
					{
						continue;
					}

					const auto reads = [&](const std::uint32_t type, const std::uint32_t index)
					{
						return std::ranges::any_of(it->operands, [&](const operand_t& operand) { return operand.type == type && get_index(operand) == index; });
					};
					if (first == this->body_.end() && reads(D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, globals))
					{
						first = it;
					}
					if (first != this->body_.end() && it->opcode.type == D3D10_SB_OPCODE_MOVC && reads(D3D10_SB_OPERAND_TYPE_INPUT, face))
					{
						const auto normal = this->add_temp();
						const auto value = read(get_index(it->operands[0]), "xyzx");
						this->rest_.assign(it + 1, this->body_.end());
						this->body_ = {first, it + 1};
						this->op(D3D10_SB_OPCODE_MOV, {write(normal, 7), value});
						return normal;
					}
				}

				throw std::runtime_error("the water shader has no normal");
			}

			bool has_texture(const char* name) const
			{
				return this->source_->find_binding(name, binding_texture) != nullptr;
			}

			std::uint32_t keep_flow_color() // the block between the light loops and the product with the tint
			{
				const auto tint = this->constant("decalTint", "xyzw");
				auto first = this->rest_.begin();
				auto depth = 0;
				for (auto it = this->rest_.begin(); it != this->rest_.end(); ++it)
				{
					depth += is_flow_begin(it->opcode.type) ? 1 : is_flow_end(it->opcode.type) ? -1 : 0;
					if (depth == 0 && is_flow_end(it->opcode.type))
					{
						first = it + 1;
					}

					const auto reads_tint = std::ranges::any_of(it->operands, [&](const operand_t& operand)
					{
						return operand.type == tint.type && get_index(operand) == get_index(tint) && operand.indices[1].value.uint32 == tint.indices[1].value.uint32;
					});
					if (depth == 0 && reads_tint)
					{
						this->body_.insert(this->body_.end(), first, it + 1);
						return get_index(it->operands[0]);
					}
				}

				throw std::runtime_error("the water shader has no flowing color");
			}

			std::string finish()
			{
				this->op(D3D10_SB_OPCODE_RET, {});
				std::vector<instruction_t> result;
				for (const auto& declaration : this->declarations_)
				{
					if (declaration.opcode.type != D3D10_SB_OPCODE_DCL_OUTPUT)
					{
						result.push_back(declaration);
						continue;
					}

					for (auto i = 0u; i < 3; i++)
					{
						result.push_back(detail::create_instruction(D3D10_SB_OPCODE_DCL_OUTPUT));
						result.back().operands = {target(i, 15)};
					}
				}

				result.insert(result.end(), this->body_.begin(), this->body_.end());
				this->shader_.get_instructions() = std::move(result);
				return this->shader_.serialize();
			}

		private:
			shader_object shader_;
			std::shared_ptr<shader_eval::program> source_;
			std::vector<instruction_t> declarations_;
			std::vector<instruction_t> body_;
			std::vector<instruction_t> rest_;

			instruction_t& temps()
			{
				return *std::ranges::find(this->declarations_, D3D10_SB_OPCODE_DCL_TEMPS, [](const instruction_t& instruction) { return instruction.opcode.type; });
			}

			std::uint32_t find_slot(const char* name, const std::uint32_t type) const
			{
				const auto* binding = this->source_->find_binding(name, type);
				if (!binding)
				{
					throw std::runtime_error(std::format("the water shader has no \"{}\"", name));
				}

				return binding->bind_point;
			}
		};

		struct view
		{
			std::uint32_t direction; // w: distance
			std::uint32_t facing; // x: normal to eye, y: Fresnel
		};

		view add_view(water_shader& s, const std::uint32_t normal)
		{
			const view result{s.add_temp(), s.add_temp()};
			const auto eye = s.input("OFFPOSITION", 0, "xyzx");
			s.op(D3D10_SB_OPCODE_DP3, {write(result.direction, 8), eye, eye});
			s.op(D3D10_SB_OPCODE_SQRT, {write(result.direction, 8), read(result.direction, "wwww")});
			s.op(D3D10_SB_OPCODE_DIV, {write(result.direction, 7), eye, read(result.direction, "wwww")});
			s.op(D3D10_SB_OPCODE_DP3, {write(result.facing, 1), read(normal, "xyzx"), negate(read(result.direction, "xyzx"))}, true);
			s.op(D3D10_SB_OPCODE_ADD, {write(result.facing, 2), negate(read(result.facing, "xxxx")), literal(1.0f)});
			s.op(D3D10_SB_OPCODE_MUL, {write(result.facing, 4), read(result.facing, "yyyy"), read(result.facing, "yyyy")});
			s.op(D3D10_SB_OPCODE_MUL, {write(result.facing, 4), read(result.facing, "zzzz"), read(result.facing, "zzzz")});
			s.op(D3D10_SB_OPCODE_MUL, {write(result.facing, 2), read(result.facing, "yyyy"), read(result.facing, "zzzz")});
			s.op(D3D10_SB_OPCODE_MAD, {write(result.facing, 2), read(result.facing, "yyyy"), literal(0.98f), literal(0.02f)});
			return result;
		}

		std::uint32_t add_scene_depth(water_shader& s, const char* image) // H1 view depth behind the pixel in x
		{
			const auto depth = s.add_temp(), pixel = s.add_temp();
			s.op(D3D10_SB_OPCODE_FTOI, {write(pixel, 3), s.input("SV_POSITION", 0, "xyxx")});
			s.op(D3D10_SB_OPCODE_MOV, {write(pixel, 12), literal(0.0f)});
			s.op(D3D10_SB_OPCODE_LD, {write(depth, 1), read(pixel, "xyzw"), s.texture(image)});
			s.op(D3D10_SB_OPCODE_LT, {write(depth, 2), literal(0.984375f), read(depth, "xxxx")}); // view model range
			s.op(D3D10_SB_OPCODE_MOVC, {write(depth, 12), read(depth, "yyyy"), literal(0.0f, 0.0f, 64.0f, -63.0f), literal(0.0f, 0.0f, 1.0f, 0.0f)});
			s.op(D3D10_SB_OPCODE_MAD, {write(depth, 1), read(depth, "zzzz"), read(depth, "xxxx"), read(depth, "wwww")});
			s.op(D3D10_SB_OPCODE_MAX, {write(depth, 1), read(depth, "xxxx"), literal(1e-7f)});
			s.op(D3D10_SB_OPCODE_MOVC, {write(depth, 2), read(depth, "yyyy"), literal(0.1f), s.scene("zNear", "xxxx")});
			s.op(D3D10_SB_OPCODE_DIV, {write(depth, 1), read(depth, "yyyy"), read(depth, "xxxx")});
			return depth;
		}

		std::uint32_t add_foam(water_shader& s, const std::uint32_t thickness, const bool world_uv) // vertex shaders 62ffc98565 and a53e3838a3
		{
			const auto foam = s.add_temp(), uv = s.add_temp(), base = s.add_temp();
			if (world_uv)
			{
				s.op(D3D10_SB_OPCODE_ADD, {write(base, 15), s.input("OFFPOSITION", 0, "xyxy"), s.scene("eyeOffset", "xyxy")});
			}
			else
			{
				s.op(D3D10_SB_OPCODE_MOV, {write(base, 15), s.input("TEXCOORD", 0, "xyxy")});
			}
			s.op(D3D10_SB_OPCODE_MOV, {write(foam, 15), literal(0.0f)});
			s.if_nonzero(s.constant("useFoam", "xxxx"));
			constexpr std::array layers{std::pair("foamMaskScroll01", "foamMaskScale01"), std::pair("foamMaskScroll23", "foamMaskScale23")};
			for (const auto& [scroll, scale] : layers)
			{
				s.op(D3D10_SB_OPCODE_MUL, {write(uv, 15), s.constant(scroll, "xyzw"), s.scene("gameTime", "wwww")});
				s.op(D3D10_SB_OPCODE_MAD, {write(uv, 15), read(base, "xyzw"), s.constant(scale, "xyzw"), read(uv, "xyzw")});
				for (const auto* components : {"xyxx", "zwzz"})
				{
					s.sample(foam, 2, read(uv, components), "foamBase", "yxzw", "foamSampler");
					s.op(D3D10_SB_OPCODE_ADD, {write(foam, 1), read(foam, "xxxx"), read(foam, "yyyy")});
				}
			}

			s.op(D3D10_SB_OPCODE_MUL, {write(foam, 1), read(foam, "xxxx"), s.constant("foamColorScale", "xxxx")});
			s.op(D3D10_SB_OPCODE_MAX, {write(foam, 1), read(foam, "xxxx"), literal(0.0f)});
			s.sample(foam, 2, s.input("TEXCOORD", 0, "xyxx"), "flowMap", "xzyw", "flowSampler");
			s.op(D3D10_SB_OPCODE_MAD, {write(foam, 2), s.constant("foamSpacing", "yyyy"), read(foam, "yyyy"), s.constant("foamSpacing", "xxxx")});
			s.op(D3D10_SB_OPCODE_LOG, {write(foam, 1), read(foam, "xxxx")});
			s.op(D3D10_SB_OPCODE_MUL, {write(foam, 1), read(foam, "xxxx"), read(foam, "yyyy")});
			s.op(D3D10_SB_OPCODE_EXP, {write(foam, 1), read(foam, "xxxx")});
			s.op(D3D10_SB_OPCODE_MUL, {write(foam, 2), read(thickness, "xxxx"), s.constant("foamZFeather", "xxxx")});
			s.op(D3D10_SB_OPCODE_MIN, {write(foam, 2), read(foam, "yyyy"), literal(1.0f)});
			s.op(D3D10_SB_OPCODE_MUL, {write(foam, 1), read(foam, "xxxx"), read(foam, "yyyy")});
			s.op(D3D10_SB_OPCODE_ENDIF, {});
			return foam;
		}
	}

	bool reads_world_position(const std::string& vertex_program) // the foam coordinate
	{
		const auto vertex = shader_eval::program::parse(reinterpret_cast<const std::uint8_t*>(vertex_program.data()), vertex_program.size());
		const auto output = std::ranges::find_if(vertex->outputs(), [](const shader_eval::signature_desc& element) { return element.semantic == "TEXCOORD" && element.semantic_index == 7; });
		for (const auto& instruction : vertex->instructions())
		{
			if (output == vertex->outputs().end() || instruction.operands.size() < 2 || instruction.operands[0].kind != shader_eval::operand_kind::output
				|| instruction.operands[0].index[0] != output->reg)
			{
				continue;
			}

			return std::ranges::any_of(vertex->inputs(), [&](const shader_eval::signature_desc& element)
			{
				return element.semantic == "POSITION" && instruction.operands[1].kind == shader_eval::operand_kind::input && instruction.operands[1].index[0] == element.reg;
			});
		}

		throw std::runtime_error("the water vertex shader has no foam coordinate");
	}

	std::string make_water_volume(const std::string& program, const std::string& vertex_program) // 6b25a65515, bd5193e3b2, 18522cd62c
	{
		water_shader s(program);
		const auto normal = s.keep_normal();
		const auto flows = s.has_texture("decalMap");
		const auto color = flows ? s.keep_flow_color() : s.add_temp();
		const auto view = add_view(s, normal);
		const auto face = s.input("SV_IsFrontFace", 0, "xxxx");

		const auto thickness = add_scene_depth(s, "ifloatZScene"); // y: opacity
		s.op(D3D10_SB_OPCODE_ADD, {write(thickness, 1), read(thickness, "xxxx"), negate(s.input("SV_POSITION", 0, "wwww"))});
		s.op(D3D10_SB_OPCODE_MAX, {write(thickness, 1), read(thickness, "xxxx"), literal(0.0f)});
		s.op(D3D10_SB_OPCODE_MIN, {write(thickness, 1), read(thickness, "xxxx"), s.constant("ssrParams", "xxxx")});
		s.op(D3D10_SB_OPCODE_MOVC, {write(thickness, 1), face, read(thickness, "xxxx"), read(view.direction, "wwww")});
		s.op(D3D10_SB_OPCODE_MOVC, {write(thickness, 2), face, s.constant("opacityScale", "yyyy"), s.constant("opacityScale", "xxxx")});

		const auto foam = add_foam(s, thickness, reads_world_position(vertex_program));
		const auto ramp = s.add_temp(), result = s.add_temp();
		s.op(D3D10_SB_OPCODE_MAD, {write(ramp, 1), read(thickness, "xxxx"), literal(2.0f), literal(1.0f)});
		s.op(D3D10_SB_OPCODE_LOG, {write(ramp, 1), read(ramp, "xxxx")});
		s.op(D3D10_SB_OPCODE_MUL, {write(ramp, 1), read(ramp, "xxxx"), literal(1.0f / 12.0f)});
		s.op(D3D10_SB_OPCODE_MOV, {write(ramp, 2), literal(0.0f)});
		s.sample(ramp, 15, read(ramp, "xyxx"), "rColorRamp", "xyzw", "bilinearClamp");
		if (!flows)
		{
			s.op(D3D10_SB_OPCODE_MOV, {write(color, 2), literal(0.0f)});
			s.op(D3D10_SB_OPCODE_MOV, {write(color, 1), read(view.facing, "xxxx")});
			s.sample(color, 15, read(color, "xyxx"), "colorMap", "xyzw", "colorSampler");
		}
		s.op(D3D10_SB_OPCODE_MUL, {write(color, 8), read(color, "wwww"), read(ramp, "wwww")});

		// share of the scene: (1 - foam) * (1 - F) * lerp(1, ramp * (1 - color.a), opacity)
		s.op(D3D10_SB_OPCODE_ADD, {write(foam, 12), literal(1.0f), negate(read(foam, "xxxx"))});
		s.op(D3D10_SB_OPCODE_ADD, {write(foam, 2), literal(1.0f), negate(read(view.facing, "yyyy"))});
		s.op(D3D10_SB_OPCODE_MUL, {write(foam, 4), read(foam, "zzzz"), read(foam, "yyyy")});
		s.op(D3D10_SB_OPCODE_DP3, {write(result, 1), read(ramp, "xyzx"), literal(0.299f, 0.587f, 0.114f, 0.0f)});
		s.op(D3D10_SB_OPCODE_MAD, {write(result, 1), read(result, "xxxx"), negate(read(color, "wwww")), read(result, "xxxx")});
		s.op(D3D10_SB_OPCODE_ADD, {write(result, 1), read(result, "xxxx"), literal(-1.0f)});
		s.op(D3D10_SB_OPCODE_MAD, {write(result, 1), read(result, "xxxx"), read(thickness, "yyyy"), literal(1.0f)});
		s.op(D3D10_SB_OPCODE_MAD, {write(result, 8), negate(read(result, "xxxx")), read(foam, "zzzz"), literal(1.0f)}, true);

		s.op(D3D10_SB_OPCODE_MUL, {write(color, 8), read(color, "wwww"), read(thickness, "yyyy")});
		s.op(D3D10_SB_OPCODE_MUL, {write(color, 8), read(color, "wwww"), read(foam, "zzzz")});
		s.op(D3D10_SB_OPCODE_MUL, {write(color, 7), read(color, "xyzx"), read(color, "wwww")});
		s.op(D3D10_SB_OPCODE_MAD, {write(color, 7), read(foam, "xxxx"), s.constant("foamColor", "xyzx"), read(color, "xyzx")});
		s.op(D3D10_SB_OPCODE_MAX, {write(color, 8), read(result, "wwww"), literal(1.0f / 1024.0f)});
		s.op(D3D10_SB_OPCODE_DIV, {target(0, 7), read(color, "xyzx"), read(color, "wwww")});
		s.op(D3D10_SB_OPCODE_MOV, {target(0, 8), read(result, "wwww")});
		s.op(D3D10_SB_OPCODE_MOV, {target(1, 7), read(normal, "xyzx")});
		s.op(D3D10_SB_OPCODE_MUL, {target(1, 8), s.constant("normalAdjustAndGloss", "zzzz"), read(foam, "wwww")});
		s.op(D3D10_SB_OPCODE_MUL, {write(color, 8), read(color, "wwww"), read(color, "wwww")}); // H1 multiplies the reflection with alpha twice
		s.op(D3D10_SB_OPCODE_DIV, {target(2, 7), literal(0.02f), read(color, "wwww")});
		s.op(D3D10_SB_OPCODE_MOV, {target(2, 8), literal(1.0f)});
		return s.finish();
	}
}
