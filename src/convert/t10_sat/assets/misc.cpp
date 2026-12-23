#include <std_include.hpp>
#include "misc.hpp"
#include "streamed_data.hpp"

namespace zonetool::t10::converter::sat::misc
{
	namespace
	{
		void convert_bundle_value(const ScriptBundleValue& source, target::ScriptBundleValue& result, utils::memory::allocator& allocator);

		target::ScriptBundleUnknown8* convert_bundle_array(const ScriptBundleUnknown8* source, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			auto* result = allocator.allocate<target::ScriptBundleUnknown8>();
			result->groupCount = source->groupCount;
			result->groups = convert_array<target::ScriptBundleUnknown8Group>(source->groups, source->groupCount, allocator,
				[&](const ScriptBundleUnknown8Group& group, target::ScriptBundleUnknown8Group& target_group)
			{
				copy_field(target_group, group);
				target_group.entries = convert_array<target::ScriptBundleUnknown8Entry>(group.entries, group.entryCount, allocator,
					[&](const ScriptBundleUnknown8Entry& entry, target::ScriptBundleUnknown8Entry& target_entry)
				{
					copy_field(target_entry, entry);
					target_entry.values = convert_array<target::ScriptBundleValue>(entry.values, entry.valueCount, allocator,
						[&](const ScriptBundleValue& value, target::ScriptBundleValue& target_value)
					{
						convert_bundle_value(value, target_value, allocator);
					});
					convert_bundle_value(entry.value, target_entry.value, allocator);
				});
			});

			if (!source->values || !source->valueCount)
			{
				return result;
			}

			copy_field(result->type, source->values->type);
			result->valueCount = source->valueCount;
			result->values = convert_array<target::ScriptBundleValueData>(source->values, source->valueCount, allocator,
				[&](const ScriptBundleValue& value, target::ScriptBundleValueData& target_value)
			{
				if (value.type != source->values->type)
				{
					throw std::runtime_error("script bundle array has values of different types");
				}

				target::ScriptBundleValue converted{};
				convert_bundle_value(value, converted, allocator);
				target_value = converted.data;
			});

			return result;
		}

		target::ScriptBundleData* convert_bundle_object(const ScriptBundleData* source, utils::memory::allocator& allocator);

		void convert_bundle_value(const ScriptBundleValue& source, target::ScriptBundleValue& result, utils::memory::allocator& allocator)
		{
			copy_field(result, source);

			switch (source.type)
			{
			case SCRIPT_BUNDLE_VALUE_OBJECT:
			case SCRIPT_BUNDLE_VALUE_ARRAY:
				result.data.object = convert_bundle_object(source.data.object, allocator);
				break;
			case SCRIPT_BUNDLE_VALUE_UNKNOWN8:
				result.data.unknown8 = convert_bundle_array(source.data.unknown8, allocator);
				break;
			default:
				break;
			}
		}

		void convert_bundle_data(const ScriptBundleData& source, target::ScriptBundleData& result, utils::memory::allocator& allocator)
		{
			copy_field(result, source);
			result.values = convert_array<target::ScriptBundleValue>(source.values, source.count, allocator,
				[&](const ScriptBundleValue& value, target::ScriptBundleValue& target_value)
			{
				convert_bundle_value(value, target_value, allocator);
			});
		}

		target::ScriptBundleData* convert_bundle_object(const ScriptBundleData* source, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			auto* result = allocator.allocate<target::ScriptBundleData>();
			convert_bundle_data(*source, *result, allocator);
			return result;
		}

		target::HwConfigNode* convert_nodes(const HwConfigNode* nodes, const unsigned int count, utils::memory::allocator& allocator)
		{
			return convert_array<target::HwConfigNode>(nodes, count, allocator, [&](const HwConfigNode& node, target::HwConfigNode& result)
			{
				result.dataCount = node.dataCount;
				result.stringCount = node.stringCount;
				result.childCount = node.childCount;
				result.data = convert_array<target::HwConfigVarData>(node.data, node.dataCount, allocator,
					[&](const HwConfigVarData& data, target::HwConfigVarData& target_data)
				{
					target_data.valueCount = data.valueCount;
					target_data.values = convert_array<target::HwConfigValue>(data.values, data.valueCount, allocator,
						[&](const HwConfigValue& value, target::HwConfigValue& target_value)
					{
						if (value.type != HW_CONFIG_VALUE_STRING)
						{
							throw std::runtime_error("hwconfig value is not a string");
						}

						copy_field(target_value.unknown0, value.string->unknown0);
						target_value.unknown8 = value.string->hasUnknown8 ? value.string->unknown8 : "";
						target_value.unknown10 = value.string->hasUnknown10 ? value.string->unknown10 : "";
						target_value.unknown18 = value.string->hasUnknown18 ? value.string->unknown18 : "";
						target_value.unknown20 = 1;
					});
				});
				result.strings = convert_array<target::HwConfigNodeString>(node.strings, node.stringCount, allocator,
					[&](const HwConfigNodeString& string, target::HwConfigNodeString& target_string)
				{
					copy_field(target_string.unknown0, string.unknown0);
					target_string.unknown8 = string.unknown8;
				});
				result.children = convert_nodes(node.children, node.childCount, allocator);
			});
		}

