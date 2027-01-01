#include <std_include.hpp>
#include "techset.hpp"

namespace zonetool::t7::converter::h1::techset
{
	namespace
	{
		namespace target = zonetool::h1;
		namespace stock = zonetool::iw7::converter::h1::techset;

		constexpr std::uint32_t color_map = 0xA0AB1041;
		constexpr std::uint32_t normal_map = 0x59D30D0F;
		constexpr std::uint32_t specular_map = 0x34ECCCB3;
		constexpr std::uint32_t occlusion_map = 0x6001F931;

		std::unique_ptr<stock::stock_zones> zones;
		std::unordered_map<std::string, std::unique_ptr<converted>> techsets;
		std::unordered_set<std::string> moved_shaders;
		utils::memory::allocator memory;

		const char* get_light_techset(const surface& source)
		{
			if (source.over_gun)
			{
				return "mc_l_sm_lmpb_r0c0n0sd0om0_nfwpf";
			}

			if (source.model)
			{
				return source.decal || source.blend ? "mc_l_sm_lmpb_ndw_b0c0n0sd0_cltrans" : source.alpha_test ? "mc_l_sm_lmpb_t0c0n0sd0_nfwpf"
					: "mc_l_sm_lmpb_r0c0n0sd0om0_nfwpf";
			}

			return source.decal || source.blend ? "wc_l_sm_lmpb_ndw_b0c0n0sd0om0_cltrans" : source.alpha_test ? "wc_l_sm_lmpb_t0c0n0sd0om0_nfwpf"
				: "wc_l_sm_lmpb_r0c0n0sd0om0_nfwpf"; // the one with sr reflects the last frame, BO3 has that off
		}

		std::uint32_t get_arg_count(const target::MaterialPass& pass)
		{
			return pass.perPrimArgCount + pass.perObjArgCount + pass.stableArgCount;
		}

		bool is_pixel_arg(const target::MaterialShaderArgument& arg, const std::uint8_t type)
		{
			return arg.type == type && arg.shader == target::MTL_SHADER_STAGE_PIXEL;
		}

		shader_join::light_slots get_slots(const target::MaterialPass& pass)
		{
			shader_join::light_slots slots;
			for (auto i = 0u; i < get_arg_count(pass); i++)
			{
				const auto& arg = pass.args[i];
				if (!is_pixel_arg(arg, target::MTL_ARG_MATERIAL_TEXTURE))
				{
					continue;
				}

				switch (arg.u.nameHash)
				{
				case color_map:
					slots.color = arg.dest;
					break;
				case normal_map:
					slots.normal = arg.dest;
					break;
				case specular_map:
					slots.specular = arg.dest;
					break;
				case occlusion_map:
					slots.occlusion = arg.dest;
					break;
				default:
					break;
				}
			}

			return slots;
		}

		bool is_replaced_texture(const std::uint32_t name_hash)
		{
			return name_hash == color_map || name_hash == normal_map || name_hash == specular_map || name_hash == occlusion_map;
		}

		target::MaterialShaderArgument make_arg(const std::uint8_t type, const std::uint32_t dest, const std::uint32_t name_hash)
		{
			target::MaterialShaderArgument arg{};
			arg.type = type;
			arg.shader = target::MTL_SHADER_STAGE_PIXEL;
			arg.dest = static_cast<std::uint16_t>(dest);
			arg.u.nameHash = name_hash;
			return arg;
		}

		std::uint32_t get_first_free_row(const target::MaterialPass& pass)
		{
			return (pass.stableArgSize + sizeof(vec4_t) - 1) / sizeof(vec4_t);
		}

		std::optional<std::uint32_t> find_arg(const target::MaterialPass& pass, const target::MaterialConstSource index)
		{
			for (auto i = 0u; i < get_arg_count(pass); i++)
			{
				if (is_pixel_arg(pass.args[i], target::MTL_ARG_CODE_CONST) && pass.args[i].u.codeConst.index == index)
				{
					return i;
				}
			}

			return {};
		}

