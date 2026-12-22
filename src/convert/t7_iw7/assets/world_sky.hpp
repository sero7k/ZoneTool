#pragma once

namespace zonetool::t7
{
	namespace converter::iw7::world_sky
	{
		struct sky
		{
			std::string material;
			std::string image;
			unsigned char sort_key = 0;
			unsigned char sampler_state = 0;
		};

		std::optional<sky> convert(const GfxWorld* asset);

		bool horizon_fog_baked();

		std::vector<std::uint8_t> surfaces(const zonetool::iw7::GfxWorld* world);
	}
}
