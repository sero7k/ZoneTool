#include <std_include.hpp>

#include "../include.hpp"
#include "../color_space.hpp"
#include "../look.hpp"
#include "comworld.hpp"
#include "image.hpp"
#include "light_effects.hpp"

namespace zonetool::t9::converter::t7::comworld
{
	namespace
	{
		namespace target = zonetool::t7;

		const auto omni_reference_radius = 12.0f;

		bool is_omni(const ComPrimaryLight& light)
		{
			if (light.type == COM_PRIMARY_LIGHT_TYPE_AREA || light.isBoxed)
			{
				return false;
			}

			if (!light.coneEnabled)
			{
				return true;
			}

			return light.cosHalfFovOuter <= std::cos(std::numbers::pi_v<float> * 80.0f / 180.0f);
		}

		float get_emitter_area(const ComPrimaryLight& light) // area lights store radiance
		{
			return light.type == COM_PRIMARY_LIGHT_TYPE_AREA ? 4.0f * light.emitterSize[0] * light.emitterSize[1] : 1.0f;
		}

		float get_near_radius(const ComPrimaryLight& light) // BO3 light grows no more inside it (00439d68), like the light of an area
		{
			return light.type == COM_PRIMARY_LIGHT_TYPE_AREA ? std::max(std::sqrt(get_emitter_area(light) / std::numbers::pi_v<float>), omni_reference_radius) : omni_reference_radius;
		}

		float get_shadow_softness(const ComPrimaryLight& light, const float widest_tangent) // texels, the emitter seen from the range over a texel of a 512 map
		{
			const auto stock_softness = 3.0f; // Biodome, Nuk3town
			if (light.type != COM_PRIMARY_LIGHT_TYPE_AREA)
			{
				return stock_softness;
			}

			const auto emitter = std::sqrt(light.emitterSize[0] * light.emitterSize[1]);
			return std::clamp(emitter / light.radius * 256.0f / widest_tangent, stock_softness, 8.0f); // BO3 takes 8 samples
		}

		constexpr auto fixture_depth = 8.0f; // units, the housing of a lamp casts no shadow in T9

		bool has_shadow(const ComPrimaryLight& light)
		{
			const auto smallest_radius = 64.0f; // TODO: every T9 lamp has a shadow, stock BO3 leaves the small ones out
			return light.shadowMode && light.radius >= smallest_radius;
		}

		void set_omni_projection(target::GfxConfig_Light& light, const float reach) // equal to the casters (sub_141C4C390)
		{
			const auto near_plane = 1.0f;
			const auto far_plane = near_plane + reach;
			light.nonSunShadowTransform[0][0] = 1.0f;
			light.nonSunShadowTransform[1][1] = 1.0f;
			light.nonSunShadowTransform[2][2] = -near_plane / (far_plane - near_plane);
			light.nonSunShadowTransform[2][3] = 1.0f;
			light.nonSunShadowTransform[3][2] = near_plane * far_plane / (far_plane - near_plane);
		}

		void set_cull_bounds(target::GfxConfig_Light& light, const ComPrimaryLight& source, const float reach) // BO3 cuts the light at screen tiles there, so it has to be dark
		{
			const auto margin = 32.0f;
			for (auto i = 0; i < 3; i++)
			{
				const auto low = std::max(source.boundsMin[i] - margin, source.origin[i] - reach);
				const auto high = std::min(source.boundsMax[i] + margin, source.origin[i] + reach);
				light.wldCullMin[i] = low < high ? low : source.origin[i] - reach;
				light.wldCullMax[i] = low < high ? high : source.origin[i] + reach;
			}
		}

		target::ComPrimaryLight convert_omni(const ComPrimaryLight& source)
		{
			const auto reach = std::max(source.radius + std::max(source.apexOffset[0], 0.0f), 1.0f);
			const auto fade = std::clamp(source.fade > 0.0f ? source.fade : 64.0f / std::max(reach, 64.0f), 0.0f, 1.0f);
			const auto color_scale = std::isfinite(source.colorScale) && source.colorScale > 0.0f ? source.colorScale : 1.0f;
			const auto near_radius = get_near_radius(source);
			const auto intensity = color_scale * get_emitter_area(source) * light_unit_scale * get_look().direct_light / (near_radius * near_radius);

			target::ComPrimaryLight converted{};
			auto& light = converted.config;
			set_omni_projection(light, reach);
			light.type = target::LIGHT_TYPE_OMNI;
			const auto color = scene_to_target({source.color[0], source.color[1], source.color[2]});
			for (auto i = 0; i < 3; i++)
			{
				light.origin[i] = source.origin[i];
				light._color[i] = std::max(color[i] * intensity, 0.0f);
			}

			light.dAttenuation = near_radius;
			light.specScale = 1.0f;
			light.cut_off = reach;
			light.far_edge = std::clamp(1.0f - fade, 0.0f, 0.999f);
			light.shadowQuality = has_shadow(source) ? target::SHADOW_QUALITY_HARD : target::SHADOW_QUALITY_NONE;
			light.mShadowPenumbraRadius = get_shadow_softness(source, 1.0f);
			light.shadowUpdate = target::SHADOW_UPDATE_NEVER;
			light.cosHalfFov = std::numbers::sqrt2_v<float> / 2.0f;
			light.roundness = 0.5f;
			light.superellipse[0] = 0.75f;
			light.superellipse[1] = 1.0f;
			light.superellipse[2] = 0.75f;
			light.superellipse[3] = 1.0f;
			light.bulbRadius = 0.01f;
			light.bulbDirAndLength[0] = 1.0f;
			light.cullRadius = reach;
			light.mShadowResolutionScale = source.shadowMapSize >= 1024 ? target::SHADOW_DS_1_0X : target::SHADOW_DS_0_5X;
			light.lightStateMask = source.lightState > 0 && source.lightState < 4 ? 1u << source.lightState : 0xF;
			light.exploderFade = 1.0f;
			light.volumetricSampleCount = 8;
			light.volumetricIntensityScale = 1.0f;
			light.cookieTransform[0][0] = 0.5f;
			light.cookieTransform[0][3] = 0.5f;
			light.cookieTransform[1][1] = -0.5f;
			light.cookieTransform[1][3] = 0.5f;
			light.cookieScale[0] = 1.0f;
			light.cookieScale[1] = 1.0f;
			set_cull_bounds(light, source, reach);
			light.umbraId = -1; // culled by its box, not by a tome id (sub_141C9A750)
			return converted;
		}

