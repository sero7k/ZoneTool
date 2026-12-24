#include <std_include.hpp>
#include "material.hpp"
#include "shader_constants.hpp"

namespace zonetool::t8::converter::t9::material
{
	namespace
	{
		namespace target = zonetool::t9;

		constexpr auto pixel_stage = 2u;
		constexpr auto constants_technique = 3u; // the T9 G-buffer technique, where the t9_t7 converter looks for the constants
		constexpr auto raster_technique = 5u;

		reflection_writer write_reflection;

		const MaterialDrawMethod* find_method(const MaterialTechniqueSet* techset, const std::size_t index)
		{
			const auto* technique = techset && index < std::size(techset->techniques) ? techset->techniques[index] : nullptr;
			return technique && technique->drawMethods[0].shaderSet ? &technique->drawMethods[0] : nullptr;
		}

		std::optional<std::size_t> find_color_technique(const MaterialTechniqueSet* techset)
		{
			for (const auto index : {3u, 6u, 7u, 4u, 2u, 0u})
			{
				const auto* method = find_method(techset, index);
				if (method && method->shaderSet->programs[1] && method->shaderSet->programs[1]->bytecode)
				{
					return index;
				}
			}

			return {};
		}

		std::span<const std::uint8_t> get_constants(const Material* asset, const std::size_t technique)
		{
			const auto& physical = asset->physicalData;
			const auto* set = technique < std::size(physical.entrySets) ? physical.entrySets[technique] : nullptr;
			const auto* entry = set ? set->entries[pixel_stage] : nullptr;
			if (!entry || !physical.data || static_cast<std::uint64_t>(entry->offset) + entry->size > physical.dataSize)
			{
				return {};
			}

			return {physical.data + entry->offset, entry->size};
		}

		target::MaterialTechnique* make_technique(const MaterialShaderSet* source, const std::uint8_t* key, converted_assets& assets)
		{
			auto& allocator = assets.allocator;
			auto* technique = allocator.allocate<target::MaterialTechnique>();
			auto* shaders = technique->passes[0].shaderSet = allocator.allocate<target::MaterialShaderSet>();
			shaders->layout = allocator.allocate<target::MaterialShaderSetLayout>();
			if (source->layout)
			{
				static_assert(sizeof(target::MaterialShaderSetLayout) <= sizeof(MaterialShaderSetLayout));
				std::memcpy(shaders->layout, source->layout, sizeof(*shaders->layout));
			}

			if (key)
			{
				shaders->programs[1] = allocator.allocate<target::MaterialShaderProgram>();
				shaders->programs[1]->bytecode = const_cast<std::uint8_t*>(key);
			}

			return technique;
		}

		void convert_constants(const Material* asset, const std::size_t technique, const shader_constants::layout& layout, const std::uint8_t* key, target::Material* converted,
			converted_assets& assets)
		{
			const auto constants = get_constants(asset, technique);
			std::vector<float> values;
			dxil::cbuffer buffer{"$Globals", 0, {}};
			const auto add_field = [&](const std::string& name, const std::vector<float>& field)
			{
				buffer.fields.push_back({name, "float", static_cast<std::uint32_t>(values.size() * sizeof(float)), static_cast<std::uint32_t>(field.size() * sizeof(float)), 0});
				values.insert(values.end(), field.begin(), field.end());
			};

			for (const auto& [name, offsets] : layout.fields)
			{
				std::vector<float> field;
				for (const auto offset : offsets)
				{
					if (offset + sizeof(float) <= constants.size())
					{
						std::memcpy(&field.emplace_back(), constants.data() + offset, sizeof(float));
					}
				}

				if (field.size() == offsets.size())
				{
					add_field(name, field);
				}
			}

			if (layout.has_color_specular)
			{
				add_field("useColorSpec", {std::bit_cast<float>(1u)});
			}

			buffer.size = static_cast<std::uint32_t>(values.size() * sizeof(float));
			auto& physical = converted->physicalData;
			physical.dataSize = buffer.size;
			physical.data = assets.allocator.allocate_array<std::uint8_t>(std::max<std::size_t>(buffer.size, 1));
			std::memcpy(physical.data, values.data(), buffer.size);
			auto* set = physical.entrySets[constants_technique] = assets.allocator.allocate<target::MaterialDataEntries>();
			set->entries[pixel_stage] = assets.allocator.allocate<target::MaterialDataEntry>();
			set->entries[pixel_stage]->size = buffer.size;

			reflection result{{buffer}, {}, layout.color_mask};
			for (auto i = 0u; i < asset->textureCount; i++)
			{
				const auto slot = asset->textureTable[i].nameHash;
				result.texture_names.emplace_back(slot == target::TEXTURE_SLOT_COLOR_MAP ? "colorMap" : slot == target::TEXTURE_SLOT_NORMAL_MAP ? "normalMap" : "map");
			}

			if (write_reflection)
			{
				write_reflection(key, result);
			}
		}
	}

