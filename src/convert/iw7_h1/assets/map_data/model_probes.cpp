#include <std_include.hpp>

#include "../../include.hpp"
#include "map_data.hpp"
#include "model_probes.hpp"
#include "texture.hpp"
#include "world_bounds.hpp"

#include <parallel.hpp>

namespace zonetool::iw7::converter::h1::map_data
{
	namespace
	{
		using half_texel = std::array<std::uint16_t, 4>;

		std::mutex model_mutex;
		std::optional<light_probes> world_probes;
		std::vector<GfxSHProbeData> model_probes;
		std::unordered_map<std::uint32_t, std::uint32_t> added_probes;
		probe_tuple_table tuple_table;

		std::uint64_t pack_tuple(const std::array<std::uint8_t, 4>& indices, const std::array<std::uint8_t, 4>& weights)
		{
			std::uint64_t tuple{};
			for (auto i = 0u; i < indices.size(); i++)
			{
				tuple |= static_cast<std::uint64_t>(indices[i] | weights[i] << 8) << (i * 16);
			}

			return tuple;
		}

		light_volume make_volume_layout(const GfxWorld* world)
		{
			const auto bounds = get_light_probe_bounds(world, 0.01f);
			const auto size = bounds.maxs - bounds.mins;
			light_volume volume{.origin = bounds.mins, .sample_distance = 32.0f};
			for (;; volume.sample_distance *= 1.125f)
			{
				const auto count = [&](const float length)
				{
					return static_cast<std::uint32_t>(std::ceil(length / volume.sample_distance)) + 1;
				};

				volume.samples = {count(size.x), count(size.y), count(size.z)};
				const auto texels = static_cast<std::uint64_t>(volume.samples[0]) * volume.samples[1] * volume.samples[2] * 7;
				if (std::max(volume.samples[0], volume.samples[1]) <= 2048 && volume.samples[2] * 7 <= 2048 && texels <= 8 * 1024 * 1024)
				{
					return volume;
				}
			}
		}

		std::optional<probe_values> average_neighbors(const std::vector<std::optional<probe_values>>& samples, const std::array<std::uint32_t, 3>& size, const std::size_t index)
		{
			probe_values sum{};
			auto count = 0.0f;
			for (auto i = 0u; i < 27; i++)
			{
				const auto x = index % size[0] + i % 3;
				const auto y = index / size[0] % size[1] + i / 3 % 3;
				const auto z = index / size[0] / size[1] + i / 9;
				if (!x || !y || !z || x > size[0] || y > size[1] || z > size[2])
				{
					continue;
				}

				const auto& neighbor = samples[((z - 1) * size[1] + y - 1) * size[0] + x - 1];
				if (neighbor)
				{
					std::ranges::transform(sum, *neighbor, sum.begin(), std::plus{});
					count += 1.0f;
				}
			}

			if (count == 0.0f)
			{
				return {};
			}

			std::ranges::transform(sum, sum.begin(), [&](const float value) { return value / count; });
			return sum;
		}
	}

	probe_tuple_table::probe_tuple_table()
		: slots_(1 << 16)
	{
	}

	std::uint32_t probe_tuple_table::add(const std::uint64_t tuple)
	{
		if (this->tuples_.size() * 2 >= this->slots_.size())
		{
			this->slots_.assign(this->slots_.size() * 2, 0);
			for (auto i = 0u; i < this->tuples_.size(); i++)
			{
				this->insert(i);
			}
		}

		const auto mask = this->slots_.size() - 1;
		for (auto slot = std::hash<std::uint64_t>{}(tuple) & mask;; slot = (slot + 1) & mask)
		{
			if (!this->slots_[slot])
			{
				this->tuples_.emplace_back(tuple);
				this->slots_[slot] = static_cast<std::uint32_t>(this->tuples_.size());
				return this->slots_[slot] - 1;
			}

			if (this->tuples_[this->slots_[slot] - 1] == tuple)
			{
				return this->slots_[slot] - 1;
			}
		}
	}

	const std::vector<std::uint64_t>& probe_tuple_table::tuples() const
	{
		return this->tuples_;
	}

	void probe_tuple_table::insert(const std::uint32_t index)
	{
		const auto mask = this->slots_.size() - 1;
		auto slot = std::hash<std::uint64_t>{}(this->tuples_[index]) & mask;
		while (this->slots_[slot])
		{
			slot = (slot + 1) & mask;
		}

		this->slots_[slot] = index + 1;
	}

	void begin_model_probes(const GfxWorld* world)
	{
		const auto& data = world->lightGrid.probeData;
		world_probes.emplace(world);
		model_probes.clear();
		added_probes.clear();
		if (data.gpuVisibleProbesData)
		{
			model_probes.assign(data.gpuVisibleProbesData, data.gpuVisibleProbesData + data.gpuVisibleProbesCount);
		}

		tuple_table = {};
		tuple_table.add(pack_tuple({}, {255, 0, 0, 0}));
		register_texture("modelProbes", map_image_name("modelProbes"), SAMPLER_POINT);
		register_texture("modelProbeTuples", map_image_name("modelProbeTuples"), SAMPLER_POINT);
	}

