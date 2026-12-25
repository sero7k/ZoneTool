#include <std_include.hpp>
#include "material.hpp"
#include "techset_catalog.hpp"
#include "techset_features.hpp"

namespace zonetool::t10::converter::sat::material
{
	namespace
	{
		std::optional<unsigned char> convert_texture_slot(const unsigned int slot)
		{
			if (slot >= 0x52)
			{
				return static_cast<unsigned char>(0x47 + (slot - 0x52) / 0x0E * 0x10 + (slot - 0x52) % 0x0E);
			}

			if (slot >= 0x3F && slot <= 0x4E)
			{
				return static_cast<unsigned char>(slot - 0x0B);
			}

			if (slot > 0x33)
			{
				return {};
			}

			return static_cast<unsigned char>(slot >= 0x17 ? slot + 1 : slot);
		}

		std::optional<unsigned char> convert_constant_slot(const unsigned int slot)
		{
			if (slot >= 0x67)
			{
				return static_cast<unsigned char>(0x5A + (slot - 0x67) / 0x0A * 0x0B + (slot - 0x67) % 0x0A);
			}

			if (slot >= 0x5A && slot <= 0x63)
			{
				return static_cast<unsigned char>(slot - 0x14);
			}

			if (slot >= 0x3E && slot <= 0x42)
			{
				return static_cast<unsigned char>(slot + 3);
			}

			if (slot >= 0x2D && slot <= 0x3D)
			{
				return static_cast<unsigned char>(slot + 1);
			}

			return slot <= 0x25 ? std::optional(static_cast<unsigned char>(slot)) : std::nullopt;
		}

		material_constant convert_global_flags(const material_constant& source)
		{
			const auto bits = source[1] | static_cast<std::uint64_t>(source[2]) << 32;
			const auto moved = bits >> 1 & 0x1FFFFFC00000;
			const auto result = (bits & 0x3FFFFF) | moved | (bits & ~0x3FFFFFFFFFFFull);
			return {source[0], static_cast<unsigned int>(result), static_cast<unsigned int>(result >> 32), source[3]};
		}

		material_constant convert_layer_flags(const material_constant& source, const unsigned int layer, const bool world_blend)
		{
			const auto bits = source[0] | static_cast<std::uint64_t>(source[1]) << 32;
			auto result = (bits & 0xF) | (bits & ~0xFull) << 3;
			if (source[1] & 0x400)
			{
				result |= layer && !world_blend ? 0x700000000000040 : 0x40;
			}

			return {static_cast<unsigned int>(result), static_cast<unsigned int>(result >> 32), source[2], source[3]};
		}

		material_constant convert_constant(const unsigned int slot, const material_constant& source, const bool world_blend)
		{
			if (slot == 0x08)
			{
				return convert_global_flags(source);
			}

			if (slot == 0x41)
			{
				return {source[0], source[1], std::bit_cast<unsigned int>(1.0f), std::bit_cast<unsigned int>(1.0f)};
			}

			return slot >= 0x67 && !((slot - 0x67) % 0x0A) ? convert_layer_flags(source, (slot - 0x67) / 0x0A, world_blend) : source;
		}

		void add_new_values(const Material& source, material_slots& values, utils::memory::allocator& allocator)
		{
			const auto one = std::bit_cast<unsigned int>(1.0f);
			const auto minus_one = std::bit_cast<unsigned int>(-1.0f);

			for (auto layer = 0u; layer < source.bufferLayout.layerCount && values.constants.contains(static_cast<unsigned char>(0x5A + layer * 0x0B)); layer++)
			{
				values.textures[static_cast<unsigned char>(0x55 + layer * 0x10)] = name_reference<GfxImage>(xhash("$white").value, allocator);
				values.constants[static_cast<unsigned char>(0x64 + layer * 0x0B)] = {};
			}

			if (values.constants.contains(0x5A) && source.unknown10 & (MATERIAL_UNKNOWN10_LIT | MATERIAL_UNKNOWN10_MODEL))
			{
				values.constants[0x59] = {minus_one, minus_one, 0, 0};
			}

			const auto has_unknown3d = values.constants.contains(0x3D);
			if (has_unknown3d)
			{
				values.constants[0x3F] = {0, 0, 0, 8};
				values.constants[0x40] = {};
			}

			if (has_unknown3d || values.textures.contains(0x12))
			{
				for (unsigned char slot = 0x52; slot <= 0x57; slot++)
				{
					values.constants[slot] = has_unknown3d ? material_constant{} : material_constant{one, 0, one, 0};
				}
			}
		}

		material_slots read_slots(const Material& source)
		{
			material_slots values;
			for (auto i = 0u; i < source.unknown30Count; i++)
			{
				values.textures[source.unknown30[i] & 0xFF] = source.textureTable[source.unknown30[i] >> 8];
			}

			for (auto i = 0u; i < source.unknown40Count; i++)
			{
				copy_field(values.constants[source.unknown40[i] & 0xFF], source.constantTable[source.unknown40[i] >> 8]);
			}

			return values;
		}

