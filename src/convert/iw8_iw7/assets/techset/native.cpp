#include <std_include.hpp>

#include "../../include.hpp"
#include "native.hpp"
#include "pixel.hpp"

#include <iw7/assets/techset.hpp>
#include <iw7/assets/vertexshader.hpp>
#include <iw7/assets/pixelshader.hpp>
#include <utils/cryptography.hpp>

namespace zonetool::iw8::converter::iw7::techset::native
{
	namespace
	{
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

		template <typename Shader>
		std::shared_ptr<shader_stage> make_stage(const MaterialTechnique& technique, const Shader* shader, const std::uint8_t source_flag, const target::MaterialShaderStageFlags flag)
		{
			if (!shader || !shader->prog.loadDef.program || !shader->prog.loadDef.programSize)
			{
				throw std::runtime_error(utils::string::va("technique has no shader program %s", shader ? shader->name : "none"));
			}

			auto stage = std::make_shared<shader_stage>();
			stage->flag = flag;
			stage->name = shader->name;
			stage->program = alys::shader::shader_object::parse(std::string(reinterpret_cast<const char*>(shader->prog.loadDef.program), shader->prog.loadDef.programSize));
			const auto count = technique.perPrimArgCount + technique.perObjArgCount + technique.stableArgCount + technique.neverArgCount;
			for (auto i = 0; i < count; i++)
			{
				if (technique.args[i].shader & source_flag)
				{
					stage->source_args.emplace_back(technique.args[i]);
				}
			}

			return stage;
		}

		MaterialTechniqueSet* find_techset(const Material* asset)
		{
			if (!asset->techniqueSet)
			{
				return nullptr;
			}

			auto* techset = static_cast<MaterialTechniqueSet*>(db_find_asset(ASSET_TYPE_TECHNIQUE_SET, asset->techniqueSet->name));
			return techset && techset->maskedTechniques ? techset : nullptr;
		}

		std::pair<const MaterialTechnique*, std::uint32_t> find_technique(const MaterialTechniqueSet* techset, const std::uint32_t type)
		{
			auto index = 0u;
			for (auto i = 0u; i < std::size(techset->techniqueMask.mask) * 64; i++)
			{
				if (!(techset->techniqueMask.mask[i / 64] >> (i % 64) & 1))
				{
					continue;
				}

				if (i == type)
				{
					return {techset->maskedTechniques[index], index};
				}

				index++;
			}

			return {};
		}

		void make_precise(instruction_list& instructions)
		{
			for (auto& instruction : instructions)
			{
				if (!is_declaration(instruction) && !instruction.operands.empty() && instruction.operands[0].type == D3D10_SB_OPERAND_TYPE_TEMP)
				{
					instruction.opcode.controls |= static_cast<std::uint32_t>(instruction.operands[0].components.mask) << 8;
				}
			}
		}

		std::uint32_t get_matrix(const std::uint32_t source) // first constant of a 4 row constant
		{
			for (const auto matrix : {target::CONST_SRC_CODE_TRANSPOSE_VIEW_PROJECTION_MATRIX, target::CONST_SRC_CODE_TRANSPOSE_SUN_SHADOW_LOOKUP_MATRIX,
				target::CONST_SRC_CODE_TRANSPOSE_WORLD_MATRIX0})
			{
				if (source >= static_cast<std::uint32_t>(matrix) && source < static_cast<std::uint32_t>(matrix) + 4)
				{
					return matrix;
				}
			}

			return source;
		}

		packed_constants pack_constants(const native_pass& pass)
		{
			packed_constants packed{};
			for (const auto& stage : {pass.vertex, pass.pixel})
			{
				if (!stage)
				{
					continue;
				}

				const auto usage = collect_usage(stage->instructions());
				for (const auto& [buffer, rows] : usage.rows)
				{
					if (buffer == IW8_BUFFER_MATERIAL || pass.instanced && buffer > IW8_BUFFER_MATERIAL)
					{
						continue;
					}

					for (const auto row : rows)
					{
						if (buffer != IW8_BUFFER_STABLE || row < CODE_ROW_BASE)
						{
							const MaterialShaderArgument* arg{};
							for (const auto& entry : stage->source_args)
							{
								if (entry.type == MTL_ARG_CODE_CONST && entry.dest <= row && (!arg || entry.dest > arg->dest))
								{
									arg = &entry;
								}
							}

							if (buffer == IW8_BUFFER_STABLE && arg)
							{
								throw std::runtime_error(utils::string::va("code constant %u + %u has no IW7 value", arg->index, row - arg->dest));
							}

							throw std::runtime_error(utils::string::va("cb%u[%u] of \"%s\" has no IW7 value", buffer, row, stage->name.data()));
						}

						const auto source = row - CODE_ROW_BASE;
						const auto matrix = get_matrix(source);
						const auto count = matrix == source && source != target::CONST_SRC_CODE_TRANSPOSE_VIEW_PROJECTION_MATRIX
							&& source != target::CONST_SRC_CODE_TRANSPOSE_WORLD_MATRIX0 && source != target::CONST_SRC_CODE_TRANSPOSE_SUN_SHADOW_LOOKUP_MATRIX ? 1u : 4u;
						for (auto i = 0u; i < count; i++)
						{
							const auto entry = matrix + i;
							if (packed.rows.contains(entry))
							{
								continue;
							}

							constant_row target_row{IW8_BUFFER_STABLE, packed.stable_rows};
							if (source == target::CONST_SRC_CODE_SH_PROBE_PARAMS)
							{
								target_row = {IW8_BUFFER_PER_PRIM, 5};
							}
							else if (matrix == target::CONST_SRC_CODE_TRANSPOSE_WORLD_MATRIX0)
							{
								target_row = {IW8_BUFFER_PER_PRIM, i};
							}
							else if (matrix == target::CONST_SRC_CODE_TRANSPOSE_VIEW_PROJECTION_MATRIX)
							{
								target_row = {IW8_BUFFER_PER_OBJECT, i};
							}
							else
							{
								packed.stable_rows++;
							}

							packed.rows.emplace(entry, target_row);
						}
					}
				}
			}

			return packed;
		}

