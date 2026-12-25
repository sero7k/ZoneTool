#include <std_include.hpp>
#include "shared_assets.hpp"

#include <io/filesystem.hpp>
#include <io/game_files.hpp>
#include <utils/io.hpp>
#include <utils/string.hpp>

namespace zonetool::t10::converter::sat::shared_assets
{
	namespace
	{
		const std::vector<std::string> source_zones = {
			"global_shared_mp", "global", "global_stream_mp", "ingame_mp", "ingame_shared_mp", "ingame_base_mp", "code_post_gfx",
			"ww_global", "ww_global_shared_mp", "ww_ingame_mp",
		};

		const std::vector<std::string> target_zones = {
			"code_pre_gfx", "code_post_gfx", "global", "global_shared_mp", "global_stream_mp", "global_stream_cfwd_mp", "ingame",
			"ingame_mp", "ingame_shared_mp", "ingame_base_mp",
		};

		const std::vector<XAssetType> shared_types = {
			ASSET_TYPE_MATERIAL, ASSET_TYPE_DECAL_VOLUME_MATERIAL, ASSET_TYPE_IMAGE, ASSET_TYPE_XMODEL_SURFS, ASSET_TYPE_XMODEL_DETAIL_COLLISION,
		};

		std::filesystem::path get_target_path(const std::string& name)
		{
			return sat_folder() / "cod25" / (name + ".ff");
		}

		std::string get_cache_signature()
		{
			std::string result = "version 1\n";
			for (const auto& name : target_zones)
			{
				const auto path = get_target_path(name);
				result += std::format("{} {}\n", name, std::filesystem::exists(path) ? std::filesystem::file_size(path) : 0);
			}

			return result;
		}

		std::set<asset_name> read_target_assets()
		{
			std::set<asset_name> result;
			for (const auto& name : target_zones)
			{
				const auto path = get_target_path(name);
				if (!std::filesystem::exists(path))
				{
					ZONETOOL_WARNING("\"%s\" not found, its assets count as missing", name.data());
					continue;
				}

				ZONETOOL_INFO("Reading the assets of \"%s\"...", name.data());
				const auto db = db_create();
				db_scope _(*db);
				std::vector<std::string> failures;
				const auto zone = target::load_zone(path, {}, &failures);
				for (const auto& asset : zone->assets)
				{
					const auto type = static_cast<target::XAssetType>(asset.type);
					if (!asset.referenced && asset.header)
					{
						result.emplace(target::type_to_string(type), target::get_asset_name(type, asset.header));
					}
				}
			}

			return result;
		}

		std::set<asset_name> load_target_assets()
		{
			const auto path = filesystem::get_cache_path("sat_shared_assets.txt");
			const auto signature = get_cache_signature();
			std::string data;
			if (utils::io::read_file(path, &data) && data.starts_with(signature))
			{
				std::set<asset_name> result;
				std::istringstream stream(data.substr(signature.size()));
				std::string line;
				while (std::getline(stream, line))
				{
					const auto separator = line.find(',');
					result.emplace(line.substr(0, separator), line.substr(separator + 1));
				}

				return result;
			}

			auto result = read_target_assets();
			data = signature;
			for (const auto& [type, name] : result)
			{
				data += type + "," + name + "\n";
			}

			utils::io::write_file(path, data);
			return result;
		}

		bool is_shared_type(const XAssetType type)
		{
			return std::ranges::find(shared_types, type) != shared_types.end();
		}

		class missing_assets
		{
		public:
			explicit missing_assets(const std::set<std::pair<XAssetType, std::string>>& references)
			{
				for (const auto& [type, name] : references)
				{
					this->add(type, name);
				}
			}

			void add(const XAssetType type, const std::string& name)
			{
				if (is_shared_type(type) && !this->target_assets_.contains({type_to_string(type), name}))
				{
					this->names_.emplace(type, name);
				}
			}

			void add_references(const loaded_asset& asset)
			{
				if (asset.type != ASSET_TYPE_MATERIAL)
				{
					return;
				}

				const auto* material = static_cast<Material*>(asset.header);
				if (material->unknown10 & MATERIAL_UNKNOWN10_DECAL_VOLUME)
				{
					this->add_name(ASSET_TYPE_DECAL_VOLUME_MATERIAL, material->decalVolumeMaterial);
					return;
				}

				for (auto i = 0u; i < material->textureCount; i++)
				{
					this->add_name(ASSET_TYPE_IMAGE, material->textureTable[i]);
				}
			}

