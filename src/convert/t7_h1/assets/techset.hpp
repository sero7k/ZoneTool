#pragma once

#include "shader_join.hpp"
#include "shader_join/vertex_wind.hpp"

#include <iw7_h1/include.hpp>
#include <iw7_h1/assets/techset.hpp>
#include <t7/surface_shader.hpp>

namespace zonetool::t7::converter::h1::techset
{
	constexpr std::uint32_t stock_constant_rows = 8;

	constexpr std::uint32_t fade_map = 0x46444250; // name hash of the second reflection cube
	constexpr std::uint32_t cloud_map = 0x434C4450; // of the clouds in front of the sun

	struct surface_texture
	{
		std::uint32_t slot;
		std::uint32_t name_hash;
	};

	struct code_constant
	{
		std::uint32_t slot;
		std::uint32_t row;
		std::uint16_t index;
	};

	struct surface
	{
		std::string program;
		std::uint32_t hash;
		std::vector<surface_texture> textures;
		std::set<std::uint32_t> srgb_textures;
		std::optional<std::uint32_t> resolved_normal;
		std::optional<std::uint32_t> scene_depth;
		std::optional<std::uint32_t> water_depth; // image slot of the H1 scene depth
		std::optional<std::uint32_t> screen_color; // image slot of the H1 screen reflections
		std::map<std::pair<std::uint32_t, std::uint32_t>, std::array<float, 4>> fixed_constants;
		std::set<std::uint32_t> zero_buffers;
		std::optional<std::pair<std::uint32_t, float>> script_value;
		std::optional<std::uint32_t> weapon_buffer;
		std::vector<code_constant> code_constants;
		std::optional<shader_join::vertex_wind> wind;
		std::uint32_t targets;
		bool decal;
		bool multiplies;
		bool writes_normal = true;
		bool writes_gloss = true;
		bool writes_specular = true;
		bool bends_normal;
		bool writes_occlusion = true;
		bool map_probes = false;
		bool probe_fade = false;
		bool cloud_shadows = false;
		std::optional<shader_join::sun_cloud> model_cloud;
		bool blend;
		bool forward;
		bool emission;
		bool only_emission;
		bool no_fog;
		bool falloff;
		bool layer_uv;
		bool script_pair;
		bool transmission;
		std::optional<std::pair<std::uint32_t, char>> glow_scale; // hdrScale: row, component
		bool alpha_scales_glow; // the blend state multiplies the color with alpha
		bool alpha_holds_glow; // alpha is final, else the glow raises it
		bool adds_glow;
		bool specular_boost;
		bool scene_glow; // the least glow follows the scene
		bool exposed_glow;
		bool alpha_test;
		bool model;
		bool over_gun; // a camo in the shader of a gun, for guns of other games
		std::optional<std::uint32_t> gun_normal;
		std::optional<std::uint32_t> gun_gloss;
	};

	struct converted
	{
		std::string name;
		std::string light;
		zonetool::h1::MaterialTechniqueSet* techset;
		const zonetool::h1::Material* stock;
		std::unordered_set<std::int32_t> joined;
		std::map<std::uint32_t, std::uint32_t> sampler_textures;
		std::uint32_t constant_rows;
		bool extra_row;
		bool takes_fade;
		bool takes_cloud;
	};

	zonetool::iw7::converter::h1::techset::stock_zones& get_zones();
	const converted* get(const surface& source);
	void dump_material(zonetool::h1::Material* material, const converted& techset);
	std::uint32_t count();
	void clear();
}