		using vec3 = std::array<float, 3>;

		float dot(const vec3& a, const vec3& b)
		{
			return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		}

		vec3 cross(const vec3& a, const vec3& b)
		{
			return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
		}

		vec3 normalize(const vec3& v)
		{
			const auto length = std::max(std::sqrt(dot(v, v)), 1e-6f);
			return {v[0] / length, v[1] / length, v[2] / length};
		}

		struct spot_shape
		{
			vec3 forward;
			vec3 right;
			float near_distance;
			float far_distance;
			float near_ramp;
			float far_ramp;
			std::array<float, 2> tangents;
			std::array<float, 2> inner_scales;
			float strength = 1.0f;
			float apex_offset = 0.0f;
			vec3 middle{}; // of the lit box from the axis of the light
			bool is_rectangle = false;
			std::array<float, 2> widest{FLT_MAX, FLT_MAX}; // tangents
		};

		struct box_side
		{
			float distance; // from the origin of the light
			float ramp;
		};

		box_side get_box_side(const ComPrimaryLight& light, const int axis, const bool positive)
		{
			const auto* row = light.boxAxes[axis];
			const auto center = row[0] * light.boxCenter[0] + row[1] * light.boxCenter[1] + row[2] * light.boxCenter[2];
			return positive ? box_side{light.boxMax[axis] + light.boxMaxRamp[axis] - center, light.boxMaxRamp[axis]}
				: box_side{light.boxMin[axis] + light.boxMinRamp[axis] + center, light.boxMinRamp[axis]};
		}

		float get_range_on_axis(const ComPrimaryLight& light, const vec3& direction) // farthest box corner
		{
			auto range = 0.0f;
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto part = dot({light.boxAxes[axis][0], light.boxAxes[axis][1], light.boxAxes[axis][2]}, direction);
				range += std::abs(part) * get_box_side(light, axis, part > 0.0f).distance;
			}

			return range;
		}

		std::pair<float, float> get_cone_tangents(const float cos_outer, const float feather) // T9 ramp in cos squared, BO3 smoothstep in tan
		{
			const auto get_tangent = [&](const float weight)
			{
				const auto cosine = std::min(cos_outer + (1.0f - cos_outer) * feather * std::sqrt(weight), 0.99999f);
				return std::sqrt(1.0f - cosine * cosine) / cosine;
			};

			const auto smoothstep_at_low = 0.1958f; // smoothstep gives 0.1
			const auto range = (get_tangent(0.1f) - get_tangent(0.9f)) / (1.0f - 2.0f * smoothstep_at_low);
			const auto inner = get_tangent(0.9f) - smoothstep_at_low * range;
			const auto outer = inner + range;
			return {outer, inner};
		}

		spot_shape get_cone_shape(const ComPrimaryLight& light)
		{
			const auto back = normalize({light.dir[0], light.dir[1], light.dir[2]});
			const vec3 forward{-back[0], -back[1], -back[2]};
			const auto helper = std::abs(forward[2]) < 0.9f ? vec3{0.0f, 0.0f, 1.0f} : vec3{1.0f, 0.0f, 0.0f};
			const auto cos_outer = std::clamp(light.coneEnabled ? light.cosHalfFovOuter : 0.0f, 0.17f, 0.9999f);
			const auto feather = light.coneEnabled ? std::clamp(light.feather, 0.01f, 1.0f) : 0.01f;
			const auto [tan_outer, tan_inner] = get_cone_tangents(cos_outer, feather);
			const auto edge = light.type == COM_PRIMARY_LIGHT_TYPE_AREA ? std::clamp((cos_outer - 0.17f) / 0.33f, 0.0f, 1.0f) : 1.0f; // an area is dark along its plane
			const auto inner_scale = std::max(tan_inner / tan_outer * edge, 0.02f); // 0 gives NaN, a black light (00439d68)
			const auto reach = std::max(light.radius, 1.0f);
			const auto fade = std::clamp(light.fade > 0.0f ? light.fade : 64.0f / std::max(reach, 64.0f), 0.0f, 1.0f);
			return {forward, normalize(cross(forward, helper)), 0.0f, reach, 0.0f, fade * reach, {tan_outer, tan_outer}, {inner_scale, inner_scale}, 1.0f, std::max(light.apexOffset[0], 0.0f)};
		}

		float smoothstep(const float value)
		{
			const auto t = std::clamp(value, 0.0f, 1.0f);
			return t * t * (3.0f - 2.0f * t);
		}

		struct range_sample
		{
			float depth; // share of the range
			float tangent;
			float light;
			float weight;
		};

		std::vector<range_sample> get_range_samples(const ComPrimaryLight& light, const float fade) // T9 fades with the squared distance (0066_19ABC)
		{
			const auto depths = 14;
			const auto angles = 48;
			const auto cos_outer = light.coneEnabled ? light.cosHalfFovOuter : 0.0f;
			const auto feather = std::max(light.feather, 0.01f);
			const auto inner = 1.0f - fade;
			std::vector<range_sample> samples;
			for (auto i = 0; i < depths; i++)
			{
				const auto depth = 0.2f + 0.7f * (static_cast<float>(i) + 0.5f) / depths;
				for (auto k = 0; k < angles; k++)
				{
					const auto angle = (static_cast<float>(k) + 0.5f) / angles * std::numbers::pi_v<float> * 80.0f / 180.0f;
					const auto cosine = std::cos(angle);
					const auto distance = depth / cosine;
					const auto cone = light.coneEnabled ? std::clamp((cosine - cos_outer) / ((1.0f - cos_outer) * feather), 0.0f, 1.0f) : 1.0f;
					const auto emitter = light.type == COM_PRIMARY_LIGHT_TYPE_AREA ? cosine : 1.0f;
					const auto value = cone * cone * emitter * smoothstep((1.0f - distance * distance) / std::max(1.0f - inner * inner, 0.001f));
					samples.push_back({depth, std::tan(angle), std::sqrt(value), std::sin(angle) / (distance * distance)});
				}
			}

			return samples;
		}

