#include <std_include.hpp>

#include "../../include.hpp"
#include "../gfximage.hpp"
#include "../techset.hpp"
#include "native.hpp"

#include "constants.hpp"
#include "pixel.hpp"
#include "vertex_pull.hpp"

#include <utils/cryptography.hpp>

namespace zonetool::iw7::converter::iw8::techset::native
{
	namespace
	{
		namespace target = zonetool::iw8;

		bool is_effect(const geometry type)
		{
			return type == geometry::effect_quad || type == geometry::effect_mesh || type == geometry::sun_sprite;
		}

		const MaterialTechnique* find_slot_technique(const Material* material, const std::int32_t slot)
		{
			const auto* asset = find_loaded_techset(material);
			auto index = 0u;
			for (auto i = 0; i < slot; i++)
			{
				index += (asset->techniqueMask[i >> 6] >> (i & 63)) & 1;
			}

			if (!((asset->techniqueMask[slot >> 6] >> (slot & 63)) & 1) || !asset->techniques[index])
			{
				return nullptr;
			}

			return asset->techniques[index];
		}

		std::int32_t get_flat_slot(const Material* material, const std::int32_t slot) // IW8 has no displacement for these surfaces
		{
			const auto* technique = find_slot_technique(material, slot);
			const auto tessellated = technique && technique->hdr.passCount && technique->passArray[0].hullShader;
			return tessellated && find_slot_technique(material, slot + TECHNIQUE_NO_DISPLACEMENT_DEPTH_PREPASS) ? slot + TECHNIQUE_NO_DISPLACEMENT_DEPTH_PREPASS : slot;
		}

		const MaterialTechnique* find_technique(const Material* material, const std::int32_t slot)
		{
			return find_slot_technique(material, get_flat_slot(material, slot));
		}

		const MaterialPass* find_pass(const Material* material, const std::int32_t slot)
		{
			const auto* technique = find_technique(material, slot);
			if (!technique)
			{
				return nullptr;
			}

			if (technique->hdr.passCount != 1)
			{
				throw std::runtime_error(utils::string::va("technique %d has %u passes", slot, technique->hdr.passCount));
			}

			return technique->passArray;
		}

		const GfxStateBits& get_source_state(const Material* asset, const std::int32_t slot, const std::uint32_t pass = 0)
		{
			const auto entry = asset->stateBitsEntry[get_flat_slot(asset, slot)] + pass;
			if (!asset->stateBitsTable || entry >= asset->stateBitsCount)
			{
				throw std::runtime_error(utils::string::va("technique %d has no state bits", slot));
			}

			return asset->stateBitsTable[entry];
		}

		state_bits get_state(const Material* asset, const std::int32_t slot, const std::uint32_t pass = 0)
		{
			iw7_load_state state;
			std::copy_n(get_source_state(asset, slot, pass).loadBits, state.size(), state.begin());
			return to_iw8_state(state);
		}

		template <typename Shader>
		Shader* find_loaded(const XAssetType type, Shader* shader)
		{
			if (shader && !shader->prog.loadDef.program)
			{
				if (const auto loaded = static_cast<Shader*>(db_find_asset(type, shader->name)))
				{
					return loaded;
				}
			}

			return shader;
		}

		void move_source_constants(shader_stage& stage)
		{
			std::map<std::uint32_t, std::uint32_t> buffers;
			for (auto& [group, arg] : stage.source_args)
			{
				if (arg.type == MTL_ARG_CODE_CONST || arg.type == MTL_ARG_LITERAL_CONST)
				{
					buffers.emplace(group, IW7_CONSTANT_BUFFER_BASE + group); // material constants stay in their buffer
					group = static_cast<arg_group>(IW7_CONSTANT_BUFFER_BASE + group);
				}
			}

			relocate_slots(stage.instructions(), D3D10_SB_OPERAND_TYPE_CONSTANT_BUFFER, buffers);
		}

		template <typename Shader>
		std::shared_ptr<shader_stage> make_stage(const MaterialPass& pass, const Shader* shader, const std::uint8_t source_flag, const target::MaterialShaderStageFlags flag)
		{
			const auto& program = shader->prog.loadDef;
			if (!program.program || !program.programSize)
			{
				throw std::runtime_error(utils::string::va("shader \"%s\" has no program", shader->name));
			}

			auto stage = std::make_shared<shader_stage>();
			stage->flag = flag;
			stage->name = shader->name;
			stage->program = alys::shader::shader_object::parse(std::string(reinterpret_cast<const char*>(program.program), program.programSize));
			stage->source_args = collect_args(pass, source_flag);
			move_source_constants(*stage);
			return stage;
		}

		std::map<std::uint32_t, std::uint8_t> get_sampler_states(const Material* asset)
		{
			std::map<std::uint32_t, std::uint8_t> states;
			for (auto i = 0; asset->textureTable && i < asset->textureCount; i++)
			{
				states.emplace(asset->textureTable[i].nameHash, asset->textureTable[i].samplerState);
			}

			return states;
		}