			const auto& names() const
			{
				return this->names_;
			}

		private:
			void add_name(const XAssetType type, void* header)
			{
				if (header)
				{
					this->add(type, get_asset_name(type, header));
				}
			}

			std::set<asset_name> target_assets_ = load_target_assets();
			std::set<std::pair<XAssetType, std::string>> names_;
		};

		std::vector<std::unique_ptr<loaded_zone>> load_source_zones()
		{
			std::vector<std::unique_ptr<loaded_zone>> zones;
			for (const auto& name : source_zones)
			{
				const auto path = game_files::find_zone(name);
				if (!path)
				{
					ZONETOOL_WARNING("Shared zone \"%s\" not found", name.data());
					continue;
				}

				ZONETOOL_INFO("Loading shared zone \"%s\"...", name.data());
				std::string failure;
				zones.emplace_back(load_zone(*path, {}, &failure));
				if (!failure.empty())
				{
					ZONETOOL_WARNING("Shared zone \"%s\" is read up to: %s", name.data(), failure.data());
				}
			}

			return zones;
		}

		// TODO: finish the readers of the BO6 shared zones, then remove this search
		GfxImage* find_unread_image(const std::vector<std::unique_ptr<loaded_zone>>& zones, const std::string& name, utils::memory::allocator& allocator)
		{
			const auto hash = xhash_from_name(name);
			const std::string_view key(reinterpret_cast<const char*>(&hash), sizeof(hash));
			for (const auto& zone : zones)
			{
				const std::string_view payload = zone->file.payload;
				for (auto offset = payload.find(key); offset != std::string_view::npos; offset = payload.find(key, offset + 1))
				{
					if (offset + sizeof(GfxImage) > payload.size())
					{
						break;
					}

					GfxImage image{};
					std::memcpy(&image, payload.data() + offset, sizeof(image));
					const auto stream_offset = offset + sizeof(image);
					const auto stream_count = static_cast<std::size_t>(image.streamedPartCount & 0xF);
					if (reinterpret_cast<std::uint64_t>(image.streams) >> 61 != 7 || image.packedAtlasData || image.pixels.residentData || !stream_count
						|| !image.width || !image.height || image.depth != 1 || stream_offset + stream_count * sizeof(GfxImageStreamData) > payload.size())
					{
						continue;
					}

					auto* result = allocator.allocate<GfxImage>();
					*result = image;
					result->streams = allocator.allocate_array<GfxImageStreamData>(stream_count);
					std::memcpy(result->streams, payload.data() + stream_offset, stream_count * sizeof(GfxImageStreamData));
					if (result->streams[stream_count - 1].width == image.width && result->streams[stream_count - 1].height == image.height)
					{
						return result;
					}
				}
			}

			return nullptr;
		}
	}

	void dump_missing(const std::string& zone_name, const dump_function& dump_asset)
	{
		const auto references = get_missing_references(zone_name);
		if (zone_name.starts_with("techsets_") || std::ranges::none_of(references, [](const auto& entry) { return is_shared_type(entry.first); }))
		{
			return;
		}

		missing_assets missing(references);
		const auto db = db_create();
		db_scope _(*db);
		const auto zones = load_source_zones();

		std::set<std::pair<XAssetType, std::string>> dumped;
		for (const auto type : shared_types)
		{
			for (const auto& zone : zones)
			{
				for (const auto& asset : zone->assets)
				{
					if (asset.type != type || asset.referenced || !asset.header)
					{
						continue;
					}

					const std::pair key(type, get_asset_name(type, asset.header));
					if (missing.names().contains(key) && dumped.emplace(key).second)
					{
						missing.add_references(asset);
						dump_asset(asset.type, asset.header);
					}
				}
			}
		}

		utils::memory::allocator allocator;
		for (const auto& key : missing.names())
		{
			auto* image = key.first == ASSET_TYPE_IMAGE && !dumped.contains(key) ? find_unread_image(zones, key.second, allocator) : nullptr;
			if (image)
			{
				dumped.emplace(key);
				dump_asset(ASSET_TYPE_IMAGE, image);
			}
		}

		ZONETOOL_INFO("Dumped %zu assets of the shared zones", dumped.size());
		for (const auto& key : missing.names())
		{
			if (!dumped.contains(key))
			{
				ZONETOOL_WARNING("%s \"%s\" is in no shared zone", type_to_string(key.first), key.second.data());
			}
		}
	}
}
