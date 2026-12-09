#include <std_include.hpp>

#include "../include.hpp"
#include "image.hpp"

#include <formats/iwd.hpp>

namespace zonetool::iw5::converter::h1
{
	namespace image
	{
		namespace
		{
			std::unordered_set<std::string> dumped;

			void write(const std::string& path, const void* data, const std::size_t size)
			{
				auto file = filesystem::file(path);
				file.open("wb");
				file.write(data, size, 1);
				file.close();
			}
		}

		void dump(zonetool::iw5::GfxImage* asset)
		{
			const std::string name = asset->name.get();
			if (name.empty() || name.starts_with('$') || !dumped.insert(name).second)
			{
				return;
			}

			const auto load_def = asset->texture.loadDef.get();
			if (load_def && load_def->resourceSize > 0)
			{
				nlohmann::ordered_json info;
				info["width"] = asset->width;
				info["height"] = asset->height;
				info["depth"] = asset->depth;
				info["levelCount"] = load_def->levelCount;
				info["format"] = load_def->format;
				info["mapType"] = asset->mapType;
				info["semantic"] = asset->semantic;
				const auto text = info.dump(4);
				write("m3info/images/" + name + ".json", text.data(), text.size());
				write("m3info/images/" + name + ".bin", load_def->data, static_cast<std::size_t>(load_def->resourceSize));
				return;
			}

			const auto file = iwd::read_file("images/" + name + ".iwi");
			if (file.empty())
			{
				ZONETOOL_WARNING("Image \"%s\": no .iwi in the iwd files", name.data());
				return;
			}

			write("m3info/images/" + name + ".iwi", file.data(), file.size());
		}
	}
}
