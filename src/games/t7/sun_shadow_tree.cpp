#include <std_include.hpp>
#include "sun_shadow_tree.hpp"

#include <io/output_cache.hpp>
#include <shared.hpp>

#include <execution>
#include <numeric>

namespace zonetool::t7::sun_shadow_tree
{
	namespace
	{
		struct shadow_tile
		{
			unsigned int step; // tree cells per sample
			unsigned int smallest_block; // cells, larger than 4: one plane a block that never shadows its own surface
			float samples_per_cell; // of the coarsest tree level
			float sample_size;
			float x; // pin position of the first sample, rows go down
			float y;
			float span;
			std::vector<float> depth;
			std::vector<float> bias; // depth change over half a sample

			unsigned int width() const
			{
				return 128 / this->step;
			}
		};

		const auto shadow_tree_far = 0x52000000u; // 2^37, stock dummy tree element
		const auto shadow_tree_tolerance = 0.5f;
		const auto shadow_tree_fine_limit = std::size_t{32000000}; // words, a root reaches 2^25

		std::uint32_t make_constant_word(const float depth)
		{
			std::uint32_t bits;
			std::memcpy(&bits, &depth, sizeof(bits));
			return (bits >> 2) | 0x40000000; // depth_fill_from_sst reads the float as word << 2
		}

		std::vector<std::uint32_t> encode_shadow_plane(const shadow_tile& tile, const unsigned int x0, const unsigned int y0, const unsigned int size, const bool cover)
		{
			const auto middle = (size - 1) * 0.5;
			auto sum = 0.0, sum_x = 0.0, sum_y = 0.0;
			for (auto y = 0u; y < size; y++)
			{
				for (auto x = 0u; x < size; x++)
				{
					const auto depth = tile.depth[static_cast<std::size_t>(y0 + y) * tile.width() + x0 + x];
					if (depth == FLT_MAX)
					{
						return {};
					}

					sum += depth;
					sum_x += depth * (x - middle);
					sum_y += depth * (y - middle);
				}
			}

			const auto count = static_cast<double>(size) * size;
			const auto spread = count * (count - 1.0) / 12.0;
			const auto slope_x = half_float::float_to_half(static_cast<float>(sum_x / spread / tile.sample_size));
			const auto slope_y = half_float::float_to_half(static_cast<float>(-sum_y / spread / tile.sample_size)); // pin y is up
			const auto step_x = static_cast<double>(half_float::half_to_float(slope_x)) * tile.sample_size;
			const auto step_y = -static_cast<double>(half_float::half_to_float(slope_y)) * tile.sample_size;
			const auto average = sum / count;
			auto above = 0.0;
			for (auto y = 0u; y < size; y++)
			{
				for (auto x = 0u; x < size; x++)
				{
					const auto depth = tile.depth[static_cast<std::size_t>(y0 + y) * tile.width() + x0 + x];
					const auto difference = depth - (average + (x - middle) * step_x + (y - middle) * step_y);
					if (!cover && std::abs(difference) > shadow_tree_tolerance)
					{
						return {};
					}

					above = std::max(above, difference);
				}
			}

			const auto center_x = tile.x / tile.sample_size + x0 + middle;
			const auto center_y = tile.y / tile.sample_size + y0 + middle;
			const auto base = static_cast<float>(average + (cover ? above : 0.0) - center_x * step_x - center_y * step_y);
			std::uint32_t bits;
			std::memcpy(&bits, &base, sizeof(bits));
			return {(bits >> 2) | 0x80000000, static_cast<std::uint32_t>(slope_x) << 16 | slope_y};
		}

		struct shadow_block_range
		{
			float min = FLT_MAX;
			float max = -FLT_MAX;
			bool has_surface = false;
			bool has_hole = false;
		};

