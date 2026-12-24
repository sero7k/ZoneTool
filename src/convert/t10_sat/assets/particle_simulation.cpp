#include <std_include.hpp>
#include "particle_simulation.hpp"

namespace zonetool::t10::converter::sat::vfx
{
	namespace
	{
		unsigned short truncate_to_half(const float value)
		{
			if (std::fabs(value) < 0x1p-14f)
			{
				return 0;
			}

			const auto result = half_float::float_to_half(std::clamp(value, -65504.0f, 65504.0f));
			return std::fabs(half_float::half_to_float(result)) > std::fabs(value) ? result - 1 : result;
		}

		template <typename Source, std::size_t Count>
		void convert_halves(unsigned short (&result)[Count], const Source& source)
		{
			std::ranges::transform(source, result, half_float::float_to_half);
		}

		const ParticleModuleDef* find_module(const ParticleStateDef& state, const unsigned short type)
		{
			const ParticleModuleDef* result = nullptr;
			for (const auto& group : std::span(state.moduleGroupDefs, 3))
			{
				for (const auto& def : std::span(group.moduleDefs, group.moduleDefs ? group.numModules : 0))
				{
					if (def.moduleType == type && def.module && !(def.module->flags & PARTICLE_MODULE_FLAG_DISABLED))
					{
						result = &def;
					}
				}
			}
			return result;
		}

		float evaluate_curve(const ParticleCurveDef& curve, const float time)
		{
			const std::span points(curve.controlPoints, curve.numControlPoints);
			if (points.empty())
			{
				return 0.0f;
			}

			const auto next = std::ranges::find_if(points, [&](const auto& point) { return time <= point.time; });
			if (next == points.begin() || next == points.end())
			{
				return next == points.end() ? points.back().value : next->value;
			}

			const auto& previous = *std::prev(next);
			return previous.value + (next->value - previous.value) * ((time - previous.time) * next->invTimeDelta);
		}

		sampled_curve sample_curve(const ParticleCurveDef& curve)
		{
			sampled_curve result{};
			for (auto i = 0u; i < result.size(); i++)
			{
				result[i] = evaluate_curve(curve, static_cast<float>(i) / static_cast<float>(result.size() - 1));
			}
			return result;
		}

		sampled_curve integrate_curve(const sampled_curve& curve, const float life)
		{
			sampled_curve result{};
			for (auto i = 1u; i < result.size(); i++)
			{
				result[i] = result[i - 1] + (curve[i - 1] + curve[i]) * 0.5f * (life / static_cast<float>(result.size() - 1));
			}
			return result;
		}

		sampled_curve get_frame_curve(const sampled_curve& curve, const unsigned int num_frames)
		{
			const auto count = static_cast<float>(num_frames);
			const auto last = half_float::half_to_float(half_float::float_to_half(count) - 1);

			sampled_curve result{};
			std::ranges::transform(curve, result.begin(), [&](const float value) { return std::min(value * count, last); });
			return result;
		}

		template <typename T>
		void append(std::vector<std::uint8_t>& data, const std::span<const T> values)
		{
			const auto offset = data.size();
			data.resize(offset + values.size_bytes());
			std::memcpy(data.data() + offset, values.data(), values.size_bytes());
		}

		class simulation_builder
		{
		public:
			template <typename Module>
			void add(const unsigned int type, const Module& module, const int first, const int components, const int curves_per_set, const unsigned int flags = 0)
			{
				const auto is_random = (module.flags & PARTICLE_MODULE_FLAG_RANDOM_CURVES) != 0;
				const auto num_scales = components == 3 ? 3 : 1;

				auto& curve = this->curves_.emplace_back();
				curve.type = type;
				curve.flags = static_cast<unsigned short>(flags | (is_random ? 1u : 0u));
				for (auto set = 0; set < (is_random ? 2 : 1); set++)
				{
					const auto offset = set * curves_per_set + first;
					const auto* scales = module.scales + offset + components - num_scales;
					curve.scales.insert(curve.scales.end(), scales, scales + num_scales);
					for (auto i = 0; module.curves && i < components; i++)
					{
						curve.samples.emplace_back(sample_curve(module.curves[offset + i]));
					}
				}
			}

			template <typename Module>
			void add_vector(const unsigned int type, const Module& module)
			{
				const auto axis_flag = module.flags & PARTICLE_MODULE_FLAG_AXIS_CURVES ? 2u : 0u;
				const auto unknown_flag = module.flags & PARTICLE_MODULE_FLAG_UNKNOWN_80 ? 8u : 0u;
				this->add(type, module, 0, 3, 3, axis_flag | unknown_flag);
			}