		template <typename Function>
		float find_lowest(std::array<float, 5>& values, std::array<float, 5> steps, const std::array<float, 5>& lowest, const std::array<float, 5>& highest, const Function& get_error)
		{
			auto error = get_error(values);
			while (steps[0] > 0.01f)
			{
				auto improved = false;
				for (auto i = 0; i < 5; i++)
				{
					for (const auto side : {1.0f, -1.0f})
					{
						auto next = values;
						next[i] = std::clamp(next[i] + side * steps[i], lowest[i], highest[i]);
						if (const auto next_error = get_error(next); next_error < error)
						{
							error = next_error;
							values = next;
							improved = true;
							break;
						}
					}
				}

				if (!improved)
				{
					std::ranges::transform(steps, steps.begin(), [](const float step) { return step * 0.5f; });
				}
			}

			return error;
		}

		void fit_range(spot_shape& shape, const ComPrimaryLight& light) // BO3 fades along the axis (00439d68), a wide lamp would reach far past its range
		{
			const auto reach = shape.far_distance;
			const auto samples = get_range_samples(light, shape.far_ramp / reach);
			const std::array<float, 5> lowest{0.1f, 0.02f, 0.6f, 0.1f, 0.4f};
			const std::array<float, 5> highest{6.0f, 0.98f, 1.2f, 1.2f, 1.3f};
			std::array<float, 5> values{shape.tangents[0], shape.inner_scales[0], 1.0f, shape.far_ramp / reach, 1.0f}; // tangent, inner scale, far end, ramp, strength
			const auto get_error = [&](const std::array<float, 5>& v)
			{
				auto error = 0.0f;
				for (const auto& sample : samples)
				{
					const auto cone = smoothstep((1.0f - sample.tangent / v[0]) / (1.0f - v[1]));
					const auto value = v[4] * cone * smoothstep((v[2] - sample.depth) / v[3]);
					const auto difference = std::sqrt(value) - sample.light;
					error += difference * difference * sample.weight;
				}

				return error;
			};

			find_lowest(values, {0.2f, 0.2f, 0.1f, 0.2f, 0.2f}, lowest, highest, get_error);
			shape.tangents = {values[0], values[0]};
			shape.inner_scales = {values[1], values[1]};
			shape.far_distance = values[2] * reach;
			shape.far_ramp = values[3] * reach;
			shape.strength = values[4];
			if (light.type == COM_PRIMARY_LIGHT_TYPE_AREA)
			{
				shape.near_ramp = 0.5f * std::sqrt(light.emitterSize[0] * light.emitterSize[1]); // an area gives no light beside itself
			}
		}

		float get_emitter_share(const ComPrimaryLight& light) // a T9 area falls with the cosine at its plane (0066_19ABC), a BO3 spot does not (00439d68)
		{
			const auto shape = get_cone_shape(light);
			const auto cos_outer = light.coneEnabled ? light.cosHalfFovOuter : 0.0f;
			const auto feather = std::max(light.feather, 0.01f);
			auto source_sum = 0.0f;
			auto target_sum = 0.0f;
			for (auto i = 0; i < 256; i++)
			{
				const auto angle = (static_cast<float>(i) + 0.5f) / 256.0f * std::numbers::pi_v<float> / 2.0f;
				const auto ramp = light.coneEnabled ? std::clamp((std::cos(angle) - cos_outer) / ((1.0f - cos_outer) * feather), 0.0f, 1.0f) : 1.0f;
				source_sum += ramp * ramp * std::cos(angle) * std::sin(angle);
				target_sum += smoothstep((1.0f - std::tan(angle) / shape.tangents[0]) / (1.0f - shape.inner_scales[0])) * std::sin(angle);
			}

			return target_sum > 0.0f ? std::min(source_sum / target_sum, 1.0f) : 1.0f;
		}

		vec3 get_box_corner(const ComPrimaryLight& light, const int corner) // from the origin of the light
		{
			vec3 point{};
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto positive = (corner >> axis & 1) != 0;
				const auto distance = get_box_side(light, axis, positive).distance * (positive ? 1.0f : -1.0f);
				for (auto i = 0; i < 3; i++)
				{
					point[i] += light.boxAxes[axis][i] * distance;
				}
			}