		converted_pass convert_pass(const Material* asset, const MaterialPass& pass, const geometry type, const pixel_options& options, const std::optional<prepass_options>& prepass,
			const MaterialPass* multiply = nullptr, const model_motion motion = model_motion::none, const model_draws draws = MODEL_DRAWS_SCENE)
		{
			if (pass.hullShader || pass.domainShader)
			{
				throw std::runtime_error("tessellation");
			}

			const auto* vertex_shader = find_loaded(ASSET_TYPE_VERTEXSHADER, pass.vertexShader);
			const auto* pixel_shader = find_loaded(ASSET_TYPE_PIXELSHADER, pass.pixelShader);
			if (!vertex_shader)
			{
				throw std::runtime_error("pass without a vertex shader");
			}

			converted_pass result;
			result.vertex = make_stage(pass, vertex_shader, MTL_SHADER_STAGE_VS, target::MTL_SHADER_STAGE_VS);
			const auto normal_output = prepass ? std::optional(get_output_count(*result.vertex)) : std::nullopt;
			convert_vertex_inputs(*result.vertex, type, pass.vertexDecl, normal_output, prepass ? prepass->motion : motion, draws);
			convert_constants(*result.vertex, options.fogged);
			bind_vertex_resources(*result.vertex, get_sampler_states(asset));
			finish_stage(*result.vertex);
			make_precise(result.vertex->instructions());

			const auto has_pixel_shader = pixel_shader && std::string_view(pixel_shader->name) != "null.hlsl";
			if (has_pixel_shader)
			{
				result.pixel = make_stage(pass, pixel_shader, MTL_SHADER_STAGE_PS, target::MTL_SHADER_STAGE_PS);
				if (multiply)
				{
					append_multiply_pass(*result.pixel, *make_stage(*multiply, find_loaded(ASSET_TYPE_PIXELSHADER, multiply->pixelShader), MTL_SHADER_STAGE_PS, target::MTL_SHADER_STAGE_PS));
				}

				bind_pixel_resources(*result.pixel, get_sampler_states(asset), options);
				convert_lighting(*result.pixel, options);
				convert_constants(*result.pixel, options.fogged, options.fogged ? add_atmosphere(*result.pixel) : std::nullopt);
			}
			else if (prepass)
			{
				result.pixel = std::make_shared<shader_stage>(make_prepass_pixel());
			}

			if (!result.pixel)
			{
				return result;
			}

			if (prepass)
			{
				write_prepass(*result.pixel, *normal_output, *prepass);
			}

			convert_outputs(*result.pixel, options);
			if (type == geometry::interface_2d)
			{
				convert_interface_output(*result.pixel);
			}

			finish_stage(*result.pixel);
			check_linkage(result.vertex->program, result.pixel->program, result.pixel->name);
			return result;
		}

		unsigned char select_layout(const geometry type, const unsigned char world, const unsigned char brush, const unsigned char static_model)
		{
			return type == geometry::world ? world : type == geometry::brush ? brush : static_model;
		}

		void add_prepass(const Material* asset, const geometry type, std::vector<converted_pass>& passes)
		{
			const auto* pass = find_pass(asset, TECHNIQUE_DEPTH_PREPASS);
			if (!pass)
			{
				return;
			}

			auto converted = convert_pass(asset, *pass, type, {}, prepass_options{});
			auto state = get_state(asset, TECHNIQUE_DEPTH_PREPASS);
			state.blend = 0xFFFFFF0F00000000;
			if (!converted.pixel->resources.empty())
			{
				state.depth_stencil_rasterizer |= IW8_DEPTH_ALPHA_TEST;
			}

			technique_plan plan
			{
				target::TECHNIQUE_DEPTH_PREPASS, "TECHNIQUE_DEPTH_PREPASS", {{0x16, {0x06, 0x11}}, {0x16, {0x10, 0x11}}}, 2,
				type == geometry::static_model || type == geometry::glass_piece ? 0u : 0x18100u,
				select_layout(type, target::MTL_CONSTANT_LAYOUT_WORLD_AUX_QUERY, target::MTL_CONSTANT_LAYOUT_BMODEL_AUX_QUERY, target::MTL_CONSTANT_LAYOUT_SMODEL), state,
			};

			if (type == geometry::glass_piece)
			{
				plan.layout = target::MTL_CONSTANT_LAYOUT_GLASS;
			}

			converted.plans.emplace_back(plan);
			if (type == geometry::brush)
			{
				plan.type = target::TECHNIQUE_DEPTH_PREPASS_VELRGD; // TODO: velocity output
				plan.name = "TECHNIQUE_DEPTH_PREPASS_VELRGD";
				plan.layout = target::MTL_CONSTANT_LAYOUT_BMODEL_VEL;
				converted.plans.emplace_back(plan);
			}

			passes.emplace_back(std::move(converted));
		}