		std::optional<shader_join::light_rows> find_light_rows(const target::MaterialPass& pass)
		{
			const auto position = find_arg(pass, target::CONST_SRC_CODE_LIGHT_POSITION_DB_ARRAY_0);
			const auto size = find_arg(pass, target::CONST_SRC_CODE_LIGHT_PHYSICALSIZE_DB_ARRAY_0);
			const auto direction = find_arg(pass, target::CONST_SRC_CODE_LIGHT_SPOTDIR_DB_ARRAY_0);
			const auto types = find_arg(pass, target::CONST_SRC_CODE_LIGHT_DYN_TYPES);
			if (!position || !size || !direction || !types)
			{
				return {};
			}

			return shader_join::light_rows{pass.args[*position].dest, pass.args[*size].dest + shader_join::lights_per_pass, // free rows of the light buffer
				pass.args[*direction].dest, pass.args[*types].dest};
		}

		void write_fade_args(target::MaterialPass& pass, const shader_join::light_rows& rows)
		{
			const auto first = static_cast<int>(*find_arg(pass, target::CONST_SRC_CODE_LIGHT_PHYSICALSIZE_DB_ARRAY_3)) + 1;
			const auto count = get_arg_count(pass);
			auto* args = memory.allocate_array<target::MaterialShaderArgument>(count + shader_join::lights_per_pass);
			std::copy_n(pass.args, first, args);
			std::copy(pass.args + first, pass.args + count, args + first + shader_join::lights_per_pass);
			for (auto i = 0u; i < shader_join::lights_per_pass; i++)
			{
				auto& arg = args[first + i];
				arg = make_arg(target::MTL_ARG_CODE_CONST, rows.fade + i, 0);
				arg.u.codeConst.index = static_cast<std::uint16_t>(target::CONST_SRC_CODE_LIGHT_FADEOFFSET_DB_ARRAY_0 + i);
				arg.u.codeConst.rowCount = 1;
			}

			pass.args = args;
			auto& group = first <= pass.perPrimArgCount ? pass.perPrimArgCount : first <= pass.perPrimArgCount + pass.perObjArgCount ? pass.perObjArgCount : pass.stableArgCount;
			group = static_cast<std::uint8_t>(group + shader_join::lights_per_pass);
		}