			return point;
		}

		struct box_outline // seen from the apex of the cone, in tangents
		{
			vec3 right;
			std::array<float, 2> low;
			std::array<float, 2> high;
		};

		std::optional<box_outline> get_box_outline(const ComPrimaryLight& light, const spot_shape& shape)
		{
			const auto turns = 45;
			const auto widest = shape.tangents[0];
			const auto up = cross(shape.right, shape.forward);
			std::optional<box_outline> smallest;
			auto smallest_area = 4.0f * widest * widest;
			for (auto turn = 0; turn < turns; turn++)
			{
				const auto angle = static_cast<float>(turn) / turns * std::numbers::pi_v<float> / 2.0f;
				vec3 right{};
				for (auto i = 0; i < 3; i++)
				{
					right[i] = shape.right[i] * std::cos(angle) + up[i] * std::sin(angle);
				}

				const vec3 sides[2]{right, cross(right, shape.forward)};
				box_outline outline{right, {widest, widest}, {-widest, -widest}};
				for (auto corner = 0; corner < 8; corner++)
				{
					const auto point = get_box_corner(light, corner);
					const auto depth = dot(point, shape.forward) + shape.apex_offset;
					if (depth < 1.0f) // the apex is in the box
					{
						return {};
					}

					for (auto i = 0; i < 2; i++)
					{
						const auto tangent = std::clamp(dot(point, sides[i]) / depth, -widest, widest);
						outline.low[i] = std::min(outline.low[i], tangent);
						outline.high[i] = std::max(outline.high[i], tangent);
					}
				}

				const auto area = (outline.high[0] - outline.low[0]) * (outline.high[1] - outline.low[1]);
				if (area < smallest_area)
				{
					smallest_area = area;
					smallest = outline;
				}
			}

			return smallest;
		}

		void cut_to_box(spot_shape& shape, const ComPrimaryLight& light) // T9 cuts the cone at the box (0066_19ABC)
		{
			const auto outline = get_box_outline(light, shape);
			if (!outline)
			{
				return;
			}

			auto ramp = std::numeric_limits<float>::max();
			for (auto side = 0; side < 6; side++)
			{
				ramp = std::min(ramp, get_box_side(light, side / 2, side % 2 == 0).ramp);
			}

			const auto depth = (shape.near_distance + shape.far_distance) * 0.5f + shape.apex_offset;
			std::array<float, 2> tangents{};
			for (auto i = 0; i < 2; i++)
			{
				tangents[i] = std::max({std::abs(outline->low[i]), std::abs(outline->high[i]), 0.1f / depth});
			}

			if (tangents[0] * tangents[1] > 0.7f * shape.tangents[0] * shape.tangents[1]) // the circle is the smaller one
			{
				return;
			}

			for (auto i = 0; i < 2; i++)
			{
				const auto cone_edge = shape.tangents[i] * shape.inner_scales[i];
				const auto box_edge = tangents[i] - ramp / depth;
				shape.inner_scales[i] = std::clamp(std::min(cone_edge, box_edge) / tangents[i], 0.02f, 0.999f);
			}

			shape.right = outline->right;
			shape.tangents = tangents;
			shape.is_rectangle = true;
		}

		spot_shape get_boxed_shape(const ComPrimaryLight& light)
		{
			auto shape = get_cone_shape(light);
			const vec3 back{-shape.forward[0], -shape.forward[1], -shape.forward[2]};
			std::array<float, 3> aligned{};
			for (auto axis = 0; axis < 3; axis++)
			{
				aligned[axis] = dot({light.boxAxes[axis][0], light.boxAxes[axis][1], light.boxAxes[axis][2]}, back);
			}

			const auto depth_axis = static_cast<int>(std::ranges::max_element(aligned, {}, [](const float v) { return std::abs(v); }) - aligned.begin());
			const auto side = aligned[depth_axis] > 0.0f ? 1.0f : -1.0f;
			const auto near_side = get_box_side(light, depth_axis, side > 0.0f);
			const auto far_side = get_box_side(light, depth_axis, side < 0.0f);
			shape.near_ramp = near_side.ramp;
			shape.far_ramp = far_side.ramp;

			const auto half_angle = std::atan(shape.tangents[0]);
			const auto offset_angle = std::acos(std::min(std::abs(aligned[depth_axis]), 1.0f));
			if (offset_angle > half_angle * 0.4f) // the box is not along the cone, its corners give the range
			{
				shape.near_distance = std::max(-get_range_on_axis(light, back), 0.0f);
				shape.far_distance = std::max(get_range_on_axis(light, shape.forward), shape.near_distance + 1.0f);
				cut_to_box(shape, light);
				return shape;
			}

			const auto* row = light.boxAxes[depth_axis];
			shape.forward = {-side * row[0], -side * row[1], -side * row[2]};
			shape.near_distance = std::max(-near_side.distance, 0.0f);
			shape.far_distance = std::max(far_side.distance, shape.near_distance + 1.0f);
			const auto* first = light.boxAxes[(depth_axis + 1) % 3];
			shape.right = {first[0], first[1], first[2]};
			const auto widest = std::tan(std::min(half_angle + offset_angle, std::numbers::pi_v<float> * 80.0f / 180.0f));
			const auto apex_offset = has_shadow(light) ? 0.0f : std::max(light.apexOffset[0], 0.0f);
			const auto middle = (shape.near_distance + shape.far_distance) * 0.5f + apex_offset;
			for (auto i = 0; i < 2; i++)
			{
				const auto axis = (depth_axis + 1 + i) % 3;
				const auto low = get_box_side(light, axis, false);
				const auto high = get_box_side(light, axis, true);
				const auto outer = std::max(low.distance, high.distance);
				const auto ramp = std::min(low.ramp, high.ramp);
				shape.tangents[i] = widest;
				const auto is_wall = ramp <= 8.0f && has_shadow(light); // the wall stops the light
				if (!is_wall && outer > 0.0f && outer / middle < widest)
				{
					shape.tangents[i] = outer / middle;
					shape.inner_scales[i] = std::clamp((outer - ramp) / outer, 0.0f, 0.999f);
				}
				else if (const auto start = shape.near_distance + shape.apex_offset; is_wall && outer > 0.0f && outer < widest * start) // the box ends at the lamp too, its own wall stays dark
				{
					shape.widest[i] = outer / start;
					shape.tangents[i] = shape.widest[i];
					shape.inner_scales[i] = std::clamp(widest * shape.inner_scales[i] / shape.widest[i], 0.0f, std::max((outer - ramp) / outer, 0.0f));
				}
			}

			return shape;
		}

		struct box_sample
		{
			float x; // tangents
			float y;
			float range_ramp; // of the near and the far end
			float light;
			float weight;
		};

		std::vector<box_sample> get_box_samples(const ComPrimaryLight& light, const spot_shape& shape)
		{
			const auto columns = 20;
			const auto depths = 8;
			const auto apex_offset = std::max(light.apexOffset[0], 0.0f);
			const auto widest = std::atan(std::max(shape.tangents[0], shape.tangents[1]) * 1.1f);
			const auto cone_forward = get_cone_shape(light).forward;
			const auto up = cross(shape.right, shape.forward);
			std::vector<box_sample> samples;
			for (auto i = 0; i < columns * columns * depths; i++)
			{
				const auto x = std::tan(((i % columns + 0.5f) * 2.0f / columns - 1.0f) * widest);
				const auto y = std::tan(((i / columns % columns + 0.5f) * 2.0f / columns - 1.0f) * widest);
				const auto z = shape.near_distance + (shape.far_distance - shape.near_distance) * (i / columns / columns + 0.5f) / depths;
				vec3 point{};
				for (auto axis = 0; axis < 3; axis++)
				{
					point[axis] = shape.forward[axis] * z + (shape.right[axis] * x + up[axis] * y) * (z + apex_offset);
				}

				auto value = 1.0f;
				auto is_behind_wall = false;
				for (auto side = 0; side < 6; side++)
				{
					const auto positive = side % 2 == 0;
					const auto edge = get_box_side(light, side / 2, positive);
					const auto* row = light.boxAxes[side / 2];
					const auto distance = dot({row[0], row[1], row[2]}, point) * (positive ? 1.0f : -1.0f);
					is_behind_wall |= edge.ramp <= 8.0f && distance > edge.distance;
					value *= std::clamp((edge.distance - distance) / std::max(edge.ramp, 0.001f), 0.0f, 1.0f);
				}

				if (is_behind_wall)
				{
					continue;
				}

				const vec3 from_apex{point[0] + cone_forward[0] * apex_offset, point[1] + cone_forward[1] * apex_offset, point[2] + cone_forward[2] * apex_offset};
				const auto cosine = dot(normalize(from_apex), cone_forward);
				const auto cos_outer = light.coneEnabled ? light.cosHalfFovOuter : 0.0f;
				const auto cone = light.coneEnabled ? std::clamp((cosine - cos_outer) / ((1.0f - cos_outer) * std::max(light.feather, 0.01f)), 0.0f, 1.0f) : 1.0f;
				const auto emitter = light.type == COM_PRIMARY_LIGHT_TYPE_AREA ? std::max(cosine, 0.0f) : 1.0f;
				const auto near_part = shape.near_distance > 0.0f && shape.near_ramp > 0.0f ? smoothstep((z - shape.near_distance) / shape.near_ramp) : 1.0f;
				const auto far_part = smoothstep((shape.far_distance - z) / std::max(shape.far_ramp, 0.001f));
				samples.push_back({std::abs(x), std::abs(y), near_part * far_part, std::sqrt(value * cone * cone * emitter), std::pow(1.0f + x * x + y * y, -1.5f)});
			}

			return samples;
		}

		void fit_box(spot_shape& shape, const ComPrimaryLight& light) // T9 multiplies cone and box (0066_19ABC), BO3 has one ramp
		{
			const auto samples = get_box_samples(light, shape);
			const auto widest = std::max(shape.tangents[0], shape.tangents[1]);
			std::array<float, 5> values{shape.tangents[0], shape.tangents[1], std::clamp(shape.inner_scales[0], 0.02f, 0.98f), std::clamp(shape.inner_scales[1], 0.02f, 0.98f), shape.strength};
			const std::array<float, 5> highest{std::min(widest, shape.widest[0]), std::min(widest, shape.widest[1]), 0.98f, 0.98f, shape.strength * 1.2f};
			const std::array<float, 5> lowest{std::min(highest[0], 0.1f), std::min(highest[1], 0.1f), 0.02f, 0.02f, shape.strength * 0.7f};
			auto total = 0.0f;
			for (const auto& sample : samples)
			{
				total += sample.light * sample.light * sample.weight;
			}

			const auto error = find_lowest(values, {0.4f, 0.4f, 0.2f, 0.2f, 0.1f}, lowest, highest, [&](const std::array<float, 5>& v)
			{
				auto sum = 0.0f;
				for (const auto& sample : samples)
				{
					const auto outer = 1.0f / std::max(std::hypot(sample.x / v[0], sample.y / v[1]), 0.000001f);
					const auto inner = 1.0f / std::max(std::hypot(sample.x / (v[0] * v[2]), sample.y / (v[1] * v[3])), 0.000001f);
					const auto value = v[4] * sample.range_ramp * smoothstep((outer - 1.0f) / std::max(outer - inner, 0.000001f));
					const auto difference = std::sqrt(value) - sample.light;
					sum += difference * difference * sample.weight;
				}

				return sum;
			});

			if (error > total * 0.5f) // the box leaves only a slice of the cone
			{
				return;
			}

			shape.tangents = {values[0], values[1]};
			shape.inner_scales = {values[2], values[3]};
			shape.strength = values[4];
		}

		vec3 get_box_middle(const ComPrimaryLight& light, const vec3& forward)
		{
			vec3 middle{};
			for (auto axis = 0; axis < 3; axis++)
			{
				const auto* row = light.boxAxes[axis];
				if (std::abs(dot({row[0], row[1], row[2]}, forward)) > 0.1f)
				{
					continue;
				}

				const auto shift = (get_box_side(light, axis, true).distance - get_box_side(light, axis, false).distance) * 0.5f;
				for (auto i = 0; i < 3; i++)
				{
					middle[i] += row[i] * shift;
				}
			}

			return middle;
		}

		float get_area_light(const ComPrimaryLight& light, const spot_shape& shape, const vec3& point) // share of radiance x area
		{
			const auto patches = 8;
			const auto side = std::abs(shape.forward[2]) < 0.9f ? normalize(cross(shape.forward, {0.0f, 0.0f, 1.0f})) : vec3{1.0f, 0.0f, 0.0f};
			const auto top = cross(side, shape.forward);
			const auto distance = std::max(std::sqrt(dot(point, point)), 0.1f);
			auto sum = 0.0f;
			for (auto i = 0; i < patches * patches; i++)
			{
				const auto x = ((i % patches + 0.5f) * 2.0f / patches - 1.0f) * light.emitterSize[0];
				const auto y = ((i / patches + 0.5f) * 2.0f / patches - 1.0f) * light.emitterSize[1];
				const vec3 offset{point[0] - side[0] * x - top[0] * y, point[1] - side[1] * x - top[1] * y, point[2] - side[2] * x - top[2] * y};
				const auto square = std::max(dot(offset, offset), 1.0f);
				sum += std::max(dot(offset, shape.forward), 0.0f) * std::max(dot(offset, point) / distance, 0.0f) / (square * square);
			}

			const auto apex_offset = std::max(light.apexOffset[0], 0.0f);
			const vec3 from_apex{point[0] + shape.forward[0] * apex_offset, point[1] + shape.forward[1] * apex_offset, point[2] + shape.forward[2] * apex_offset};
			const auto cosine = dot(from_apex, shape.forward) / std::sqrt(dot(from_apex, from_apex));
			const auto cone = light.coneEnabled ? std::clamp((cosine - light.cosHalfFovOuter) / ((1.0f - light.cosHalfFovOuter) * std::max(light.feather, 0.01f)), 0.0f, 1.0f) : 1.0f;
			return sum / (patches * patches) * cone * cone;
		}

		bool is_box_filling(const ComPrimaryLight& light) // small area lamps that shine along an axis of their box
		{
			return light.type == COM_PRIMARY_LIGHT_TYPE_AREA && light.isBoxed && !has_shadow(light) && dot(get_cone_shape(light).forward, get_boxed_shape(light).forward) > 0.999f;
		}

		void fill_box(spot_shape& shape, const ComPrimaryLight& light) // a rectangle over the T9 box, its middle can lie beside the lamp
		{
			const auto softness = 0.3f;
			shape.is_rectangle = true;
			const auto depth = shape.far_distance - shape.near_distance;
			shape.apex_offset = std::max(depth, shape.apex_offset);
			shape.middle = get_box_middle(light, shape.forward);
			const auto middle_depth = (shape.near_distance + shape.far_distance) * 0.5f + shape.apex_offset;
			const vec3 sides[2]{shape.right, cross(shape.right, shape.forward)};
			std::array<float, 2> halves{};
			for (auto i = 0; i < 2; i++)
			{
				auto ramp = 0.0f;
				for (auto axis = 0; axis < 3; axis++)
				{
					if (std::abs(dot({light.boxAxes[axis][0], light.boxAxes[axis][1], light.boxAxes[axis][2]}, sides[i])) > 0.9f)
					{
						const auto low = get_box_side(light, axis, false);
						const auto high = get_box_side(light, axis, true);
						halves[i] = std::max((low.distance + high.distance) * 0.5f, 0.1f);
						ramp = std::min(low.ramp, high.ramp);
					}
				}

				shape.tangents[i] = halves[i] / middle_depth;
				shape.inner_scales[i] = std::clamp((halves[i] - ramp) / halves[i] - softness, 0.0f, 0.999f);
			}

			const auto near_radius = get_near_radius(light);
			const auto samples = 6;
			auto target_sum = 0.0f;
			auto mixed_sum = 0.0f;
			for (auto i = 0; i < samples * samples * samples; i++)
			{
				const auto x = (i % samples + 0.5f) * 2.0f / samples - 1.0f;
				const auto y = (i / samples % samples + 0.5f) * 2.0f / samples - 1.0f;
				const auto z = shape.near_distance + depth * (i / samples / samples + 0.5f) / samples;
				vec3 point{};
				for (auto axis = 0; axis < 3; axis++)
				{
					point[axis] = shape.middle[axis] + sides[0][axis] * x * halves[0] + sides[1][axis] * y * halves[1] + shape.forward[axis] * z;
				}

				const auto widening = middle_depth / (z + shape.apex_offset);
				const auto edge = smoothstep((1.0f - std::abs(x) * widening) / (1.0f - shape.inner_scales[0])) * smoothstep((1.0f - std::abs(y) * widening) / (1.0f - shape.inner_scales[1]));
				const auto square = dot(point, point);
				const vec3 from_apex{point[0] + shape.forward[0] * shape.apex_offset, point[1] + shape.forward[1] * shape.apex_offset, point[2] + shape.forward[2] * shape.apex_offset};
				const auto facing = dot(from_apex, point) / std::sqrt(std::max(dot(from_apex, from_apex) * square, 0.001f));
				const auto value = edge * std::max(facing, 0.0f) / std::max(square, near_radius * near_radius);
				target_sum += value;
				mixed_sum += std::sqrt(value * get_area_light(light, shape, point));
			}

			shape.strength = target_sum > 0.0f ? mixed_sum / target_sum * mixed_sum / target_sum : 0.0f;
		}

		void set_cookie(target::ComPrimaryLight& converted, const ComPrimaryLight& source, spot_shape& shape)
		{
			if (source.type == COM_PRIMARY_LIGHT_TYPE_AREA && source.cookieName[0]) // lit by the mean colour of the picture (0066_19ABC)
			{
				const auto average = image::get_cookie_average(source.cookieName);
				for (auto i = 0; i < 3; i++)
				{
					converted.config._color[i] *= average[i];
				}

				return;
			}

			converted.cookieIndex = source.cookieName[0] ? static_cast<int>(image::add_cookie(source.cookieName)) : 0;
			if (!converted.cookieIndex)
			{
				return;
			}

			const vec3 column_x{source.projection[0], source.projection[4], source.projection[8]};
			const vec3 column_y{source.projection[1], source.projection[5], source.projection[9]};
			const auto along = dot(column_x, shape.forward);
			const auto source_right = normalize({column_x[0] - shape.forward[0] * along, column_x[1] - shape.forward[1] * along, column_x[2] - shape.forward[2] * along});
			const auto has_projection = dot(column_y, cross(source_right, shape.forward)) > 0.0f; // the identity without a shadow

			auto angle = 0.0f;
			if (shape.tangents[0] == shape.tangents[1] && shape.inner_scales[0] == shape.inner_scales[1])
			{
				shape.right = source_right;
			}
			else
			{
				if (const auto up = cross(shape.right, shape.forward); std::abs(dot(up, source_right)) > std::abs(dot(shape.right, source_right)))
				{
					shape.right = up;
					std::swap(shape.tangents[0], shape.tangents[1]);
					std::swap(shape.inner_scales[0], shape.inner_scales[1]);
				}

				if (dot(shape.right, source_right) < 0.0f)
				{
					shape.right = {-shape.right[0], -shape.right[1], -shape.right[2]};
				}

				angle = std::atan2(dot(source_right, cross(shape.right, shape.forward)), dot(source_right, shape.right));
			}

			auto& light = converted.config;
			std::memcpy(light.cookieTransform, source.cookieTransform, sizeof(light.cookieTransform));
			std::memcpy(light.lightDefName, source.cookieName, sizeof(light.lightDefName));
			light.cookieAngle = source.cookieAngle + angle;
			light.cookieRotation = source.cookieRotation;
			light.cookieScale[0] = source.cookieScale[0] * (has_projection ? shape.tangents[0] * std::sqrt(dot(column_x, column_x)) : 1.0f);
			light.cookieScale[1] = source.cookieScale[1] * (has_projection ? shape.tangents[1] * std::sqrt(dot(column_y, column_y)) : 1.0f);
			std::ranges::copy(source.cookieScroll, light.cookieScroll);
			std::ranges::copy(source.cookieOffset, light.cookieOffset);
		}

		void set_boxed_cull_bounds(target::GfxConfig_Light& light, const ComPrimaryLight& source, const spot_shape& shape, const vec3& up)
		{
			set_cull_bounds(light, source, std::numeric_limits<float>::max());
			for (auto corner = 0; corner < 8; corner++)
			{
				const auto depth = corner & 1 ? shape.far_distance : shape.near_distance;
				const auto x = (corner & 2 ? 1.0f : -1.0f) * shape.tangents[0] * (depth + shape.apex_offset);
				const auto y = (corner & 4 ? 1.0f : -1.0f) * shape.tangents[1] * (depth + shape.apex_offset);
				for (auto i = 0; i < 3; i++)
				{
					const auto value = source.origin[i] + shape.middle[i] + shape.forward[i] * depth + shape.right[i] * x + up[i] * y;
					light.wldCullMin[i] = std::min(light.wldCullMin[i], value);
					light.wldCullMax[i] = std::max(light.wldCullMax[i], value);
				}
			}
		}

		ComPrimaryLight center_in_box(const ComPrimaryLight& source) // without a shadow only the cone keeps the light in its box
		{
			auto light = source;
			const auto middle = get_box_middle(source, get_boxed_shape(source).forward);
			for (auto i = 0; i < 3; i++)
			{
				light.origin[i] += middle[i];
				light.boxCenter[i] += middle[i];
			}

			return light;
		}

		float get_spot_rotation(const vec3& forward, const vec3& right) // from the level right axis, 543 of 543 stock spots
		{
			const auto yaw = forward[0] != 0.0f || forward[1] != 0.0f ? std::atan2(forward[1], forward[0]) : 0.0f;
			const vec3 level_right{std::sin(yaw), -std::cos(yaw), 0.0f};
			return std::atan2(dot(right, cross(level_right, forward)), dot(right, level_right));
		}

		target::ComPrimaryLight convert_spot(const ComPrimaryLight& source)
		{
			auto converted = convert_omni(source);
			auto& light = converted.config;

			auto shape = source.isBoxed ? get_boxed_shape(source) : get_cone_shape(source);
			if (!source.isBoxed)
			{
				fit_range(shape, source);
			}
			else if (is_box_filling(source))
			{
				fill_box(shape, source);
			}
			else
			{
				shape.strength = source.type == COM_PRIMARY_LIGHT_TYPE_AREA ? get_emitter_share(source) : 1.0f;
				if (has_shadow(source) && !shape.is_rectangle)
				{
					fit_box(shape, source);
				}
			}

			std::ranges::transform(light._color, light._color, [&](const float value) { return value * shape.strength; });
			set_cookie(converted, source, shape);
			if (has_shadow(source) && source.shadowNear > shape.near_distance && source.shadowNear < fixture_depth) // BO3 draws its casters from the start of the light
			{
				shape.near_ramp = std::max(shape.near_ramp - (source.shadowNear - shape.near_distance), 0.0f);
				shape.near_distance = source.shadowNear;
				shape.far_distance = std::max(shape.far_distance, shape.near_distance + 1.0f);
			}

			const auto& forward = shape.forward;
			const auto up = cross(shape.right, forward);
			const auto apex_offset = shape.apex_offset;
			const auto range = shape.far_distance - shape.near_distance;
			light.cut_on = shape.near_distance;
			light.cut_off = shape.far_distance;
			light.near_edge = std::clamp(shape.near_distance > 0.0f || !source.isBoxed ? shape.near_ramp / range : 0.0f, 0.0f, 1.0f);
			light.far_edge = std::clamp(1.0f - shape.far_ramp / range, 0.0f, 0.999f);

			vec3 apex{};
			for (auto i = 0; i < 3; i++)
			{
				apex[i] = source.origin[i] + shape.middle[i] - forward[i] * apex_offset;
			}

			const auto near_plane = std::max(apex_offset + shape.near_distance, 1.0f); // equal to the casters (sub_141C4C5F0)
			const auto far_plane = near_plane + range;
			const auto depth_scale = -near_plane / (far_plane - near_plane);
			const auto depth_bias = near_plane * far_plane / (far_plane - near_plane);
			std::memset(light.nonSunShadowTransform, 0, sizeof(light.nonSunShadowTransform));
			for (auto i = 0; i < 3; i++)
			{
				light.nonSunShadowTransform[i][0] = shape.right[i] / shape.tangents[0];
				light.nonSunShadowTransform[i][1] = up[i] / shape.tangents[1];
				light.nonSunShadowTransform[i][2] = depth_scale * forward[i];
				light.nonSunShadowTransform[i][3] = forward[i];
			}

			light.nonSunShadowTransform[3][0] = -dot(shape.right, apex) / shape.tangents[0];
			light.nonSunShadowTransform[3][1] = -dot(up, apex) / shape.tangents[1];
			light.nonSunShadowTransform[3][2] = -depth_scale * dot(forward, apex) + depth_bias;
			light.nonSunShadowTransform[3][3] = -dot(forward, apex);

			const auto shift = std::sqrt(dot(shape.middle, shape.middle)) / std::max(shape.near_distance + apex_offset, 1.0f);
			const auto widest = std::max(shape.tangents[0], shape.tangents[1]) + shift;
			const auto cos_outer = 1.0f / std::sqrt(1.0f + widest * widest);
			light.mShadowPenumbraRadius = get_shadow_softness(source, widest);
			light.type = target::LIGHT_TYPE_SPOT;
			light.wldDir[0] = -forward[0];
			light.wldDir[1] = -forward[1];
			light.wldDir[2] = -forward[2];
			light.spotRotation = get_spot_rotation(forward, shape.right);
			light.cosHalfFov = cos_outer;
			light.cosHalfCull = cos_outer;
			light.finalCosHalfFov = cos_outer;
			light.roundness = shape.is_rectangle ? 0.0f : 1.0f; // 0 is a rectangle (sub_141C4F6A0)
			for (auto i = 0; i < 2; i++)
			{
				const auto width = shape.tangents[i] / widest; // the casters take it too (sub_141C4C5F0)
				light.superellipse[i * 2] = shape.inner_scales[i] * width;
				light.superellipse[i * 2 + 1] = width;
			}

			light.orthoDist = apex_offset;
			std::ranges::copy(up, light.bulbDirAndLength);
			light.bulbDirAndLength[3] = 0.0f;
			if (source.isBoxed)
			{
				light.cullRadius = (light.cut_off + apex_offset) * std::sqrt(1.0f + shape.tangents[0] * shape.tangents[0] + shape.tangents[1] * shape.tangents[1]) + std::sqrt(dot(shape.middle, shape.middle));
				set_boxed_cull_bounds(light, source, shape, up);
			}

			return converted;
		}

		void set_distance_fade(target::GfxConfig_Light& light, const ComPrimaryLight& source) // T9: 0x7FF6E4538CA0, BO3: sub_141C4BD80
		{
			if (source.lodFadeStart <= 0.0f)
			{
				return;
			}

			const auto widest_view = 0.4776f; // tan of half the height, 65 degrees
			const auto size = light.cut_off * (light.type == target::LIGHT_TYPE_SPOT ? 0.5f : 1.0f) / widest_view;
			const auto range = std::max(source.lodFadeRange, 1.0f);
			light.mCullingUseCutOffRadius = true;
			light.mCullingCutoff = size / (source.lodFadeStart + range);
			light.mCullingFalloff = 2.0f * size / (source.lodFadeStart + range * 0.5f) - light.mCullingCutoff; // equal at the middle and at the end
		}

		std::vector<target::ComPrimaryLight> convert_lights(const Lighting* lighting, const StaticLevelFxList* effects, const std::string& map_name)
		{
			std::vector<target::ComPrimaryLight> lights;
			auto spots = 0u;
			auto shadows = 0u;
			auto boxes = 0u;
			auto invalid = 0u;
			auto cookies = 0u;
			for (auto i = 0u; lighting && lighting->primaryLights && i < lighting->primaryLightCount; i++)
			{
				const auto& light = lighting->primaryLights[i];
				if (!is_convertible(light))
				{
					invalid++;
					continue;
				}

				shadows += has_shadow(light);
				boxes += light.isBoxed;
				spots += !is_omni(light);
				auto& converted = lights.emplace_back(convert(light));
				set_distance_fade(converted.config, light);
				cookies += converted.cookieIndex != 0;
				if (light_effects::is_flickering(light, effects)) // drawn by its effect
				{
					converted.config.exploderDisabled = true;
					std::ranges::fill(converted.config._color, 0.0f);
				}
			}

			if (invalid)
			{
				ZONETOOL_WARNING("comworld \"%s\": %u lights have no range or no finite color", map_name.data(), invalid);
			}

			ZONETOOL_INFO("comworld \"%s\": %zu primary lights, %u spot lights, %u with shadows, %u with a box, %u with a cookie", map_name.data(), lights.size(), spots, shadows, boxes, cookies);
			return lights;
		}
	}

	bool is_convertible(const ComPrimaryLight& light)
	{
		return light.radius > 1.0f && std::isfinite(light.color[0]) && std::isfinite(light.color[1]) && std::isfinite(light.color[2]);
	}

	target::ComPrimaryLight convert(const ComPrimaryLight& light)
	{
		if (is_omni(light))
		{
			return convert_omni(light);
		}

		return convert_spot(light.isBoxed && !has_shadow(light) && !is_box_filling(light) ? center_in_box(light) : light);
	}

	const Lighting* find_lighting(const Districts* asset)
	{
		if (!asset || !asset->world)
		{
			return nullptr;
		}

		const auto* loaded_world = static_cast<const GfxWorld*>(db_find_asset(ASSET_TYPE_GFX_MAP, xhash_name(asset->world->name)));
		const auto* world = loaded_world ? loaded_world : asset->world;
		if (!world->lighting)
		{
			return nullptr;
		}

		const auto* loaded = static_cast<const Lighting*>(db_find_asset(ASSET_TYPE_LIGHTING, xhash_name(world->lighting->name)));
		return loaded ? loaded : world->lighting;
	}

	unsigned int dump(const Districts* asset, const StaticLevelFxList* effects, const std::string& map_name)
	{
		const auto* lighting = find_lighting(asset);
		if (!lighting)
		{
			ZONETOOL_WARNING("comworld \"%s\": the districts have no lighting, the map has no primary lights", map_name.data());
		}

		auto lights = convert_lights(lighting, effects, map_name);
		light_effects::add_cookies(effects);
		const auto world_name = std::format("maps/mp/{}.d3dbsp", map_name);

		target::ComWorld world{};
		world.name = world_name.data();
		world.isInUse = 1;
		world.primaryLightCount = static_cast<target::uint>(lights.size());
		world.primaryLights = lights.empty() ? nullptr : lights.data();

		target::ComUmbraVolume everywhere{};
		std::fill_n(everywhere.min, 3, -FLT_MAX);
		std::fill_n(everywhere.max, 3, FLT_MAX);
		target::ComWorldVolumeSet volume_set{};
		volume_set.name = "__default__";
		volume_set.boundsCount = 1;
		volume_set.bounds = &everywhere;
		world.volumeSetCount = 1; // read by the Umbra setup (sub_141C99DF0)
		world.volumeSets = &volume_set;

		write_asset(target::ASSET_TYPE_COMWORLD, &world, world_name);
		return world.primaryLightCount;
	}
}
