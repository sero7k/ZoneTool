#include <std_include.hpp>
#include "gbuffer_program.hpp"

namespace zonetool::h1::converter::t7::shader
{
	namespace
	{
		using alys::shader::assembler;
		using alys::shader::shader_object;
		using dxbc::instruction_list;
		using dxbc::instruction_t;
		using dxbc::operand_t;

		enum class light_side
		{
			both,
			front,
			back, // comes through a leaf
		};

		struct light_setup
		{
			float diffuse;
			float probe;
			bool is_flat; // no normal maps
			bool has_discard;
			light_side sides = light_side::both;
		};

		struct pass_registers
		{
			std::uint32_t inputs;
			std::uint32_t temps;
			std::uint32_t output;
			std::uint32_t reflection; // direction, mip of the probe
		};

		std::uint32_t& get_index(operand_t& operand)
		{
			return operand.indices[0].value.uint32;
		}

		std::uint32_t get_index(const operand_t& operand)
		{
			return operand.indices[0].value.uint32;
		}

		std::uint32_t count_temps(const instruction_list& instructions)
		{
			const auto declaration = std::ranges::find_if(instructions, [](const instruction_t& instruction) { return instruction.opcode.type == D3D10_SB_OPCODE_DCL_TEMPS; });
			return declaration == instructions.end() ? 0 : declaration->operands[0].custom.u.value;
		}

		const operand_t* find_resource(const instruction_t& instruction)
		{
			const auto found = std::ranges::find(instruction.operands, D3D10_SB_OPERAND_TYPE_RESOURCE, [](const operand_t& operand) { return static_cast<D3D10_SB_OPERAND_TYPE>(operand.type); });
			return found == instruction.operands.end() ? nullptr : &*found;
		}

		void change_operands(operand_t& operand, const std::function<void(operand_t&)>& change)
		{
			for (auto& index : operand.indices)
			{
				if (index.extra_operand)
				{
					index.extra_operand = std::make_shared<operand_t>(*index.extra_operand);
					change_operands(*index.extra_operand, change);
				}
			}

			change(operand);
		}

		void write_constant_sample(assembler& a, const instruction_t& sample, const std::array<float, 4>& texel)
		{
			const auto& names = find_resource(sample)->components.names;
			auto destination = sample.operands[0];
			a.mov(destination, asm_::l(texel[names[0]], texel[names[1]], texel[names[2]], texel[names[3]]));
		}

		std::array<float, 4> get_light(const light_texture type, const light_setup& setup)
		{
			switch (type)
			{
			case light_texture::lightmap: return {setup.diffuse * 0.5f, setup.diffuse * 0.5f, setup.diffuse * 0.5f, 0.0f};
			case light_texture::light_grid: return {setup.diffuse, setup.diffuse, setup.diffuse, 1.0f};
			case light_texture::probe: return {setup.probe, setup.probe, setup.probe, 1.0f};
			case light_texture::fresnel_table: return {1.0f, 0.0f, 0.0f, 0.0f};
			default: return {};
			}
		}

		bool has_plain_normal(const surface_program& surface, const instruction_list& source) // no probe read tells the normal
		{
			return surface.normal_textures.size() == 1 && std::ranges::none_of(source, [&](const instruction_t& instruction)
			{
				const auto* texture = find_resource(instruction);
				const auto light = texture ? surface.light_textures.find(get_index(*texture)) : surface.light_textures.end();
				return light != surface.light_textures.end() && light->second == light_texture::probe && instruction.opcode.type == D3D10_SB_OPCODE_SAMPLE_L;
			});
		}

		instruction_list run_surface(const surface_program& surface, const instruction_list& source, const light_setup& setup, const pass_registers& registers)
		{
			auto code = source;
			std::erase_if(code, [&](const instruction_t& instruction)
			{
				return dxbc::is_declaration(instruction) || instruction.opcode.type == D3D10_SB_OPCODE_RET
					|| (!setup.has_discard && instruction.opcode.type == D3D10_SB_OPCODE_DISCARD);
			});

			auto grid_reads = 0u;
			dxbc::rewrite(code, [&](assembler& a, const instruction_t& instruction)
			{
				const auto* texture = find_resource(instruction);
				if (!texture || instruction.opcode.type == D3D10_SB_OPCODE_RESINFO)
				{
					return false;
				}

				const auto light = surface.light_textures.find(get_index(*texture));
				if (light == surface.light_textures.end())
				{
					const auto is_hidden = setup.is_flat && surface.normal_textures.contains(get_index(*texture));
					if (is_hidden)
					{
						write_constant_sample(a, instruction, {});
					}

					return is_hidden;
				}

				if (light->second == light_texture::probe && instruction.opcode.type == D3D10_SB_OPCODE_SAMPLE_L)
				{
					a.mov(asm_::r(registers.reflection - registers.temps).xyz(), instruction.operands[1]);
					a.mov(asm_::r(registers.reflection - registers.temps).w(), instruction.operands[4]);
				}

				const auto is_back = light->second == light_texture::light_grid && grid_reads++ == 1; // the second read is at the turned normal
				const auto is_dark = surface.lets_light_through && ((setup.sides == light_side::front && is_back) || (setup.sides == light_side::back && !is_back));
				write_constant_sample(a, instruction, is_dark ? std::array<float, 4>{} : get_light(light->second, setup));
				return true;
			});

			const auto keeps_normal = !setup.is_flat && has_plain_normal(surface, source);
			for (auto i = std::size_t{0}; i < code.size(); i++) // the pictures hold 0..1
			{
				const auto* texture = find_resource(code[i]);
				if (texture && code[i].opcode.type != D3D10_SB_OPCODE_RESINFO && surface.normal_textures.contains(get_index(*texture)))
				{
					const auto destination = code[i].operands[0];
					const std::array<std::uint8_t, 4> names{texture->components.names[0], texture->components.names[1], texture->components.names[2], texture->components.names[3]};
					const auto signed_value = dxbc::assemble([&](assembler& a)
					{
						a.mad(destination, asm_::r(get_index(destination)).xyzw(), asm_::l(2.0f, 2.0f, 2.0f, 2.0f), asm_::l(-1.0f, -1.0f, -1.0f, -1.0f));
						for (auto component = 0u; keeps_normal && component < 4; component++)
						{
							if (destination.components.mask & 1u << component && names[component] < 2)
							{
								operand_t place = asm_::r(registers.reflection - registers.temps).xyzw().mask();
								place.components.mask = static_cast<std::uint8_t>(1u << names[component]);
								a.mov(place, asm_::r(get_index(destination)).select(std::array{"xxxx", "yyyy", "zzzz", "wwww"}[component]));
							}
						}
					});
					code.insert(code.begin() + static_cast<std::ptrdiff_t>(++i), signed_value.begin(), signed_value.end());
				}
			}

			for (auto& instruction : code)
			{
				for (auto& operand : instruction.operands)
				{
					change_operands(operand, [&](operand_t& value)
					{
						if (value.type == D3D10_SB_OPERAND_TYPE_TEMP)
						{
							get_index(value) += registers.temps;
						}
						else if (value.type == D3D10_SB_OPERAND_TYPE_INPUT)
						{
							value.type = D3D10_SB_OPERAND_TYPE_TEMP;
							get_index(value) += registers.inputs;
						}
						else if (value.type == D3D10_SB_OPERAND_TYPE_OUTPUT)
						{
							value.type = D3D10_SB_OPERAND_TYPE_TEMP;
							get_index(value) = registers.output;
						}
						else if (value.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER)
						{
							if (value.indices[1].extra_operand)
							{
								throw std::runtime_error("the surface indexes its constants");
							}

							if (get_index(value) == surface.material_buffer)
							{
								get_index(value) = 0;
							}
							else if (const auto row = surface.code_constants.find({get_index(value), value.indices[1].value.uint32}); row != surface.code_constants.end())
							{
								const auto names = value.components.names;
								const auto count = value.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE ? 1u : 4u;
								const auto& literal = row->second;
								const auto extensions = value.extensions;
								value = dxbc::uint_literals(literal[names[0]], literal[names[1 % count]], literal[names[2 % count]], literal[names[3 % count]]);
								value.extensions = extensions;
							}
							else if (surface.time_constants.contains({get_index(value), value.indices[1].value.uint32}))
							{
								get_index(value) = 1; // gameTime of BO3, the same four values
								value.indices[1].value.uint32 = 70;
							}
							else
							{
								get_index(value) += 100; // not known, must not stay
							}
						}
					});
				}
			}

			return code;
		}