		void write_args(target::MaterialPass& pass, const surface& source, const shader_join::result& shader,
			const std::map<std::uint32_t, std::uint32_t>& sampler_textures)
		{
			const auto first_stable = pass.args + pass.perPrimArgCount + pass.perObjArgCount;
			std::vector<target::MaterialShaderArgument> stable;
			for (auto i = 0u; i < pass.stableArgCount; i++)
			{
				const auto& arg = first_stable[i];
				const auto replaced = (is_pixel_arg(arg, target::MTL_ARG_MATERIAL_TEXTURE) || is_pixel_arg(arg, target::MTL_ARG_MATERIAL_SAMPLER))
					&& !source.over_gun && is_replaced_texture(arg.u.nameHash);
				if (!replaced)
				{
					stable.push_back(arg);
				}
			}

			for (auto i = 0u; i < source.code_constants.size(); i++)
			{
				const auto row = get_first_free_row(pass) + i;
				if (!shader.code_constants.contains(row))
				{
					continue;
				}

				auto arg = make_arg(target::MTL_ARG_CODE_CONST, row, 0);
				arg.u.codeConst.index = source.code_constants[i].index;
				arg.u.codeConst.rowCount = 1;
				stable.push_back(arg);
			}

			if (source.water_depth)
			{
				auto arg = make_arg(target::MTL_ARG_CODE_TEXTURE, shader.textures.at(*source.water_depth), 0);
				arg.u.codeSampler = target::TEXTURE_SRC_CODE_FLOATZ;
				stable.push_back(arg);
			}

			if (const auto slot = source.screen_color ? shader.textures.find(*source.screen_color) : shader.textures.end(); slot != shader.textures.end())
			{
				auto arg = make_arg(target::MTL_ARG_CODE_TEXTURE, slot->second, 0);
				arg.u.codeSampler = target::TEXTURE_SRC_CODE_SSR_BUFFER;
				stable.push_back(arg);
			}

			if (shader.fade_texture)
			{
				stable.push_back(make_arg(target::MTL_ARG_MATERIAL_TEXTURE, *shader.fade_texture, fade_map));
			}

			if (shader.cloud_texture)
			{
				stable.push_back(make_arg(target::MTL_ARG_MATERIAL_TEXTURE, *shader.cloud_texture, cloud_map));
			}

			for (const auto& texture : source.textures)
			{
				if (const auto slot = shader.textures.find(texture.slot); slot != shader.textures.end())
				{
					stable.push_back(make_arg(target::MTL_ARG_MATERIAL_TEXTURE, slot->second, texture.name_hash));
				}
			}

			std::set<std::uint32_t> set_samplers;
			for (const auto& [from, to] : shader.samplers)
			{
				if (const auto texture = sampler_textures.find(from); texture != sampler_textures.end() && set_samplers.insert(to).second)
				{
					stable.push_back(make_arg(target::MTL_ARG_MATERIAL_SAMPLER, to, texture->second));
				}
			}

			std::ranges::stable_sort(stable, {}, [](const target::MaterialShaderArgument& arg)
			{
				const auto is_named = arg.type == target::MTL_ARG_MATERIAL_CONST || arg.type == target::MTL_ARG_MATERIAL_TEXTURE
					|| arg.type == target::MTL_ARG_MATERIAL_SAMPLER;
				return std::pair(arg.type, is_named ? arg.u.nameHash : 0u);
			});

			const auto first_count = static_cast<std::size_t>(pass.perPrimArgCount + pass.perObjArgCount);
			auto* args = memory.allocate_array<target::MaterialShaderArgument>(first_count + stable.size());
			std::copy_n(pass.args, first_count, args);
			std::ranges::copy(stable, args + first_count);
			pass.args = args;
			pass.stableArgCount = static_cast<std::uint8_t>(stable.size());
			if (!shader.code_constants.empty())
			{
				pass.stableArgSize = static_cast<std::uint16_t>((*shader.code_constants.rbegin() + 1) * sizeof(vec4_t));
			}
		}

		std::map<std::uint32_t, std::uint32_t> choose_sampler_textures(const surface& source, const std::map<std::uint32_t, std::uint32_t>& sampler_of_texture)
		{
			std::map<std::uint32_t, std::uint32_t> result;
			for (const auto& texture : source.textures)
			{
				if (const auto sampler = sampler_of_texture.find(texture.slot); sampler != sampler_of_texture.end())
				{
					result.try_emplace(sampler->second, texture.name_hash);
				}
			}

			return result;
		}

		constexpr auto technique_variant_size = target::TECHNIQUE_INSTANCED_ZPREPASS - target::TECHNIQUE_ZPREPASS;

		bool is_shadow_technique(const std::int32_t index)
		{
			const auto type = index % technique_variant_size;
			return type == target::TECHNIQUE_BUILD_SHADOWMAP_DEPTH || type == target::TECHNIQUE_BUILD_SHADOWMAP_COLOR;
		}

		void add_vertex_constant(target::MaterialPass& pass, const std::uint32_t row, const std::uint16_t index)
		{
			target::MaterialShaderArgument added{};
			added.type = target::MTL_ARG_CODE_CONST;
			added.shader = target::MTL_SHADER_STAGE_VERTEX;
			added.dest = static_cast<std::uint16_t>(row);
			added.u.codeConst.index = index;
			added.u.codeConst.rowCount = 1;

			std::vector<target::MaterialShaderArgument> args(pass.args, pass.args + get_arg_count(pass));
			const auto first_stable = args.begin() + pass.perPrimArgCount + pass.perObjArgCount;
			args.insert(std::ranges::find_if(first_stable, args.end(), [](const target::MaterialShaderArgument& arg) { return arg.type != target::MTL_ARG_CODE_CONST; }), added);
			pass.args = memory.allocate_array<target::MaterialShaderArgument>(args.size());
			std::ranges::copy(args, pass.args);
			pass.stableArgCount++;
			pass.stableArgSize = static_cast<std::uint16_t>((row + 1) * sizeof(vec4_t));
		}

