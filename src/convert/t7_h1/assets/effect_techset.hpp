#pragma once

#include "effect_shader.hpp"

#include "../include.hpp"

namespace zonetool::t7::converter::h1::effect_techset
{
	enum class kind
	{
		sprite,
		flare,
		distortion,
	};

	struct look
	{
		std::string stock;
		kind type;
		bool srgb_color;
		bool srgb_mask;
		bool mask;
		bool levels;
		bool dissolve;
		bool additive;
		bool reflection;
		std::uint32_t particles; // of a cloud, 0: all that H1 draws
		std::uint32_t drawn_particles;
		bool trail_fade;
	};

	struct texture
	{
		std::uint32_t name_hash;
		std::string image;
		std::uint8_t sampler_state;
	};

	struct values
	{
		std::string material;
		std::map<std::uint32_t, std::array<float, 4>> constants; // by name hash
		std::vector<texture> textures;
		std::uint8_t atlas_columns;
		std::uint8_t atlas_rows;
		bool frame_blend;
		bool reversed; // the images hold the frames backwards
		bool no_depth_test;
		bool two_sided;
	};

	constexpr std::uint32_t color_map = 0xA0AB1041;
	constexpr std::uint32_t emissive_map = 0x34614347;
	constexpr std::uint32_t normal_map = 0x59D30D0F;
	constexpr std::uint32_t specular_map = 0x34ECCCB3;
	constexpr std::uint32_t reflection_probe = 0x7D6E78D6;
	constexpr std::uint32_t reflection_parms = 0x5EF259AB;
	constexpr std::uint32_t feather_parms = 0x4D7EA234;
	constexpr std::uint32_t falloff_parms = 0xBDDE5CF5;
	constexpr std::uint32_t falloff_begin_color = 0x3D05A1F2;
	constexpr std::uint32_t falloff_end_color = 0x6B1DA6FA;
	constexpr std::uint32_t distortion_scale = 0xF37B6913;
	constexpr std::uint32_t effect_look = 0xE360B370;
	constexpr std::uint32_t effect_levels = 0x3F43A392;

	bool dump(const look& look, const values& values);
	void clear();
}