		void add_shadow(const Material* asset, const geometry type, std::vector<converted_pass>& passes)
		{
			const auto* pass = find_pass(asset, TECHNIQUE_BUILD_SHADOWMAP_DEPTH);
			if (!pass)
			{
				return;
			}

			auto converted = convert_pass(asset, *pass, type, {}, {}, nullptr, model_motion::none, MODEL_DRAWS_SHADOW);
			const auto alpha_test = converted.pixel != nullptr;
			auto state = get_state(asset, TECHNIQUE_BUILD_SHADOWMAP_DEPTH);
			state.blend = 0xFFFFFFFF00000000;
			if (alpha_test)
			{
				state.depth_stencil_rasterizer |= IW8_DEPTH_ALPHA_TEST;
			}

			technique_plan plan
			{
				target::TECHNIQUE_BUILD_SHADOWMAP_DEPTH, "TECHNIQUE_BUILD_SHADOWMAP_DEPTH", {{0x14, {}}}, 0,
				type == geometry::dynamic_model ? 0x2u : type == geometry::static_model ? 0u : alpha_test ? 0x18100u : 0x8100u,
				alpha_test ? select_layout(type, target::MTL_CONSTANT_LAYOUT_WORLD_AUX, target::MTL_CONSTANT_LAYOUT_BMODEL_AUX, target::MTL_CONSTANT_LAYOUT_SMODEL)
					: select_layout(type, target::MTL_CONSTANT_LAYOUT_WORLD, target::MTL_CONSTANT_LAYOUT_BMODEL, target::MTL_CONSTANT_LAYOUT_SMODEL), state,
			};

			if (type == geometry::dynamic_model)
			{
				plan.layout = target::MTL_CONSTANT_LAYOUT_XMODEL;
			}

			converted.plans.emplace_back(plan);
			plan.type = target::TECHNIQUE_BUILD_SHADOWMAP_DEPTH_BACK_FACE;
			plan.name = "TECHNIQUE_BUILD_SHADOWMAP_DEPTH_BACK_FACE";
			if (plan.state.depth_stencil_rasterizer & IW8_DEPTH_CULL_MASK)
			{
				plan.state.depth_stencil_rasterizer ^= IW8_DEPTH_CULL_MASK;
			}

			converted.plans.emplace_back(plan);
			passes.emplace_back(std::move(converted));
		}

		void add_dynamic_prepass(const Material* asset, std::vector<converted_pass>& passes)
		{
			struct motion_plan
			{
				model_motion motion;
				std::uint64_t buffer_flags;
				unsigned char layout;
				std::array<target::MaterialTechniqueType, 3> types; // normal, object id, stencil
				std::array<const char*, 3> names;
			};

			const auto* pass = find_pass(asset, TECHNIQUE_DEPTH_PREPASS);
			if (!pass)
			{
				return;
			}

			const auto motions = std::to_array<motion_plan>(
			{
				{model_motion::none, 0x2, target::MTL_CONSTANT_LAYOUT_XMODEL,
					{target::TECHNIQUE_DEPTH_PREPASS, target::TECHNIQUE_DEPTH_PREPASS_OBJECTID, target::TECHNIQUE_DEPTH_PREPASS_STENCIL},
					{"TECHNIQUE_DEPTH_PREPASS", "TECHNIQUE_DEPTH_PREPASS_OBJECTID", "TECHNIQUE_DEPTH_PREPASS_STENCIL"}},
				{model_motion::rigid, 0x8, target::MTL_CONSTANT_LAYOUT_XMODEL_VEL,
					{target::TECHNIQUE_DEPTH_PREPASS_VELRGD, target::TECHNIQUE_DEPTH_PREPASS_OBJECTID_VELRGD, target::TECHNIQUE_DEPTH_PREPASS_STENCIL_VELRGD},
					{"TECHNIQUE_DEPTH_PREPASS_VELRGD", "TECHNIQUE_DEPTH_PREPASS_OBJECTID_VELRGD", "TECHNIQUE_DEPTH_PREPASS_STENCIL_VELRGD"}},
				{model_motion::skinned, 0x1010, target::MTL_CONSTANT_LAYOUT_XMODEL_VEL_SKIN,
					{target::TECHNIQUE_DEPTH_PREPASS_VELSKN, target::TECHNIQUE_DEPTH_PREPASS_OBJECTID_VELSKN, target::TECHNIQUE_DEPTH_PREPASS_STENCIL_VELSKN},
					{"TECHNIQUE_DEPTH_PREPASS_VELSKN", "TECHNIQUE_DEPTH_PREPASS_OBJECTID_VELSKN", "TECHNIQUE_DEPTH_PREPASS_STENCIL_VELSKN"}},
			});

			const auto source = get_state(asset, TECHNIQUE_DEPTH_PREPASS);
			const auto cull = source.depth_stencil_rasterizer & IW8_DEPTH_CULL_MASK;
			const auto add = [&](converted_pass converted, const motion_plan& entry, const std::uint32_t kind, const std::uint64_t depth, const std::uint64_t blend)
			{
				const auto alpha_test = converted.pixel && !converted.pixel->resources.empty();
				const auto stencil = kind == 2;
				converted.plans.push_back({entry.types[kind], entry.names[kind],
					stencil ? std::vector<target::MaterialRenderTargetFormat>{{0x16, {}}}
						: std::vector<target::MaterialRenderTargetFormat>{{0x16, {0x06, 0x11}}, {0x16, {0x10, 0x11}}},
					static_cast<unsigned char>(stencil ? 0 : 2), entry.buffer_flags, entry.layout,
					{depth | cull | (alpha_test ? IW8_DEPTH_ALPHA_TEST : 0), blend}});
				passes.emplace_back(std::move(converted));
			};

			for (const auto& entry : motions)
			{
				const auto moving = entry.motion != model_motion::none;
				add(convert_pass(asset, *pass, geometry::dynamic_model, {}, prepass_options{entry.motion, false}), entry, 0,
					moving ? 0x5400040000002E00 : source.depth_stencil_rasterizer & ~IW8_DEPTH_CULL_MASK, moving ? 0xFFFFFF0300000000 : 0xFFFFFF0F00000000);
				add(convert_pass(asset, *pass, geometry::dynamic_model, {}, prepass_options{entry.motion, true}), entry, 1, 0x7400200000002E00, 0xFFFFFF0000000000);
				add(convert_pass(asset, *pass, geometry::dynamic_model, {}, {}, nullptr, entry.motion), entry, 2,
					moving ? 0x7400640000002C00 : 0x7400600000002C00, 0xFFFFFFFF00000000);
			}
		}

