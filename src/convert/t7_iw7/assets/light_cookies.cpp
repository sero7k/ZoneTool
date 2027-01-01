#include <std_include.hpp>
#include "../include.hpp"
#include "light_cookies.hpp"

#include "../map_common.hpp"

#include <DirectXTex.h>

namespace zonetool::t7
{
	namespace converter::iw7::light_cookies
	{
		namespace
		{
			constexpr std::array stock_cloud_quantiles =
			{
				0.243f, 0.298f, 0.329f, 0.365f, 0.388f, 0.408f, 0.427f, 0.451f,
				0.471f, 0.494f, 0.518f, 0.537f, 0.557f, 0.588f, 0.631f, 0.698f,
			};

			using vec3 = std::array<float, 3>;

			vec3 cross(const vec3& a, const vec3& b)
			{
				return { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] };
			}

			float dot(const vec3& a, const vec3& b)
			{
				return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
			}

			vec3 perpendicular(const vec3& v)
			{
				auto axis = 0;
				for (auto c = 1; c < 3; c++)
				{
					if (std::abs(v[c]) < std::abs(v[axis]))
					{
						axis = c;
					}
				}
				vec3 out{ -v[0] * v[axis], -v[1] * v[axis], -v[2] * v[axis] };
				out[axis] += 1.0f;
				const auto length = std::sqrt(dot(out, out));
				return { out[0] / length, out[1] / length, out[2] / length };
			}

			float luminance(const slice& cookie, const std::size_t texel)
			{
				const auto* p = &cookie.rgba[texel * 4];
				return 0.2126f * p[0] + 0.7152f * p[1] + 0.0722f * p[2];
			}

			std::vector<float> cloud_cover(const slice& cookie)
			{
				std::vector<float> cover(static_cast<std::size_t>(cookie.width) * cookie.height);
				for (auto i = 0u; i < cover.size(); i++)
				{
					cover[i] = 1.0f - std::clamp(luminance(cookie, i), 0.0f, 1.0f);
				}
				return cover;
			}

			std::pair<float, float> fit_thresholds(std::vector<float> cover)
			{
				std::ranges::sort(cover);
				std::array<float, stock_cloud_quantiles.size()> target{};
				for (auto i = 0u; i < target.size(); i++)
				{
					target[i] = cover[(2 * i + 1) * cover.size() / (2 * target.size())];
				}

				std::pair best{ 0.0f, 1.0f };
				auto best_error = std::numeric_limits<float>::max();
				for (auto l = 0; l < 200; l++)
				{
					for (auto h = l + 1; h <= 200; h++)
					{
						const auto low = l * 0.005f, high = h * 0.005f;
						auto error = 0.0f;
						for (auto i = 0u; i < target.size(); i++)
						{
							const auto d = std::clamp((stock_cloud_quantiles[i] - low) / (high - low), 0.0f, 1.0f) - target[i];
							error += d * d;
						}
						if (error < best_error)
						{
							best_error = error;
							best = { low, high };
						}
					}
				}
				return best;
			}

			float cloud_radius(const slice& cookie, const std::vector<float>& cover)
			{
				constexpr auto n = 64u;
				std::array<float, n * n> cells{};
				std::array<unsigned int, n * n> counts{};
				for (auto y = 0u; y < cookie.height; y++)
				{
					for (auto x = 0u; x < cookie.width; x++)
					{
						const auto cell = y * n / cookie.height * n + x * n / cookie.width;
						cells[cell] += cover[static_cast<std::size_t>(y) * cookie.width + x];
						counts[cell]++;
					}
				}
				auto mean = 0.0f;
				for (auto i = 0u; i < cells.size(); i++)
				{
					cells[i] /= static_cast<float>(std::max(counts[i], 1u));
					mean += cells[i] / cells.size();
				}

				const auto correlation = [&](const unsigned int shift)
				{
					auto sum = 0.0f;
					for (auto y = 0u; y < n; y++)
					{
						for (auto x = 0u; x < n; x++)
						{
							const auto shifted = cells[y * n + (x + shift) % n] + cells[(y + shift) % n * n + x] - 2.0f * mean;
							sum += (cells[y * n + x] - mean) * shifted;
						}
					}
					return sum;
				};

				const auto half = correlation(0) * 0.5f;
				auto previous = half * 2.0f;
				for (auto shift = 1u; half > 0.0f && shift < n / 2; shift++)
				{
					const auto value = correlation(shift);
					if (value < half)
					{
						return (shift - 1 + (previous - half) / (previous - value)) / n;
					}
					previous = value;
				}
				return 0.5f;
			}
		}

