#include <std_include.hpp>
#include "converter.hpp"
#include "sea.hpp"
#include "sea_shader.hpp"
#include "../look.hpp"

#include <DirectXPackedVector.h>

#include <complex>
#include <execution>

namespace zonetool::t9::converter::t7::sea // T9 runs an FFT ocean on the GPU, BO3 gets loops of its cascades and its main waves in the vertex shader
{
	namespace
	{
		const auto units_per_meter = 39.3701f;
		const auto gravity = 9.81f;
		const auto pi = std::numbers::pi_v<float>;
		const auto fft_size = 256u; // of a T9 cascade
		const auto map_size = 2048u;
		const auto flow_size = 64u; // cells over the plane
		const auto widest_plane = 524288.0f; // T9 has 6.3 million units, the edge is two pixels below the horizon

		const auto calm_from = 1500.0f; // units from the ship, the vertex waves end where they look like a lattice
		const auto calm_to = 5000.0f;
		const auto rough_from = 12000.0f; // the waves get smaller than a pixel
		const auto rough_to = 60000.0f;
		const auto mask_size = 512u;
		const auto loop_frames = 128u;
		const std::array loop_seconds{16.0f, 16.0f, 12.8f, 4.0f}; // seven frames for the shortest wave of a cascade
		const auto bo3_foam_layer = 2; // the one that T9 never fades out, BO3 has one picture for all layers

		const auto wave_share = 0.45f; // matched to a Cold War picture of Hijacked, the next two as well
		const auto sky_share = 0.56f;
		const std::array water_body{0.09f, 0.17f, 0.155f}; // of the sky

		using complex = std::complex<float>;

		GfxWorldWaves waves{};
		std::optional<sea_light> light;
		std::unordered_map<std::string, sea_plane> planes;
		std::unordered_map<std::string, std::string> written_materials;

		struct wave_lattice // all waves that fit a square tile
		{
			float size; // meters
			std::vector<float> energy; // variance of the height, map_size x map_size
		};

		struct main_wave
		{
			std::array<float, 2> k; // radians per meter
			float amplitude; // meters
			float choppiness;
		};

		struct random_source // of the T9 spectrum
		{
			std::uint32_t state;

			float next()
			{
				this->state = (this->state * 1103515245u + 12345u) & 0x7FFFFFFF;
				return static_cast<float>(this->state) / 2147483647.0f;
			}

			float next_normal()
			{
				const auto radius = std::sqrt(-2.0f * std::log(std::max(this->next(), 1e-9f)));
				return radius * std::cos(2.0f * pi * this->next());
			}
		};

		float square(const float value)
		{
			return value * value;
		}

		float get_ship_distance(const sea_plane& plane, const float x, const float y)
		{
			return std::hypot(std::max({plane.ship[0] - x, 0.0f, x - plane.ship[2]}), std::max({plane.ship[1] - y, 0.0f, y - plane.ship[3]}));
		}

		float get_step(const float value, const float from, const float to)
		{
			const auto position = std::clamp((value - from) / (to - from), 0.0f, 1.0f);
			return position * position * (3.0f - 2.0f * position);
		}

		float get_frequency(const float k)
		{
			return std::sqrt(gravity * k * (1.0f + square(k / 370.0f)));
		}

		float get_wave_number(const unsigned int index, const float size, const unsigned int count = map_size)
		{
			return 2.0f * pi / size * static_cast<float>(index < count / 2 ? static_cast<int>(index) : static_cast<int>(index) - static_cast<int>(count));
		}

		float get_spectrum(const float kx, const float ky) // Elfouhaily et al. 1997 (0x7FF6E453F390)
		{
			const auto wind = waves.windSpeed;
			const auto age = waves.inverseAge;
			const auto k = std::hypot(kx, ky);
			const auto speed = get_frequency(k) / k;
			const auto peak = gravity * square(age / wind);
			const auto peak_speed = get_frequency(peak) / peak;
			const auto roughness = 3.7e-5f * square(wind) / gravity * std::pow(wind / peak_speed, 0.9f);
			const auto friction = 0.41f * wind / std::log(10.0f / roughness);

			const auto low_cut = std::exp(-1.25f * square(peak / k));
			const auto enhancement = age < 1.0f ? 1.7f : 1.7f + 6.0f * std::log(age);
			const auto spread = 0.08f * (1.0f + 4.0f / (age * age * age));
			const auto root = std::sqrt(k / peak) - 1.0f;
			const auto long_shape = low_cut * std::pow(enhancement, std::exp(-square(root) / (2.0f * square(spread)))) * std::exp(-age / std::sqrt(10.0f) * root);
			const auto long_waves = 0.5f * 0.006f * std::sqrt(age) * peak_speed / speed * long_shape;

			const auto slowest = 0.23f;
			const auto short_level = 0.01f * (1.0f + (friction < slowest ? 1.0f : 3.0f) * std::log(friction / slowest));
			const auto short_waves = 0.5f * short_level * slowest / speed * std::exp(-0.25f * square(k / 370.0f - 1.0f)) * low_cut;

			const auto along = (kx * std::cos(waves.windDirection) + ky * std::sin(waves.windDirection)) / k;
			const auto direction = std::tanh(std::log(2.0f) / 4.0f + 4.0f * std::pow(speed / peak_speed, 2.5f) + 0.13f * friction / slowest * std::pow(slowest / speed, 2.5f));
			const auto side = along < 0.0f ? 1.0f - waves.upwindDamping : 1.0f;
			const auto density = (get_look().native_sea > 0.0f ? 1.0f : square(wave_share)) * waves.amplitude * 2.0f * side * (long_waves + short_waves) * (1.0f + direction * (2.0f * square(along) - 1.0f)) / (2.0f * pi * square(square(k)));
			return std::isfinite(density) ? std::max(density, 0.0f) : 0.0f;
		}