		target::MaterialShaderArgument make_arg(const target::MaterialShaderArgumentType type, const target::MaterialShaderStageFlags stage, const std::uint32_t dest)
		{
			target::MaterialShaderArgument arg{};
			arg.type = type;
			arg.shader = static_cast<unsigned char>(stage);
			arg.dest = static_cast<unsigned short>(dest);
			return arg;
		}

		void add_constant_args(shader_stage& stage, const packed_constants& packed, std::array<std::vector<target::MaterialShaderArgument>, 3>& args)
		{
			auto& instructions = stage.instructions();
			const auto usage = collect_usage(instructions);
			const auto rows = usage.rows.find(IW8_BUFFER_STABLE);
			if (rows == usage.rows.end())
			{
				return;
			}

			std::set<std::uint32_t> sources;
			for (const auto row : rows->second)
			{
				sources.emplace(get_matrix(row - CODE_ROW_BASE));
			}

			for (const auto row : rows->second)
			{
				replace_constant(instructions, {IW8_BUFFER_STABLE, row}, packed.rows.at(row - CODE_ROW_BASE));
			}

			for (const auto source : sources)
			{
				const auto& first = packed.rows.at(source);
				auto arg = make_arg(target::MTL_ARG_CODE_CONST, stage.flag, first.row);
				arg.u.codeConst.index = static_cast<unsigned short>(source);
				arg.u.codeConst.rowCount = packed.rows.contains(source + 1) && get_matrix(source + 1) == source ? 4 : 1;
				args[first.buffer].emplace_back(arg);
			}
		}

		class slot_allocator
		{
		public:
			explicit slot_allocator(const std::vector<std::uint32_t>& used)
			{
				this->used_.insert(used.begin(), used.end());
			}

			std::uint32_t allocate()
			{
				auto slot = 0u;
				while (this->used_.contains(slot))
				{
					slot++;
				}

				this->used_.emplace(slot);
				return slot;
			}

		private:
			std::set<std::uint32_t> used_;
		};

		std::uint32_t bind_texture(native_techset& techset, const std::uint32_t index, const std::uint32_t sampler)
		{
			const auto entry = std::ranges::find_if(techset.textures, [&](const texture_binding& binding)
			{
				return binding.index == index && binding.sampler == sampler;
			});

			if (entry != techset.textures.end())
			{
				return static_cast<std::uint32_t>(entry - techset.textures.begin());
			}

			const auto first = std::ranges::none_of(techset.textures, [&](const texture_binding& binding) { return binding.index == index; });
			techset.textures.emplace_back(index, sampler, first ? std::format("iw8Texture{}", index) : std::format("iw8Texture{}Sampler{}", index, sampler));
			return static_cast<std::uint32_t>(techset.textures.size() - 1);
		}

