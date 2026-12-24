#include <std_include.hpp>
#include "streaminginfo.hpp"
#include "../sat.hpp"

namespace zonetool::sat
{
	namespace
	{
		unsigned int image_flag_words(const unsigned int image_count)
		{
			return (16 * image_count + 31) >> 5;
		}

		bool reference_has_name(const XAssetType type)
		{
			switch (type)
			{
			case ASSET_TYPE_XMODEL:
			case ASSET_TYPE_ATTACHMENT:
			case ASSET_TYPE_WEAPON:
			case ASSET_TYPE_XCOMPOSITEMODEL:
				return true;
			default:
				return false;
			}
		}

		template <typename Walk>
		void walk_flag_set(Walk walk, AlwaysloadedFlagSet& set)
		{
			if (const auto images = walk.shared_array(set.images, set.imageCount + set.unknown24, 7))
			{
				for (auto i = 0u; i < set.imageCount + set.unknown24; i++)
				{
					walk.asset(ASSET_TYPE_IMAGE, images[i]);
				}
			}

			walk.shared_array(set.imageFlags, image_flag_words(set.imageCount), 3);

			if (const auto typed_assets = walk.shared_array(set.typedAssets, set.typedAssetCount, 7))
			{
				for (auto i = 0u; i < set.typedAssetCount; i++)
				{
					const auto type = walk.asset_type(typed_assets[i].type);
					if (const auto assets = walk.shared_array(typed_assets[i].assets, typed_assets[i].count, 7))
					{
						for (auto j = 0u; j < typed_assets[i].count; j++)
						{
							walk.asset(type, assets[j]);
						}
					}
				}
			}
		}

		template <typename Walk>
		void walk_transient_sets(Walk walk, TransientSets& sets)
		{
			if (const auto names = walk.array(sets.names, sets.count, 7))
			{
				for (auto i = 0u; i < sets.count; i++)
				{
					walk.string(names[i]);
				}
			}

			walk.array(sets.masks, sets.count, 3);
		}

		template <typename Walk>
		void walk_transient_costs(Walk walk, TransientCosts& costs)
		{
			const auto count = costs.transientCostCount;
			walk.array(costs.streamingCosts, costs.streamingItemCount, 3);

			for (auto& set : costs.streamContents)
			{
				auto* const source_counts = set.contentCounts;
				walk.shared_array(set.contentCounts, count, 1);
				const auto* const content_counts = walk_source(walk, source_counts, set.contentCounts);

				if (const auto contents = walk.shared_array(set.contents, count, 7))
				{
					for (auto i = 0u; i < count; i++)
					{
						walk.shared_array(contents[i].contents, content_counts[i], 1);
					}
				}
			}

			walk.array(costs.residentPageSizes, count, 1);
			walk.array(costs.tempPageSizes, count, 1);
		}

		template <typename Walk>
		void walk_asset_references(Walk walk, TransientAssetReference*& field, const unsigned int count)
		{
			if (const auto references = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					if (reference_has_name(walk.asset_type(references[i].type)))
					{
						walk.string(references[i].name);
					}
				}
			}
		}

		template <typename Walk, typename T>
		void walk_named_references(Walk walk, T*& field, const unsigned int count)
		{
			if (const auto references = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.string(references[i].name);
				}
			}
		}

		template <typename Walk>
		void walk_tile_maps(Walk walk, TransientWorldGridTileMap*& field, const unsigned int count)
		{
			if (const auto maps = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.array(maps[i].entries, maps[i].entryCount, 3);
				}
			}
		}

		void rename_reference(const char*& name, zone_memory* mem)
		{
			if (!name)
			{
				return;
			}

			const auto renamed = renamed_text_name(name);
			if (renamed != name)
			{
				name = mem->duplicate_string(renamed);
			}
		}

		void rename_asset_references(TransientAssetReference* references, const unsigned int count, zone_memory* mem)
		{
			for (auto i = 0u; references && i < count; i++)
			{
				if (reference_has_name(references[i].type))
				{
					rename_reference(references[i].name, mem);
				}
				else if (references[i].nameHash.value)
				{
					references[i].nameHash = xhash_from_name(renamed_asset_name(xhash_name(references[i].nameHash)));
				}
			}
		}

		void rename_transient_references(TransientInfo& info, zone_memory* mem)
		{
			rename_asset_references(info.forcedStubAssets, info.forcedStubAssetCount, mem);
			rename_asset_references(info.transientAssets, info.transientAssetCount, mem);

			for (auto i = 0u; info.transientFiles && i < info.transientFileCount; i++)
			{
				rename_reference(info.transientFiles[i].name, mem);
			}
		}

		template <typename Walk>
		void walk_transient_info(Walk walk, TransientInfo& info)
		{
			walk_transient_sets(walk, info.transientSets);
			walk_transient_costs(walk, info.transientCosts);
			walk_asset_references(walk, info.forcedStubAssets, info.forcedStubAssetCount);
			walk_named_references(walk, info.transientFiles, info.transientFileCount);
			walk_asset_references(walk, info.transientAssets, info.transientAssetCount);
			walk_named_references(walk, info.unknown90, info.unknown90Count);
			walk_tile_maps(walk, info.transientWorldGridTileMaps, info.transientWorldGridTileMapCount);
			walk_tile_maps(walk, info.unknownA8, info.unknownA8Count);

			if (const auto tree = walk.array(info.transientWorldGridSpatial, 1, 7))
			{
				walk.shared_array(tree->tree, tree->treeSize, 63);
				walk.array(tree->alwaysList, tree->alwaysListLength, 3);
			}
		}

		template <typename Walk>
		void walk_streaming_info(Walk walk, StreamingInfo& asset)
		{
			for (auto& set : asset.alwaysloadedFlagSets)
			{
				walk_flag_set(walk, set);
			}

			if (const auto info = walk.array(asset.transientInfo, 1, 7))
			{
				walk_transient_info(walk, *info);
			}

			if (const auto unknown = walk.array(asset.unknown88, 1, 7))
			{
				walk_named_references(walk, unknown->entries, unknown->count);
			}
		}
	}

	void streaming_info::read(zone_reader& reader, StreamingInfo* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_streaming_info(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void streaming_info::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_streaming_info(content_walk{}, *dest);
		walk_streaming_info(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void streaming_info::dump(StreamingInfo* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("streaminginfo\\"s + xhash_name(asset->name) + ".streaminginfob"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_streaming_info(dump_walk{dump}, *asset);
		dump.close();
	}

	StreamingInfo* streaming_info::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("streaminginfo\\"s + name + ".streaminginfob"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing streaminginfo \"%s\"...", name.data());

		auto* asset = read.read_single<StreamingInfo>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_streaming_info(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void streaming_info::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<StreamingInfo>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
		if (this->asset_ && this->asset_->transientInfo)
		{
			rename_transient_references(*this->asset_->transientInfo, mem);
		}
	}

	void streaming_info::load_depending(zone_base* zone)
	{
		if (this->referenced())
		{
			return;
		}

		walk_streaming_info(depend_walk{zone}, *this->asset_);
	}

	std::string streaming_info::name()
	{
		return this->name_;
	}

	std::int32_t streaming_info::type()
	{
		return ASSET_TYPE_STREAMING_INFO;
	}
}