		bool is_debug_technique(const std::int32_t index) // shows normals, in no draw list
		{
			return index % technique_variant_size == target::TECHNIQUE_DEBUG_BUMPMAP;
		}

		class builder
		{
		public:
			builder(const surface& source, converted& out)
				: source_(source), out_(out)
			{
			}

			bool run(const std::string& light_name)
			{
				const auto* light = zones->find_techset(light_name);
				this->out_.stock = zones->find_material(light_name);
				if (!light || !this->out_.stock)
				{
					ZONETOOL_WARNING("H1 techset \"%s\" is missing", light_name.data());
					return false;
				}

				this->options_.srgb_textures = this->source_.srgb_textures;
				this->options_.resolved_normal = this->source_.resolved_normal;
				this->options_.scene_depth = this->source_.scene_depth;
				this->options_.scene_position = this->source_.water_depth.has_value();
				this->options_.own_lobes = this->source_.water_depth.has_value();
				this->options_.screen_reflection = this->source_.screen_color.has_value();
				this->options_.fixed_constants = this->source_.fixed_constants;
				this->options_.zero_buffers = this->source_.zero_buffers;
				this->options_.script_value = this->source_.script_value;
				this->options_.weapon_buffer = this->source_.weapon_buffer;
				this->options_.targets = this->source_.targets;
				this->options_.decal = this->source_.decal;
				this->options_.multiplies = this->source_.multiplies;
				this->options_.writes_normal = this->source_.writes_normal;
				this->options_.writes_gloss = this->source_.writes_gloss;
				this->options_.writes_specular = this->source_.writes_specular;
				this->options_.bends_normal = this->source_.bends_normal;
				this->options_.writes_occlusion = this->source_.writes_occlusion;
				this->options_.map_probes = this->source_.map_probes;
				this->options_.probe_fade = this->source_.probe_fade;
				this->options_.cloud_shadows = this->source_.cloud_shadows;
				this->options_.model_cloud = this->source_.model_cloud;
				this->options_.forward = this->source_.forward;
				this->options_.emission = this->source_.emission;
				this->options_.only_emission = this->source_.only_emission;
				this->options_.no_fog = this->source_.no_fog;
				this->options_.falloff = this->source_.falloff;
				this->options_.layer_uv = this->source_.layer_uv;
				this->options_.script_pair = this->source_.script_pair;
				this->options_.blend = this->source_.blend;
				this->options_.transmission = this->source_.transmission;
				this->options_.glow_scale = this->source_.glow_scale;
				this->options_.alpha_scales_glow = this->source_.alpha_scales_glow;
				this->options_.alpha_holds_glow = this->source_.alpha_holds_glow;
				this->options_.adds_glow = this->source_.adds_glow;
				this->options_.specular_boost = this->source_.specular_boost;
				this->options_.exposed_glow = this->source_.exposed_glow;
				this->options_.over_gun = this->source_.over_gun;
				this->options_.gun_normal = this->source_.gun_normal;
				this->options_.gun_gloss = this->source_.gun_gloss;
				this->out_.extra_row = this->source_.emission || this->source_.falloff;
				this->options_.constants_row = stock_constant_rows;

				auto* result = memory.allocate<target::MaterialTechniqueSet>();
				*result = *light;
				result->name = memory.duplicate_string(this->out_.name);
				for (auto i = 0; i < target::TECHNIQUE_COUNT; i++)
				{
					if (light->techniques[i] && !is_debug_technique(i))
					{
						result->techniques[i] = this->convert_technique(light->techniques[i], i);
					}
				}

				this->out_.techset = result;
				zones->dump_shaders(light);
				return !this->out_.joined.empty();
			}

		private:
			struct joined_technique
			{
				target::MaterialTechnique* technique;
				bool joined;
			};

