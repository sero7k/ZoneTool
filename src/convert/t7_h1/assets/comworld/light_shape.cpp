#include <std_include.hpp>
#include "light_shape.hpp"

#include <t7_iw7/map_common.hpp>

namespace zonetool::t7::converter::h1::comworld::light_shape
{
	namespace
	{
		namespace map = zonetool::t7::converter::iw7::map;

		using vec3 = std::array<float, 3>;

		constexpr auto stock_light_def = "light_point_linear";

		struct cone_axis
		{
			float slope; // tangent at the edge of the projection
			float inner;
			float outer;
		};

		vec3 get_column(const GfxConfig_Light& light, const int column)
		{
			const auto& m = light.nonSunShadowTransform;
			return {m[0][column], m[1][column], m[2][column]};
		}

		float length(const vec3& v)
		{
			return std::hypot(v[0], v[1], v[2]);
		}

		void copy_normalized(const vec3& v, float* out)
		{
			const auto scale = 1.0f / std::max(length(v), 1e-9f);
			for (auto i = 0; i < 3; i++)
			{
				out[i] = v[i] * scale;
			}
		}

		cone_axis get_cone_axis(const GfxConfig_Light& light, const int axis)
		{
			const auto* edges = &light.superellipse[axis * 2];
			const auto scale = std::max({edges[0], edges[1], 1e-6f});
			return {1.0f / std::max(length(get_column(light, axis)), 1e-9f), edges[0] / scale, edges[1] / scale};
		}

		float get_cos(const float tangent)
		{
			return 1.0f / std::sqrt(1.0f + tangent * tangent);
		}

		float get_cone_tangent(const cone_axis (&axes)[2], float cone_axis::* edge, const float roundness)
		{
			auto area = 4.0f * axes[0].slope * axes[0].*edge * axes[1].slope * axes[1].*edge;
			const auto corner = std::tgamma(1.0f + roundness * 0.5f);
			area *= corner * corner / std::tgamma(1.0f + roundness); // area of a superellipse
			return std::sqrt(area / std::numbers::pi_v<float>);
		}

		void convert_cone(const GfxConfig_Light& source, target::ComPrimaryLight& light)
		{
			copy_normalized(get_column(source, 3), light.dir);
			for (auto& component : light.dir)
			{
				component = -component;
			}

			copy_normalized(get_column(source, 1), light.up);

			const cone_axis axes[]{get_cone_axis(source, 0), get_cone_axis(source, 1)};
			light.cosHalfFovOuter = std::clamp(get_cos(get_cone_tangent(axes, &cone_axis::outer, source.roundness)), 0.03f, 0.997f);
			light.cosHalfFovInner = std::clamp(get_cos(get_cone_tangent(axes, &cone_axis::inner, source.roundness)), light.cosHalfFovOuter + 0.002f, 0.9999f);
			light.cosHalfFovExpanded = light.cosHalfFovOuter;
		}
	}

	target::ComPrimaryLight convert(const GfxConfig_Light& source)
	{
		const auto is_spot = source.type == LIGHT_TYPE_SPOT;
		target::ComPrimaryLight light{};
		light.type = is_spot ? target::GFX_LIGHT_TYPE_SPOT : target::GFX_LIGHT_TYPE_OMNI;
		light.canUseShadowMap = is_spot && source.shadowQuality != SHADOW_QUALITY_NONE && source.shadowQuality != SHADOW_QUALITY_INVALID;
		light.physicallyBased = 1;
		light.exponent = 1;
		light.dir[2] = 1.0f;
		light.up[1] = 1.0f;
		light.cosHalfFovOuter = 0.5f;
		light.cosHalfFovInner = 0.9659f;
		light.cosHalfFovExpanded = 0.5f;
		if (is_spot)
		{
			convert_cone(source, light);
		}

		const auto range = std::max(source.cut_off - source.cut_on, 0.001f);
		const auto full_distance = std::max(source.dAttenuation, 1.0f);
		const auto power = full_distance * full_distance * source.exploderFade * map::bo3_light_scale; // both games: inverse square past dAttenuation
		for (auto i = 0; i < 3; i++)
		{
			light.origin[i] = source.origin[i];
			light.color[i] = source._color[i] * power;
			light.bulbLength[i] = is_spot ? 0.0f : source.bulbDirAndLength[i] * source.bulbDirAndLength[3] * 0.5f;
		}

		light.radius = source.cut_off;
		light.fadeOffset[0] = source.cut_on; // sub_140093510
		light.fadeOffset[1] = source.cut_on + std::clamp(source.near_edge, 0.001f, 1.0f) * range;
		light.bulbRadius = std::max(source.bulbRadius, 3.0f);
		light.rotationLimit = 1.0f;
		light.cucScaleVector[0] = 1.0f;
		light.cucScaleVector[1] = 1.0f;
		light.defName = stock_light_def;
		return light;
	}
}