		std::optional<slice> decode(const GfxImage* cookies, const int index)
		{
			if (!cookies || !cookies->pixels || index < 0 || index >= static_cast<int>(cookies->depth))
			{
				return {};
			}

			DirectX::Image src{};
			src.width = cookies->width;
			src.height = cookies->height;
			src.format = static_cast<DXGI_FORMAT>(cookies->format);
			if (FAILED(DirectX::ComputePitch(src.format, src.width, src.height, src.rowPitch, src.slicePitch))
				|| src.slicePitch * cookies->depth > cookies->totalSize)
			{
				return {};
			}
			src.pixels = cookies->pixels + src.slicePitch * index;

			DirectX::ScratchImage rgba;
			const auto hr = DirectX::IsCompressed(src.format)
				? DirectX::Decompress(src, DXGI_FORMAT_R32G32B32A32_FLOAT, rgba)
				: DirectX::Convert(src, DXGI_FORMAT_R32G32B32A32_FLOAT, DirectX::TEX_FILTER_DEFAULT, 0.5f, rgba);
			if (FAILED(hr))
			{
				return {};
			}

			slice out{ static_cast<std::uint32_t>(src.width), static_cast<std::uint32_t>(src.height), {} };
			out.rgba.resize(src.width * src.height * 4);
			const auto* image = rgba.GetImage(0, 0, 0);
			for (auto y = 0u; y < out.height; y++)
			{
				std::memcpy(&out.rgba[static_cast<std::size_t>(y) * out.width * 4], image->pixels + y * image->rowPitch, out.width * 4 * sizeof(float));
			}
			return out;
		}

		double luminance_at(const slice& cookie, const double u, const double v)
		{
			const auto x = static_cast<std::size_t>((u - std::floor(u)) * cookie.width) % cookie.width;
			const auto y = static_cast<std::size_t>((v - std::floor(v)) * cookie.height) % cookie.height;
			return luminance(cookie, y * cookie.width + x);
		}

		double filtered_luminance(const slice& cookie, const double u, const double v)
		{
			const auto x = u * cookie.width - 0.5, y = v * cookie.height - 0.5;
			const auto left = std::floor(x), top = std::floor(y);
			const auto at = [&](const double column, const double row)
			{
				return luminance_at(cookie, (column + 0.5) / cookie.width, (row + 0.5) / cookie.height);
			};
			return std::lerp(std::lerp(at(left, top), at(left + 1.0, top), x - left), std::lerp(at(left, top + 1.0), at(left + 1.0, top + 1.0), x - left), y - top);
		}

		double mean_luminance(const slice& cookie)
		{
			auto sum = 0.0;
			const auto count = static_cast<std::size_t>(cookie.width) * cookie.height;
			for (auto i = std::size_t{ 0 }; i < count; i++)
			{
				sum += luminance(cookie, i);
			}
			return sum / static_cast<double>(count);
		}

		bool is_round(const slice& cookie)
		{
			struct ring
			{
				double count = 0.0;
				double sum = 0.0;
				double square_sum = 0.0;
			};
			std::array<ring, 32> rings{};
			ring disc{};
			for (auto y = 0u; y < cookie.height; y++)
			{
				for (auto x = 0u; x < cookie.width; x++)
				{
					const auto distance = std::hypot((x + 0.5) / cookie.width - 0.5, (y + 0.5) / cookie.height - 0.5) * 2.0;
					if (distance >= 1.0)
					{
						continue;
					}
					const double value = luminance(cookie, static_cast<std::size_t>(y) * cookie.width + x);
					for (auto* r : { &rings[static_cast<std::size_t>(distance * rings.size())], &disc })
					{
						r->count += 1.0;
						r->sum += value;
						r->square_sum += value * value;
					}
				}
			}
			const auto deviation = [](const ring& r) { return r.count > 0.0 ? r.square_sum - r.sum * r.sum / r.count : 0.0; };
			auto residual = 0.0;
			for (const auto& r : rings)
			{
				residual += deviation(r);
			}
			return residual < deviation(disc) * 0.25;
		}

