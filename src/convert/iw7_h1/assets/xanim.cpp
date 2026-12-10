#include <std_include.hpp>
#include "../include.hpp"
#include "xanim.hpp"

#include <h1/assets/xanim.hpp>
#include <zone/script_strings.hpp>

namespace zonetool::iw7
{
	namespace converter::h1
	{
		namespace xanim
		{
			namespace
			{
				zonetool::h1::scr_string_t* convert_names(const zonetool::iw7::XAnimParts* asset, utils::memory::allocator& allocator)
				{
					const auto count = asset->boneCount[9];
					const auto names = allocator.allocate_array<zonetool::h1::scr_string_t>(count);
					std::memcpy(names, asset->names, sizeof(zonetool::h1::scr_string_t) * count);

					const auto weapon = SL_GetString("tag_weapon");
					const auto weapon_right = SL_GetString("tag_weapon_right");
					if (std::find(names, names + count, weapon) != names + count)
					{
						return names;
					}

					std::replace(names, names + count, static_cast<zonetool::h1::scr_string_t>(weapon_right),
						static_cast<zonetool::h1::scr_string_t>(weapon));
					return names;
				}
			}

			zonetool::h1::XAnimParts* convert(zonetool::iw7::XAnimParts* asset, utils::memory::allocator& allocator)
			{
				const auto new_asset = allocator.allocate<zonetool::h1::XAnimParts>();

				COPY_VALUE(name);
				COPY_VALUE(dataByteCount);
				COPY_VALUE(dataShortCount);
				COPY_VALUE(dataIntCount);
				new_asset->randomDataIntCount = asset->randomDataIntCount;
				COPY_VALUE(randomDataByteCount);
				COPY_VALUE(randomDataShortCount);
				COPY_VALUE(numframes);
				COPY_VALUE(flags);
				std::memcpy(new_asset->boneCount, asset->boneCount, sizeof(asset->boneCount));
				COPY_VALUE(notifyCount);
				COPY_VALUE(assetType);
				COPY_VALUE(ikType);
				COPY_VALUE(indexCount);
				COPY_VALUE(framerate);
				COPY_VALUE(frequency);

				if (asset->names)
				{
					new_asset->names = convert_names(asset, allocator);
				}

				new_asset->dataByte = asset->dataByte;
				new_asset->dataShort = asset->dataShort;
				new_asset->dataInt = asset->dataInt;
				new_asset->randomDataShort = asset->randomDataShort;
				new_asset->randomDataByte = reinterpret_cast<unsigned char*>(asset->randomDataByte);
				new_asset->randomDataInt = asset->randomDataInt;
				new_asset->indices.data = asset->indices.data;
				REINTERPRET_CAST_SAFE(notify);
				REINTERPRET_CAST_SAFE(deltaPart);

				return new_asset;
			}

			void dump(zonetool::iw7::XAnimParts* asset)
			{
				utils::memory::allocator allocator;
				zonetool::h1::xanim_parts::dump(convert(asset, allocator));
			}
		}
	}
}