		void add_scope_stencil(const Material* asset, std::vector<converted_pass>& passes)
		{
			const auto slots = std::to_array<std::int32_t>({TECHNIQUE_DEPTH_PREPASS, TECHNIQUE_UNLIT, TECHNIQUE_EMISSIVE, (TECHNIQUE_LIT + 5)});
			const auto slot = std::ranges::find_if(slots, [&](const std::int32_t entry) { return find_technique(asset, entry) != nullptr; });
			if (slot == slots.end())
			{
				throw std::runtime_error("scope stencil without a technique");
			}

			auto converted = convert_pass(asset, *find_pass(asset, *slot), geometry::dynamic_model, {}, {});
			converted.pixel = nullptr;
			for (const auto first : {target::TECHNIQUE_DEPTH_PREPASS, target::TECHNIQUE_DEPTH_PREPASS_OBJECTID})
			{
				for (auto i = 0; i < 9; i++)
				{
					converted.plans.push_back({static_cast<target::MaterialTechniqueType>(first + i), "TECHNIQUE_DEPTH_PREPASS",
						{{0x16, {0x06, 0x11}}, {0x16, {0x10, 0x11}}}, 2, 0x2, target::MTL_CONSTANT_LAYOUT_XMODEL, {0x800080000002C01, 0xFFFFFFFF00000000}});
				}
			}

			passes.emplace_back(std::move(converted));
		}

		bool reads_scene_color(const shader_stage& stage)
		{
			return std::ranges::any_of(stage.resources, [](const auto& entry)
			{
				return entry.second.type == target::MTL_ARG_CODE_TEXTURE && entry.second.source == CODE_TEXTURE_RESOLVED_SCENE;
			});
		}

		void add_sky(const Material* asset, const MaterialPass& pass, std::vector<converted_pass>& passes)
		{
			auto converted = convert_pass(asset, pass, geometry::world, {.exposed = true}, {});
			technique_plan plan
			{
				target::TECHNIQUE_EMISSIVE, "TECHNIQUE_EMISSIVE", {{0x16, {0x20}}}, 1, 0x8100, target::MTL_CONSTANT_LAYOUT_WORLD, get_state(asset, (TECHNIQUE_LIT + 5)),
			};

			converted.plans.emplace_back(plan);
			plan.type = target::TECHNIQUE_LIT_FORWARDPLUS_BITMASK;
			plan.name = "TECHNIQUE_LIT_FORWARDPLUS_BITMASK";
			converted.plans.emplace_back(plan);
			passes.emplace_back(std::move(converted));
		}

