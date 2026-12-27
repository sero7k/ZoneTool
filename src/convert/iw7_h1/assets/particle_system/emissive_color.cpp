#include <std_include.hpp>

#include "../../include.hpp"
#include "emissive_color.hpp"

namespace zonetool::iw7::converter::h1::particle_system
{
	namespace
	{
		namespace target = zonetool::h1;

		float dot(const color& a, const color& b)
		{
			return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		}

		float largest(const color& value)
		{
			return std::max({std::abs(value[0]), std::abs(value[1]), std::abs(value[2])});
		}

		float project(const color& value, const color& axis)
		{
			const auto length = dot(axis, axis);
			return length > 0.0f ? dot(value, axis) / length : 0.0f;
		}

		color remove_axis(const color& value, const color& axis)
		{
			const auto amount = project(value, axis);
			return {value[0] - axis[0] * amount, value[1] - axis[1] * amount, value[2] - axis[2] * amount};
		}

		color make_axis(const color& value) // equal hues share a material
		{
			const auto scale = 1024.0f / largest(value);
			return {std::round(value[0] * scale) / 1024.0f, std::round(value[1] * scale) / 1024.0f, std::round(value[2] * scale) / 1024.0f};
		}

		color find_largest(const std::vector<color>& colors)
		{
			return std::ranges::max(colors, {}, largest);
		}

		void remove_hue(std::vector<color>& colors, const color& axis)
		{
			for (auto& value : colors)
			{
				value = remove_axis(value, axis);
			}
		}

		std::vector<color> collect_colors(const std::span<target::FxElemVisStateSample> samples)
		{
			std::vector<color> result;
			for (const auto& sample : samples)
			{
				for (const auto* state : {&sample.base, &sample.amplitude})
				{
					result.emplace_back(color{state->color[0], state->color[1], state->color[2]});
				}
			}

			return result;
		}

		color_basis find_basis(const std::string& effect, std::vector<color> colors)
		{
			color_basis basis{{1.0f, 1.0f, 1.0f}, {}};
			const auto brightest = largest(find_largest(colors));
			if (brightest <= 0.0f)
			{
				return basis;
			}

			basis.first = make_axis(find_largest(colors));
			remove_hue(colors, basis.first);
			if (largest(find_largest(colors)) <= brightest * 0.002f)
			{
				return basis;
			}

			basis.second = make_axis(find_largest(colors));
			remove_hue(colors, basis.second);
			if (largest(find_largest(colors)) > brightest * 0.05f)
			{
				ZONETOOL_WARNING("vfx \"%s\": an emissive emitter has more than two hues", effect.data());
			}

			return basis;
		}

		void pack_state(target::FxElemVisualState& state, const color_basis& basis, const float emissive_scale)
		{
			const color value{state.color[0], state.color[1], state.color[2]};
			state.color[0] = project(value, basis.first);
			state.color[1] = project(value, basis.second);
			state.color[2] = emissive_scale;
			state.emissiveScale[2] = 1.0f;
		}
	}

	std::vector<material::material_constant> pack_emissive_scale(const std::string& effect, const emitter_source& source, target::FxElemDef* elem)
	{
		const auto* graph = source.find(PARTICLE_MODULE_EMISSIVE_GRAPH, &ParticleModuleTypeDef::emissiveGraph);
		if (!graph)
		{
			return {};
		}

		const std::span samples(elem->visSamples, elem->visStateIntervalCount + 1u);
		const auto basis = find_basis(effect, collect_colors(samples));
		for (auto i = 0u; i < samples.size(); i++)
		{
			const auto time = static_cast<float>(i) / static_cast<float>(elem->visStateIntervalCount);
			const auto scale = curve_range(graph->m_curves[0], graph->m_curves[1], graph->m_flags, time);
			pack_state(samples[i].base, basis, scale.base);
			pack_state(samples[i].amplitude, basis, scale.base + scale.amplitude);
		}

		return
		{
			{"effectColor0", {basis.first[0], basis.first[1], basis.first[2], 0.0f}},
			{"effectColor1", {basis.second[0], basis.second[1], basis.second[2], 0.0f}},
		};
	}
}