		shadow_block_range get_block_range(const shadow_tile& tile, const unsigned int x0, const unsigned int y0, const unsigned int size)
		{
			shadow_block_range range;
			for (auto y = y0; y < y0 + size; y++)
			{
				for (auto x = x0; x < x0 + size; x++)
				{
					const auto depth = tile.depth[static_cast<std::size_t>(y) * tile.width() + x];
					if (depth == FLT_MAX)
					{
						range.has_hole = true;
						continue;
					}

					range.has_surface = true;
					range.min = std::min(range.min, depth);
					range.max = std::max(range.max, depth);
				}
			}

			return range;
		}

		std::vector<std::uint32_t> encode_shadow_samples(const shadow_tile& tile, const unsigned int x0, const unsigned int y0)
		{
			std::array<float, 16> depths{};
			auto lowest = tile.span;
			auto highest = 0.0f;
			for (auto i = 0u; i < 16; i++)
			{
				const auto index = static_cast<std::size_t>(y0 + i / 4) * tile.width() + x0 + i % 4;
				depths[i] = tile.depth[index] == FLT_MAX ? tile.span : std::min(tile.depth[index] + tile.bias[index], tile.span);
				lowest = std::min(lowest, depths[i]);
				highest = std::max(highest, depths[i]);
			}

			const auto min_step = static_cast<std::uint32_t>(std::clamp(std::floor(lowest / tile.span * 16384.0f), 0.0f, 16383.0f));
			const auto min = static_cast<float>(min_step) / 16384.0f * tile.span;
			const auto scale_step = static_cast<std::uint32_t>(std::clamp(std::ceil((highest - min) / tile.span * 32768.0f), 1.0f, 32767.0f));
			const auto scale = static_cast<float>(scale_step) / 32768.0f * tile.span;
			const auto narrow = scale / 255.0f <= shadow_tree_tolerance * 0.5f;
			std::vector<std::uint32_t> words(narrow ? 5 : 9);
			words[0] = (min_step << 15) | scale_step | (narrow ? 0x20000000u : 0u);
			for (auto y = 0u; y < 4; y++)
			{
				for (auto x = 0u; x < 4; x++)
				{
					const auto value = (depths[y * 4 + x] - min) / scale;
					const auto steps = narrow ? 255.0f : 65535.0f;
					const auto sample = static_cast<std::uint32_t>(std::clamp(std::ceil(value * steps), 0.0f, steps));
					words[narrow ? 1 + y : 1 + y * 2 + (x >> 1)] |= sample << (narrow ? x * 8 : (x & 1) * 16);
				}
			}

			return words;
		}

		std::vector<std::uint32_t> encode_shadow_block(const shadow_tile& tile, const unsigned int x0, const unsigned int y0, const unsigned int size) // samples
		{
			const auto cells = size * tile.step;
			const auto range = get_block_range(tile, x0, y0, size);
			if (!range.has_surface)
			{
				return {make_constant_word(tile.span)}; // stock empty roots hold the span (mp_nuketown_x, mp_sector)
			}

			if (!range.has_hole && range.max - range.min <= shadow_tree_tolerance)
			{
				return {make_constant_word(range.max)};
			}

			const auto smallest = cells == tile.smallest_block;
			if (auto plane = encode_shadow_plane(tile, x0, y0, size, smallest && cells > 4); !plane.empty())
			{
				return plane;
			}

			if (smallest)
			{
				return cells > 4 ? std::vector{make_constant_word(tile.span)} : encode_shadow_samples(tile, x0, y0);
			}

			const auto half = size / 2;
			std::array<std::vector<std::uint32_t>, 4> children; // index (y bit << 1) | x bit
			for (auto q = 0u; q < 4; q++)
			{
				children[q] = encode_shadow_block(tile, x0 + (q & 1) * half, y0 + (q >> 1) * half, half);
			}

			std::vector<std::uint32_t> words;
			if (cells >= 64)
			{
				words.resize(2);
				std::uint32_t offset = 2;
				for (auto q = 0u; q < 4; q++)
				{
					auto& node = words[q >> 1 ? 0 : 1];
					node |= offset << ((q & 1) * 13);
					offset += static_cast<std::uint32_t>(children[q].size());
					words.insert(words.end(), children[q].begin(), children[q].end());
				}

				return words;
			}

			words.resize(1);
			words.insert(words.end(), children[3].begin(), children[3].end());
			for (auto q = 0u; q < 3; q++)
			{
				words[0] |= static_cast<std::uint32_t>(words.size()) << (q * 10);
				words.insert(words.end(), children[q].begin(), children[q].end());
			}

			return words;
		}

