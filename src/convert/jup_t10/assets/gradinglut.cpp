#include <std_include.hpp>

#include "../include.hpp"
#include "gradinglut.hpp"

#include <cmath>

namespace zonetool::jup::converter::t10::grading_lut
{
	namespace
	{
		color multiply(const matrix& m, const color& c)
		{
			color result{};
			for (auto row = 0u; row < 3; row++)
			{
				result[row] = m[row][0] * c[0] + m[row][1] * c[1] + m[row][2] * c[2];
			}
			return result;
		}

		color clamp_negative(color c)
		{
			for (auto& value : c)
			{
				value = std::max(value, 0.0);
			}
			return c;
		}

		double pq_decode(const double value)
		{
			const auto power = std::pow(std::max(value, 1e-9), 1.0 / 78.84375);
			return std::pow(std::max(power - 0.8359375, 0.0) / (18.8515625 - 18.6875 * power), 1.0 / 0.1593017578125);
		}

		double pq_encode(const double value)
		{
			const auto power = std::pow(std::max(value, 0.0), 0.1593017578125);
			return std::pow((0.8359375 + 18.8515625 * power) / (1.0 + 18.6875 * power), 78.84375);
		}

		color sample_clut(const char* clut, const color& c)
		{
			std::array<unsigned int, 3> cell{};
			color fraction{};
			for (auto axis = 0u; axis < 3; axis++)
			{
				const auto position = std::clamp(pq_encode(c[axis] / 1024.0), 0.0, 1.0) * 31.0;
				cell[axis] = std::min(static_cast<unsigned int>(position), 30u);
				fraction[axis] = position - cell[axis];
			}

			color result{};
			for (auto corner = 0u; corner < 8; corner++)
			{
				const std::array<unsigned int, 3> offset{corner & 1, (corner >> 1) & 1, corner >> 2};
				auto weight = 1.0;
				for (auto axis = 0u; axis < 3; axis++)
				{
					weight *= offset[axis] ? fraction[axis] : 1.0 - fraction[axis];
				}

				const auto texel = ((cell[2] + offset[2]) * 32 + cell[1] + offset[1]) * 32 + cell[0] + offset[0];
				unsigned short rgba[4]{};
				std::memcpy(rgba, clut + texel * sizeof(rgba), sizeof(rgba));
				for (auto axis = 0u; axis < 3; axis++)
				{
					result[axis] += rgba[axis] / 65535.0 * weight;
				}
			}

			for (auto& value : result)
			{
				value = pq_decode(value) * 1024.0;
			}
			return result;
		}

		double aces_segmented_spline(const double value)
		{
			static const std::array<double, 6> low{-4.0, -4.0, -3.1573765773, -0.4852499958, 1.8477324706, 1.8477324706};
			static const std::array<double, 6> high{-0.7185482425, 2.0810307172, 3.6681241237, 4.0, 4.0, 4.0};

			const auto stops = std::log2(std::max(value, 5.960464e-08));
			const auto decades = stops * std::log10(2.0);
			if (decades <= -5.260178)
			{
				return 1e-4;
			}

			if (decades >= 4.673812)
			{
				return 1e4;
			}

			const auto is_low = decades < -0.7447275;
			const auto& coefficients = is_low ? low : high;
			const auto knot = is_low ? stops * 0.2 + 3.494786 : stops / 6.0 + 0.4123218;
			const auto index = std::min(static_cast<unsigned int>(knot), 3u);
			const auto t = knot - index;
			const auto a = coefficients[index];
			const auto b = coefficients[index + 1];
			const auto c = coefficients[index + 2];
			return std::pow(10.0, t * t * (0.5 * c - b + 0.5 * a) + t * (b - a) + 0.5 * (a + b));
		}

		double aces_glow(const color& c, const double saturation)
		{
			const auto chroma = std::sqrt(std::max(c[2] * (c[2] - c[1]) + c[1] * (c[1] - c[0]) + c[0] * (c[0] - c[2]), 0.0));
			const auto luminance = (c[0] + c[1] + c[2] + 1.75 * chroma) / 3.0;
			const auto ramp = std::max(1.0 - std::abs((saturation - 0.4) * 2.5), 0.0);
			const auto side = saturation > 0.4 ? 1.0 : saturation < 0.4 ? -1.0 : 0.0;
			const auto gain = (side * (1.0 - ramp * ramp) + 1.0) * 0.025;
			if (luminance <= 0.16 / 3.0)
			{
				return gain;
			}
			return luminance >= 0.16 ? 0.0 : (0.08 / luminance - 0.5) * gain;
		}