	void set_reflection_writer(reflection_writer writer)
	{
		write_reflection = std::move(writer);
	}

	target::Material* convert(const Material* source, converted_assets& assets)
	{
		const auto* asset = resolve(ASSET_TYPE_MATERIAL, source);
		if (!asset)
		{
			return nullptr;
		}

		const auto [converted, is_new] = assets.add<target::Material>(asset);
		if (!is_new)
		{
			return converted;
		}

		static_assert(offsetof(target::Material, techniqueSet) - sizeof(target::XHash) == offsetof(Material, techniqueSet) - sizeof(XHash)); // draw order, atlas, surface type, contents
		std::memcpy(reinterpret_cast<char*>(converted) + sizeof(target::XHash), reinterpret_cast<const char*>(asset) + sizeof(XHash), offsetof(Material, techniqueSet) - sizeof(XHash));
		converted->name = convert_name(asset->name);
		converted->drawList = static_cast<target::MaterialDrawList>(asset->drawList);
		converted->textureCount = asset->textureCount;
		converted->textureTable = assets.allocator.allocate_array<target::MaterialTextureDef>(asset->textureCount);
		for (auto i = 0u; i < asset->textureCount; i++)
		{
			const auto& texture = asset->textureTable[i];
			converted->textureTable[i].image = image::convert(texture.image, assets);
			converted->textureTable[i].slot = static_cast<target::MaterialTextureSlot>(texture.nameHash);
			std::copy_n(texture.uvScale, 2, converted->textureTable[i].uvScale);
		}

		const auto* techset = resolve(ASSET_TYPE_TECHSET, asset->techniqueSet);
		const auto technique = find_color_technique(techset);
		if (!technique)
		{
			if (asset->techniqueSet)
			{
				ZONETOOL_WARNING("Material \"%s\": the techset \"%s\" is not loaded, its constants are unknown", xhash_name(asset->name).data(), xhash_name(asset->techniqueSet->name).data());
			}

			return converted;
		}

		static std::unordered_map<const MaterialTechniqueSet*, shader_constants::layout> layouts;
		const auto [layout, is_new_layout] = layouts.try_emplace(techset);
		if (is_new_layout)
		{
			layout->second = shader_constants::read(techset->techniques[*technique]->drawMethods[0]);
		}

		const auto* key = assets.allocator.allocate<std::uint8_t>(); // names the reflection of this material
		auto* converted_set = converted->techniqueSet = assets.allocator.allocate<target::MaterialTechniqueSet>();
		converted_set->name = convert_name(techset->name);
		converted_set->flags = techset->flags;
		converted_set->techniques[constants_technique] = make_technique(find_method(techset, *technique)->shaderSet, key, assets);
		const auto* depth = find_method(techset, raster_technique);
		converted_set->techniques[raster_technique] = make_technique((depth ? depth : find_method(techset, *technique))->shaderSet, nullptr, assets);
		convert_constants(asset, *technique, layout->second, key, converted, assets);
		return converted;
	}
}