		struct sun_triangle
		{
			std::array<float, 9> points; // cells x, cells y, depth
			std::uint32_t cutout; // index + 1, 0 without an opacity map
		};

		struct sun_cutout
		{
			triangle_uvs uvs;
			const cutout_mask* mask;
		};

		void draw_shadow_triangle(shadow_tile& tile, const std::array<float, 9>& t, const sun_cutout* cutout, const float tile_x, const float tile_y) // tile corner in cells
		{
			const auto scale = tile.samples_per_cell;
			const auto width = static_cast<int>(tile.width());
			float px[3], py[3], pz[3];
			for (auto k = 0; k < 3; k++)
			{
				px[k] = (t[k * 3] - tile_x) * scale;
				py[k] = (t[k * 3 + 1] - tile_y) * scale;
				pz[k] = t[k * 3 + 2];
			}

			const auto put = [&](const int x, const int y, const float depth, const float bias)
			{
				if (x < 0 || y < 0 || x >= width || y >= width)
				{
					return;
				}

				const auto index = static_cast<std::size_t>(y) * width + x;
				if (depth < tile.depth[index])
				{
					tile.depth[index] = depth;
					tile.bias[index] = bias;
				}
			};

			const auto put_corners = [&]
			{
				for (auto k = 0; k < 3 && !cutout; k++)
				{
					put(static_cast<int>(std::floor(px[k])), static_cast<int>(std::floor(py[k])), pz[k], 0.0f);
				}
			};

			const auto area = (px[1] - px[0]) * (py[2] - py[0]) - (px[2] - px[0]) * (py[1] - py[0]);
			if (std::abs(area) < 1e-8f)
			{
				put_corners();
				return;
			}

			const auto slope_x = ((pz[1] - pz[0]) * (py[2] - py[0]) - (pz[2] - pz[0]) * (py[1] - py[0])) / area;
			const auto slope_y = ((pz[2] - pz[0]) * (px[1] - px[0]) - (pz[1] - pz[0]) * (px[2] - px[0])) / area;
			const auto bias = std::min((std::abs(slope_x) + std::abs(slope_y)) * 0.5f, tile.sample_size * 4.0f);
			const auto x0 = std::max(0, static_cast<int>(std::floor(std::min({px[0], px[1], px[2]}))));
			const auto x1 = std::min(width - 1, static_cast<int>(std::ceil(std::max({px[0], px[1], px[2]}))));
			const auto y0 = std::max(0, static_cast<int>(std::floor(std::min({py[0], py[1], py[2]}))));
			const auto y1 = std::min(width - 1, static_cast<int>(std::ceil(std::max({py[0], py[1], py[2]}))));
			const auto get_row = [&](const int y) // a long triangle covers little of its box
			{
				const auto cy = y + 0.5;
				const double steps[2] = {(py[1] - py[2]) / area, (py[2] - py[0]) / area};
				const double starts[2] = {(px[1] * (py[2] - cy) - px[2] * (py[1] - cy)) / area, (px[2] * (py[0] - cy) - px[0] * (py[2] - cy)) / area};
				const std::array<std::array<double, 2>, 3> weights{{{steps[0], starts[0]}, {steps[1], starts[1]}, {-steps[0] - steps[1], 1.0 - starts[0] - starts[1]}}};
				auto low = static_cast<double>(x0), high = static_cast<double>(x1);
				for (const auto& [step, start] : weights)
				{
					const auto limit = (-0.001 - start) / step;
					if (step > 1e-9)
					{
						low = std::max(low, limit - 2.0);
					}
					else if (step < -1e-9)
					{
						high = std::min(high, limit + 2.0);
					}
				}

				return std::pair{static_cast<int>(std::min(low, x1 + 1.0)), static_cast<int>(std::max(high, x0 - 1.0))};
			};

			auto covers_sample = false;
			for (auto y = y0; y <= y1; y++)
			{
				const auto [first, last] = get_row(y);
				for (auto x = first; x <= last; x++)
				{
					const auto cx = x + 0.5f, cy = y + 0.5f;
					const auto w0 = ((px[1] - cx) * (py[2] - cy) - (px[2] - cx) * (py[1] - cy)) / area;
					const auto w1 = ((px[2] - cx) * (py[0] - cy) - (px[0] - cx) * (py[2] - cy)) / area;
					const auto w2 = 1.0f - w0 - w1;
					if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f)
					{
						continue;
					}

					covers_sample = true;
					if (cutout)
					{
						const auto& uvs = cutout->uvs;
						if (!cutout->mask->is_opaque(w0 * uvs[0][0] + w1 * uvs[1][0] + w2 * uvs[2][0], w0 * uvs[0][1] + w1 * uvs[1][1] + w2 * uvs[2][1]))
						{
							continue;
						}
					}

					put(x, y, w0 * pz[0] + w1 * pz[1] + w2 * pz[2], bias);
				}
			}