		std::string get_region_prefix(const KeyValuePairs* asset)
		{
			if (asset->numVariables < 3)
			{
				return {};
			}

			const std::string_view region_pack = asset->keyValuePairs[1].value;
			const std::string_view pack = asset->keyValuePairs[2].value;
			return region_pack.ends_with(pack) ? std::string(region_pack.substr(0, region_pack.size() - pack.size())) : std::string{};
		}
	}

	void dump(KeyValuePairs* asset)
	{
		utils::memory::allocator allocator;

		std::vector<std::string> values;
		if (asset->numVariables)
		{
			values.emplace_back(asset->keyValuePairs[0].value);

			const auto region = get_region_prefix(asset);
			for (const auto* zone : {"mp25", "boot", "codhq25a", "common25"})
			{
				for (const auto* kind : {"", "_ccs", "_tr"})
				{
					for (const auto* stream : {"", "_cdn", "_cdn_stub"})
					{
						const auto pack = std::format("{}{}{}", zone, kind, stream);
						if (!region.empty())
						{
							values.emplace_back(region + pack);
						}
						values.emplace_back(pack);
					}
				}
			}
		}

		target::KeyValuePairs result{};
		result.name.value = asset->name.value;
		result.numVariables = static_cast<int>(values.size());
		result.keyValuePairs = convert_array<target::KeyValuePair>(values.data(), values.size(), allocator,
			[&](const std::string& value, target::KeyValuePair& pair)
		{
			pair.keyHash = 11434949266379395691ull;
			pair.value = allocator.duplicate_string(value);
		});

		dump_target<target::key_value_pairs>(target::ASSET_TYPE_KEY_VALUE_PAIRS, &result);
	}

	void dump(RawFile* asset)
	{
		if (!asset->unknown8 || asset->unknown8 == 0xF06DF42A) // .bin
		{
			ZONETOOL_WARNING("rawfile %s is not converted: SAT cannot read its data", get_asset_name(ASSET_TYPE_RAWFILE, asset).data());
			return;
		}

		target::RawFile result{};
		copy_field(result, *asset);
		dump_target<target::rawfile>(target::ASSET_TYPE_RAWFILE, &result);
	}

	void dump(MaterialSfxTable* asset)
	{
		target::MaterialSfxTable result{};
		result.name.value = asset->name.value;
		std::memcpy(&result.unknown8[1], &asset->unknown8[0], 55 * sizeof(XHash));
		std::memcpy(&result.unknown8[57], &asset->unknown8[55], 7 * sizeof(XHash));

		dump_target<target::material_sfx_table>(target::ASSET_TYPE_MATERIALSFXTABLE, &result);
	}

	void dump(Movie* asset)
	{
		utils::memory::allocator allocator;

		if (asset->unknown30Count)
		{
			ZONETOOL_WARNING("movie %s: the second stream list is not converted", get_asset_name(ASSET_TYPE_MOVIE, asset).data());
		}

		target::MovieUnknown10Entry stream{};
		stream.values = asset->unknown10;
		stream.valueCount = asset->unknown10Count;
		copy_field(stream.chunkSize, asset->chunkSize);
		copy_field(stream.size, asset->size);

		target::Movie result{};
		result.name.value = asset->name.value;
		result.unknown8 = allocator.duplicate_string(get_asset_name(ASSET_TYPE_MOVIE, asset));
		result.unknown10[0].unknown0 = asset->unknown8[0];
		result.unknown10[0].unknown1 = asset->unknown8[1];
		result.unknown10[0].unknown8 = &stream;
		copy_field(result.unknown40, asset->unknown48);
		result.image = reference<target::GfxImage>(asset->image);
		result.unknown60 = 1.0f;
		result.unknown6C = asset->unknown60;

		for (auto i = 0u; i < asset->unknown10Count; i++)
		{
			streamed_data::dump_entry(asset->unknown10[i]);
		}

		dump_target<target::movie>(target::ASSET_TYPE_MOVIE, &result);
	}

	void dump(HwConfig* asset)
	{
		utils::memory::allocator allocator;

		if (asset->groupCount)
		{
			throw std::runtime_error("hwconfig groups have no SAT form");
		}

		target::HwConfig result{};
		result.name.value = asset->name.value;
		if (asset->name.value != 0x2D69E51F38F7B93A) // shared by all maps
		{
			result.name = target::xhash_named("hw_" + map_name());
		}

		result.unknown18 = asset->unknown18;
		result.nodeCount = asset->nodeCount;
		result.nodes = convert_nodes(asset->nodes, asset->nodeCount, allocator);

		dump_target<target::hw_config>(target::ASSET_TYPE_HWCONFIG, &result);
	}

	void dump(ScriptBundle* asset)
	{
		utils::memory::allocator allocator;

		target::ScriptBundle result{};
		result.name.value = asset->name.value;
		copy_field(result.unknown8, asset->unknown8);
		convert_bundle_data(asset->data, result.data, allocator);

		dump_target<target::script_bundle>(target::ASSET_TYPE_SCRIPT_BUNDLE, &result);
	}

	void dump(GfxDecalVolumeMask* asset)
	{
		target::GfxDecalVolumeMask result{};
		copy_field(result.name, asset->name);
		result.blendMap = reference<target::GfxImage>(asset->blendMap);
		result.unknown10 = asset->unknown14;
		result.unknown14 = asset->unknown10;
		dump_target<target::decal_volume_mask>(target::ASSET_TYPE_DECAL_VOLUME_MASK, &result);
	}
}
