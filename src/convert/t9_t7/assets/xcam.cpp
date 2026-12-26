#include <std_include.hpp>
#include "xcam.hpp"

namespace zonetool::t9::converter::t7::xcam
{
	namespace
	{
		namespace target = zonetool::t7;

		target::XCamUnknown50 convert_track(const XCamTrack& source, const std::size_t index, utils::memory::allocator& allocator)
		{
			target::XCamUnknown50 track{};
			track.name = static_cast<scr_string_t>(zonetool::SL_GetString(std::format("cam{}", index + 1).data()));
			track.count = static_cast<std::uint32_t>(source.keyCount);
			const auto size = source.keyCount * sizeof(XCamKey);
			track.data = allocator.allocate_array<std::uint8_t>(size);
			std::memcpy(track.data, source.keys, size);
			std::memcpy(track.unknown18, &source.farZ, sizeof(track.unknown18));
			return track;
		}
	}

	void dump(const XCam* asset)
	{
		const auto name = xhash_name(asset->name);
		if (!asset->tracks || !asset->trackCount || std::ranges::any_of(std::span(asset->tracks, asset->trackCount), [](const XCamTrack& track) { return !track.keys; }))
		{
			ZONETOOL_WARNING("XCam \"%s\" is not converted: no keys", name.data());
			return;
		}

		if (!mark_written(target::ASSET_TYPE_XCAM, name))
		{
			return;
		}

		utils::memory::allocator allocator;
		auto* converted = allocator.allocate<target::XCam>();
		converted->name = allocator.duplicate_string(name);
		converted->unknown8 = allocator.duplicate_string("");
		std::memcpy(converted->unknown10, asset->flags, sizeof(converted->unknown10));
		converted->unknown50Count = static_cast<std::uint32_t>(asset->trackCount);
		converted->unknown58Count = static_cast<std::uint32_t>(asset->frameCount);
		converted->framerate = asset->framerate;
		std::ranges::copy(asset->rotation, converted->rotation);
		std::ranges::copy(asset->origin, converted->origin);
		converted->unknown50 = allocator.allocate_array<target::XCamUnknown50>(asset->trackCount);
		for (auto i = 0; i < asset->trackCount; i++)
		{
			converted->unknown50[i] = convert_track(asset->tracks[i], i, allocator);
		}

		write_asset(target::ASSET_TYPE_XCAM, converted, name);
	}
}