			if (!covers_sample)
			{
				put_corners();
			}
		}

		void move_from_sun(std::array<float, 9>& points, const float cell, const float distance) // T9 moves the lit point instead (filterBiasSphere, cs 0054_189F4)
		{
			const auto get_edge = [&](const int corner)
			{
				return std::array<float, 3>{(points[corner * 3] - points[0]) * cell, (points[corner * 3 + 1] - points[1]) * cell, points[corner * 3 + 2] - points[2]};
			};

			const auto a = get_edge(1);
			const auto b = get_edge(2);
			const std::array<float, 3> normal{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
			const auto length = std::sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
			if (length <= 0.0f)
			{
				return;
			}

			const auto scale = (normal[2] < 0.0f ? -distance : distance) / length;
			for (auto k = 0; k < 3; k++)
			{
				points[k * 3] += normal[0] * scale / cell;
				points[k * 3 + 1] += normal[1] * scale / cell;
				points[k * 3 + 2] += normal[2] * scale;
			}
		}

		std::vector<std::uint32_t> load_or_build_words(const std::string& path, const std::uint64_t inputs, const std::function<std::vector<std::uint32_t>()>& build)
		{
			if (is_dump_current(path, inputs))
			{
				std::vector<std::uint32_t> words(std::filesystem::file_size(path) / sizeof(std::uint32_t));
				std::ifstream file(path, std::ios::binary);
				if (file.read(reinterpret_cast<char*>(words.data()), static_cast<std::streamsize>(words.size() * sizeof(std::uint32_t))))
				{
					return words;
				}
			}

			const auto words = build();
			std::ofstream file(path, std::ios::binary);
			file.write(reinterpret_cast<const char*>(words.data()), static_cast<std::streamsize>(words.size() * sizeof(std::uint32_t)));
			file.close();
			update_dump_cache(path, inputs);
			return words;
		}
	}

	bool cutout_mask::is_opaque(const float u, const float v) const
	{
		const auto x = std::min(static_cast<std::size_t>((u - std::floor(u)) * static_cast<float>(this->width)), this->width - 1);
		const auto y = std::min(static_cast<std::size_t>((v - std::floor(v)) * static_cast<float>(this->height)), this->height - 1);
		return this->texels[y * this->width + x];
	}

	bool build(GfxMultiResSST& sst, const scene& input, const GfxGlobalLightSettings& sun, const std::string& map_name, const buffer_factory& set_buffer, utils::memory::allocator& allocator)
	{
		const auto pitch = sun.pitch * std::numbers::pi_v<float> / 180.0f;
		const auto yaw = sun.yaw * std::numbers::pi_v<float> / 180.0f;
		const std::array<float, 3> forward{std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), -std::sin(pitch)}; // stock wldToPinTransform column 2
		if (forward[2] >= -0.05f)
		{
			ZONETOOL_WARNING("gfxworld \"%s\": the sun is at the horizon, no sun shadow tree", map_name.data());
			return false;
		}

