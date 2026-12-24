#pragma once

#include "placement.hpp"

namespace zonetool::t7::converter::h1::effects
{
	constexpr auto ambient_light_scale = 0.28209479f; // H1 lights a sprite with L0 itself (0x14062D0F0)

	class sprite_light
	{
	public:
		explicit sprite_light(const GfxWorld* world);
		~sprite_light();

		float scale(const FxElemDef* elem, const std::vector<placement>& places) const; // BO3 light / H1 light of its sprites

	private:
		struct impl;
		std::unique_ptr<impl> impl_;
	};
}