		void add_resource_args(shader_stage& stage, native_techset& techset, std::vector<target::MaterialShaderArgument>& args)
		{
			auto& instructions = stage.instructions();
			const auto usage = collect_usage(instructions);

			std::vector<std::uint32_t> fixed;
			for (const auto slot : usage.textures)
			{
				if (slot < LOCAL_SLOT_BASE)
				{
					fixed.emplace_back(slot);
				}
			}

			slot_allocator slots(fixed);
			std::map<std::uint32_t, std::uint32_t> texture_map;
			for (const auto slot : usage.textures)
			{
				if (slot < LOCAL_SLOT_BASE)
				{
					continue;
				}

				const auto dest = slots.allocate();
				texture_map.emplace(slot, dest);
				if (slot >= CODE_SLOT_BASE)
				{
					auto arg = make_arg(target::MTL_ARG_CODE_TEXTURE, stage.flag, dest);
					arg.u.codeSampler = slot - CODE_SLOT_BASE;
					args.emplace_back(arg);
					continue;
				}

				const auto index = slot - LOCAL_SLOT_BASE;
				const auto samplers = stage.texture_samplers.find(index);
				const auto sampler = samplers != stage.texture_samplers.end() ? *samplers->second.begin() : IW8_SAMPLER_ANISO_WRAP;
				auto arg = make_arg(target::MTL_ARG_MATERIAL_TEXTURE, stage.flag, dest);
				arg.u.nameHash = target::shader::hash_name(techset.textures[bind_texture(techset, index, sampler)].name.data());
				args.emplace_back(arg);
			}

			auto next_sampler = 0u;
			std::map<std::uint32_t, std::uint32_t> sampler_map;
			for (const auto sampler : usage.samplers)
			{
				const auto dest = next_sampler++;
				sampler_map.emplace(sampler, dest);
				if (sampler >= CODE_SAMPLER_BASE)
				{
					auto arg = make_arg(target::MTL_ARG_CODE_SAMPLER, stage.flag, dest);
					arg.u.codeSampler = sampler - CODE_SAMPLER_BASE;
					args.emplace_back(arg);
					continue;
				}

				if (sampler < MATERIAL_SAMPLER_BASE)
				{
					std::uint32_t texture{};
					for (const auto& instruction : instructions)
					{
						for (auto i = std::size_t{1}; i < instruction.operands.size(); i++)
						{
							if (instruction.operands[i].type == D3D10_SB_OPERAND_TYPE_SAMPLER && instruction.operands[i].indices[0].value.uint32 == sampler
								&& instruction.operands[i - 1].type == D3D10_SB_OPERAND_TYPE_RESOURCE)
							{
								texture = instruction.operands[i - 1].indices[0].value.uint32;
							}
						}
					}

					throw std::runtime_error(utils::string::va("texture t%u with sampler s%u has no source", texture, sampler));
				}

				const auto texture = std::ranges::find_if(stage.texture_samplers, [&](const auto& entry)
				{
					return entry.second.contains(sampler - MATERIAL_SAMPLER_BASE);
				});

				auto arg = make_arg(target::MTL_ARG_MATERIAL_SAMPLER, stage.flag, dest);
				arg.u.nameHash = target::shader::hash_name(techset.textures[bind_texture(techset, texture->first, sampler - MATERIAL_SAMPLER_BASE)].name.data());
				args.emplace_back(arg);
			}

			if (next_sampler > 16)
			{
				throw std::runtime_error("shader needs more than 16 samplers");
			}

			relocate_slots(instructions, D3D10_SB_OPERAND_TYPE_RESOURCE, texture_map);
			relocate_slots(instructions, D3D10_SB_OPERAND_TYPE_SAMPLER, sampler_map);
		}

		void add_material_constants(shader_stage& stage, std::vector<target::MaterialShaderArgument>& args)
		{
			const auto usage = collect_usage(stage.instructions());
			if (!usage.rows.contains(IW8_BUFFER_MATERIAL) && !usage.whole_buffers.contains(IW8_BUFFER_MATERIAL))
			{
				return;
			}

			for (const auto& source : stage.source_args)
			{
				if (source.type == MTL_ARG_MATERIAL_CONST)
				{
					auto arg = make_arg(target::MTL_ARG_MATERIAL_CONST, stage.flag, source.dest);
					arg.u.nameHash = target::shader::hash_name(get_constant_name(source.index).data());
					args.emplace_back(arg);
				}
			}
		}

		bool is_shaded(const pass_role role)
		{
			return role == pass_role::lit || role == pass_role::emissive;
		}

		std::string hash_program(const std::string& program)
		{
			return utils::cryptography::sha1::compute(program, true).substr(0, 16);
		}

		template <typename Shader>
		Shader* make_shader(shader_stage& stage, utils::memory::allocator& allocator)
		{
			remove_unused_declarations(stage.instructions());
			const auto program = stage.program.serialize();
			check_program(program, stage.name);

			auto* shader = allocator.allocate<Shader>();
			shader->name = allocator.duplicate_string(hash_program(program));
			shader->debugName = shader->name;
			shader->prog.loadDef.program = allocator.allocate_array<unsigned char>(program.size());
			std::memcpy(shader->prog.loadDef.program, program.data(), program.size());
			shader->prog.loadDef.programSize = static_cast<unsigned int>(program.size());
			return shader;
		}

		std::string get_source_name(const std::uint8_t source)
		{
			switch (source)
			{
			case target::STREAM_SRC_POSITION:
				return "p";
			case target::STREAM_SRC_COLOR:
				return "c";
			case target::STREAM_SRC_TEXCOORD_0:
				return "t0";
			case target::STREAM_SRC_NORMAL:
				return "n";
			case target::STREAM_SRC_TANGENT:
				return "t";
			case target::STREAM_SRC_TEXCOORD_1:
				return "t1";
			case target::STREAM_SRC_TEXCOORD_2:
				return "t2";
			case target::STREAM_SRC_LIGHTMAP_COORDS:
				return "l";
			case target::STREAM_SRC_SELF_VISIBILITY:
				return "sv";
			default:
				return std::format("x{}", source - target::STREAM_SRC_NORMAL_TRANSFORM_0);
			}
		}