		unsigned int get_cascade(const float k)
		{
			auto cascade = 0u;
			while (cascade < 3 && k >= pi * fft_size / waves.sizes[cascade])
			{
				cascade++;
			}

			return cascade;
		}

		float get_tile_meters() // the smallest T9 cascade that holds five of the main waves
		{
			const auto main_length = 2.0f * pi / (gravity * square(waves.inverseAge / waves.windSpeed));
			auto size = waves.sizes[0];
			for (const auto candidate : waves.sizes)
			{
				size = candidate >= 5.0f * main_length ? std::min(size, candidate) : size;
			}

			return size;
		}

		const wave_lattice& get_lattice()
		{
			static wave_lattice lattice{};
			if (lattice.energy.empty())
			{
				lattice.size = get_tile_meters();
				lattice.energy.resize(map_size * map_size);
				const auto cell = square(2.0f * pi / lattice.size);
				for (auto y = 0u; y < map_size; y++)
				{
					for (auto x = y ? 0u : 1u; x < map_size; x++)
					{
						lattice.energy[y * map_size + x] = get_spectrum(get_wave_number(x, lattice.size), get_wave_number(y, lattice.size)) * cell;
					}
				}
			}

			return lattice;
		}

		void transform(complex* values, const unsigned int stride, const unsigned int size) // inverse FFT without the division
		{
			std::vector<complex> line(size);
			const auto bits = std::countr_zero(size);
			for (auto i = 0u; i < size; i++)
			{
				auto reversed = 0u;
				for (auto b = 0; b < bits; b++)
				{
					reversed |= (i >> b & 1) << (bits - 1 - b);
				}

				line[reversed] = values[i * stride];
			}

			for (auto length = 2u; length <= size; length *= 2)
			{
				for (auto i = 0u; i < length / 2; i++)
				{
					const auto turn = std::polar(1.0f, 2.0f * pi * static_cast<float>(i) / static_cast<float>(length));
					for (auto start = i; start < size; start += length)
					{
						const auto odd = line[start + length / 2] * turn;
						line[start + length / 2] = line[start] - odd;
						line[start] += odd;
					}
				}
			}

			for (auto i = 0u; i < size; i++)
			{
				values[i * stride] = line[i];
			}
		}

		void transform(std::vector<complex>& grid, const unsigned int size)
		{
			const auto lines = std::views::iota(0u, size);
			std::for_each(std::execution::par, lines.begin(), lines.end(), [&](const unsigned int y) { transform(grid.data() + y * size, 1, size); });
			std::for_each(std::execution::par, lines.begin(), lines.end(), [&](const unsigned int x) { transform(grid.data() + x, size, size); });
		}

		float get_mirror(const double variance) // Bruneton et al. 2010, mean Fresnel at the horizon
		{
			return 1.0f / (1.0f + 22.7f * std::pow(static_cast<float>(variance), 0.75f));
		}

		float get_open_sky(const float roughness) // PS 4c2b006b52be1c05, how far the mirror of the probe follows the light on the water
		{
			const auto power = std::log2(std::max(2.0f / square(square(roughness)) - 2.0f, 1e-6f));
			const auto rough = 4.364185f + 0.352942f * power - (2.419086f - 0.142299f * power) * (6.0f - 0.352942f * power);
			return std::exp2(std::max(0.705882f * power - 1.950897f, rough));
		}

		struct normal_map
		{
			std::string name;
			float range; // slope at the end of the scale
			float mirror; // share of the sky that rough water shows at the horizon
		};

		normal_map dump_normals(const std::string& name, const std::array<float, 4>& normal_scale)
		{
			const auto& lattice = get_lattice();
			const auto count = map_size * map_size;
			random_source random{waves.seed};
			std::vector<complex> height(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto amplitude = std::sqrt(lattice.energy[i] * 0.5f);
				const auto real = random.next_normal();
				height[i] = complex(real, random.next_normal()) * amplitude;
			}

			std::vector<complex> slopes(count), squeezes(count);
			for (auto y = 0u; y < map_size; y++)
			{
				for (auto x = 0u; x < map_size; x++)
				{
					const auto kx = get_wave_number(x, lattice.size);
					const auto ky = get_wave_number(y, lattice.size);
					const auto k = std::hypot(kx, ky);
					if (k <= 0.0f || x == map_size / 2 || y == map_size / 2)
					{
						continue;
					}

					const auto opposite = (map_size - y) % map_size * map_size + (map_size - x) % map_size;
					const auto wave = (height[y * map_size + x] + std::conj(height[opposite])) * std::sqrt(0.5f);
					const auto cascade = get_cascade(k);
					slopes[y * map_size + x] = wave * complex(0.0f, 1.0f) * complex(kx, ky) * normal_scale[cascade];
					squeezes[y * map_size + x] = wave * complex(-kx * kx / k, -ky * ky / k) * waves.choppiness[cascade];
				}
			}

			transform(slopes, map_size);
			transform(squeezes, map_size);
			const std::array to_sun{std::cos(light->sun_azimuth), std::sin(light->sun_azimuth)};
			const auto steepest = 0.48f * std::tan(std::max(light->sun_height, 0.05f)); // BO3 divides by N.L, its blend of four samples doubles a slope
			std::vector<std::array<float, 2>> result(count);
			std::vector<float> sizes(count);
			auto variance = 0.0;
			for (auto i = 0u; i < count; i++)
			{
				result[i] = {slopes[i].real() / std::max(1.0f + squeezes[i].real(), 0.2f), slopes[i].imag() / std::max(1.0f + squeezes[i].imag(), 0.2f)};
				const auto excess = std::max(result[i][0] * to_sun[0] + result[i][1] * to_sun[1] - steepest, 0.0f);
				result[i] = {result[i][0] - excess * to_sun[0], result[i][1] - excess * to_sun[1]};
				sizes[i] = std::max(std::abs(result[i][0]), std::abs(result[i][1]));
				variance += (square(result[i][0]) + square(result[i][1])) * 0.5 / count;
			}

			const auto last = sizes.begin() + static_cast<std::ptrdiff_t>(count * 0.998);
			std::ranges::nth_element(sizes, last);
			const auto range = std::max(*last, 0.01f);
			std::vector<std::uint8_t> texels(count * 4, 0xFF);
			for (auto i = 0u; i < count; i++)
			{
				for (auto c = 0; c < 2; c++)
				{
					texels[i * 4 + c] = static_cast<std::uint8_t>(std::lround(std::clamp(0.5f - result[i][c] / range * 0.5f, 0.0f, 1.0f) * 255.0f));
				}

				texels[i * 4 + 2] = 0;
			}

			const auto mirror = get_mirror(variance);
			ZONETOOL_INFO("sea: normal map of %g m, slopes up to %g, mean square %g, mirror %g", lattice.size, range, variance, mirror);
			return {image::dump_texels(name, map_size, map_size, texels, DXGI_FORMAT_BC5_UNORM, zonetool::t7::IMG_SEMANTIC_NORMAL_MAP), range, mirror};
		}

