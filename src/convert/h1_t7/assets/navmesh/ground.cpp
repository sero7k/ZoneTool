#include <std_include.hpp>
#include "ground.hpp"
#include "../clipmap.hpp"
#include "../player_space.hpp"

namespace zonetool::h1::converter::t7::navmesh
{
	namespace
	{
		using geometry::vec3;
		using player_space::step_height;

		constexpr std::array<std::array<std::int32_t, 2>, 4> ways{{{1, 0}, {0, 1}, {-1, 0}, {0, -1}}};

		class explorer
		{
		public:
			explicit explorer(const map_source& map) : map_(map)
			{
			}

			void add_seed(const vec3& seed)
			{
				const std::array cell{static_cast<std::int32_t>(std::floor(seed[0] / cell_size)), static_cast<std::int32_t>(std::floor(seed[1] / cell_size))};
				for (const auto x : {0, 1})
				{
					for (const auto y : {0, 1})
					{
						this->visit({cell[0] + x, cell[1] + y}, seed[2] + 1.0f, 128.0f);
					}
				}
			}

			std::vector<ground_point> explore()
			{
				for (std::size_t i = 0; i < this->points_.size(); i++)
				{
					for (auto way = 0; way < 4; way++)
					{
						const auto from = this->points_[i];
						if (from.neighbors[way] >= 0)
						{
							continue;
						}

						const auto next = this->visit({from.cell[0] + ways[way][0], from.cell[1] + ways[way][1]}, from.position[2] + step_height + 1.0f, step_height * 2.0f + 2.0f);
						if (next >= 0 && !this->is_steep(from.position, this->points_[next].position))
						{
							this->points_[i].neighbors[way] = next;
							this->points_[next].neighbors[(way + 2) % 4] = static_cast<std::int32_t>(i);
						}
					}
				}

				return std::move(this->points_);
			}

		private:
			const map_source& map_;
			std::vector<ground_point> points_;
			std::map<std::array<std::int32_t, 2>, std::vector<std::int32_t>> columns_;

			std::int32_t visit(const std::array<std::int32_t, 2>& cell, const float height, const float reach)
			{
				const vec3 place{static_cast<float>(cell[0]) * cell_size, static_cast<float>(cell[1]) * cell_size, height};
				const auto floor = player_space::find_standing_floor(this->map_, place, reach);
				if (!floor)
				{
					return -1;
				}

				auto& column = this->columns_[cell];
				const auto known = std::ranges::find_if(column, [&](const std::int32_t index) { return std::abs(this->points_[index].position[2] - *floor) < 1.0f; });
				if (known != column.end())
				{
					return *known;
				}

				const auto index = static_cast<std::int32_t>(this->points_.size());
				this->points_.push_back({{place[0], place[1], *floor}, cell, {-1, -1, -1, -1}});
				column.push_back(index);
				return index;
			}

			bool is_steep(const vec3& from, const vec3& to) const
			{
				const auto rise = std::abs(to[2] - from[2]);
				if (rise > step_height)
				{
					return true;
				}

				const auto middle = (from[2] + to[2]) * 0.5f;
				const auto floor = rise > cell_size
					? clipmap::find_floor(this->map_, (from[0] + to[0]) * 0.5f, (from[1] + to[1]) * 0.5f, middle + step_height, step_height * 2.0f) : std::nullopt;
				return floor && std::abs(*floor - middle) < 3.0f; // a slope over 45 degrees, no step
			}
		};
	}

	std::vector<ground_point> find_ground(const map_source& map, const std::vector<vec3>& seeds)
	{
		explorer ground(map);
		for (const auto& seed : seeds)
		{
			ground.add_seed(seed);
		}

		return ground.explore();
	}
}