		void add_scene(const Material* asset, const geometry type, std::vector<converted_pass>& passes, native_techset& result)
		{
			const auto slots = std::to_array<std::int32_t>({(TECHNIQUE_LIT + 5), TECHNIQUE_EMISSIVE, TECHNIQUE_UNLIT});
			const auto slot = std::ranges::find_if(slots, [&](const std::int32_t entry) { return find_technique(asset, entry) != nullptr; });
			if (slot == slots.end())
			{
				return;
			}

			const auto& technique = *find_technique(asset, *slot);
			const auto* pass = technique.passArray;
			const MaterialPass* multiply_pass = nullptr;
			auto state = get_state(asset, *slot);
			const auto multiply = is_multiply_blend(get_source_state(asset, *slot).loadBits[2]);
			if (technique.hdr.passCount == 2 && multiply && (get_state(asset, *slot, 1).blend & IW8_BLEND_COLOR_MASK) == IW8_BLEND_COLOR_ADD)
			{
				multiply_pass = pass++;
				state.blend = IW8_BLEND_MULTIPLY_ADD;
			}
			else if (technique.hdr.passCount != 1)
			{
				throw std::runtime_error(utils::string::va("technique %d has %u passes", *slot, technique.hdr.passCount));
			}

			result.blended = state.blend != 0;
			const pixel_options options
			{
				.fogged = result.blended,
				.exposed = type != geometry::interface_2d && (!multiply || multiply_pass),
				.lightmapped = (pass->codeSamplerMask & 0x7) != 0,
			};

			auto converted = convert_pass(asset, *pass, type, options, {}, multiply_pass);
			if (!converted.pixel)
			{
				return;
			}

			if (type == geometry::interface_2d)
			{
				state.depth_stencil_rasterizer = 0;
				converted.plans.push_back({target::TECHNIQUE_EMISSIVE, "TECHNIQUE_EMISSIVE", {{0x00, {0x1E}}, {0x00, {0x07}}, {0x00, {0x10}}}, 1, 0,
					target::MTL_CONSTANT_LAYOUT_NONE, state});
				passes.emplace_back(std::move(converted));
				return;
			}

			result.lit = *slot == (TECHNIQUE_LIT + 5);
			result.reads_scene = result.blended && reads_scene_color(*converted.pixel);
			const auto single_target = multiply_pass || result.reads_scene || is_dual_source_blend(get_source_state(asset, *slot).loadBits[2]);
			if (result.blended && !single_target)
			{
				state.blend |= IW8_BLEND_FIRST_TARGET;
			}

			const auto effect = is_effect(type);
			converted.plans.push_back(
			{
				effect ? target::TECHNIQUE_EMISSIVE : target::TECHNIQUE_LIT_FORWARDPLUS_BITMASK, effect ? "TECHNIQUE_EMISSIVE" : "TECHNIQUE_LIT_FORWARDPLUS_BITMASK",
				{single_target ? target::MaterialRenderTargetFormat{0x16, {0x20}} : target::MaterialRenderTargetFormat{0x16, {0x20, 0x01}}},
				static_cast<unsigned char>(single_target ? 1 : 2),
				type == geometry::dynamic_model ? 0x4u : type == geometry::static_model || type == geometry::glass_piece || effect ? 0u : 0x18100u,
				type == geometry::dynamic_model ? static_cast<unsigned char>(target::MTL_CONSTANT_LAYOUT_XMODEL_LIT_PROBE_OBJ)
					: type == geometry::glass_piece ? static_cast<unsigned char>(target::MTL_CONSTANT_LAYOUT_GLASS)
					: effect ? static_cast<unsigned char>(target::MTL_CONSTANT_LAYOUT_NONE)
					: select_layout(type, target::MTL_CONSTANT_LAYOUT_WORLD_LIT_LMAP, target::MTL_CONSTANT_LAYOUT_BMODEL_LIT_LMAP, target::MTL_CONSTANT_LAYOUT_SMODEL_LIT_PROBE), state,
			});

			passes.emplace_back(std::move(converted));
		}

		bool is_scope_stencil(const Material* asset)
		{
			return std::string_view(asset->techniqueSet->name).contains("scope_ui_stencil");
		}

		void collect_material_inputs(const std::vector<converted_pass>& passes, native_techset& result)
		{
			std::set<std::uint32_t> textures;
			std::set<std::uint32_t> constants;
			for (const auto& pass : passes)
			{
				for (const auto& stage : {pass.vertex, pass.pixel})
				{
					if (!stage)
					{
						continue;
					}

					for (const auto& [slot, binding] : stage->resources)
					{
						if (binding.type == target::MTL_ARG_MATERIAL_TEXTURE)
						{
							textures.emplace(binding.source);
						}
					}

					const auto usage = collect_usage(stage->instructions());
					if (const auto rows = usage.rows.find(IW8_BUFFER_MATERIAL); rows != usage.rows.end())
					{
						for (const auto row : rows->second)
						{
							constants.emplace(stage->material_constants.at(row));
						}
					}
				}
			}

			result.textures.assign(textures.begin(), textures.end());
			result.constants.assign(constants.begin(), constants.end());
		}