		struct wave_loop // a cascade as a texture array, one slice a frame
		{
			std::string name;
			float range; // slope at the end of the scale
			double variance;
		};

		wave_loop dump_loop(const std::string& name, const unsigned int cascade, const std::array<float, 4>& normal_scale)
		{
			const auto count = fft_size * fft_size;
			const auto size = waves.sizes[cascade];
			const auto shortest = pi * fft_size / size;
			const auto longest = cascade == 1 ? 0.0f : pi * fft_size / waves.sizes[cascade - 1]; // the first cascade is empty, its waves would be longer than the main wave
			random_source random{waves.seed + cascade};
			std::vector<complex> height(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto kx = get_wave_number(i % fft_size, size, fft_size);
				const auto ky = get_wave_number(i / fft_size, size, fft_size);
				const auto k = std::hypot(kx, ky);
				const auto real = random.next_normal();
				const auto imaginary = random.next_normal();
				const auto energy = k > longest && k < shortest ? get_spectrum(kx, ky) * square(2.0f * pi / size) : 0.0f;
				height[i] = complex(real, imaginary) * std::sqrt(energy * 0.25f);
			}

			std::vector<std::vector<std::array<float, 2>>> frames(loop_frames);
			for (auto frame = 0u; frame < loop_frames; frame++)
			{
				std::vector<complex> slopes(count), squeezes(count);
				for (auto i = 0u; i < count; i++)
				{
					const auto x = i % fft_size, y = i / fft_size;
					const auto kx = get_wave_number(x, size, fft_size);
					const auto ky = get_wave_number(y, size, fft_size);
					const auto k = std::hypot(kx, ky);
					if (k <= 0.0f)
					{
						continue;
					}

					const auto turns = std::max(std::round(get_frequency(k) * loop_seconds[cascade] / (2.0f * pi)), 1.0f);
					const auto turn = std::polar(1.0f, -2.0f * pi * std::fmod(turns * static_cast<float>(frame) / loop_frames, 1.0f));
					const auto opposite = (fft_size - y) % fft_size * fft_size + (fft_size - x) % fft_size;
					const auto wave = height[i] * turn + std::conj(height[opposite] * turn);
					slopes[i] = wave * complex(0.0f, 1.0f) * complex(kx, ky) * normal_scale[cascade];
					squeezes[i] = wave * complex(-kx * kx / k, -ky * ky / k) * waves.choppiness[cascade];
				}

				transform(slopes, fft_size);
				transform(squeezes, fft_size);
				frames[frame].resize(count);
				for (auto i = 0u; i < count; i++)
				{
					frames[frame][i] = {slopes[i].real() / std::max(1.0f + squeezes[i].real(), 0.2f), slopes[i].imag() / std::max(1.0f + squeezes[i].imag(), 0.2f)};
				}
			}

			wave_loop result{name, 0.01f, 0.0};
			for (const auto& slope : frames | std::views::join)
			{
				result.range = std::max({result.range, std::abs(slope[0]), std::abs(slope[1])});
				result.variance += (square(slope[0]) + square(slope[1])) * 0.5 / count / loop_frames;
			}

			std::vector<std::vector<std::uint8_t>> layers(loop_frames, std::vector<std::uint8_t>(count * 4, 0xFF));
			for (auto frame = 0u; frame < loop_frames; frame++)
			{
				for (auto i = 0u; i < count; i++)
				{
					for (auto c = 0; c < 2; c++)
					{
						layers[frame][i * 4 + c] = static_cast<std::uint8_t>(std::lround((0.5f + frames[frame][i][c] / result.range * 0.5f) * 255.0f));
					}
				}
			}

			image::dump_layers(name, fft_size, layers, DXGI_FORMAT_BC5_UNORM);
			ZONETOOL_INFO("sea: cascade of %g m, slopes up to %g, mean square %g", size, result.range, result.variance);
			return result;
		}

		struct wave_motion
		{
			float speed; // meters per second
			float spread; // radians
		};

		wave_motion get_motion() // of the waves that the normal map shows
		{
			const auto& lattice = get_lattice();
			auto weight = 0.0, speed = 0.0, angle = 0.0;
			for (auto y = 0u; y < map_size; y++)
			{
				for (auto x = 0u; x < map_size; x++)
				{
					const auto kx = get_wave_number(x, lattice.size);
					const auto ky = get_wave_number(y, lattice.size);
					const auto k = std::hypot(kx, ky);
					if (k > 0.0f)
					{
						const auto share = static_cast<double>(lattice.energy[y * map_size + x] * k * k);
						const auto turn = std::remainder(std::atan2(ky, kx) - waves.windDirection, 2.0f * pi);
						weight += share;
						speed += share * get_frequency(k) / k;
						angle += share * turn * turn;
					}
				}
			}

			return {static_cast<float>(speed / weight), static_cast<float>(std::sqrt(angle / weight))};
		}

