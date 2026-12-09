#include <std_include.hpp>

#include "../include.hpp"
#include "material.hpp"
#include "image.hpp"
#include "xmodel.hpp"

namespace zonetool::iw5::converter::h1
{
	namespace material
	{
		namespace
		{
			std::unordered_set<std::string> dumped;
		}

		void dump(zonetool::iw5::Material* asset)
		{
			const std::string source_name = asset->info.name.get();
			if (!dumped.insert(source_name).second)
			{
				return;
			}

			nlohmann::ordered_json info;
			info["name"] = xmodel::material_name(source_name.data());
			info["source"] = source_name;
			info["techset"] = asset->techniqueSet ? asset->techniqueSet->name.get() : "";
			info["gameFlags"] = asset->info.gameFlags;
			info["sortKey"] = asset->info.sortKey;
			info["surfaceTypeBits"] = asset->info.surfaceTypeBits;
			info["stateFlags"] = asset->stateFlags;
			info["cameraRegion"] = asset->cameraRegion;

			auto textures = nlohmann::ordered_json::array();
			for (auto i = 0; i < asset->textureCount; i++)
			{
				const auto& texture = asset->textureTable.get()[i];
				nlohmann::ordered_json entry;
				entry["nameHash"] = texture.nameHash;
				entry["nameStart"] = std::string(1, texture.nameStart);
				entry["nameEnd"] = std::string(1, texture.nameEnd);
				entry["samplerState"] = texture.samplerState;
				entry["semantic"] = texture.semantic;

				const auto image = texture.semantic == zonetool::iw5::TS_WATER_MAP ? nullptr : texture.u.image.get();
				entry["image"] = image ? image->name.get() : "";
				if (image)
				{
					image::dump(image);
				}

				textures.push_back(entry);
			}

			info["textures"] = textures;

			auto constants = nlohmann::ordered_json::array();
			for (auto i = 0; i < asset->constantCount; i++)
			{
				const auto& constant = asset->constantTable.get()[i];
				nlohmann::ordered_json entry;
				entry["name"] = std::string(constant.name, strnlen(constant.name, sizeof(constant.name)));
				entry["nameHash"] = constant.nameHash;
				entry["literal"] = {constant.literal[0], constant.literal[1], constant.literal[2], constant.literal[3]};
				constants.push_back(entry);
			}

			info["constants"] = constants;

			const auto text = info.dump(4);
			auto file = filesystem::file("m3info/materials/" + source_name + ".json");
			file.open("wb");
			file.write(text.data(), text.size(), 1);
			file.close();
		}
	}
}