		std::uint64_t get_flags(const native_techset& techset, const geometry type, const bool alpha_test)
		{
			if (techset.reads_scene)
			{
				return techset.lit ? 0x1C04010001 : 0x800000020;
			}

			if (techset.sky || techset.interface_2d || techset.scope_stencil)
			{
				return 0x20;
			}

			if (is_effect(type))
			{
				return type == geometry::sun_sprite ? 0x600 : 0x400;
			}

			if (type == geometry::dynamic_model)
			{
				return techset.blended ? 0x4010000 : alpha_test ? 0x40000A0 : 0x4001020;
			}

			if (type == geometry::glass_piece)
			{
				return techset.blended ? 0x1004000000 : 0x4001020;
			}

			const auto world = type != geometry::static_model;
			if (techset.blended)
			{
				return world ? 0x1404010001 : 0x4010000;
			}

			if (alpha_test)
			{
				return world ? 0x14040000A1 : 0x10040000A1;
			}

			return world ? 0x404001020 : 0x4001020;
		}

		std::vector<unsigned char> get_vertex_decls(const geometry type, const target::MaterialTechniqueType technique)
		{
			switch (type)
			{
			case geometry::static_model:
			case geometry::dynamic_model:
				return technique == target::TECHNIQUE_LIT_FORWARDPLUS_BITMASK ? std::vector<unsigned char>{5, 6} : std::vector<unsigned char>{2, 5, 6};
			case geometry::effect_mesh:
				return {22};
			case geometry::sun_sprite:
			case geometry::interface_2d:
				return {1, 22};
			case geometry::effect_quad:
			case geometry::glass_piece:
				return {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 22, 23};
			default:
				return {0};
			}
		}

		std::vector<unsigned char> get_input_elements(shader_stage& stage)
		{
			const std::map<std::string_view, unsigned char> elements =
			{
				{"POSITION", target::MTL_INPUT_POSITION},
				{"COLOR", target::MTL_INPUT_COLOR},
				{"TEXCOORD", target::MTL_INPUT_TEXCOORD},
				{"NORMAL", target::MTL_INPUT_NORMAL},
				{"TANGENT", target::MTL_INPUT_TANGENT},
				{"EMITTER_INDEX", target::MTL_INPUT_EMITTER_INDEX},
				{"LIGHTING_TEXCOORD", target::MTL_INPUT_LIGHTING_TEXCOORD},
			};

			std::vector<unsigned char> result;
			for (const auto& input : stage.program.get_signatures()[alys::shader::chunk_isgn])
			{
				if (!std::string_view(input.name).starts_with("SV_"))
				{
					result.emplace_back(elements.at(input.name));
				}
			}

			return result;
		}

		void dump_techset(const native_techset& techset, const std::vector<converted_pass>& passes, const geometry type)
		{
			utils::memory::allocator allocator;
			std::map<target::MaterialTechniqueType, target::MaterialTechnique*> techniques;
			const auto suffix = utils::cryptography::sha1::compute(techset.name, true).substr(0, 16);
			auto* empty_pixel_shader = make_empty_pixel_shader(allocator);
			auto alpha_test = false;
			auto animated_verts = false;
			auto directional_effect = false;
			for (const auto& pass : passes)
			{
				const auto vertex_program = pass.vertex->program.serialize();
				check_program(vertex_program, pass.vertex->name);
				auto* vertex = make_shader<target::MaterialVertexShader>(vertex_program, allocator);
				target::vertex_shader::dump(vertex);

				auto* pixel = empty_pixel_shader;
				if (pass.pixel)
				{
					const auto pixel_program = pass.pixel->program.serialize();
					check_program(pixel_program, pass.pixel->name);
					pixel = make_shader<target::MaterialPixelShader>(pixel_program, allocator);
					target::pixel_shader::dump(pixel);
				}

				std::vector<target::MaterialShaderArgument> args;
				add_stage_args(*pass.vertex, techset.textures, techset.constants, args);
				if (pass.pixel)
				{
					add_stage_args(*pass.pixel, techset.textures, techset.constants, args);
				}

				std::ranges::sort(args, {}, [](const target::MaterialShaderArgument& arg)
				{
					return std::tuple(arg.type, arg.type == target::MTL_ARG_MATERIAL_TEXTURE ? arg.index : arg.dest, arg.shader);
				});

				const auto after_prim = std::ranges::stable_partition(args, [](const target::MaterialShaderArgument& arg)
				{
					return arg.type == target::MTL_ARG_CODE_CONST && arg.index == target::CONST_SRC_CODE_WORLD_MATRIX;
				}).begin();
				const auto object_args = std::ranges::stable_partition(after_prim, args.end(), [](const target::MaterialShaderArgument& arg)
				{
					return arg.type == target::MTL_ARG_CODE_CONST && (arg.index == target::CONST_SRC_CODE_OBJECT_ID || arg.index == target::CONST_SRC_CODE_HDR_OUTPUT_TRANSFORM);
				});

				directional_effect |= std::ranges::any_of(args, [](const target::MaterialShaderArgument& arg)
				{
					return arg.type == target::MTL_ARG_CODE_TEXTURE && arg.index == CODE_TEXTURE_EFFECT_LIGHTMAP_SH;
				});
				const auto moves_with_time = std::ranges::any_of(args, [](const target::MaterialShaderArgument& arg)
				{
					return arg.type == target::MTL_ARG_CODE_CONST && (arg.shader & target::MTL_SHADER_STAGE_VS) != 0 && arg.index == target::CONST_SRC_CODE_GAME_TIME;
				});

				for (const auto& plan : pass.plans)
				{
					alpha_test |= (plan.state.depth_stencil_rasterizer & IW8_DEPTH_ALPHA_TEST) != 0;
					animated_verts |= plan.type == target::TECHNIQUE_DEPTH_PREPASS && moves_with_time;
					const technique_definition definition
					{
						.type = plan.type,
						.name = plan.name,
						.render_target_formats = plan.formats,
						.color_rt_count = plan.color_count,
						.custom_buffer_flags = plan.buffer_flags,
						.precompiled_index = plan.layout,
						.state_bits = {plan.state.depth_stencil_rasterizer, plan.state.blend},
						.args = args,
						.vertex_decls = get_vertex_decls(type, plan.type),
						.prim_arg_count = static_cast<unsigned char>(after_prim - args.begin()),
						.object_arg_count = static_cast<unsigned char>(object_args.begin() - after_prim),
						.input_elements = get_input_elements(*pass.vertex),
					};

					techniques.emplace(plan.type, make_technique(definition, suffix, vertex, pixel, allocator));
				}
			}

			auto* asset = allocator.allocate<target::MaterialTechniqueSet>();
			asset->name = allocator.duplicate_string(techset.name);
			asset->flags = get_flags(techset, type, alpha_test);
			if (directional_effect)
			{
				asset->flags |= target::TECHNIQUE_SET_EFFECT_LIGHTMAP_SH;
			}

			if (animated_verts)
			{
				asset->flags = (asset->flags & ~target::TECHNIQUE_SET_SHARED_STATIC_DEPTH) | target::TECHNIQUE_SET_ANIMATED_VERTS;
			}

			asset->materialType = techset.type;
			asset->maskedTechniques = allocator.allocate_array<target::MaterialTechnique*>(techniques.size());
			auto index = 0u;
			for (const auto& [technique_type, technique] : techniques)
			{
				asset->techniqueMask.mask[technique_type / 64] |= 1ull << (technique_type % 64);
				asset->maskedTechniques[index++] = technique;
			}

			target::technique_set::dump(asset);
			target::pixel_shader::dump(empty_pixel_shader);
		}

