#include <std_include.hpp>

#include "../../include.hpp"
#include "light_probes.hpp"
#include "octahedral_map.hpp"
#include "reflection_probes.hpp"
#include "texture.hpp"
#include "world_bounds.hpp"

#include <parallel.hpp>

namespace zonetool::iw7::converter::h1::map_data
{
	namespace
	{
		probe_record make_record(const GfxReflectionProbeInstance& instance)
		{
			const auto& volume = instance.volumeObb;
			probe_record record{};
			record.parallax_origin = to_vector(instance.probePosition);
			if (instance.volumeFlags & REFLECTION_PROBE_VOLUME_NO_PARALLAX)
			{
				record.parallax_origin.x = 3.0e38f;
			}

			record.cube = 0x3F800000 | instance.probeImageIndex;
			record.center = to_vector(volume.center);
			record.axes = {to_vector(volume.xAxis), to_vector(volume.yAxis), to_vector(volume.zAxis)};
			record.half_size = to_vector(volume.halfSize);
			record.inverse_feather = {1.0f / instance.feather[0], 1.0f / instance.feather[1], 1.0f / instance.feather[2]};
			std::copy_n(instance.probeRotation, record.rotation.size(), record.rotation.begin());
			for (auto axis = 0u; axis < 3; axis++)
			{
				record.parallax_box[axis] = {-volume.halfSize[axis] - instance.expandProjectionNeg[axis], volume.halfSize[axis] + instance.expandProjectionPos[axis]};
			}

			return record;
		}

		std::vector<probe_record> make_records(const GfxWorldReflectionProbeData& data) // order of sub_140E1FD50
		{
			std::vector<const GfxReflectionProbeInstance*> instances;
			for (auto i = 0u; i < data.reflectionProbeInstanceCount; i++)
			{
				const auto& instance = data.reflectionProbeInstances[i];
				if (!(instance.volumeFlags & REFLECTION_PROBE_VOLUME_DISABLED) && instance.volumeObb.halfSize[0] > 0.0f)
				{
					instances.emplace_back(&instance);
				}
			}

			std::ranges::sort(instances, [](const auto* a, const auto* b)
			{
				return a->priority != b->priority ? a->priority > b->priority : a > b;
			});

			std::vector<probe_record> records;
			std::ranges::transform(instances, std::back_inserter(records), [](const auto* instance) { return make_record(*instance); });
			return records;
		}

		bool overlaps(const probe_record& record, const box& cell)
		{
			const auto center = cell.center();
			const auto half_size = cell.half_size();
			const auto offset = record.center - center;
			vector3 extent;
			for (auto i = 0u; i < 3; i++)
			{
				const auto size = get_axis(record.half_size, i);
				extent = extent + abs(record.axes[i]) * size;
				if (std::abs(dot(offset, record.axes[i])) > size + dot(abs(record.axes[i]), half_size))
				{
					return false;
				}
			}

			return std::abs(offset.x) <= extent.x + half_size.x && std::abs(offset.y) <= extent.y + half_size.y && std::abs(offset.z) <= extent.z + half_size.z;
		}

		float get_lowest_weight(const probe_record& record, const box& cell)
		{
			auto lowest = 1.0f;
			for (auto corner = 0u; corner < 8; corner++)
			{
				const auto point = vector3{corner & 1 ? cell.maxs.x : cell.mins.x, corner & 2 ? cell.maxs.y : cell.mins.y, corner & 4 ? cell.maxs.z : cell.mins.z}
					- record.center;
				for (auto i = 0u; i < 3; i++)
				{
					const auto depth = get_axis(record.half_size, i) - std::abs(dot(point, record.axes[i]));
					lowest = depth > 0.0f ? std::min(lowest, depth * get_axis(record.inverse_feather, i)) : 0.0f;
				}
			}

			return lowest;
		}

		float get_cell_border(const std::uint32_t grid_axis, const std::uint32_t index)
		{
			const std::array<float, 3> cells{32.0f, 24.0f, 48.0f};
			const auto position = static_cast<float>(index) / cells[grid_axis];
			return grid_axis == 2 ? position * position : position;
		}