		std::string get_destination_name(const std::uint8_t destination)
		{
			switch (destination)
			{
			case target::STREAM_DST_POSITION:
				return "p";
			case target::STREAM_DST_NORMAL:
				return "n";
			case target::STREAM_DST_COLOR_0:
				return "c0";
			default:
				return std::format("t{}", destination - target::STREAM_DST_TEXCOORD_0);
			}
		}

		target::MaterialVertexDeclaration* make_vertex_decl(const vertex_layout& layout, utils::memory::allocator& allocator)
		{
			if (layout.streams.empty())
			{
				return nullptr;
			}

			std::string name;
			auto* decl = allocator.allocate<target::MaterialVertexDeclaration>();
			decl->streamCount = static_cast<unsigned char>(layout.streams.size());
			for (auto i = 0u; i < layout.streams.size(); i++)
			{
				const auto& stream = layout.streams[i];
				name += std::format("{}{}.{:x}", get_source_name(stream.source), get_destination_name(stream.destination), stream.mask);
				decl->hasOptionalSource |= stream.source > target::STREAM_SRC_TANGENT;
				decl->routing.data[i].source = static_cast<target::MaterialStreamStreamSource>(stream.source);
				decl->routing.data[i].dest = static_cast<target::MaterialStreamDestination>(stream.destination);
				decl->routing.data[i].mask = stream.mask;
			}

			decl->name = allocator.duplicate_string(name);
			return decl;
		}

		std::uint64_t get_resource_flags(const std::set<std::uint32_t>& textures)
		{
			std::uint64_t flags{};
			for (const auto& [slot, flag] : std::initializer_list<std::pair<std::uint32_t, std::uint64_t>>{
				{IW7_SLOT_LIGHTS, target::PASS_RESOURCE_LIGHTS},
				{IW7_SLOT_SPOT_SHADOWS, target::PASS_RESOURCE_LIGHTS},
				{IW7_SLOT_REFLECTION_PROBES, target::PASS_RESOURCE_REFLECTION_PROBES},
				{IW7_SLOT_EFFECT_QUADS, target::PASS_RESOURCE_EFFECT_QUADS},
				{IW7_SLOT_LIGHT_TILES, target::PASS_RESOURCE_LIGHT_TILES},
				{IW7_SLOT_LIGHT_CLUSTERS, target::PASS_RESOURCE_LIGHT_CLUSTERS},
				{IW7_SLOT_LIGHT_Z_BINS, target::PASS_RESOURCE_LIGHT_Z_BINS}})
			{
				flags |= textures.contains(slot) ? flag : 0;
			}

			return flags;
		}

