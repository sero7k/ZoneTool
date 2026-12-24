#include <std_include.hpp>
#include "../include.hpp"
#include "../probe.hpp"
#include "particle_system.hpp"
#include "material.hpp"

#include "../map_common.hpp"
#include <iw7/assets/particle_system.hpp>

#include <numeric>

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace particlesystem
		{
			namespace
			{
				namespace i7 = zonetool::iw7;

				struct t7_vis_state
				{
					unsigned char color[4];
					float rotation_delta;
					float rotation_total;
					float size[2];
					float scale;
					float intensity;
					float radius;
					float cone;
					float unk_24;
				};
				static_assert(sizeof(t7_vis_state) == 0x28);

				struct t7_vis_sample
				{
					t7_vis_state base;
					t7_vis_state amplitude;
				};
				static_assert(sizeof(t7_vis_sample) == 0x50);

				struct t7_vel_frame
				{
					float velocity_base[3];
					float velocity_amplitude[3];
					float total_delta_base[3];
					float total_delta_amplitude[3];
				};
				static_assert(sizeof(t7_vel_frame) == 0x30);

				struct t7_vel_sample
				{
					t7_vel_frame local;
					t7_vel_frame world;
				};
				static_assert(sizeof(t7_vel_sample) == 0x60);

				enum t7_elem_flags : unsigned int
				{
					T7_FX_ELEM_SPAWN_RELATIVE_TO_EFFECT = 0x2,
					T7_FX_ELEM_SPAWN_OFFSET_SPHERE = 0x10,
					T7_FX_ELEM_SPAWN_OFFSET_CYLINDER = 0x20,
					T7_FX_ELEM_SPAWN_OFFSET_MASK = 0x30,
					T7_FX_ELEM_RUN_RELATIVE_TO_WORLD = 0x0,
					T7_FX_ELEM_RUN_RELATIVE_TO_SPAWN = 0x40,
					T7_FX_ELEM_RUN_RELATIVE_TO_EFFECT = 0x80,
					T7_FX_ELEM_RUN_RELATIVE_TO_OFFSET = 0xC0,
					T7_FX_ELEM_RUN_RELATIVE_TO_CAMERA = 0x100,
					T7_FX_ELEM_RUN_MASK = 0x1C0,
					T7_FX_ELEM_DRAW_PAST_FOG = 0x800,
					T7_FX_ELEM_HAS_VELOCITY_GRAPH_LOCAL = 0x1000000,
					T7_FX_ELEM_HAS_VELOCITY_GRAPH_WORLD = 0x2000000,
					T7_FX_ELEM_HAS_GRAVITY = 0x4000000,
					T7_FX_ELEM_NONUNIFORM_SCALE = 0x10000000,
				};

				enum t7_elem_extra_flags : unsigned int
				{
					T7_FX_ELEM_CAST_SHADOW = 0x20,
				};

				constexpr unsigned char atlas_start_mask = 0x3;
				constexpr unsigned char atlas_start_range = 0x3;
				constexpr unsigned char atlas_play_over_life = 0x4;
				constexpr unsigned char atlas_loop_only_n_times = 0x8;
				constexpr unsigned char atlas_reverse = 0x20;
				constexpr unsigned char atlas_enabled = 0x80;

				constexpr unsigned __int64 state_lit = 0x400;
				constexpr unsigned __int64 state_emissive_graph = 0x1000000;

				constexpr float omni_light_unit = 493.38132f;

				bool is_readable(const void* ptr, std::size_t size)
				{
					return probe::readable(ptr, size);
				}

				const char* safe_name(const char* name)
				{
					return probe::terminated(name);
				}

				const char* asset_name(const void* asset)
				{
					if (!is_readable(asset, sizeof(void*)))
					{
						return nullptr;
					}
					return safe_name(*static_cast<const char* const*>(asset));
				}

				template <typename T>
				T* alias_asset(const std::string& name, utils::memory::allocator& allocator)
				{
					const auto stub = allocator.allocate<T>();
					stub->name = allocator.duplicate_string(name);
					return stub;
				}

				bool is_sprite_type(const unsigned char type)
				{
					return type <= FX_ELEM_TYPE_CLOUD;
				}

				const GfxConfig_Light* light_template(const FxElemDef* elem)
				{
					const auto* visual = elem->visualCount == 1 ? elem->visuals.instance.anonymous : nullptr;
					const auto* config = visual ? reinterpret_cast<const GfxConfig_Light*>(static_cast<const char*>(visual) + 8) : nullptr;
					return config && is_readable(config, sizeof(GfxConfig_Light)) ? config : nullptr;
				}

				bool is_light_type(const unsigned char type)
				{
					return type == FX_ELEM_TYPE_OMNI_LIGHT || type == FX_ELEM_TYPE_SPOT_LIGHT;
				}

				float srgb_decode(const float c)
				{
					return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
				}

				enum class part // IW7 aims a particle spot light along its effect's axis only (0x140D08130): an off-axis spot is an effect of its own
				{
					whole,
					spot_runner,
					spot_light,
				};

				struct flare_layer
				{
					const NewLensflareDef* flare = nullptr;
					std::uint32_t index = 0;
					float fade_distance = 0.0f;
					std::vector<float> fade;
					float direction[3] = { 1.0f, 0.0f, 0.0f };
					std::vector<float> view_cone;
					std::vector<float> screen;
					float size_at_centre = 1.0f;
					float size_slope = 0.0f;
					float tint[3]{};
					float intensity = 1.0f;
				};

				struct convert_context
				{
					utils::memory::allocator* allocator = nullptr;
					const references* refs = nullptr;
					const FxEffectDef* effect = nullptr;
					const FxElemDef* elem = nullptr;
					int elem_index = 0;
					unsigned int system_flags = 0;
					unsigned __int64 state_flags = 0;
					unsigned int emitter_flags = 0;
					int test_module_index = 0;
					bool has_material = false;
					effect_material::converted material{};
					std::array<float, 3> light_scale{ 1.0f, 1.0f, 1.0f };
					bool frame_blend = false;
					part element_part = part::whole;
					std::string light_child;
					const flare_layer* flare = nullptr;
				};

				struct vis_samples
				{
					const t7_vis_sample* samples = nullptr;
					int count = 0;
					int intervals() const
					{
						return std::max(1, this->count - 1);
					}
				};

				vis_samples get_vis_samples(const FxElemDef* elem)
				{
					const auto count = elem->visStateIntervalCount + 1;
					const auto* samples = reinterpret_cast<const t7_vis_sample*>(elem->visSamples);
					if (!is_readable(samples, sizeof(t7_vis_sample) * count))
					{
						return {};
					}
					return { samples, count };
				}

				struct vel_samples
				{
					const t7_vel_sample* samples = nullptr;
					int count = 0;
					int intervals() const
					{
						return std::max(1, this->count - 1);
					}
				};

				vel_samples get_vel_samples(const FxElemDef* elem)
				{
					const auto count = elem->velIntervalCount + 1;
					const auto* samples = reinterpret_cast<const t7_vel_sample*>(elem->velSamples);
					if (!is_readable(samples, sizeof(t7_vel_sample) * count))
					{
						return {};
					}
					return { samples, count };
				}

				std::vector<const Material*> sprite_materials(const FxElemDef* elem)
				{
					std::vector<const Material*> out;
					if (elem->visualCount == 1)
					{
						out.push_back(elem->visuals.instance.material);
					}
					else if (elem->visualCount > 1 && is_readable(elem->visuals.array, sizeof(FxElemVisuals) * elem->visualCount))
					{
						for (auto i = 0; i < elem->visualCount; i++)
						{
							out.push_back(elem->visuals.array[i].material);
						}
					}
					return out;
				}

				bool casts_shadow(const FxElemDef* elem)
				{
					return is_sprite_type(elem->elemType) && (elem->extraFlags & T7_FX_ELEM_CAST_SHADOW);
				}

				effect_material::shadow_map shadow_opacity(const FxElemDef* elem, const float alpha)
				{
					effect_material::shadow_map out{};
					const auto materials = sprite_materials(elem);
					for (const auto* material : materials)
					{
						const auto one = effect_material::shadow_opacity(material, elem, alpha);
						for (auto i = 0u; i < out.size(); i++)
						{
							out[i] += one[i] / static_cast<float>(materials.size());
						}
					}
					return out;
				}

				std::vector<path_point> mean_path(const FxElemDef* elem)
				{
					const auto vis = get_vis_samples(elem);
					const auto vel = get_vel_samples(elem);
					path_point at{};
					auto& spawn = (elem->flags & T7_FX_ELEM_SPAWN_RELATIVE_TO_EFFECT) ? at.in_effect : at.in_world;
					for (auto axis = 0; axis < 3; axis++)
					{
						spawn[axis] = elem->spawnOrigin[axis].base + elem->spawnOrigin[axis].amplitude * 0.5f;
					}

					const auto life = elem->lifeSpanMsec.base + elem->lifeSpanMsec.amplitude * 0.5f;
					const auto travel = life * static_cast<float>(vel.intervals()) / static_cast<float>(vis.intervals());
					std::vector<path_point> path;
					for (auto i = 0; i < vis.count; i++)
					{
						const auto& s = vis.samples[i];
						const auto alpha = static_cast<float>(s.base.color[3] + s.amplitude.color[3]) / 510.0f;
						at.size = s.base.size[0] + s.amplitude.size[0] * 0.5f;
						at.weight = alpha * at.size * at.size;
						if (casts_shadow(elem))
						{
							at.opacity = shadow_opacity(elem, alpha);
						}
						path.push_back(at);
						if (!vel.samples)
						{
							continue;
						}
						const auto middle = (static_cast<float>(i) + 0.5f) / static_cast<float>(vis.intervals());
						const auto& v = vel.samples[std::min(static_cast<int>(middle * static_cast<float>(vel.count)), vel.count - 1)];
						for (auto axis = 0; axis < 3; axis++)
						{
							at.in_effect[axis] += (v.local.velocity_base[axis] + v.local.velocity_amplitude[axis] * 0.5f) * travel;
							at.in_world[axis] += (v.world.velocity_base[axis] + v.world.velocity_amplitude[axis] * 0.5f) * travel;
						}
					}
					return path;
				}

				float largest_magnitude(const std::vector<float>& values)
				{
					auto scale = 0.0f;
					for (const auto v : values)
					{
						scale = std::max(scale, std::fabs(v));
					}
					return scale;
				}

				i7::ParticleCurveDef make_curve(convert_context& ctx, const std::vector<float>& values, float scale = 0.0f)
				{
					i7::ParticleCurveDef curve{};
					const auto count = std::max<std::size_t>(2, values.size());
					if (scale == 0.0f)
					{
						scale = largest_magnitude(values);
					}
					if (scale == 0.0f)
					{
						scale = 1.0f;
					}
					curve.scale = scale;
					curve.numControlPoints = static_cast<int>(count);
					curve.controlPoints = ctx.allocator->allocate_array<i7::ParticleCurveControlPointDef>(count);
					for (auto i = 0u; i < count; i++)
					{
						auto& p = curve.controlPoints[i];
						p.time = static_cast<float>(i) / static_cast<float>(count - 1);
						p.value = (values.size() == 1 ? values[0] : values[i]) / scale;
						p.invTimeDelta = i ? 1.0f / (p.time - curve.controlPoints[i - 1].time) : 0.0f;
					}
					return curve;
				}

				void make_curve_pair(convert_context& ctx, const std::vector<float>& min, const std::vector<float>& max,
					i7::ParticleCurveDef& out_min, i7::ParticleCurveDef& out_max, unsigned int& module_flags, float scale = 0.0f)
				{
					if (scale == 0.0f)
					{
						scale = std::max(largest_magnitude(min), largest_magnitude(max));
					}
					out_min = make_curve(ctx, min, scale);
					out_max = make_curve(ctx, max, scale);
					if (min != max)
					{
						module_flags |= i7::PARTICLE_MODULE_FLAG_RANDOMIZE_BETWEEN_CURVES;
					}
				}

				i7::ParticleModuleDef new_module(const i7::ParticleModuleType type)
				{
					i7::ParticleModuleDef module{};
					module.moduleType = type;
					module.moduleData.moduleBase.type = type;
					module.moduleData.moduleBase.m_flags = 0;
					return module;
				}

				void generate_color_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					const auto vis = get_vis_samples(ctx.elem);
					if (!vis.samples)
					{
						return;
					}
					const auto light = is_light_type(ctx.elem->elemType);
					const auto distortion = ctx.has_material && ctx.material.shade == effect_material::shading::distortion;
					const auto sprite = is_sprite_type(ctx.elem->elemType) && !distortion;
					const auto channel = [&](const unsigned char byte, const int c)
					{
						const auto v = byte / 255.0f;
						if (ctx.flare)
						{
							return c == 3 ? map::flare_fade(v) : ctx.flare->tint[c];
						}
						if (c == 3)
						{
							return v;
						}
						if (light)
						{
							return srgb_decode(v); // replaces the template colour (0x1414A9CE0)
						}
						return sprite ? std::sqrt(v * ctx.light_scale[c]) : v;
					};

					auto module = new_module(i7::PARTICLE_MODULE_COLOR_GRAPH);
					auto& data = module.moduleData.colorGraph;
					for (auto c = 0; c < 4; c++)
					{
						std::vector<float> min, max;
						for (auto i = 0; i < vis.count; i++)
						{
							min.push_back(channel(vis.samples[i].base.color[c], c));
							max.push_back(channel(vis.samples[i].amplitude.color[c], c));
						}
						make_curve_pair(ctx, min, max, data.m_curves[c], data.m_curves[c + 4], data.m_flags, 1.0f);
					}
					ctx.state_flags |= i7::PARTICLE_STATE_DEF_FLAG_HAS_COLOR;
					modules.push_back(module);
				}

				void generate_emissive_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					if (!ctx.has_material || (ctx.material.shade != effect_material::shading::emissive_colour &&
						ctx.material.shade != effect_material::shading::emissive_mask))
					{
						return;
					}
					const auto vis = get_vis_samples(ctx.elem);
					if (!vis.samples)
					{
						return;
					}
					const auto compute_path = (static_cast<unsigned int>(ctx.elem->flags) & 0x20001000u) == 0 && // 0x140205AA0
						ctx.elem->elemType <= FX_ELEM_TYPE_TRAIL && ctx.elem->computeVisuals.instance.anonymous != nullptr;
					const auto emissive = [&](const t7_vis_state& colour_end, const float hdr)
					{
						const auto a = colour_end.color[3] / 255.0f;
						const auto particle_hdr = (ctx.material.old_hdr_scale && !compute_path ? 1.0f : hdr) * ctx.material.hdr_scale;
						if (ctx.material.shade == effect_material::shading::emissive_mask)
						{
							return a * a * particle_hdr / ctx.light_scale[0];
						}
						return a * (colour_end.color[0] / 255.0f) * particle_hdr;
					};
					std::vector<float> min, max;
					for (auto i = 0; i < vis.count; i++)
					{
						const auto& s = vis.samples[i];
						min.push_back(emissive(s.base, s.base.intensity));
						max.push_back(emissive(s.amplitude, s.base.intensity + s.amplitude.intensity));
					}
					auto module = new_module(i7::PARTICLE_MODULE_EMISSIVE_GRAPH);
					auto& data = module.moduleData.emissiveGraph;
					data.firstCurve = false;
					make_curve_pair(ctx, min, max, data.m_curves[0], data.m_curves[1], data.m_flags);
					ctx.state_flags |= state_emissive_graph;
					modules.push_back(module);
				}

				void generate_flare_intensity_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					if (!ctx.flare)
					{
						return;
					}
					auto module = new_module(i7::PARTICLE_MODULE_INTENSITY_GRAPH);
					auto& data = module.moduleData.intensityGraph;
					data.firstCurve = false;
					const std::vector<float> intensity = { ctx.flare->intensity };
					make_curve_pair(ctx, intensity, intensity, data.m_curves[0], data.m_curves[1], data.m_flags);
					ctx.state_flags |= i7::PARTICLE_STATE_DEF_FLAG_HAS_INTENSITY_CURVE;
					modules.push_back(module);
				}

				void generate_size_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					const auto vis = get_vis_samples(ctx.elem);
					if (!vis.samples)
					{
						return;
					}
					const auto* elem = ctx.elem;
					const auto nonuniform = (elem->flags & T7_FX_ELEM_NONUNIFORM_SCALE) != 0;

					auto light_scale = map::bo3_light_scale;
					if (is_light_type(elem->elemType))
					{
						const auto* config = light_template(elem);
						const auto d_att = config ? config->dAttenuation : 1.0f;
						light_scale = d_att * d_att / omni_light_unit * map::bo3_light_scale;
					}

					enum class channel { none, size0, size1, scale, radius, intensity };
					channel axes[3] = { channel::none, channel::none, channel::none };
					switch (elem->elemType)
					{
					case FX_ELEM_TYPE_SPRITE_BILLBOARD:
					case FX_ELEM_TYPE_SPRITE_ORIENTED:
					case FX_ELEM_TYPE_SPRITE_ROTATED:
					case FX_ELEM_TYPE_TAIL:
					case FX_ELEM_TYPE_LINE:
					case FX_ELEM_TYPE_TRAIL:
					case FX_ELEM_TYPE_CLOUD:
						axes[0] = channel::size0;
						axes[1] = nonuniform ? channel::size1 : channel::size0;
						break;
					case FX_ELEM_TYPE_DECAL:
						axes[0] = channel::size0;
						axes[1] = channel::size0;
						break;
					case FX_ELEM_TYPE_OMNI_LIGHT:
					case FX_ELEM_TYPE_SPOT_LIGHT:
						axes[0] = channel::radius;
						axes[1] = channel::intensity;
						break;
					case FX_ELEM_TYPE_MODEL:
						axes[0] = axes[1] = axes[2] = channel::scale;
						break;
					default:
						return;
					}
					const auto value = [&](const channel which, const t7_vis_state& s)
					{
						switch (which)
						{
						case channel::size0: return s.size[0];
						case channel::size1: return s.size[1];
						case channel::scale: return s.scale;
						case channel::radius: return s.radius;
						case channel::intensity: return s.intensity * light_scale;
						default: return 0.0f;
						}
					};

					auto module = new_module(i7::PARTICLE_MODULE_SIZE_GRAPH);
					auto& data = module.moduleData.sizeGraph;
					data.firstCurve = false;
					for (auto axis = 0; axis < 3; axis++)
					{
						std::vector<float> min, max;
						for (auto i = 0; i < vis.count && axes[axis] != channel::none; i++)
						{
							const auto base = value(axes[axis], vis.samples[i].base);
							min.push_back(base);
							max.push_back(base + value(axes[axis], vis.samples[i].amplitude));
						}
						if (min.empty())
						{
							for (auto* curve : { &data.m_curves[axis], &data.m_curves[axis + 3] })
							{
								*curve = make_curve(ctx, { 1.0f });
								curve->scale = 0.0f;
							}
							continue;
						}
						make_curve_pair(ctx, min, max, data.m_curves[axis], data.m_curves[axis + 3], data.m_flags);
					}
					modules.push_back(module);
				}

				void generate_rotation_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					if (ctx.elem->elemType == FX_ELEM_TYPE_TAIL || ctx.elem->elemType == FX_ELEM_TYPE_LINE)
					{
						return;
					}
					const auto vis = get_vis_samples(ctx.elem);
					if (!vis.samples)
					{
						return;
					}
					const auto rate = static_cast<float>(vis.intervals()) * 1000.0f;
					std::vector<float> min, max;
					auto any = false;
					for (auto i = 0; i < vis.count; i++)
					{
						const auto base = vis.samples[i].base.rotation_delta;
						const auto ampl = vis.samples[i].amplitude.rotation_delta;
						min.push_back(base * rate);
						max.push_back((base + ampl) * rate);
						any |= base != 0.0f || ampl != 0.0f;
					}
					if (!any)
					{
						return;
					}
					auto module = new_module(i7::PARTICLE_MODULE_ROTATION_GRAPH);
					auto& data = module.moduleData.rotationGraph;
					data.m_useRotationRate = true;
					make_curve_pair(ctx, min, max, data.m_curves[0], data.m_curves[1], data.m_flags);
					ctx.state_flags |= i7::PARTICLE_STATE_DEF_FLAG_HAS_ROTATION_1D_CURVE;
					modules.push_back(module);
				}

				void generate_velocity_modules(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					const auto vel = get_vel_samples(ctx.elem);
					if (!vel.samples)
					{
						return;
					}
					const auto rate = static_cast<float>(vel.intervals()) * 1000.0f;
					for (const auto world : { false, true })
					{
						const auto flag = world ? T7_FX_ELEM_HAS_VELOCITY_GRAPH_WORLD : T7_FX_ELEM_HAS_VELOCITY_GRAPH_LOCAL;
						if ((ctx.elem->flags & flag) == 0)
						{
							continue;
						}
						std::vector<float> min[3], max[3];
						auto moves = false;
						for (auto i = 0; i < vel.count; i++)
						{
							const auto& frame = world ? vel.samples[i].world : vel.samples[i].local;
							for (auto axis = 0; axis < 3; axis++)
							{
								min[axis].push_back(frame.velocity_base[axis] * rate);
								max[axis].push_back((frame.velocity_base[axis] + frame.velocity_amplitude[axis]) * rate);
								moves |= frame.velocity_base[axis] != 0.0f || frame.velocity_amplitude[axis] != 0.0f;
							}
						}
						if (!moves)
						{
							continue;
						}
						auto module = new_module(i7::PARTICLE_MODULE_VELOCITY_GRAPH);
						auto& data = module.moduleData.velocityGraph;
						data.m_flags |= world ? i7::PARTICLE_MODULE_FLAG_USE_WORLD_SPACE : 0;
						for (auto axis = 0; axis < 3; axis++)
						{
							make_curve_pair(ctx, min[axis], max[axis], data.m_curves[axis], data.m_curves[axis + 3], data.m_flags);
						}
						ctx.state_flags |= world ? i7::PARTICLE_STATE_DEF_FLAG_HAS_VELOCITY_CURVE_WORLD : i7::PARTICLE_STATE_DEF_FLAG_HAS_VELOCITY_CURVE_LOCAL;
						modules.push_back(module);
					}
				}

				void generate_gravity_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					const auto* elem = ctx.elem;
					if (elem->gravity.base == 0.0f && elem->gravity.amplitude == 0.0f)
					{
						return;
					}
					auto module = new_module(i7::PARTICLE_MODULE_GRAVITY);
					auto& data = module.moduleData.gravity;
					data.m_gravityPercentage.min = elem->gravity.base;
					data.m_gravityPercentage.max = elem->gravity.base + elem->gravity.amplitude;
					modules.push_back(module);
				}

				void generate_tail_orientation_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules) // IW7 draws a tail only above 0.001 units a second (0x140D095B0): slow velocity scaled to 0.002
				{
					const auto* elem = ctx.elem;
					if (elem->elemType != FX_ELEM_TYPE_TAIL && elem->elemType != FX_ELEM_TYPE_LINE)
					{
						return;
					}
					auto peak = 0.0f;
					auto graphs = false;
					for (const auto& m : modules)
					{
						if (m.moduleType != i7::PARTICLE_MODULE_VELOCITY_GRAPH)
						{
							continue;
						}
						graphs = true;
						for (const auto& c : m.moduleData.velocityGraph.m_curves)
						{
							for (auto k = 0; k < c.numControlPoints; k++)
							{
								peak = std::max(peak, std::fabs(c.controlPoints[k].value * c.scale));
							}
						}
					}
					if (graphs)
					{
						if (peak > 0.0f && peak < 0.002f)
						{
							for (auto& m : modules)
							{
								if (m.moduleType == i7::PARTICLE_MODULE_VELOCITY_GRAPH)
								{
									for (auto& c : m.moduleData.velocityGraph.m_curves)
									{
										c.scale *= 0.002f / peak;
									}
								}
							}
						}
						return;
					}
					const auto g_mid = elem->gravity.base + elem->gravity.amplitude * 0.5f;
					if (g_mid == 0.0f)
					{
						return;
					}
					constexpr auto speed = 0.002f;
					const auto up = g_mid < 0.0f ? speed : -speed;
					auto module = new_module(i7::PARTICLE_MODULE_VELOCITY_GRAPH);
					auto& data = module.moduleData.velocityGraph;
					data.m_flags |= i7::PARTICLE_MODULE_FLAG_USE_WORLD_SPACE;
					for (auto axis = 0; axis < 3; axis++)
					{
						const std::vector<float> value = { axis == 2 ? up : 0.0f };
						make_curve_pair(ctx, value, value, data.m_curves[axis], data.m_curves[axis + 3], data.m_flags);
					}
					ctx.state_flags |= i7::PARTICLE_STATE_DEF_FLAG_HAS_VELOCITY_CURVE_WORLD;
					modules.push_back(module);
				}

				bool has_distance_fade(const FxElemDef* elem)
				{
					return elem->fadeInRange.amplitude != 0.0f || elem->fadeOutRange.amplitude != 0.0f;
				}

				float distance_fade(const FxElemDef* elem, const float distance) // sub_1414B1050
				{
					const auto& far_range = elem->fadeInRange;
					const auto& near_range = elem->fadeOutRange;
					const auto far_fade = far_range.amplitude != 0.0f ? 1.0f - std::clamp((distance - far_range.base) / far_range.amplitude, 0.0f, 1.0f) : 1.0f;
					const auto near_fade = near_range.amplitude != 0.0f ? std::clamp((distance - near_range.base) / near_range.amplitude, 0.0f, 1.0f) : 1.0f;
					return std::min(far_fade, near_fade);
				}

				float distance_fade_end(const FxElemDef* elem)
				{
					const auto far_end = elem->fadeInRange.amplitude != 0.0f ? elem->fadeInRange.base + elem->fadeInRange.amplitude : 0.0f;
					const auto near_end = elem->fadeOutRange.amplitude != 0.0f ? elem->fadeOutRange.base + elem->fadeOutRange.amplitude : 0.0f;
					return std::max(far_end, near_end);
				}

				i7::ParticleCurveDef make_distance_fade_curve(convert_context& ctx)
				{
					const auto* elem = ctx.elem;
					const auto end = distance_fade_end(elem);
					std::set<float> distances{ 0.0f, end };
					for (const auto& range : { elem->fadeInRange, elem->fadeOutRange })
					{
						if (range.amplitude != 0.0f)
						{
							distances.insert(std::clamp(range.base, 0.0f, end));
							distances.insert(std::clamp(range.base + range.amplitude, 0.0f, end));
						}
					}

					std::vector<float> fades;
					for (const auto distance : distances)
					{
						fades.push_back(distance_fade(elem, distance));
					}

					auto curve = make_curve(ctx, fades, 1.0f);
					auto index = 0;
					for (const auto distance : distances)
					{
						auto& point = curve.controlPoints[index];
						point.time = distance / end;
						point.invTimeDelta = index ? 1.0f / (point.time - curve.controlPoints[index - 1].time) : 0.0f;
						index++;
					}
					return curve;
				}

				void generate_init_spawn_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					auto module = new_module(i7::PARTICLE_MODULE_INIT_SPAWN);
					auto& data = module.moduleData.initSpawn;
					data.m_curves[0] = make_curve(ctx, { 1.0f, 1.0f, 0.0f });
					data.m_curves[0].controlPoints[1].time = 0.75f;
					data.m_curves[0].controlPoints[1].invTimeDelta = 1.0f / 0.75f;
					data.m_curves[0].controlPoints[2].invTimeDelta = 1.0f / 0.25f;
					if (ctx.flare && !ctx.flare->fade.empty())
					{
						data.m_curves[0] = make_curve(ctx, ctx.flare->fade, 1.0f); // camera fade (0x140D0C4D0)
					}
					else if (has_distance_fade(ctx.elem) && distance_fade_end(ctx.elem) > 0.0f)
					{
						data.m_curves[0] = make_distance_fade_curve(ctx);
					}
					modules.push_back(module);
				}

				void generate_init_attributes_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					auto module = new_module(i7::PARTICLE_MODULE_INIT_ATTRIBUTES);
					auto& data = module.moduleData.initAttributes;
					for (auto i = 0; i < 3; i++)
					{
						data.m_sizeMin.v[i] = 10.0f;
						data.m_sizeMax.v[i] = 10.0f;
					}
					for (auto i = 0; i < 4; i++)
					{
						data.m_colorMin.v[i] = 1.0f;
						data.m_colorMax.v[i] = 1.0f;
					}
					modules.push_back(module);
				}

				void generate_init_relative_velocity_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					auto module = new_module(i7::PARTICLE_MODULE_INIT_RELATIVE_VELOCITY);
					auto& data = module.moduleData.initRelativeVelocity;
					switch (ctx.elem->flags & T7_FX_ELEM_RUN_MASK)
					{
					case T7_FX_ELEM_RUN_RELATIVE_TO_SPAWN:
					case T7_FX_ELEM_RUN_RELATIVE_TO_EFFECT:
						data.m_velocityType = i7::PARTICLE_RELATIVE_VELOCITY_TYPE_LOCAL;
						break;
					case T7_FX_ELEM_RUN_RELATIVE_TO_OFFSET:
						data.m_velocityType = i7::PARTICLE_RELATIVE_VELOCITY_TYPE_RELATIVE_TO_EFFECT_ORIGIN;
						break;
					default:
						data.m_velocityType = i7::PARTICLE_RELATIVE_VELOCITY_TYPE_WORLD;
						break;
					}
					if (ctx.elem->elemType == FX_ELEM_TYPE_TRAIL || ctx.element_part != part::whole || ctx.flare)
					{
						data.m_velocityType = i7::PARTICLE_RELATIVE_VELOCITY_TYPE_LOCAL_WITH_BOLT_INFO;
						data.m_useBoltInfo = true;
					}
					modules.push_back(module);
				}

				void generate_init_rotation_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					if (ctx.elem->elemType == FX_ELEM_TYPE_TAIL || ctx.elem->elemType == FX_ELEM_TYPE_LINE)
					{
						return;
					}
					const auto& r = ctx.elem->initialRotation;
					if (r.base == 0.0f && r.amplitude == 0.0f)
					{
						return;
					}
					auto module = new_module(i7::PARTICLE_MODULE_INIT_ROTATION);
					auto& data = module.moduleData.initRotation;
					data.m_rotationAngle.min = r.base;
					data.m_rotationAngle.max = r.base + r.amplitude;
					if (!ctx.has_material || ctx.material.shade != effect_material::shading::cloud)
					{
						ctx.state_flags |= i7::PARTICLE_STATE_DEF_FLAG_HAS_ROTATION_1D_INIT;
					}
					modules.push_back(module);
				}

				bool is_oriented_sprite(const FxElemDef* elem)
				{
					return elem->elemType == FX_ELEM_TYPE_SPRITE_ORIENTED || elem->elemType == FX_ELEM_TYPE_SPRITE_ROTATED;
				}

				bool has_fixed_spawn_angles(const FxElemDef* elem)
				{
					for (auto i = 0; i < 3; i++)
					{
						if (elem->spawnAngles[i].amplitude != 0.0f || elem->angularVelocity[i].base != 0.0f ||
							elem->angularVelocity[i].amplitude != 0.0f)
						{
							return false;
						}
					}
					return true;
				}

				i7::float4 multiply_quat(const i7::float4& a, const i7::float4& b)
				{
					const auto& [ax, ay, az, aw] = a.v;
					const auto& [bx, by, bz, bw] = b.v;
					return { {
						aw * bx + ax * bw + ay * bz - az * by,
						aw * by - ax * bz + ay * bw + az * bx,
						aw * bz + ax * by - ay * bx + az * bw,
						aw * bw - ax * bx - ay * by - az * bz,
					} };
				}

				i7::float4 spawn_angles_quat(const FxElemDef* elem)
				{
					const auto half_cos = [&](const int i) { return std::cos(elem->spawnAngles[i].base * 0.5f); };
					const auto half_sin = [&](const int i) { return std::sin(elem->spawnAngles[i].base * 0.5f); };
					const auto cp = half_cos(0), sp = half_sin(0);
					const auto cy = half_cos(1), sy = half_sin(1);
					const auto cr = half_cos(2), sr = half_sin(2);
					return { {
						sr * cp * cy - cr * sp * sy,
						cr * sp * cy + sr * cp * sy,
						cr * cp * sy - sr * sp * cy,
						cr * cp * cy + sr * sp * sy,
					} };
				}

				void generate_init_rotation3d_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					if (ctx.elem->elemType == FX_ELEM_TYPE_TAIL || ctx.elem->elemType == FX_ELEM_TYPE_LINE)
					{
						return;
					}
					const auto* elem = ctx.elem;
					if (is_oriented_sprite(elem) && has_fixed_spawn_angles(elem))
					{
						return;
					}
					auto any = false;
					for (auto i = 0; i < 3; i++)
					{
						any |= elem->spawnAngles[i].base != 0.0f || elem->spawnAngles[i].amplitude != 0.0f ||
							elem->angularVelocity[i].base != 0.0f || elem->angularVelocity[i].amplitude != 0.0f;
					}
					if (!any)
					{
						return;
					}
					auto module = new_module(i7::PARTICLE_MODULE_INIT_ROTATION_3D);
					auto& data = module.moduleData.initRotation3D;
					for (auto i = 0; i < 3; i++)
					{
						data.m_rotationAngleMin.v[i] = elem->spawnAngles[i].base;
						data.m_rotationAngleMax.v[i] = elem->spawnAngles[i].base + elem->spawnAngles[i].amplitude;
						data.m_rotationRateMin.v[i] = elem->angularVelocity[i].base * 1000.0f;
						data.m_rotationRateMax.v[i] = (elem->angularVelocity[i].base + elem->angularVelocity[i].amplitude) * 1000.0f;
					}
					ctx.state_flags |= i7::PARTICLE_STATE_DEF_FLAG_HAS_ROTATION_3D_INIT;
					modules.push_back(module);
				}

				void generate_init_atlas_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					if (!ctx.has_material || ctx.material.shade == effect_material::shading::cloud)
					{
						return;
					}
					const auto& atlas = ctx.elem->atlas;
					if ((atlas.behavior & atlas_enabled) == 0)
					{
						return;
					}
					const auto frames = 1 << (atlas.colIndexBits + atlas.rowIndexBits);
					const auto start = atlas.behavior & atlas_start_mask;
					auto module = new_module(i7::PARTICLE_MODULE_INIT_ATLAS);
					auto& data = module.moduleData.initAtlas;
					auto* extra = reinterpret_cast<std::uint8_t*>(&data) + sizeof(i7::ParticleModuleInitAtlas);
					if (ctx.material.atlas_slots)
					{
						data.m_playRate = static_cast<int>(std::lround(atlas.fps * static_cast<double>(ctx.material.atlas_slots) /
							ctx.material.atlas_range));
						data.m_startFrame = 0;
						data.m_loopCount = (atlas.behavior & atlas_loop_only_n_times) ? atlas.loopCount : -1;
						extra[0] = 0;
						extra[1] = (atlas.behavior & atlas_play_over_life) ? 1 : 0;
						modules.push_back(module);
						return;
					}
					if (start == atlas_start_range)
					{
						ZONETOOL_WARNING("effect \"%s\" element %d: its atlas plays frames %d to %d only; IW7 plays on through the others",
							ctx.effect->name, ctx.elem_index, atlas.index, atlas.index + atlas.indexRange - 1);
					}
					const auto reverse = (atlas.behavior & atlas_reverse) != 0;
					data.m_playRate = reverse ? -static_cast<int>(atlas.fps) : atlas.fps;
					data.m_startFrame = reverse ? frames - 1 - atlas.index : atlas.index;
					data.m_loopCount = (atlas.behavior & atlas_loop_only_n_times) ? atlas.loopCount : -1;
					extra[0] = start == 1 || start == 2 ? 1 : 0;
					extra[1] = (atlas.behavior & atlas_play_over_life) ? 1 : 0;
					modules.push_back(module);
				}

				bool generate_init_material_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					const auto* elem = ctx.elem;
					std::vector<const Material*> materials;
					if (ctx.flare)
					{
						ctx.material = effect_material::request_flare(ctx.flare->flare, ctx.flare->index);
						ctx.has_material = !ctx.material.name.empty();
					}
					else
					{
						materials = sprite_materials(elem);
					}

					std::vector<std::string> names;
					if (ctx.flare && ctx.has_material)
					{
						names.push_back(ctx.material.name);
					}
					for (const auto* material : materials)
					{
						if (!is_readable(material, sizeof(Material)))
						{
							continue;
						}
						const auto converted = ctx.refs->material(material, elem);
						if (converted.name.empty())
						{
							continue;
						}
						if (!ctx.has_material)
						{
							ctx.material = converted;
							ctx.has_material = true;
						}
						else if (converted.shade != ctx.material.shade)
						{
							ZONETOOL_WARNING("effect \"%s\" element %d: its visuals shade differently (%s); IW7 draws them all as the first one",
								ctx.effect->name, ctx.elem_index, converted.name.data());
						}
						names.push_back(converted.name);
					}
					if (names.empty())
					{
						return false;
					}

					auto module = new_module(i7::PARTICLE_MODULE_INIT_MATERIAL);
					auto& data = module.moduleData.initMaterial;
					data.m_linkedAssetList.numAssets = static_cast<int>(names.size());
					data.m_linkedAssetList.assetList = ctx.allocator->allocate_array<i7::ParticleLinkedAssetDef>(names.size());
					for (auto i = 0u; i < names.size(); i++)
					{
						data.m_linkedAssetList.assetList[i].material = alias_asset<i7::Material>(names[i], *ctx.allocator);
					}
					modules.push_back(module);

					if (ctx.material.shade == effect_material::shading::cloud)
					{
						ctx.system_flags |= i7::PARTICLE_SYSTEM_DEF_FLAG_HAS_NON_SPRITES;
					}
					else
					{
						ctx.state_flags |= i7::PARTICLE_STATE_DEF_FLAG_IS_SPRITE;
						ctx.system_flags |= i7::PARTICLE_SYSTEM_DEF_FLAG_HAS_SPRITES;
					}
					if (ctx.material.shade == effect_material::shading::lit || ctx.material.shade == effect_material::shading::emissive_colour ||
						ctx.material.shade == effect_material::shading::emissive_mask)
					{
						ctx.state_flags |= state_lit;
						if (ctx.refs->light_scale)
						{
							ctx.light_scale = ctx.refs->light_scale(ctx.effect, mean_path(elem));
						}
						if (ctx.material.shade == effect_material::shading::emissive_mask) // the emission takes the same colour
						{
							ctx.light_scale.fill((ctx.light_scale[0] + ctx.light_scale[1] + ctx.light_scale[2]) / 3.0f);
						}
					}
					return true;
				}

				void generate_init_flare_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					if (!ctx.flare)
					{
						return;
					}
					const auto& flare = *ctx.flare;
					const auto curve = [&](const std::vector<float>& values)
					{
						return values.empty() ? make_curve(ctx, { 1.0f }) : make_curve(ctx, values, 1.0f);
					};
					auto module = new_module(i7::PARTICLE_MODULE_INIT_FLARE);
					auto& data = module.moduleData.initFlare;
					data.m_position = 1.0f;
					std::copy_n(flare.direction, 3, data.m_direction.v);
					data.m_radialScaleX = { flare.size_at_centre, flare.size_slope };
					data.m_radialScaleY = data.m_radialScaleX;
					data.m_curves[0] = curve(flare.screen);
					data.m_curves[1] = curve(flare.screen);
					data.m_curves[2] = curve(flare.view_cone);
					data.m_curves[3] = curve({});
					data.m_flareFlags = (flare.screen.empty() ? 0u : i7::PARTICLE_FLARE_FLAG_SCREEN_CURVES) |
						(flare.view_cone.empty() ? 0u : i7::PARTICLE_FLARE_FLAG_DIRECTION_CURVES);
					modules.push_back(module);
				}

				void generate_init_occlusion_query_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					if (!ctx.flare || (ctx.elem->extraFlags & FX_ELEM_LENSFLARE_OCCLUDED_BY_GEOMETRY) == 0)
					{
						return;
					}
					auto module = new_module(i7::PARTICLE_MODULE_INIT_OCCLUSION_QUERY);
					std::fill_n(module.moduleData.initOcclusionQuery.m_worldSize, 2, 1.0f);
					ctx.state_flags |= i7::PARTICLE_STATE_DEF_FLAG_USE_OCCLUSION_QUERY;
					ctx.emitter_flags |= i7::PARTICLE_EMITTER_DEF_FLAG_USE_OCCLUSION_QUERY;
					ctx.system_flags |= i7::PARTICLE_SYSTEM_DEF_FLAG_USE_OCCLUSION_QUERY;
					modules.push_back(module);
				}

				void generate_init_oriented_sprite_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					if (!is_oriented_sprite(ctx.elem))
					{
						return;
					}
					auto module = new_module(i7::PARTICLE_MODULE_INIT_ORIENTED_SPRITE);
					auto& data = module.moduleData.initOrientedSprite;
					data.m_orientationQuat.v[1] = 0.7071067690849304f;
					data.m_orientationQuat.v[3] = 0.7071067690849304f;
					if ((ctx.elem->flags & T7_FX_ELEM_RUN_MASK) == T7_FX_ELEM_RUN_RELATIVE_TO_SPAWN)
					{
						data.m_orientationQuat.v[1] *= -1.0f;
					}
					if (has_fixed_spawn_angles(ctx.elem))
					{
						data.m_orientationQuat = multiply_quat(spawn_angles_quat(ctx.elem), data.m_orientationQuat);
					}
					modules.push_back(module);
				}

				void generate_init_tail_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					if (ctx.elem->elemType != FX_ELEM_TYPE_TAIL && ctx.elem->elemType != FX_ELEM_TYPE_LINE)
					{
						return;
					}
					auto module = new_module(i7::PARTICLE_MODULE_INIT_TAIL);
					auto& data = module.moduleData.initTail;
					const auto trailing = ctx.elem->elemType == FX_ELEM_TYPE_TAIL;
					const auto center = (trailing ? -1.0f : 1.0f) - ctx.elem->billboardPivot[1];
					data.m_tailLeading = center == 0.0f ? trailing : center < 0.0f;
					modules.push_back(module);
				}

				void generate_init_cloud_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					if (!ctx.has_material || ctx.material.shade != effect_material::shading::cloud)
					{
						return;
					}
					const auto vis = get_vis_samples(ctx.elem);
					auto module = new_module(i7::PARTICLE_MODULE_INIT_CLOUD);
					auto& data = module.moduleData.initCloud;
					std::vector<float> min, max;
					for (auto i = 0; i < vis.count; i++)
					{
						min.push_back(vis.samples[i].base.scale);
						max.push_back(vis.samples[i].base.scale + vis.samples[i].amplitude.scale);
					}
					auto any = false;
					for (const auto v : max)
					{
						any |= v != 0.0f;
					}
					if (!any)
					{
						min = max = { 1.0f };
					}
					make_curve_pair(ctx, min, max, data.curves[0], data.curves[1], data.m_flags);
					modules.push_back(module);
				}

				void generate_init_light_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					const auto* elem = ctx.elem;
					if (!is_light_type(elem->elemType))
					{
						return;
					}
					const auto* visual = elem->visualCount == 1 ? elem->visuals.instance.anonymous : nullptr;
					const auto* config = visual ? reinterpret_cast<const GfxConfig_Light*>(static_cast<const char*>(visual) + 8) : nullptr;
					if (config && !is_readable(config, sizeof(GfxConfig_Light)))
					{
						config = nullptr;
					}
					const auto spot = config && config->type != 4;

					ctx.system_flags |= i7::PARTICLE_SYSTEM_DEF_FLAG_HAS_LIGHTS | i7::PARTICLE_SYSTEM_DEF_FLAG_HAS_NON_SPRITES;
					ctx.emitter_flags |= i7::PARTICLE_EMITTER_DEF_FLAG_HAS_LIGHTS;

					i7::ParticleLinkedAssetListDef list{};
					list.numAssets = 1;
					list.assetList = ctx.allocator->allocate_array<i7::ParticleLinkedAssetDef>(1);
					list.assetList[0].lightDef = alias_asset<i7::GfxLightDef>(light_def, *ctx.allocator);

					if (!spot)
					{
						auto module = new_module(i7::PARTICLE_MODULE_INIT_LIGHT_OMNI);
						auto& data = module.moduleData.initLightOmni;
						data.m_flags |= i7::PARTICLE_MODULE_FLAG_HAS_LIGHT_DEFS;
						data.m_linkedAssetList = list;
						data.m_tonemappingScaleFactor = 0.0f;
						modules.push_back(module);
						return;
					}

					const auto vis = get_vis_samples(elem);
					const auto cone = vis.samples ? vis.samples[0].base.cone : 90.0f;
					auto module = new_module(i7::PARTICLE_MODULE_INIT_LIGHT_SPOT);
					auto& data = module.moduleData.initLightSpot;
					data.m_flags |= i7::PARTICLE_MODULE_FLAG_HAS_LIGHT_DEFS;
					data.m_linkedAssetList = list;
					data.m_fovOuter = cone * 0.5f * 0.017453292f;
					data.m_fovInner = data.m_fovOuter * std::clamp(config->near_edge, 0.0f, 1.0f);
					data.m_bulbRadius = 1.0f;
					data.m_bulbLength = 0.0f;
					data.m_brightness = 1.0f;
					data.m_toneMappingScaleFactor = 0.0f;
					data.m_disableShadowMap = true;
					data.m_disableDynamicShadows = true;
					modules.push_back(module);
				}

				void generate_init_model_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					const auto* elem = ctx.elem;
					if (elem->elemType != FX_ELEM_TYPE_MODEL || !elem->visualCount)
					{
						return;
					}
					std::vector<std::string> names;
					for (auto i = 0; i < elem->visualCount; i++)
					{
						const auto* model = elem->visualCount == 1 ? elem->visuals.instance.model : elem->visuals.array[i].model;
						if (const auto* name = asset_name(model))
						{
							names.push_back(name);
						}
					}
					if (names.empty())
					{
						return;
					}
					auto module = new_module(i7::PARTICLE_MODULE_INIT_MODEL);
					auto& data = module.moduleData.initModel;
					data.m_linkedAssetList.numAssets = static_cast<int>(names.size());
					data.m_linkedAssetList.assetList = ctx.allocator->allocate_array<i7::ParticleLinkedAssetDef>(names.size());
					for (auto i = 0u; i < names.size(); i++)
					{
						data.m_linkedAssetList.assetList[i].model = alias_asset<i7::XModel>(names[i], *ctx.allocator);
					}
					ctx.system_flags |= i7::PARTICLE_SYSTEM_DEF_FLAG_HAS_NON_SPRITES;
					modules.push_back(module);
				}

				void generate_init_runner_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					const auto* elem = ctx.elem;
					std::vector<std::string> names;
					if (ctx.element_part == part::spot_runner)
					{
						names.push_back(ctx.light_child);
					}
					else if (elem->elemType == FX_ELEM_TYPE_RUNNER)
					{
						for (auto i = 0; i < elem->visualCount; i++)
						{
							const auto& visual = elem->visualCount == 1 ? elem->visuals.instance : elem->visuals.array[i];
							const auto* name = safe_name(visual.effectDef.name);
							if (name && *name)
							{
								names.push_back(ctx.refs->effect(name));
							}
						}
					}
					if (names.empty())
					{
						return;
					}
					auto module = new_module(i7::PARTICLE_MODULE_INIT_RUNNER);
					auto& data = module.moduleData.initRunner;
					data.m_linkedAssetList.numAssets = static_cast<int>(names.size());
					data.m_linkedAssetList.assetList = ctx.allocator->allocate_array<i7::ParticleLinkedAssetDef>(names.size());
					for (auto i = 0u; i < names.size(); i++)
					{
						data.m_linkedAssetList.assetList[i].particleSystem = alias_asset<i7::ParticleSystemDef>(names[i], *ctx.allocator);
					}
					if (ctx.element_part == part::spot_runner)
					{
						data.m_stopChildOnDeath = true;
					}
					ctx.state_flags |= i7::PARTICLE_STATE_DEF_FLAG_HAS_CHILD_EFFECTS;
					modules.push_back(module);
				}

				void generate_init_spawn_shape_box_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					const auto* elem = ctx.elem;
					auto any = false;
					for (auto i = 0; i < 3; i++)
					{
						any |= elem->spawnOrigin[i].base != 0.0f || elem->spawnOrigin[i].amplitude != 0.0f;
					}
					if (!any)
					{
						return;
					}
					auto module = new_module(i7::PARTICLE_MODULE_INIT_SPAWN_SHAPE_BOX);
					auto& data = module.moduleData.initSpawnShapeBox;
					if ((elem->flags & T7_FX_ELEM_SPAWN_RELATIVE_TO_EFFECT) == 0 && elem->elemType != FX_ELEM_TYPE_TRAIL)
					{
						data.m_flags |= i7::PARTICLE_MODULE_FLAG_USE_WORLD_SPACE;
					}
					data.m_axisFlags = i7::PARTICLE_MODULE_AXES_FLAG_ALL;
					for (auto i = 0; i < 3; i++)
					{
						data.m_dimensionsMin.v[i] = elem->spawnOrigin[i].base;
						data.m_dimensionsMax.v[i] = elem->spawnOrigin[i].base + elem->spawnOrigin[i].amplitude;
					}
					ctx.state_flags |= i7::PARTICLE_STATE_DEF_FLAG_HAS_SPAWN_SHAPE;
					modules.push_back(module);
				}

				void generate_init_spawn_shape_sphere_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					const auto* elem = ctx.elem;
					if ((elem->flags & T7_FX_ELEM_SPAWN_OFFSET_MASK) != T7_FX_ELEM_SPAWN_OFFSET_SPHERE)
					{
						return;
					}
					auto module = new_module(i7::PARTICLE_MODULE_INIT_SPAWN_SHAPE_SPHERE);
					auto& data = module.moduleData.initSpawnShapeSphere;
					data.m_axisFlags = i7::PARTICLE_MODULE_AXES_FLAG_ALL;
					data.m_radius.min = elem->spawnOffsetRadius.base;
					data.m_radius.max = elem->spawnOffsetRadius.base + elem->spawnOffsetRadius.amplitude;
					ctx.state_flags |= i7::PARTICLE_STATE_DEF_FLAG_HAS_SPAWN_SHAPE;
					modules.push_back(module);
				}

				void generate_init_spawn_shape_cylinder_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					const auto* elem = ctx.elem;
					if ((elem->flags & T7_FX_ELEM_SPAWN_OFFSET_MASK) != T7_FX_ELEM_SPAWN_OFFSET_CYLINDER)
					{
						return;
					}
					auto module = new_module(i7::PARTICLE_MODULE_INIT_SPAWN_SHAPE_CYLINDER);
					auto& data = module.moduleData.initSpawnShapeCylinder;
					data.m_axisFlags = i7::PARTICLE_MODULE_AXES_FLAG_ALL;
					data.m_hasRotation = true;
					data.m_directionQuat.v[1] = 0.7071067690849304f;
					data.m_directionQuat.v[3] = 0.7071067690849304f;
					data.m_radius.min = elem->spawnOffsetRadius.base;
					data.m_radius.max = elem->spawnOffsetRadius.base + elem->spawnOffsetRadius.amplitude;
					data.m_halfHeight = elem->spawnOffsetHeight.amplitude * 0.5f;
					data.unk.v[0] = elem->spawnOffsetHeight.base + data.m_halfHeight;
					ctx.state_flags |= i7::PARTICLE_STATE_DEF_FLAG_HAS_SPAWN_SHAPE;
					modules.push_back(module);
				}

				void generate_init_geo_trail_module(convert_context& ctx, std::vector<i7::ParticleModuleDef>& modules)
				{
					if (ctx.elem->elemType != FX_ELEM_TYPE_TRAIL)
					{
						return;
					}
					auto module = new_module(i7::PARTICLE_MODULE_INIT_GEO_TRAIL);
					auto& data = module.moduleData.initGeoTrail;
					data.m_numPointsMax = 16;
					data.m_numSheets = 2;
					data.m_splitDistance = 8.0f;
					data.m_tileDistance = 8.0f;
					const auto* trail = ctx.elem->extended.trailDef;
					if (trail)
					{
						data.m_splitDistance = static_cast<float>(trail->repeatDist);
						data.m_tileDistance = static_cast<float>(trail->repeatDist);
						data.m_scrollTime = trail->scrollTimeMsec / 1000.0f;
						data.m_fadeInDistance = trail->fadeInDist;
						data.m_fadeOutDistance = trail->fadeOutDist;
					}
					modules.push_back(module);
				}

				void generate_test_module(convert_context& ctx, const FxEffectDefRef ref, const i7::ParticleModuleType type,
					const bool kill, std::vector<i7::ParticleModuleDef>& modules)
				{
					const auto* name = safe_name(ref.name);
					if (!name || !*name)
					{
						return;
					}
					auto module = new_module(type);
					auto& data = module.moduleData.testDeath;
					data.m_moduleIndex = static_cast<unsigned short>(ctx.test_module_index++);
					data.m_eventHandlerData.m_kill = kill;
					data.m_eventHandlerData.m_linkedAssetList.numAssets = 1;
					data.m_eventHandlerData.m_linkedAssetList.assetList = ctx.allocator->allocate_array<i7::ParticleLinkedAssetDef>(1);
					data.m_eventHandlerData.m_linkedAssetList.assetList[0].particleSystem =
						alias_asset<i7::ParticleSystemDef>(ctx.refs->effect(name), *ctx.allocator);
					ctx.state_flags |= i7::PARTICLE_STATE_DEF_FLAG_HAS_CHILD_EFFECTS;
					if (type == i7::PARTICLE_MODULE_TEST_IMPACT)
					{
						ctx.state_flags |= i7::PARTICLE_STATE_DEF_FLAG_HANDLE_ON_IMPACT;
					}
					modules.push_back(module);
				}

				void store_group(convert_context& ctx, i7::ParticleModuleGroupDef* group, const std::vector<i7::ParticleModuleDef>& modules)
				{
					group->numModules = static_cast<int>(modules.size());
					group->disabled = false;
					group->moduleDefs = nullptr;
					if (!modules.empty())
					{
						group->moduleDefs = ctx.allocator->allocate_array<i7::ParticleModuleDef>(modules.size());
						std::memcpy(group->moduleDefs, modules.data(), modules.size() * sizeof(i7::ParticleModuleDef));
					}
				}

				unsigned int convert_elem_type(const FxElemDef* elem, const convert_context& ctx)
				{
					if (ctx.flare)
					{
						return i7::PARTICLE_ELEMENT_TYPE_FLARE;
					}
					switch (elem->elemType)
					{
					case FX_ELEM_TYPE_SPRITE_BILLBOARD: return i7::PARTICLE_ELEMENT_TYPE_BILLBOARD_SPRITE;
					case FX_ELEM_TYPE_SPRITE_ORIENTED:
					case FX_ELEM_TYPE_SPRITE_ROTATED: return i7::PARTICLE_ELEMENT_TYPE_ORIENTED_SPRITE;
					case FX_ELEM_TYPE_TAIL:
					case FX_ELEM_TYPE_LINE: return i7::PARTICLE_ELEMENT_TYPE_TAIL;
					case FX_ELEM_TYPE_TRAIL: return i7::PARTICLE_ELEMENT_TYPE_GEO_TRAIL;
					case FX_ELEM_TYPE_CLOUD:
						return ctx.has_material && ctx.material.shade == effect_material::shading::cloud
							? i7::PARTICLE_ELEMENT_TYPE_CLOUD : i7::PARTICLE_ELEMENT_TYPE_BILLBOARD_SPRITE;
					case FX_ELEM_TYPE_MODEL: return i7::PARTICLE_ELEMENT_TYPE_MODEL;
					case FX_ELEM_TYPE_OMNI_LIGHT:
					case FX_ELEM_TYPE_SPOT_LIGHT:
					{
						const auto* visual = elem->visualCount == 1 ? elem->visuals.instance.anonymous : nullptr;
						const auto* config = visual ? reinterpret_cast<const GfxConfig_Light*>(static_cast<const char*>(visual) + 8) : nullptr;
						const auto spot = config && is_readable(config, sizeof(GfxConfig_Light)) && config->type != 4;
						return spot ? i7::PARTICLE_ELEMENT_TYPE_LIGHT_SPOT : i7::PARTICLE_ELEMENT_TYPE_LIGHT_OMNI;
					}
					case FX_ELEM_TYPE_DECAL: return i7::PARTICLE_ELEMENT_TYPE_DECAL;
					case FX_ELEM_TYPE_RUNNER: return i7::PARTICLE_ELEMENT_TYPE_RUNNER;
					default: return i7::PARTICLE_ELEMENT_TYPE_BILLBOARD_SPRITE;
					}
				}

				bool convert_elem(convert_context& ctx, i7::ParticleEmitterDef* emitter, const bool looping)
				{
					const auto* elem = ctx.elem;
					ctx.emitter_flags = 0;
					ctx.state_flags = 0;
					ctx.has_material = false;
					ctx.light_scale.fill(1.0f);
					ctx.material = {};
					const auto whole = ctx.element_part == part::whole;
					const auto runner_part = ctx.element_part == part::spot_runner;
					const auto light_part = ctx.element_part == part::spot_light;
					const auto no_visual = whole && is_sprite_type(elem->elemType) && !elem->visualCount;

					std::vector<i7::ParticleModuleDef> init_modules;
					generate_init_spawn_module(ctx, init_modules);
					generate_init_attributes_module(ctx, init_modules);
					if (no_visual)
					{
						const auto spawns = safe_name(elem->effectOnDeath.name) || safe_name(elem->effectOnImpact.name) ||
							safe_name(elem->effectEmitted.name);
						if (!spawns)
						{
							ZONETOOL_INFO("effect \"%s\": element %d has no visuals and spawns nothing; left out (BO3 draws nothing for it)",
								ctx.effect->name, ctx.elem_index);
							return false;
						}
						ctx.state_flags |= i7::PARTICLE_STATE_DEF_FLAG_IS_SPRITE;
						ctx.system_flags |= i7::PARTICLE_SYSTEM_DEF_FLAG_HAS_SPRITES;
					}
					else if (whole && is_sprite_type(elem->elemType) && !generate_init_material_module(ctx, init_modules))
					{
						ZONETOOL_WARNING("effect \"%s\": element %d (type %u) has no material that converts; left out", ctx.effect->name,
							ctx.elem_index, elem->elemType);
						return false;
					}
					if (whole && !no_visual)
					{
						generate_init_cloud_module(ctx, init_modules);
						generate_init_tail_module(ctx, init_modules);
						generate_init_geo_trail_module(ctx, init_modules);
					}
					if (!runner_part)
					{
						generate_init_light_module(ctx, init_modules);
					}
					if (whole)
					{
						generate_init_model_module(ctx, init_modules);
					}
					if (!light_part)
					{
						generate_init_runner_module(ctx, init_modules);
					}
					if (whole && !no_visual)
					{
						generate_init_flare_module(ctx, init_modules);
						generate_init_occlusion_query_module(ctx, init_modules);
						generate_init_oriented_sprite_module(ctx, init_modules);
						generate_init_atlas_module(ctx, init_modules);
					}
					generate_init_relative_velocity_module(ctx, init_modules);
					if (whole)
					{
						generate_init_rotation_module(ctx, init_modules);
					}
					if (!light_part)
					{
						generate_init_rotation3d_module(ctx, init_modules);
						generate_init_spawn_shape_box_module(ctx, init_modules);
						generate_init_spawn_shape_cylinder_module(ctx, init_modules);
						generate_init_spawn_shape_sphere_module(ctx, init_modules);
					}

					std::vector<i7::ParticleModuleDef> update_modules;
					if (!runner_part)
					{
						generate_color_module(ctx, update_modules);
						generate_emissive_module(ctx, update_modules);
						generate_flare_intensity_module(ctx, update_modules);
						generate_size_module(ctx, update_modules);
					}
					if (whole)
					{
						generate_rotation_module(ctx, update_modules);
					}
					if (!light_part)
					{
						generate_velocity_modules(ctx, update_modules);
						generate_gravity_module(ctx, update_modules);
					}
					if (whole && !no_visual)
					{
						generate_tail_orientation_module(ctx, update_modules);
					}

					ctx.test_module_index = 0;
					std::vector<i7::ParticleModuleDef> test_modules;
					if (!light_part)
					{
						generate_test_module(ctx, elem->effectOnDeath, i7::PARTICLE_MODULE_TEST_DEATH, false, test_modules);
						generate_test_module(ctx, elem->effectOnImpact, i7::PARTICLE_MODULE_TEST_IMPACT, false, test_modules);
						generate_test_module(ctx, elem->effectEmitted, i7::PARTICLE_MODULE_TEST_BIRTH, false, test_modules);
					}

					*emitter = {};
					emitter->particleSpawnRate = { 5.0f, 5.0f };
					emitter->particleBurstCount = { 1, 1 };
					emitter->particleLife.min = elem->lifeSpanMsec.base / 1000.0f;
					emitter->particleLife.max = (elem->lifeSpanMsec.base + elem->lifeSpanMsec.amplitude) / 1000.0f;
					emitter->particleDelay.min = elem->spawnDelayMsec.base / 1000.0f;
					emitter->particleDelay.max = (elem->spawnDelayMsec.base + elem->spawnDelayMsec.amplitude) / 1000.0f;

					if (light_part)
					{
						emitter->particleSpawnRate = { 1.0f, 1.0f };
						emitter->particleDelay = { 0.0f, 0.0f };
						emitter->particleCountMax = 1;
						ctx.emitter_flags |= i7::PARTICLE_EMITTER_DEF_FLAG_USE_BURST_MODE;
					}
					else if (looping)
					{
						const auto interval = std::max(1, elem->spawn.looping.intervalMsec);
						const auto per_second = 1000.0f / static_cast<float>(interval);
						const auto spawn_min = std::max(0, elem->spawn.looping.spawnCount.base);
						const auto spawn_max = std::max(spawn_min, elem->spawn.looping.spawnCount.base + elem->spawn.looping.spawnCount.amplitude);
						emitter->particleSpawnRate.min = spawn_min * per_second;
						emitter->particleSpawnRate.max = spawn_max * per_second;
						auto alive = static_cast<int>(std::ceil(emitter->particleSpawnRate.max * std::max(0.0f, emitter->particleLife.max))) + 1;
						if (elem->spawn.looping.count != 0x7FFFFFFF)
						{
							const auto count = std::max(1, elem->spawn.looping.count);
							emitter->emitterLife.min = emitter->emitterLife.max = count * interval / 1000.0f;
							alive = std::min(alive, count * std::max(1, spawn_max));
						}
						emitter->particleCountMax = static_cast<unsigned int>(std::max(1, alive));
					}
					else
					{
						emitter->particleBurstCount.min = elem->spawn.oneShot.count.base;
						emitter->particleBurstCount.max = elem->spawn.oneShot.count.base + elem->spawn.oneShot.count.amplitude;
						emitter->particleCountMax = static_cast<unsigned int>(std::max(1, emitter->particleBurstCount.max));
						ctx.emitter_flags |= i7::PARTICLE_EMITTER_DEF_FLAG_USE_BURST_MODE;
					}

					if (has_distance_fade(elem) && !light_part)
					{
						emitter->fadeOutMaxDistance = std::max(distance_fade_end(elem), 0.0f);
					}
					if (elem->spawnRange.amplitude != 0.0f && !light_part)
					{
						const auto range_min = std::max(0.0f, elem->spawnRange.base);
						const auto range_max = elem->spawnRange.base + elem->spawnRange.amplitude;
						emitter->spawnRangeSq.min = range_min * range_min;
						emitter->spawnRangeSq.max = range_max * range_max;
					}
					if (elem->fadeInRange.amplitude != 0.0f && !light_part)
					{
						auto range_min = std::sqrt(emitter->spawnRangeSq.min);
						auto range_max = emitter->spawnRangeSq.max > 0.0f ? std::sqrt(emitter->spawnRangeSq.max) : 1.0e6f;
						range_max = std::min(range_max, elem->fadeInRange.base + elem->fadeInRange.amplitude);
						range_min = std::min(range_min, range_max);
						emitter->spawnRangeSq.min = range_min * range_min;
						emitter->spawnRangeSq.max = range_max * range_max;
					}
					emitter->spawnFrustumCullRadius = light_part ? 0.0f : elem->spawnFrustumCullRadius;
					emitter->unk2 = 100.0f;
					if (elem->flags & T7_FX_ELEM_DRAW_PAST_FOG)
					{
						ctx.emitter_flags |= i7::PARTICLE_EMITTER_DEF_FLAG_DRAW_PAST_FOG;
					}

					emitter->numStates = 1;
					emitter->stateDefs = ctx.allocator->allocate<i7::ParticleStateDef>();
					auto* state = emitter->stateDefs;
					state->elementType = runner_part ? i7::PARTICLE_ELEMENT_TYPE_RUNNER
						: light_part ? i7::PARTICLE_ELEMENT_TYPE_LIGHT_SPOT
						: no_visual ? i7::PARTICLE_ELEMENT_TYPE_BILLBOARD_SPRITE : convert_elem_type(elem, ctx);
					state->moduleGroupDefs = ctx.allocator->allocate_array<i7::ParticleModuleGroupDef>(i7::PARTICLE_MODULE_GROUP_COUNT);
					store_group(ctx, &state->moduleGroupDefs[i7::PARTICLE_MODULE_GROUP_INIT], init_modules);
					store_group(ctx, &state->moduleGroupDefs[i7::PARTICLE_MODULE_GROUP_UPDATE], update_modules);
					store_group(ctx, &state->moduleGroupDefs[i7::PARTICLE_MODULE_GROUP_TEST], test_modules);

					emitter->flags = ctx.emitter_flags;
					state->flags = ctx.state_flags;
					return true;
				}

				std::string identity(const std::string& name)
				{
					return name;
				}

				effect_material::converted legacy_material(const Material* material, const FxElemDef*)
				{
					effect_material::converted out{};
					const auto* loaded = find_asset<const Material>(ASSET_TYPE_MATERIAL, asset_name(material));
					const auto* full = loaded ? loaded : material;
					out.name = material::get_converted_name(const_cast<Material*>(full));
					return out;
				}
			}

			std::vector<path_point> shadow_casters(const FxEffectDef* effect)
			{
				std::vector<path_point> out;
				for (auto i = 0; i < effect->elemDefCountLooping; i++)
				{
					const auto* elem = &effect->elemDefs[i];
					const auto& spawn = elem->spawn.looping;
					if (!casts_shadow(elem) || spawn.intervalMsec <= 0)
					{
						continue;
					}
					const auto life = elem->lifeSpanMsec.base + elem->lifeSpanMsec.amplitude * 0.5f;
					const auto alive = (spawn.spawnCount.base + spawn.spawnCount.amplitude * 0.5f) * life / static_cast<float>(spawn.intervalMsec);
					for (auto& point : mean_path(elem))
					{
						point.alive = alive / static_cast<float>(get_vis_samples(elem).intervals());
						out.push_back(point);
					}
				}
				return out;
			}

			const references& standalone_references()
			{
				static const references refs{ identity, legacy_material };
				return refs;
			}

			namespace
			{
				void finish_system(i7::ParticleSystemDef* out, const unsigned int system_flags)
				{
					out->flags = system_flags | i7::PARTICLE_SYSTEM_DEF_FLAG_KILL_STOPPED_INFINITE_EFFECTS;
					out->version = 15;
					out->occlusionOverrideEmitterIndex = -1;
					out->phaseOptions = i7::PARTICLE_PHASE_OPTION_PHASE_NEVER;
					out->drawFrustumCullRadius = -1.0f;
					out->updateFrustumCullRadius = -1.0f;
					out->sunDistance = 100000.0f;
					out->editorRotation.v[3] = 1.0f;
				}

				bool fixed_spawn(const FxElemDef* elem)
				{
					if ((elem->flags & T7_FX_ELEM_SPAWN_OFFSET_MASK) != 0 || (elem->flags & T7_FX_ELEM_SPAWN_RELATIVE_TO_EFFECT) == 0)
					{
						return false;
					}
					for (auto i = 0; i < 3; i++)
					{
						if (elem->spawnOrigin[i].amplitude != 0.0f || elem->spawnAngles[i].amplitude != 0.0f ||
							elem->angularVelocity[i].base != 0.0f || elem->angularVelocity[i].amplitude != 0.0f)
						{
							return false;
						}
					}
					return true;
				}

				const NewLensflareDef* lens_flare(const FxElemDef* elem)
				{
					const auto* name = elem->elemType == FX_ELEM_TYPE_LENS_FLARE ? asset_name(elem->extended.lensflareDef) : nullptr;
					if (!name)
					{
						return nullptr;
					}
					const auto* loaded = find_asset<const NewLensflareDef>(ASSET_TYPE_NEW_LENSFLARE_DEF, name);
					const auto* flare = loaded ? loaded : elem->extended.lensflareDef;
					return is_readable(flare, sizeof(NewLensflareDef)) &&
						is_readable(flare->elements, sizeof(NewLensflareElement) * flare->elementCount) ? flare : nullptr;
				}

				bool is_screen_gradient(const LensflareGradient& gradient)
				{
					return gradient.modes[0] == LENSFLARE_GRADIENT_SOURCE_TO_SCREEN || gradient.modes[1] == LENSFLARE_GRADIENT_SOURCE_TO_SCREEN;
				}

				float screen_gradient(const LensflareGradient& gradient, const float distance)
				{
					float values[2]{};
					auto used = 0;
					for (auto i = 0; i < 2; i++)
					{
						if (gradient.modes[i] != LENSFLARE_GRADIENT_SOURCE_TO_SCREEN)
						{
							continue;
						}
						const auto length = std::max(gradient.radialPosEnd[i] - gradient.radialPosBegin[i], 1.0e-6f);
						const auto part = std::clamp((distance - gradient.radialPosBegin[i]) / length, 0.0f, 1.0f);
						const auto value = std::lerp(gradient.innerValue[i], gradient.outerValue[i], part);
						values[used++] = std::copysign(std::pow(std::fabs(value), gradient.power[i]), value);
					}
					if (used < 2)
					{
						return used ? values[0] : 1.0f;
					}
					switch (gradient.mixMode)
					{
					case LENSFLARE_GRADIENT_ADD: return values[0] + values[1];
					case LENSFLARE_GRADIENT_MIN: return std::min(values[0], values[1]);
					case LENSFLARE_GRADIENT_MAX: return std::max(values[0], values[1]);
					default: return values[0] * values[1];
					}
				}

				constexpr auto screen_steps = 16;

				using screen_quarter = std::array<std::array<double, screen_steps + 1>, screen_steps + 1>;

				std::vector<float> separate_screen_axes(const screen_quarter& light) // IW7 multiplies one curve per screen axis
				{
					std::array<double, screen_steps + 1> axis;
					axis.fill(1.0);
					for (auto round = 0; round < 256; round++)
					{
						const auto length = std::inner_product(axis.begin(), axis.end(), axis.begin(), 0.0);
						auto next = axis;
						for (auto x = 0; x <= screen_steps && length > 0.0; x++)
						{
							const auto along = std::inner_product(axis.begin(), axis.end(), light[x].begin(), 0.0) / length;
							next[x] = std::sqrt(axis[x] * std::clamp(along, 0.0, 1.0));
						}
						axis = next;
					}
					std::vector<float> curve;
					for (auto i = -screen_steps; i <= screen_steps; i++)
					{
						curve.push_back(static_cast<float>(axis[std::abs(i)]));
					}
					return curve;
				}

				void fit_screen_gradients(flare_layer& out, const NewLensflareElement& layer, const float peak)
				{
					screen_quarter light{};
					double w = 0.0, wr = 0.0, wrr = 0.0, ws = 0.0, wrs = 0.0;
					for (auto y = 0; y <= screen_steps; y++)
					{
						for (auto x = 0; x <= screen_steps; x++)
						{
							const auto distance = std::hypot(static_cast<float>(x), static_cast<float>(y)) / screen_steps;
							const auto shown = std::max(0.0f, screen_gradient(layer.colorGradient, distance)) / peak;
							light[y][x] = map::flare_fade(shown);
							const auto size = screen_gradient(layer.scaleGradient, distance);
							w += light[y][x];
							wr += light[y][x] * distance;
							wrr += light[y][x] * distance * distance;
							ws += light[y][x] * size;
							wrs += light[y][x] * distance * size;
						}
					}
					if (is_screen_gradient(layer.colorGradient))
					{
						out.screen = separate_screen_axes(light);
					}
					const auto determinant = w * wrr - wr * wr;
					if (is_screen_gradient(layer.scaleGradient) && determinant > 1.0e-9)
					{
						out.size_at_centre = static_cast<float>((ws * wrr - wrs * wr) / determinant);
						out.size_slope = static_cast<float>((w * wrs - wr * ws) / determinant);
					}
				}

				std::vector<float> flare_view_cone(const FxElemDef* elem)
				{
					const auto squared_cosine = [](const unsigned int degrees)
					{
						const auto cosine = std::cos(static_cast<float>(degrees) * std::numbers::pi_v<float> / 180.0f);
						return cosine * cosine;
					};
					const auto inner = squared_cosine(elem->falloffBeginAngle), outer = squared_cosine(elem->falloffEndAngle);
					std::vector<float> out;
					constexpr auto intervals = 32;
					for (auto i = 0; i <= intervals; i++)
					{
						const auto cosine = static_cast<float>(i) / intervals;
						const auto visible = std::clamp((cosine * cosine - outer) / (inner - outer), 0.0f, 1.0f);
						out.push_back(map::flare_fade(visible));
					}
					return out;
				}

				flare_layer make_flare_layer(const FxElemDef* elem, const NewLensflareDef* flare, const std::uint32_t index)
				{
					flare_layer out{ flare, index };
					const auto& layer = flare->elements[index];
					if ((flare->type & LENSFLARE_DIRECTIONAL) != 0 && elem->falloffEndAngle > elem->falloffBeginAngle)
					{
						out.view_cone = flare_view_cone(elem);
						const auto* direction = elem->collMins; // lfSourceDir
						const auto length = std::hypot(direction[0], direction[1], direction[2]);
						for (auto i = 0; i < 3 && length > 1.0e-4f; i++)
						{
							out.direction[i] = direction[i] / length;
						}
					}

					auto peak = 1.0f;
					for (auto i = 0; i <= screen_steps * 2; i++)
					{
						peak = std::max(peak, screen_gradient(layer.colorGradient, static_cast<float>(i) / screen_steps));
					}
					fit_screen_gradients(out, layer, peak);

					float light[3];
					for (auto i = 0; i < 3; i++)
					{
						light[i] = map::flare_light(std::max(0.0f, layer.color[i]) * layer.colorIntensity * peak);
					}
					const auto brightest = std::max({ light[0], light[1], light[2], 1.0e-6f });
					for (auto i = 0; i < 3; i++)
					{
						out.tint[i] = std::sqrt(light[i] / brightest);
					}
					out.intensity = std::sqrt(brightest);

					for (const auto& ramp : layer.distanceRamps)
					{
						if (ramp.slope != 0.0f)
						{
							out.fade_distance = std::max({ out.fade_distance, -ramp.offset / ramp.slope, (1.0f - ramp.offset) / ramp.slope });
						}
					}
					constexpr auto intervals = 32;
					for (auto i = 0; i <= intervals && out.fade_distance > 0.0f; i++)
					{
						const auto distance = out.fade_distance * i / intervals;
						const auto visible = std::clamp(std::min(layer.distanceRamps[0].slope * distance + layer.distanceRamps[0].offset,
							layer.distanceRamps[1].slope * distance + layer.distanceRamps[1].offset), 0.0f, 1.0f);
						const auto shown = std::pow(visible, layer.distancePower) * layer.distanceScale + layer.distanceBias;
						out.fade.push_back(map::flare_fade(std::max(0.0f, shown)));
					}
					return out;
				}

				int convert_flare(const convert_context& flare_ctx, unsigned int& system_flags, i7::ParticleEmitterDef* emitters, const bool looping)
				{
					const auto* elem = flare_ctx.elem;
					const auto* flare = lens_flare(elem);
					if (!flare)
					{
						ZONETOOL_WARNING("effect \"%s\": element %d has no loaded lens flare; left out", flare_ctx.effect->name, flare_ctx.elem_index);
						return 0;
					}

					auto converted = 0;
					for (auto i = 0u; i < flare->elementCount; i++)
					{
						const auto& layer = flare->elements[i];
						if (layer.grimeIntensity > 0.0f)
						{
							ZONETOOL_WARNING("effect \"%s\": lens flare layer %u lights BO3's lens grime (%g); IW7 has no lens grime",
								flare_ctx.effect->name, i, layer.grimeIntensity);
						}
						if (layer.colorIntensity <= 0.0f || layer.scaleX <= 0.0f || layer.scaleY <= 0.0f)
						{
							continue;
						}
						if (layer.scaleType != LENSFLARE_WORLD_SCALE || layer.count != 1)
						{
							ZONETOOL_WARNING("effect \"%s\": lens flare layer %u is screen scaled or repeated; left out", flare_ctx.effect->name, i);
							continue;
						}
						for (const auto* gradient : { &layer.colorGradient, &layer.scaleGradient })
						{
							for (const auto mode : gradient->modes)
							{
								if (mode != LENSFLARE_GRADIENT_NONE && mode != LENSFLARE_GRADIENT_SOURCE_TO_SCREEN)
								{
									ZONETOOL_WARNING("effect \"%s\": lens flare layer %u has a gradient of type %u; IW7 has none like it",
										flare_ctx.effect->name, i, static_cast<unsigned int>(mode));
								}
							}
						}

						constexpr auto world_half_size = 50.0f * 0.5f;
						auto vis = get_vis_samples(elem);
						std::vector<t7_vis_sample> samples(std::max(1, vis.count));
						for (auto s = 0u; s < samples.size(); s++)
						{
							const auto intensity = vis.samples ? vis.samples[s].base.intensity : 1.0f;
							const auto range = vis.samples ? vis.samples[s].amplitude.intensity : 0.0f;
							const auto alpha = [](const float v) { return static_cast<unsigned char>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f)); };
							samples[s].base = { { 255, 255, 255, alpha(intensity) } };
							samples[s].amplitude = { { 255, 255, 255, alpha(intensity + range) } };
							samples[s].base.size[0] = layer.scaleX * world_half_size;
							samples[s].base.size[1] = layer.scaleY * world_half_size;
						}

						auto sprite = *elem;
						sprite.elemType = FX_ELEM_TYPE_SPRITE_BILLBOARD;
						sprite.flags |= T7_FX_ELEM_NONUNIFORM_SCALE;
						sprite.visualCount = 1;
						sprite.visuals = {};
						sprite.computeVisuals = {};
						sprite.extended = {};
						sprite.atlas = {};
						sprite.visStateIntervalCount = static_cast<byte>(samples.size() - 1);
						sprite.visSamples = reinterpret_cast<decltype(sprite.visSamples)>(samples.data());

						const auto converted_layer = make_flare_layer(elem, flare, i);
						auto ctx = flare_ctx;
						ctx.elem = &sprite;
						ctx.flare = &converted_layer;
						auto& emitter = emitters[converted];
						if (!convert_elem(ctx, &emitter, looping))
						{
							continue;
						}
						system_flags |= ctx.system_flags;
						emitter.fadeOutMaxDistance = converted_layer.fade_distance;
						if (looping && elem->spawn.looping.count == 0x7FFFFFFF && elem->spawn.looping.intervalMsec <= elem->lifeSpanMsec.base)
						{
							emitter.particleSpawnRate = { 10.0f, 10.0f };
							emitter.particleLife = { 0.1f, 0.1f };
							emitter.particleCountMax = 1;
							emitter.spawnFrustumCullRadius = 0.0f;
						}
						converted++;
					}
					return converted;
				}

				bool aimed_spot(const FxElemDef* elem, const convert_context& ctx)
				{
					if (convert_elem_type(elem, ctx) != i7::PARTICLE_ELEMENT_TYPE_LIGHT_SPOT)
					{
						return false;
					}
					for (auto i = 0; i < 3; i++)
					{
						if (elem->spawnAngles[i].base != 0.0f || elem->spawnAngles[i].amplitude != 0.0f ||
							elem->angularVelocity[i].base != 0.0f || elem->angularVelocity[i].amplitude != 0.0f)
						{
							return true;
						}
					}
					return false;
				}
			}

			zonetool::iw7::ParticleSystemDef* convert(FxEffectDef* asset, utils::memory::allocator& allocator, const references& refs,
				std::vector<zonetool::iw7::ParticleSystemDef*>* children)
			{
				auto* out = allocator.allocate<i7::ParticleSystemDef>();
				out->name = allocator.duplicate_string(refs.effect(asset->name));

				convert_context ctx{};
				ctx.allocator = &allocator;
				ctx.refs = &refs;
				ctx.effect = asset;

				const auto count = asset->elemDefCountLooping + asset->elemDefCountOneShot + asset->elemDefCountEmission;
				auto capacity = std::max(1, count);
				for (auto i = 0; i < count && is_readable(asset->elemDefs, sizeof(FxElemDef) * count); i++)
				{
					const auto* flare = lens_flare(&asset->elemDefs[i]);
					capacity += flare ? flare->elementCount : 0;
				}
				out->emitterDefs = allocator.allocate_array<i7::ParticleEmitterDef>(capacity);
				auto converted = 0;
				for (auto i = 0; i < count && is_readable(asset->elemDefs, sizeof(FxElemDef) * count); i++)
				{
					auto* elem = &asset->elemDefs[i];
					ctx.elem = elem;
					ctx.elem_index = i;
					ctx.element_part = part::whole;
					if (const auto* trace = option("fx_trace"); trace && std::strstr(asset->name, trace))
					{
						const auto vis = get_vis_samples(elem);
						const auto* c = vis.samples ? vis.samples[0].base.color : nullptr;
						ZONETOOL_INFO("trace \"%s\" elem %d: type %u, visuals %u, flags 0x%X, colour %u %u %u %u, intensity %g, radius %g",
							asset->name, i, elem->elemType, elem->visualCount, elem->flags, c ? c[0] : 0, c ? c[1] : 0, c ? c[2] : 0,
							c ? c[3] : 0, vis.samples ? vis.samples[0].base.intensity : 0.0f, vis.samples ? vis.samples[0].base.radius : 0.0f);
						if (is_light_type(elem->elemType) && elem->visualCount == 1)
						{
							const auto* cfg = reinterpret_cast<const GfxConfig_Light*>(static_cast<const char*>(elem->visuals.instance.anonymous) + 8);
							if (is_readable(cfg, sizeof(GfxConfig_Light)))
							{
								ZONETOOL_INFO("trace elem %d light template: type %d, dAtt %g, cut %g..%g, edge %g %g, colour %g %g %g", i,
									static_cast<int>(cfg->type), cfg->dAttenuation, cfg->cut_on, cfg->cut_off, cfg->near_edge, cfg->far_edge,
									cfg->_color[0], cfg->_color[1], cfg->_color[2]);
							}
						}
						ZONETOOL_INFO("trace elem %d spawn angles %g+%g %g+%g %g+%g", i, elem->spawnAngles[0].base, elem->spawnAngles[0].amplitude,
							elem->spawnAngles[1].base, elem->spawnAngles[1].amplitude, elem->spawnAngles[2].base, elem->spawnAngles[2].amplitude);
						ZONETOOL_INFO("trace elem %d spawn origin %g+%g %g+%g %g+%g", i, elem->spawnOrigin[0].base, elem->spawnOrigin[0].amplitude,
							elem->spawnOrigin[1].base, elem->spawnOrigin[1].amplitude, elem->spawnOrigin[2].base, elem->spawnOrigin[2].amplitude);
						const auto vel = get_vel_samples(elem);
						for (auto k = 0; k < vel.count; k++)
						{
							const auto& l = vel.samples[k].local;
							const auto& w = vel.samples[k].world;
							ZONETOOL_INFO("trace elem %d velocity %d: local %g %g %g + %g %g %g, world %g %g %g + %g %g %g", i, k,
								l.velocity_base[0], l.velocity_base[1], l.velocity_base[2], l.velocity_amplitude[0], l.velocity_amplitude[1],
								l.velocity_amplitude[2], w.velocity_base[0], w.velocity_base[1], w.velocity_base[2], w.velocity_amplitude[0],
								w.velocity_amplitude[1], w.velocity_amplitude[2]);
						}
						for (auto k = 0; k < vis.count; k++)
						{
							const auto& b = vis.samples[k].base;
							const auto& a = vis.samples[k].amplitude;
							ZONETOOL_INFO("trace elem %d sample %d: colour %u %u %u %u / %u %u %u %u, intensity %g / %g", i, k,
								b.color[0], b.color[1], b.color[2], b.color[3], a.color[0], a.color[1], a.color[2], a.color[3],
								b.intensity, a.intensity);
						}
					}
					if (elem->elemType == FX_ELEM_TYPE_LENS_FLARE)
					{
						converted += convert_flare(ctx, ctx.system_flags, &out->emitterDefs[converted], i < asset->elemDefCountLooping);
						continue;
					}
					if (elem->elemType > FX_ELEM_TYPE_RUNNER || elem->elemType == FX_ELEM_TYPE_SOUND ||
						elem->elemType == FX_ELEM_TYPE_UNKNOWN_9)
					{
						ZONETOOL_WARNING("effect \"%s\": element %d of type %u has no conversion; left out", asset->name, i, elem->elemType);
						continue;
					}
					if (children && aimed_spot(elem, ctx))
					{
						if (fixed_spawn(elem))
						{
							auto still = *elem;
							for (auto k = 0; k < 3; k++)
							{
								still.spawnOrigin[k] = {};
								still.spawnAngles[k] = {};
							}
							auto* child = allocator.allocate<i7::ParticleSystemDef>();
							child->name = allocator.duplicate_string(std::string(out->name) + "_l" + std::to_string(i));
							child->emitterDefs = allocator.allocate_array<i7::ParticleEmitterDef>(1);
							auto light = ctx;
							light.elem = &still;
							light.system_flags = 0;
							light.emitter_flags = 0;
							if (convert_elem(light, &child->emitterDefs[0], i < asset->elemDefCountLooping))
							{
								child->numEmitters = 1;
								finish_system(child, light.system_flags);
								children->push_back(child);
								aimed_light a{ out->name, child->name };
								const auto* angles = elem->spawnAngles;
								const auto s_p = std::sin(angles[0].base), c_p = std::cos(angles[0].base);
								const auto s_y = std::sin(angles[1].base), c_y = std::cos(angles[1].base);
								const auto s_r = std::sin(angles[2].base), c_r = std::cos(angles[2].base);
								const float forward[3] = { c_p * c_y, c_p * s_y, -s_p };
								const float up[3] = { c_r * s_p * c_y + s_r * s_y, c_r * s_p * s_y - s_r * c_y, c_r * c_p };
								for (auto k = 0; k < 3; k++)
								{
									a.origin[k] = elem->spawnOrigin[k].base;
									a.forward[k] = forward[k];
									a.up[k] = up[k];
								}
								aimed_lights().push_back(a);
							}
							continue;
						}
						ZONETOOL_WARNING("effect \"%s\": element %d is a spot light with random or turning spawn angles; IW7 aims it along the effect's axis", asset->name, i);
						auto* child = allocator.allocate<i7::ParticleSystemDef>();
						child->name = allocator.duplicate_string(std::string(out->name) + "_l" + std::to_string(i));
						child->emitterDefs = allocator.allocate_array<i7::ParticleEmitterDef>(1);
						auto light = ctx;
						light.system_flags = 0;
						light.element_part = part::spot_light;
						if (!convert_elem(light, &child->emitterDefs[0], false))
						{
							continue;
						}
						child->numEmitters = 1;
						finish_system(child, light.system_flags);
						children->push_back(child);
						ctx.element_part = part::spot_runner;
						ctx.light_child = child->name;
					}
					if (convert_elem(ctx, &out->emitterDefs[converted], i < asset->elemDefCountLooping))
					{
						converted++;
					}
				}
				out->numEmitters = converted;
				finish_system(out, ctx.system_flags);
				return out;
			}

			std::vector<aimed_light>& aimed_lights()
			{
				static std::vector<aimed_light> lights;
				return lights;
			}

			zonetool::iw7::ParticleSystemDef* convert(FxEffectDef* asset, utils::memory::allocator& allocator, const references& refs)
			{
				return convert(asset, allocator, refs, nullptr);
			}

			zonetool::iw7::ParticleSystemDef* convert(FxEffectDef* asset, utils::memory::allocator& allocator)
			{
				return convert(asset, allocator, standalone_references());
			}

			bool dump(FxEffectDef* asset, const references& refs)
			{
				if (!is_readable(asset, sizeof(FxEffectDef)) || !safe_name(asset->name))
				{
					return false;
				}
				utils::memory::allocator allocator;
				std::vector<zonetool::iw7::ParticleSystemDef*> children;
				auto* effect = convert(asset, allocator, refs, &children);
				zonetool::iw7::particle_system::dump(effect);
				for (auto* child : children)
				{
					zonetool::iw7::particle_system::dump(child);
				}

				return effect->numEmitters > 0 || !children.empty();
			}

			void dump(FxEffectDef* asset)
			{
				dump(asset, standalone_references());
				if (!effect_material::requested_materials().empty())
				{
					effect_material::write_all();
					effect_material::clear();
				}
			}
		}
	}
}