		std::string dump_flow(const std::string& name, const float spread)
		{
			random_source random{waves.seed};
			std::vector<std::uint8_t> texels(flow_size * flow_size * 4, 0xFF);
			for (auto i = 0u; i < flow_size * flow_size; i++)
			{
				const auto angle = waves.windDirection + spread * std::clamp(random.next_normal(), -2.0f, 2.0f);
				texels[i * 4] = static_cast<std::uint8_t>(std::lround((0.5f + 0.5f * std::cos(angle)) * 255.0f));
				texels[i * 4 + 1] = static_cast<std::uint8_t>(std::lround((0.5f - 0.5f * std::sin(angle)) * 255.0f));
				texels[i * 4 + 2] = 0;
			}

			return image::dump_texels(name, flow_size, flow_size, texels, DXGI_FORMAT_R8G8B8A8_UNORM, zonetool::t7::IMG_SEMANTIC_UNKNOWN);
		}

		std::array<main_wave, 3> find_main_waves() // three bands of the same energy
		{
			struct wave
			{
				float k;
				float angle;
				float energy;
			};

			const auto& lattice = get_lattice();
			std::vector<wave> list;
			auto total = 0.0;
			for (auto y = 0u; y < map_size; y++)
			{
				for (auto x = 0u; x < map_size; x++)
				{
					const auto energy = lattice.energy[y * map_size + x];
					if (energy > 1e-9f)
					{
						const auto kx = get_wave_number(x, lattice.size);
						const auto ky = get_wave_number(y, lattice.size);
						list.push_back({std::hypot(kx, ky), std::remainder(std::atan2(ky, kx) - waves.windDirection, 2.0f * pi), energy});
						total += energy;
					}
				}
			}

			std::ranges::sort(list, {}, &wave::k);
			std::array<main_wave, 3> result{};
			auto next = list.begin();
			for (auto band = 0u; band < 3; band++)
			{
				auto energy = 0.0, k = 0.0, angle = 0.0;
				while (next != list.end() && energy < total / 3.0)
				{
					energy += next->energy;
					k += static_cast<double>(next->energy) * next->k;
					angle += static_cast<double>(next->energy) * square(next->angle);
					++next;
				}

				if (energy > 0.0)
				{
					const auto length = static_cast<float>(k / energy);
					const auto side = band == 0 ? 0.0f : band == 1 ? 1.0f : -1.0f;
					const auto direction = waves.windDirection + side * static_cast<float>(std::sqrt(angle / energy));
					result[band] = {{length * std::cos(direction), length * std::sin(direction)}, static_cast<float>(std::sqrt(2.0 * energy)), waves.choppiness[get_cascade(length)]};
					ZONETOOL_INFO("sea: wave %u, %g m long, %g m high", band, 2.0f * pi / length, 2.0f * result[band].amplitude);
				}
			}

			return result;
		}

		using ramp = std::vector<std::array<float, 4>>;

		ramp read_ramp(const GfxImage* source)
		{
			const auto loaded = source ? zonetool::t9::load_image(source) : std::nullopt;
			if (!loaded || !loaded->GetImageCount())
			{
				return {};
			}

			const auto& surface = *loaded->GetImage(0, 0, 0);
			DirectX::ScratchImage texels;
			const auto result = DirectX::IsCompressed(surface.format) ? DirectX::Decompress(surface, DXGI_FORMAT_R32G32B32A32_FLOAT, texels)
				: DirectX::Convert(surface, DXGI_FORMAT_R32G32B32A32_FLOAT, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, texels);
			if (FAILED(result))
			{
				return {};
			}

			const auto* values = reinterpret_cast<const std::array<float, 4>*>(texels.GetPixels() + texels.GetImage(0, 0, 0)->rowPitch * (surface.height / 2));
			return {values, values + surface.width};
		}

		std::array<float, 4> sample(const ramp& values, const float position)
		{
			return values[std::min(static_cast<std::size_t>(std::clamp(position, 0.0f, 1.0f) * static_cast<float>(values.size())), values.size() - 1)];
		}

		float get_position(const unsigned int texel, const unsigned int size, const float width) // the uv is 0 in the middle
		{
			return (static_cast<float>(texel < size / 2 ? static_cast<int>(texel) : static_cast<int>(texel) - static_cast<int>(size)) + 0.5f) / size * width;
		}

		std::uint8_t get_roughness(const sea_plane& plane, const unsigned int x, const unsigned int y, const unsigned int size)
		{
			const auto distance = get_ship_distance(plane, get_position(x, size, plane.width), get_position(y, size, plane.width));
			return static_cast<std::uint8_t>(std::lround(get_step(distance, rough_from, rough_to) * 255.0f));
		}

		std::string dump_calm_mask(const std::string& name, const sea_plane& plane)
		{
			std::vector<std::uint8_t> texels(mask_size * mask_size * 4);
			for (auto i = 0u; i < mask_size * mask_size; i++)
			{
				texels[i * 4] = get_roughness(plane, i % mask_size, i / mask_size, mask_size);
				texels[i * 4 + 3] = 0xFF;
			}

			return image::dump_texels(name, mask_size, mask_size, texels, DXGI_FORMAT_BC7_UNORM, zonetool::t7::IMG_SEMANTIC_UNKNOWN);
		}

		struct foam_mask
		{
			std::string name;
			std::array<float, 3> milk{}; // light of the air bubbles under the surface
		};