		void log_removed_slots(const Material& asset)
		{
			const auto values = read_slots(asset);
			std::string removed;
			for (const auto& [slot, image] : values.textures)
			{
				if (!convert_texture_slot(slot))
				{
					removed += std::format(" t{:02X}", slot);
				}
			}

			for (const auto& [slot, value] : values.constants)
			{
				if (!convert_constant_slot(slot))
				{
					removed += std::format(" c{:02X}", slot);
				}
			}

			if (!removed.empty())
			{
				ZONETOOL_WARNING("material \"%s\": SAT has no slots for%s", xhash_name(asset.name).data(), removed.data());
			}
		}

		material_slots convert_slots(const Material& source, const material_slots& source_values, const techset_features& features,
			utils::memory::allocator& allocator)
		{
			material_slots values;
			for (const auto& [slot, image] : source_values.textures)
			{
				if (const auto converted = convert_texture_slot(slot))
				{
					values.textures[*converted] = image;
				}
			}

			const auto world_blend = source.unknown10 & MATERIAL_UNKNOWN10_WORLD && source.unknown10 & MATERIAL_UNKNOWN10_VERTEX_BLEND;
			for (const auto& [slot, value] : source_values.constants)
			{
				if (const auto converted = convert_constant_slot(slot))
				{
					values.constants[*converted] = convert_constant(slot, value, world_blend);
				}
			}

			if (const auto global = values.constants.find(0x08); global != values.constants.end())
			{
				global->second[2] |= features.global_flags[0];
				global->second[3] |= features.global_flags[1];
			}

			add_new_values(source, values, allocator);
			return values;
		}

		material_constant make_constant(const float x, const float y, const float z, const float w)
		{
			return std::bit_cast<material_constant>(std::array{x, y, z, w});
		}

		material_constant get_neutral_constant(const unsigned int slot)
		{
			switch (slot)
			{
			case 0x24:
				return make_constant(-1.0f, 0.0f, 0.0f, 1.0f);
			case 0x41:
				return make_constant(0.0f, 2.0f, 1.0f, 0.5f);
			case 0x42:
				return make_constant(1.0f, 1.0f, 0.0f, 0.0f);
			case 0x43:
				return make_constant(0.0f, 0.0f, 0.34f, 0.1f);
			case 0x44:
				return make_constant(0.0f, 1.0f, 1.0f, 1.0f);
			case 0x45:
				return make_constant(0.0f, 8.0f, 1.5f, 1.0f);
			default:
				return {};
			}
		}

		const char* get_neutral_image(const unsigned int slot)
		{
			switch (slot)
			{
			case 0x0A:
			case 0x14:
			case 0x4A:
			case 0x4C:
			case 0x4D:
			case 0x4E:
			case 0x51:
			case 0x52:
			case 0x55:
				return "$white";
			default:
				return "$black";
			}
		}

		bool has_layout_bit(const unsigned int* words, const unsigned int bit)
		{
			return words[bit / 32] & 0x80000000u >> bit % 32;
		}

		void match_layout(material_slots& values, const std::array<unsigned int, 8>& layout, const unsigned int layer_count, utils::memory::allocator& allocator)
		{
			const auto match = [&](auto& slots, const unsigned int* global, const unsigned int* layer, const unsigned int first, const unsigned int stride,
				const auto& get_neutral)
			{
				const auto is_used = [&](const unsigned int slot)
				{
					return slot < first ? has_layout_bit(global, slot) : has_layout_bit(layer, (slot - first) % stride);
				};

				std::erase_if(slots, [&](const auto& entry) { return !is_used(entry.first); });
				for (auto slot = 0u; slot < first + layer_count * stride; slot++)
				{
					if (is_used(slot) && !slots.contains(static_cast<unsigned char>(slot)))
					{
						slots[static_cast<unsigned char>(slot)] = get_neutral(slot < first ? slot : first + (slot - first) % stride);
					}
				}
			};

			match(values.textures, &layout[3], &layout[7], 0x47, 0x10,
				[&](const unsigned int slot) { return name_reference<GfxImage>(xhash(get_neutral_image(slot)).value, allocator); });
			match(values.constants, &layout[0], &layout[6], 0x5A, 0x0B, get_neutral_constant);
		}

		template <typename Key, typename Value>
		unsigned char add_unique(std::vector<Key>& keys, std::vector<Value>& table, const Key& key, const Value& value)
		{
			const auto existing = std::ranges::find(keys, key);
			const auto index = static_cast<unsigned char>(existing - keys.begin());
			if (existing == keys.end())
			{
				keys.emplace_back(key);
				table.emplace_back(value);
			}

			return index;
		}

		void set_layout_bit(unsigned int* words, const unsigned int bit)
		{
			words[bit / 32] |= 0x80000000u >> bit % 32;
		}

