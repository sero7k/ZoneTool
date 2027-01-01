#pragma once

#include "shader_join/cloud_shadow.hpp"
#include "shader_join/light_fade.hpp"

namespace zonetool::t7::converter::h1::shader_join
{
	struct light_slots
	{
		std::optional<std::uint32_t> color;
		std::optional<std::uint32_t> normal;
		std::optional<std::uint32_t> specular;
		std::optional<std::uint32_t> occlusion;
	};

	struct options
	{
		std::set<std::uint32_t> srgb_textures;
		std::optional<std::uint32_t> resolved_normal;
		std::optional<std::uint32_t> scene_depth;
		std::map<std::pair<std::uint32_t, std::uint32_t>, std::array<float, 4>> fixed_constants; // buffer slot, row
		std::set<std::uint32_t> zero_buffers;
		std::optional<std::pair<std::uint32_t, float>> script_value; // buffer slot, scriptVector0.x
		std::optional<std::uint32_t> weapon_buffer; // its weapon values follow the constants
		std::map<std::pair<std::uint32_t, std::uint32_t>, std::uint32_t> code_constants; // buffer slot, row to row of the code constant buffer
		std::set<std::uint32_t> bound_textures;
		std::set<std::uint32_t> bound_samplers;
		std::uint32_t targets = 7;
		bool decal = false;
		bool multiplies = false; // the decal darkens the color below it
		bool writes_normal = true;
		bool writes_gloss = true;
		bool writes_specular = true;
		bool bends_normal = false; // the decal scales the light below it
		bool single_light = false; // the pass adds one light
		bool writes_occlusion = true;
		bool map_probes = false; // the cubes of this map
		bool probe_fade = false; // the surface lies between two probes
		bool cloud_shadows = false; // the primary lightmap of this map has them
		std::optional<sun_cloud> model_cloud;
		std::uint32_t eye_row = 0; // of the code constant buffer, only for map_probes
		std::optional<light_rows> lights; // H1 leaves out the fade when a pass has several
		bool forward = false; // albedo and alpha, normal and gloss, specular and occlusion
		bool emission = false; // target 3, added to the light
		bool only_emission = false;
		bool no_fog = false;
		bool falloff = false;
		bool layer_uv = false; // of a scrolling layer below the surface
		bool script_pair = false; // two values that a script sets
		bool blend = false;
		bool scene_position = false; // the surface compares its depth with the scene
		bool own_lobes = false; // target 3: squared roughness and weight of the two lobes that reflect a light
		bool screen_reflection = false; // target 4
		bool transmission = false; // specular target holds the light color that passes through
		std::optional<std::pair<std::uint32_t, char>> glow_scale; // hdrScale: row, component
		bool alpha_scales_glow = false;
		bool alpha_holds_glow = false;
		bool specular_boost = false; // specular is above 1
		bool adds_glow = false;
		std::optional<std::uint32_t> scene_glow; // row of the code constant buffer that scales the least glow
		bool exposed_glow = false; // the scene scales the whole glow
		bool additive = false;
		bool over_gun = false; // the surface covers the material of the light shader
		std::optional<std::uint32_t> gun_normal; // textures of the surface that hold the gun's own maps
		std::optional<std::uint32_t> gun_gloss;
		std::optional<std::pair<std::uint32_t, std::uint32_t>> exposure; // relHDRExposure: buffer slot, row
		std::uint32_t constants_row = 0;
	};

	struct result
	{
		std::string bytecode;
		std::set<std::uint32_t> code_constants;
		std::map<std::uint32_t, std::uint32_t> textures;
		std::map<std::uint32_t, std::uint32_t> samplers;
		std::map<std::uint32_t, std::uint32_t> sampler_of_texture;
		std::uint32_t constants_row = 0;
		bool has_bo3_light = false;
		std::optional<std::uint32_t> fade_texture;
		std::optional<std::uint32_t> cloud_texture;
		bool shares_sampler = false; // H1 has 16
		std::uint32_t constants_rows = 0; // constants, exposure, then emission scale, its least relative scale, falloff scale and offset
	};

	constexpr std::uint32_t weapon_values_offset = 0xB0;
	constexpr std::uint32_t weapon_value_rows = 5;
	constexpr std::uint32_t probe_fade_rows = 12; // follow the other constants
	constexpr std::uint32_t code_buffer = 2;
	constexpr std::uint32_t material_buffer = 3;

	bool discards(const std::string& program);
	bool has_transmission(const std::string& program);

	result join(const std::string& surface, const std::string& light, const light_slots& slots, const options& opt);
}
