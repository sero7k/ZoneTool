#include <std_include.hpp>
#include "havok.hpp"
#include "havok_schema.hpp"
#include "havok_shapes.hpp"

#include <io/game_files.hpp>

namespace zonetool::t10::converter::sat::havok
{
	namespace
	{
		std::string load_source_compendium()
		{
			const auto path = game_files::find_zone("code_post_gfx");
			if (!path)
			{
				throw std::runtime_error("the T10 zone code_post_gfx is missing");
			}

			const auto is_compendium = [](const loaded_asset& asset)
			{
				return !asset.referenced && asset.type == ASSET_TYPE_PHYSICSLIBRARY
					&& static_cast<const PhysicsLibrary*>(asset.header)->isGlobalTypeCompendium;
			};

			const auto database = db_create();
			db_scope scope(*database);
			const auto zone = load_zone(*path, is_compendium);
			for (const auto& asset : zone->assets)
			{
				if (is_compendium(asset))
				{
					const auto* library = static_cast<const PhysicsLibrary*>(asset.header);
					return std::string(library->havokData, library->havokDataSize);
				}
			}

			throw std::runtime_error("the T10 zone code_post_gfx has no type compendium");
		}

		const tag::file& source_compendium()
		{
			static const std::string data = load_source_compendium();
			static const tag::file file(data);
			return file;
		}

		std::string make_chunk(const std::string_view name, const std::string_view content, const std::uint32_t flags)
		{
			const auto size = std::bit_cast<std::array<char, 4>>(_byteswap_ulong(static_cast<std::uint32_t>(content.size() + 8) | flags << 30));
			return std::string(size.data(), size.size()).append(name).append(content);
		}

		std::string strip_sections(const std::string& tagfile)
		{
			return make_chunk("TAG0", make_chunk("SDKV", "20240200", 1) + make_chunk("DATA", tag::file(tagfile).data(), 1), 0);
		}
	}

	converted_tagfile convert_tagfile(const char* data, const std::size_t size, utils::memory::allocator& allocator)
	{
		const std::string_view source(data, size);
		const tag::file file(source, source.contains("TCRF") ? &source_compendium() : nullptr);
		tree_reader reader(file);
		auto root = reader.read_root();
		shape_converter(reader, root.type == "HavokPhysicsAsset").convert(root);

		const auto is_full = root.type == "HavokPhysicsShapeList";
		tree_writer writer(is_full ? shape_list_types() : relative_types(), reader);
		auto result = writer.write(root);
		if (!is_full)
		{
			result = strip_sections(result);
		}

		converted_tagfile converted{allocator.allocate_array<char>(result.size()), result.size()};
		std::memcpy(converted.data, result.data(), result.size());
		return converted;
	}
}