		const std::array<float, 3> helper{0.0f, 0.0f, 1.0f};
		std::array<float, 3> right{forward[1] * helper[2] - forward[2] * helper[1], forward[2] * helper[0] - forward[0] * helper[2], forward[0] * helper[1] - forward[1] * helper[0]};
		const auto right_length = std::sqrt(right[0] * right[0] + right[1] * right[1] + right[2] * right[2]);
		for (auto& v : right)
		{
			v /= right_length;
		}

		const std::array<float, 3> up{forward[1] * right[2] - forward[2] * right[1], forward[2] * right[0] - forward[0] * right[2], forward[0] * right[1] - forward[1] * right[0]};
		const auto dot = [](const std::array<float, 3>& a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };

		auto x_min = FLT_MAX, x_max = -FLT_MAX, y_min = FLT_MAX, y_max = -FLT_MAX;
		for (auto corner = 0; corner < 8; corner++)
		{
			const float point[3] = {corner & 1 ? input.maxs[0] : input.mins[0], corner & 2 ? input.maxs[1] : input.mins[1], corner & 4 ? input.maxs[2] : input.mins[2]};
			x_min = std::min(x_min, dot(right, point));
			x_max = std::max(x_max, dot(right, point));
			y_min = std::min(y_min, dot(up, point));
			y_max = std::max(y_max, dot(up, point));
		}

		const auto cell = 2.2f; // stock
		const auto reach = cell * 128.0f * 384.0f * 0.5f;
		const auto* center_mins = input.play_area ? input.play_area->mins : input.mins;
		const auto* center_maxs = input.play_area ? input.play_area->maxs : input.maxs;
		const float center[3] = {(center_mins[0] + center_maxs[0]) * 0.5f, (center_mins[1] + center_maxs[1]) * 0.5f, 0.0f};
		x_min = std::max(x_min, dot(right, center) - reach);
		x_max = std::min(x_max, dot(right, center) + reach);
		y_min = std::max(y_min, dot(up, center) - reach);
		y_max = std::min(y_max, dot(up, center) + reach);
		const auto tiles_x = static_cast<unsigned int>(std::ceil((x_max - x_min) / (cell * 128.0f)));
		const auto tiles_y = static_cast<unsigned int>(std::ceil((y_max - y_min) / (cell * 128.0f)));
		const auto x_center = (x_min + x_max) * 0.5f;
		const auto y_center = (y_min + y_max) * 0.5f;
		const auto width = static_cast<float>(tiles_x * 128);
		const auto height = static_cast<float>(tiles_y * 128);