		color aces_reference_transform(const color& rec2020)
		{
			static const matrix rec2020_to_ap0{{{0.6790857, 0.1577009, 0.1632134}, {0.04600195, 0.8590544, 0.09494331}, {-0.00057392, 0.02846776, 0.9721062}}};
			static const matrix ap0_to_ap1{{{1.451439, -0.2365107, -0.2149286}, {-0.07655376, 1.17623, -0.09967595}, {0.00831613, -0.00603245, 0.9977162}}};
			static const matrix desaturation{{{0.9708892, 0.02696328, 0.00214758}, {0.01088916, 0.9869633, 0.00214758}, {0.01088916, 0.02696328, 0.9621475}}};
			static const matrix ap1_to_ap0{{{0.6954522, 0.1406786, 0.1638691}, {0.04479455, 0.8596709, 0.09553432}, {-0.00552587, 0.00402521, 1.001501}}};
			static const matrix ap0_to_rec2020{{{1.490409, -0.2661709, -0.2242385}, {-0.0801675, 1.182167, -0.1019997}, {0.00322759, -0.03477646, 1.031549}}};

			auto c = multiply(rec2020_to_ap0, rec2020);
			const auto [low, high] = std::ranges::minmax(c);
			const auto saturation = (std::max(high, 1e-10) - std::max(low, 1e-10)) / std::max(high, 0.01);
			const auto glow = 1.0 + aces_glow(c, saturation);
			for (auto& value : c)
			{
				value *= glow;
			}

			c = multiply(desaturation, clamp_negative(multiply(ap0_to_ap1, clamp_negative(c))));
			for (auto& value : c)
			{
				value = aces_segmented_spline(value);
			}
			return multiply(ap0_to_rec2020, multiply(ap1_to_ap0, c));
		}

		color jup_display_color(const color& rec2020)
		{
			static const matrix rec2020_to_rec709{{{1.6605, -0.5877, -0.0728}, {-0.1246, 1.133, -0.0084}, {-0.0182, -0.1006, 1.1187}}};
			static const color luminance_weights{0.2627, 0.678, 0.0593};

			auto c = clamp_negative(aces_reference_transform(clamp_negative(rec2020)));
			auto luminance = 0.0;
			auto compressed = 0.0;
			for (auto axis = 0u; axis < 3; axis++)
			{
				c[axis] /= 333.0; // sdr peak dvar 0x1726D2DA4B5CD3CD
				luminance += luminance_weights[axis] * c[axis];
				compressed += luminance_weights[axis] * (c[axis] < 0.15 ? c[axis] : 0.15 + 0.85 * (1.0 - std::exp2(-1.697288 * (c[axis] - 0.15))));
			}

			for (auto& value : c)
			{
				value *= compressed / std::max(luminance, 1e-9);
			}
			return multiply(rec2020_to_rec709, c);
		}

		double t10_curve_input(const double display) // inverse of sub_69B4340
		{
			const auto excess = std::max(display - 0.8, 0.0);
			const auto y = std::clamp(display, 0.0, 0.8) + 0.15 * (1.0 - std::exp(-excess / 0.15)); // white limit for the 32 step grid
			const auto f = (y + std::sqrt(y * y + 4.0 * 0.041 * y)) * 0.5;
			const auto ratio = std::pow(f / 1.048014, 1.0 / 1.15);
			return 0.917217 * ratio / (1.0 - ratio);
		}

		color t10_display_input(const color& rec709)
		{
			static const matrix rec709_to_cone{{{0.5627674, 0.3235166, 0.1137159}, {0.07775458, 0.7495772, 0.1726679}, {0.06466919, 0.1919986, 0.7433321}}};
			static const matrix cone_to_rec2020{{{1.130302, -0.02039285, -0.1099093}, {-0.02554705, 1.31085, -0.2853023}, {-0.09259863, -0.1646531, 1.257252}}};

			auto cone = multiply(rec709_to_cone, rec709);
			std::ranges::transform(cone, cone.begin(), t10_curve_input);
			return multiply(cone_to_rec2020, cone);
		}

		double t10_uncompressed_peak(const double peak)
		{
			const auto excess = peak - 0.4608;
			if (excess <= 0.0)
			{
				return peak;
			}

			const auto slope = excess * 1.848873;
			return 0.4608 + excess / std::sqrt(1.0 - slope * slope);
		}

		unsigned int pack_pixel(const std::array<unsigned int, 3>& rgb)
		{
			return rgb[0] | rgb[1] << 10 | rgb[2] << 20 | 3u << 30;
		}

		template <typename T>
		std::vector<std::uint32_t> make_strip(const T& texel_at)
		{
			std::vector<std::uint32_t> pixels(1024 * 32);
			for (auto b = 0u; b < 32; b++)
			{
				for (auto g = 0u; g < 32; g++)
				{
					for (auto r = 0u; r < 32; r++)
					{
						pixels[g * 1024 + b * 32 + r] = pack_pixel(texel_at(std::array{r, g, b}));
					}
				}
			}
			return pixels;
		}
	}

	std::vector<std::uint32_t> convert(const char* clut)
	{
		return make_strip([&](const std::array<unsigned int, 3>& texel)
		{
			color input{};
			std::ranges::transform(texel, input.begin(), [](const unsigned int index) { return pq_decode(index / 31.0); });

			const auto peak = std::ranges::max(input);
			for (auto& value : input)
			{
				value *= t10_uncompressed_peak(peak) / std::max(peak, 1e-9) * 100.0 * std::exp2(1.5); // JUP base exposure
			}

			const auto output = t10_display_input(jup_display_color(sample_clut(clut, input)));
			std::array<unsigned int, 3> encoded{};
			std::ranges::transform(output, encoded.begin(), [](const double value)
			{
				return static_cast<unsigned int>(std::lround(std::clamp(pq_encode(value / 100.0), 0.0, 1.0) * 1023.0));
			});
			return encoded;
		});
	}

	std::vector<std::uint32_t> identity()
	{
		return make_strip([](std::array<unsigned int, 3> texel)
		{
			for (auto& value : texel)
			{
				value *= 33;
			}
			return texel;
		});
	}
}