		struct surface_inputs
		{
			std::uint32_t uv;
			std::uint32_t uv_component;
			std::uint32_t normal;
			std::uint32_t tangent;
			std::uint32_t seen_normal; // turned to the eye where MWR lights both sides
			std::uint32_t bitangent;
			std::uint32_t color;
			std::uint32_t face;
			bool has_one_layer;
			surface_kind kind;
			std::uint32_t eye_offset;
		};

		const dxbc::signature_element& find_output_element(shader_object& vertex, const std::string& name, const std::uint32_t index)
		{
			for (const auto& element : vertex.get_signatures()[alys::shader::chunk_osgn])
			{
				if (element.name == name && element.semantic_index == index)
				{
					return element;
				}
			}

			throw std::runtime_error(std::format("the vertex shader has no {}{}", name, index));
		}

		std::uint32_t find_output(shader_object& vertex, const std::string& name, const std::uint32_t index)
		{
			return find_output_element(vertex, name, index).register_;
		}

		bool write_finished_input(assembler& a, const std::uint32_t semantic, const std::uint32_t to, const surface_inputs& inputs) // BO3 adds its own fog
		{
			const auto value = asm_::r(to);
			const auto is_water = inputs.kind == surface_kind::water;
			if (is_water && semantic == 2)
			{
				a.mov(value.xyz(), asm_::v(inputs.eye_offset).xyzx());
				a.mov(value.w(), asm_::l(0.0f));
			}
			else if (is_water && semantic == 9) // place on the screen, w is the depth
			{
				a.mov(value.xyzw(), asm_::l(0.0f, 0.0f, 0.0f, 1.0f));
			}
			else if ((is_water && semantic == 3) || (inputs.kind == surface_kind::unlit && (semantic == 2 || semantic == 11))) // what the fog lets through
			{
				a.mov(value.xyzw(), asm_::l(1.0f, 1.0f, 1.0f, 1.0f));
			}
			else if ((is_water || inputs.kind == surface_kind::unlit) && semantic == 12) // light of the fog
			{
				a.mov(value.xyzw(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			}
			else
			{
				return false;
			}

			return true;
		}

		void write_input(assembler& a, const dxbc::signature_element& element, const std::uint32_t to, const surface_inputs& inputs, const vertex_color& vertex)
		{
			const auto value = asm_::r(to);
			if (const auto layer = vertex.layer_outputs.find({element.name, element.semantic_index}); layer != vertex.layer_outputs.end())
			{
				a.mov(value.xyzw(), asm_::v(layer->second).xyzw());
				if (element.name == "TEXCOORD" && element.semantic_index == 6 && inputs.has_one_layer) // weights before the uv
				{
					a.mov(value.zw(), asm_::v(layer->second).select("xxxy"));
					a.mov(value.xy(), asm_::v(inputs.color).select("xyxx"));
				}

				return;
			}

			const auto is_texcoord = element.name == "TEXCOORD";
			if (is_texcoord && write_finished_input(a, element.semantic_index, to, inputs))
			{
				return;
			}

			const auto uv = asm_::v(inputs.uv);
			const auto is_first = inputs.uv_component == 0;
			if (element.name == "COLOR" && element.semantic_index == 0)
			{
				a.mov(value.xyzw(), asm_::v(inputs.color).xyzw());
			}
			else if (is_texcoord && element.semantic_index == 0)
			{
				a.mov(value.xyzw(), uv.select(is_first ? "xyxy" : "yzyz"));
			}
			else if (is_texcoord && element.semantic_index == 1) // models pack their uv in the w of two inputs
			{
				a.mov(value.xyz(), asm_::r(inputs.normal).xyzx());
				a.mov(value.w(), uv.select(is_first ? "x" : "y"));
			}
			else if (is_texcoord && element.semantic_index == 2)
			{
				a.mov(value.xyzw(), asm_::r(inputs.tangent).xyzw());
			}
			else if (is_texcoord && element.semantic_index == 5) // from the eye, straight on
			{
				a.mov(value.xyz(), asm_::r(inputs.seen_normal).xyzx().neg());
				a.mov(value.w(), uv.select(is_first ? "y" : "z"));
			}
			else if (is_texcoord && element.semantic_index == 6) // place in the light grid
			{
				a.mov(value.xyzw(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			}
			else if (is_texcoord && (element.semantic_index == 7 || element.semantic_index == 8)) // baked light of the vertex, each pass sets its own
			{
				a.mov(value.xyzw(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			}
			else if (is_texcoord && (element.semantic_index == 16 || element.semantic_index == 25)) // fog
			{
				a.mov(value.xyzw(), asm_::l(1.0f, 1.0f, 1.0f, 1.0f));
			}
			else if (is_texcoord && element.semantic_index == 24) // to the eye, height
			{
				a.mov(value.xyzw(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
				a.mul(value.xyz(), asm_::r(inputs.normal).xyzx(), asm_::l(100.0f, 100.0f, 100.0f, 0.0f));
			}
			else if (is_texcoord && (element.semantic_index == 18 || element.semantic_index == 19 || element.semantic_index == 22)) // steps along the height
			{
				a.mov(value.xyzw(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			}
			else if (is_texcoord && (element.semantic_index == 17 || element.semantic_index == 26))
			{
				a.mov(value.xyzw(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			}
			else if (element.name == "SV_POSITION")
			{
				a.mov(value.xyzw(), asm_::v(0).xyzw());
			}
			else if (element.name == "SV_IsFrontFace")
			{
				a.mov(value.xyzw(), asm_::v(inputs.face).select("xxxx"));
			}
			else
			{
				throw std::runtime_error(std::format("no BO3 value for the surface input {}{}", element.name, element.semantic_index));
			}
		}

		void write_basis(assembler& a, const surface_inputs& inputs, const std::uint32_t scratch, shader_object& vertex)
		{
			const auto normal = asm_::r(inputs.normal), tangent = asm_::r(inputs.tangent), work = asm_::r(scratch);
			for (const auto& [to, semantic] : {std::pair(normal, 1u), std::pair(tangent, 2u)})
			{
				const auto from = asm_::v(find_output(vertex, "TEXCOORD", semantic));
				a.dp3(work.x(), from.xyzx(), from.xyzx());
				a.rsq(work.x(), work.x());
				a.mul(to.xyz(), work.select("xxxx"), from.xyzx());
			}

			a.mul(work.xyz(), normal.select("zxyz"), tangent.select("yzxy"));
			a.mad(work.xyz(), normal.select("yzxy"), tangent.select("zxyz"), work.xyzx().neg());
			a.dp3(work.x(), work.xyzx(), asm_::v(inputs.bitangent).xyzx());
			a.lt(work.x(), work.x(), asm_::l(0.0f));
			a.movc(tangent.w(), work.x(), asm_::l(-1.0f), asm_::l(1.0f));
		}

		void write_mapped_normal(assembler& a, const surface_inputs& inputs, const std::uint32_t map, const std::uint32_t to, const std::uint32_t scratch) // as MWR: y along the tangent, x along the bitangent
		{
			const auto normal = asm_::r(inputs.normal), tangent = asm_::r(inputs.tangent), value = asm_::r(map), work = asm_::r(scratch), result = asm_::r(to);
			a.mul(work.xyz(), normal.select("zxyz"), tangent.select("yzxy"));
			a.mad(work.xyz(), normal.select("yzxy"), tangent.select("zxyz"), work.xyzx().neg());
			a.mul(work.xyz(), work.xyzx(), tangent.select("wwww"));
			a.mul(result.xyz(), work.xyzx(), value.select("xxxx"));
			a.mad(result.xyz(), tangent.xyzx(), value.select("yyyy"), result.xyzx());
			a.dp2(work.w(), value.select("xyxx"), value.select("xyxx"));
			a.add(work.w(), work.select("wwww").neg(), asm_::l(1.0f));
			a.max(work.w(), work.select("wwww"), asm_::l(0.0f));
			a.sqrt(work.w(), work.select("wwww"));
			a.mad(result.xyz(), asm_::r(inputs.seen_normal).xyzx(), work.select("wwww"), result.xyzx());
			a.mov(value.w(), asm_::l(6.0f)); // dull
		}

		void write_axis(assembler& a, const std::uint32_t vertex_normal, const std::uint32_t scratch)
		{
			const auto vertex = asm_::r(vertex_normal), dots = asm_::r(scratch), axis = asm_::r(scratch + 1), best = asm_::r(scratch + 2);
			a.dp3(dots.x(), vertex.xyzx(), asm_::l(1.0f, 1.0f, 1.0f, 0.0f));
			a.dp3(dots.y(), vertex.xyzx(), asm_::l(1.0f, -1.0f, -1.0f, 0.0f));
			a.dp3(dots.z(), vertex.xyzx(), asm_::l(-1.0f, 1.0f, -1.0f, 0.0f));
			a.dp3(dots.w(), vertex.xyzx(), asm_::l(-1.0f, -1.0f, 1.0f, 0.0f));
			a.mov(axis.xyzw(), asm_::l(1.0f, 1.0f, 1.0f, 0.0f));
			a.mov(best.x(), dots.x());

			const auto pick = [&](const char* component, const float x, const float y, const float z, const float index)
			{
				a.lt(best.y(), best.x(), dots.select(component));
				a.movc(axis.xyzw(), best.select("yyyy"), asm_::l(x, y, z, index / 3.0f), axis.xyzw());
				a.max(best.x(), best.x(), dots.select(component));
			};
			pick("y", 1.0f, -1.0f, -1.0f, 1.0f);
			pick("z", -1.0f, 1.0f, -1.0f, 2.0f);
			pick("w", -1.0f, -1.0f, 1.0f, 3.0f);
		}

		void write_ground_axis(assembler& a, const std::uint32_t ground, const std::uint32_t scratch)
		{
			const auto axis = asm_::r(scratch + 1), bits = asm_::r(scratch);
			a.mad(bits.x(), asm_::r(ground).w(), asm_::l(3.0f), asm_::l(0.5f));
			a.ftou(bits.x(), bits.x());
			a.and_(bits.xy(), bits.select("xxxx"), dxbc::uint_literals(2, 1, 0, 0));
			a.movc(axis.xy(), bits.select("xyxx"), asm_::l(-1.0f, -1.0f, 0.0f, 0.0f), asm_::l(1.0f, 1.0f, 0.0f, 0.0f));
			a.mul(axis.z(), axis.x(), axis.y());
		}

		void write_normal(assembler& a, const std::uint32_t normal_temp, const std::uint32_t scratch) // as in lit_plus
		{
			const auto normal = asm_::r(normal_temp), dots = asm_::r(scratch), axis = asm_::r(scratch + 1);
			a.mul(normal.xyz(), normal.xyzx(), axis.xyzx());
			a.dp3(dots.x(), normal.xyzx(), asm_::l(0.408248f, -0.816497f, 0.408248f, 0.0f));
			a.dp3(dots.y(), normal.xyzx(), asm_::l(-0.707107f, 0.0f, 0.707107f, 0.0f));
			a.dp3(dots.z(), normal.xyzx(), asm_::l(0.57735f, 0.57735f, 0.57735f, 0.0f));
			a.add(dots.z(), asm_::abs(dots.z()), asm_::l(1.0f));
			a.rsq(dots.z(), dots.z());
			a.mul(dots.xy(), dots.select("xyxx"), dots.select("zzzz"));
			a.mad(normal.xy(), dots.select("xyxx"), asm_::l(1.0f / 1.7f, 1.0f / 1.7f, 0.0f, 0.0f), asm_::l(0.5f, 0.5f, 0.0f, 0.0f));
		}

		void share_with_neighbor(assembler& a, const std::uint32_t color_temp, const std::uint32_t covered_temp, const std::uint32_t scratch, const std::uint32_t position) // BO3 drops the chroma beside another luma
		{
			const auto color = asm_::r(color_temp), change = asm_::r(covered_temp), side = asm_::r(scratch);
			a.mul(color.xyz(), color.xyzx(), change.select("wwww"));
			a.mov(color.w(), change.select("wwww"));
			a.deriv_rtx_fine(change.xyzw(), color.xyzw());
			a.ftou(side.x(), asm_::v(position).select("xxxx"));
			a.and_(side.x(), side.x(), dxbc::uint_literals(1, 1, 1, 1));
			a.movc(side.x(), side.x(), asm_::l(-0.5f), asm_::l(0.5f));
			a.mad(color.xyzw(), change.xyzw(), side.select("xxxx"), color.xyzw());
			a.div(color.xyz(), color.xyzx(), color.select("wwww"));
		}

		void write_specular(assembler& a, const std::uint32_t specular_temp, const std::uint32_t scratch, const std::uint32_t coverage, const std::uint32_t position, const bool is_decal) // one chroma for each pixel
		{
			const auto specular = asm_::r(specular_temp), chroma = asm_::r(scratch), pixel = asm_::r(scratch + 1);
			a.add(chroma.y(), specular.x(), specular.z().neg());
			a.mad(pixel.x(), chroma.y(), asm_::l(0.5f), specular.z());
			a.add(chroma.z(), specular.y(), pixel.x().neg());
			a.mad(chroma.x(), chroma.z(), asm_::l(0.5f), pixel.x());
			a.ftou(pixel.xy(), asm_::v(position).select("xyxx"));
			a.and_(pixel.xy(), pixel.select("xyxx"), dxbc::uint_literals(1, 1, 0, 0));
			a.ieq(pixel.x(), pixel.y(), pixel.x());
			a.movc(chroma.y(), pixel.x(), chroma.y(), chroma.z());
			a.mul(chroma.w(), asm_::r(coverage).w(), asm_::l(0.5f));
			a.mov(asm_::o(2).x(), chroma.x());
			a.mad(asm_::o(2).y(), chroma.y(), asm_::l(0.5f), chroma.w());
			a.mul(asm_::o(2).zw(), asm_::r(coverage).select("wwww"), asm_::l(0.0f, 0.0f, 1.0f, is_decal ? 1.0f : 1.0f / 3.0f)); // blend share of a decal
		}

		instruction_list keep_extra_outputs(const instruction_list& stock) // the motion vector
		{
			auto instructions = stock;
			std::erase_if(instructions, [](const instruction_t& instruction)
			{
				return !dxbc::is_declaration(instruction) && !instruction.operands.empty()
					&& instruction.operands[0].type == D3D10_SB_OPERAND_TYPE_OUTPUT && get_index(instruction.operands[0]) < 3;
			});
			std::erase_if(instructions, [](const instruction_t& instruction) { return instruction.opcode.type == D3D10_SB_OPCODE_RET || instruction.opcode.type == D3D10_SB_OPCODE_DISCARD; });
			dxbc::remove_dead_code(instructions);
			return instructions;
		}

		std::uint32_t find_free_slot(const instruction_list& instructions)
		{
			const auto usage = dxbc::collect_usage(instructions);
			auto slot = 31u;
			while (usage.textures.contains(slot))
			{
				slot--;
			}

			return slot;
		}

		instruction_list take_ground_read(instruction_list& stock, const std::uint32_t slot) // read and declaration
		{
			const auto read = std::ranges::find_if(stock, [](const instruction_t& instruction)
			{
				const auto* texture = find_resource(instruction);
				return instruction.opcode.type == D3D10_SB_OPCODE_LD && texture && get_index(*texture) == 0;
			});
			const auto declaration = std::ranges::find_if(stock, [](const instruction_t& instruction)
			{
				return instruction.opcode.type == D3D10_SB_OPCODE_DCL_RESOURCE && get_index(instruction.operands[0]) == 0;
			});
			if (read == stock.end() || declaration == stock.end())
			{
				throw std::runtime_error("the stock decal does not read the normals below");
			}

			instruction_list result{*read, *declaration};
			for (auto& instruction : result)
			{
				for (auto& operand : instruction.operands)
				{
					if (operand.type == D3D10_SB_OPERAND_TYPE_RESOURCE)
					{
						get_index(operand) = slot;
					}
				}
			}

			return result;
		}

		void declare_input(instruction_list& instructions, dxbc::signature_element& element, const std::uint32_t mask)
		{
			element.rw_mask |= mask;
			const auto found = std::ranges::find_if(instructions, [&](const instruction_t& instruction)
			{
				return dxbc::is_input_ps_declaration(instruction) && get_index(instruction.operands[0]) == element.register_;
			});
			if (found != instructions.end())
			{
				found->operands[0].components.mask |= static_cast<std::uint8_t>(mask);
				return;
			}

			dxbc::insert_prologue(instructions, dxbc::assemble([&](assembler& a)
			{
				operand_t input = asm_::v(element.register_).xyzw().mask();
				input.components.mask = static_cast<std::uint8_t>(mask);
				if (element.name == "SV_POSITION" || element.name == "SV_Position")
				{
					a.dcl_input_ps_siv(input, asm_::custom(asm_::position), asm_::linear_noperspective);
				}
				else
				{
					a.dcl_input_ps(input, asm_::linear);
				}
			}));
		}
	}

	namespace
	{
		void add_layers(shader_object& vertex, const vertex_layers& layers, const std::uint32_t first_output, vertex_color& result) // rows of the layer picture, MWR's vertex shader passes them on
		{
			auto& instructions = vertex.get_instructions();
			if (std::ranges::any_of(instructions, [](const instruction_t& instruction) { return dxbc::reads_resource(instruction, layer_picture_slot); }))
			{
				throw std::runtime_error(std::format("the stock vertex shader reads t{}, the slot of the layers", layer_picture_slot));
			}

			const auto uv_input = dxbc::find_input(vertex, "TEXCOORD", 0);
			const auto temps = dxbc::add_temps(instructions, 4 + layers.texel_count);
			const auto uv = temps, address = temps + 1, value = temps + 2, raw = temps + 4;
			dxbc::replace_input(instructions, uv_input, uv);

			auto next = first_output;
			const auto word_literal = [](const std::uint32_t word) { return dxbc::uint_literals(word, word, word, word); };
			const auto code = dxbc::assemble([&](assembler& a)
			{
				const auto place = asm_::r(address);
				a.ftou(place.w(), asm_::v(uv_input).x());
				a.imad(place.w(), place.w(), word_literal(layers.texel_count), word_literal(0));
				for (auto i = 0u; i < layers.texel_count; i++)
				{
					a.iadd(place.z(), place.w(), word_literal(i));
					a.and_(place.x(), place.z(), word_literal(layers.picture_width - 1));
					a.ushr(place.y(), place.z(), word_literal(static_cast<std::uint32_t>(std::countr_zero(layers.picture_width))));
					a.mov(place.z(), asm_::l(0.0f));
					a.ld_indexable(asm_::r(raw + i).xyzw(), place.select("xyzz"), asm_::t(layer_picture_slot).xyzw());
				}

				const auto word = [&](const std::uint32_t index)
				{
					constexpr const char* names[]{"x", "y", "z", "w"};
					return asm_::r(raw + index / 4).select(names[index % 4]);
				};
				a.mov(asm_::r(uv).xyzw(), asm_::r(raw).select("xyxy"));

				const auto write = [&](const std::string& name, const std::uint32_t index)
				{
					a.mov(asm_::o(next).xyzw(), asm_::r(value).xyzw());
					result.layer_outputs.emplace(std::pair(name, index), next++);
				};
				constexpr std::uint32_t uv_inputs[]{6, 7, 13};
				for (auto i = 0u; i < layers.uv_count; i += 2)
				{
					a.mov(asm_::r(value).xyzw(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
					a.mov(asm_::r(value).x(), word(2 + i * 2));
					a.mov(asm_::r(value).y(), word(3 + i * 2));
					if (i + 1 < layers.uv_count)
					{
						a.mov(asm_::r(value).z(), word(4 + i * 2));
						a.mov(asm_::r(value).w(), word(5 + i * 2));
					}

					write("TEXCOORD", uv_inputs[i / 2]);
				}

				const auto unpack = [&](const std::uint32_t index)
				{
					a.mov(asm_::r(value + 1).xyzw(), word(index));
					a.ubfe(asm_::r(value).xyzw(), dxbc::uint_literals(8, 8, 8, 8), dxbc::uint_literals(0, 8, 16, 24), asm_::r(value + 1).xyzw());
					a.utof(asm_::r(value).xyzw(), asm_::r(value).xyzw());
					a.mul(asm_::r(value).xyzw(), asm_::r(value).xyzw(), asm_::l(1.0f / 255.0f, 1.0f / 255.0f, 1.0f / 255.0f, 1.0f / 255.0f));
				};
				constexpr std::pair<const char*, std::uint32_t> turn_inputs[]{{"COLOR", 1}, {"TEXCOORD", 8}, {"TEXCOORD", 15}, {"TEXCOORD", 16}};
				const auto first_turn = 2 + layers.uv_count * 2;
				for (auto i = 0u; i < layers.turn_count; i++)
				{
					unpack(first_turn + i);
					a.mad(asm_::r(value).xyzw(), asm_::r(value).xyzw(), asm_::l(2.00787f, 2.00787f, 2.00787f, 2.00787f), asm_::l(-1.0f, -1.0f, -1.0f, -1.0f));
					write(turn_inputs[i].first, turn_inputs[i].second);
				}

				if (layers.has_weights)
				{
					unpack(first_turn + layers.turn_count);
					write("TEXCOORD", 12);
				}
			});
			dxbc::insert_prologue(instructions, code);
			for (auto output = first_output; output < next; output++)
			{
				vertex.add_output("TEXCOORD", layer_semantic + output - first_output, "xyzw", output, alys::shader::NONE, alys::shader::format_float, "");
				dxbc::insert_prologue(instructions, dxbc::assemble([&](assembler& a) { a.dcl_output(asm_::o(output).xyzw()); }));
			}

			dxbc::insert_prologue(instructions, dxbc::assemble([&](assembler& a)
			{
				a.dcl_resource(asm_::t(layer_picture_slot), asm_::texture2d, dxbc::uint4_type);
				a.dcl_input(asm_::v(uv_input).xy()); // replace_input takes it away
			}));
		}

		struct surface_values // registers
		{
			instruction_list code;
			surface_inputs inputs;
			std::uint32_t scratch;
			std::uint32_t albedo;
			std::uint32_t emission;
			std::uint32_t specular;
			std::uint32_t reflection;
			std::uint32_t through;
		};

		surface_values run_passes(const surface_program& surface, shader_object& source, shader_object& pixel, shader_object& vertex, const vertex_color& vertex_program, const std::uint32_t face)
		{
			auto& instructions = pixel.get_instructions();
			const auto& body = source.get_instructions();
			const auto base = dxbc::add_temps(instructions, 0);
			const auto& uv = find_output_element(vertex, "TEXCOORD", 0);
			surface_inputs inputs{uv.register_, static_cast<std::uint32_t>(std::countr_zero(static_cast<std::uint32_t>(uv.mask))), base, base + 1, base + 2, find_output(vertex, "TEXCOORD", 3), vertex_program.output, face,
				surface.layer_count == 1, surface.kind, surface.kind == surface_kind::water ? find_output(vertex, "OFFPOSITION", 0) : 0};
			const auto scratch = base + 3;
			const auto values = base + 7;
			const auto albedo = values, emission = values + 1, specular = values + 2, lost = values + 3, reflection = values + 4, lost_reflection = values + 5, through = values + 6;
			const auto input_base = values + 7;
			const auto first_temp = input_base + 32;
			const auto temp_count = count_temps(body);
			dxbc::add_temps(instructions, first_temp + temp_count - base);

			auto code = dxbc::assemble([&](assembler& a)
			{
				for (const auto value : {albedo, emission, specular, lost, reflection, lost_reflection, through})
				{
					a.mov(asm_::r(value).xyzw(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
				}

				write_basis(a, inputs, scratch, vertex);
				a.mov(asm_::r(inputs.seen_normal).xyz(), asm_::r(inputs.normal).xyzx());
				if (dxbc::has_signature_element(source, alys::shader::chunk_isgn, "SV_IsFrontFace", 0))
				{
					a.movc(asm_::r(inputs.seen_normal).xyz(), asm_::v(face).select("xxxx"), asm_::r(inputs.normal).xyzx(), asm_::r(inputs.normal).xyzx().neg());
				}

				for (const auto& element : source.get_signatures()[alys::shader::chunk_isgn])
				{
					if (element.rw_mask)
					{
						write_input(a, element, scratch, inputs, vertex_program);
						const auto first = std::countr_zero(static_cast<std::uint32_t>(element.mask)); // two inputs can share a register
						operand_t place = asm_::r(input_base + element.register_).xyzw().mask();
						operand_t value = asm_::r(scratch).xyzw().swz();
						place.components.mask = static_cast<std::uint8_t>(element.mask);
						for (auto i = 0; i < 4; i++)
						{
							value.components.names[i] = static_cast<std::uint8_t>(std::max(i - first, 0));
						}

						a.mov(place, value);
					}
				}
			});

			std::optional<std::uint32_t> vertex_light;
			for (const auto& element : source.get_signatures()[alys::shader::chunk_isgn])
			{
				if (element.name == "TEXCOORD" && element.semantic_index == (surface.kind == surface_kind::ambient ? 1u : 7u) && element.rw_mask && !vertex_program.layer_outputs.contains({"TEXCOORD", 7}))
				{
					vertex_light = element.register_;
				}
			}

			const auto run = [&](const light_setup& setup, const std::uint32_t output, const std::uint32_t reflection_output)
			{
				if (vertex_light)
				{
					std::ranges::move(dxbc::assemble([&](assembler& a)
					{
						a.mov(asm_::r(input_base + *vertex_light).xyz(), asm_::l(setup.diffuse, setup.diffuse, setup.diffuse, 0.0f));
					}), std::back_inserter(code));
				}

				auto pass = run_surface(surface, body, setup, {input_base, first_temp, output, reflection_output});
				code.insert(code.end(), pass.begin(), pass.end());
			};
			run({0.0f, 0.0f, false, true}, lost, reflection);
			const auto sides = surface.lets_light_through ? light_side::front : light_side::both;
			run({1.0f, 0.0f, true, false, sides}, albedo, lost_reflection);
			run({0.0f, 0.0f, true, false}, emission, lost_reflection);
			run({1.0f, 1.0f, true, false, sides}, specular, lost_reflection);
			if (surface.lets_light_through)
			{
				run({1.0f, 0.0f, true, false, light_side::back}, through, lost_reflection);
			}

			return {std::move(code), inputs, scratch, albedo, emission, specular, reflection, through};
		}

		void copy_declarations(const surface_program& surface, const instruction_list& body, instruction_list& instructions)
		{
			for (const auto& declaration : body)
			{
				const auto type = declaration.opcode.type;
				if (type == D3D10_SB_OPCODE_DCL_RESOURCE || type == D3D10_SB_OPCODE_DCL_SAMPLER || type == D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER || type == D3D10_SB_OPCODE_CUSTOMDATA)
				{
					auto copy = declaration;
					if (type == D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER)
					{
						if (get_index(copy.operands[0]) != surface.material_buffer)
						{
							continue;
						}

						get_index(copy.operands[0]) = 0;
						if (surface.lets_light_through)
						{
							copy.operands[0].indices[1].value.uint32 = leaf_row + 1;
						}

						std::erase_if(instructions, [](const instruction_t& instruction) { return instruction.opcode.type == D3D10_SB_OPCODE_DCL_CONSTANT_BUFFER && get_index(instruction.operands[0]) == 0; });
					}

					instructions.insert(instructions.begin() + 1, copy);
				}
			}
		}

		void clean_program(const surface_program& surface, shader_object& pixel, gbuffer_program& result)
		{
			auto& instructions = pixel.get_instructions();
			dxbc::remove_dead_code(instructions);
			dxbc::fold_constants(instructions);
			for (auto& element : pixel.get_signatures()[alys::shader::chunk_isgn])
			{
				if (element.name != "SV_IsFrontFace" && element.name != "COLOR")
				{
					auto mask = 0u;
					for (const auto& instruction : instructions)
					{
						for (const auto& operand : instruction.operands)
						{
							if (!dxbc::is_declaration(instruction) && operand.type == D3D10_SB_OPERAND_TYPE_INPUT && get_index(operand) == element.register_)
							{
								mask |= dxbc::read_components(operand, dxbc::get_read_mask(instruction, operand), instruction.opcode.type) & element.mask;
							}
						}
					}

					element.rw_mask = 0;
					if (mask)
					{
						declare_input(instructions, element, mask);
					}
				}
			}

			dxbc::remove_unused_declarations(instructions);
			dxbc::compact_temps(instructions);

			result.usage = dxbc::collect_usage(instructions);
			for (const auto& [buffer, rows] : result.usage.rows)
			{
				if (buffer >= 100)
				{
					throw std::runtime_error(std::format("the surface reads the code constant cb{}[{}]", buffer - 100, *rows.begin()));
				}
			}

			for (const auto& light : surface.light_textures | std::views::keys)
			{
				if (result.usage.textures.contains(light))
				{
					throw std::runtime_error(std::format("the surface still reads the light texture t{}", light));
				}
			}
		}

		std::uint32_t add_surface_inputs(shader_object& source, shader_object& pixel, const vertex_color& vertex_program, const bool reads_face) // register of the face
		{
			const auto color = vertex_program.output;
			pixel.add_input("TEXCOORD", vertex_color_semantic, "xyzw", color, alys::shader::NONE, alys::shader::format_float, "xyzw");
			const auto face = color + 1 + static_cast<std::uint32_t>(vertex_program.layer_outputs.size());
			for (auto output = color + 1; output < face; output++) // in the order of the registers
			{
				pixel.add_input("TEXCOORD", layer_semantic + output - color - 1, "xyzw", output, alys::shader::NONE, alys::shader::format_float, "xyzw");
			}

			if (reads_face || dxbc::has_signature_element(source, alys::shader::chunk_isgn, "SV_IsFrontFace", 0))
			{
				pixel.add_input("SV_IsFrontFace", 0, "x", face, alys::shader::FFACE, alys::shader::format_uint, "x");
				dxbc::insert_prologue(pixel.get_instructions(), dxbc::assemble([&](assembler& a) { a.dcl_input_ps_sgv(asm_::v(face).x(), asm_::custom(asm_::is_front_face), asm_::constant); }));
			}

			return face;
		}

		bool is_literal_color(const operand_t& operand, const float value)
		{
			return operand.type == D3D10_SB_OPERAND_TYPE_IMMEDIATE32 && operand.components.type == D3D10_SB_OPERAND_4_COMPONENT
				&& std::ranges::all_of(std::span(operand.immediate_values, 3), [value](const auto& component) { return component.float32 == value; });
		}

		constexpr auto additive_alpha = 1.0f / 64.0f;

		struct forward_slots // pictures of the stock glass
		{
			std::uint32_t color;
			std::uint32_t reveal;
			std::uint32_t normal;
			std::uint32_t gloss;
			std::uint32_t occlusion;
			std::optional<std::uint32_t> face_register;

			bool contains(const std::uint32_t slot) const
			{
				return slot == this->color || slot == this->reveal || slot == this->normal || slot == this->gloss || slot == this->occlusion;
			}
		};

		void replace_input_color(instruction_list& stock, const dxbc::signature_element& element) // MWR's shader has used it
		{
			for (auto& instruction : stock)
			{
				if (dxbc::is_declaration(instruction))
				{
					continue;
				}

				for (auto& operand : instruction.operands)
				{
					if (operand.type == D3D10_SB_OPERAND_TYPE_INPUT && get_index(operand) == element.register_
						&& !(dxbc::read_components(operand, dxbc::get_read_mask(instruction, operand), instruction.opcode.type) & ~element.mask))
					{
						operand = asm_::l(1.0f, 1.0f, 1.0f, 1.0f);
					}
				}
			}

			std::erase_if(stock, [&](const instruction_t& instruction)
			{
				return dxbc::is_input_declaration(instruction) && get_index(instruction.operands[0]) == element.register_ && !(instruction.operands[0].components.mask & ~element.mask);
			});
		}

		std::map<std::uint32_t, std::uint32_t> move_slots(instruction_list& body, const instruction_list& stock, const std::uint32_t type) // old, new
		{
			std::set<std::uint32_t> taken;
			std::map<std::uint32_t, std::uint32_t> slots;
			for (const auto& instruction : body)
			{
				if (dxbc::is_declaration(instruction) && !instruction.operands.empty() && instruction.operands[0].type == type)
				{
					const auto slot = dxbc::find_free_slot(stock, type, taken);
					taken.insert(slot);
					slots.emplace(get_index(instruction.operands[0]), slot);
				}
			}

			dxbc::relocate_slots(body, type, slots);
			return slots;
		}

		void move_surface_slots(surface_program& surface, instruction_list& body, const instruction_list& stock, gbuffer_program& result)
		{
			const auto textures = move_slots(body, stock, D3D10_SB_OPERAND_TYPE_RESOURCE);
			std::map<std::uint32_t, light_texture> light_textures;
			std::set<std::uint32_t> normal_textures;
			for (const auto& [from, to] : textures)
			{
				if (const auto light = surface.light_textures.find(from); light != surface.light_textures.end())
				{
					light_textures.emplace(to, light->second);
				}

				if (surface.normal_textures.contains(from))
				{
					normal_textures.insert(to);
				}
			}

			surface.light_textures = std::move(light_textures);
			surface.normal_textures = std::move(normal_textures);
			result.texture_slots.emplace();
			result.sampler_slots.emplace();
			for (const auto& [from, to] : textures)
			{
				result.texture_slots->emplace(to, from);
			}

			for (const auto& [from, to] : move_slots(body, stock, D3D10_SB_OPERAND_TYPE_SAMPLER))
			{
				result.sampler_slots->emplace(to, from);
			}
		}

		void replace_material(instruction_list& stock, const forward_slots& slots, const surface_values& values, const std::uint32_t face, const float glow_scale) // what the stock shader reads from its own pictures
		{
			const auto gloss = values.reflection, normal = values.scratch + 3;
			dxbc::rewrite(stock, [&](assembler& a, const instruction_t& instruction)
			{
				const auto* texture = find_resource(instruction);
				const auto slot = texture ? get_index(*texture) : 32;
				const auto is_lod = instruction.opcode.type == D3D10_1_SB_OPCODE_LOD;
				if (slot == slots.reveal || (is_lod && slot == slots.color))
				{
					write_constant_sample(a, instruction, {});
				}
				else if (slot == slots.occlusion)
				{
					write_constant_sample(a, instruction, {1.0f, 1.0f, 1.0f, 1.0f});
				}
				else if (slot == slots.color || slot == slots.normal || slot == slots.gloss)
				{
					operand_t value = asm_::r(slot == slots.color ? values.albedo : slot == slots.normal ? normal : gloss).xyzw().swz();
					std::ranges::copy(texture->components.names, value.components.names);
					a.mov(instruction.operands[0], value);
				}
				else
				{
					return false;
				}

				return true;
			});

			const operand_t specular = asm_::r(values.specular).xyzx().swz();
			for (auto& instruction : stock)
			{
				if (dxbc::is_declaration(instruction))
				{
					continue;
				}

				for (auto& operand : instruction.operands)
				{
					if (operand.type == D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER && get_index(operand) == 0)
					{
						const auto row = operand.indices[1].value.uint32;
						if (row != 10 && row != 11)
						{
							throw std::runtime_error(std::format("the stock glass reads the material constant {}", row));
						}

						const auto& names = operand.components.names;
						const auto literal = row == 10 ? dxbc::float_row(1.0f, 1.0f, 1.0f, 1.0f) : dxbc::float_row(0.0f, 16.0f, 0.0f, 0.0f); // tint and bumps, range of the gloss
						const auto count = operand.components.selection_mode == D3D10_SB_OPERAND_4_COMPONENT_SELECT_1_MODE ? 1u : 4u;
						const auto extensions = operand.extensions;
						operand = dxbc::uint_literals(literal[names[0]], literal[names[1 % count]], literal[names[2 % count]], literal[names[3 % count]]);
						operand.extensions = extensions;
					}
					else if (is_literal_color(operand, 0.96f)) // the color has no part of the mirror light
					{
						operand = asm_::l(1.0f, 1.0f, 1.0f, 0.0f);
					}
					else if (glow_scale > 0.0f && is_literal_color(operand, 0.04f) && &operand == &instruction.operands[2]) // the mirror light makes room
					{
						instruction.operands[1] = asm_::r(values.emission).xyzx().swz();
						operand = asm_::l(glow_scale, glow_scale, glow_scale, 0.0f);
					}
					else if (is_literal_color(operand, 0.04f))
					{
						operand = specular;
					}
					else if (is_literal_color(operand, -0.04f))
					{
						operand = dxbc::negate(specular);
					}
					else if (operand.type == D3D10_SB_OPERAND_TYPE_INPUT && slots.face_register && get_index(operand) == *slots.face_register)
					{
						get_index(operand) = face;
					}
				}
			}
		}
	}

	bool has_constant_alpha(const std::string& vertex_program)
	{
		auto vertex = shader_object::parse(vertex_program);
		if (!dxbc::has_signature_element(vertex, alys::shader::chunk_osgn, "COLOR", 0))
		{
			return false;
		}

		const auto color = find_output(vertex, "COLOR", 0);
		return std::ranges::any_of(vertex.get_instructions(), [color](const instruction_t& instruction)
		{
			return instruction.opcode.type == D3D10_SB_OPCODE_MOV && instruction.operands[0].type == D3D10_SB_OPERAND_TYPE_OUTPUT && get_index(instruction.operands[0]) == color
				&& instruction.operands[0].components.mask == 8 && instruction.operands[1].type == D3D10_SB_OPERAND_TYPE_IMMEDIATE32;
		});
	}

	vertex_color add_vertex_color(const std::string& program, const std::optional<vertex_layers>& layers)
	{
		auto vertex = shader_object::parse(program);
		auto& instructions = vertex.get_instructions();
		auto& outputs = vertex.get_signatures()[alys::shader::chunk_osgn];
		dxbc::check_single_return(instructions, "the vertex shader");

		auto next = 0u;
		for (const auto& element : outputs)
		{
			next = std::max(next, element.register_ + 1);
		}

		auto& color = dxbc::find_signature_element(vertex, alys::shader::chunk_isgn, [](const auto& element) { return element.name == "COLOR" && element.semantic_index == 0; }, "COLOR0");
		color.rw_mask = 15;
		for (auto& instruction : instructions)
		{
			if (dxbc::is_input_declaration(instruction) && get_index(instruction.operands[0]) == color.register_)
			{
				instruction.operands[0].components.mask = 15;
			}
		}

		const auto input = color.register_;
		vertex.add_output("TEXCOORD", vertex_color_semantic, "xyzw", next, alys::shader::NONE, alys::shader::format_float, "");
		dxbc::insert_prologue(instructions, dxbc::assemble([&](assembler& a) { a.dcl_output(asm_::o(next).xyzw()); }));
		dxbc::insert_prologue(instructions, dxbc::assemble([&](assembler& a) { a.mov(asm_::o(next).xyzw(), asm_::v(input).xyzw()); }));
		vertex_color result{{}, next, {}};
		if (layers)
		{
			add_layers(vertex, *layers, next + 1, result);
		}

		result.program = vertex.serialize();
		return result;
	}

	gbuffer_program make_gbuffer_program(const surface_program& surface, const std::string& stock_program, const vertex_color& vertex_program)
	{
		auto source = shader_object::parse(surface.program);
		auto vertex = shader_object::parse(vertex_program.program);
		auto pixel = shader_object::parse(stock_program);
		const auto& body = source.get_instructions();
		dxbc::check_single_return(body, "the surface shader");
		dxbc::check_writes_only_o0(source, "the surface shader");

		auto& instructions = pixel.get_instructions();
		gbuffer_program result{};
		instruction_list ground;
		if (surface.blend != surface_blend::none && !scales_ground(surface.blend) && surface.blend != surface_blend::additive)
		{
			result.ground_slot = find_free_slot(body);
			ground = take_ground_read(instructions, *result.ground_slot);
		}

		instructions = keep_extra_outputs(instructions);

		auto& signature = pixel.get_signatures()[alys::shader::chunk_isgn];
		std::erase_if(signature, [&](const auto& element) { return element.name == "SV_IsFrontFace"; });
		std::erase_if(instructions, [](const instruction_t& instruction) { return instruction.opcode.type == D3D10_SB_OPCODE_DCL_INPUT_PS_SGV; });
		const auto face = add_surface_inputs(source, pixel, vertex_program, false);
		const auto values = run_passes(surface, source, pixel, vertex, vertex_program, face);
		auto code = values.code;
		const auto& inputs = values.inputs;
		const auto is_plain_normal = has_plain_normal(surface, source.get_instructions());
		const auto scratch = values.scratch, albedo = values.albedo, emission = values.emission, specular = values.specular, reflection = values.reflection;
		if (surface.lets_light_through)
		{
			std::ranges::move(dxbc::assemble([&](assembler& a) // BO3 reads the light from behind in place of the mirror color
			{
				const auto through = asm_::r(values.through), share = asm_::cb(0, leaf_row);
				a.add(through.xyz(), through.xyzx(), asm_::r(emission).xyzx().neg());
				a.mad(asm_::r(albedo).xyz(), through.xyzx(), share.select("xxxx"), asm_::r(albedo).xyzx());
				a.mad(asm_::r(specular).xyz(), through.xyzx(), share.select("yyyy"), asm_::r(albedo).xyzx());
			}), std::back_inserter(code));
		}

		std::ranges::move(dxbc::assemble([&](assembler& a)
		{
			const auto normal = asm_::r(scratch + 3);
			a.add(asm_::r(specular).xyz(), asm_::r(specular).xyzx(), asm_::r(albedo).xyzx().neg());
			a.max(asm_::r(specular).xyz(), asm_::r(specular).xyzx(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			if (surface.lets_light_through)
			{
				share_with_neighbor(a, specular, values.through, scratch, 0);
			}

			a.add(asm_::r(albedo).xyz(), asm_::r(albedo).xyzx(), asm_::r(emission).xyzx().neg());
			if (scales_ground(surface.blend) || surface.blend == surface_blend::additive)
			{
				const auto is_additive = surface.blend == surface_blend::additive;
				a.mov(asm_::o(0).xyz(), asm_::r(is_additive ? albedo : emission).xyzx());
				a.mov(asm_::o(0).w(), asm_::l(is_additive ? 0.0f : 1.0f)); // keeps the ground
				for (const auto target : {1u, 2u})
				{
					a.mov(asm_::o(target).xyzw(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
				}

				a.ret();
				return;
			}

			if (surface.blend == surface_blend::none || surface.blend == surface_blend::solid)
			{
				a.mov(asm_::r(albedo).w(), asm_::l(1.0f));
			}
			else if (surface.blend == surface_blend::alpha)
			{
				a.mul(asm_::r(albedo).xyz(), asm_::r(albedo).xyzx(), asm_::r(albedo).select("wwww"));
				a.mul(asm_::r(specular).xyz(), asm_::r(specular).xyzx(), asm_::r(albedo).select("wwww"));
			}

			a.mov(asm_::o(0).xyzw(), asm_::r(albedo).xyzw());

			if (is_plain_normal)
			{
				write_mapped_normal(a, inputs, reflection, scratch + 3, scratch);
			}
			else
			{
				a.add(normal.xyz(), asm_::r(reflection).xyzx(), asm_::r(inputs.seen_normal).xyzx());
			}

			a.dp3(normal.w(), normal.xyzx(), normal.xyzx());
			a.rsq(normal.w(), normal.w());
			a.mul(normal.xyz(), normal.xyzx(), normal.select("wwww"));
			a.mad_sat(asm_::r(reflection).w(), asm_::r(reflection).w(), asm_::l(-1.0f / 6.0f), asm_::l(1.0f));
			if (ground.empty())
			{
				write_axis(a, inputs.seen_normal, scratch);
				write_normal(a, scratch + 3, scratch);
				a.mov(asm_::o(1).xy(), normal.select("xyxx"));
				a.mad(asm_::o(1).z(), asm_::r(reflection).w(), asm_::l(0.497556f * 16.0f / 17.0f), asm_::l(surface.lets_light_through ? 0.5f : 0.001466f)); // 2^(16 g) to 2^(17 g), from 0.5 on the sun counts on both sides
				a.mov(asm_::o(1).w(), asm_::r(scratch + 1).w());
			}
			else
			{
				a.ftou(asm_::r(emission).xy(), asm_::v(0).select("xyxx"));
				a.mov(asm_::r(emission).zw(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			}
		}), std::back_inserter(code));
		if (!ground.empty())
		{
			ground[0].operands[0] = asm_::r(emission).yw().mask();
			ground[0].operands[1] = asm_::r(emission).xyzw().swz();
			auto& names = ground[0].operands[2].components.names;
			names[1] = 2; // gloss to y, axis to w, each shell has its own order
			names[3] = 3;
			code.push_back(ground[0]);
		}

		std::ranges::move(dxbc::assemble([&](assembler& a)
		{
			if (scales_ground(surface.blend) || surface.blend == surface_blend::additive)
			{
				return;
			}

			if (!ground.empty())
			{
				const auto normal = asm_::r(scratch + 3), below = asm_::r(emission);
				write_ground_axis(a, emission, scratch);
				write_normal(a, scratch + 3, scratch);
				a.ge(below.z(), below.y(), asm_::l(0.5f));
				a.movc(below.z(), below.z(), asm_::l(0.5f), asm_::l(0.001466f)); // flag of the ground
				a.mad(normal.z(), asm_::r(reflection).w(), asm_::l(0.497556f * 16.0f / 17.0f), below.z());
				a.lt(below.y(), asm_::l(0.0f), below.y());
				a.and_(normal.xyz(), normal.xyzx(), below.select("yyyy"));
				a.mul(asm_::o(1).xyz(), normal.xyzx(), asm_::r(albedo).select("wwww"));
				a.mov(asm_::o(1).w(), asm_::r(albedo).w());
			}

			write_specular(a, specular, scratch, albedo, 0, surface.blend != surface_blend::none);
			a.ret();
		}), std::back_inserter(code));

		instructions.insert(instructions.end(), code.begin(), code.end());
		copy_declarations(surface, body, instructions);
		if (!ground.empty())
		{
			instructions.insert(instructions.begin() + 1, ground[1]);
		}

		clean_program(surface, pixel, result);
		result.program = pixel.serialize();
		return result;
	}

	gbuffer_program make_forward_program(surface_program surface, const std::string& stock_program, const vertex_color& vertex_program, const std::map<std::string_view, std::uint32_t>& stock_slots)
	{
		auto source = shader_object::parse(surface.program);
		auto vertex = shader_object::parse(vertex_program.program);
		auto pixel = shader_object::parse(stock_program);
		auto& body = source.get_instructions();
		dxbc::check_single_return(body, "the surface shader");
		dxbc::check_writes_only_o0(source, "the surface shader");

		auto& stock = pixel.get_instructions();
		auto& signature = pixel.get_signatures()[alys::shader::chunk_isgn];
		forward_slots slots{stock_slots.at("color"), stock_slots.at("reveal"), stock_slots.at("normal"), stock_slots.at("gloss"), stock_slots.at("occlusion"), {}};
		for (const auto& element : signature)
		{
			if (element.name == "SV_IsFrontFace")
			{
				slots.face_register = element.register_;
			}
			else if (element.name == "COLOR")
			{
				replace_input_color(stock, element);
			}
		}

		std::erase_if(signature, [](const auto& element) { return element.name == "SV_IsFrontFace" || element.name == "COLOR"; });
		std::erase_if(stock, [&](const instruction_t& instruction)
		{
			return instruction.opcode.type == D3D10_SB_OPCODE_DCL_INPUT_PS_SGV || (dxbc::is_declaration(instruction) && !instruction.operands.empty()
				&& instruction.operands[0].type == D3D10_SB_OPERAND_TYPE_RESOURCE && slots.contains(get_index(instruction.operands[0])));
		});

		gbuffer_program result{};
		move_surface_slots(surface, body, stock, result);
		const auto face = add_surface_inputs(source, pixel, vertex_program, true);
		const auto is_plain_normal = has_plain_normal(surface, source.get_instructions());
		const auto values = run_passes(surface, source, pixel, vertex, vertex_program, face);
		replace_material(stock, slots, values, face, surface.glow_scale);
		auto code = values.code;
		std::ranges::move(dxbc::assemble([&](assembler& a)
		{
			const auto albedo = asm_::r(values.albedo), specular = asm_::r(values.specular), reflection = asm_::r(values.reflection), normal = asm_::r(values.scratch + 3), work = asm_::r(values.scratch);
			a.add(specular.xyz(), specular.xyzx(), albedo.xyzx().neg());
			a.max(specular.xyz(), specular.xyzx(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			a.add(albedo.xyz(), albedo.xyzx(), asm_::r(values.emission).xyzx().neg());
			if (surface.glow_scale > 0.0f)
			{
				const auto emission = asm_::r(values.emission);
				a.mov(specular.xyz(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
				a.mov(albedo.xyz(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
				if (surface.blend == surface_blend::additive) // hides next to nothing
				{
					a.mov(albedo.w(), asm_::l(additive_alpha));
					a.mul(emission.xyz(), emission.xyzx(), asm_::l(1.0f / additive_alpha, 1.0f / additive_alpha, 1.0f / additive_alpha, 0.0f));
				}
				else if (surface.blend == surface_blend::premultiplied)
				{
					a.max(work.x(), albedo.w(), asm_::l(1.0f / 255.0f));
					a.div(emission.xyz(), emission.xyzx(), work.select("xxxx"));
				}
			}
			else if (surface.blend == surface_blend::premultiplied) // the state of BO3 multiplies with the alpha
			{
				a.max(work.x(), albedo.w(), asm_::l(1.0f / 255.0f));
				a.div(albedo.xyz(), albedo.xyzx(), work.select("xxxx"));
				a.div(specular.xyz(), specular.xyzx(), work.select("xxxx"));
			}

			if (is_plain_normal)
			{
				write_mapped_normal(a, values.inputs, values.reflection, values.scratch + 3, values.scratch);
			}
			else
			{
				a.add(normal.xyz(), reflection.xyzx(), asm_::r(values.inputs.seen_normal).xyzx());
			}

			a.dp3(normal.w(), normal.xyzx(), normal.xyzx());
			a.rsq(normal.w(), normal.w());
			a.mul(normal.xyz(), normal.xyzx(), normal.select("wwww"));
			a.dp3(work.x(), normal.xyzx(), asm_::r(values.inputs.tangent).xyzx());
			a.dp3(work.y(), normal.xyzx(), asm_::v(values.inputs.bitangent).xyzx());
			a.mad(normal.xy(), work.select("xyxx"), asm_::l(1.0f / 1.99219f), asm_::l(1.0f / 1.99219f)); // as the picture holds it
			a.mov(normal.zw(), asm_::l(0.0f, 0.0f, 0.0f, 0.0f));
			a.mad_sat(reflection.x(), reflection.w(), asm_::l(-1.0f / 6.0f), asm_::l(1.0f));
			a.mov(reflection.yzw(), reflection.select("xxxx"));
		}), std::back_inserter(code));
		dxbc::insert_prologue(stock, code);
		copy_declarations(surface, body, stock);
		clean_program(surface, pixel, result);
		result.program = pixel.serialize();
		return result;
	}
}