		std::string sun_cloud_keys(const GfxWorld* world)
		{
			if (!world || !world->sunVolumes || !world->sunVolumeCount)
			{
				return {};
			}
			const auto& sun = world->sunVolumes[map::main_sun_volume(world)].sun.settings[map::lighting_state()];
			if (!sun.sunCookieIndex || sun.sunCookieIntensity <= 0.0f || sun.sunCookieScale <= 0.0f)
			{
				return {};
			}
			const auto cookie = decode(world->draw.cookieArray, static_cast<int>(sun.sunCookieIndex) - 1);
			if (!cookie)
			{
				ZONETOOL_WARNING("sun clouds: cookie %u \"%s\" does not decode, the sun gets no cloud shadows", sun.sunCookieIndex, sun.sunCookieLightDefName);
				return {};
			}

			const auto cover = cloud_cover(*cookie);
			const auto [low, high] = fit_thresholds(cover);
			const auto radius = cloud_radius(*cookie, cover);
			const auto scale = radius / 0.0558f / sun.sunCookieScale; // stock cloud_shadows radius

			const auto deg2rad = 3.14159265358979f / 180.0f;
			const auto sin_pitch = std::sin(sun.pitch * deg2rad), cos_pitch = std::cos(sun.pitch * deg2rad);
			const auto sin_yaw = std::sin(sun.yaw * deg2rad), cos_yaw = std::cos(sun.yaw * deg2rad);

			const vec3 travel{ cos_pitch * cos_yaw, cos_pitch * sin_yaw, -sin_pitch };
			const auto b = perpendicular(travel);
			const auto c = cross(travel, b);
			const auto sin_angle = std::sin(sun.sunCookieAngle * deg2rad), cos_angle = std::cos(sun.sunCookieAngle * deg2rad);
			vec3 drift{};
			for (auto i = 0; i < 3; i++)
			{
				const auto u = cos_angle * c[i] + sin_angle * b[i];
				const auto v = sin_angle * c[i] - cos_angle * b[i];
				drift[i] = -(sun.sunCookieScroll[0] * u + sun.sunCookieScroll[1] * v) / sun.sunCookieScale;
			}

			const vec3 right{ sin_yaw, -cos_yaw, 0.0f };
			const vec3 up{ sin_pitch * cos_yaw, sin_pitch * sin_yaw, cos_pitch };
			const auto along_right = -dot(drift, right), along_up = -dot(drift, up);
			const auto determinant = right[0] * up[1] - up[0] * right[1];
			auto rate = 0.0f, heading = 0.0f;
			if (std::abs(determinant) > 0.01f)
			{
				const auto x = (along_right * up[1] - up[0] * along_up) / determinant;
				const auto y = (right[0] * along_up - along_right * right[1]) / determinant;
				rate = std::min(std::hypot(x, y), 10000.0f);
				heading = std::atan2(y, x) / deg2rad;
			}

			ZONETOOL_INFO("sun clouds: \"%s\" dims the sun by up to %.0f%%, tile %.0f, drift %.1f units per second; IW7 scale %.0f, rate %.1f, heading %.1f, "
				"thresholds %.3f %.3f", sun.sunCookieLightDefName, sun.sunCookieIntensity * 100.0f, 1.0f / sun.sunCookieScale, std::sqrt(dot(drift, drift)),
				scale, rate, heading, low, high);
			ZONETOOL_WARNING("sun clouds: IW7 draws every map with its own cloud image, \"%s\" keeps its coverage, cloud size and drift but not its shapes",
				sun.sunCookieLightDefName);
			if (sun.sunCookieRotation != 0.0f)
			{
				ZONETOOL_WARNING("sun clouds: \"%s\" turns by %.2f degrees per second, IW7 clouds do not turn", sun.sunCookieLightDefName, sun.sunCookieRotation);
			}

			std::string keys;
			keys += std::format("cloudShadowScale \"{:.1f}\"\n", scale);
			keys += std::format("cloudShadowScrollRate \"{:.2f}\"\n", rate);
			keys += std::format("cloudShadowScrollHeading \"{:.2f}\"\n", heading);
			keys += std::format("cloudShadowOpacity \"{:.4f}\"\n", std::min(sun.sunCookieIntensity, 1.0f));
			keys += std::format("cloudShadowLowThreshold \"{:.3f}\"\n", low);
			keys += std::format("cloudShadowHighThreshold \"{:.3f}\"\n", high);
			return keys;
		}