			simulation_curve& back()
			{
				return this->curves_.back();
			}

			unsigned int get_mask() const
			{
				auto mask = 0u;
				for (const auto& curve : this->curves_)
				{
					mask |= 1u << curve.type;
				}
				return mask;
			}

			void write(std::vector<std::uint8_t>& data, std::vector<std::uint8_t>& scales) const
			{
				std::vector<target::ParticleSimulationCurve> headers;
				std::vector<unsigned short> samples;
				std::vector<unsigned short> packed_scales;
				for (const auto& curve : this->curves_)
				{
					auto& header = headers.emplace_back();
					header.flags = curve.flags;
					header.scaleOffset = static_cast<unsigned short>(packed_scales.size() / 2);
					header.sampleOffset = static_cast<unsigned short>(this->curves_.size() * 2 + samples.size() / 2);
					header.numSamples = static_cast<unsigned short>(std::tuple_size_v<sampled_curve>);

					std::ranges::transform(curve.scales, std::back_inserter(packed_scales), truncate_to_half);
					packed_scales.resize((packed_scales.size() + 1) / 2 * 2);

					for (auto i = 0u; i < header.numSamples; i++)
					{
						std::ranges::transform(curve.samples, std::back_inserter(samples), [&](const auto& values) { return truncate_to_half(values[i]); });
					}
					samples.resize((samples.size() + 1) / 2 * 2);
				}

				append<target::ParticleSimulationCurve>(data, headers);
				append<unsigned short>(data, samples);
				append<unsigned short>(scales, packed_scales);
			}

		private:
			std::vector<simulation_curve> curves_;
		};

		void add_atlas_curve(simulation_builder& builder, const ParticleEmitterDef& emitter, const ParticleModuleInitAtlas& atlas, const ParticleSimulationDef& simulation)
		{
			builder.add(0, atlas, 0, 1, 1);
			for (auto& curve : builder.back().samples)
			{
				curve = atlas.playOverLife ? get_frame_curve(curve, simulation.lastFrame + 1u)
					: integrate_curve(curve, std::max(emitter.particleLife[0], emitter.particleLife[1]));
			}
		}

		simulation_builder build_curves(const ParticleEmitterDef& emitter, const ParticleStateDef& state, const ParticleSimulationDef& simulation)
		{
			const auto color_flags = simulation.flags & 0x400000 ? 0u : 0x10u;

			simulation_builder builder;
			if (const auto* atlas = find_module(state, PARTICLE_MODULE_INIT_ATLAS))
			{
				add_atlas_curve(builder, emitter, *atlas->atlas, simulation);
			}
			if (const auto* color = find_module(state, PARTICLE_MODULE_COLOR_GRAPH))
			{
				builder.add(4, *color->colorGraph, 0, 4, 4, color_flags);
			}
			if (const auto* module = find_module(state, 0x34))
			{
				builder.add(6, *module->scalarGraph, 0, 1, 1);
			}
			if (const auto* module = find_module(state, PARTICLE_MODULE_EMISSIVE_GRAPH))
			{
				const auto& emissive = *module->emissiveGraph;
				builder.add(7, emissive, 0, 4, 5, color_flags);
				if (emissive.scales[4] != 0.0f || emissive.scales[9] != 0.0f)
				{
					builder.add(8, emissive, 4, 1, 5);
				}
			}
			if (const auto* module = find_module(state, 0x33))
			{
				builder.add_vector(9, *module->module33);
			}
			if (const auto* module = find_module(state, 0x36))
			{
				builder.add(10, *module->scalarGraph, 0, 1, 1);
			}
			if (const auto* size = find_module(state, PARTICLE_MODULE_SIZE_GRAPH))
			{
				builder.add_vector(12, *size->vectorGraph);
			}
			if (const auto* module = find_module(state, 0x42))
			{
				builder.add_vector(16, *module->vectorGraph);
			}
			return builder;
		}

		unsigned int convert_simulation_flags(const unsigned int flags)
		{
			auto result = flags & 0x7E000;
			result |= flags & 2 ? 0x18 : 0;
			result |= flags & 0x200000 ? 4 : 0;
			result |= flags & 0x400000 ? 0x200000 : 0;

			if (const auto unknown_flags = flags & ~0x1067EF02)
			{
				ZONETOOL_WARNING("particle simulation flags 0x%X have no SAT equivalent", unknown_flags);
			}
			return result;
		}