		const char* find_sprite_techset(const std::string_view name) // IW7 sprite with the pixel math of the spark cloud
		{
			const auto cloud = name.starts_with(',') ? name.substr(1) : name;
			if (cloud == "particle_cloud_spark_blend_ct_lin")
			{
				return "effect_blend_lin_ct_nofog_ndw_nocast";
			}

			return nullptr;
		}

		bool is_shadow_only(const Material* asset)
		{
			return asset->cameraRegion == CAMERA_REGION_NONE_2;
		}

		std::string get_variant_key(const Material* asset, const geometry type)
		{
			std::string key = std::format("{}\t{}", asset->techniqueSet->name, static_cast<int>(type));
			if (is_shadow_only(asset))
			{
				key += "\tshadow";
			}

			for (const auto& [hash, state] : get_sampler_states(asset))
			{
				key += std::format("\t{:x}:{}", hash, to_iw8_sampler(state));
			}

			for (const auto slot : std::to_array<std::int32_t>({TECHNIQUE_DEPTH_PREPASS, TECHNIQUE_BUILD_SHADOWMAP_DEPTH, TECHNIQUE_UNLIT, TECHNIQUE_EMISSIVE, (TECHNIQUE_LIT + 5)}))
			{
				const auto* technique = asset->stateBitsEntry[slot] != 0xFF ? find_technique(asset, slot) : nullptr;
				for (auto pass = 0u; technique && pass < technique->hdr.passCount; pass++)
				{
					key.append(reinterpret_cast<const char*>(get_source_state(asset, slot, pass).loadBits), sizeof(iw7_load_state));
				}
			}

			return key;
		}

		target::MaterialGeometryType get_material_type(const geometry type)
		{
			switch (type)
			{
			case geometry::brush:
				return target::MTL_TYPE_BMODEL;
			case geometry::static_model:
				return target::MTL_TYPE_STATIC_MODEL_SELFVIS;
			case geometry::dynamic_model:
				return target::MTL_TYPE_MODEL_SELFVIS;
			case geometry::glass_piece:
				return target::MTL_TYPE_GLASS;
			case geometry::effect_mesh:
				return target::MTL_TYPE_EFFECT_LMAP;
			case geometry::effect_quad:
				return target::MTL_TYPE_EFFECT_QUAD;
			case geometry::sun_sprite:
			case geometry::interface_2d:
				return target::MTL_TYPE_DEFAULT;
			default:
				return target::MTL_TYPE_WORLD;
			}
		}

