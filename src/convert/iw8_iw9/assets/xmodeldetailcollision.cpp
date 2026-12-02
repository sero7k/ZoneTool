#include <std_include.hpp>

#include "../include.hpp"
#include "xmodeldetailcollision.hpp"
#include "havok.hpp"

namespace zonetool::iw8::converter::iw9::xmodeldetailcollision
{
	namespace
	{
		unsigned int hash_bone_name(const char* name)
		{
			auto hash = 0x811C9DC5u;
			for (; *name; name++)
			{
				hash ^= static_cast<std::uint8_t>(std::tolower(static_cast<unsigned char>(*name)));
				hash *= 0x1000193u;
			}

			return hash;
		}
	}

	void dump(XModelDetailCollision* asset)
	{
		const auto data = havok::convert_tagfile(std::string_view(asset->physicsLODData, asset->physicsLODDataSize), asset->name, havok::type_storage::compendium);
		if (!data)
		{
			return;
		}

		std::vector<unsigned int> names(asset->physicsLODDataNameCount);
		for (auto i = 0u; i < names.size(); i++)
		{
			names[i] = hash_bone_name(SL_ConvertToString(asset->physicsLODDataNames[i]));
		}

		std::string havok_data(*data);
		zonetool::iw9::XModelDetailCollision converted{};
		converted.name = zonetool::iw9::xhash_named(asset->name);
		converted.physicsLODDataSize = static_cast<unsigned int>(havok_data.size());
		converted.physicsLODData = havok_data.data();
		converted.physicsLODDataNameCount = static_cast<unsigned int>(names.size());
		converted.physicsLODDataNames = names.empty() ? nullptr : names.data();
		zonetool::iw9::xmodel_detail_collision::dump(&converted);

		add_csv_row("xmodeldetailcollision", asset->name);
	}
}