		target::MaterialTechnique* make_technique(native_techset& techset, native_pass& pass, utils::memory::allocator& allocator)
		{
			const auto packed = pack_constants(pass);
			std::array<std::vector<target::MaterialShaderArgument>, 3> args;
			std::vector<target::MaterialShaderArgument> resources;
			for (const auto& stage : {pass.vertex, pass.pixel})
			{
				if (stage)
				{
					add_constant_args(*stage, packed, args);
					add_material_constants(*stage, resources);
					add_resource_args(*stage, techset, resources);
				}
			}

			args[2].insert(args[2].end(), resources.begin(), resources.end());
			std::vector<target::MaterialShaderArgument> list;
			for (auto& group : args)
			{
				std::ranges::stable_sort(group, {}, [](const target::MaterialShaderArgument& arg)
				{
					const auto named = arg.type == target::MTL_ARG_MATERIAL_CONST || arg.type == target::MTL_ARG_MATERIAL_TEXTURE || arg.type == target::MTL_ARG_MATERIAL_SAMPLER;
					return std::tuple(arg.type, named ? arg.u.nameHash : arg.dest, arg.dest);
				});

				list.insert(list.end(), group.begin(), group.end());
			}

			const auto uses_material = std::ranges::any_of(resources, [](const auto& arg) { return arg.type == target::MTL_ARG_MATERIAL_CONST; });
			auto* technique = reinterpret_cast<target::MaterialTechnique*>(allocator.allocate_array<char>(sizeof(target::MaterialTechnique)));
			technique->hdr.passCount = 1;

			auto& result = technique->passArray[0];
			result.vertexShader = make_shader<target::MaterialVertexShader>(*pass.vertex, allocator);
			result.vertexDecl = make_vertex_decl(pass.layout, allocator);
			if (pass.pixel)
			{
				check_linkage(pass.vertex->program, pass.pixel->program, pass.pixel->name);
				result.pixelShader = make_shader<target::MaterialPixelShader>(*pass.pixel, allocator);
				result.pixelOutputMask = pass.pixel->program.get_signatures()[alys::shader::chunk_osgn].size() > 1 ? 3 : 1;
			}
			else
			{
				result.pixelShader = allocator.allocate<target::MaterialPixelShader>();
				result.pixelShader->name = allocator.duplicate_string("null.hlsl");
				add_csv_row("pixelshader", ",null.hlsl");
			}

			result.perPrimArgCount = static_cast<unsigned char>(args[0].size());
			result.perObjArgCount = static_cast<unsigned char>(args[1].size());
			result.stableArgCount = static_cast<unsigned char>(args[2].size());
			for (const auto& arg : args[0])
			{
				result.perPrimArgSize = std::max(result.perPrimArgSize, static_cast<unsigned short>((arg.dest + arg.u.codeConst.rowCount) * 16));
			}

			result.perObjArgSize = static_cast<unsigned short>(args[1].size() * 64);
			result.stableArgSize = static_cast<unsigned short>(packed.stable_rows * 16);
			result.customBufferFlags = pass.role == pass_role::shadow ? 3 : 1;
			result.depthStencilStateMask = pass.role == pass_role::prepass ? 0x17 : 1;
			result.customSamplerFlags = 1;
			result.resourceFlags = target::PASS_RESOURCE_PER_OBJECT_BUFFER | target::PASS_RESOURCE_STABLE_BUFFER;
			result.resourceFlags |= pass.instanced ? target::PASS_RESOURCE_INSTANCED : target::PASS_RESOURCE_PER_PRIM_BUFFER;
			result.vertexFormat = target::PASS_VERTEX_FORMAT_MODEL;
			if (pass.role == pass_role::lit)
			{
				result.vertexFormat = techset.type == geometry::world ? target::PASS_VERTEX_FORMAT_WORLD : target::PASS_VERTEX_FORMAT_MODEL_LIT;
				technique->hdr.flags = techset.type == geometry::world ? 0 : target::TECHNIQUE_FLAG_MODEL_LIT;
			}

			if (techset.type == geometry::effect_quad)
			{
				result.vertexFormat = target::PASS_VERTEX_FORMAT_EFFECT_QUAD;
				result.resourceFlags |= target::PASS_RESOURCE_EFFECT_QUADS;
			}
			else if (pass.layout.effect_lightmap)
			{
				technique->hdr.flags = target::TECHNIQUE_FLAG_MODEL_LIT;
			}

			if (pass.layout.reads_probes)
			{
				result.resourceFlags |= target::PASS_RESOURCE_MODEL_PROBES | (pass.instanced ? target::PASS_RESOURCE_INSTANCED_LIGHTING : 0);
			}

			if (uses_material)
			{
				result.resourceFlags |= target::PASS_RESOURCE_MATERIAL_BUFFER;
			}

			if (pass.pixel)
			{
				const auto textures = collect_usage(pass.pixel->instructions()).textures;
				result.resourceFlags |= get_resource_flags(textures);
				result.codeSamplerMask = textures.contains(IW7_SLOT_LIGHTMAP_SECONDARY) && pass.role == pass_role::lit ? 7 : 0;
			}

			if (pass.role == pass_role::prepass && !pass.pixel && !pass.instanced)
			{
				technique->hdr.flags = target::TECHNIQUE_FLAG_POSITION_ONLY_PREPASS;
			}

			result.args = allocator.allocate_array<target::MaterialShaderArgument>(list.size());
			std::ranges::copy(list, result.args);

			const auto role = std::array{"prepass", "shadow", "lit", "emissive"}[static_cast<std::size_t>(pass.role)];
			technique->hdr.name = allocator.duplicate_string(std::format("iw8_{}_{}_{}", role, result.vertexShader->name,
				pass.pixel ? hash_program(std::string(result.pixelShader->name) + techset.name) : "null"));
			return technique;
		}

		void convert_effect_pass(native_pass& pass, const geometry type, const Particle_MaterialData& emitter)
		{
			prepare_effect_stage(*pass.vertex, emitter);
			prepare_effect_stage(*pass.pixel, emitter);
			rename_lightmap_uv(*pass.vertex, *pass.pixel);
			const auto unlit = is_unlit_effect(*pass.pixel);
			pass.layout = type == geometry::effect_quad ? convert_effect_quad_vertex(*pass.vertex, unlit) : convert_effect_mesh_vertex(*pass.vertex, unlit);
			fold_constants(pass.vertex->instructions());
			finish_stage(*pass.vertex);
			make_precise(pass.vertex->instructions());

			pixel_options options{pass.layout.position_output, 0, 0, true};
			options.position_semantic = TEXCOORD_EFFECT_POSITION;
			convert_pixel(*pass.pixel, options);
			finish_stage(*pass.pixel);
		}