		sun_clouds::sun_clouds(const GfxWorld* world)
		{
			if (!world || !world->sunVolumes || !world->sunVolumeCount)
			{
				return;
			}

			const auto& sun = world->sunVolumes[map::main_sun_volume(world)].sun.settings[map::lighting_state()];
			if (!sun.sunCookieIndex || sun.sunCookieIntensity <= 0.0f || sun.sunCookieScale <= 0.0f)
			{
				return;
			}

			this->cookie_ = decode(world->draw.cookieArray, static_cast<int>(sun.sunCookieIndex) - 1);
			if (!this->cookie_)
			{
				ZONETOOL_WARNING("sun clouds: cookie %u \"%s\" does not decode, the sun gets no cloud shadows", sun.sunCookieIndex, sun.sunCookieLightDefName);
				return;
			}

			constexpr auto to_radians = std::numbers::pi_v<float> / 180.0f;
			const auto pitch = sun.pitch * to_radians;
			const auto yaw = sun.yaw * to_radians;
			const vec3 travel{ std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), -std::sin(pitch) };
			const auto side = perpendicular(travel);
			const auto across = cross(travel, side);
			const auto sin_angle = std::sin(sun.sunCookieAngle * to_radians) * sun.sunCookieScale;
			const auto cos_angle = std::cos(sun.sunCookieAngle * to_radians) * sun.sunCookieScale;
			for (auto i = 0; i < 3; i++)
			{
				this->u_axis_[i] = cos_angle * across[i] + sin_angle * side[i];
				this->v_axis_[i] = sin_angle * across[i] - cos_angle * side[i];
			}

			this->offset_ = { sun.sunCookieOffset[0], sun.sunCookieOffset[1] };
			this->intensity_ = sun.sunCookieIntensity;
			this->is_moving_ = sun.sunCookieScroll[0] != 0.0f || sun.sunCookieScroll[1] != 0.0f || sun.sunCookieRotation != 0.0f;
			this->mean_ = static_cast<float>(mean_luminance(*this->cookie_));
			if (this->is_moving_)
			{
				ZONETOOL_WARNING("sun clouds: \"%s\" moves, the sun gets its mean level %g", sun.sunCookieLightDefName, this->mean_);
			}
			else
			{
				ZONETOOL_INFO("sun clouds: \"%s\" shades the sun", sun.sunCookieLightDefName);
			}
		}

		bool sun_clouds::has_image() const
		{
			return this->cookie_.has_value();
		}

		float sun_clouds::level_at(const float position[3]) const
		{
			if (!this->cookie_)
			{
				return 1.0f;
			}

			auto level = this->mean_;
			if (!this->is_moving_)
			{
				const vec3 point{ position[0], position[1], position[2] };
				level = static_cast<float>(filtered_luminance(*this->cookie_, dot(point, this->u_axis_) + this->offset_[0], dot(point, this->v_axis_) + this->offset_[1]));
			}

			return std::lerp(1.0f, level, this->intensity_);
		}

		const slice* sun_clouds::get_still_image() const
		{
			return this->cookie_ && !this->is_moving_ ? &*this->cookie_ : nullptr;
		}

		std::array<std::array<float, 4>, 2> sun_clouds::get_rows() const
		{
			const auto& u = this->u_axis_;
			const auto& v = this->v_axis_;
			return {{{u[0], u[1], u[2], this->offset_[0]}, {v[0], v[1], v[2], this->offset_[1]}}};
		}

		float sun_clouds::get_intensity() const
		{
			return this->intensity_;
		}

		float sun_clouds::get_mean_level() const
		{
			return std::lerp(1.0f, this->mean_, this->intensity_);
		}
	}
}