			const surface& source_;
			converted& out_;
			shader_join::options options_;
			std::unordered_map<std::string, joined_technique> techniques_;
			std::unordered_map<std::string, std::optional<shader_join::result>> shaders_;
			std::unordered_set<std::string> reasons_;

			target::MaterialTechnique* convert_technique(const target::MaterialTechnique* light, const std::int32_t index)
			{
				auto [entry, inserted] = this->techniques_.try_emplace(light->hdr.name);
				if (inserted)
				{
					entry->second = this->join_technique(light, index);
				}

				if (entry->second.joined)
				{
					this->out_.joined.insert(index);
				}

				return entry->second.technique;
			}

			joined_technique join_technique(const target::MaterialTechnique* light, const std::int32_t index)
			{
				const auto size = sizeof(target::MaterialTechniqueHeader) + sizeof(target::MaterialPass) * light->hdr.passCount;
				auto* technique = reinterpret_cast<target::MaterialTechnique*>(memory.allocate_array<std::uint8_t>(size));
				std::memcpy(technique, light, size);

				auto joined = false;
				auto moved = false;
				for (auto i = 0; i < technique->hdr.passCount; i++)
				{
					joined |= this->join_pass(technique->passArray[i]);
					moved |= this->source_.wind && this->move_pass(technique->passArray[i], index);
				}

				if (moved)
				{
					technique->hdr.flags &= ~target::MTL_TECHFLAG_UNK4; // only stock passes that read the position alone
				}

				if (joined || moved)
				{
					technique->hdr.name = memory.duplicate_string(std::format("{}_{:08x}", light->hdr.name, this->source_.hash));
				}

				return {technique, joined};
			}

			bool join_pass(target::MaterialPass& pass)
			{
				const auto slots = get_slots(pass);
				if (!pass.pixelShader || (!slots.color && !slots.normal && !slots.specular && !slots.occlusion))
				{
					return false;
				}

				const std::string light_name = pass.pixelShader->name;
				this->options_.single_light = light_name.starts_with("l_");
				this->set_bound_slots(pass);
				this->options_.lights = this->options_.map_probes ? find_light_rows(pass) : std::nullopt;
				const auto free_row = get_first_free_row(pass);
				this->options_.code_constants.clear();
				this->options_.scene_glow.reset();
				for (auto i = 0u; i < this->source_.code_constants.size(); i++)
				{
					const auto& constant = this->source_.code_constants[i];
					if (constant.index == target::CONST_SRC_CODE_HDR_STAGE_PARMS)
					{
						this->options_.scene_glow = free_row + i;
						continue;
					}
					if (constant.index == target::CONST_SRC_CODE_EYEOFFSET)
					{
						this->options_.eye_row = free_row + i;
					}

					this->options_.code_constants[{constant.slot, constant.row}] = free_row + i;
				}

				const auto* shader = this->join_shader(light_name, slots, free_row);
				if (!shader)
				{
					return false;
				}

				if (this->out_.sampler_textures.empty())
				{
					this->out_.sampler_textures = choose_sampler_textures(this->source_, shader->sampler_of_texture);
				}

				this->out_.constant_rows = shader->constants_rows;
				this->out_.takes_fade |= shader->fade_texture.has_value();
				this->out_.takes_cloud |= shader->cloud_texture.has_value();
				pass.pixelShader = memory.allocate<target::MaterialPixelShader>();
				pass.pixelShader->name = memory.duplicate_string(this->get_shader_name(light_name, *shader, free_row));
				pass.customBufferFlags |= target::CUSTOM_BUFFER_MATERIAL;
				write_args(pass, this->source_, *shader, this->out_.sampler_textures);
				if (this->options_.lights)
				{
					write_fade_args(pass, *this->options_.lights);
				}

				return true;
			}

