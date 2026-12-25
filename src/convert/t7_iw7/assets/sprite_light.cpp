#include <std_include.hpp>
#include "../include.hpp"
#include "sprite_light.hpp"

#include "comworld.hpp"
#include "light_fit.hpp"
#include "world_lightgrid.hpp"
#include "../map_common.hpp"

#include <formats/lightgrid/probes.hpp>
#include <formats/lightgrid/sh.hpp>

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace sprite_light
		{
			namespace
			{
				constexpr auto direct_share = 0.25; // fx_compute_sprite_light

				double iw7_level(const zonetool::iw7::ComPrimaryLight& light, const float (&p)[3])
				{
					double to_light[3], tube_sq = 0.0, along = 0.0;
					for (auto k = 0; k < 3; k++)
					{
						to_light[k] = static_cast<double>(light.origin[k]) - p[k];
						tube_sq += static_cast<double>(light.bulbLength[k]) * light.bulbLength[k];
						along -= to_light[k] * light.bulbLength[k];
					}
					if (tube_sq > 0.0)
					{
						along = std::clamp(along / tube_sq, -1.0, 1.0);
						for (auto k = 0; k < 3; k++)
						{
							to_light[k] += along * light.bulbLength[k];
						}
					}

					const auto distance = std::max(std::hypot(to_light[0], to_light[1], to_light[2]), 1e-3);
					auto edge = std::clamp((1.0 - distance / light.radius) / light.distanceFalloff, 0.0, 1.0);
					if (light.type == zonetool::iw7::GFX_LIGHT_TYPE_SPOT)
					{
						const auto facing = (to_light[0] * light.dir[0] + to_light[1] * light.dir[1] + to_light[2] * light.dir[2]) / distance;
						edge *= std::clamp((facing - light.cosHalfFovOuter) / (light.cosHalfFovInner - light.cosHalfFovOuter), 0.0, 1.0);
					}
					const auto bulb = std::max(static_cast<double>(light.bulbRadius), 1.0);
					const auto falloff = std::min(bulb * bulb / (distance * distance), 1.0) * edge * edge * (3.0 - 2.0 * edge);
					return std::min(falloff, 0.001) / (bulb * bulb); // fx_lighting_attenuation_clamp
				}
			}

			evaluator::evaluator(const GfxWorld* world)
				: sun_(comworld::convert_sun(world))
				, blockers_(world)
				, probes_(world, map::lighting_state())
			{
				for (auto v = 0u; v < this->probes_.volume_count(); v++)
				{
					this->probes_.load(v);
				}

				const auto& dir = this->sun_.dir;
				const auto level = std::max(std::hypot(static_cast<double>(dir[0]), dir[1]), 1e-6);
				const double right[3] = { -dir[1] / level, dir[0] / level, 0.0 };
				const double up[3] = { -dir[2] * right[1], dir[2] * right[0], level };
				std::ranges::copy(right, this->sun_right_);
				std::ranges::copy(up, this->sun_up_);
			}

			double evaluator::transmitted(const sprite& s, const float (&p)[3]) const
			{
				if (!s.opacity || s.size < 0.1f)
				{
					return 1.0;
				}
				auto x = 0.0, y = 0.0;
				for (auto k = 0; k < 3; k++)
				{
					x += (p[k] - s.centre[k]) * this->sun_right_[k] / s.size;
					y += (p[k] - s.centre[k]) * this->sun_up_[k] / s.size;
				}
				if (std::max(std::abs(x), std::abs(y)) >= 1.0)
				{
					return 1.0;
				}
				return 1.0 - (*s.opacity)[static_cast<int>((1.0 - y) * 4.0) * 8 + static_cast<int>((x + 1.0) * 4.0)];
			}

			levels evaluator::at(const sprite& s, const std::vector<sprite>& casters) const
			{
				const auto& p = s.centre;
				const auto& grid = world_lightgrid::probes_built();
				auto outside = false;
				double view[2] = { 1.0, 0.0 };
				for (auto k = 0; k < 3 && grid; k++)
				{
					outside |= p[k] < grid->lo[k] || p[k] > grid->hi[k];
				}
				if (outside)
				{
					view[0] = (grid->lo[0] + grid->hi[0]) * 0.5 - p[0];
					view[1] = (grid->lo[1] + grid->hi[1]) * 0.5 - p[1];
				}
				const auto distance = std::max(std::hypot(view[0], view[1]), 1e-6);

				const double centre[3] = { p[0], p[1], p[2] };
				auto bo3_sun = 0.0, iw7_sun = static_cast<double>(world_lightmap::sun_fraction(this->blockers_, this->sun_.dir, p, nullptr));
				auto seen = 1;
				for (auto i = 0; i < 64; i++) // fx_compute_sprite_light
				{
					const auto along = ((i % 8) / 3.5 - 1.0) * s.size;
					const auto above = ((i / 8) / 3.5 - 1.0) * s.size;
					const double at[3] = { p[0] + view[1] / distance * along, p[1] - view[0] / distance * along, p[2] + above };
					const float point[3] = { static_cast<float>(at[0]), static_cast<float>(at[1]), static_cast<float>(at[2]) };
					const double open = world_lightmap::sun_fraction(this->blockers_, this->sun_.dir, point, nullptr);
					auto through = this->transmitted(s, point);
					for (const auto& caster : casters)
					{
						through *= std::pow(this->transmitted(caster, point), caster.alive);
					}
					bo3_sun += open * through / 64.0;
					if (!this->blockers_.blocked(centre, at))
					{
						iw7_sun += open;
						seen++;
					}
				}
				iw7_sun = outside ? 1.0 : iw7_sun / seen; // no sun shadow behind the cascades

				float ambient[56][3], sh[27];
				this->probes_.diffuse(this->probes_.volume_at(p), p, lightgrid_sh::grid_basis_dirs, 56, ambient);
				lightgrid_probes::project_sh(ambient, lightgrid_sh::grid_basis_dirs, 56, map::bo3_light_scale, sh);

				levels out{};
				for (auto c = 0; c < 3; c++)
				{
					constexpr auto mean_of_l0 = 0.28209479; // IW7 lights a sprite with L0 itself
					const auto sun = static_cast<double>(this->sun_.color[c]);
					out.bo3[c] = sun / map::sun_diffuse_brdf_balance * direct_share * bo3_sun + sh[c * 9] * mean_of_l0;
					out.iw7[c] = sun * this->sun_.dir[2] * iw7_sun + (outside ? grid->fallback[c] : sh[c * 9]);
				}

				const auto* lights = comworld::converted();
				const auto& sources = comworld::drawn_lights();
				for (auto k = 0u; k < sources.size(); k++)
				{
					const auto& source = sources[k];
					const auto& light = lights->primaryLights[k + 2];
					const auto bo3 = light_fit::level_in_air(*source.config, { p[0], p[1], p[2] }) * source.brightness * direct_share;
					const auto iw7 = iw7_level(light, p);
					for (auto c = 0; c < 3; c++)
					{
						out.bo3[c] += source.config->_color[c] * bo3;
						out.iw7[c] += light.color[c] * iw7;
					}
				}
				return out;
			}
		}
	}
}
