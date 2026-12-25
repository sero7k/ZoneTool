#pragma once

#include "../include.hpp"

namespace zonetool::t7::converter::h1::gfxworld
{
	constexpr unsigned char no_lightmap = 31;

	struct world_surface
	{
		std::string material; // H1 name
		const Material* source_material{};
		std::optional<unsigned int> source_surface; // no value: volume decal, static model or sky
		std::optional<unsigned int> source_model;
		std::vector<unsigned int> source_decals;
		unsigned int brush_model{}; // 0: static world
		std::uint8_t decal_layer{};
		std::vector<target::GfxWorldVertex> vertices;
		std::vector<unsigned short> indices;
		bool casts_sun_shadow{};
		bool is_sunlit{true};
		bool is_sky{};
		unsigned char lightmap{no_lightmap};
		unsigned char reflection_probe{};
		std::vector<std::uint16_t> lights; // H1 indices, without the sun
		std::vector<std::uint16_t> baked_lights; // more than H1 draws on one surface
		std::uint16_t light_env{};
	};

	struct placed_model
	{
		const XModel* model;
		unsigned int source_instance;
		vec3_t origin;
		vec3_t axis[3];
		float scale;
		target::Bounds bounds;
		vec3_t lighting_origin;
		bool casts_shadow;
		bool is_sunlit{true};
		unsigned char reflection_probe;
		unsigned short lighting_flags; // one of STATIC_MODEL_FLAG_*_LIGHTING
		target::GfxStaticModelLighting lighting;
		std::vector<std::uint16_t> lights;
		std::uint16_t light_env{};
	};

	struct lightmap
	{
		std::string primary; // H1 image names
		std::string secondary;
	};

	struct sky
	{
		std::string image;
		unsigned char sampler_state;
	};

	struct world_build
	{
		const map_source& source;
		target::GfxWorld* world; // lightGrid and draw.reflectionProbe* belong to world_light, the arrays of surfaces and models come last
		utils::memory::allocator& allocator;
		std::vector<world_surface> surfaces;
		std::vector<placed_model> models; // one for each H1 static model
		std::vector<lightmap> lightmaps;
		std::optional<sky> sky_image; // build_sky also adds its surface with is_sky
	};

	std::uint32_t pack_unit_vector(const float* direction, std::uint32_t alpha);
	target::GfxWorldVertex make_vertex(const float* position, const float* uv, const float* normal, const float* tangent, float binormal_sign);
	std::vector<world_surface> make_surfaces(const map_source& source); // without the static models
	void dump(const map_source& source, std::vector<world_surface> surfaces);
}