		native_pass convert_pass(const MaterialTechnique* source, const native_techset& techset, const pass_role role, const bool instanced, const std::uint32_t table_index,
			const std::optional<std::uint32_t> output_transform, const Particle_MaterialData& emitter, const bool vertex_lit)
		{
			native_pass pass{role, instanced, source};
			pass.output_transform = output_transform;
			pass.table_index = table_index;
			pass.vertex = make_stage(*source, find_loaded(ASSET_TYPE_VERTEXSHADER, source->vertexShader), MTL_SHADER_STAGE_VS, target::MTL_SHADER_STAGE_VS);
			const auto shaded = is_shaded(role);
			if (shaded || source->stateBits.depthStencilRasterizerBits & IW8_DEPTH_ALPHA_TEST)
			{
				pass.pixel = make_stage(*source, find_loaded(ASSET_TYPE_PIXELSHADER, source->pixelShader), MTL_SHADER_STAGE_PS, target::MTL_SHADER_STAGE_PS);
			}

			if (techset.type >= geometry::effect_quad)
			{
				convert_effect_pass(pass, techset.type, emitter);
				return pass;
			}

			pass.layout = techset.type == geometry::quad ? convert_quad_vertex(*pass.vertex)
				: techset.type == geometry::world ? convert_world_vertex(*pass.vertex, shaded)
				: convert_model_vertex(*pass.vertex, shaded, instanced, shaded ? count_volume_tiles(*pass.pixel) : 0, vertex_lit);
			finish_stage(*pass.vertex);
			make_precise(pass.vertex->instructions());
			if (!pass.pixel)
			{
				return pass;
			}

			if (shaded && techset.variant == techset_variant::decal_volume)
			{
				apply_decal_mask(*pass.pixel);
			}

			if (shaded)
			{
				convert_pixel(*pass.pixel, {pass.layout.position_output, pass.layout.probe_output, pass.layout.probe_tiles, true, output_transform, techset.sky});
			}
			else
			{
				convert_alpha_test(*pass.pixel);
			}

			finish_stage(*pass.pixel);
			return pass;
		}

		void add_slots(native_techset& techset, const std::uint32_t pass, const std::uint32_t first, const std::uint32_t count)
		{
			const auto instanced = techset.passes[pass].instanced;
			for (auto i = 0u; i < count; i++)
			{
				techset.slots.emplace(first + i + (instanced ? target::TECHNIQUE_INSTANCED_DEPTH_PREPASS : 0), pass);
				if (techset.type == geometry::world)
				{
					techset.slots.emplace(first + target::TECHNIQUE_NO_DISPLACEMENT_DEPTH_PREPASS + i, pass);
				}
			}
		}

		geometry get_geometry(const Material* asset)
		{
			switch (asset->materialType & 0xFF0000)
			{
			case 0x210000:
				return geometry::world;
			case 0x80000:
			case 0x90000:
				return geometry::model;
			case 0x400000:
				return asset->materialType & 0x2000 ? geometry::effect_quad : geometry::effect_mesh;
			case 0:
				return geometry::quad;
			default:
				throw std::runtime_error(utils::string::va("material type 0x%X", asset->materialType));
			}
		}

		void dump_techset(native_techset& techset)
		{
			utils::memory::allocator allocator;
			std::vector<target::MaterialTechnique*> techniques;
			for (auto& pass : techset.passes)
			{
				auto* technique = techniques.emplace_back(make_technique(techset, pass, allocator));
				target::vertex_shader::dump(technique->passArray[0].vertexShader);
				if (pass.pixel)
				{
					target::pixel_shader::dump(technique->passArray[0].pixelShader);
				}
			}

			auto* asset = allocator.allocate<target::MaterialTechniqueSet>();
			asset->name = allocator.duplicate_string(techset.name);
			for (const auto& pass : techset.passes)
			{
				if (pass.layout.layer_count > 1)
				{
					asset->worldVertFormat = target::shader::find_vertex_layer_format(pass.layout.layer_count - 1, std::popcount(pass.layout.transform_mask));
				}
			}

			std::vector<target::MaterialTechnique*> masked;
			for (const auto& [slot, pass] : techset.slots)
			{
				asset->techniqueMask[slot >> 6] |= 1ull << (slot & target::TECHNIQUE_MASK);
				masked.emplace_back(techniques[pass]);
			}

			for (auto i = 1u; i < std::size(asset->techniqueMaskStartIndex); i++)
			{
				asset->techniqueMaskStartIndex[i] = static_cast<short>(asset->techniqueMaskStartIndex[i - 1] + std::popcount(asset->techniqueMask[i - 1]));
			}

			asset->techniqueCount = static_cast<unsigned short>(masked.size());
			asset->techniques = masked.data();
			target::techset::dump(asset);
		}

		std::string get_variant_suffix(const techset_variant variant)
		{
			return std::array{"", "_volume", "_pw"}[static_cast<std::size_t>(variant)];
		}