		auto z_min = FLT_MAX, z_max = -FLT_MAX;
		std::vector<sun_triangle> triangles;
		std::vector<sun_cutout> cutouts;
		std::vector<std::vector<std::uint32_t>> tile_triangles(static_cast<std::size_t>(tiles_x) * tiles_y);
		input.for_each_triangle([&](const float* a, const float* b, const float* c, const triangle_uvs& uvs, const cutout_mask* mask)
		{
			std::array<float, 9> projected{};
			const float* points[3] = {a, b, c};
			for (auto k = 0; k < 3; k++)
			{
				projected[k * 3 + 0] = (dot(right, points[k]) - x_center) / cell + width * 0.5f;
				projected[k * 3 + 1] = -(dot(up, points[k]) - y_center) / cell + height * 0.5f;
				projected[k * 3 + 2] = dot(forward, points[k]);
			}

			if (mask)
			{
				move_from_sun(projected, cell, input.cutout_offset);
			}

			const auto lo_x = std::min({projected[0], projected[3], projected[6]});
			const auto hi_x = std::max({projected[0], projected[3], projected[6]});
			const auto lo_y = std::min({projected[1], projected[4], projected[7]});
			const auto hi_y = std::max({projected[1], projected[4], projected[7]});
			if (hi_x < 0.0f || hi_y < 0.0f || lo_x >= width || lo_y >= height)
			{
				return;
			}

			z_min = std::min({z_min, projected[2], projected[5], projected[8]});
			z_max = std::max({z_max, projected[2], projected[5], projected[8]});
			const auto index = static_cast<std::uint32_t>(triangles.size());
			auto cutout = 0u;
			if (mask)
			{
				cutouts.push_back({uvs, mask});
				cutout = static_cast<std::uint32_t>(cutouts.size());
			}

			triangles.push_back({projected, cutout});
			for (auto y = static_cast<unsigned int>(std::max(lo_y, 0.0f) / 128.0f); y <= static_cast<unsigned int>(std::min(hi_y, height - 1.0f) / 128.0f); y++)
			{
				for (auto x = static_cast<unsigned int>(std::max(lo_x, 0.0f) / 128.0f); x <= static_cast<unsigned int>(std::min(hi_x, width - 1.0f) / 128.0f); x++)
				{
					tile_triangles[static_cast<std::size_t>(y) * tiles_x + x].push_back(index);
				}
			}
		});

		if (triangles.empty())
		{
			return false;
		}

		const auto z_offset = 8.0f - z_min;
		const auto span = std::ceil((z_max - z_min + 16.0f) / 64.0f) * 64.0f;
		for (auto& triangle : triangles)
		{
			triangle.points[2] += z_offset;
			triangle.points[5] += z_offset;
			triangle.points[8] += z_offset;
		}

		std::array<float, 4> detail{0.0f, 0.0f, width, height}; // cells
		if (input.play_area)
		{
			detail = {FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX};
			for (auto corner = 0; corner < 8; corner++)
			{
				const float point[3] = {corner & 1 ? input.play_area->maxs[0] : input.play_area->mins[0], corner & 2 ? input.play_area->maxs[1] : input.play_area->mins[1], corner & 4 ? 1024.0f : -512.0f};
				const auto x = (dot(right, point) - x_center) / cell + width * 0.5f;
				const auto y = -(dot(up, point) - y_center) / cell + height * 0.5f;
				detail = {std::min(detail[0], x), std::min(detail[1], y), std::max(detail[2], x), std::max(detail[3], y)};
			}
		}

		const auto encode_tile = [&](shadow_tile& tile, const std::vector<std::uint32_t>& triangle_indices, const float tile_x, const float tile_y)
		{
			tile.sample_size = cell / tile.samples_per_cell;
			tile.x = (tile_x - width * 0.5f) * cell + tile.sample_size * 0.5f;
			tile.y = (tile_y - height * 0.5f) * cell + tile.sample_size * 0.5f;
			tile.span = span;
			tile.depth.assign(static_cast<std::size_t>(tile.width()) * tile.width(), FLT_MAX);
			tile.bias.assign(tile.depth.size(), 0.0f);
			for (const auto triangle : triangle_indices)
			{
				const auto& [points, cutout] = triangles[triangle];
				draw_shadow_triangle(tile, points, cutout ? &cutouts[cutout - 1] : nullptr, tile_x, tile_y);
			}

			return encode_shadow_block(tile, 0, 0, tile.width());
		};

		const unsigned int scales[3] = {8, 2, 1}; // root cells per tile and axis of each tree level
		std::uint32_t root_offsets[3]{};
		std::uint32_t root_words = 0;
		for (auto level = 0; level < 3; level++)
		{
			root_offsets[level] = root_words;
			root_words += tiles_x * scales[level] * tiles_y * scales[level];
		}

