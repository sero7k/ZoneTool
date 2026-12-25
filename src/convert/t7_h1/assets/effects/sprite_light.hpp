#pragma once

#include "placement.hpp"

namespace zonetool::t7::converter::h1::effects
{
	struct light_levels
	{
		double source;
		double target;
	};

	struct sprite_sample
	{
		std::array<float, 3> origin;
		float size;
		double weight;
	};

	constexpr auto ambient_light_scale = 0.28209479f; // H1 lights a sprite with L0 itself (0x14062D0F0)

	struct light_match
	{
		float scale; // BO3 light / H1 light of the sprites
		float level; // BO3 light in H1 units
		float worst; // the most that a sprite is too bright at one place
		std::array<float, 3> worst_place;
		float worst_level; // BO3 light there
	};

	std::vector<sprite_sample> sample_sprite(const FxElemDef* elem, const placement& place); // over its life

	class sprite_light
	{
	public:
		explicit sprite_light(const map_source& source);
		~sprite_light();

		light_match match(const FxElemDef* elem, const std::vector<placement>& places) const;

	private:
		struct impl;
		std::unique_ptr<impl> impl_;
	};
}
