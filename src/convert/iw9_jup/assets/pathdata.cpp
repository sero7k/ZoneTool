#include <std_include.hpp>

#include "../include.hpp"
#include "pathdata.hpp"

#include <utils/compression.hpp>

namespace zonetool::iw9::converter::jup::pathdata
{
	namespace
	{
		namespace target = zonetool::jup;

		constexpr std::uint32_t ttlos_magic = 0x7F0A0F06;

		std::string read_rawfile(const RawFile* asset)
		{
			const std::string data(asset->buffer ? asset->buffer : "", asset->buffer ? asset->compressedLen ? asset->compressedLen : asset->len : 0);
			return asset->compressedLen ? utils::compression::zlib::decompress(data) : data;
		}

		const RawFile* find_ttlos(const PathData* asset)
		{
			const RawFile* result = nullptr;
			db_enum_assets(ASSET_TYPE_RAWFILE, [&](void* header)
			{
				const auto file = static_cast<const RawFile*>(header);
				if (static_cast<unsigned int>(file->len) == asset->ttlosSize && is_ttlos(file))
				{
					result = file;
				}
			});

			return result;
		}

		target::pathnode_t* convert_nodes(pathnode_t* nodes)
		{
			static_assert(sizeof(target::pathnode_t) == sizeof(pathnode_t));
			static_assert(sizeof(target::pathlink_s) == sizeof(pathlink_s));
			static_assert(offsetof(target::pathnode_constant_t, overlapNode) == offsetof(pathnode_constant_t, overlapNode));
			static_assert(offsetof(target::pathnode_constant_t, tacpointRef) == offsetof(pathnode_constant_t, tacpointRef));
			static_assert(offsetof(target::pathnode_constant_t, totalLinkCount) == offsetof(pathnode_constant_t, totalLinkCount));
			return reinterpret_cast<target::pathnode_t*>(nodes);
		}

		target::pathnode_tree_t* convert_tree(pathnode_tree_t* tree)
		{
			static_assert(sizeof(target::pathnode_tree_t) == sizeof(pathnode_tree_t));
			return reinterpret_cast<target::pathnode_tree_t*>(tree);
		}
	}

	bool is_ttlos(const RawFile* asset)
	{
		std::uint32_t magic{};
		const auto data = read_rawfile(asset);
		data.copy(reinterpret_cast<char*>(&magic), sizeof(magic));
		return magic == ttlos_magic;
	}

	void dump_ttlos(const RawFile* asset)
	{
		auto data = read_rawfile(asset);
		target::TTLOS converted{};
		converted.name.value = asset->name.value;
		converted.dataSize = static_cast<unsigned int>(data.size());
		converted.data = reinterpret_cast<unsigned char*>(data.data());
		target::ttlos::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_TTLOS), target::get_asset_name(target::ASSET_TYPE_TTLOS, &converted));
	}

	void dump(PathData* asset)
	{
		static_assert(sizeof(target::PathDynamicNodeGroup) == sizeof(PathDynamicNodeGroup));

		target::PathData converted{};
		converted.name.value = asset->name.value;
		converted.nodeCount = asset->nodeCount;
		converted.nodes = convert_nodes(asset->nodes);
		converted.unknown18Count = asset->unknown18Count;
		converted.unknown20 = convert_nodes(asset->unknown20);
		converted.unknown28 = {asset->unknown28.first, asset->unknown28.count};
		converted.unknown30 = {asset->unknown30.first, asset->unknown30.count};
		converted.unknown38 = asset->unknown38;
		converted.parentIndexResolved = asset->parentIndexResolved;
		converted.version = 43;
		converted.nodeTreeCount = asset->nodeTreeCount;
		converted.nodeTree = convert_tree(asset->nodeTree);
		converted.unknown48Count = asset->unknown58Count;
		converted.unknown50 = convert_tree(asset->unknown60);
		converted.dynamicNodeGroupCount = asset->dynamicNodeGroupCount;
		converted.dynamicNodeGroups = reinterpret_cast<target::PathDynamicNodeGroup*>(asset->dynamicNodeGroups);
		std::memcpy(converted.unknown68, &asset->unknown78, sizeof(asset->unknown78));
		std::memcpy(converted.unknown68 + sizeof(asset->unknown78), &asset->unknown98, sizeof(asset->unknown98));
		converted.unknown70Count = asset->unknown9CCount;
		converted.unknown78 = asset->unknownA0;
		converted.fixedNodeCount = asset->fixedNodeCount;
		converted.maxDynamicSpawnedNodeCount = asset->maxDynamicSpawnedNodeCount;
		converted.unknownA0 = asset->unknownC8;
		converted.unknownA8Count = asset->unknownD0Count;

		if (const auto ttlos = find_ttlos(asset))
		{
			converted.ttlosSize = asset->ttlosSize;
			converted.ttlos.value = ttlos->name.value;
		}
		else if (asset->ttlosSize)
		{
			ZONETOOL_WARNING("aipaths \"%s\": the line of sight rawfile is missing", xhash_name(asset->name).data());
		}

		target::path_data::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_PATHDATA), target::get_asset_name(target::ASSET_TYPE_PATHDATA, &converted));
	}

	void dump(AIMarkup* asset)
	{
		static_assert(sizeof(target::AIMarkup) == sizeof(AIMarkup));
		static_assert(offsetof(target::AIMarkup, tree) == offsetof(AIMarkup, tree));
		static_assert(offsetof(target::AIMarkup, paths) == offsetof(AIMarkup, paths));

		if (asset->entryCount || asset->volumeCount || asset->pointCount || asset->pathCount || asset->nodeCount)
		{
			ZONETOOL_WARNING("aimarkup \"%s\": %d entries, %d volumes, %d points, %d paths and %d nodes are not converted", xhash_name(asset->name).data(),
				asset->entryCount, asset->volumeCount, asset->pointCount, asset->pathCount, asset->nodeCount); // TODO: AIMarkup nested types
			return;
		}

		target::AIMarkup converted;
		std::memcpy(&converted, asset, sizeof(converted));
		target::ai_markup::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_AIMARKUP), target::get_asset_name(target::ASSET_TYPE_AIMARKUP, &converted));
	}
}