			const target::MaterialPass* find_wind_inputs(const std::int32_t index) const // of the stock pass that also reads the color, or the normal too
			{
				const auto* techset = zones->find_techset(this->source_.model ? "mc_l_sm_lmpb_t0c0n0sd0_nfwpf" : "wc_l_sm_lmpb_t0c0n0sd0om0_nfwpf");
				const auto variant = index - index % technique_variant_size;
				for (const auto candidate : {index, variant + target::TECHNIQUE_ZPREPASS_HIDIR})
				{
					const auto* technique = techset ? techset->techniques[candidate] : nullptr;
					const auto* shader = technique ? technique->passArray[0].vertexShader : nullptr;
					if (shader && shader_join::has_wind_inputs(zones->find_shader(target::ASSET_TYPE_VERTEXSHADER, shader->name), *this->source_.wind))
					{
						return &technique->passArray[0];
					}
				}

				return nullptr;
			}

			bool move_pass(target::MaterialPass& pass, const std::int32_t index)
			{
				const auto& wind = *this->source_.wind;
				if (!pass.vertexShader || (wind.motion == shader_join::wind_motion::foliage && is_shadow_technique(index))) // BO3's shadow of foliage stands still
				{
					return false;
				}

				const std::string stock_name = pass.vertexShader->name;
				if (stock_name.starts_with("vertcol_untextured")) // wireframe
				{
					return false;
				}

				try
				{
					const auto program = zones->find_shader(target::ASSET_TYPE_VERTEXSHADER, stock_name);
					if (program.empty())
					{
						throw std::runtime_error("the shader is in no techsets zone");
					}

					auto inputs = program;
					if (!shader_join::has_wind_inputs(program, wind))
					{
						const auto* donor = this->find_wind_inputs(index);
						if (!donor)
						{
							throw std::runtime_error("no vertex declaration has the inputs of the wind");
						}

						inputs = zones->find_shader(target::ASSET_TYPE_VERTEXSHADER, donor->vertexShader->name);
						pass.vertexDecl = donor->vertexDecl;
					}

					const auto row = get_first_free_row(pass);
					const auto key = std::format("{}|{}|{}", shader_join::get_key(wind), row, pass.vertexDecl ? pass.vertexDecl->name : "");
					const auto hash = utils::cryptography::crc32::compute(reinterpret_cast<const std::uint8_t*>(key.data()), key.size());
					const auto extension = std::min(stock_name.size(), stock_name.find('.'));
					const auto name = std::format("{}_{:08x}{}", stock_name.substr(0, extension), hash, stock_name.substr(extension));
					if (!moved_shaders.contains(name))
					{
						auto bytecode = shader_join::add_vertex_wind(program, inputs, wind, row);
						target::MaterialVertexShader shader{};
						shader.name = name.data();
						shader.prog.loadDef.program = reinterpret_cast<unsigned char*>(bytecode.data());
						shader.prog.loadDef.programSize = static_cast<std::uint32_t>(bytecode.size());
						target::vertex_shader::dump(&shader);
						moved_shaders.insert(name);
					}

					pass.vertexShader = memory.allocate<target::MaterialVertexShader>();
					pass.vertexShader->name = memory.duplicate_string(name);
					add_vertex_constant(pass, row, target::CONST_SRC_CODE_GAMETIME);
					return true;
				}
				catch (const std::exception& e)
				{
					if (this->reasons_.insert(e.what()).second)
					{
						ZONETOOL_WARNING("Techset \"%s\": \"%s\" does not move in the wind: %s", this->out_.name.data(), stock_name.data(), e.what());
					}
				}

				return false;
			}

			void set_bound_slots(const target::MaterialPass& pass)
			{
				this->options_.bound_textures = {1, 2, 3}; // probe and lightmaps, bound without args (0x1405C10B0)
				this->options_.bound_samplers = {1, 2, 3};
				for (auto i = 0u; i < get_arg_count(pass); i++)
				{
					const auto& arg = pass.args[i];
					if (is_pixel_arg(arg, target::MTL_ARG_CODE_TEXTURE) || is_pixel_arg(arg, target::MTL_ARG_MATERIAL_TEXTURE))
					{
						this->options_.bound_textures.insert(arg.dest);
					}
					else if (is_pixel_arg(arg, target::MTL_ARG_CODE_SAMPLER)
						|| (is_pixel_arg(arg, target::MTL_ARG_MATERIAL_SAMPLER) && !is_replaced_texture(arg.u.nameHash)))
					{
						this->options_.bound_samplers.insert(arg.dest);
					}
				}
			}