		native_techset convert_techset(const Material* asset, const MaterialTechniqueSet* source, const Particle_MaterialData* emitter, const techset_variant variant)
		{
			native_techset techset{};
			techset.variant = variant;
			techset.type = get_geometry(asset);
			techset.sky = asset->contents & PHYSICS_CONTENTS_SKY;
			techset.name = std::format("iw8_{}", utils::string::replace(source->name, "/", "_")) + get_emitter_suffix(emitter) + get_variant_suffix(variant);
			const auto add_pass = [&](const std::uint32_t type, const pass_role role, const bool instanced, const std::optional<std::uint32_t> output_transform = {}, const bool vertex_lit = false) -> std::optional<std::uint32_t>
			{
				const auto [technique, index] = find_technique(source, type);
				if (!technique)
				{
					return {};
				}

				techset.passes.emplace_back(convert_pass(technique, techset, role, instanced, index, output_transform, emitter ? *emitter : Particle_MaterialData{}, vertex_lit));
				return static_cast<std::uint32_t>(techset.passes.size() - 1);
			};

			const auto is_lit = find_technique(source, TECHNIQUE_LIT_FORWARDPLUS_BITMASK).first != nullptr;
			if (!is_lit && !find_technique(source, TECHNIQUE_EMISSIVE).first)
			{
				throw std::runtime_error("techset has no lit or emissive technique");
			}

			if (techset.type == geometry::quad)
			{
				const auto [technique, index] = find_technique(source, TECHNIQUE_EMISSIVE);
				const auto is_2d = std::any_of(technique->args, technique->args + technique->perObjArgCount + technique->perPrimArgCount, [](const MaterialShaderArgument& arg)
				{
					return arg.type == MTL_ARG_CODE_CONST && arg.index == CONST_SRC_CODE_HDR_OUTPUT_TRANSFORM;
				});

				const auto unlit = add_pass(TECHNIQUE_EMISSIVE, pass_role::emissive, false, is_2d ? std::optional(HDR_OUTPUT_TRANSFORM_NONE) : std::nullopt);
				const auto emissive = is_2d ? add_pass(TECHNIQUE_EMISSIVE, pass_role::emissive, false, HDR_OUTPUT_TRANSFORM_LINEAR) : unlit;
				techset.slots = {{target::TECHNIQUE_UNLIT, *unlit}, {target::TECHNIQUE_UNLIT_UNK, *unlit}, {target::TECHNIQUE_EMISSIVE, *emissive},
					{target::TECHNIQUE_EMISSIVE_UNK, *unlit}, {target::TECHNIQUE_EMISSIVE_DEBUG, *emissive}};
				dump_techset(techset);
				return techset;
			}

			if (techset.type >= geometry::effect_quad)
			{
				const auto pass = *add_pass(TECHNIQUE_EMISSIVE, pass_role::emissive, false);
				techset.distortion = is_distortion(*techset.passes[pass].pixel);
				techset.frame_blend = blends_frames(*techset.passes[pass].pixel);
				techset.effect_unlit = is_unlit_effect(*techset.passes[pass].pixel);
				const auto& stages = techset.passes[pass];
				techset.effect_lit = !techset.effect_unlit && (reads_code_texture(*stages.pixel, CODE_TEXTURE_EFFECT_LIGHTMAP_COLOR) || reads_code_texture(*stages.vertex, CODE_TEXTURE_EFFECT_LIGHTMAP_COLOR));
				techset.effect_directional = !techset.effect_unlit && (reads_code_texture(*stages.pixel, CODE_TEXTURE_EFFECT_LIGHTMAP_SH) || reads_code_texture(*stages.vertex, CODE_TEXTURE_EFFECT_LIGHTMAP_SH));
				techset.slots = {{target::TECHNIQUE_EMISSIVE, pass}, {target::TECHNIQUE_EMISSIVE_DEBUG, pass}};
				if (techset.distortion)
				{
					add_slots(techset, pass, target::TECHNIQUE_LIT, 14);
				}
				else
				{
					techset.slots.emplace(target::TECHNIQUE_UNLIT, pass);
				}

				dump_techset(techset);
				return techset;
			}

			for (const auto instanced : {false, true})
			{
				if (instanced && techset.type == geometry::world)
				{
					break;
				}

				const auto lit = is_lit ? add_pass(TECHNIQUE_LIT_FORWARDPLUS_BITMASK, pass_role::lit, instanced) : add_pass(TECHNIQUE_EMISSIVE, pass_role::emissive, instanced);
				if (is_lit && variant == techset_variant::vertex_lit)
				{
					const auto vertex_lit = add_pass(TECHNIQUE_LIT_FORWARDPLUS_BITMASK, pass_role::lit, instanced, {}, true);
					for (const auto slot : {13u, 14u, 15u, 22u, 25u, 26u}) // the lit techniques with probe weights
					{
						add_slots(techset, *vertex_lit, slot, 1);
					}
				}

				add_slots(techset, *lit, target::TECHNIQUE_UNLIT, 1);
				if (!is_lit)
				{
					add_slots(techset, *lit, target::TECHNIQUE_EMISSIVE, 1);
				}

				add_slots(techset, *lit, target::TECHNIQUE_LIT, 14);
				if (find_technique(source, TECHNIQUE_DEPTH_PREPASS).first)
				{
					if (const auto prepass = add_pass(TECHNIQUE_BUILD_SHADOWMAP_DEPTH, pass_role::prepass, instanced)) // the prepass pixel shader without the normal
					{
						add_slots(techset, *prepass, target::TECHNIQUE_DEPTH_PREPASS, 6); // TODO: velocity and object id outputs
					}
				}

				if (const auto shadow = add_pass(TECHNIQUE_BUILD_SHADOWMAP_DEPTH, pass_role::shadow, instanced))
				{
					add_slots(techset, *shadow, target::TECHNIQUE_BUILD_SHADOWMAP_DEPTH, 1);
				}
			}

			techset.alpha_test = std::ranges::any_of(techset.passes, [](const native_pass& pass) { return !is_shaded(pass.role) && pass.pixel; });
			dump_techset(techset);
			return techset;
		}