		foam_mask dump_foam(const std::string& name, const material::sea_material& sea, const sea_plane& plane) // PS 4c2b006b52be1c05
		{
			const auto& amounts = plane.foam;
			const auto shares = read_ramp(sea.foam_ramp);
			const auto colors = read_ramp(sea.foam_color_ramp);
			if (amounts.empty() || shares.empty() || colors.empty())
			{
				return {};
			}

			std::array<float, 4> average{0.5f, 0.5f, 0.5f, 0.5f};
			for (auto i = 0u; i < average.size(); i++)
			{
				average[i] = sea.foam_maps[i] ? image::get_average_value(sea.foam_maps[i]).value_or(0.5f) : 1.0f;
			}

			const auto texture_level = std::log(std::clamp(average[bo3_foam_layer], 0.05f, 0.95f));
			foam_mask result{};
			std::array<double, 3> milk{};
			auto milk_weight = 0.0;
			std::vector<std::uint8_t> texels(amounts.size() * 4, 0xFF);
			for (auto i = 0u; i < amounts.size(); i++)
			{
				const auto amount = amounts[i];
				const auto share = amount > 0.0f ? sample(shares, amount) : std::array{0.0f, 0.0f, 0.0f, 0.0f};
				const auto color = amount > 0.0f ? sample(colors, amount) : std::array{0.0f, 0.0f, 0.0f, 0.0f};
				auto pattern = 1.0f - (1.0f - average[3]) * sea.foam_layers[3][2];
				for (auto layer = 0; layer < 3; layer++)
				{
					pattern -= (1.0f - average[layer]) * share[layer];
				}

				const auto foam = amount > 0.0f ? std::clamp(share[3] - 1.0f + pattern, 0.0f, 1.0f) : 0.0f;
				const auto exponent = foam > 0.0f ? std::clamp(std::log(std::min(foam, 0.999f)) / texture_level, 0.05f, 20.0f) : 20.0f;
				texels[i * 4] = get_roughness(plane, i % map_size, i / map_size, map_size);
				texels[i * 4 + 1] = static_cast<std::uint8_t>(std::lround(std::clamp(color[3], 0.0f, 1.0f) * 255.0f));
				texels[i * 4 + 2] = static_cast<std::uint8_t>(std::lround((20.0f - exponent) / 19.95f * 255.0f));
				milk_weight += color[3];
				for (auto c = 0; c < 3; c++)
				{
					milk[c] += static_cast<double>(color[c]) * color[3];
				}
			}

			for (auto c = 0; milk_weight > 0.0 && c < 3; c++)
			{
				result.milk[c] = static_cast<float>(milk[c] / milk_weight);
			}

			result.name = image::dump_texels(name, map_size, map_size, texels, DXGI_FORMAT_BC7_UNORM, zonetool::t7::IMG_SEMANTIC_UNKNOWN);
			return result;
		}

		std::vector<float> scale_color(const std::array<float, 3>& color, const float scale)
		{
			return {color[0] * scale, color[1] * scale, color[2] * scale};
		}

		void add_vertex_waves(std::map<std::string, std::vector<float>, std::less<>>& constants, const float width_in_meters)
		{
			static const auto main_waves = find_main_waves();
			std::vector amplitudes(4, 0.0f), steepness(4, 0.0f), frequencies(4, 0.0f);
			for (auto i = 0u; i < main_waves.size(); i++)
			{
				const auto& wave = main_waves[i];
				const auto k = std::max(std::hypot(wave.k[0], wave.k[1]), 1e-6f);
				constants[std::format("wave{}K", i)] = {wave.k[0] * width_in_meters, wave.k[1] * width_in_meters, wave.k[0] / k, wave.k[1] / k};
				amplitudes[i] = wave.amplitude * units_per_meter;
				steepness[i] = wave.choppiness;
				frequencies[i] = get_frequency(k);
			}

			auto steepest = 0.0f;
			for (auto i = 0u; i < main_waves.size(); i++)
			{
				steepest += steepness[i] * main_waves[i].amplitude * std::hypot(main_waves[i].k[0], main_waves[i].k[1]);
			}

			std::ranges::transform(steepness, steepness.begin(), [steepest](const float value) { return value * std::min(0.6f / std::max(steepest, 0.001f), 1.0f); }); // near 1 the crests fold
			constants["waveAmplitude"] = amplitudes;
			constants["waveSteepness"] = steepness;
			constants["waveFrequency"] = frequencies;
		}

		std::string dump_ramps(const std::string& name, const material::sea_material& sea)
		{
			const auto shares = read_ramp(sea.foam_ramp);
			const auto colors = read_ramp(sea.foam_color_ramp);
			const auto width = 1024u;
			const auto height = 4u;
			std::vector<std::uint8_t> texels(width * height * 4);
			for (auto i = 0u; !shares.empty() && !colors.empty() && i < width * height; i++)
			{
				const auto value = sample(i / width < height / 2 ? shares : colors, (static_cast<float>(i % width) + 0.5f) / width);
				for (auto c = 0; c < 4; c++)
				{
					texels[i * 4 + c] = static_cast<std::uint8_t>(std::lround(std::clamp(value[c], 0.0f, 1.0f) * 255.0f));
				}
			}

			return image::dump_texels(name, width, height, texels, DXGI_FORMAT_R8G8B8A8_UNORM, zonetool::t7::IMG_SEMANTIC_UNKNOWN);
		}

