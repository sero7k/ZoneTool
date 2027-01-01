#include <std_include.hpp>
#include "polygons.hpp"

namespace zonetool::h1::converter::t7::navmesh
{
	namespace
	{
		constexpr auto flat_tolerance = 2.0f; // bumps of the ground
		constexpr auto longest_side = 24; // cells

		struct square // between four ground points, its first point is the south west one
		{
			std::array<std::int32_t, 4> corners;
			bool is_flat;
			std::array<std::int32_t, 4> owners{-1, -1, -1, -1}; // polygon at the south, east, north and west side
		};

		class polygon_maker
		{
		public:
			explicit polygon_maker(const std::vector<ground_point>& ground) : ground_(ground), squares_(ground.size())
			{
				for (std::size_t i = 0; i < ground.size(); i++)
				{
					this->squares_[i] = this->make_square(static_cast<std::int32_t>(i));
				}
			}

			std::vector<polygon> make()
			{
				std::vector<std::vector<std::pair<std::int32_t, std::int32_t>>> outlines; // sides of one cell
				for (std::size_t i = 0; i < this->squares_.size(); i++)
				{
					if (!this->is_free(static_cast<std::int32_t>(i)))
					{
						continue;
					}

					if (this->squares_[i]->is_flat)
					{
						this->add_rectangle(static_cast<std::int32_t>(i), outlines);
					}
					else
					{
						this->add_sloped(static_cast<std::int32_t>(i), outlines);
					}
				}

				std::vector<polygon> polygons;
				std::ranges::transform(outlines, std::back_inserter(polygons), [&](const auto& outline) { return this->join_sides(outline); });
				return polygons;
			}

		private:
			const std::vector<ground_point>& ground_;
			std::vector<std::optional<square>> squares_;
			std::map<std::pair<std::int32_t, std::int32_t>, std::int32_t> owners_; // polygon at the left of a side

			std::int32_t step(const std::int32_t point, const direction way) const
			{
				return point >= 0 ? this->ground_[point].neighbors[way] : -1;
			}

			float height(const std::int32_t point) const
			{
				return this->ground_[point].position[2];
			}

			std::optional<square> make_square(const std::int32_t point) const
			{
				const auto east = this->step(point, EAST);
				const auto north = this->step(point, NORTH);
				const auto far_corner = this->step(east, NORTH);
				if (east < 0 || north < 0 || far_corner < 0 || this->step(north, EAST) != far_corner)
				{
					return {};
				}

				const std::array corners{point, east, far_corner, north};
				const auto [low, high] = std::ranges::minmax(corners, {}, [&](const std::int32_t corner) { return this->height(corner); });
				return square{corners, this->height(high) - this->height(low) < flat_tolerance};
			}

			bool is_free(const std::int32_t point) const
			{
				return point >= 0 && this->squares_[point] && this->squares_[point]->owners[0] < 0;
			}

			bool can_join(const std::int32_t point, const std::int32_t first) const
			{
				return this->is_free(point) && this->squares_[point]->is_flat && std::abs(this->height(point) - this->height(first)) < flat_tolerance;
			}

			void take(const std::int32_t point, const std::int32_t owner)
			{
				this->squares_[point]->owners.fill(owner);
			}

			void add_outline(std::vector<std::pair<std::int32_t, std::int32_t>> outline, std::vector<std::vector<std::pair<std::int32_t, std::int32_t>>>& outlines)
			{
				for (const auto& side : outline)
				{
					this->owners_[side] = static_cast<std::int32_t>(outlines.size());
				}

				outlines.push_back(std::move(outline));
			}

			void add_rectangle(const std::int32_t first, std::vector<std::vector<std::pair<std::int32_t, std::int32_t>>>& outlines)
			{
				std::vector<std::vector<std::int32_t>> rows{{first}};
				while (rows[0].size() < longest_side && this->can_join(this->step(rows[0].back(), EAST), first))
				{
					rows[0].push_back(this->step(rows[0].back(), EAST));
				}

				while (rows.size() < longest_side)
				{
					std::vector<std::int32_t> row;
					std::ranges::transform(rows.back(), std::back_inserter(row), [&](const std::int32_t point) { return this->step(point, NORTH); });
					if (!std::ranges::all_of(row, [&](const std::int32_t point) { return this->can_join(point, first); }))
					{
						break;
					}

					rows.push_back(std::move(row));
				}

				const auto owner = static_cast<std::int32_t>(outlines.size());
				std::vector<std::pair<std::int32_t, std::int32_t>> outline;
				const auto add_side = [&](const std::int32_t point, const int side)
				{
					const auto& corners = this->squares_[point]->corners;
					outline.emplace_back(corners[side], corners[(side + 1) % 4]);
				};

				std::ranges::for_each(rows.front(), [&](const std::int32_t point) { add_side(point, 0); });
				std::ranges::for_each(rows, [&](const auto& row) { add_side(row.back(), 1); });
				std::ranges::for_each(rows.back() | std::views::reverse, [&](const std::int32_t point) { add_side(point, 2); });
				std::ranges::for_each(rows | std::views::reverse, [&](const auto& row) { add_side(row.front(), 3); });
				for (const auto& row : rows)
				{
					std::ranges::for_each(row, [&](const std::int32_t point) { this->take(point, owner); });
				}

				this->add_outline(std::move(outline), outlines);
			}

			void add_sloped(const std::int32_t point, std::vector<std::vector<std::pair<std::int32_t, std::int32_t>>>& outlines)
			{
				const auto [a, b, c, d] = this->squares_[point]->corners;
				this->take(point, static_cast<std::int32_t>(outlines.size()));
				const auto bend = this->height(a) + this->height(c) - this->height(b) - this->height(d);
				if (std::abs(bend) < flat_tolerance)
				{
					this->add_outline({{a, b}, {b, c}, {c, d}, {d, a}}, outlines);
					return;
				}

				this->add_outline({{a, b}, {b, c}, {c, a}}, outlines);
				this->add_outline({{a, c}, {c, d}, {d, a}}, outlines);
			}

			polygon join_sides(const std::vector<std::pair<std::int32_t, std::int32_t>>& outline) const // one side for each neighbor
			{
				polygon result;
				for (std::size_t i = 0; i < outline.size(); i++)
				{
					const auto owner = this->owners_.find({outline[i].second, outline[i].first});
					const auto neighbor = owner != this->owners_.end() ? owner->second : -1;
					const auto is_straight = !result.corners.empty() && this->is_line(result.corners.back(), outline[i].first, outline[i].second);
					if (is_straight && result.neighbors.back() == neighbor)
					{
						continue;
					}

					result.corners.push_back(outline[i].first);
					result.neighbors.push_back(neighbor);
				}

				return result;
			}

			bool is_line(const std::int32_t a, const std::int32_t b, const std::int32_t c) const
			{
				const auto& first = this->ground_[a].cell;
				const auto& second = this->ground_[b].cell;
				const auto& third = this->ground_[c].cell;
				return (first[0] == second[0] && second[0] == third[0]) || (first[1] == second[1] && second[1] == third[1]);
			}
		};
	}

	std::vector<polygon> make_polygons(const std::vector<ground_point>& ground)
	{
		return polygon_maker(ground).make();
	}
}