		std::array<std::uint64_t, 14> make_effect_depth_stencil_states(const std::uint32_t bits)
		{
			const auto combine = [](const std::uint64_t high, const std::uint32_t low) { return high << 32 | low; };
			const auto depth = bits & 0xCF;
			return
			{
				combine(0x0909, bits),
				combine(0x1010, 0xE02E0240 | depth),
				combine(0x0404, bits),
				combine(0x0202, 0xE02E0241 | depth),
				combine(0x1212, 0xE02E0241 | depth),
				combine(0x0909, bits | 1),
				combine(0x1010, 0xE02E0241 | depth),
				combine(0xFFFF, 0xE03E0341 | depth),
				combine(0xFFFF, 0xE03E0341),
				combine(0xFFFF, bits),
			};
		}

		std::array<std::uint64_t, 14> make_depth_stencil_states(const std::uint32_t bits)
		{
			const auto combine = [](const std::uint64_t high, const std::uint32_t low) { return high << 32 | low; };
			const auto depth = bits & 0xCF;
			return
			{
				combine(0x1111, bits & ~0x30u),
				combine(0x7676, 0xE02E0240 | depth),
				combine(0x5656, 0xE02E0240 | depth),
				combine(0x1010, 0xE02E0240 | depth),
				combine(0x0404, 0xE02E0240 | depth),
				combine(0x1111, (bits & ~0x3Eu) | 0xC),
				combine(0x0808, (bits & ~0x3Eu) | 0xC),
				combine(0x0808, 0x00040040 | depth),
				combine(0x0808, 0x0004004C | (bits & 0xC1)),
				combine(0x0808, bits & ~0x30u),
				combine(0x1111, (bits & ~0x30u) | 1),
				combine(0x7676, 0xE02E0241 | depth),
				combine(0x5656, 0xE02E0241 | depth),
				combine(0x1010, 0xE02E0241 | depth),
			};
		}
	}

	std::string get_constant_name(const std::uint32_t index)
	{
		return std::format("iw8Constant{}", index);
	}

	std::string get_emitter_suffix(const Particle_MaterialData* emitter)
	{
		if (!emitter || !emitter->featureEnabledFlags)
		{
			return {};
		}

		return "_" + utils::cryptography::sha1::compute(std::string(reinterpret_cast<const char*>(emitter), sizeof(*emitter)), true).substr(0, 8);
	}

	state_definition make_state(const native_pass& pass, const bool effect)
	{
		const auto& source = pass.source->stateBits;
		const auto load_state = to_iw7_state({source.depthStencilRasterizerBits, source.blendBits});
		state_definition state{};
		std::ranges::copy(load_state, state.load_bits.begin());

		const auto blended = is_shaded(pass.role) && source.blendBits & 0x3FFFFF;
		if (effect)
		{
			state.load_bits[0] |= 0x40;
			state.load_bits[3] = state.load_bits[2];
			state.load_bits[4] = 0;
			state.depth_stencil_bits = make_effect_depth_stencil_states(state.load_bits[1]);
			state.blend_bits = {state.load_bits[2] & 0x0FFFFFFF, state.load_bits[3] & 0x0FFFFFFF, 0, 0};
			state.rasterizer_state = static_cast<std::uint8_t>((state.load_bits[0] >> 3 & 3) | (state.load_bits[1] >> 4 & 3) << 2);
			return state;
		}

		state.load_bits[0] = (state.load_bits[0] & ~0x40u) | (pass.role == pass_role::shadow ? 0x40 : is_shaded(pass.role) && !blended ? 0x400 : 0);
		if (pass.role != pass_role::shadow)
		{
			state.load_bits[1] |= blended ? target::GFXS1_STENCIL_DECAL : target::GFXS1_STENCIL_OPAQUE;
		}

		if (!is_shaded(pass.role))
		{
			state.load_bits[2] = 0x12012; // no color write
		}

		state.load_bits[3] = 0;
		state.load_bits[4] = 0;
		state.depth_stencil_bits = make_depth_stencil_states(state.load_bits[1]);
		for (auto i = 0u; i < state.blend_bits.size(); i++)
		{
			state.blend_bits[i] = state.load_bits[2 + i] & 0x0FFFFFFF;
		}

		if (state.blend_bits[0] == 0x12012)
		{
			state.blend_bits[0] = 0;
		}

		state.rasterizer_state = static_cast<std::uint8_t>((state.load_bits[0] >> 3 & 3) | (state.load_bits[1] >> 4 & 3) << 2);
		return state;
	}

	const native_techset* convert(const Material* asset, const Particle_MaterialData* emitter, const techset_variant variant)
	{
		static std::unordered_map<std::string, std::optional<native_techset>> converted;
		const auto* source = find_techset(asset);
		if (!source)
		{
			return nullptr;
		}

		const auto [entry, inserted] = converted.try_emplace(source->name + get_emitter_suffix(emitter) + get_variant_suffix(variant));
		if (inserted)
		{
			try
			{
				entry->second = convert_techset(asset, source, emitter, variant);
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("Techset \"%s\" of material \"%s\" is not native: %s", source->name, asset->name, e.what());
			}
		}

		return entry->second ? &*entry->second : nullptr;
	}
}
