#include <std_include.hpp>

#include "../include.hpp"
#include "particle_system.hpp"
#include "xanim.hpp"
#include "rig/xanim_retarget.hpp"

#include <h1/assets/xanim.hpp>

namespace zonetool::iw7::converter::h1::xanim
{
	namespace
	{
		std::unordered_set<std::string> dumped_anims;
		std::unordered_map<std::string, std::vector<notetrack_fx>> anim_notetrack_fx;

		void collect_notetrack_fx(const XAnimParts* asset)
		{
			if (!asset->notify || !asset->notifyCount || asset->framerate <= 0.0f || !asset->numframes)
			{
				return;
			}

			const auto duration = static_cast<float>(asset->numframes) / asset->framerate;
			std::vector<notetrack_fx> entries;
			for (auto i = 0u; i < asset->notifyCount; i++)
			{
				const auto* text = SL_ConvertToString(asset->notify[i].name);
				if (!text)
				{
					continue;
				}

				const auto parts = utils::string::split(text, ',');
				if (parts.size() < 3)
				{
					continue;
				}

				auto trim = [](std::string value)
				{
					const auto start = value.find_first_not_of(" \t\r\n");
					const auto end = value.find_last_not_of(" \t\r\n");
					return start == std::string::npos ? std::string{} : value.substr(start, end - start + 1);
				};

				if (trim(parts[0]) != "fx_playfxontag")
				{
					continue;
				}

				const auto fx = trim(parts[1]);
				const auto tag = trim(parts[2]);
				if (fx.empty() || tag.empty() || !particle_system::dump_used(fx))
				{
					continue;
				}

				entries.push_back({fx, tag, asset->notify[i].time * duration, duration});
			}

			if (!entries.empty())
			{
				std::ranges::sort(entries, {}, &notetrack_fx::time);
				anim_notetrack_fx.emplace(asset->name, std::move(entries));
			}
		}

		zonetool::h1::XAnimParts* convert(XAnimParts* asset, utils::memory::allocator& allocator)
		{
			const auto new_asset = allocator.allocate<zonetool::h1::XAnimParts>();
			new_asset->name = asset->name;
			new_asset->dataByteCount = asset->dataByteCount;
			new_asset->dataShortCount = asset->dataShortCount;
			new_asset->dataIntCount = asset->dataIntCount;
			new_asset->numframes = asset->numframes;
			new_asset->flags = asset->flags & (ANIM_LOOP | ANIM_DELTA | ANIM_DELTA_3D | ANIM_DEFAULT);
			std::memcpy(new_asset->boneCount, asset->boneCount, sizeof(asset->boneCount));
			new_asset->notifyCount = asset->notifyCount;
			new_asset->assetType = asset->assetType;
			new_asset->ikType = asset->ikType;
			new_asset->randomDataByteCount = asset->randomDataByteCount;
			new_asset->randomDataShortCount = asset->randomDataShortCount;
			new_asset->randomDataIntCount = asset->randomDataIntCount;
			new_asset->indexCount = asset->indexCount;
			new_asset->framerate = asset->framerate;
			new_asset->frequency = asset->frequency;
			new_asset->names = reinterpret_cast<zonetool::h1::scr_string_t*>(asset->names);
			new_asset->dataByte = asset->dataByte;
			new_asset->dataShort = asset->dataShort;
			new_asset->dataInt = asset->dataInt;
			new_asset->randomDataShort = asset->randomDataShort;
			new_asset->randomDataByte = reinterpret_cast<unsigned char*>(asset->randomDataByte);
			new_asset->randomDataInt = asset->randomDataInt;
			new_asset->indices.data = asset->indices.data;
			new_asset->notify = reinterpret_cast<zonetool::h1::XAnimNotifyInfo*>(asset->notify);
			new_asset->deltaPart = reinterpret_cast<zonetool::h1::XAnimDeltaPart*>(asset->deltaPart);
			return new_asset;
		}

		zonetool::h1::XAnimParts* convert_viewmodel(XAnimParts* asset, utils::memory::allocator& allocator)
		{
			const auto new_asset = convert(asset, allocator);
			try
			{
				xanim_retarget::retarget(asset, new_asset, allocator);
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("xanim \"%s\" keeps the iw7 arm bones: %s", asset->name, e.what());
			}

			return new_asset;
		}

		bool dump_anim(const std::string& name, zonetool::h1::XAnimParts* (*convert_anim)(XAnimParts*, utils::memory::allocator&))
		{
			if (dumped_anims.contains(name))
			{
				return true;
			}

			const auto asset = db_find_x_asset_header_safe(ASSET_TYPE_XANIMPARTS, name).parts;
			if (!asset || (!asset->numframes && !asset->names))
			{
				return false;
			}

			utils::memory::allocator allocator;
			collect_notetrack_fx(asset);
			zonetool::h1::xanim_parts::dump(convert_anim(asset, allocator));
			add_csv_row(zonetool::h1::type_to_string(zonetool::h1::ASSET_TYPE_XANIMPARTS), asset->name);
			dumped_anims.insert(name);
			return true;
		}
	}

	bool dump_used(const std::string& name)
	{
		return dump_anim(name, convert);
	}

	bool dump_viewmodel(const std::string& name)
	{
		return dump_anim(name, convert_viewmodel);
	}

	bool dump_layered(const std::string& name, const xanim_retarget::layered_anim& source)
	{
		if (dumped_anims.contains(name))
		{
			return true;
		}

		utils::memory::allocator allocator;
		const auto new_asset = convert_viewmodel(source.motion, allocator);
		new_asset->name = allocator.duplicate_string(name);
		try
		{
			if (!xanim_retarget::bake(source, new_asset, allocator))
			{
				return false;
			}
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("xanim \"%s\" is not baked: %s", name.data(), e.what());
			return false;
		}

		zonetool::h1::xanim_parts::dump(new_asset);
		add_csv_row(zonetool::h1::type_to_string(zonetool::h1::ASSET_TYPE_XANIMPARTS), new_asset->name);
		dumped_anims.insert(name);
		return true;
	}

	const std::vector<notetrack_fx>& get_notetrack_fx(const std::string& name)
	{
		static const std::vector<notetrack_fx> empty;
		const auto it = anim_notetrack_fx.find(name);
		return it != anim_notetrack_fx.end() ? it->second : empty;
	}
}
