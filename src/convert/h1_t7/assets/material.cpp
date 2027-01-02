#include <std_include.hpp>
#include "image.hpp"
#include "layer_data.hpp"
#include "material.hpp"
#include "sprite.hpp"
#include "surface_flags.hpp"
#include "techset.hpp"
#include "shader/gbuffer_program.hpp"

namespace zonetool::h1::converter::t7::material
{
	namespace
	{
		namespace target = zonetool::t7;
		using techset::mesh_kind;

		constexpr auto sampler_clamp_u = 0x20u; // two bits for u, two for v (sub_141C5D4C0)
		constexpr auto sampler_clamp_v = 0x80u;

		const Material* resolve(const Material* asset)
		{
			const auto* loaded = asset && !asset->techniqueSet ? static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, asset->name)) : nullptr;
			return loaded ? loaded : asset;
		}

		const char* get_default_image(const Material* asset, const std::uint32_t name_hash)
		{
			static const auto color_map = image::hash_name("colormap"); // MWR hashes lower case
			const auto is_normal = std::ranges::any_of(std::span(asset->textureTable, asset->textureCount), [name_hash](const MaterialTextureDef& texture)
			{
				return texture.nameHash == name_hash && texture.semantic == TS_NORMAL_MAP;
			});
			return is_normal ? ",$identitynormalmap" : name_hash == color_map ? ",$white" : ",$black";
		}

		std::string get_image(const MaterialTextureDef& texture)
		{
			const std::string name = texture.u.image && texture.u.image->name ? texture.u.image->name : "";
			if (name.starts_with('$') && name.find('~') == std::string::npos)
			{
				return name == "$identitynormalmap" || name == "$white" || name == "$black" ? "," + name : std::string();
			}

			return image::dump(texture.u.image);
		}

		target::MaterialTextureDef make_texture(const std::string& image, const std::uint32_t name_hash, const target::Material* shell, utils::memory::allocator& allocator)
		{
			auto texture = shell->textureTable[0];
			for (const auto& other : std::span(shell->textureTable, shell->textureCount))
			{
				if (other.nameHash == name_hash)
				{
					texture = other;
				}
			}

			texture.nameHash = name_hash;
			texture.image = allocator.allocate<target::GfxImage>();
			texture.image->name = allocator.duplicate_string(image);
			return texture;
		}

		void convert_textures(const Material* asset, const techset::converted_techset& techset, target::Material* converted, utils::memory::allocator& allocator)
		{
			const auto* shell = techset.shell.material;
			std::map<std::uint32_t, target::MaterialTextureDef> textures;
			std::map<std::uint32_t, target::MaterialSamplerDef> samplers;
			for (const auto& sampler : std::span(shell->samplerTable, shell->samplerCount))
			{
				samplers.emplace(sampler.nameHash, sampler);
			}

			for (const auto& texture : std::span(asset->textureTable, asset->textureCount))
			{
				const auto is_table = texture.nameHash == techset::fresnel_table_hash;
				const auto clamp = (is_table || texture.samplerState & SAMPLER_CLAMP_U ? sampler_clamp_u : 0u) | (is_table || texture.samplerState & SAMPLER_CLAMP_V ? sampler_clamp_v : 0u);
				const auto filter = texture.samplerState & (SAMPLER_FILTER_MASK | SAMPLER_MIPMAP_MASK); // the same bits in both games
				samplers[texture.nameHash] = {texture.nameHash, static_cast<target::GfxSamplerState>(filter | clamp)};
				if (!techset.textures.contains(texture.nameHash))
				{
					continue;
				}

				const auto image = get_image(texture);
				if (image.empty())
				{
					ZONETOOL_WARNING("material \"%s\": slot %08X gets a default image", asset->name, texture.nameHash);
				}

				textures.emplace(texture.nameHash, make_texture(image.empty() ? get_default_image(asset, texture.nameHash) : image, texture.nameHash, shell, allocator));
			}

			for (const auto name_hash : techset.textures)
			{
				if (!textures.contains(name_hash))
				{
					ZONETOOL_WARNING("material \"%s\" has no image for slot %08X", asset->name, name_hash);
					textures.emplace(name_hash, make_texture(get_default_image(asset, name_hash), name_hash, shell, allocator));
				}
			}

			if (techset.layers)
			{
				const auto name_hash = image::hash_name(layer_data::picture_slot);
				textures.emplace(name_hash, make_texture(layer_data::get_image_name(), name_hash, shell, allocator));
			}

			converted->textureCount = static_cast<target::byte>(textures.size());
			converted->textureTable = allocator.allocate_array<target::MaterialTextureDef>(textures.size());
			std::ranges::copy(textures | std::views::values, converted->textureTable);
			converted->samplerCount = static_cast<target::byte>(samplers.size());
			converted->samplerTable = allocator.allocate_array<target::MaterialSamplerDef>(samplers.size());
			std::ranges::copy(samplers | std::views::values, converted->samplerTable);
		}

		std::array<float, 4> get_leaf_shares(const Material* asset) // MWR bends the light by the normal and raises it to a power, BO3 has the cosine on each side
		{
			static const auto parameters = image::hash_name("ssstransmittanceparams");
			constexpr auto sun = 3.3f; // against the light around
			constexpr auto eye_steps = 16;
			constexpr auto steps = 32;
			const auto constants = std::span(asset->constantTable, asset->constantTable ? asset->constantCount : 0);
			const auto found = std::ranges::find(constants, parameters, &MaterialConstantDef::nameHash);
			if (found == constants.end())
			{
				ZONETOOL_WARNING("leaf \"%s\" has no sssTransmittanceParams, its light stays on one side", asset->name);
				return {1.0f, 0.0f, 0.0f, 0.0f};
			}

			const auto bend = found->literal[1], power = found->literal[2];
			const auto scatter = [power](const float cosine) { return std::pow(std::clamp((1.0f + cosine) * 0.5f, 0.0f, 1.0f), power); };
			std::array<double, 2> light{}, square{};
			for (auto eye = 0; eye < eye_steps; eye++)
			{
				const auto eye_z = (static_cast<float>(eye) + 0.5f) / eye_steps, eye_x = std::sqrt(1.0f - eye_z * eye_z);
				for (auto side = 0; side < 2; side++)
				{
					light[side] += scatter(eye_z) / eye_steps;
				}

				for (auto i = 0; i < steps * steps; i++)
				{
					const auto z = (static_cast<float>(i / steps) + 0.5f) / steps * 2.0f - 1.0f;
					const auto x = std::sqrt(1.0f - z * z) * std::cos((static_cast<float>(i % steps) + 0.5f) / steps * 2.0f * std::numbers::pi_v<float>);
					const auto length = std::sqrt(std::max(1.0f - 2.0f * bend * z + bend * bend, 1e-8f));
					const auto side = z > 0.0f ? 0 : 1;
					const auto weight = sun * sun / (eye_steps * steps * steps);
					light[side] += weight * scatter(-(x * eye_x + (z - bend) * eye_z) / length) * std::abs(z);
					square[side] += weight * z * z;
				}
			}

			const auto front = square[0] + 1.0, back = square[1] + 1.0; // the light around reaches both
			const auto scale = 1.0 / (front * back - 1.0);
			return {static_cast<float>((light[0] * back - light[1]) * scale), static_cast<float>((light[1] * front - light[0]) * scale), 0.0f, 0.0f};
		}

		void convert_constants(const Material* asset, const techset::converted_techset& techset, target::Material* converted, utils::memory::allocator& allocator)
		{
			for (auto i = 0u; i < std::size(converted->constantBufferInfo.constantBuffers); i++)
			{
				if (!techset.shell.techset->techniques[i] || (techset.is_glass ? i != 6 && i != 7 : i > 4))
				{
					converted->constantBufferInfo.constantBuffers[i] = {};
				}
			}

			const auto index = asset->constantBufferIndex[techset.technique];
			const auto* source = index < asset->constantBufferCount ? &asset->constantBufferTable[index] : nullptr;
			const auto source_size = techset.constant_rows * sizeof(vec4_t);
			if (source_size && (!source || !source->psData || source->psDataSize < source_size))
			{
				throw std::runtime_error(std::format("{} bytes of constants are missing", source_size));
			}

			const auto size = techset.lets_light_through ? (shader::leaf_row + 1) * sizeof(vec4_t) : source_size;
			const auto leaf_shares = techset.lets_light_through ? get_leaf_shares(asset) : std::array<float, 4>{};

			for (const auto technique : techset.is_glass ? std::array{6u, 7u} : std::array{3u, 4u})
			{
				for (auto& slot : converted->constantBufferInfo.constantBuffers[technique].psStatic)
				{
					if (!size)
					{
						slot = nullptr;
						continue;
					}

					slot = allocator.allocate<target::MaterialStaticConstantBuffer>();
					slot->name = converted->info.name;
					slot->data.loadDef.initData = allocator.allocate_array<target::byte>(size);
					slot->data.loadDef.initDataSize = static_cast<target::uint>(size);
					std::memcpy(slot->data.loadDef.initData, source->psData, source_size);
					if (techset.lets_light_through)
					{
						std::memcpy(slot->data.loadDef.initData + shader::leaf_row * sizeof(vec4_t), leaf_shares.data(), sizeof(leaf_shares));
					}
				}
			}
		}

		void convert(const Material* asset, const techset::converted_techset& techset, const std::string& name)
		{
			utils::memory::allocator allocator;
			auto* converted = allocator.allocate<target::Material>();
			*converted = *techset.shell.material;
			converted->info.name = allocator.duplicate_string(name);
			converted->info.layerSortDecal = get_decal_sort(asset);
			converted->enemyMaterial = nullptr;
			converted->techniqueSet = allocator.allocate<target::MaterialTechniqueSet>();
			converted->techniqueSet->name = allocator.duplicate_string(techset.name);
			convert_textures(asset, techset, converted, allocator);
			convert_constants(asset, techset, converted, allocator);
			techset::dump(techset);
			write_asset(target::ASSET_TYPE_MATERIAL, converted, name);
		}

		std::string get_name(const Material* asset, const mesh_kind kind)
		{
			const auto prefix = techset::get_prefix(kind);
			std::string name = asset->name;
			if (name.starts_with(prefix))
			{
				return name;
			}

			std::ranges::replace(name, '/', '_'); // m/, ml/ and mv/ hold other materials of the same name
			std::ranges::replace(name, '*', '_');
			return std::string(prefix) + name;
		}

		bool is_world(const Material* asset)
		{
			return std::string_view(asset->name).starts_with("wc/") || asset->name[0] == '*'; // layered
		}

		std::string dump(const Material* asset, const mesh_kind kind)
		{
			asset = resolve(asset);
			const auto name = get_name(asset, kind);
			if (!mark_written(target::ASSET_TYPE_MATERIAL, name))
			{
				return name;
			}

			const auto* techset = techset::find(asset, kind);
			if (!techset)
			{
				ZONETOOL_ERROR("material \"%s\": its shader is not converted", asset->name);
				return name;
			}

			try
			{
				convert(asset, *techset, name);
			}
			catch (const std::exception& e)
			{
				ZONETOOL_ERROR("material \"%s\" is not converted: %s", asset->name, e.what());
			}

			return name;
		}
	}

	float get_mean_albedo(const Material* asset)
	{
		static const auto color_map = image::hash_name("colormap");
		static std::unordered_map<std::string, float> albedos;
		const auto* source = resolve(asset);
		const std::span textures(source->textureTable, source->textureCount);
		const auto texture = std::ranges::find(textures, color_map, &MaterialTextureDef::nameHash);
		const auto* listed = texture != textures.end() ? texture->u.image : nullptr;
		if (!listed || !listed->name)
		{
			return 0.0f;
		}

		const std::string name = listed->name + (listed->name[0] == ',' ? 1 : 0);
		const auto [entry, added] = albedos.try_emplace(name, 0.0f);
		if (added)
		{
			const auto* loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, name));
			const auto mean = image::get_mean_light(loaded ? loaded : listed);
			if (!mean)
			{
				ZONETOOL_WARNING("material \"%s\": the color of \"%s\" is not known", source->name, name.data());
			}

			entry->second = mean.value_or(0.0f);
		}

		return entry->second;
	}

	world_list get_world_list(const Material* asset)
	{
		asset = resolve(asset);
		static std::set<std::string> reported;
		const auto report = [&](const char* reason)
		{
			if (reported.emplace(asset->name).second)
			{
				ZONETOOL_WARNING("material \"%s\" is not drawn: %s", asset->name, reason);
			}

			return world_list::hidden;
		};

		if (asset->info.sortKey == MTL_SORTKEY_SKY)
		{
			return report("the sky box of BO3 takes its place");
		}

		const auto lies_on_ground = techset::lies_on_ground(asset);
		const auto is_decal = asset->cameraRegion == CAMERA_REGION_LIT_DECAL || lies_on_ground;
		const auto is_glass = techset::is_glass(asset);
		if (!asset->techniqueSet || (!asset->techniqueSet->techniques[TECHNIQUE_LIT] && (!is_decal || !asset->techniqueSet->techniques[TECHNIQUE_UNLIT])))
		{
			return report("no lit technique"); // TODO: unlit, sky, effect and shadow only surfaces
		}

		if (is_glass)
		{
			return techset::find(asset, is_world(asset) ? mesh_kind::world : mesh_kind::model) ? world_list::trans : report("its glass shader is not converted");
		}

		switch (asset->cameraRegion)
		{
		case CAMERA_REGION_LIT_OPAQUE:
			return techset::find(asset, is_world(asset) ? mesh_kind::world : mesh_kind::model) ? world_list::opaque : report("its shader is not converted");
		case CAMERA_REGION_LIT_DECAL:
			return techset::find(asset, is_world(asset) ? mesh_kind::world : mesh_kind::model) ? world_list::decal : report("its decal shader is not converted");
		case CAMERA_REGION_LIT_TRANS:
			return techset::find(asset, is_world(asset) ? mesh_kind::world : mesh_kind::model) ? world_list::decal : report("its shader is not converted"); // lies on the ground
		default:
			return report(std::format("its draw list {} is not converted yet, techset {}", static_cast<std::uint32_t>(asset->cameraRegion), asset->techniqueSet->name).data()); // TODO
		}
	}

	bool has_constant_vertex_alpha(const Material* asset)
	{
		return techset::has_constant_vertex_alpha(resolve(asset));
	}

	std::uint8_t get_decal_sort(const Material* asset)
	{
		return asset->cameraRegion == CAMERA_REGION_LIT_DECAL || techset::lies_on_ground(asset) ? asset->info.sortKey : 0;
	}

	std::string dump(const Material* asset)
	{
		return dump(asset, mesh_kind::model);
	}

	std::string dump_skinned(const Material* asset)
	{
		return dump(asset, mesh_kind::skinned);
	}

	std::string dump_world(const Material* asset)
	{
		return dump(asset, mesh_kind::world);
	}

	std::string dump_effect(const Material* asset, const effect_shape shape, const effect_light& light)
	{
		asset = resolve(asset);
		try
		{
			return sprite::dump(asset, shape, light);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("effect material \"%s\" is not converted: %s", asset->name, e.what());
			return {};
		}
	}

	void dump_compass(const std::string& name, const std::string&, const std::string&) // TODO
	{
		ZONETOOL_WARNING("compass material \"%s\" is not written yet", name.data());
	}
}