		box get_cell(const probe_grid& grid, const std::array<std::uint32_t, 3>& cell)
		{
			const std::array<std::uint32_t, 3> last{31, 23, 47};
			box bounds;
			for (auto i = 0u; i < 3; i++)
			{
				const auto axis = grid.axes[i];
				const auto min = get_axis(grid.bounds.mins, axis);
				const auto max = get_axis(grid.bounds.maxs, axis);
				const auto flipped = i == 2 && grid.is_flipped;
				const auto from = flipped ? max : min;
				const auto to = flipped ? min : max;
				const auto first = cell[i] == 0 ? from - (to > from ? 65536.0f : -65536.0f) : std::lerp(from, to, get_cell_border(i, cell[i]));
				const auto second = cell[i] == last[i] ? to + (to > from ? 65536.0f : -65536.0f) : std::lerp(from, to, get_cell_border(i, cell[i] + 1));
				get_axis(bounds.mins, axis) = std::min(first, second);
				get_axis(bounds.maxs, axis) = std::max(first, second);
			}

			return bounds;
		}

		void fill_cells(probe_grid& grid, const std::vector<probe_record>& records)
		{
			grid.cells.resize(32 * 24 * 48);
			parallel::for_each(grid.cells.size(), 256, [&](const std::size_t begin, const std::size_t end)
			{
				for (auto i = static_cast<std::uint32_t>(begin); i < end; i++)
				{
					const auto cell = get_cell(grid, {i % 32, i / 32 % 24, i / 768});
					auto weight = 0.0f;
					for (auto record = 0u; record < records.size() && weight < 1.0f; record++)
					{
						if (overlaps(records[record], cell))
						{
							grid.cells[i].emplace_back(static_cast<std::uint16_t>(record));
							weight += get_lowest_weight(records[record], cell);
						}
					}
				}
			});

			for (const auto& cell : grid.cells)
			{
				grid.largest_cell = std::max(grid.largest_cell, cell.size());
				grid.total += cell.size();
			}
		}

		probe_grid make_grid(const GfxWorld* world, const std::vector<probe_record>& records)
		{
			probe_grid best;
			for (const auto outliers : {0.0f, 0.01f, 0.05f})
			{
				const auto bounds = get_light_probe_bounds(world, outliers);
				std::array<std::uint32_t, 3> axes{0, 1, 2};
				do
				{
					for (const auto is_flipped : {false, true})
					{
						probe_grid grid{.bounds = bounds, .axes = axes, .is_flipped = is_flipped};
						fill_cells(grid, records);
						if (best.cells.empty() || std::tie(grid.largest_cell, grid.total) < std::tie(best.largest_cell, best.total))
						{
							best = std::move(grid);
						}
					}
				}
				while (std::ranges::next_permutation(axes).found);
			}

			return best;
		}

		probe_header make_header(const probe_grid& grid)
		{
			probe_header header{};
			for (auto i = 0u; i < 3; i++)
			{
				const auto axis = grid.axes[i];
				const auto min = get_axis(grid.bounds.mins, axis);
				const auto scale = 1.0f / (get_axis(grid.bounds.maxs, axis) - min);
				const auto flipped = i == 2 && grid.is_flipped;
				header.world_to_grid[axis][i] = flipped ? -scale : scale;
				header.world_to_grid[3][i] = flipped ? 1.0f + min * scale : -min * scale;
			}

			header.world_to_grid[3][3] = 1.0f;
			header.last_word = 0x3F800000 | (grid.largest_cell > 16 ? 1 : 0);
			return header;
		}

		void write_records(const GfxWorld* world, const std::vector<probe_record>& records)
		{
			const auto grid = make_grid(world, records);
			probe_columns columns(records);
			const auto image = make_texture(DXGI_FORMAT_R8G8B8A8_UNORM, 256, 288);
			auto* words = get_texels<std::uint32_t>(image);
			std::map<std::vector<std::uint16_t>, probe_window, decltype([](const auto& a, const auto& b)
			{
				return a.size() != b.size() ? a.size() > b.size() : a < b;
			})> windows;

			const auto get_members = [](const std::vector<std::uint16_t>& cell, const std::size_t word)
			{
				const auto first = std::min(cell.size(), word * 16);
				return std::vector(cell.begin() + first, cell.begin() + std::min(cell.size(), first + 16));
			};

			for (const auto& cell : grid.cells)
			{
				windows.try_emplace(get_members(cell, 0));
				windows.try_emplace(get_members(cell, 1));
			}

			for (auto& [members, window] : windows)
			{
				window = columns.add(members);
			}

			for (auto i = 0u; i < grid.cells.size(); i++)
			{
				for (auto word = 0; word < 2; word++)
				{
					const auto& window = windows.at(get_members(grid.cells[i], word));
					words[i * 2 + word] = window.mask | static_cast<std::uint32_t>(window.mask ? window.base - word * 32 : 0) << 16;
				}
			}

			const auto texture = columns.build(make_header(grid));
			add_map_texture("probeGrid", image, zonetool::h1::MAPTYPE_2D, SAMPLER_POINT);
			add_map_texture("probeRecords", make_record_texture<4>(texture), zonetool::h1::MAPTYPE_2D, SAMPLER_POINT);
			ZONETOOL_INFO("Reflection probe grid: %zu probes, at most %zu in a cell, %.1f on average, %zu windows, %zu columns", records.size(), grid.largest_cell,
				static_cast<float>(grid.total) / static_cast<float>(grid.cells.size()), windows.size(), texture.size());
			if (grid.largest_cell > 32 || texture.size() > 16384)
			{
				ZONETOOL_WARNING("The reflection probes do not fit: %zu probes in a cell, %zu columns", grid.largest_cell, texture.size());
			}
		}