		std::size_t fine_count = 0;
		std::size_t fine_total = 0;
		const auto build_words = [&]
		{
			std::vector<std::vector<std::uint32_t>> tiles(tile_triangles.size());
			std::vector<std::array<std::vector<std::uint32_t>, 16>> fine_blocks(tile_triangles.size()); // quarters of a tile and axis
			std::vector<std::uint32_t> tile_indices(tiles.size());
			std::iota(tile_indices.begin(), tile_indices.end(), 0u);
			std::for_each(std::execution::par, tile_indices.begin(), tile_indices.end(), [&](const std::uint32_t index)
			{
				if (tile_triangles[index].empty())
				{
					tiles[index] = {make_constant_word(span)};
					return;
				}

				const auto tile_x = static_cast<float>(index % tiles_x * 128);
				const auto tile_y = static_cast<float>(index / tiles_x * 128);
				const auto distance = std::max({detail[0] - tile_x - 128.0f, tile_x - detail[2], detail[1] - tile_y - 128.0f, tile_y - detail[3], 0.0f}) * cell;
				shadow_tile tile;
				tile.step = distance <= 0.0f ? 1 : distance < 8192.0f ? 2 : 4;
				tile.smallest_block = distance <= 0.0f ? 4 : distance < 8192.0f ? 8 : 32;
				tile.samples_per_cell = 1.0f / static_cast<float>(tile.step);
				tiles[index] = encode_tile(tile, tile_triangles[index], tile_x, tile_y);
				if (distance > 0.0f || tiles[index].size() == 1)
				{
					return;
				}

				tile.samples_per_cell = 4.0f; // 0.55 units, the near cascade has texels of about 0.7
				for (auto i = 0u; i < 16; i++)
				{
					fine_blocks[index][i] = encode_tile(tile, tile_triangles[index], tile_x + static_cast<float>(i % 4 * 32), tile_y + static_cast<float>(i / 4 * 32));
				}
			});

			std::vector<std::uint32_t> words(root_words);
			std::vector<std::uint32_t> tile_addresses(tiles.size());
			for (auto i = 0u; i < tiles.size(); i++)
			{
				tile_addresses[i] = static_cast<std::uint32_t>(words.size());
				if (tiles[i].size() > 1)
				{
					words.insert(words.end(), tiles[i].begin(), tiles[i].end());
				}
			}

			const auto get_share = [](const unsigned int position, const float low, const float high) // 0 in the middle of the play area, 1 at its edge
			{
				return std::abs(static_cast<float>(position * 32 + 16) - (low + high) * 0.5f) / std::max((high - low) * 0.5f, 1.0f);
			};

			std::vector<std::pair<float, std::uint32_t>> fine_order; // distance, block
			for (auto i = 0u; i < fine_blocks.size() * 16; i++)
			{
				if (!fine_blocks[i / 16][i % 16].empty())
				{
					const auto x = i / 16 % tiles_x * 4 + i % 4;
					const auto y = i / 16 / tiles_x * 4 + i % 16 / 4;
					fine_order.emplace_back(std::max(get_share(x, detail[0], detail[2]), get_share(y, detail[1], detail[3])), i);
				}
			}

			std::ranges::sort(fine_order);
			std::unordered_map<std::uint32_t, std::uint32_t> fine_words; // block, constant word or address
			for (const auto& [distance, block] : fine_order)
			{
				const auto& data = fine_blocks[block / 16][block % 16];
				if (words.size() + data.size() > shadow_tree_fine_limit)
				{
					break;
				}

				fine_words[block] = data.size() == 1 ? data[0] : static_cast<std::uint32_t>(words.size());
				if (data.size() > 1)
				{
					words.insert(words.end(), data.begin(), data.end());
				}
			}

			for (auto level = 0; level < 3; level++)
			{
				const auto root_width = tiles_x * scales[level];
				for (auto y = 0u; y < tiles_y * scales[level]; y++)
				{
					for (auto x = 0u; x < root_width; x++)
					{
						const auto tile = (y / scales[level]) * tiles_x + x / scales[level];
						const auto address = root_offsets[level] + y * root_width + x;
						const auto block = tile * 16 + y % 8 / 2 * 4 + x % 8 / 2;
						if (const auto fine = fine_words.find(block); level == 0 && fine != fine_words.end())
						{
							words[address] = fine_blocks[tile][block % 16].size() == 1 ? fine->second : (4u << 25) | (fine->second - address); // root scale 4: cells across a quarter
							continue;
						}

						words[address] = tiles[tile].size() == 1 ? tiles[tile][0] : (1u << 25) | (tile_addresses[tile] - address); // root scale 1: cells across the whole tile
					}
				}
			}

			fine_count = fine_words.size();
			fine_total = fine_order.size();
			return words;
		};

