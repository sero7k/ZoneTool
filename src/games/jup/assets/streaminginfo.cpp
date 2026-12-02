#include <std_include.hpp>
#include "streaminginfo.hpp"
#include "../jup.hpp"

namespace zonetool::jup
{
	namespace
	{
		unsigned int image_flag_words(const unsigned int image_count)
		{
			return (8 * image_count + 31) >> 5;
		}

		template <typename Walk>
		void walk_flag_set(Walk walk, AlwaysloadedFlagSet& set)
		{
			if (const auto images = walk.inline_array(set.images, set.imageCount + set.unknown2C, 7))
			{
				for (auto i = 0u; i < set.imageCount + set.unknown2C; i++)
				{
					walk.asset(ASSET_TYPE_IMAGE, images[i]);
				}
			}

			walk.inline_array(set.imageFlags, image_flag_words(set.imageCount), 3);

			if (const auto model_surfs = walk.inline_array(set.modelSurfs, set.modelSurfCount, 7))
			{
				for (auto i = 0u; i < set.modelSurfCount; i++)
				{
					walk.asset(ASSET_TYPE_XMODEL_SURFS, model_surfs[i]);
				}
			}

			if (const auto typed_assets = walk.inline_array(set.typedAssets, set.typedAssetCount, 7))
			{
				for (auto i = 0u; i < set.typedAssetCount; i++)
				{
					if (const auto assets = walk.inline_array(typed_assets[i].assets, typed_assets[i].count, 7))
					{
						for (auto j = 0u; j < typed_assets[i].count; j++)
						{
							walk.asset(typed_assets[i].type, assets[j]);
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
				walk.array(set.contentCounts, count, 1);

				if (const auto contents = walk.array(set.contents, count, 7))
				{
					for (auto i = 0u; i < count; i++)
					{
						walk.array(contents[i].contents, set.contentCounts[i], 1);
					}
				}
			}

			walk.array(costs.residentPageSizes, count, 1);
			walk.array(costs.tempPageSizes, count, 1);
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

		template <typename T>
		void rename_references(T* references, const unsigned int count, zone_memory* mem)
		{
			for (auto i = 0u; references && i < count; i++)
			{
				if (!references[i].name)
				{
					continue;
				}

				const auto renamed = renamed_text_name(references[i].name);
				if (renamed != references[i].name)
				{
					references[i].name = mem->duplicate_string(renamed);
				}
			}
		}

		void rename_transient_references(TransientInfo& info, zone_memory* mem)
		{
			rename_references(info.forcedStubAssets, info.forcedStubAssetCount, mem);
			rename_references(info.transientFiles, info.transientFileCount, mem);
			rename_references(info.transientAssets, info.transientAssetCount, mem);
		}

		template <typename Walk>
		void walk_transient_info(Walk walk, TransientInfo& info)
		{
			walk_transient_sets(walk, info.transientSets);
			walk_transient_costs(walk, info.transientCosts);
			walk_named_references(walk, info.forcedStubAssets, info.forcedStubAssetCount);
			walk_named_references(walk, info.transientFiles, info.transientFileCount);
			walk_named_references(walk, info.transientAssets, info.transientAssetCount);

			if (const auto maps = walk.array(info.transientWorldGridTileMaps, info.transientWorldGridTileMapCount, 7))
			{
				for (auto i = 0u; i < info.transientWorldGridTileMapCount; i++)
				{
					walk.array(maps[i].entries, maps[i].entryCount, 3);
				}
			}

			walk_spatial_tree(walk, info.transientWorldGridSpatial);
			walk.array(info.transientSkipLoading.array, info.transientSkipLoading.wordCount, 3);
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
