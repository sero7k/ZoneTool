#include <std_include.hpp>

#include "../../include.hpp"
#include "native.hpp"

#include "args.hpp"
#include "conversion.hpp"
#include "decls.hpp"
#include "dynamic_light.hpp"
#include "effect_light.hpp"
#include "effect_techset.hpp"
#include "effect_vertex.hpp"
#include "lit_vertex.hpp"
#include "scene_depth.hpp"
#include "velocity.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		namespace target = zonetool::h1;

		conversion_state& get_state()
		{
			static conversion_state instance;
			return instance;
		}

		bool has_lightmap(const MaterialPass& pass)
		{
			return (pass.codeSamplerMask & 0x7) != 0;
		}

		template <typename Callback>
		void for_each_pass(const MaterialTechniqueSet* asset, Callback&& callback)
		{
			for (auto slot = 0; slot < TECHNIQUE_COUNT; slot++)
			{
				const auto* technique = find_technique(asset, slot);
				for (auto i = 0u; technique && i < technique->hdr.passCount; i++)
				{
					callback(technique->passArray[i]);
				}
			}
		}

		bool has_technique(const MaterialTechniqueSet* asset)
		{
			auto result = false;
			for_each_pass(asset, [&](const MaterialPass&)
			{
				result = true;
			});

			return result;
		}

		bool has_vertex_constant(const MaterialPass& pass, const std::int32_t source)
		{
			const auto count = pass.perPrimArgCount + pass.perObjArgCount + pass.stableArgCount;
			return std::any_of(pass.args, pass.args + count, [&](const MaterialShaderArgument& arg)
			{
				return arg.type == MTL_ARG_CODE_CONST && (arg.shader & MTL_SHADER_STAGE_VS) && arg.u.codeConst.index == source;
			});
		}

		bool has_model_lighting(const MaterialTechniqueSet* asset)
		{
			auto result = false;
			for_each_pass(asset, [&](const MaterialPass& pass)
			{
				result |= has_vertex_constant(pass, CONST_SRC_CODE_SH_PROBE_PARAMS);
			});

			return result;
		}

		group_rows count_rows(const MaterialPass& pass)
		{
			return {(pass.perPrimArgSize + 15u) / 16, (pass.perObjArgSize + 15u) / 16, (pass.stableArgSize + 15u) / 16};
		}

		template <typename Shader>
		alys::shader::shader_object parse_program(const Shader* shader)
		{
			const auto& program = shader->prog.loadDef;
			if (!program.program || !program.programSize)
			{
				throw std::runtime_error(utils::string::va("shader \"%s\" has no program", shader->name));
			}

			return alys::shader::shader_object::parse(std::string(reinterpret_cast<const char*>(program.program), program.programSize));
		}

		template <typename Shader>
		shader_stage make_stage(const MaterialPass& pass, const Shader* shader, const std::uint8_t source_flag, const target::MaterialShaderStage flag, group_rows& rows)
		{
			return
			{
				.flag = flag,
				.name = shader->name,
				.program = parse_program(shader),
				.source_args = collect_args(pass, source_flag),
				.target_args = {},
				.rows = &rows,
			};
		}

		bool is_null_shader(const MaterialPixelShader* shader)
		{
			return std::string_view(shader->name) == "null.hlsl";
		}

		target::MaterialPixelShader* make_null_shader()
		{
			auto& allocator = get_state().allocator;
			auto* shader = allocator.allocate<target::MaterialPixelShader>();
			shader->name = allocator.duplicate_string("null.hlsl");
			return shader;
		}

		void finish_stage(shader_stage& stage, const bool shader_fog, const std::set<std::uint32_t>& engine_slots = {})
		{
			replace_fixed_constants(stage, shader_fog);
			auto& instructions = stage.program.get_instructions();
			remove_dead_code(instructions);
			convert_source_args(stage, engine_slots, get_state().allocator);
			remove_unused_declarations(instructions);
		}

		template <typename Shader>
		Shader* make_shader(shader_stage& stage)
		{
			auto& shaders = get_state().shaders;
			const auto program = stage.program.serialize();
			const auto checksum = utils::cryptography::crc32::compute(reinterpret_cast<const std::uint8_t*>(program.data()), program.size());
			const auto name = ::game::add_source_postfix(std::format("{}_{:08x}", stage.name, checksum), ::game::iw7);
			const auto key = std::format("{}\t{}", static_cast<int>(stage.flag), name);
			if (const auto entry = shaders.find(key); entry != shaders.end())
			{
				return static_cast<Shader*>(entry->second);
			}

			auto& allocator = get_state().allocator;
			auto* shader = allocator.allocate<Shader>();
			auto* data = allocator.allocate_array<unsigned char>(program.size());
			std::memcpy(data, program.data(), program.size());
			shader->name = allocator.duplicate_string(name);
			shader->prog.loadDef.program = data;
			shader->prog.loadDef.programSize = static_cast<unsigned int>(program.size());
			shaders.emplace(key, shader);
			return shader;
		}

		bool needs_lighting_patch(shader_stage& stage)
		{
			const auto textures = std::to_array<std::int32_t>(
			{
				TEXTURE_SRC_CODE_SSAO, TEXTURE_SRC_CODE_SUN_VISIBILITY, TEXTURE_SRC_CODE_SUN_TRANSMITTANCE, TEXTURE_SRC_CODE_SUN_SHADOWMAP_ARRAY,
				TEXTURE_SRC_CODE_VOLUMETRIC_SCATTER, TEXTURE_SRC_CODE_VOLUMETRIC_EXTINCTION, TEXTURE_SRC_CODE_REFLECTION_PROBE,
				TEXTURE_SRC_CODE_GTSO_LUT, TEXTURE_SRC_CODE_GGX_ENV_BRDF,
			});

			return find_code_constant(stage, CONST_SRC_CODE_FRUSTUM_GRID_LIGHT_PARAMS) || find_code_constant(stage, CONST_SRC_CODE_SUN_LIGHT_DIR)
				|| std::ranges::any_of(textures, [&](const std::int32_t source) { return find_code_texture(stage, source).has_value(); });
		}

		std::string test_suffix(const alpha_test& test)
		{
			return std::format("_clip{:08x}{}{}", test.texture, "xyzw"[test.component], test.vertex_alpha ? "v" : "");
		}

		void convert_vertex_stage(shader_stage& stage, const converted_decl& decl, const bool reactive, const convert_options& options)
		{
			if (decl.self_visibility)
			{
				patch_self_visibility(stage);
			}

			if (reactive)
			{
				patch_reactive_motion(stage, options.target_usage == usage::world || options.target_usage == usage::static_model);
			}

			if (find_code_constant(stage, CONST_SRC_CODE_SH_PROBE_PARAMS))
			{
				if (options.target_usage == usage::static_model)
				{
					stage.name += "_sm";
					patch_static_model_lighting(stage, decl.probe_tuple, reactive);
				}
				else if (options.target_usage == usage::world_model)
				{
					stage.name += "_wm";
					patch_world_model_lighting(stage, decl.probe_tuple);
				}
				else
				{
					stage.name += "_dm";
					patch_dynamic_model_lighting(stage, decl.probe_tuple);
				}
			}

			patch_exposure(stage);
			finish_stage(stage, true, options.velocity ? std::set<std::uint32_t>{SLOT_PREVIOUS_POSITIONS} : std::set<std::uint32_t>{});
		}

		void bind_lightmaps(shader_stage& stage) // the engine binds them for lit techniques only (0x14060AA30)
		{
			for (const auto& [slot, name] : {std::pair{SLOT_LIGHTMAP_PRIMARY, "lightmapPrimary"}, std::pair{SLOT_LIGHTMAP_SECONDARY, "lightmapSecondary"}})
			{
				bind_material_texture(stage, slot, name);
				bind_material_sampler(stage, slot, name);
			}
		}

		void convert_pixel_stage(shader_stage& stage, const MaterialPass& pass, const bool lit, const convert_options& options)
		{
			if (needs_lighting_patch(stage))
			{
				patch_lit_pixel(stage, has_lightmap(pass));
			}

			if (lit && options.test)
			{
				stage.name += test_suffix(*options.test);
				add_alpha_test(stage, *options.test);
			}

			if (!options.dual_source)
			{
				remove_extra_targets(stage);
			}

			if (!options.shader_fog)
			{
				stage.name += "_nofog";
			}

			if (options.refracts && has_lightmap(pass))
			{
				stage.name += "_scene";
				bind_lightmaps(stage);
			}

			patch_scene_depth(stage);
			patch_exposure(stage);
			finish_stage(stage, options.shader_fog, has_lightmap(pass) ? std::set<std::uint32_t>{2, 3} : std::set<std::uint32_t>{});
		}

		unsigned int get_buffer_flags(const std::vector<shader_stage*>& stages, const std::optional<velocity_type> velocity)
		{
			auto result = velocity == velocity_type::skinned ? target::CUSTOM_BUFFER_PREVIOUS_POSITIONS : 0u;
			for (auto* stage : stages)
			{
				const auto usage = collect_usage(stage->program.get_instructions());
				for (auto buffer = 0u; buffer <= MATERIAL_CONSTANT_BUFFER; buffer++)
				{
					result |= usage.rows.contains(buffer) || usage.whole_buffers.contains(buffer) ? 1u << buffer : 0u;
				}

				result |= usage.whole_buffers.contains(H1_REACTIVE_MOTION_BUFFER) ? target::CUSTOM_BUFFER_REACTIVE_MOTION : 0u;
			}

			return result;
		}

		std::uint8_t get_sampler_flags(shader_stage& pixel, const MaterialPass& pass, const bool refracts)
		{
			if (refracts || !has_lightmap(pass))
			{
				return 0;
			}

			const auto usage = collect_usage(pixel.program.get_instructions());
			return static_cast<std::uint8_t>((usage.textures.contains(2) ? target::CUSTOM_SAMPLER_FLAG_USE_LIGHTMAP_PRIMARY : 0)
				| (usage.textures.contains(3) ? target::CUSTOM_SAMPLER_FLAG_USE_LIGHTMAP_SECONDARY : 0));
		}

		lighting_stream get_lighting_stream(const usage target_usage, const bool model_lighting, const bool reactive)
		{
			if (!model_lighting)
			{
				return lighting_stream::none;
			}

			if (target_usage == usage::static_model)
			{
				return reactive ? lighting_stream::none : lighting_stream::lightmap_unwrap;
			}

			return target_usage == usage::world_model ? lighting_stream::world_lightmap : lighting_stream::none;
		}

		std::uint8_t get_precompiled_index(const pass_args& args, const bool lit, const bool static_lighting, const bool reactive)
		{
			if (static_lighting)
			{
				return reactive ? target::PRECOMPILED_INDEX_UNLIT : target::PRECOMPILED_INDEX_MODEL_LMAP;
			}

			const auto world_matrix_only = args.counts[ARG_GROUP_PER_PRIM] == 1 && args.args[0].type == target::MTL_ARG_CODE_CONST
				&& args.args[0].u.codeConst.index == target::CONST_SRC_CODE_TRANSPOSE_WORLD_MATRIX0 && args.args[0].dest == 0 && args.args[0].u.codeConst.rowCount == 4;
			return !lit && world_matrix_only ? target::PRECOMPILED_INDEX_UNLIT : std::uint8_t{0};
		}

		void patch_effect(shader_stage& vertex, std::optional<shader_stage>& pixel, const usage target_usage)
		{
			patch_effect_vertex(vertex, target_usage);
			patch_effect_light(vertex, pixel ? &*pixel : nullptr);
		}

		target::MaterialPass convert_pass(const MaterialPass& pass, const std::int32_t h1_slot, const convert_options& options)
		{
			if (pass.hullShader || pass.domainShader)
			{
				throw std::runtime_error("tessellation");
			}

			if (!pass.vertexShader || !pass.pixelShader)
			{
				throw std::runtime_error("pass without a vertex or pixel shader");
			}

			auto& allocator = get_state().allocator;
			const auto lit = is_lit_slot(h1_slot);
			const auto model_lighting = has_vertex_constant(pass, CONST_SRC_CODE_SH_PROBE_PARAMS);
			const auto static_lighting = model_lighting && options.target_usage == usage::static_model;
			auto rows = count_rows(pass);
			auto vertex = make_stage(pass, pass.vertexShader, MTL_SHADER_STAGE_VS, target::MTL_SHADER_STAGE_VERTEX, rows);
			const auto reactive = dxbc::declares_constant_buffer(vertex.program.get_instructions(), IW7_REACTIVE_MOTION_BUFFER);
			const auto decl = options.sprite ? converted_decl{make_effect_decl(allocator), false, false}
				: convert_decl(pass.vertexDecl, get_lighting_stream(options.target_usage, model_lighting, reactive), allocator);

			std::vector<shader_stage*> stages{&vertex};
			std::optional<shader_stage> pixel;
			if (!is_null_shader(pass.pixelShader))
			{
				pixel = make_stage(pass, pass.pixelShader, MTL_SHADER_STAGE_PS, target::MTL_SHADER_STAGE_PIXEL, rows);
				stages.emplace_back(&*pixel);
			}

			if (options.sprite)
			{
				patch_effect(vertex, pixel, options.target_usage);
			}

			if (options.light)
			{
				patch_light_pixel(pixel.value(), *options.light);
				convert_pixel_stage(*pixel, pass, true, options);
				patch_light_vertex(vertex, pixel->program.get_instructions());
			}

			if (options.velocity)
			{
				if (!pixel)
				{
					pixel = make_velocity_pixel(rows);
					stages.emplace_back(&*pixel);
				}

				patch_velocity(vertex, *pixel, *options.velocity);
			}

			convert_vertex_stage(vertex, decl, reactive, options);
			if (pixel && !options.light)
			{
				convert_pixel_stage(*pixel, pass, lit, options);
			}

			const auto args = merge_args(stages);
			if (static_lighting && (args.sizes[ARG_GROUP_PER_PRIM] != 80 || args.counts[ARG_GROUP_PER_PRIM] != 2))
			{
				throw std::runtime_error("static model pass has more than the world matrix and the lighting row");
			}

			target::MaterialPass result{};
			result.vertexDecl = decl.decl;
			result.vertexShader = make_shader<target::MaterialVertexShader>(vertex);
			result.pixelShader = pixel ? make_shader<target::MaterialPixelShader>(*pixel) : make_null_shader();
			result.pixelOutputMask = !options.velocity && h1_slot % target::TECHNIQUE_INSTANCED_BEGIN < target::TECHNIQUE_UNLIT ? 0 : 1;
			result.perPrimArgCount = static_cast<unsigned char>(args.counts[ARG_GROUP_PER_PRIM]);
			result.perObjArgCount = static_cast<unsigned char>(args.counts[ARG_GROUP_PER_OBJECT]);
			result.stableArgCount = static_cast<unsigned char>(args.counts[ARG_GROUP_STABLE]);
			result.perPrimArgSize = static_cast<unsigned short>(args.sizes[ARG_GROUP_PER_PRIM]);
			result.perObjArgSize = static_cast<unsigned short>(args.sizes[ARG_GROUP_PER_OBJECT]);
			result.stableArgSize = static_cast<unsigned short>(args.sizes[ARG_GROUP_STABLE]);
			result.zone = pass.zone;
			result.customBufferFlags = get_buffer_flags(stages, options.velocity);
			result.customSamplerFlags = pixel ? get_sampler_flags(*pixel, pass, options.refracts) : 0;
			result.precompiledIndex = options.velocity == velocity_type::rigid ? target::PRECOMPILED_INDEX_UNLIT : get_precompiled_index(args, lit, static_lighting, reactive);
			if (options.light && result.precompiledIndex != target::PRECOMPILED_INDEX_UNLIT)
			{
				throw std::runtime_error("light pass has more than the world matrix");
			}

			result.args = allocator.allocate_array<target::MaterialShaderArgument>(args.args.size());
			std::ranges::copy(args.args, result.args);
			return result;
		}

		bool reads_scene(const target::MaterialPass& pass)
		{
			const auto count = pass.perPrimArgCount + pass.perObjArgCount + pass.stableArgCount;
			return std::any_of(pass.args, pass.args + count, [](const target::MaterialShaderArgument& arg)
			{
				return arg.type == target::MTL_ARG_CODE_TEXTURE && arg.u.codeSampler == target::TEXTURE_SRC_CODE_RESOLVED_SCENE;
			});
		}

		void read_post_sun_scene(const target::MaterialPass& pass)
		{
			const auto count = pass.perPrimArgCount + pass.perObjArgCount + pass.stableArgCount;
			for (auto& arg : std::span(pass.args, count))
			{
				if ((arg.type == target::MTL_ARG_CODE_TEXTURE || arg.type == target::MTL_ARG_CODE_SAMPLER) &&
					arg.u.codeSampler == target::TEXTURE_SRC_CODE_RESOLVED_SCENE)
				{
					arg.u.codeSampler = target::TEXTURE_SRC_CODE_RESOLVED_POST_SUN;
				}
			}
		}

		bool reads_layer_data(const target::MaterialPass& pass)
		{
			if (!pass.vertexDecl)
			{
				return false;
			}

			const auto streams = std::span(pass.vertexDecl->routing.data).first(pass.vertexDecl->streamCount);
			return std::ranges::any_of(streams, [](const target::MaterialStreamRouting& routing)
			{
				return routing.source > target::STREAM_SRC_TANGENT && routing.source != target::STREAM_SRC_LMAP_UNWRAP;
			});
		}

		std::uint16_t get_scene_flag(const convert_options& options)
		{
			return is_effect(options.target_usage) || options.refracts ? target::MTL_TECHFLAG_NEEDS_RESOLVED_POST_SUN : target::MTL_TECHFLAG_NEEDS_RESOLVED_SCENE;
		}

		std::string option_suffix(const convert_options& options, const bool lit)
		{
			static const std::unordered_map<usage, std::string> usages{{usage::world, ""}, {usage::static_model, "_sm"}, {usage::dynamic_model, "_dm"}, {usage::world_model, "_wm"},
				{usage::effect, "_fx"}, {usage::effect_emissive, "_fxe"}};
			auto result = usages.at(options.target_usage);
			result += (lit || options.light) && options.test ? test_suffix(*options.test) : "";
			result += options.light ? light_suffix(*options.light) : "";
			result += options.velocity ? velocity_suffix(*options.velocity) : "";
			result += options.shader_fog ? "" : "_nofog";
			result += options.refracts ? "_scene" : "";
			return result;
		}

		target::MaterialTechnique* convert_technique(const MaterialTechnique* technique, const std::int32_t h1_slot, const convert_options& options)
		{
			auto& techniques = get_state().techniques;
			const auto lit = is_lit_slot(h1_slot);
			const auto name = ::game::add_source_postfix(technique->hdr.name + option_suffix(options, lit), ::game::iw7);
			if (const auto entry = techniques.find(name); entry != techniques.end())
			{
				return entry->second;
			}

			auto& allocator = get_state().allocator;
			const auto pass_count = technique->hdr.passCount;
			const auto size = sizeof(target::MaterialTechniqueHeader) + sizeof(target::MaterialPass) * std::max<std::uint16_t>(pass_count, 1);
			auto* result = reinterpret_cast<target::MaterialTechnique*>(allocator.allocate_array<std::uint64_t>((size + 7) / 8));
			result->hdr.name = allocator.duplicate_string(name);
			result->hdr.passCount = pass_count;
			for (auto i = 0u; i < pass_count; i++)
			{
				result->passArray[i] = convert_pass(technique->passArray[i], h1_slot, options);
				if (reads_scene(result->passArray[i]))
				{
					result->hdr.flags |= get_scene_flag(options);
					if (result->hdr.flags & target::MTL_TECHFLAG_NEEDS_RESOLVED_POST_SUN)
					{
						read_post_sun_scene(result->passArray[i]);
					}
				}
				result->hdr.flags |= reads_layer_data(result->passArray[i]) ? target::MTL_TECHFLAG_WORLD_VERTEX_FORMAT : 0;
			}

			techniques.emplace(name, result);
			return result;
		}

		std::optional<alpha_test> find_prepass_test(const MaterialTechniqueSet* asset)
		{
			const auto* prepass = find_technique(asset, TECHNIQUE_DEPTH_PREPASS);
			if (!prepass || !prepass->hdr.passCount || !prepass->passArray[0].pixelShader || is_null_shader(prepass->passArray[0].pixelShader))
			{
				return {};
			}

			group_rows rows{};
			auto stage = make_stage(prepass->passArray[0], prepass->passArray[0].pixelShader, MTL_SHADER_STAGE_PS, target::MTL_SHADER_STAGE_PIXEL, rows);
			return find_alpha_test(stage);
		}

		bool has_fog(const MaterialTechniqueSet* asset)
		{
			auto result = false;
			for_each_pass(asset, [&](const MaterialPass& pass)
			{
				const auto args = collect_args(pass, MTL_SHADER_STAGE_PS);
				result |= std::ranges::any_of(args, [](const source_arg& source)
				{
					return source.arg.type == MTL_ARG_CODE_CONST
						&& (source.arg.u.codeConst.index == CONST_SRC_CODE_FOG || source.arg.u.codeConst.index == CONST_SRC_CODE_FOG_HEIGHT);
				});
			});

			return result;
		}

		usage get_usage(const MaterialTechniqueSet* asset, const usage target_usage)
		{
			switch (get_effect_type(asset))
			{
			case effect_type::sprite:
				return target_usage == usage::effect_emissive ? target_usage : usage::effect;
			case effect_type::cloud:
				return usage::effect;
			default:
				return !is_effect(target_usage) && has_model_lighting(asset) ? target_usage : usage::world;
			}
		}

		convert_options get_options(const MaterialTechniqueSet* asset, const usage iw7_usage, const std::uint8_t camera_region)
		{
			const auto target_usage = get_usage(asset, iw7_usage);
			return
			{
				.target_usage = target_usage,
				.sprite = get_effect_type(asset) == effect_type::sprite,
				.shader_fog = camera_region == CAMERA_REGION_LIT_TRANS || camera_region == CAMERA_REGION_EMISSIVE || !has_fog(asset), // others: sub_140084230
				.shadow_only = camera_region == CAMERA_REGION_NONE_2 && find_source_slot(asset, target::TECHNIQUE_LIT) >= 0,
				.dual_source = std::string_view(asset->name).contains("_blendaddrgb_") || std::string_view(asset->name).contains("_bar_"),
				.refracts = target_usage != usage::static_model && refracts_scene(asset),
				.test = find_prepass_test(asset),
			};
		}

		template <typename AssetClass, typename Shader>
		void dump_shader(const std::string_view type, Shader* shader)
		{
			if (!get_state().dumped_shaders.insert(std::format("{}\t{}", type, shader->name)).second)
			{
				return;
			}

			if (shader->prog.loadDef.program)
			{
				AssetClass::dump(shader);
			}
			else
			{
				add_csv_row(type, shader->name, true);
			}
		}

		void dump_techset(target::MaterialTechniqueSet* asset)
		{
			for (const auto* technique : asset->techniques)
			{
				for (auto i = 0; technique && i < technique->hdr.passCount; i++)
				{
					dump_shader<target::vertex_shader>("vertexshader", technique->passArray[i].vertexShader);
					dump_shader<target::pixel_shader>("pixelshader", technique->passArray[i].pixelShader);
				}
			}

			target::techset::dump(asset);
			add_csv_row("techset", asset->name);
		}

		bool has_lights(const MaterialTechnique* technique)
		{
			return technique->hdr.passCount && std::ranges::all_of(std::span(technique->passArray, technique->hdr.passCount), [](const MaterialPass& pass)
			{
				const auto args = collect_args(pass, MTL_SHADER_STAGE_PS);
				return std::ranges::any_of(args, [](const source_arg& source)
				{
					return source.arg.type == MTL_ARG_CODE_CONST && source.arg.u.codeConst.index == CONST_SRC_CODE_FRUSTUM_GRID_LIGHT_PARAMS;
				});
			});
		}

		void add_light_techniques(const MaterialTechniqueSet* asset, target::MaterialTechniqueSet* result, const convert_options& options)
		{
			auto& failures = get_state().light_failures;
			if (failures.contains(asset->name))
			{
				return;
			}

			auto light_options = options;
			const auto is_moved = options.target_usage == usage::dynamic_model || options.target_usage == usage::world_model;
			light_options.target_usage = is_moved && has_reactive_motion(asset) ? usage::dynamic_model : usage::world;

			std::map<std::int32_t, target::MaterialTechnique*> techniques;
			try
			{
				for (auto slot = 0; slot < target::TECHNIQUE_COUNT; slot++)
				{
					light_options.light = get_light_type(slot);
					const auto source = light_options.light ? find_source_slot(asset, slot) : -1;
					if (source >= 0 && has_lights(find_technique(asset, source)))
					{
						techniques[slot] = convert_technique(find_technique(asset, source), slot, light_options);
					}
				}
			}
			catch (const std::exception& error)
			{
				ZONETOOL_WARNING("Techset \"%s\" has no dynamic light techniques: %s", asset->name, error.what());
				failures.emplace(asset->name, error.what());
				return;
			}

			for (const auto& [slot, technique] : techniques)
			{
				result->techniques[slot] = technique;
			}
		}

		void add_velocity_techniques(const MaterialTechniqueSet* asset, target::MaterialTechniqueSet* result, const convert_options& options)
		{
			const auto moves = options.target_usage == usage::dynamic_model || options.target_usage == usage::world;
			if (!moves || !get_type_name(asset).starts_with('m'))
			{
				return;
			}

			auto velocity_options = options;
			for (auto slot = 0; slot < target::TECHNIQUE_COUNT; slot++)
			{
				velocity_options.velocity = get_velocity_type(slot);
				const auto source = velocity_options.velocity ? find_source_slot(asset, slot) : -1;
				if (source >= 0)
				{
					result->techniques[slot] = convert_technique(find_technique(asset, source), slot, velocity_options);
				}
			}
		}

		bool is_skipped_slot(const MaterialTechniqueSet* asset, const std::int32_t slot, const convert_options& options)
		{
			if (get_light_type(slot) || get_velocity_type(slot))
			{
				return true;
			}

			if (is_lit_slot(slot))
			{
				return options.shadow_only || options.refracts;
			}

			return !options.refracts && refracts_scene(asset) && find_source_slot(asset, slot) == find_source_slot(asset, target::TECHNIQUE_LIT);
		}

		target::MaterialTechniqueSet* build_techset(const MaterialTechniqueSet* asset, const std::string& name, const convert_options& options)
		{
			auto& allocator = get_state().allocator;
			auto* result = allocator.allocate<target::MaterialTechniqueSet>();
			result->name = allocator.duplicate_string(name);
			result->worldVertFormat = asset->worldVertFormat;
			for (auto slot = 0; slot < target::TECHNIQUE_COUNT; slot++)
			{
				const auto source = is_skipped_slot(asset, slot, options) ? -1 : find_source_slot(asset, slot);
				if (source >= 0)
				{
					result->techniques[slot] = convert_technique(find_technique(asset, source), slot, options);
				}
			}

			add_velocity_techniques(asset, result, options);
			if (!options.shadow_only && !options.refracts)
			{
				add_light_techniques(asset, result, options);
			}

			return result;
		}

		built_techset& find_or_build(const MaterialTechniqueSet* asset, const usage target_usage, const std::uint8_t camera_region)
		{
			auto& techsets = get_state().techsets;
			const auto options = get_options(asset, target_usage, camera_region);
			auto name = ::game::add_source_postfix(asset->name + option_suffix(options, false) + (options.shadow_only ? "_shadow" : ""), ::game::iw7);
			std::ranges::replace(name, '|', '-');
			if (const auto entry = techsets.find(name); entry != techsets.end())
			{
				return entry->second;
			}

			return techsets.emplace(name, built_techset{build_techset(asset, name, options), false}).first->second;
		}

		void log_reasons(const std::unordered_map<std::string, std::string>& failures)
		{
			std::map<std::string, std::size_t> reasons;
			for (const auto& reason : failures | std::views::values)
			{
				reasons[reason]++;
			}

			for (const auto& [reason, count] : reasons)
			{
				ZONETOOL_INFO("   %zu techsets: %s", count, reason.data());
			}
		}
	}

	bool is_effect(const usage target_usage)
	{
		return target_usage == usage::effect || target_usage == usage::effect_emissive;
	}

	std::vector<usage> get_usages(const MaterialTechniqueSet* asset)
	{
		switch (get_effect_type(asset))
		{
		case effect_type::sprite:
			return {usage::effect, usage::effect_emissive};
		case effect_type::cloud:
			return {usage::effect};
		default:
			return {usage::world, usage::static_model, usage::dynamic_model, usage::world_model};
		}
	}

	usage default_usage(const MaterialTechniqueSet* asset)
	{
		if (get_effect_type(asset) != effect_type::none)
		{
			return usage::effect;
		}

		return has_model_lighting(asset) ? usage::dynamic_model : usage::world;
	}

	bool reads_probe_tuple(const MaterialTechniqueSet* asset)
	{
		auto result = false;
		for_each_pass(asset, [&](const MaterialPass& pass)
		{
			if (!pass.vertexDecl)
			{
				return;
			}

			const auto streams = std::span(pass.vertexDecl->routing.data).first(pass.vertexDecl->streamCount);
			result |= has_vertex_constant(pass, CONST_SRC_CODE_SH_PROBE_PARAMS) && std::ranges::any_of(streams, [](const MaterialStreamRouting& routing)
			{
				return routing.source == STREAM_SRC_PROBE_INDICES;
			});
		});

		return result;
	}

	bool has_reactive_motion(const MaterialTechniqueSet* asset)
	{
		auto& reactive = get_state().reactive;
		if (const auto entry = reactive.find(asset->name); entry != reactive.end())
		{
			return entry->second;
		}

		auto result = false;
		for_each_pass(asset, [&](const MaterialPass& pass)
		{
			result |= pass.vertexShader && pass.vertexShader->prog.loadDef.program
				&& dxbc::declares_constant_buffer(parse_program(pass.vertexShader).get_instructions(), IW7_REACTIVE_MOTION_BUFFER);
		});

		reactive.emplace(asset->name, result);
		return result;
	}

	bool is_supported(const MaterialTechniqueSet* asset)
	{
		auto& current = get_state();
		if (current.supported.contains(asset->name))
		{
			return true;
		}

		if (current.failures.contains(asset->name))
		{
			return false;
		}

		try
		{
			if (!has_technique(asset))
			{
				throw std::runtime_error("techset has no technique");
			}

			for (const auto target_usage : get_usages(asset))
			{
				find_or_build(asset, target_usage, CAMERA_REGION_LIT_OPAQUE);
				find_or_build(asset, target_usage, CAMERA_REGION_LIT_TRANS);
			}
		}
		catch (const std::exception& error)
		{
			ZONETOOL_WARNING("Techset \"%s\" has no native h1 version: %s", asset->name, error.what());
			current.failures.emplace(asset->name, error.what());
			return false;
		}

		current.supported.insert(asset->name);
		return true;
	}

	const target::MaterialTechniqueSet* convert(const MaterialTechniqueSet* asset, const usage target_usage, const std::uint8_t camera_region)
	{
		if (!is_supported(asset))
		{
			return nullptr;
		}

		auto& techset = find_or_build(asset, target_usage, camera_region);
		if (!techset.dumped)
		{
			dump_techset(techset.asset);
			techset.dumped = true;
		}

		return techset.asset;
	}

	std::int32_t source_slot(const MaterialTechniqueSet* asset, const std::int32_t h1_slot)
	{
		return find_source_slot(asset, h1_slot);
	}

	bool is_light_slot(const std::int32_t h1_slot)
	{
		return get_light_type(h1_slot).has_value();
	}

	bool is_velocity_slot(const std::int32_t h1_slot)
	{
		return get_velocity_type(h1_slot).has_value();
	}

	void finish()
	{
		auto& current = get_state();
		if (current.techsets.empty() && current.failures.empty())
		{
			return;
		}

		ZONETOOL_INFO("Native techsets: %zu converted, %zu not converted", current.supported.size(), current.failures.size());
		log_reasons(current.failures);
		if (!current.light_failures.empty())
		{
			ZONETOOL_INFO("Native techsets without dynamic lights: %zu", current.light_failures.size());
			log_reasons(current.light_failures);
		}

		current.techsets.clear();
		current.supported.clear();
		current.techniques.clear();
		current.shaders.clear();
		current.failures.clear();
		current.light_failures.clear();
		current.reactive.clear();
		current.dumped_shaders.clear();
		current.allocator.clear();
	}
}