		fingerprint inputs;
		inputs.add_value(std::array{width, height, span, cell, shadow_tree_tolerance}).add_value(detail).add_value(shadow_tree_fine_limit);
		for (const auto& triangle : triangles)
		{
			inputs.add_value(triangle.points).add_value(triangle.cutout);
		}

		std::unordered_map<const cutout_mask*, std::size_t> mask_hashes;
		for (const auto& cutout : cutouts)
		{
			const auto [found, added] = mask_hashes.try_emplace(cutout.mask);
			if (added)
			{
				found->second = std::hash<std::vector<bool>>{}(cutout.mask->texels);
			}

			inputs.add_value(cutout.uvs).add_value(found->second);
		}

		const auto words = load_or_build_words(input.cache_path, inputs.value(), build_words);
		if (words.size() >= (1u << 25))
		{
			ZONETOOL_WARNING("gfxworld \"%s\": the sun shadow tree has %zu words, more than a root can reach", map_name.data(), words.size());
			return false;
		}

		auto& config = sst.config;
		config.mipDrop = 0;
		std::copy_n(root_offsets, 3, config.rootOffsets);
		auto& mip = config.uniformMip;
		for (auto i = 0; i < 3; i++)
		{
			mip.wldToPinTransform[i][0] = right[i];
			mip.wldToPinTransform[i][1] = up[i];
			mip.wldToPinTransform[i][2] = forward[i];
		}

		mip.wldToPinTransform[3][0] = -x_center;
		mip.wldToPinTransform[3][1] = -y_center;
		mip.wldToPinTransform[3][2] = z_offset;
		mip.wldToPinTransform[3][3] = 1.0f;
		mip.dimensionInTiles[0] = static_cast<float>(tiles_x);
		mip.dimensionInTiles[1] = static_cast<float>(tiles_y);
		mip.inchesPerTexel = cell;
		mip.spanInInches = span;
		mip.yaw = sun.yaw;
		mip.pitch = sun.pitch;

		const std::string data(reinterpret_cast<const char*>(words.data()), words.size() * sizeof(std::uint32_t));
		auto* tree = allocator.allocate<GfxStreamedShadowTreeBuffer>();
		set_buffer(tree->elements, std::format("shadowTree_{}", map_name), SWT_SST, data);
		tree->mipCount = 1;
		tree->mipByteOffsets = allocator.allocate<std::uint32_t>();
		tree->mipElementCounts = allocator.allocate<std::uint32_t>();
		tree->mipElementCounts[0] = static_cast<std::uint32_t>(words.size());
		tree->totalElementCount = static_cast<std::uint32_t>(words.size());
		tree->fallback = allocator.allocate<GfxShadowTreeBuffer>();
		tree->fallback->elementStrideBytes = sizeof(std::uint32_t);
		tree->fallback->elementCount = 1;
		tree->fallback->elements = allocator.allocate_array<byte>(sizeof(std::uint32_t));
		std::memcpy(tree->fallback->elements, &shadow_tree_far, sizeof(std::uint32_t));
		sst.shadowTree = tree;

		ZONETOOL_INFO("gfxworld \"%s\": sun shadow tree %ux%u tiles, cells of %g units, %zu triangles, %zu with an opacity map, depth span %g, %zu words, %zu of %zu fine blocks", map_name.data(), tiles_x, tiles_y, cell,
			triangles.size(), cutouts.size(), span, words.size(), fine_count, fine_total);
		return true;
	}
}