		std::string dump_native(const Material* source, const material::sea_material& sea, const float width)
		{
			const auto name = xhash_name(source->name);
			static std::map<std::array<float, 4>, std::array<wave_loop, 3>> loops;
			auto& cascades = loops[sea.normal_scale];
			auto variance = 0.0;
			std::vector tiles(4, 0.0f), frames(4, static_cast<float>(loop_frames)), ranges(4, 0.0f);
			for (auto i = 0u; i < cascades.size(); i++)
			{
				const auto cascade = i + 1;
				if (cascades[i].name.empty())
				{
					cascades[i] = dump_loop(std::format("sea_cascade{}_{:08x}_n", cascade, image::hash_name(std::format("{}{}{}{}{}{}", waves.seed, waves.windSpeed, waves.windDirection,
						waves.inverseAge, waves.amplitude, sea.normal_scale[cascade]))), cascade, sea.normal_scale);
				}

				variance += cascades[i].variance;
				tiles[i] = 1.0f / (waves.sizes[cascade] * units_per_meter);
				frames[i] = static_cast<float>(loop_frames) / loop_seconds[cascade];
				ranges[i] = cascades[i].range;
			}

			std::map<std::string, std::vector<float>, std::less<>> constants
			{
				{"useVertexWaves", {std::bit_cast<float>(sea.has_foam ? 1u : 0u)}}, // the far plane has no vertices for it
				{"waveTiles", tiles},
				{"waveFrames", frames},
				{"waveRanges", ranges},
				{"waterBody", {light->water[0], light->water[1], light->water[2], sea.foam_layers[3][2]}},
				{"foamTint", {sea.foam_color[0], sea.foam_color[1], sea.foam_color[2], sea.has_foam ? 1.0f : 0.0f}},
				{"roughness", {sea.reflection[0], sea.highlights[0], sea.highlights[1], get_look().sky_picture}},
				{"highlights", {sea.highlights[2], sea.highlights[3], get_mirror(variance * square(wave_share)), get_open_sky(sea.reflection[0])}},
				{"roughDistance", {rough_from, rough_to, 0.0f, 0.0f}},
			};

			auto& scroll = constants["foamScroll"];
			for (const auto& layer : sea.foam_layers)
			{
				scroll.insert(scroll.end(), layer.begin(), layer.end());
			}

			add_vertex_waves(constants, width / units_per_meter);
			std::map<std::uint32_t, std::string> images
			{
				{0x59D30D0F, cascades[0].name},
				{0x6592A6E, cascades[1].name},
				{0x73502222, cascades[2].name},
			};
			if (sea.has_foam)
			{
				images[0xA0AB1041] = image::dump_channels(name + "_foam_m", 2048, sea.foam_maps);
				images[0x67098A9B] = dump_ramps(name + "_foam_ramps", sea);
			}

			return material::dump_sea(source, constants, images, pixel_shader);
		}
	}

	void set_world(const Districts* districts)
	{
		const auto* world = districts ? gfxworld::find_world(districts) : nullptr;
		waves = world ? world->waves : GfxWorldWaves{};
		light = districts ? sun::get_sea_light(districts) : std::nullopt;
		planes.clear();
		written_materials.clear();
		if (waves.enabled & 1)
		{
			ZONETOOL_INFO("sea: wind %g m/s, inverse age %g, amplitude %g, cascades %g %g %g %g m", waves.windSpeed, waves.inverseAge, waves.amplitude, waves.sizes[0], waves.sizes[1],
				waves.sizes[2], waves.sizes[3]);
		}
	}

	float get_width(const std::span<const float> positions)
	{
		auto half = 0.0f;
		for (auto i = 0u; i + 2 < positions.size(); i += 3)
		{
			half = std::max({half, std::abs(positions[i]), std::abs(positions[i + 1])});
		}

		return std::min(half * 2.0f, widest_plane);
	}

	void clear_plane(const Material* source)
	{
		planes[xhash_name(source->name)] = {};
	}

	void limit_bounds(const float* origin, float* mins, float* maxs)
	{
		for (auto axis = 0; axis < 2; axis++)
		{
			mins[axis] = std::max(mins[axis], origin[axis] - widest_plane * 0.5f);
			maxs[axis] = std::min(maxs[axis], origin[axis] + widest_plane * 0.5f);
		}
	}

	float get_tile_size()
	{
		return waves.enabled & 1 ? get_tile_meters() * units_per_meter : 4096.0f;
	}

	void find_ship(const Material* source, const std::span<const float> positions, const std::span<const XSurfaceVertex> vertices)
	{
		std::array<float, 4> ship{FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX};
		for (auto v = 0u; v < vertices.size(); v++)
		{
			if ((vertices[v].color >> 16 & 0xFF) >= 32) // foam
			{
				for (auto axis = 0; axis < 2; axis++)
				{
					ship[axis] = std::min(ship[axis], positions[v * 3 + axis]);
					ship[axis + 2] = std::max(ship[axis + 2], positions[v * 3 + axis]);
				}
			}
		}

		planes[xhash_name(source->name)].ship = ship[0] <= ship[2] ? ship : std::array{0.0f, 0.0f, 0.0f, 0.0f};
	}

