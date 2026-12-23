#include <std_include.hpp>
#include "../include.hpp"
#include "comworld.hpp"

#include "../map_common.hpp"

#include <iw7/assets/comworld.hpp>
#include "material_texture.hpp"
#include "gfximage.hpp"
#include "light_cookies.hpp"
#include "light_fit.hpp"
#include "../map_entities.hpp"
#include "../parallel.hpp"
#include <utils/string.hpp>

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace comworld
		{
			namespace
			{
				utils::memory::allocator persistent_allocator;
				zonetool::iw7::ComWorld* last_converted = nullptr;
				const ComWorld* last_source = nullptr;
				std::vector<unsigned int> light_remap;
				std::vector<drawn_light> last_drawn;

				struct flicker_light
				{
					unsigned int index;
					int slice;
					float scroll[2];
					float offset[2];
					float intensity;
					float origin[3];
					bool spot;
				};
				std::vector<flicker_light> flicker_lights;

				struct script_light
				{
					unsigned int index;
					float origin[3];
					bool spot;
					std::string exploder;
				};
				std::vector<script_light> script_lights;

				constexpr auto pi = 3.14159265358979f;

				const auto start_lighting_state = map::lighting_state();

				constexpr auto min_color_length_sq = 0.001f; // BO3 light cull threshold (0x141CBF070)

				constexpr auto stock_shadow_softness = 0.55f;
				constexpr auto stock_shadow_bias = 0.4f;
				constexpr auto stock_shadow_area = 0.0018f;
				constexpr auto stock_rotation_limit = 1.0f;
				constexpr auto stock_light_def = "light_point_linear";

				void normalize(float* v)
				{
					const auto len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
					if (len > 0.0f)
					{
						v[0] /= len;
						v[1] /= len;
						v[2] /= len;
					}
				}

				bool is_drawn_at_start(const GfxConfig_Light& light)
				{
					if (!(light.lightStateMask & (1u << start_lighting_state)))
					{
						return false;
					}

					if (light.exploderDisabled)
					{
						return false;
					}

					const auto len_sq = light._color[0] * light._color[0] + light._color[1] * light._color[1]
						+ light._color[2] * light._color[2];
					return len_sq >= min_color_length_sq;
				}

				unsigned int unique_entity_id(const std::uint32_t guid, const unsigned int index,
					std::unordered_set<unsigned int>& used)
				{
					auto id = guid;
					auto salt = index + 1;
					while (!id || used.contains(id))
					{
						id = (id ^ (salt * 0x9E3779B1u)) * 0x85EBCA6Bu;
						salt++;
					}
					used.insert(id);
					return id;
				}

				bool projection_up(const GfxConfig_Light& light, float* up)
				{
					for (auto c = 0; c < 3; c++)
					{
						up[c] = light.nonSunShadowTransform[c][1];
					}

					const auto len = std::sqrt(up[0] * up[0] + up[1] * up[1] + up[2] * up[2]);
					if (!(len > 1e-6f))
					{
						return false;
					}

					normalize(up);
					return true;
				}

				struct conversion_stats
				{
					unsigned int moved = 0;
					unsigned int sized = 0;
					unsigned int poor = 0;
					unsigned int cookie_or_ies = 0;
					unsigned int spec_scale = 0;
					unsigned int up_fallback = 0;
				};

				void convert_local_light(const GfxConfig_Light& src, zonetool::iw7::ComPrimaryLight& dst, const unsigned int index,
					std::unordered_set<unsigned int>& used_ids, conversion_stats& stats)
				{
					const auto is_spot = src.type == LIGHT_TYPE_SPOT;
					dst.type = is_spot ? zonetool::iw7::GFX_LIGHT_TYPE_SPOT : zonetool::iw7::GFX_LIGHT_TYPE_OMNI;

					dst.canUseShadowMap = is_spot && src.shadowQuality != SHADOW_QUALITY_NONE
						&& src.shadowQuality != SHADOW_QUALITY_INVALID;
					dst.needsDynamicShadows = dst.canUseShadowMap && src.shadowUpdate != SHADOW_UPDATE_NEVER;
					dst.isVolumetric = src.volumetric;
					dst.exponent = 0;
					dst.transientZoneList = 0;
					dst.entityId = unique_entity_id(src.guid, index, used_ids);
					dst.uvIntensity = 0.0f;
					dst.irIntensity = 0.0f;
					dst.fadeOffsetRt[0] = 0.0f;
					dst.fadeOffsetRt[1] = 0.0f;

					if (is_spot)
					{
						for (auto c = 0; c < 3; c++)
						{
							dst.dir[c] = src.wldDir[c];
						}
						normalize(dst.dir);
						if (!projection_up(src, dst.up))
						{
							dst.up[0] = 0.0f;
							dst.up[1] = 1.0f;
							dst.up[2] = 0.0f;
							stats.up_fallback++;
						}
					}
					else
					{
						dst.dir[0] = 0.0f;
						dst.dir[1] = 0.0f;
						dst.dir[2] = 1.0f;
						dst.up[0] = 0.0f;
						dst.up[1] = 1.0f;
						dst.up[2] = 0.0f;
					}

					stats.cookie_or_ies += src.lightDefName[0] != '\0';
					stats.spec_scale += src.specScale != 1.0f;

					dst.shadowSoftness = stock_shadow_softness;
					dst.shadowBias = stock_shadow_bias;
					dst.shadowArea = stock_shadow_area;
					dst.rotationLimit = stock_rotation_limit;
					dst.translationLimit = 0.0f;
					dst.defName = stock_light_def;
				}

				void apply_fit(const light_fit::iw7_light& fit, const GfxConfig_Light& src, const float cookie_scale,
					zonetool::iw7::ComPrimaryLight& dst)
				{
					const auto scale = static_cast<float>(fit.power) * src.exploderFade * cookie_scale * map::bo3_light_scale;
					for (auto c = 0; c < 3; c++)
					{
						dst.origin[c] = static_cast<float>(fit.origin[c]);
						dst.color[c] = src._color[c] * scale;
						dst.bulbLength[c] = fit.tube ? src.bulbDirAndLength[c] * (src.bulbDirAndLength[3] * 0.5f) : 0.0f;
					}
					dst.radius = static_cast<float>(fit.radius);
					dst.distanceFalloff = static_cast<float>(fit.falloff);
					dst.bulbRadius = static_cast<float>(fit.bulb_radius);
					dst.cosHalfFovOuter = static_cast<float>(fit.cos_outer);
					dst.cosHalfFovInner = static_cast<float>(fit.cos_inner);
				}

				const GfxGlobalLightSettings* find_sun(const GfxWorld* world)
				{
					if (!world || !world->sunVolumes)
					{
						return nullptr;
					}

					const auto main = map::main_sun_volume(world);
					if (world->sunVolumes[main].sun.lightStateMask & (1u << start_lighting_state))
					{
						return &world->sunVolumes[main].sun.settings[start_lighting_state];
					}
					for (auto i = 0u; i < world->sunVolumeCount; i++)
					{
						const auto& volume = world->sunVolumes[i];
						if (volume.sun.lightStateMask & (1u << start_lighting_state))
						{
							return &volume.sun.settings[start_lighting_state];
						}
					}

					return nullptr;
				}

			}

			zonetool::iw7::ComPrimaryLight convert_sun(const GfxWorld* world)
			{
				zonetool::iw7::ComPrimaryLight dst{};
				dst.type = zonetool::iw7::GFX_LIGHT_TYPE_DIR;
				const auto* sun = find_sun(world);
				if (!sun)
				{
					return dst;
				}

				const auto pitch = sun->pitch * (pi / 180.0f);
				const auto yaw = sun->yaw * (pi / 180.0f);
				dst.dir[0] = -std::cos(pitch) * std::cos(yaw);
				dst.dir[1] = -std::cos(pitch) * std::sin(yaw);
				dst.dir[2] = std::sin(pitch);
				normalize(dst.dir);

				for (auto c = 0; c < 3; c++)
				{
					dst.color[c] = sun->color[c] * sun->intensity * map::bo3_light_scale * map::sun_diffuse_brdf_balance;
				}
				return dst;
			}

			zonetool::iw7::ComWorld* convert(ComWorld* asset, const GfxWorld* world, utils::memory::allocator& allocator)
			{
				auto* new_asset = allocator.allocate<zonetool::iw7::ComWorld>();
				new_asset->name = allocator.duplicate_string(map::bsp_name(asset->name));
				new_asset->isInUse = 1;
				new_asset->useForwardPlus = 1;
				new_asset->bakeQuality = 3;

				light_remap.assign(asset->primaryLightCount, 0);

				if (option("light_trace"))
				{
					for (auto i = 0u; i < asset->primaryLightCount; i++)
					{
						const auto& c = asset->primaryLights[i].config;
						ZONETOOL_INFO("light trace %u: type %d guid %08x origin %.2f %.2f %.2f colour %.4f %.4f %.4f dAtt %.3f cut %.2f %.2f "
							"edge %.3f %.3f state %x exploder %d fade %.3f def \"%s\" cookie angle %.3f rot %.3f scale %.3f %.3f scroll %.3f %.3f "
							"offset %.3f %.3f cookieIndex %d cull %.1f %.1f %.1f - %.1f %.1f %.1f cullRadius %.1f wldDir %.3f %.3f %.3f cos %.4f final %.4f ortho %.2f vol %d volCookies %d volSamples %u volScale %.3f "
							"spec %.5f shadow %d %d round %.5f shape %.4f %.4f %.4f %.4f bulb %.3f len %.3f %.3f %.3f %.3f", i, c.type, c.guid, c.origin[0], c.origin[1], c.origin[2], c._color[0], c._color[1],
							c._color[2], c.dAttenuation, c.cut_on, c.cut_off, c.near_edge, c.far_edge, c.lightStateMask, c.exploderDisabled,
							c.exploderFade, c.lightDefName, c.cookieAngle, c.cookieRotation, c.cookieScale[0], c.cookieScale[1], c.cookieScroll[0],
							c.cookieScroll[1], c.cookieOffset[0], c.cookieOffset[1], asset->primaryLights[i].cookieIndex, c.wldCullMin[0], c.wldCullMin[1], c.wldCullMin[2], c.wldCullMax[0], c.wldCullMax[1], c.wldCullMax[2], c.cullRadius, c.wldDir[0], c.wldDir[1], c.wldDir[2], c.cosHalfFov, c.finalCosHalfFov, c.orthoDist, c.volumetric, c.volumetricCookies, c.volumetricSampleCount, c.volumetricIntensityScale,
							c.specScale, c.shadowQuality, c.shadowUpdate, c.roundness, c.superellipse[0], c.superellipse[1], c.superellipse[2], c.superellipse[3], c.bulbRadius,
							c.bulbDirAndLength[0], c.bulbDirAndLength[1], c.bulbDirAndLength[2], c.bulbDirAndLength[3]);
						ZONETOOL_INFO("light trace %u matrix: %.8g %.8g %.8g %.8g | %.8g %.8g %.8g %.8g | %.8g %.8g %.8g %.8g | %.8g %.8g %.8g %.8g", i,
							c.nonSunShadowTransform[0][0], c.nonSunShadowTransform[0][1], c.nonSunShadowTransform[0][2], c.nonSunShadowTransform[0][3],
							c.nonSunShadowTransform[1][0], c.nonSunShadowTransform[1][1], c.nonSunShadowTransform[1][2], c.nonSunShadowTransform[1][3],
							c.nonSunShadowTransform[2][0], c.nonSunShadowTransform[2][1], c.nonSunShadowTransform[2][2], c.nonSunShadowTransform[2][3],
							c.nonSunShadowTransform[3][0], c.nonSunShadowTransform[3][1], c.nonSunShadowTransform[3][2], c.nonSunShadowTransform[3][3]);
					}
					for (auto i = 0u; i < asset->lightExploderCount; i++)
					{
						const auto& e = asset->lightExploders[i];
						for (auto t = 0; t < e.triggerCount; t++)
						{
							const auto& d = e.triggerData[t];
							ZONETOOL_INFO("light trace exploder %08x: light %u on %d off %d in %d out %d reversed %d", e.nameHash,
								d.primaryLightIndex, d.delayOn, d.delayOff, d.fadeIn, d.fadeOut, d.reversed);
						}
					}
					for (auto i = 0u; i < asset->probeExploderCount; i++)
					{
						const auto& e = asset->probeExploders[i];
						for (auto t = 0; t < e.triggerCount; t++)
						{
							const auto& d = e.triggerData[t];
							ZONETOOL_INFO("light trace probe exploder %08x: probe %d volume %d on %d off %d in %d out %d reversed %d", e.nameHash,
								d.probeID, d.volumeID, d.delayOn, d.delayOff, d.fadeIn, d.fadeOut, d.reversed);
						}
					}
				}

				std::unordered_map<unsigned int, std::string> exploder_lit;
				if (const auto* names = option("light_exploders_on"))
				{
					for (const auto& name : utils::string::split(names, ','))
					{
						std::uint32_t hash = 5381;
						for (const auto c : name)
						{
							hash = hash * 33 + static_cast<unsigned char>(c);
						}
						auto found = 0u;
						for (auto i = 0u; i < asset->lightExploderCount; i++)
						{
							const auto& e = asset->lightExploders[i];
							if (static_cast<std::uint32_t>(e.nameHash) != hash)
							{
								continue;
							}
							for (auto t = 0; t < e.triggerCount; t++)
							{
								if (!e.triggerData[t].reversed)
								{
									exploder_lit.emplace(e.triggerData[t].primaryLightIndex, name);
									found++;
								}
							}
						}
						ZONETOOL_INFO("comworld: exploder \"%s\" (%08x) lights %u lights from the start", name.data(), hash, found);
					}
				}

				struct light_cookie
				{
					std::optional<light_cookies::slice> image;
					float mean = 1.0f;
					bool round = false;
				};
				const auto* cookie_images = world ? world->draw.cookieArray : nullptr;
				std::vector<light_cookie> cookies(cookie_images ? cookie_images->depth : 0);
				for (auto s = 0u; s < cookies.size(); s++)
				{
					auto& cookie = cookies[s];
					cookie.image = light_cookies::decode(cookie_images, static_cast<int>(s));
					if (cookie.image)
					{
						cookie.mean = std::clamp(static_cast<float>(light_cookies::mean_luminance(*cookie.image)), 0.05f, 1.0f);
						cookie.round = light_cookies::is_round(*cookie.image);
					}
				}
				const auto cookie_of = [&](const unsigned int i) -> const light_cookie*
				{
					const auto slice = static_cast<std::size_t>(asset->primaryLights[i].cookieIndex - 1);
					return slice < cookies.size() ? &cookies[slice] : nullptr;
				};
				const auto fits_cookie = [&](const unsigned int i)
				{
					const auto& config = asset->primaryLights[i].config;
					const auto* cookie = cookie_of(i);
					return cookie && cookie->round && config.type == LIGHT_TYPE_SPOT && config.cookieRotation == 0.0f
						&& config.cookieScroll[0] == 0.0f && config.cookieScroll[1] == 0.0f;
				};

				std::vector<unsigned int> kept;
				kept.reserve(asset->primaryLightCount);
				auto never_drawn = 0u, other_states = 0u, exploder_off = 0u, dark = 0u, other_types = 0u, gobo_skipped = 0u;
				for (auto i = 0u; i < asset->primaryLightCount; i++)
				{
					const auto& config = asset->primaryLights[i].config;
					if (config.type != LIGHT_TYPE_SPOT && config.type != LIGHT_TYPE_OMNI)
					{
						other_types++;
						continue;
					}

					if (!is_drawn_at_start(config) && !exploder_lit.contains(i))
					{
						if (!config.lightStateMask)
						{
							never_drawn++;
						}
						else if (!(config.lightStateMask & (1u << start_lighting_state)))
						{
							other_states++;
						}
						else if (config.exploderDisabled)
						{
							exploder_off++;
						}
						else
						{
							dark++;
						}
						continue;
					}

					if (std::string_view(config.lightDefName).starts_with("gobo_") && !fits_cookie(i))
					{
						gobo_skipped++;
						continue;
					}

					kept.push_back(i);
				}

				const auto flickers = [&](const unsigned int i)
				{
					return std::string_view(asset->primaryLights[i].config.lightDefName).starts_with("cookie_flicker");
				};
				const auto rank = [&](const unsigned int i) { return flickers(i) ? 2 : exploder_lit.contains(i) ? 1 : 0; };
				if (kept.size() + 2 > 2041) // scene light array (0x140E372C0)
				{
					auto dropped = kept;
					std::erase_if(dropped, [&](const unsigned int i) { return rank(i) != 0; });
					const auto importance = [&](const unsigned int i)
					{
						const auto& config = asset->primaryLights[i].config;
						return std::max({ config._color[0], config._color[1], config._color[2] }) * config.cut_off * config.cut_off;
					};
					std::ranges::stable_sort(dropped, [&](const unsigned int a, const unsigned int b) { return importance(a) < importance(b); });
					dropped.resize(std::min(dropped.size(), kept.size() + 2 - 2041));
					const std::unordered_set<unsigned int> weakest(dropped.begin(), dropped.end());
					std::erase_if(kept, [&](const unsigned int i) { return weakest.contains(i); });
					ZONETOOL_WARNING("comworld: IW7 draws at most 2041 lights, the %zu least important are left out", weakest.size());
				}
				std::ranges::stable_sort(kept, [&](const unsigned int a, const unsigned int b) { return rank(a) < rank(b); });
				const auto first_script = static_cast<unsigned int>(std::ranges::count_if(kept, [&](const unsigned int i) { return rank(i) == 0; }));
				const auto first_flicker = static_cast<unsigned int>(std::ranges::count_if(kept, [&](const unsigned int i) { return rank(i) < 2; }));

				new_asset->primaryLightCount = static_cast<unsigned int>(kept.size()) + 2;
				new_asset->primaryLights = allocator.allocate_array<zonetool::iw7::ComPrimaryLight>(new_asset->primaryLightCount);

				const auto* sun = find_sun(world);
				new_asset->primaryLights[1] = convert_sun(world);

				conversion_stats stats{};
				std::unordered_set<unsigned int> used_ids;
				std::vector<const GfxConfig_Light*> sources;
				std::vector<float> cookie_scales;
				for (auto k = 0u; k < kept.size(); k++)
				{
					const auto t7_index = kept[k];
					const auto& src_light = asset->primaryLights[t7_index];
					const auto* cookie = cookie_of(t7_index);
					cookie_scales.push_back(cookie && !fits_cookie(t7_index) ? cookie->mean : 1.0f);
					sources.push_back(&src_light.config);
					light_remap[t7_index] = k + 2;
					convert_local_light(src_light.config, new_asset->primaryLights[k + 2], t7_index, used_ids, stats);
				}

				const light_fit::fitter fitter(world, sources);
				std::vector<light_fit::iw7_light> fits(kept.size());
				const auto fit_light = [&](const std::uint32_t k)
				{
					const auto& src = *sources[k];
					auto& dst = new_asset->primaryLights[k + 2];
					const auto brightness = std::max({ src._color[0], src._color[1], src._color[2] }) * cookie_scales[k] * map::bo3_light_scale;
					const auto* shape = fits_cookie(kept[k]) ? &*cookie_of(kept[k])->image : nullptr;
					fits[k] = fitter.fit(src, shape, brightness, dst.canUseShadowMap);
					apply_fit(fits[k], src, cookie_scales[k], dst);
				};
				parallel_for(static_cast<std::uint32_t>(kept.size()), [&](const std::uint32_t k, std::uint32_t)
				{
					fit_light(k);
				});
				last_drawn.clear();
				for (auto k = 0u; k < kept.size(); k++)
				{
					last_drawn.push_back({ sources[k], sources[k]->exploderFade * cookie_scales[k] * map::bo3_light_scale });
				}

				{
					const auto shadow_slots = map::zombies_map(asset->name) ? 24u : 64u; // IW7 has 64 spot shadow maps (0x140E394B0), zombies redraw them all the time
					constexpr auto neighbourhood = 2048.0f;
					std::vector<zonetool::iw7::ComPrimaryLight*> shadowed;
					for (auto k = 0u; k < kept.size(); k++)
					{
						auto& light = new_asset->primaryLights[k + 2];
						if (light.canUseShadowMap)
						{
							shadowed.push_back(&light);
						}
					}
					const auto importance = [](const zonetool::iw7::ComPrimaryLight* light)
					{
						return std::max({ light->color[0], light->color[1], light->color[2] }) * light->radius * light->radius;
					};
					std::ranges::sort(shadowed, [&](const auto* a, const auto* b) { return importance(a) > importance(b); });
					std::vector<zonetool::iw7::ComPrimaryLight*> kept_shadows;
					std::vector<std::uint32_t> dropped;
					for (auto* light : shadowed)
					{
						auto sharing = 0u;
						for (const auto* other : kept_shadows)
						{
							const auto ox = light->origin[0] - other->origin[0], oy = light->origin[1] - other->origin[1],
								oz = light->origin[2] - other->origin[2];
							const auto reach = neighbourhood + light->radius + other->radius;
							sharing += ox * ox + oy * oy + oz * oz < reach * reach;
						}
						if (sharing + 1 > shadow_slots)
						{
							light->canUseShadowMap = 0;
							light->needsDynamicShadows = 0;
							dropped.push_back(static_cast<std::uint32_t>(light - new_asset->primaryLights) - 2);
							continue;
						}
						kept_shadows.push_back(light);
					}
					parallel_for(static_cast<std::uint32_t>(dropped.size()), [&](const std::uint32_t i, std::uint32_t)
					{
						fit_light(dropped[i]);
					});
					ZONETOOL_INFO("comworld: %zu shadowed lights, %zu of the least important left unshadowed where more than %u share a %g-unit neighbourhood",
						shadowed.size(), dropped.size(), shadow_slots, neighbourhood);
				}

				for (auto k = 0u; k < kept.size(); k++)
				{
					const auto& fit = fits[k];
					const auto shift = std::hypot(fit.origin[0] - sources[k]->origin[0], fit.origin[1] - sources[k]->origin[1], fit.origin[2] - sources[k]->origin[2]);
					stats.moved += shift > 0.01;
					stats.sized += fit.bulb_radius > 1.0;
					stats.poor += fit.error > 1.0;
					if (option("light_trace"))
					{
						ZONETOOL_INFO("light trace %u: iw7 light %u shift %.1f bulb %.0f radius %.1f falloff %.2f cone %.3f %.3f power %.4g error %.3f shadow %d",
							kept[k], k + 2, shift, fit.bulb_radius, fit.radius, fit.falloff, fit.cos_outer, fit.cos_inner, fit.power, fit.error,
							new_asset->primaryLights[k + 2].canUseShadowMap);
					}
				}

				new_asset->primaryLightEnvCount = new_asset->primaryLightCount;
				new_asset->primaryLightEnvs = allocator.allocate_array<zonetool::iw7::ComPrimaryLightEnv>(new_asset->primaryLightEnvCount);
				for (auto i = 1u; i < new_asset->primaryLightEnvCount; i++)
				{
					new_asset->primaryLightEnvs[i].numIndices = 1;
					new_asset->primaryLightEnvs[i].primaryLightIndices[0] = static_cast<unsigned short>(i);
				}

				new_asset->scriptablePrimaryLightCount = static_cast<unsigned int>(kept.size()) - first_script;
				new_asset->firstScriptablePrimaryLight = first_script + 2;

				script_lights.clear();
				for (auto k = first_script; k < first_flicker; k++)
				{
					const auto& dst = new_asset->primaryLights[k + 2];
					script_light l{};
					l.index = k + 2;
					std::memcpy(l.origin, dst.origin, sizeof(l.origin));
					l.spot = dst.type == zonetool::iw7::GFX_LIGHT_TYPE_SPOT;
					l.exploder = exploder_lit.at(kept[k]);
					script_lights.push_back(l);
				}
				if (!script_lights.empty())
				{
					ZONETOOL_INFO("comworld: %zu exploder script lights scriptable from primary light %u", script_lights.size(),
						new_asset->firstScriptablePrimaryLight);
				}

				flicker_lights.clear();
				for (auto k = first_flicker; k < kept.size(); k++)
				{
					const auto& src = asset->primaryLights[kept[k]];
					const auto& dst = new_asset->primaryLights[k + 2];
					flicker_light f{};
					f.index = k + 2;
					f.slice = src.cookieIndex - 1;
					f.scroll[0] = src.config.cookieScroll[0];
					f.scroll[1] = src.config.cookieScroll[1];
					f.offset[0] = src.config.cookieOffset[0];
					f.offset[1] = src.config.cookieOffset[1];
					f.intensity = (0.2126f * dst.color[0] + 0.7152f * dst.color[1] + 0.0722f * dst.color[2]) * 0.0020268299f; // 0x1404003E0: intensity = luma / 493.38
					std::memcpy(f.origin, dst.origin, sizeof(f.origin));
					f.spot = dst.type == zonetool::iw7::GFX_LIGHT_TYPE_SPOT;
					flicker_lights.push_back(f);
				}
				if (!flicker_lights.empty())
				{
					ZONETOOL_INFO("comworld: %zu flickering lights (cookie_flicker*) scriptable from primary light %u",
						flicker_lights.size(), new_asset->firstScriptablePrimaryLight);
				}

				new_asset->changeListInfo.changeListNumber = 1232774;
				new_asset->changeListInfo.time = 1480386331;
				new_asset->changeListInfo.userName = "manyomi";

				new_asset->numUmbraGates = 0;
				new_asset->umbraGateNames = nullptr;
				for (auto i = 0; i < 4; i++)
				{
					new_asset->umbraGateInitialStates[i] = -1;
				}

				ZONETOOL_INFO("comworld \"%s\": %u of %u lights drawn in lighting state %u (+ null + sun); not drawn: "
					"%u bake-only (state mask 0), %u other states, %u held by an exploder, %u dark, %u gobo projectors, %u other types",
					new_asset->name, static_cast<unsigned int>(kept.size()), asset->primaryLightCount, start_lighting_state,
					never_drawn, other_states, exploder_off, dark, gobo_skipped, other_types);
				ZONETOOL_INFO("comworld \"%s\": sun %s (%.3f %.3f %.3f); %u lights moved past BO3's near cut, %u with a bulb radius, %u with a poor fit, "
					"%u light defs pending, %u per-light spec scales not representable, %u spots without a projection up axis",
					new_asset->name, sun ? "from sun volume" : "MISSING", new_asset->primaryLights[1].color[0],
					new_asset->primaryLights[1].color[1], new_asset->primaryLights[1].color[2], stats.moved, stats.sized, stats.poor,
					stats.cookie_or_ies, stats.spec_scale, stats.up_fallback);

				return new_asset;
			}

			void export_flicker(const GfxWorld* world)
			{
				std::vector<map_entities::entity> ents; // pl# ties each light entity to its scriptable primary light (0x1404003E0)
				for (const auto& l : script_lights)
				{
					map_entities::entity e{};
					e.set("classname", l.spot ? "light_spot" : "light_omni");
					e.set("origin", utils::string::va("%g %g %g", l.origin[0], l.origin[1], l.origin[2]));
					e.set("targetname", l.exploder);
					e.keys.push_back({ "1", std::to_string(l.index), false });
					ents.push_back(std::move(e));
				}
				if (flicker_lights.empty())
				{
					map_entities::set_light_entities(std::move(ents));
					return;
				}

				for (const auto& f : flicker_lights)
				{
					map_entities::entity e{};
					e.set("classname", f.spot ? "light_spot" : "light_omni");
					e.set("origin", utils::string::va("%g %g %g", f.origin[0], f.origin[1], f.origin[2]));
					e.set("targetname", "t7_light_flicker");
					e.keys.push_back({ "1", std::to_string(f.index), false });
					ents.push_back(std::move(e));
				}
				map_entities::set_light_entities(std::move(ents));

				const auto dir = filesystem::get_dump_path() + "maps/t7_light_cookies/";
				std::filesystem::create_directories(dir);
				std::set<int> slices;
				std::string json = "{\n\t\"lights\": [\n";
				for (auto i = 0u; i < flicker_lights.size(); i++)
				{
					const auto& f = flicker_lights[i];
					slices.insert(f.slice);
					json += utils::string::va("\t\t{ \"index\": %u, \"slice\": %d, \"scroll\": [%.9g, %.9g], \"offset\": [%.9g, %.9g], "
						"\"intensity\": %.9g, \"origin\": [%.9g, %.9g, %.9g] }%s\n", f.index, f.slice, f.scroll[0], f.scroll[1], f.offset[0],
						f.offset[1], f.intensity, f.origin[0], f.origin[1], f.origin[2], i + 1 < flicker_lights.size() ? "," : "");
				}
				json += "\t]\n}\n";
				std::ofstream(dir + "t7_light_flicker.json", std::ios::binary) << json;

				const auto* image = world ? world->draw.cookieArray : nullptr;
				if (!image)
				{
					ZONETOOL_FATAL("comworld: %zu flickering lights, but the world has no cookie array", flicker_lights.size());
				}
				for (const auto index : slices)
				{
					const auto slice = light_cookies::decode(image, index);
					if (!slice)
					{
						ZONETOOL_FATAL("light cookies \"%s\": slice %d of %u does not decode", image->name, index, image->depth);
					}
					std::ofstream out(dir + "slice_" + std::to_string(index) + ".rgba", std::ios::binary);
					out.write(reinterpret_cast<const char*>(&slice->width), 4);
					out.write(reinterpret_cast<const char*>(&slice->height), 4);
					out.write(reinterpret_cast<const char*>(slice->rgba.data()), static_cast<std::streamsize>(slice->rgba.size() * sizeof(float)));
				}
				ZONETOOL_INFO("comworld: %zu flickering lights and %zu cookie slices written to %s", flicker_lights.size(), slices.size(),
					dir.data());
			}

			void dump(ComWorld* asset, const GfxWorld* world)
			{
				auto* converted_asset = convert(asset, world, persistent_allocator);
				zonetool::iw7::com_world::dump(converted_asset);

				last_converted = converted_asset;
				last_source = asset;
			}

			const zonetool::iw7::ComWorld* converted()
			{
				return last_converted;
			}

			const ComWorld* source()
			{
				return last_source;
			}

			const std::vector<drawn_light>& drawn_lights()
			{
				return last_drawn;
			}

			unsigned int remap_light(const unsigned int t7_index)
			{
				return t7_index < light_remap.size() ? light_remap[t7_index] : 0;
			}
		}
	}
}