		void write_luma(const GfxWorld* world) // sub_140E21D40
		{
			const light_probes probes(world);
			const auto& data = world->draw.reflectionProbeData;
			const auto image = make_texture(DXGI_FORMAT_R16G16B16A16_UNORM, std::max(1u, data.reflectionProbeCount), 1);
			for (auto i = 0u; i < data.reflectionProbeCount; i++)
			{
				const auto values = probes.evaluate(to_vector(data.reflectionProbes[i].origin));
				for (auto k = 0u; k < 4; k++)
				{
					get_texels<std::uint16_t>(image)[i * 4 + k] = half_float::float_to_half(values[k] * 0.21264f + values[k + 9] * 0.71482f + values[k + 18] * 0.07219f);
				}
			}

			add_map_texture("probeLuma", image, zonetool::h1::MAPTYPE_2D, SAMPLER_POINT);
		}
	}

	probe_columns::probe_columns(std::vector<probe_record> records)
		: records_(std::move(records))
		, positions_(this->records_.size())
	{
		for (auto i = 0u; i < this->records_.size(); i++)
		{
			this->push(static_cast<std::uint16_t>(i));
		}
	}

	std::uint32_t probe_columns::push(const std::uint16_t record)
	{
		if (this->columns_.size() == 64)
		{
			this->columns_.emplace_back(static_cast<std::uint16_t>(0xFFFF));
		}

		const auto column = static_cast<std::uint32_t>(this->columns_.size());
		this->columns_.emplace_back(record);
		this->positions_[record].emplace_back(column);
		return column;
	}

	std::optional<probe_window> probe_columns::find(const std::span<const std::uint16_t> members) const
	{
		for (const auto first : this->positions_[members.front()])
		{
			if (first <= 64 && first + 15 >= 64)
			{
				continue;
			}

			auto next = 0u;
			probe_window window{.mask = 0, .base = static_cast<std::int32_t>(first)};
			for (auto bit = 0u; bit < 16 && first + bit < this->columns_.size() && next < members.size(); bit++)
			{
				if (this->columns_[first + bit] == members[next])
				{
					window.mask |= 1u << bit;
					next++;
				}
			}

			if (next == members.size())
			{
				return window;
			}
		}

		return {};
	}

	probe_window probe_columns::add(const std::span<const std::uint16_t> members)
	{
		if (members.empty())
		{
			return {};
		}

		if (const auto window = this->find(members))
		{
			return *window;
		}

		while (this->columns_.size() < 65)
		{
			this->columns_.emplace_back(static_cast<std::uint16_t>(0xFFFF));
		}

		const auto base = static_cast<std::int32_t>(this->columns_.size());
		for (const auto member : members)
		{
			this->push(member);
		}

		return {.mask = (1u << members.size()) - 1, .base = base};
	}

	std::vector<probe_record> probe_columns::build(const probe_header& header) const
	{
		std::vector<probe_record> texture(std::max<std::size_t>(65, this->columns_.size()));
		for (auto i = 0u; i < this->columns_.size(); i++)
		{
			if (this->columns_[i] != 0xFFFF)
			{
				texture[i] = this->records_[this->columns_[i]];
			}
		}

		texture[64] = std::bit_cast<probe_record>(header);
		return texture;
	}

	void write_reflection_probes(const GfxWorld* world)
	{
		const auto& data = world->draw.reflectionProbeData;
		write_records(world, make_records(data));
		write_luma(world);
		write_probe_maps(data.reflectionProbeArrayImage);
	}
}