	void place(const Material* source, const std::span<float> positions, const std::span<XSurfaceVertex> vertices, const std::span<const std::uint16_t> indices, const float width)
	{
		const auto up = xmodel::pack_unit({0.0f, 0.0f, 1.0f}) | 0xC0000000;
		const auto east = xmodel::pack_unit({1.0f, 0.0f, 0.0f}) | 0xC0000000;
		auto& plane = planes[xhash_name(source->name)];
		for (auto v = 0u; v < vertices.size(); v++)
		{
			for (auto axis = 0; axis < 2; axis++)
			{
				auto& position = positions[v * 3 + axis];
				position = std::clamp(position, width * -0.5f, width * 0.5f);
				vertices[v].texCoord[axis] = DirectX::PackedVector::XMConvertFloatToHalf(position / width);
			}

			const auto waves_left = 1.0f - get_step(get_ship_distance(plane, positions[v * 3], positions[v * 3 + 1]), calm_from, calm_to);
			vertices[v].color = (vertices[v].color & 0xFFFFFF00) | static_cast<std::uint32_t>(std::lround(static_cast<float>(vertices[v].color & 0xFF) * waves_left));
			vertices[v].color = (vertices[v].color & 0x00FFFFFF) | (vertices[v].color >> 16 & 0xFF) << 24; // foam, the vertex shader passes the alpha
			vertices[v].normal = up;
			vertices[v].tangent = east;
		}

		plane.width = width;
		const auto sea = material::read_sea(source);
		if (!sea || !sea->has_foam)
		{
			return;
		}

		if (plane.foam.empty())
		{
			plane.foam.resize(map_size * map_size);
		}

		const auto scale = static_cast<float>(map_size) / width;
		for (auto t = 0u; t + 2 < indices.size(); t += 3)
		{
			std::array<std::array<float, 3>, 3> corners{};
			for (auto c = 0u; c < 3; c++)
			{
				const auto v = indices[t + c];
				corners[c] = {positions[v * 3] * scale, positions[v * 3 + 1] * scale, static_cast<float>(vertices[v].color >> 16 & 0xFF) / 255.0f};
			}

			const auto& [a, b, d] = corners;
			const auto area = (b[0] - a[0]) * (d[1] - a[1]) - (d[0] - a[0]) * (b[1] - a[1]);
			if (area == 0.0f || std::max({a[2], b[2], d[2]}) <= 0.0f)
			{
				continue;
			}

			const auto first_x = static_cast<int>(std::floor(std::min({a[0], b[0], d[0]}))), last_x = static_cast<int>(std::ceil(std::max({a[0], b[0], d[0]})));
			const auto first_y = static_cast<int>(std::floor(std::min({a[1], b[1], d[1]}))), last_y = static_cast<int>(std::ceil(std::max({a[1], b[1], d[1]})));
			for (auto y = first_y; y <= last_y; y++)
			{
				for (auto x = first_x; x <= last_x; x++)
				{
					const auto px = static_cast<float>(x) + 0.5f - a[0], py = static_cast<float>(y) + 0.5f - a[1];
					const auto share_b = (px * (d[1] - a[1]) - py * (d[0] - a[0])) / area;
					const auto share_d = (py * (b[0] - a[0]) - px * (b[1] - a[1])) / area;
					if (share_b >= -0.001f && share_d >= -0.001f && share_b + share_d <= 1.001f)
					{
						const auto index = (static_cast<unsigned int>(y) % map_size) * map_size + static_cast<unsigned int>(x) % map_size;
						plane.foam[index] = std::max(plane.foam[index], a[2] + share_b * (b[2] - a[2]) + share_d * (d[2] - a[2]));
					}
				}
			}
		}
	}

	std::string dump_material(const Material* source)
	{
		const auto name = xhash_name(source->name);
		auto& written = written_materials[name];
		if (!written.empty())
		{
			return written;
		}

		const auto sea = material::read_sea(source);
		const auto found = planes.find(name);
		if (!sea || !(waves.enabled & 1) || found == planes.end() || !light)
		{
			ZONETOOL_WARNING("sea \"%s\": the map has no waves or no sky for it, it stays flat and black", name.data());
			return written = material::dump_sea(source, {}, {});
		}

		const auto width = found->second.width;
		if (get_look().native_sea > 0.0f)
		{
			return written = dump_native(source, *sea, width);
		}

		const auto width_in_meters = width / units_per_meter;
		static std::map<std::array<float, 4>, normal_map> normal_maps;
		auto& normals = normal_maps[sea->normal_scale];
		if (normals.name.empty())
		{
			normals = dump_normals(std::format("sea_waves_{:08x}_n", image::hash_name(std::format("{}{}{}{}{}{}", waves.seed, waves.windSpeed, waves.windDirection, waves.inverseAge,
				waves.amplitude, sea->normal_scale[3]))), sea->normal_scale);
		}

		static const auto motion = get_motion();
		const auto tile = get_tile_meters();
		const auto foam = dump_foam(name + "_foam_m", *sea, found->second);
		const auto tiles = width_in_meters / tile;
		const auto refraction = 0.556917f; // PS 4c2b006b52be1c05
		const std::vector body{light->sky[0] * water_body[0], light->sky[1] * water_body[1], light->sky[2] * water_body[2]};
		std::map<std::string, std::vector<float>, std::less<>> constants
		{
			{"normalMapScale", {tiles, tiles}},
			{"flowParams", {static_cast<float>(flow_size), motion.speed / tile, 1.0f, 1.0f}},
			{"noiseParams", {0.0f, 0.0f, 0.0f, 0.0f}},
			{"useOrientedNormalMap", {0.0f}},
			{"scaleNormalsWithFlow", {0.0f}},
			{"normalScale", {normals.range * 2.0f, -normals.range}},
			{"reflectionGloss", {image::roughness_to_gloss(sea->reflection[0])}},
			{"probeReflectionLevel", {0.02f}}, // BO3 has no Fresnel on it, the sky is in the grazing colour
			{"SSRLevel", {0.0f}},
			{"horizonControl", {0.0f, 0.0f}},
			{"horizonColor", {0.0f, 0.0f, 0.0f}},
			{"shoreUVControl", {1.0f, 1.0f, 0.0f, 0.0f}},
			{"waterColorShallow", scale_color(light->sky, sky_share)},
			{"waterColorDeep", scale_color(light->sky, sky_share * normals.mirror)},
			{"waterColorShallowScatter", body},
			{"waterColorDeepScatter", body},
			{"foamColor", scale_color(sea->foam_color, 1.0f)},
			{"foamColorScale", {0.25f}},
			{"foamSpacing", {20.0f, -19.95f, 0.05f}},
			{"foamWaveIncrease", {0.0f}},
			{"useFoam", {std::bit_cast<float>(foam.name.empty() ? 0u : 1u)}},
			{"useVertexWaves", {std::bit_cast<float>(sea->has_foam ? 1u : 0u)}}, // the far plane has no vertices for it
		};

		std::vector<float> powers{0.0f, 0.0f, 0.02f, 0.98f}, levels{0.0f, 0.0f, 0.0f, 0.0f};
		for (auto lobe = 0; lobe < 2; lobe++) // GGX alpha to a Blinn power
		{
			powers[lobe] = 2.0f / square(sea->highlights[lobe]) - 2.0f;
			levels[lobe] = sea->highlights[lobe + 2] * (powers[lobe] + 2.0f) * 0.5f;
		}

		constants["controlVar0"] = powers;
		constants["controlVar1"] = levels;

		add_vertex_waves(constants, width_in_meters);
		std::array<std::vector<float>, 2> scroll, scale;
		for (auto layer = 0u; layer < 4; layer++)
		{
			const auto& values = sea->foam_layers[layer];
			scroll[layer / 2].insert(scroll[layer / 2].end(), {values[0] * values[3], values[1] * values[3]});
			scale[layer / 2].insert(scale[layer / 2].end(), 2, values[3] * width);
		}

		constants["foamMaskScroll01"] = scroll[0];
		constants["foamMaskScroll23"] = scroll[1];
		constants["foamMaskScale01"] = scale[0];
		constants["foamMaskScale23"] = scale[1];

		std::map<std::uint32_t, std::string> images
		{
			{0x6592A6E, dump_flow(name + "_flow_c", motion.spread)},
			{0x59D30D0F, normals.name},
			{0xA0AB1041, image::dump_flat_color({foam.milk[0] * refraction, foam.milk[1] * refraction, foam.milk[2] * refraction}, 1.0f)},
			{0x67098A9B, foam.name.empty() ? dump_calm_mask(name + "_calm_m", found->second) : foam.name},
		};
		if (sea->foam_maps[bo3_foam_layer] && image::dump(sea->foam_maps[bo3_foam_layer]))
		{
			images[0x9E7BA008] = xhash_name(sea->foam_maps[bo3_foam_layer]->name);
		}

		ZONETOOL_INFO("sea \"%s\": %g units wide, %g tiles, waves run %g m/s, sky %g %g %g, body %g %g %g, foam %s", name.data(), width, tiles, motion.speed, light->sky[0], light->sky[1],
			light->sky[2], body[0], body[1], body[2], foam.name.empty() ? "no" : "yes");
		return written = material::dump_sea(source, constants, images);
	}

