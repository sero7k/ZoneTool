#pragma once

#include <random>

#include "light_cookies.hpp"
#include "world_lightmap.hpp"

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace light_fit
		{
			using vec3 = std::array<double, 3>;
			using triangle = std::array<vec3, 3>;

			struct bo3_light
			{
				const GfxConfig_Light* config = nullptr;
				const light_cookies::slice* cookie = nullptr;
				bool spot = false;
				vec3 origin{};
				vec3 apex{};
				vec3 axis{};
				vec3 half_tube{};
				double ortho = 0.0;
				double inner[2] = { 1.0, 1.0 };
				double outer[2] = { 1.0, 1.0 };
				double slope[2] = { 1.0, 1.0 };
				double widest_cone = 0.03;
			};

			struct iw7_light
			{
				vec3 origin{};
				double cos_outer = 0.5;
				double cos_inner = 0.9659;
				double radius = 1.0;
				double falloff = 0.2;
				double bulb_radius = 1.0;
				double power = 0.0;
				double error = 0.0;
				bool tube = false;
			};

			struct receiver
			{
				float mins[3] = {};
				float maxs[3] = {};
				std::vector<float> triangles;
				bool two_sided = false;
			};

			struct sample
			{
				vec3 position{};
				vec3 normal{};
				double area = 0.0;
				double target = 0.0;
				bool two_sided = false;
				bool in_air = false;
			};

			struct sample_view
			{
				double distance = 0.0;
				double facing = 0.0;
				double cone_cos = 1.0;
				bool visible = true;
			};

			struct sample_pool
			{
				std::vector<std::pair<std::uint64_t, sample>> samples; // the smallest keys, largest first
				double area = 0.0;

				void add(const sample& s, std::uint64_t key);
				std::vector<sample> take();
			};

			struct lit_region
			{
				double area = 0.0;
				double level = 0.0;
				double depth = 0.0;
				double threshold = 0.0;
			};

			struct emitter_offset
			{
				vec3 direction{};
				double distance = 0.0;
			};

			struct light_receivers
			{
				std::vector<sample> samples;
				std::vector<emitter_offset> offsets;
				lit_region lit{};
				vec3 origin{};
				double ortho = 0.0;
				double outer_tangent = 1.0;
				double inner_tangent = 1.0;
			};

			double cookie_level(const GfxConfig_Light& config, const light_cookies::slice& cookie, double x, double y);
			double level_in_air(const GfxConfig_Light& config, const vec3& p, const light_cookies::slice* cookie = nullptr);
			double level_behind(const GfxConfig_Light& config, const vec3& p, const vec3& normal, const world_lightmap::sun_blockers& blockers);

			class fitter
			{
			public:
				fitter(const GfxWorld* world, const std::vector<const GfxConfig_Light*>& lights);

				iw7_light fit(const GfxConfig_Light& light, const light_cookies::slice* cookie, double brightness, bool casts_shadow) const;
				light_receivers find_receivers(const GfxConfig_Light& light, const light_cookies::slice* cookie, double brightness) const;
				std::vector<sample_view> view_receivers(const GfxConfig_Light& light, const light_receivers& receivers, const vec3& origin,
					bool casts_shadow, double near_plane) const;
				double open_share(const vec3& from, const vec3& to) const; // of the way up to the first surface

			private:
				std::vector<sample> sample_surfaces(const bo3_light& light, double brightness) const;
				std::vector<sample> sample_air(const bo3_light& light, double brightness, double total_area) const;
				void apply_shadows(const bo3_light& light, std::vector<sample>& samples) const;
				std::vector<sample_view> view_samples(const bo3_light& light, const vec3& origin, bool casts_shadow, double near_plane,
					const std::vector<sample>& samples) const;

				std::vector<receiver> receivers_;
				std::optional<world_lightmap::sun_blockers> blockers_;
			};
		}
	}
}