		const char* get_prefix(const geometry type)
		{
			switch (type)
			{
			case geometry::brush:
				return "tb";
			case geometry::static_model:
				return "tmo";
			case geometry::dynamic_model:
				return "mo";
			case geometry::glass_piece:
				return "g";
			case geometry::effect_mesh:
				return "elc";
			case geometry::effect_quad:
				return "elcq";
			case geometry::sun_sprite:
			case geometry::interface_2d:
				return "";
			default:
				return "tw";
			}
		}

		const MaterialPass* find_sky_pass(const Material* asset)
		{
			const auto* technique = find_technique(asset, (TECHNIQUE_LIT + 5));
			if (!technique || technique->hdr.passCount != 1)
			{
				return nullptr;
			}

			const auto args = collect_args(technique->passArray[0], MTL_SHADER_STAGE_VS);
			const auto rotated = std::ranges::any_of(args, [](const source_arg& entry)
			{
				return entry.arg.type == MTL_ARG_CODE_CONST && entry.arg.u.codeConst.index == CONST_SRC_CODE_SKY_ROTATION_MATRIX_INVERSE_R0;
			});

			return rotated ? technique->passArray : nullptr;
		}

		bool has_technique(const std::vector<converted_pass>& passes, const target::MaterialTechniqueType type)
		{
			return std::ranges::any_of(passes, [&](const converted_pass& pass)
			{
				return std::ranges::contains(pass.plans, type, &technique_plan::type);
			});
		}

		native_techset convert_techset(const Material* asset, const geometry type, const std::string& key)
		{
			std::vector<converted_pass> passes;
			native_techset result{};
			result.type = get_material_type(type);
			result.effect = is_effect(type);
			result.interface_2d = type == geometry::interface_2d;
			if (const auto* pass = find_sky_pass(asset); pass && type == geometry::world)
			{
				result.sky = true;
				add_sky(asset, *pass, passes);
			}
			else if (type == geometry::dynamic_model && is_scope_stencil(asset))
			{
				result.scope_stencil = true;
				add_scope_stencil(asset, passes);
			}
			else
			{
				const auto shadow_only = is_shadow_only(asset);
				if (type == geometry::dynamic_model && !shadow_only)
				{
					add_dynamic_prepass(asset, passes);
				}
				else if (!shadow_only && !is_effect(type) && !result.interface_2d)
				{
					add_prepass(asset, type, passes);
				}

				if (!is_effect(type) && !result.interface_2d && type != geometry::glass_piece)
				{
					add_shadow(asset, type, passes);
				}

				if (!shadow_only)
				{
					add_scene(asset, type, passes, result);
				}

				result.visible = has_technique(passes, target::TECHNIQUE_LIT_FORWARDPLUS_BITMASK);
				result.casts_shadow = has_technique(passes, target::TECHNIQUE_BUILD_SHADOWMAP_DEPTH);
			}

			const auto prefix = get_prefix(type);
			result.name = std::format("{}{}{}_{}", prefix, *prefix ? "/" : "iw7_", asset->techniqueSet->name, utils::cryptography::sha1::compute(key, true).substr(0, 8));
			collect_material_inputs(passes, result);
			dump_techset(result, passes, type);
			return result;
		}
	}

	const native_techset* convert(const Material* asset, const geometry type)
	{
		static std::unordered_map<std::string, converted_techset> converted;
		if (!asset->techniqueSet)
		{
			return nullptr;
		}

		const auto key = get_variant_key(asset, type);
		const auto [entry, inserted] = converted.try_emplace(key);
		if (inserted)
		{
			try
			{
				entry->second.result = convert_techset(asset, type, key);
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("Techset \"%s\" of material \"%s\" is not native: %s", asset->techniqueSet->name, asset->name, e.what());
			}
		}

		return entry->second.result ? &*entry->second.result : nullptr;
	}

	const MaterialTechniqueSet* find_loaded_techset(const Material* asset)
	{
		const auto* techset = asset->techniqueSet;
		if (const auto* sprite_name = techset ? find_sprite_techset(techset->name) : nullptr)
		{
			if (const auto* loaded = static_cast<const MaterialTechniqueSet*>(db_find_asset(ASSET_TYPE_TECHNIQUE_SET, sprite_name)))
			{
				return loaded;
			}
		}

		if (techset && !techset->techniques)
		{
			if (const auto* loaded = static_cast<const MaterialTechniqueSet*>(db_find_asset(ASSET_TYPE_TECHNIQUE_SET, techset->name)))
			{
				return loaded;
			}
		}

		return techset;
	}

	const char* find_map_image(const std::uint32_t hash)
	{
		for (auto i = 0u; i < lightmap_names.size(); i++)
		{
			if (hash_name(lightmap_names[i]) == hash)
			{
				return gfximage::lightmap_array_names[i];
			}
		}

		return hash_name(model_data_name) == hash ? gfximage::model_data_name : nullptr;
	}
}