		void write_textures(const material_slots& values, target::Material& result, utils::memory::allocator& allocator)
		{
			std::vector<unsigned short> slots;
			std::vector<std::uint64_t> names;
			std::vector<GfxImage*> images;
			for (const auto& [slot, image] : values.textures)
			{
				const auto index = add_unique(names, images, image ? image->name.value & ~0x8000000000000000ull : 0, image);
				slots.emplace_back(static_cast<unsigned short>(slot | index << 8));
				result.layerTextureCount += slot >= 0x47 && slot < 0x57;
			}

			result.textureSlotCount = static_cast<unsigned char>(slots.size());
			result.textureCount = static_cast<unsigned char>(images.size());
			if (slots.size())
			{
				result.textureSlots = allocator.allocate_array<unsigned short>(slots.size());
				std::ranges::copy(slots, result.textureSlots);
				result.textureTable = allocator.allocate_array<target::GfxImage*>(images.size());
				std::ranges::copy_n(reference<target::GfxImage>(images.data()), images.size(), result.textureTable);
			}
		}

		void write_constants(const material_slots& values, target::Material& result, utils::memory::allocator& allocator)
		{
			std::vector<unsigned short> slots;
			std::vector<material_constant> keys;
			std::vector<material_constant> constants;
			for (const auto& [slot, value] : values.constants)
			{
				const auto index = add_unique(keys, constants, value, value);
				slots.emplace_back(static_cast<unsigned short>(slot | index << 8));
				result.layerConstantCount += slot >= 0x5A && slot < 0x65;
			}

			result.constantSlotCount = static_cast<unsigned char>(slots.size());
			result.constantCount = static_cast<unsigned char>(constants.size());
			if (slots.size())
			{
				result.constantSlots = allocator.allocate_array<unsigned short>(slots.size());
				std::ranges::copy(slots, result.constantSlots);
				result.constantTable = allocator.allocate_array<vec4_t>(constants.size());
				for (std::size_t i = 0; i < constants.size(); i++)
				{
					copy_field(result.constantTable[i], constants[i]);
				}
			}
		}

		void write_buffer_layout(const material_slots& values, target::Material& result, utils::memory::allocator& allocator)
		{
			auto* layout = allocator.allocate<target::MaterialBufferLayout>();
			for (const auto& [slot, value] : values.constants)
			{
				if (slot < 0x65)
				{
					set_layout_bit(slot < 0x5A ? layout->unknown0 : &layout->unknown0[6], slot < 0x5A ? slot : slot - 0x5A);
				}
			}

			for (const auto& [slot, value] : values.textures)
			{
				if (slot < 0x57)
				{
					set_layout_bit(slot < 0x47 ? &layout->unknown0[3] : &layout->unknown0[7], slot < 0x47 ? slot : slot - 0x47);
				}
			}

			result.bufferLayout = layout;
			result.bufferSize = static_cast<unsigned int>(40 + 4 * values.textures.size() + 16 * values.constants.size());
		}

		target::MaterialUnknown18 convert_flags(const MaterialUnknown10 flags)
		{
			return static_cast<target::MaterialUnknown18>((flags & 0x1FFFF) | (flags & ~0x1FFFFull) << 1);
		}
	}

	target::Material convert(Material* asset, const techset_catalog::techset* techset, utils::memory::allocator& allocator)
	{
		target::Material result{};
		copy_field(result.name, asset->name);
		copy_field(result.unknown8, asset->name);
		result.unknown10 = asset->unknown8;
		result.unknown14 = asset->unknownC;
		result.unknown18 = convert_flags(asset->unknown10);
		result.unknown64[0] = asset->unknown18[2];
		result.unknown64[1] = asset->unknown18[3];
		result.unknown64[2] = asset->unknown18[0];
		result.unknown64[3] = asset->unknown18[1];
		result.unknown6C = asset->unknown20;
		result.unknown6F[1] = asset->unknown25[0];
		result.unknown6F[2] = asset->unknown25[1];

		if (asset->unknown10 & MATERIAL_UNKNOWN10_DECAL_VOLUME)
		{
			result.decalVolumeMaterial = reference<target::GfxDecalVolumeMaterial>(asset->decalVolumeMaterial);
		}
		else
		{
			const auto source_values = read_slots(*asset);
			const auto features = techset ? techset->features : estimate_techset_features(*asset, source_values);
			auto values = convert_slots(*asset, source_values, features, allocator);
			if (techset)
			{
				match_layout(values, techset->layout, asset->bufferLayout.layerCount, allocator);
			}

			write_textures(values, result, allocator);
			write_constants(values, result, allocator);
			write_buffer_layout(values, result, allocator);
			result.layerCount = asset->bufferLayout.layerCount;
			result.unknown6F[3] = static_cast<char>(features.unknown72);
		}

		return result;
	}

	void dump(Material* asset)
	{
		utils::memory::allocator allocator;
		auto result = convert(asset, nullptr, allocator);
		if (asset->techniqueSet && result.bufferLayout)
		{
			log_removed_slots(*asset);
			if (const auto techset = techset_catalog::find_techset(*asset, result))
			{
				result = convert(asset, &*techset, allocator);
				result.techniqueSet = name_reference<target::MaterialTechniqueSet>(techset->name, allocator);
			}
		}

		dump_target<target::material>(target::ASSET_TYPE_MATERIAL, &result);
	}
}