	std::string dump_coast(const Material* source, const material::wave_layers& layers)
	{
		const auto repeat = std::max(1u, static_cast<unsigned int>(std::lround(std::abs(layers.fine[0] / layers.coarse[0])))); // the finer copy has to fit the tile
		const auto reflection = 0.1f; // PS 7a47e6fab539e574 mirrors with a GGX alpha of 0.01
		std::map<std::string, std::vector<float>, std::less<>> constants
		{
			{"normalMapScale", {1.0f, 1.0f}},
			{"flowParams", {0.000001f, layers.speed / static_cast<float>(repeat), 1.0f, 1.0f}}, // one cell, all waves move as the finer copy
			{"noiseParams", {0.0f, 0.0f, 0.0f, 0.0f}},
			{"useOrientedNormalMap", {0.0f}},
			{"scaleNormalsWithFlow", {0.0f}},
			{"normalAdjustAndGloss", {layers.range[0] * 2.0f, layers.range[1] * 2.0f, image::roughness_to_gloss(reflection) / 17.0f}},
			{"opacityScale", {1.0f, 1.0f}},
			{"useFoam", {0.0f}},
		};
		std::map<std::uint32_t, std::string> images
		{
			{TEXTURE_SLOT_FLOW_MAP, image::dump_flat_color({(1.0f - layers.fine[2]) * 0.5f, (1.0f + layers.fine[3]) * 0.5f, 0.0f}, 1.0f)},
		};
		if (const auto normals = image::dump_wave_normal(layers.map, repeat, zonetool::t7::IMG_SEMANTIC_NORMAL_MAP))
		{
			images[TEXTURE_SLOT_NORMAL_MAP] = *normals;
		}

		if (!light)
		{
			ZONETOOL_WARNING("coast \"%s\": the map has no sky for it, its water has no colour", xhash_name(source->name).data());
			constants["opacityScale"] = {0.0f, 0.0f};
			return material::dump_coast(source, constants, images);
		}

		const auto width = 256u, height = 4u;
		std::vector<std::uint8_t> texels(width * height * 4);
		for (auto i = 0u; i < width * height; i++) // scene x rgb x (1 - a) + colour x a
		{
			const auto depth = (std::exp2((static_cast<float>(i % width) + 0.5f) / width * 12.0f) - 1.0f) * 0.5f; // u = log2(2 x depth + 1) / 12
			std::array<float, 3> passed{};
			std::ranges::transform(light->extinction, passed.begin(), [depth](const float value) { return std::exp2(-depth * value); });
			const auto clear = std::max((passed[0] + passed[1] + passed[2]) / 3.0f, 0.0001f);
			for (auto c = 0; c < 4; c++)
			{
				texels[i * 4 + c] = static_cast<std::uint8_t>(std::lround(std::clamp(c < 3 ? passed[c] / clear : 1.0f - clear, 0.0f, 1.0f) * 255.0f));
			}
		}

		images[TEXTURE_SLOT_COLOR_RAMP] = image::dump_texels("water_depth_ramp", width, height, texels, DXGI_FORMAT_R8G8B8A8_UNORM, zonetool::t7::IMG_SEMANTIC_UNKNOWN);
		images[TEXTURE_SLOT_COLOR_MAP] = image::dump_flat_color(light->color, 1.0f);
		ZONETOOL_INFO("coast \"%s\": %g units a tile, %u finer, waves run %g units/s, colour %g %g %g, half depth %g %g %g", xhash_name(source->name).data(), 1.0f / std::abs(layers.coarse[0]), repeat,
			layers.speed / static_cast<float>(repeat) / std::abs(layers.coarse[0]), light->color[0], light->color[1], light->color[2], 1.0f / light->extinction[0], 1.0f / light->extinction[1], 1.0f / light->extinction[2]);
		return material::dump_coast(source, constants, images);
	}
}