			std::string get_shader_name(const std::string& light, const shader_join::result& shader, const std::uint32_t free_row) const
			{
				const auto extension = std::min(light.size(), light.find('.'));
				const auto row = shader.code_constants.empty() ? "" : std::format("_{}", free_row);
				return std::format("{}_{:08x}{}{}", light.substr(0, extension), this->source_.hash, row, light.substr(extension));
			}

			shader_join::result join(const std::string& light, const shader_join::light_slots& slots) const
			{
				auto result = shader_join::join(this->source_.program, light, slots, this->options_);
				for (const auto& slot : result.textures | std::views::keys)
				{
					if (slot != this->source_.water_depth && slot != this->source_.screen_color && std::ranges::find(this->source_.textures, slot, &surface_texture::slot) == this->source_.textures.end())
					{
						throw std::runtime_error(std::format("the surface shader reads the engine texture t{}", slot));
					}
				}

				return result;
			}

			const shader_join::result* join_shader(const std::string& light_name, const shader_join::light_slots& slots, const std::uint32_t free_row)
			{
				auto [entry, inserted] = this->shaders_.try_emplace(std::format("{}|{}", light_name, this->source_.code_constants.empty() ? 0 : free_row));
				if (inserted)
				{
					try
					{
						const auto light = zones->find_pixel_shader(light_name);
						if (light.empty())
						{
							throw std::runtime_error("the shader is in no techsets zone");
						}

						entry->second = this->join(light, slots);
						if (entry->second->shares_sampler)
						{
							ZONETOOL_WARNING("Techset \"%s\": two textures of \"%s\" share a sampler, H1 has 16", this->out_.name.data(), light_name.data());
						}

						if (!entry->second->has_bo3_light && !this->options_.bends_normal && !this->options_.over_gun && slots.normal && slots.specular)
						{
							ZONETOOL_WARNING("Techset \"%s\": \"%s\" keeps the light of H1", this->out_.name.data(), light_name.data());
						}
						this->dump_shader(this->get_shader_name(light_name, *entry->second, free_row), entry->second->bytecode);
					}
					catch (const std::exception& e)
					{
						if (this->reasons_.insert(e.what()).second)
						{
							ZONETOOL_WARNING("Techset \"%s\": cannot join \"%s\": %s", this->out_.name.data(), light_name.data(), e.what());
						}
					}
				}

				return entry->second ? &*entry->second : nullptr;
			}

			void dump_shader(const std::string& name, std::string& bytecode) const
			{
				target::MaterialPixelShader shader{};
				shader.name = name.data();
				shader.prog.loadDef.program = reinterpret_cast<unsigned char*>(bytecode.data());
				shader.prog.loadDef.programSize = static_cast<std::uint32_t>(bytecode.size());
				target::pixel_shader::dump(&shader);
			}
		};
	}

	stock::stock_zones& get_zones()
	{
		if (!zones)
		{
			zones = std::make_unique<stock::stock_zones>();
		}

		return *zones;
	}

	const converted* get(const surface& source)
	{
		get_zones();
		const std::string light = get_light_techset(source);
		const auto name = std::format("{}_{:08x}", light, source.hash);
		auto [entry, inserted] = techsets.try_emplace(name);
		if (inserted)
		{
			auto result = std::make_unique<converted>();
			result->name = name;
			result->light = light;
			if (builder(source, *result).run(light))
			{
				target::techset::dump(result->techset);
				entry->second = std::move(result);
			}
		}

		return entry->second.get();
	}

	void dump_material(target::Material* material, const converted& techset)
	{
		zones->dump_material(material, techset.light);
	}

	std::uint32_t count()
	{
		return static_cast<std::uint32_t>(std::ranges::count_if(techsets, [](const auto& entry) { return entry.second != nullptr; }));
	}

	void clear()
	{
		techsets.clear();
		moved_shaders.clear();
		zones.reset();
		memory.clear();
	}
}