		void convert_color(target::ParticleSimulationDef& result, const ParticleModuleInitAttributes* attributes, const bool is_linear)
		{
			for (auto i = 0; i < 4; i++)
			{
				auto minimum = attributes ? attributes->colorMin[i] : 1.0f;
				auto maximum = attributes ? attributes->colorMax[i] : 1.0f;
				if (!is_linear && i < 3)
				{
					minimum *= minimum;
					maximum *= maximum;
				}
				result.color[i] = half_float::float_to_half(minimum);
				result.colorDelta[i] = half_float::float_to_half(maximum - minimum);
			}
		}

		target::ParticleSimulationDef convert_header(const ParticleSimulationDef& source, const ParticleModuleInitAttributes* attributes, const unsigned int curve_mask)
		{
			target::ParticleSimulationDef result{};
			result.flags = convert_simulation_flags(source.flags);
			result.curveMask = curve_mask;
			result.unknown8 = source.unknown17C;
			result.unknownE = static_cast<unsigned short>(source.unknown18);
			result.unknown10 = source.unknown15C;
			result.unknown14 = source.unknown16C;
			copy_field(result.unknown18, source.unknown8);
			copy_field(result.unknown24, source.unknown1C);
			copy_field(result.unknown30, source.unknown170);
			copy_field(result.unknown3C, source.unknown2C);
			copy_field(result.unknown48, source.unknownD0);
			result.unknown54 = half_float::float_to_half(source.unknown3C);
			result.unknown56 = half_float::float_to_half(source.unknown188);
			convert_halves(result.unknown58, source.unknown54);
			convert_halves(result.unknown5C, source.unknown5C);
			convert_halves(result.unknown60, source.unknown4C);
			convert_halves(result.unknown64, source.unknown40);
			result.unknown6A = half_float::float_to_half(65504.0f);
			result.unknown70 = source.unknownCC;
			convert_halves(result.unknown74, source.unknown64);
			copy_field(result.unknown78, source.unknown6C);
			result.unknownD8 = source.unknownE4;
			result.lastFrame = source.lastFrame;
			copy_field(result.unknownDC, source.unknownE8);
			convert_halves(result.unknown13C, source.unknown180);
			if (!(curve_mask & 0x10))
			{
				convert_color(result, attributes, (source.flags & 0x400000) != 0);
			}
			return result;
		}

		target::ParticleSimulationLimits convert_limits(const ParticleSimulationDef& source, const ParticleModuleInitAttributes* attributes, const unsigned int curve_mask)
		{
			target::ParticleSimulationLimits result{};
			for (auto i = 0; i < 3; i++)
			{
				result.velocityMin[i] = source.velocityMin[i];
				result.velocityMax[i] = source.velocityMin[i] + source.velocityDelta[i];
				if (attributes && !(curve_mask & 0x1000))
				{
					result.sizeMin[i] = attributes->sizeMin[i];
					result.sizeMax[i] = attributes->sizeMax[i];
				}
			}
			return result;
		}

		std::uint8_t* allocate_blob(const std::vector<std::uint8_t>& data, unsigned int& size, utils::memory::allocator& allocator)
		{
			size = static_cast<unsigned int>(data.size());
			auto* result = allocator.allocate_array<std::uint8_t>(data.size());
			std::ranges::copy(data, result);
			return result;
		}
	}

	void convert_simulation(const ParticleEmitterDef& emitter, const ParticleStateDef& state, const ParticleModuleCompute& source,
		target::ParticleModuleCompute& result, utils::memory::allocator& allocator)
	{
		if (source.dataSize != sizeof(ParticleSimulationDef))
		{
			ZONETOOL_FATAL("particle simulation data has the size 0x%X", source.dataSize);
		}
		if (find_module(state, 0x32))
		{
			ZONETOOL_WARNING("particle module type 0x32 is not part of the SAT simulation data");
		}

		const auto& simulation = *source.simulation;
		const auto* attributes_module = find_module(state, PARTICLE_MODULE_INIT_ATTRIBUTES);
		const auto* attributes = attributes_module ? attributes_module->attributes : nullptr;
		const auto curves = build_curves(emitter, state, simulation);
		const auto header = convert_header(simulation, attributes, curves.get_mask());
		const auto limits = convert_limits(simulation, attributes, curves.get_mask());

		std::vector<std::uint8_t> data;
		std::vector<std::uint8_t> scales;
		append<target::ParticleSimulationDef>(data, {&header, 1});
		append<target::ParticleSimulationLimits>(scales, {&limits, 1});
		curves.write(data, scales);

		result.simulationData = allocate_blob(data, result.simulationDataSize, allocator);
		result.simulationScales = allocate_blob(scales, result.simulationScalesSize, allocator);
	}
}
