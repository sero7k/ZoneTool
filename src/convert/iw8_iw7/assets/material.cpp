#include <std_include.hpp>

#include "../include.hpp"
#include "material.hpp"
#include "techset/native.hpp"
#include "gfximage.hpp"
#include "havok.hpp"

#include <iw7/assets/techset.hpp>

namespace zonetool::iw8::converter::iw7::material
{
	namespace
	{
		namespace target = zonetool::iw7;
		namespace native = techset::native;

		std::uint64_t convert_surface_type_bits(const unsigned int surface_flags)
		{
			const auto surf_type = havok::convert_surface_type(static_cast<SurfaceType>((surface_flags >> 19) & 0x3Fu));
			return surf_type ? (1ull << (surf_type - 1)) : 0ull;
		}

		GfxImage* find_texture(const Material* asset, const unsigned char index)
		{
			for (auto i = 0; i < asset->textureCount; i++)
			{
				if (asset->textureTable[i].index == index)
				{
					return asset->textureTable[i].image;
				}
			}

			return nullptr;
		}

		GfxImage* find_loaded_image(const GfxImage* handle)
		{
			const auto image = handle ? static_cast<GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, handle->name)) : nullptr;
			return image && image->width ? image : nullptr;
		}

		ordered_json make_texture(const char* name, const char* image, const target::TextureSemantic semantic, const unsigned char sampler_state)
		{
			const std::string_view type_name(name);
			return
			{
				{"image", image},
				{"semantic", semantic},
				{"samplerState", sampler_state},
				{"lastCharacter", type_name.back()},
				{"firstCharacter", type_name.front()},
				{"typeHash", target::shader::hash_name(name)},
			};
		}

		void write_json(const std::string& path, const ordered_json& data)
		{
			filesystem::file file(path);
			file.open("wb");
			file.write(data.dump(4));
			file.close();
		}

		unsigned char get_camera_region(const Material* asset)
		{
			if (asset->surfaceFlags & SURFACE_FLAG_NODRAW)
			{
				return target::CAMERA_REGION_NONE_2;
			}

			switch (asset->cameraRegion)
			{
			case CAMERA_REGION_LIT_OPAQUE:
				return target::CAMERA_REGION_LIT_OPAQUE;
			case CAMERA_REGION_LIT_OPAQUE_SSS:
				return target::CAMERA_REGION_LIT_OPAQUE_SSS;
			case CAMERA_REGION_LIT_DECAL:
				return target::CAMERA_REGION_LIT_DECAL;
			case CAMERA_REGION_LIT_TRANS:
				return target::CAMERA_REGION_LIT_TRANS;
			case CAMERA_REGION_EMISSIVE:
				return target::CAMERA_REGION_EMISSIVE;
			default:
				return target::CAMERA_REGION_NONE_2;
			}
		}

		unsigned char get_state_flags(const native::native_techset& techset)
		{
			const auto& pass = std::ranges::find_if(techset.passes, [](const native::native_pass& entry) { return entry.role >= native::pass_role::lit; })->source->stateBits;
			auto flags = static_cast<unsigned char>(target::STATE_FLAG_USES_DEPTH_BUFFER);
			switch (pass.depthStencilRasterizerBits & GFX_RASTERIZER_CULL_MASK)
			{
			case GFX_RASTERIZER_CULL_NONE:
				break;
			case GFX_RASTERIZER_CULL_FRONT:
				flags |= target::STATE_FLAG_CULL_FRONT;
				break;
			default:
				flags |= target::STATE_FLAG_CULL_BACK;
				break;
			}

			return flags;
		}

		target::MaterialGeometryType get_effect_type(const Material* asset)
		{
			switch (asset->materialType)
			{
			case MTL_TYPE_EFFECT_QUAD:
				return target::MTL_TYPE_EFFECT_QUAD;
			case MTL_TYPE_EFFECT_VERTLIT:
				return target::MTL_TYPE_EFFECT_TRAIL;
			case MTL_TYPE_EFFECT_FLARE:
				return target::MTL_TYPE_EFFECT_FLARE;
			default:
				return target::MTL_TYPE_EFFECT_MESH;
			}
		}

		material_flags get_flags(const Material* asset, const native::native_techset& techset, const unsigned char camera_region)
		{
			const auto state_flags = get_state_flags(techset);
			if (techset.type >= native::geometry::effect_quad)
			{
				const auto sort_key = static_cast<unsigned char>(techset.distortion ? 36 : 35);
				return {0, sort_key, state_flags, static_cast<unsigned char>(get_effect_type(asset)), static_cast<unsigned char>(techset.distortion ? 0 : 1)};
			}

			if (techset.type == native::geometry::quad)
			{
				const auto is_2d = std::ranges::any_of(techset.passes, [](const native::native_pass& pass) { return pass.output_transform.has_value(); });
				return is_2d ? material_flags{0, 41, target::STATE_FLAG_UNK_2D_ONLY, 0, 1} : material_flags{0, asset->sortKey, state_flags, 68, 0};
			}

			const auto is_world = techset.type == native::geometry::world;
			const auto type = static_cast<unsigned char>(is_world ? 68 : techset.variant == native::techset_variant::vertex_lit ? 37 : 23);
			if (techset.sky)
			{
				return {12, 3, state_flags, type, 0};
			}

			const auto casts_shadow = std::ranges::any_of(techset.passes, [](const native::native_pass& pass) { return pass.role == native::pass_role::shadow; });
			if (camera_region == target::CAMERA_REGION_NONE_2 && casts_shadow)
			{
				return {132, 2, static_cast<unsigned char>(state_flags | target::STATE_FLAG_WRITES_DEPTH), type, 2};
			}

			const auto is_lit = std::ranges::any_of(techset.passes, [](const native::native_pass& pass) { return pass.role == native::pass_role::lit; });
			const auto is_decal = camera_region == target::CAMERA_REGION_LIT_DECAL;
			const auto opaque = camera_region <= target::CAMERA_REGION_LIT_OPAQUE_SSS;
			const auto game_flags = (is_lit ? target::MTL_GAMEFLAG_LIT : 0) | (is_world ? target::MTL_GAMEFLAG_WORLD : 0) | (is_decal ? target::MTL_GAMEFLAG_DECAL : 0)
				| (opaque && casts_shadow ? target::MTL_GAMEFLAG_CASTS_SHADOW : 0);
			const auto extra_state = (opaque ? target::STATE_FLAG_WRITES_DEPTH : 0) | (is_decal ? target::STATE_FLAG_DECAL : 0) | target::STATE_FLAG_USES_STENCIL_BUFFER;
			return {static_cast<unsigned char>(game_flags), static_cast<unsigned char>(opaque ? 2 : asset->sortKey), static_cast<unsigned char>(state_flags | extra_state), type, 0};
		}

		const char* get_image_name(const GfxImage* image, const char* code_image)
		{
			if (image && image->name)
			{
				const std::string_view name(image->name);
				const auto loaded = static_cast<GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, image->name));
				const auto missing_placeholder = (!loaded || !loaded->width) && (name.contains("defaultspec") || name.starts_with("shadow&")
					|| name.starts_with("caulk_shadow&") || name.starts_with("white&"));
				if (!missing_placeholder)
				{
					return image->name;
				}
			}

			add_csv_row("image", std::format(",{}", code_image));
			return code_image;
		}

		ordered_json make_constant(const char* name, const std::array<float, 4>& literal)
		{
			return {{"name", name}, {"nameHash", target::shader::hash_name(name)}, {"literal", literal}};
		}

		std::vector<unsigned char> get_buffer_data(const char* data, const unsigned int size)
		{
			return data ? std::vector<unsigned char>(data, data + size) : std::vector<unsigned char>();
		}

		std::vector<unsigned short> get_constant_offsets(const Material* asset, const std::vector<MaterialShaderArgument>& args, const std::vector<const MaterialConstantDef*>& constants)
		{
			std::vector<unsigned short> offsets(constants.size(), 0xFFFF);
			for (auto i = 0u; i < constants.size(); i++)
			{
				const auto arg = std::ranges::find_if(args, [&](const MaterialShaderArgument& entry)
				{
					return entry.type == MTL_ARG_MATERIAL_CONST && entry.index == constants[i]->index;
				});

				const auto finite = std::ranges::all_of(constants[i]->literal, [](const float value) { return std::isfinite(value); }); // packed integers stay in the buffer
				if (arg != args.end() && finite)
				{
					offsets[i] = static_cast<unsigned short>(arg->dest * 16);
				}
			}

			return offsets;
		}

		void dump_constant_buffers(const Material* asset, const std::string& name, const native::native_techset& techset, const std::vector<const MaterialConstantDef*>& constants)
		{
			std::vector<constant_buffer_data> buffers(techset.passes.size());
			std::vector<target::MaterialConstantBufferDef> definitions;
			std::vector<unsigned char> indexes(techset.passes.size(), 0xFF);
			for (auto i = 0u; i < techset.passes.size(); i++)
			{
				const auto& pass = techset.passes[i];
				const auto index = asset->constantBufferIndex ? asset->constantBufferIndex[pass.table_index] : 0xFF;
				if (index >= asset->constantBufferCount)
				{
					continue;
				}

				const auto& source = asset->constantBufferTable[index];
				auto& data = buffers[i];
				data.vertex = get_buffer_data(source.vsData, source.vsDataSize);
				data.pixel = pass.pixel ? get_buffer_data(source.psData, source.psDataSize) : std::vector<unsigned char>();
				if (data.vertex.empty() && data.pixel.empty())
				{
					continue;
				}

				indexes[i] = static_cast<unsigned char>(definitions.size());
				auto& buffer = definitions.emplace_back();
				if (!data.vertex.empty())
				{
					data.vertex_offsets = get_constant_offsets(asset, pass.vertex->source_args, constants);
					buffer.vsDataSize = static_cast<unsigned int>(data.vertex.size());
					buffer.vsData = data.vertex.data();
					buffer.vsOffsetDataSize = static_cast<unsigned int>(data.vertex_offsets.size());
					buffer.vsOffsetData = data.vertex_offsets.data();
				}

				if (!data.pixel.empty())
				{
					data.pixel_offsets = get_constant_offsets(asset, pass.pixel->source_args, constants);
					buffer.psDataSize = static_cast<unsigned int>(data.pixel.size());
					buffer.psData = data.pixel.data();
					buffer.psOffsetDataSize = static_cast<unsigned int>(data.pixel_offsets.size());
					buffer.psOffsetData = data.pixel_offsets.data();
				}
			}

			std::array<unsigned char, target::TECHNIQUE_COUNT> table;
			table.fill(0xFF);
			for (const auto& [slot, pass] : techset.slots)
			{
				table[slot] = indexes[pass];
			}

			target::techset::dump_constant_buffer_indexes(techset.name, name.data(), table.data());
			target::techset::dump_constant_buffer_def_array(techset.name, name.data(), static_cast<unsigned char>(definitions.size()), definitions.data());
		}

		void dump_states(const native::native_techset& techset, const std::string& name, const unsigned char state_flags)
		{
			std::array<unsigned char, target::TECHNIQUE_COUNT> entries;
			entries.fill(0xFF);
			for (const auto& [slot, pass] : techset.slots)
			{
				entries[slot] = static_cast<unsigned char>(pass);
			}

			target::techset::dump_statebits(techset.name, name.data(), entries.data());

			auto state_map = ordered_json::array();
			for (const auto& pass : techset.passes)
			{
				const auto state = native::make_state(pass, techset.type >= native::geometry::effect_quad);
				state_map.push_back(
				{
					{"loadBits", state.load_bits},
					{"depthStencilStateBits", state.depth_stencil_bits},
					{"blendStateBits", state.blend_bits},
					{"rasterizerState", state.rasterizer_state},
				});
			}

			write_json(std::format("techsets\\state\\{}\\{}.statebitsmap", techset.name, name), state_map);
			write_json(std::format("techsets\\state\\{}\\{}.stateinfo", techset.name, name), {{"stateFlags", state_flags}});
		}

		void dump_material(const Material* asset, const std::string& name, const native::native_techset& techset)
		{
			std::vector<const MaterialConstantDef*> constants;
			for (auto i = 0; i < asset->constantCount; i++)
			{
				constants.emplace_back(&asset->constantTable[i]);
			}

			const auto hash_constant = [](const MaterialConstantDef* constant)
			{
				return target::shader::hash_name(native::get_constant_name(constant->index).data());
			};

			std::ranges::sort(constants, {}, hash_constant);
			auto constant_table = ordered_json::array();
			for (const auto* constant : constants)
			{
				constant_table.push_back(make_constant(native::get_constant_name(constant->index).data(),
					{constant->literal[0], constant->literal[1], constant->literal[2], constant->literal[3]}));
			}

			std::vector<ordered_json> textures;
			for (const auto& texture : techset.textures)
			{
				const auto* source = find_texture(asset, static_cast<unsigned char>(texture.index));
				if (!source)
				{
					ZONETOOL_WARNING("Material \"%s\" has no texture %u", asset->name, texture.index);
					continue;
				}

				if (const auto image = find_loaded_image(source))
				{
					gfximage::dump(image);
				}

				textures.emplace_back(make_texture(texture.name.data(), get_image_name(source, "$white"), texture.index == 0 ? target::TS_COLOR_MAP : target::TS_FUNCTION,
					iw7_iw8_shader::to_iw7_sampler(texture.sampler)));
			}

			std::ranges::sort(textures, {}, [](const ordered_json& texture) { return texture["typeHash"].get<std::uint32_t>(); });

			const auto region = get_camera_region(asset);
			const auto flags = get_flags(asset, techset, region);
			ordered_json data;
			data["techniqueSet->name"] = techset.name;
			data["gameFlags"] = flags.game_flags;
			data["unkFlags"] = 0;
			data["sortKey"] = flags.sort_key;
			data["renderFlags"] = flags.render_flags;
			data["textureAtlasRowCount"] = std::max<std::uint32_t>(asset->textureAtlasRowCount, 1);
			data["textureAtlasColumnCount"] = std::max<std::uint32_t>(asset->textureAtlasColumnCount, 1);
			data["textureAtlasFrameBlend"] = techset.frame_blend && asset->textureAtlasRowCount * asset->textureAtlasColumnCount > 1 ? 1 : 0;
			data["textureAtlasAsArray"] = 0;
			data["surfaceTypeBits"] = convert_surface_type_bits(asset->surfaceFlags);
			data["stateFlags"] = flags.state_flags;
			data["cameraRegion"] = region;
			data["materialType"] = flags.material_type;
			data["assetFlags"] = 0;
			data["constantTable"] = constant_table;
			data["textureTable"] = textures;
			write_json(std::format("materials\\{}.json", name), data);
			dump_states(techset, name, flags.state_flags);
			dump_constant_buffers(asset, name, techset, constants);
			if (mark_dumped(ASSET_TYPE_TECHNIQUE_SET, techset.name))
			{
				add_csv_row("techset", techset.name);
			}
		}

		const native::vertex_layout* find_world_layout(const Material* asset)
		{
			const auto* techset = native::convert(asset);
			if (!techset || techset->type != native::geometry::world)
			{
				return nullptr;
			}

			const auto pass = std::ranges::find(techset->passes, native::pass_role::lit, &native::native_pass::role);
			return pass != techset->passes.end() ? &pass->layout : nullptr;
		}
	}

	bool uses_lightmap(const Material* asset)
	{
		return !(asset->contents & PHYSICS_CONTENTS_SKY) && !(asset->surfaceFlags & SURFACE_FLAG_NODRAW) && find_world_layout(asset);
	}

	vertex_layers get_vertex_layers(const Material* asset)
	{
		const auto* layout = find_world_layout(asset);
		return layout ? vertex_layers{layout->layer_count, layout->transform_mask} : vertex_layers{};
	}

	std::string get_vertex_lit_name(const std::string& name)
	{
		return name + "_pw";
	}

	bool dump(Material* asset, const bool vertex_lit)
	{
		const auto* techset = native::convert(asset, nullptr, vertex_lit ? native::techset_variant::vertex_lit : native::techset_variant::standard);
		if (!techset)
		{
			return false;
		}

		const auto name = vertex_lit ? get_vertex_lit_name(asset->name) : std::string(asset->name);
		if (mark_dumped(ASSET_TYPE_MATERIAL, name))
		{
			dump_material(asset, name, *techset);
			add_csv_row("material", name);
		}

		return true;
	}

	bool dump_decal_volume(const Material* asset)
	{
		const auto* techset = native::convert(asset, nullptr, native::techset_variant::decal_volume);
		if (!techset)
		{
			return false;
		}

		dump_material(asset, asset->name, *techset);
		add_csv_row("material", asset->name);
		return true;
	}

	std::string dump_effect(Material* asset, const Particle_MaterialData& emitter)
	{
		const auto* techset = native::convert(asset, &emitter);
		if (!techset)
		{
			return {};
		}

		const auto name = asset->name + native::get_emitter_suffix(&emitter);
		if (mark_dumped(ASSET_TYPE_MATERIAL, name))
		{
			dump_material(asset, name, *techset);
			add_csv_row("material", name);
		}

		return name;
	}

	bool is_lit_effect(const Material* asset, const Particle_MaterialData& emitter)
	{
		const auto* techset = native::convert(asset, &emitter);
		return techset && techset->effect_lit;
	}

	bool is_directional_effect(const Material* asset, const Particle_MaterialData& emitter)
	{
		const auto* techset = native::convert(asset, &emitter);
		return techset && techset->effect_directional;
	}

	bool is_unlit_effect(const Material* asset, const Particle_MaterialData& emitter)
	{
		const auto* techset = native::convert(asset, &emitter);
		return techset && techset->effect_unlit;
	}
}