	static_model_lighting get_model_lighting(const GfxWorld* world, const std::uint32_t static_model_index)
	{
		const auto& instance = world->dpvs.smodelDrawInsts[static_model_index];
		if (instance.probeCount && instance.firstProbe + instance.probeCount <= world->lightGrid.probeData.gpuVisibleProbesCount)
		{
			return {instance.firstProbe, instance.probeCount};
		}

		std::lock_guard lock(model_mutex);
		const auto [added, inserted] = added_probes.try_emplace(static_model_index, static_cast<std::uint32_t>(model_probes.size()));
		if (inserted)
		{
			model_probes.emplace_back(pack_probe(world_probes->evaluate(to_vector(world->dpvs.smodelInsts[static_model_index].lightingOrigin))));
		}

		return {added->second, 1};
	}

	std::uint32_t add_probe_tuple(const std::array<std::uint8_t, 4>& indices, const std::array<std::uint8_t, 4>& weights)
	{
		std::lock_guard lock(model_mutex);
		return tuple_table.add(pack_tuple(indices, weights));
	}

	std::array<std::uint16_t, 2> encode_probe_tuple(const std::uint32_t tuple)
	{
		return {static_cast<std::uint16_t>(0x400 + tuple % 30720), static_cast<std::uint16_t>(0x400 + tuple / 30720)};
	}

	void write_model_probes()
	{
		static_assert(sizeof(GfxSHProbeData) == 8 * sizeof(half_texel));
		const auto rows = [](const std::size_t texels)
		{
			return std::max<std::size_t>(1, (texels + 2047) / 2048);
		};

		const auto probes = make_texture(DXGI_FORMAT_R16G16B16A16_UNORM, 2048, rows(model_probes.size() * 8));
		std::memcpy(probes.GetPixels(), model_probes.data(), model_probes.size() * sizeof(GfxSHProbeData));
		add_map_texture("modelProbes", probes, zonetool::h1::MAPTYPE_2D, SAMPLER_POINT);

		const auto& tuples = tuple_table.tuples();
		const auto tuple_texels = make_texture(DXGI_FORMAT_R16G16B16A16_UNORM, 2048, rows(tuples.size()));
		std::memcpy(tuple_texels.GetPixels(), tuples.data(), tuples.size() * sizeof(std::uint64_t));
		add_map_texture("modelProbeTuples", tuple_texels, zonetool::h1::MAPTYPE_2D, SAMPLER_POINT);
		ZONETOOL_INFO("Model lighting: %zu probes, %zu from the light grid, %zu vertex probe tuples", model_probes.size(), added_probes.size(), tuples.size());

		model_probes = {};
		tuple_table = {};
	}

	void write_light_volume(const GfxWorld* world)
	{
		const auto volume = make_volume_layout(world);
		const light_probes probes(world);
		const auto [width, height, depth] = volume.samples;
		std::vector<std::optional<probe_values>> samples(static_cast<std::size_t>(width) * height * depth);
		parallel::for_each(samples.size(), 1024, [&](const std::size_t begin, const std::size_t end)
		{
			for (auto i = begin; i < end; i++)
			{
				const vector3 offset{static_cast<float>(i % width), static_cast<float>(i / width % height), static_cast<float>(i / width / height)};
				samples[i] = probes.interpolate(volume.origin + offset * volume.sample_distance);
			}
		});

		const auto image = make_volume(DXGI_FORMAT_R16G16B16A16_FLOAT, width, height, depth * 7);
		auto* texels = get_texels<half_texel>(image);
		parallel::for_each(samples.size(), 1024, [&](const std::size_t begin, const std::size_t end)
		{
			for (auto i = begin; i < end; i++)
			{
				const auto values = samples[i] ? samples[i] : average_neighbors(samples, volume.samples, i); // keeps the filter inside the grid
				const auto probe = pack_probe(values ? *values : probes.get_fallback());
				for (auto slab = 0u; slab < 7; slab++)
				{
					std::memcpy(&texels[slab * samples.size() + i], &probe.coeffs[slab * 4], sizeof(half_texel));
				}
			}
		});

		add_map_texture("modelLightVolume", image, zonetool::h1::MAPTYPE_3D, SAMPLER_LINEAR);
		add_constant("lightVolumeOrigin", {volume.origin.x, volume.origin.y, volume.origin.z, 1.0f / volume.sample_distance});
		add_constant("lightVolumeSize", {static_cast<float>(width), static_cast<float>(height), static_cast<float>(depth), 0.0f});
		ZONETOOL_INFO("Model light volume: %ux%ux%u samples, %.1f units", width, height, depth, volume.sample_distance);
	}
}
