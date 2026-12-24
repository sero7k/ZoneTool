#include <std_include.hpp>
#include "include.hpp"
#include "probe.hpp"
#include "map_common.hpp"
#include "map_effects.hpp"
#include "map_logic.hpp"
#include "parallel.hpp"

#include "assets/effect_material.hpp"
#include "assets/particle_system.hpp"
#include "assets/sprite_light.hpp"
#include "assets/world_lightgrid.hpp"
#include "assets/world_material_bake.hpp"
#include "assets/xanim.hpp"
#include "assets/xmodel.hpp"

#include <DirectXPackedVector.h>
#include <iw7/assets/particle_system.hpp>
#include <t7/xpak.hpp>
#include <utils/string.hpp>

namespace zonetool::t7
{
	namespace converter::iw7::map_effects
	{
		constexpr std::size_t max_fx_path = 63;

		std::string iw7_effect_name(const std::string& bo3_name) // names over 63 characters: start + FNV-1a of the whole BO3 name
		{
			auto name = "vfx/t7/" + bo3_name;
			if (name.size() <= max_fx_path)
			{
				return name;
			}
			auto hash = 2166136261u;
			for (const auto c : bo3_name)
			{
				hash = (hash ^ static_cast<unsigned char>(c)) * 16777619u;
			}
			const auto suffix = utils::string::va("_%08x", hash);
			return name.substr(0, max_fx_path - std::strlen(suffix)) + suffix;
		}

		namespace
		{
			constexpr unsigned char elem_type_model = 7;
			constexpr unsigned char elem_type_omni_light = 8;
			constexpr unsigned char elem_type_spot_light = 10;
			constexpr unsigned char elem_type_runner = 14;

			struct placement
			{
				std::string effect;
				float origin[3] = {};
				float angles[3] = {};
				int delay_ms = 0;
				std::string exploder;
				bool on_at_start = true;
				int delay_on_ms = 0;
			};

			void parse_vec3(const std::string* text, float out[3])
			{
				if (text)
				{
					std::sscanf(text->data(), "%f %f %f", &out[0], &out[1], &out[2]);
				}
			}

			std::map<std::string, std::string> exploder_fields(const std::string& text)
			{
				std::map<std::string, std::string> out;
				std::size_t at = 0;
				while (at < text.size())
				{
					const auto eq = text.find('=', at);
					if (eq == std::string::npos)
					{
						break;
					}
					const auto key = text.substr(at, eq - at);
					if (key == "name")
					{
						out[key] = text.substr(eq + 1);
						break;
					}
					const auto space = text.find(' ', eq + 1);
					out[key] = text.substr(eq + 1, space == std::string::npos ? std::string::npos : space - eq - 1);
					at = space == std::string::npos ? text.size() : space + 1;
				}
				return out;
			}

			std::vector<placement> placements(const std::vector<map_entities::entity>& ents, const bool report)
			{
				std::vector<placement> out;
				auto turned_off = 0u, not_prewarmed = 0u, of_one_mode = 0u;
				for (const auto& e : ents)
				{
					if (!e.is("classname", "fx"))
					{
						continue;
					}
					const auto* fxdef = e.get("fxdef");
					if (!fxdef || fxdef->empty())
					{
						continue;
					}
					if (e.get("script_gameobjectname")) // sub_140208E80
					{
						of_one_mode++;
						continue;
					}
					placement p{};
					p.effect = *fxdef;
					parse_vec3(e.get("origin"), p.origin);
					parse_vec3(e.get("angles"), p.angles);
					if (const auto* delay = e.get("delay"))
					{
						p.delay_ms = std::atoi(delay->data());
					}
					const auto* count = e.get("exploder_count");
					const auto exploders = count ? std::atoi(count->data()) : 0;
					if (exploders > 1 && report)
					{
						ZONETOOL_WARNING("fx %s at (%g, %g, %g): %d exploders; IW7 gives an effect one, the first is kept", fxdef->data(),
							p.origin[0], p.origin[1], p.origin[2], exploders);
					}
					if (exploders > 0)
					{
						if (const auto* first = e.get("exploder_index_0"))
						{
							const auto fields = exploder_fields(*first);
							const auto name = fields.find("name");
							if (name != fields.end() && !name->second.empty())
							{
								p.exploder = name->second;
								const auto off = fields.find("off");
								p.on_at_start = off != fields.end() && off->second == "1";
								if (const auto don = fields.find("don"); don != fields.end())
								{
									p.delay_on_ms = std::atoi(don->second.data());
								}
								if (p.on_at_start)
								{
									turned_off++;
								}
								else if (p.delay_on_ms > 0 && p.delay_ms < 0)
								{
									not_prewarmed++;
								}
								if (const auto snd = fields.find("snd"); snd != fields.end() && !snd->second.empty() && report)
								{
									ZONETOOL_WARNING("fx %s: exploder %s plays sound %s as it turns the effect on; the sound is left out",
										fxdef->data(), p.exploder.data(), snd->second.data());
								}
							}
						}
					}
					out.push_back(std::move(p));
				}
				if (report && of_one_mode)
				{
					ZONETOOL_WARNING("%u effects belong to one game type; IW7's createfx plays an effect in every game type, so they are "
						"left out", of_one_mode);
				}
				if (report && turned_off)
				{
					ZONETOOL_WARNING("%u effects are on from the start and BO3 turns them off when their exploder plays (off=1); IW7's "
						"createfx cannot turn a one-shot off, so they stay on", turned_off);
				}
				if (report && not_prewarmed)
				{
					ZONETOOL_WARNING("%u exploder effects turn on after a delay (don) and BO3 prewarms them by their start offset as "
						"well; IW7 gives an exploder entry one start time, so they start on time without the prewarm", not_prewarmed);
				}
				return out;
			}

			const FxEffectDef* find_effect(const std::string& name)
			{
				return find_asset<const FxEffectDef>(ASSET_TYPE_FX, name.data());
			}

			std::vector<placement> scene_placements(const std::vector<map_entities::entity>& ents)
			{
				constexpr auto seconds_between = 0.5f;
				std::vector<placement> out;
				for (const auto& e : ents)
				{
					for (const auto& spawn : map::auto_run_scene(e))
					{
						placement scene{};
						float scene_axis[3][3];
						parse_vec3(e.get("origin"), scene.origin);
						parse_vec3(e.get("angles"), scene.angles);
						map::angles_to_axis(scene.angles, scene_axis);
						const auto to_world = [&](const DirectX::XMVECTOR v, float (&at)[3])
						{
							for (auto k = 0; k < 3; k++)
							{
								at[k] = 0.0f;
								for (auto i = 0; i < 3; i++)
								{
									at[k] += scene_axis[i][k] * DirectX::XMVectorGetByIndex(v, i);
								}
							}
						};

						for (const auto& effect : map::scene_effects(spawn))
						{
							const auto& bone = spawn.model->baseMat[map::bone_index(spawn.model, effect.tag)];
							const auto seconds = spawn.anim->numframes / spawn.anim->framerate;
							const auto moves = effect.endless && xanim::has_root_motion(spawn.anim);
							auto time = effect.time;
							do
							{
								const auto root = xanim::root_at(spawn.anim, time * spawn.anim->framerate);
								const auto root_quat = DirectX::XMVectorSet(root.quat[0], root.quat[1], root.quat[2], root.quat[3]);
								const auto quat = DirectX::XMQuaternionMultiply(
									DirectX::XMVectorSet(bone.quat[0], bone.quat[1], bone.quat[2], bone.quat[3]), root_quat);
								const auto offset = DirectX::XMVector3Rotate(DirectX::XMVectorSet(bone.trans[0], bone.trans[1], bone.trans[2], 0.0f), root_quat);

								placement p{};
								p.effect = effect.name;
								to_world(DirectX::XMVectorAdd(DirectX::XMVectorSet(root.origin[0], root.origin[1], root.origin[2], 0.0f), offset), p.origin);
								for (auto k = 0; k < 3; k++)
								{
									p.origin[k] += scene.origin[k];
								}
								float forward[3], left[3], up[3];
								to_world(DirectX::XMVector3Rotate(DirectX::XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f), quat), forward);
								to_world(DirectX::XMVector3Rotate(DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f), quat), left);
								to_world(DirectX::XMVector3Rotate(DirectX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), quat), up);
								p.angles[0] = DirectX::XMConvertToDegrees(-std::asin(std::clamp(forward[2], -1.0f, 1.0f)));
								p.angles[1] = DirectX::XMConvertToDegrees(std::atan2(forward[1], forward[0]));
								p.angles[2] = DirectX::XMConvertToDegrees(std::atan2(left[2], up[2]));
								out.push_back(std::move(p));
								time += seconds_between;
							}
							while (moves && time < seconds);
						}
					}
				}
				return out;
			}

			std::vector<std::string> children(const FxEffectDef* effect)
			{
				std::vector<std::string> out;
				const auto count = effect->elemDefCountLooping + effect->elemDefCountOneShot + effect->elemDefCountEmission;
				if (!probe::readable(effect->elemDefs, sizeof(FxElemDef) * count))
				{
					return out;
				}
				const auto add = [&](const char* name)
				{
					if (name && *name)
					{
						out.push_back(name);
					}
				};
				for (auto i = 0; i < count; i++)
				{
					const auto& elem = effect->elemDefs[i];
					if (elem.elemType == elem_type_runner && elem.visualCount)
					{
						for (auto v = 0; v < elem.visualCount; v++)
						{
							const auto& visual = elem.visualCount == 1 ? elem.visuals.instance : elem.visuals.array[v];
							add(visual.effectDef.name);
						}
					}
					add(elem.effectOnDeath.name);
					add(elem.effectOnImpact.name);
					add(elem.effectEmitted.name);
				}
				return out;
			}

			std::vector<const FxEffectDef*> collect(const std::vector<placement>& placed, const bool report)
			{
				std::vector<const FxEffectDef*> out;
				std::unordered_set<std::string> seen;
				std::deque<std::string> todo;
				for (const auto& p : placed)
				{
					todo.push_back(p.effect);
				}
				while (!todo.empty())
				{
					const auto name = todo.front();
					todo.pop_front();
					if (!seen.insert(name).second)
					{
						continue;
					}
					const auto* effect = find_effect(name);
					if (!effect)
					{
						if (report)
						{
							ZONETOOL_WARNING("effect \"%s\" is not loaded; its placements and spawns are left out", name.data());
						}
						continue;
					}
					out.push_back(effect);
					std::ranges::copy(children(effect), std::back_inserter(todo));
				}
				return out;
			}

			class sprite_lighting
			{
			public:
				sprite_lighting(const std::vector<placement>& placed, const GfxWorld* world)
					: light_(world)
				{
					for (const auto& p : placed)
					{
						frame at{};
						std::memcpy(at.origin, p.origin, sizeof(at.origin));
						map::angles_to_axis(p.angles, at.axis);
						for (const auto* effect : collect({ p }, false))
						{
							this->frames_[effect].push_back(at);
						}
					}
				}

				std::array<float, 3> scale(const FxEffectDef* effect, const std::vector<particlesystem::path_point>& path) const
				{
					std::array<float, 3> out{ 1.0f, 1.0f, 1.0f };
					const auto found = this->frames_.find(effect);
					if (found == this->frames_.end() || path.empty())
					{
						return out;
					}
					const auto& frames = found->second;
					const auto casters = particlesystem::shadow_casters(effect);
					std::vector<sprite_light::levels> light(frames.size() * path.size());
					parallel_for(static_cast<std::uint32_t>(light.size()), [&](const std::uint32_t i, std::uint32_t)
					{
						const auto& at = frames[i / path.size()];
						const auto& point = path[i % path.size()];
						if (point.weight > 0.0f)
						{
							std::vector<sprite_light::sprite> smoke;
							for (const auto& caster : casters)
							{
								smoke.push_back(placed(at, caster));
							}
							light[i] = this->light_.at(placed(at, point), smoke);
						}
					});

					double sum[3] = {}, total = 0.0;
					for (auto i = 0u; i < light.size(); i++)
					{
						const auto weight = path[i % path.size()].weight;
						for (auto c = 0; c < 3; c++)
						{
							sum[c] += weight * std::log(std::max(light[i].bo3[c], 1e-6) / std::max(light[i].iw7[c], 1e-6));
						}
						total += weight;
					}
					for (auto c = 0; c < 3 && total > 0.0; c++)
					{
						out[c] = static_cast<float>(std::exp(sum[c] / total));
					}
					return out;
				}

			private:
				struct frame
				{
					float origin[3];
					float axis[3][3];
				};

				static sprite_light::sprite placed(const frame& at, const particlesystem::path_point& point)
				{
					sprite_light::sprite out{ .size = point.size, .alive = point.alive, .opacity = &point.opacity };
					for (auto k = 0; k < 3; k++)
					{
						out.centre[k] = at.origin[k] + point.in_world[k] + at.axis[0][k] * point.in_effect[0] + at.axis[1][k] * point.in_effect[1]
							+ at.axis[2][k] * point.in_effect[2];
					}
					return out;
				}

				sprite_light::evaluator light_;
				std::unordered_map<const FxEffectDef*, std::vector<frame>> frames_;
			};

			std::vector<placement> extract_flipbook_screens(const GfxWorld* world,
				std::unordered_map<std::string, zonetool::iw7::ParticleSystemDef*>& vfx_defs,
				std::set<std::string>& extra_rows,
				utils::memory::allocator& allocator)
			{
				std::vector<placement> out;
				const auto& screens = world_material::bake::flipbook_screens();
				if (!world || !world->dpvs.smodelDrawInsts || screens.empty())
				{
					return out;
				}

				struct screen_quad
				{
					const Material* mat = nullptr;
					const world_material::bake::flipbook_screen* fb = nullptr;
					float local_center[3] = {};
					float local_u[3] = {};
					float local_v[3] = {};
					float local_n[3] = {};
					float half_w = 0.0f;
					float half_h = 0.0f;
					float outward_sign = 1.0f;
				};

				const auto norm3 = [](float v[3]) -> float
				{
					const auto len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
					if (len > 1e-6f)
					{
						v[0] /= len;
						v[1] /= len;
						v[2] /= len;
					}
					return len;
				};
				const auto cross3 = [](const float a[3], const float b[3], float out_v[3])
				{
					out_v[0] = a[1] * b[2] - a[2] * b[1];
					out_v[1] = a[2] * b[0] - a[0] * b[2];
					out_v[2] = a[0] * b[1] - a[1] * b[0];
				};
				const auto dot3 = [](const float a[3], const float b[3]) -> float
				{
					return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
				};
				const auto rot_axis = [](const zonetool::t7::vec3_t axis[3], const float v[3], float out_v[3])
				{
					for (auto c = 0; c < 3; c++)
					{
						out_v[c] = v[0] * axis[0][c] + v[1] * axis[1][c] + v[2] * axis[2][c];
					}
				};

				std::unordered_map<const XModel*, std::vector<screen_quad>> model_quads;
				const auto extract_model = [&](const XModel* model) -> const std::vector<screen_quad>&
				{
					auto it = model_quads.find(model);
					if (it != model_quads.end())
					{
						return it->second;
					}
					auto& quads = model_quads[model];
					const auto lods = xmodel::lod_meshes(model);
					if (lods.empty())
					{
						return quads;
					}
					auto* mesh = lods[0].first;
					const auto& mats = lods[0].second;
					if (!mesh || !mesh->shared || !mesh->shared->dataSize || !mesh->surfs)
					{
						return quads;
					}
					xpak::shared_data streamed;
					const byte* data = nullptr;
					if ((mesh->shared->flags & 0x1) == 0)
					{
						data = mesh->shared->data;
					}
					else
					{
						streamed = xpak::read_shared(mesh->xpakEntry.key, mesh->shared->dataSize);
						data = streamed->empty() ? nullptr : streamed->data();
					}
					if (!data)
					{
						return quads;
					}

					const auto surf_count = std::min<std::size_t>(mesh->numSurfs, mats.size());
					for (std::size_t s = 0; s < surf_count; s++)
					{
						const auto fb_it = screens.find(mats[s]);
						if (fb_it == screens.end())
						{
							continue;
						}
						const auto& surf = mesh->surfs[s];
						if (!surf.vertCount || !surf.triCount)
						{
							continue;
						}
						const auto* verts = reinterpret_cast<const GfxStreamVertex*>(data + surf.shared->vertsOffset + surf.baseVertOffset * sizeof(GfxStreamVertex));
						const auto* positions = reinterpret_cast<const vec3_t*>(data + surf.shared->posOffset + surf.baseVertOffset * sizeof(vec3_t));
						const auto* indices = reinterpret_cast<const GfxStreamFace*>(data + surf.shared->indicesOffset + surf.baseIndexOffset * 2);

						std::vector<std::vector<unsigned int>> adj(surf.vertCount);
						for (auto t = 0u; t < surf.triCount; t++)
						{
							const auto& f = indices[t];
							if (f.Index1 >= surf.vertCount || f.Index2 >= surf.vertCount || f.Index3 >= surf.vertCount)
							{
								continue;
							}
							adj[f.Index1].push_back(t);
							adj[f.Index2].push_back(t);
							adj[f.Index3].push_back(t);
						}

						std::vector<bool> visited(surf.triCount, false);
						for (auto t0 = 0u; t0 < surf.triCount; t0++)
						{
							if (visited[t0])
							{
								continue;
							}
							std::vector<unsigned int> comp_tris;
							std::vector<unsigned int> queue_tris = { t0 };
							visited[t0] = true;
							while (!queue_tris.empty())
							{
								const auto cur = queue_tris.back();
								queue_tris.pop_back();
								comp_tris.push_back(cur);
								const auto& f = indices[cur];
								for (const auto v : { f.Index1, f.Index2, f.Index3 })
								{
									if (v >= surf.vertCount) continue;
									for (const auto nb : adj[v])
									{
										if (!visited[nb])
										{
											visited[nb] = true;
											queue_tris.push_back(nb);
										}
									}
								}
							}

							float best_area = 0.0f;
							unsigned int best_tri = comp_tris[0];
							float face_n[3] = {};
							for (const auto ti : comp_tris)
							{
								const auto& f = indices[ti];
								const float e1[3] = { positions[f.Index2][0] - positions[f.Index1][0], positions[f.Index2][1] - positions[f.Index1][1], positions[f.Index2][2] - positions[f.Index1][2] };
								const float e2[3] = { positions[f.Index3][0] - positions[f.Index1][0], positions[f.Index3][1] - positions[f.Index1][1], positions[f.Index3][2] - positions[f.Index1][2] };
								float cn[3] = {};
								cross3(e1, e2, cn);
								const auto area = std::sqrt(dot3(cn, cn));
								face_n[0] += cn[0];
								face_n[1] += cn[1];
								face_n[2] += cn[2];
								if (area > best_area)
								{
									best_area = area;
									best_tri = ti;
								}
							}
							if (best_area < 1.0f || norm3(face_n) < 1e-4f)
							{
								continue;
							}

							bool planar = true;
							for (const auto ti : comp_tris)
							{
								const auto& f = indices[ti];
								const float e1[3] = { positions[f.Index2][0] - positions[f.Index1][0], positions[f.Index2][1] - positions[f.Index1][1], positions[f.Index2][2] - positions[f.Index1][2] };
								const float e2[3] = { positions[f.Index3][0] - positions[f.Index1][0], positions[f.Index3][1] - positions[f.Index1][1], positions[f.Index3][2] - positions[f.Index1][2] };
								float cn[3] = {};
								cross3(e1, e2, cn);
								if (norm3(cn) > 1e-4f && dot3(cn, face_n) < 0.85f)
								{
									planar = false;
									break;
								}
							}
							if (!planar)
							{
								continue;
							}

							const auto& bt = indices[best_tri];
							const float p0[3] = { positions[bt.Index1][0], positions[bt.Index1][1], positions[bt.Index1][2] };
							const float p1[3] = { positions[bt.Index2][0], positions[bt.Index2][1], positions[bt.Index2][2] };
							const float p2[3] = { positions[bt.Index3][0], positions[bt.Index3][1], positions[bt.Index3][2] };
							const float u0 = DirectX::PackedVector::XMConvertHalfToFloat(verts[bt.Index1].UVUPosition);
							const float v0 = DirectX::PackedVector::XMConvertHalfToFloat(verts[bt.Index1].UVVPosition);
							const float u1 = DirectX::PackedVector::XMConvertHalfToFloat(verts[bt.Index2].UVUPosition);
							const float v1 = DirectX::PackedVector::XMConvertHalfToFloat(verts[bt.Index2].UVVPosition);
							const float u2 = DirectX::PackedVector::XMConvertHalfToFloat(verts[bt.Index3].UVUPosition);
							const float v2 = DirectX::PackedVector::XMConvertHalfToFloat(verts[bt.Index3].UVVPosition);
							const float du1 = u1 - u0, dv1 = v1 - v0;
							const float du2 = u2 - u0, dv2 = v2 - v0;
							const float det = du1 * dv2 - du2 * dv1;
							if (std::fabs(det) < 1e-8f)
							{
								continue;
							}
							const float inv_det = 1.0f / det;
							float u_ax[3] = {}, v_up[3] = {};
							for (auto c = 0; c < 3; c++)
							{
								const float e1 = p1[c] - p0[c];
								const float e2 = p2[c] - p0[c];
								u_ax[c] = (e1 * dv2 - e2 * dv1) * inv_det;
								v_up[c] = -((e2 * du1 - e1 * du2) * inv_det);
							}
							if (norm3(u_ax) < 1e-4f || norm3(v_up) < 1e-4f)
							{
								continue;
							}
							const auto un_dot = dot3(u_ax, face_n);
							for (auto c = 0; c < 3; c++)
							{
								u_ax[c] -= face_n[c] * un_dot;
							}
							if (norm3(u_ax) < 1e-4f)
							{
								continue;
							}
							const auto vn_dot = dot3(v_up, face_n);
							const auto uv_dot = dot3(v_up, u_ax);
							for (auto c = 0; c < 3; c++)
							{
								v_up[c] -= face_n[c] * vn_dot + u_ax[c] * uv_dot;
							}
							if (norm3(v_up) < 1e-4f)
							{
								continue;
							}
							float n_ax[3] = {};
							cross3(v_up, u_ax, n_ax);
							if (norm3(n_ax) < 1e-4f)
							{
								continue;
							}
							if (dot3(n_ax, face_n) < 0.0f)
							{
								n_ax[0] = -n_ax[0];
								n_ax[1] = -n_ax[1];
								n_ax[2] = -n_ax[2];
							}
							const auto vn_packed = static_cast<std::uint32_t>(verts[bt.Index1].VertexNormal);
							float vert_n[3] = {
								(static_cast<float>(vn_packed & 0x3FFu) - 512.0f) / 511.0f,
								(static_cast<float>((vn_packed >> 10) & 0x3FFu) - 512.0f) / 511.0f,
								(static_cast<float>((vn_packed >> 20) & 0x3FFu) - 512.0f) / 511.0f,
							};
							const auto outward_sign = (norm3(vert_n) > 1e-4f && dot3(n_ax, vert_n) < 0.0f) ? -1.0f : 1.0f;

							float u_min = FLT_MAX, u_max = -FLT_MAX, v_min = FLT_MAX, v_max = -FLT_MAX;
							float n_min = FLT_MAX, n_max = -FLT_MAX;
							std::unordered_set<unsigned short> comp_verts;
							for (const auto ti : comp_tris)
							{
								comp_verts.insert(indices[ti].Index1);
								comp_verts.insert(indices[ti].Index2);
								comp_verts.insert(indices[ti].Index3);
							}
							for (const auto vi : comp_verts)
							{
								const float p[3] = { positions[vi][0], positions[vi][1], positions[vi][2] };
								u_min = std::min(u_min, dot3(p, u_ax));
								u_max = std::max(u_max, dot3(p, u_ax));
								v_min = std::min(v_min, dot3(p, v_up));
								v_max = std::max(v_max, dot3(p, v_up));
								const auto np = dot3(p, n_ax);
								n_min = std::min(n_min, np);
								n_max = std::max(n_max, np);
							}
							const auto u_mid = 0.5f * (u_min + u_max);
							const auto v_mid = 0.5f * (v_min + v_max);
							const auto n_front = outward_sign > 0.0f ? n_max : n_min;

							screen_quad q{};
							q.mat = mats[s];
							q.fb = &fb_it->second;
							q.half_w = 0.5f * (u_max - u_min);
							q.half_h = 0.5f * (v_max - v_min);
							q.outward_sign = outward_sign;
							for (auto c = 0; c < 3; c++)
							{
								q.local_center[c] = u_ax[c] * u_mid + v_up[c] * v_mid + n_ax[c] * n_front;
								q.local_u[c] = u_ax[c];
								q.local_v[c] = v_up[c];
								q.local_n[c] = n_ax[c];
							}
							if (q.half_w > 0.5f && q.half_h > 0.5f)
							{
								quads.push_back(q);
							}
						}
					}
					return quads;
				};

				const auto build_curve = [&](const float val) -> zonetool::iw7::ParticleCurveDef
				{
					zonetool::iw7::ParticleCurveDef c{};
					c.scale = std::max(std::fabs(val), 1.0f);
					c.numControlPoints = 2;
					c.controlPoints = allocator.allocate_array<zonetool::iw7::ParticleCurveControlPointDef>(2);
					c.controlPoints[0] = { 0.0f, val / c.scale, 0.0f };
					c.controlPoints[1] = { 1.0f, val / c.scale, 1.0f };
					return c;
				};

				std::unordered_set<const Material*> placed_flipbooks;
				for (auto i = 0u; i < world->dpvs.smodelCount; i++)
				{
					const auto& inst = world->dpvs.smodelDrawInsts[i];
					if (!inst.model)
					{
						continue;
					}
					const auto& quads = extract_model(inst.model);
					for (const auto& q : quads)
					{
						placed_flipbooks.insert(q.mat);
						float wc[3] = {}, wu[3] = {}, wv[3] = {}, wn[3] = {};
						rot_axis(inst.placement.axis, q.local_center, wc);
						rot_axis(inst.placement.axis, q.local_u, wu);
						rot_axis(inst.placement.axis, q.local_v, wv);
						rot_axis(inst.placement.axis, q.local_n, wn);
						norm3(wu);
						norm3(wv);
						norm3(wn);

						const auto hw = q.half_w * inst.placement.scale;
						const auto hh = q.half_h * inst.placement.scale;
						const std::string key = utils::string::va("%s_%.1f_%.1f", q.fb->vfx_material.data(), hw, hh);
						auto hash = 2166136261u;
						for (const char* p = key.data(); *p; p++)
						{
							hash = (hash ^ static_cast<unsigned char>(*p)) * 16777619u;
						}
						const std::string short_name = utils::string::va("flip_%08x", hash);
						const auto bo3_key = "flip/" + short_name;

						if (!vfx_defs.contains(bo3_key))
						{
							auto* sys = allocator.allocate<zonetool::iw7::ParticleSystemDef>();
							sys->name = allocator.duplicate_string(iw7_effect_name(bo3_key));
							sys->flags = zonetool::iw7::PARTICLE_SYSTEM_DEF_FLAG_HAS_SPRITES | zonetool::iw7::PARTICLE_SYSTEM_DEF_FLAG_KILL_STOPPED_INFINITE_EFFECTS;
							sys->version = 15;
							sys->occlusionOverrideEmitterIndex = -1;
							sys->phaseOptions = zonetool::iw7::PARTICLE_PHASE_OPTION_PHASE_NEVER;
							sys->drawFrustumCullRadius = -1.0f;
							sys->updateFrustumCullRadius = -1.0f;
							sys->sunDistance = 100000.0f;
							sys->editorRotation.v[3] = 1.0f;
							sys->numEmitters = 1;
							sys->emitterDefs = allocator.allocate<zonetool::iw7::ParticleEmitterDef>();
							auto& em = sys->emitterDefs[0];
							em.flags = zonetool::iw7::PARTICLE_EMITTER_DEF_FLAG_USE_BURST_MODE;
							em.particleSpawnRate = { 1.0f, 1.0f };
							em.particleBurstCount = { 1, 1 };
							em.particleCountMax = 1;
							em.particleLife = { 3600.0f, 3600.0f };
							em.unk2 = 100.0f;
							em.numStates = 1;
							em.stateDefs = allocator.allocate<zonetool::iw7::ParticleStateDef>();
							auto& st = em.stateDefs[0];
							st.elementType = zonetool::iw7::PARTICLE_ELEMENT_TYPE_ORIENTED_SPRITE;
							st.flags = zonetool::iw7::PARTICLE_STATE_DEF_FLAG_IS_SPRITE | 0x400 | 0x1000000;
							st.moduleGroupDefs = allocator.allocate_array<zonetool::iw7::ParticleModuleGroupDef>(zonetool::iw7::PARTICLE_MODULE_GROUP_COUNT);

							auto* init_mods = allocator.allocate_array<zonetool::iw7::ParticleModuleDef>(6);
							auto m_idx = 0u;
							auto add_init = [&](const zonetool::iw7::ParticleModuleType type) -> zonetool::iw7::ParticleModuleDef&
							{
								auto& m = init_mods[m_idx++];
								m = {};
								m.moduleType = type;
								m.moduleData.moduleBase.type = type;
								m.moduleData.moduleBase.m_flags = 0;
								return m;
							};
							{
								auto& m = add_init(zonetool::iw7::PARTICLE_MODULE_INIT_SPAWN);
								auto& c = m.moduleData.initSpawn.m_curves[0];
								c.scale = 1.0f;
								c.numControlPoints = 3;
								c.controlPoints = allocator.allocate_array<zonetool::iw7::ParticleCurveControlPointDef>(3);
								c.controlPoints[0] = { 0.0f, 1.0f, 0.0f };
								c.controlPoints[1] = { 0.75f, 1.0f, 1.0f / 0.75f };
								c.controlPoints[2] = { 1.0f, 0.0f, 1.0f / 0.25f };
							}
							{
								auto& m = add_init(zonetool::iw7::PARTICLE_MODULE_INIT_MATERIAL);
								auto* mat = allocator.allocate<zonetool::iw7::Material>();
								mat->name = allocator.duplicate_string(q.fb->vfx_material);
								m.moduleData.initMaterial.m_linkedAssetList.numAssets = 1;
								m.moduleData.initMaterial.m_linkedAssetList.assetList = allocator.allocate<zonetool::iw7::ParticleLinkedAssetDef>();
								m.moduleData.initMaterial.m_linkedAssetList.assetList[0].material = mat;
							}
							{
								auto& m = add_init(zonetool::iw7::PARTICLE_MODULE_INIT_ATTRIBUTES);
								m.moduleData.initAttributes.m_sizeMin = { hw, hh, 1.0f };
								m.moduleData.initAttributes.m_sizeMax = { hw, hh, 1.0f };
								m.moduleData.initAttributes.m_colorMin = { 1.0f, 1.0f, 1.0f, 1.0f };
								m.moduleData.initAttributes.m_colorMax = { 1.0f, 1.0f, 1.0f, 1.0f };
							}
							{
								auto& m = add_init(zonetool::iw7::PARTICLE_MODULE_INIT_ORIENTED_SPRITE);
								m.moduleData.initOrientedSprite.m_orientationQuat = { -0.5f, 0.5f, -0.5f, 0.5f };
							}
							{
								auto& m = add_init(zonetool::iw7::PARTICLE_MODULE_INIT_ATLAS);
								m.moduleData.initAtlas.m_playRate = std::max(1, static_cast<int>(std::lround(q.fb->fps)));
								m.moduleData.initAtlas.m_startFrame = 0;
								m.moduleData.initAtlas.m_loopCount = -1;
							}
							{
								auto& m = add_init(zonetool::iw7::PARTICLE_MODULE_INIT_RELATIVE_VELOCITY);
								m.moduleData.initRelativeVelocity.m_velocityType = zonetool::iw7::PARTICLE_RELATIVE_VELOCITY_TYPE_LOCAL;
							}
							st.moduleGroupDefs[zonetool::iw7::PARTICLE_MODULE_GROUP_INIT].numModules = m_idx;
							st.moduleGroupDefs[zonetool::iw7::PARTICLE_MODULE_GROUP_INIT].moduleDefs = init_mods;

							auto* upd_mods = allocator.allocate_array<zonetool::iw7::ParticleModuleDef>(2);
							upd_mods[0] = {};
							upd_mods[0].moduleType = zonetool::iw7::PARTICLE_MODULE_EMISSIVE_GRAPH;
							upd_mods[0].moduleData.moduleBase.type = zonetool::iw7::PARTICLE_MODULE_EMISSIVE_GRAPH;
							upd_mods[0].moduleData.moduleBase.m_flags = 0;
							upd_mods[0].moduleData.emissiveGraph.firstCurve = false;
							upd_mods[0].moduleData.emissiveGraph.m_curves[0] = build_curve(1.0f);
							upd_mods[0].moduleData.emissiveGraph.m_curves[1] = build_curve(1.0f);
							upd_mods[1] = {};
							upd_mods[1].moduleType = zonetool::iw7::PARTICLE_MODULE_SIZE_GRAPH;
							upd_mods[1].moduleData.moduleBase.type = zonetool::iw7::PARTICLE_MODULE_SIZE_GRAPH;
							upd_mods[1].moduleData.moduleBase.m_flags = 0;
							upd_mods[1].moduleData.sizeGraph.firstCurve = false;
							upd_mods[1].moduleData.sizeGraph.m_curves[0] = build_curve(hw);
							upd_mods[1].moduleData.sizeGraph.m_curves[3] = build_curve(hw);
							upd_mods[1].moduleData.sizeGraph.m_curves[1] = build_curve(hh);
							upd_mods[1].moduleData.sizeGraph.m_curves[4] = build_curve(hh);
							upd_mods[1].moduleData.sizeGraph.m_curves[2] = build_curve(0.0f);
							upd_mods[1].moduleData.sizeGraph.m_curves[5] = build_curve(0.0f);
							st.moduleGroupDefs[zonetool::iw7::PARTICLE_MODULE_GROUP_UPDATE].numModules = 2;
							st.moduleGroupDefs[zonetool::iw7::PARTICLE_MODULE_GROUP_UPDATE].moduleDefs = upd_mods;

							vfx_defs.emplace(bo3_key, sys);
							extra_rows.insert("material," + q.fb->vfx_material);
							extra_rows.insert("image," + q.fb->sheet_image);
						}

						placement p{};
						p.effect = bo3_key;
						for (auto c = 0; c < 3; c++)
						{
							p.origin[c] = inst.placement.origin[c] + wc[c] * inst.placement.scale + wn[c] * (0.35f * q.outward_sign);
						}
						float left[3] = { -wu[0], -wu[1], -wu[2] };
						for (const auto& other : quads)
						{
							if (other.mat != q.mat || dot3(q.local_n, other.local_n) > -0.999f)
							{
								continue;
							}
							float delta[3];
							for (auto c = 0; c < 3; c++)
							{
								delta[c] = other.local_center[c] - q.local_center[c];
							}
							if (dot3(delta, q.local_n) > 0.0f && std::fabs(dot3(delta, q.local_u)) < q.half_w
								&& std::fabs(dot3(delta, q.local_v)) < q.half_h)
							{
								for (auto& component : wn)
								{
									component = -component;
								}
								cross3(wv, wn, left);
								break;
							}
						}
						constexpr float rad_to_deg = 180.0f / 3.14159265358979f;
						const auto xy = std::sqrt(wn[0] * wn[0] + wn[1] * wn[1]);
						if (xy > 1e-5f)
						{
							p.angles[0] = std::atan2(-wn[2], xy) * rad_to_deg;
							p.angles[1] = std::atan2(wn[1], wn[0]) * rad_to_deg;
							p.angles[2] = std::atan2((wn[0] * wn[0] + wn[1] * wn[1]) * left[2] - wn[2] * (left[0] * wn[0] + left[1] * wn[1]),
								(wn[0] * left[1] - wn[1] * left[0])) * rad_to_deg;
						}
						else
						{
							p.angles[0] = wn[2] > 0.0f ? -90.0f : 90.0f;
							p.angles[1] = std::atan2(-left[0], left[1]) * rad_to_deg;
							p.angles[2] = 0.0f;
						}
						p.delay_ms = 0;
						out.push_back(std::move(p));
					}
				}
				for (const auto& [mat, fb] : screens)
				{
					if (placed_flipbooks.contains(mat) || fb.emissive <= 0.0f)
					{
						continue;
					}
					auto clean = fb.material_name;
					std::replace(clean.begin(), clean.end(), '*', '_');
					const auto json_path = std::filesystem::path(filesystem::get_dump_path()) / "materials" / (clean + ".json");
					std::ifstream in_file(json_path, std::ios::binary);
					if (!in_file)
					{
						continue;
					}
					try
					{
						auto doc = ordered_json::parse(in_file);
						in_file.close();
						bool updated = false;
						if (doc.contains("constantTable") && doc["constantTable"].is_array())
						{
							for (auto& entry : doc["constantTable"])
							{
								if (entry.value("nameHash", 0u) == 3944623239u && entry.contains("literal") && entry["literal"].is_array() && !entry["literal"].empty())
								{
									if (!entry["literal"][0].is_number()
										|| std::fabs(entry["literal"][0].get<double>() - static_cast<double>(fb.emissive)) > 1e-6)
									{
										entry["literal"][0] = fb.emissive;
										updated = true;
									}
								}
							}
						}
						if (updated)
						{
							std::ofstream out_file(json_path, std::ios::binary | std::ios::trunc);
							out_file << doc.dump(4);
							out_file.close();
							world_material::bake::refresh_material_cache(fb.material_name);
							ZONETOOL_INFO("flipbook %s: no planar quad placed, restored static emissive %.4f", fb.material_name.data(), fb.emissive);
						}
					}
					catch (...)
					{
					}
				}
				return out;
			}

			std::string number(const float v)
			{
				return utils::string::va("%g", v);
			}

			void write_text(const std::string& path, const std::string& text)
			{
				filesystem::file file(path);
				file.open("wb");
				if (!file.get_fp())
				{
					ZONETOOL_FATAL("could not write %s", path.data());
				}
				file.write(text.data(), text.size(), 1);
				file.close();
			}
		}

		std::string loadfx_path(const std::string& bo3_name)
		{
			auto path = iw7_effect_name(bo3_name) + ".vfx";
			if (path.size() > max_fx_path)
			{
				path = iw7_effect_name(bo3_name);
			}
			if (path.size() > max_fx_path)
			{
				ZONETOOL_ERROR("effect path %s is longer than the %zu characters IW7's client reads", path.data(), max_fx_path);
			}
			return path;
		}

		std::vector<const XModel*> models(const std::vector<map_entities::entity>& ents)
		{
			std::vector<const XModel*> out;
			std::unordered_set<const XModel*> seen;
			auto placed = placements(ents, false);
			std::ranges::move(scene_placements(ents), std::back_inserter(placed));
			for (const auto& name : map_logic::effects(ents))
			{
				placed.push_back({ .effect = name });
			}
			for (const auto* effect : collect(placed, false))
			{
				const auto count = effect->elemDefCountLooping + effect->elemDefCountOneShot + effect->elemDefCountEmission;
				if (!probe::readable(effect->elemDefs, sizeof(FxElemDef) * count))
				{
					continue;
				}
				for (auto i = 0; i < count; i++)
				{
					const auto& elem = effect->elemDefs[i];
					if (elem.elemType != elem_type_model)
					{
						continue;
					}
					for (auto v = 0; v < elem.visualCount; v++)
					{
						const auto* model = elem.visualCount == 1 ? elem.visuals.instance.model : elem.visuals.array[v].model;
						const auto* name = model && probe::readable(model, sizeof(void*)) ? probe::terminated(model->name) : nullptr;
						const auto* full = find_asset<XModel>(ASSET_TYPE_XMODEL, name);
						if (!full)
						{
							ZONETOOL_WARNING("effect \"%s\": model \"%s\" is not loaded", effect->name, name ? name : "?");
							continue;
						}
						if (seen.insert(full).second)
						{
							out.push_back(full);
						}
					}
				}
			}
			return out;
		}

		std::vector<std::string> convert(const std::vector<map_entities::entity>& ents, const std::string& map, const GfxWorld* world)
		{
			auto placed = placements(ents, true);
			auto seeds = placed;
			auto lit = placed;
			const auto& grid = world_lightgrid::probes_built();
			for (const auto& p : scene_placements(ents))
			{
				seeds.push_back(p);
				if (grid && std::ranges::all_of(std::views::iota(0, 3), [&](const int k) { return p.origin[k] >= grid->lo[k] && p.origin[k] <= grid->hi[k]; }))
				{
					lit.push_back(p);
				}
			}
			if (lit.size() != placed.size())
			{
				ZONETOOL_INFO("map effects: scene effects lit at %zu places of their path", lit.size() - placed.size());
			}
			if (const auto* names = option("script_effects"))
			{
				for (const auto& name : utils::string::split(names, ','))
				{
					if (find_effect(name.data()))
					{
						seeds.push_back({ .effect = name });
					}
					else
					{
						ZONETOOL_WARNING("script effect \"%s\" is not loaded", name.data());
					}
				}
			}
			for (const auto& name : map_logic::effects(ents))
			{
				seeds.push_back({ .effect = name });
			}
			const auto effects = collect(seeds, true);

			particlesystem::references refs{};
			refs.effect = iw7_effect_name;
			refs.material = effect_material::request;
			std::optional<sprite_lighting> lighting;
			if (world)
			{
				lighting.emplace(lit, world);
				refs.light_scale = std::bind_front(&sprite_lighting::scale, &*lighting);
			}
			std::set<std::string> undrawn;
			for (const auto* effect : effects)
			{
				try
				{
					if (!particlesystem::dump(const_cast<FxEffectDef*>(effect), refs))
					{
						undrawn.insert(effect->name);
					}
				}
				catch (const std::exception& e)
				{
					ZONETOOL_ERROR("effect \"%s\": not converted: %s", effect->name, e.what());
				}
			}
			effect_material::write_all();

			utils::memory::allocator flip_allocator;
			std::unordered_map<std::string, zonetool::iw7::ParticleSystemDef*> flip_defs;
			std::set<std::string> flip_rows;
			const auto flip_placed = extract_flipbook_screens(world, flip_defs, flip_rows, flip_allocator);
			for (const auto& [name, sys] : flip_defs)
			{
				zonetool::iw7::particle_system::dump(sys);
			}
			placed.insert(placed.end(), flip_placed.begin(), flip_placed.end());
			if (!flip_placed.empty())
			{
				ZONETOOL_INFO("map effects: %zu native flipbook screen overlays (%zu unique VFX) placed",
					flip_placed.size(), flip_defs.size());
			}

			auto scripted = map_logic::effects(ents);
			for (const auto& p : scene_placements(ents))
			{
				scripted.insert(p.effect);
			}

			std::map<std::string, std::string> ids;
			std::map<std::string, unsigned int> base_count;
			for (const auto& p : seeds)
			{
				if (undrawn.contains(p.effect) && !scripted.contains(p.effect)) // H1 draws its default effect in place of an empty one
				{
					continue;
				}

				if (find_effect(p.effect) && !ids.contains(p.effect))
				{
					ids[p.effect] = "";
					base_count[p.effect.substr(p.effect.find_last_of('/') + 1)]++;
				}
			}
			for (const auto& [name, _] : flip_defs)
			{
				if (!ids.contains(name))
				{
					ids[name] = "";
					base_count[name.substr(name.find_last_of('/') + 1)]++;
				}
			}
			for (auto& [name, id] : ids)
			{
				auto base = name.substr(name.find_last_of('/') + 1);
				if (base_count[base] > 1)
				{
					base = name;
					std::replace(base.begin(), base.end(), '/', '_');
				}
				id = base;
			}

			std::map<std::string, unsigned int> exploder_ids;
			for (const auto& p : placed)
			{
				if (!p.exploder.empty() && !p.on_at_start && ids.contains(p.effect))
				{
					exploder_ids.emplace(p.exploder, 0);
				}
			}
			auto next_id = 1u;
			for (auto& [name, id] : exploder_ids)
			{
				id = next_id++;
			}
			if (next_id > 256)
			{
				ZONETOOL_ERROR("%u exploders; IW7 numbers them 0-255", next_id - 1);
			}

			std::vector<std::string> rows;
			for (const auto& r : flip_rows)
			{
				rows.push_back(r);
			}
			const auto lights = std::ranges::any_of(effects, [](const FxEffectDef* effect)
			{
				const auto count = effect->elemDefCountLooping + effect->elemDefCountOneShot + effect->elemDefCountEmission;
				return probe::readable(effect->elemDefs, sizeof(FxElemDef) * count) &&
					std::any_of(effect->elemDefs, effect->elemDefs + count, [](const FxElemDef& elem)
					{
						return elem.elemType == elem_type_omni_light || elem.elemType == elem_type_spot_light;
					});
			});
			if (lights)
			{
				rows.push_back("lightdef,"s + particlesystem::light_def);
			}

			std::string table = "\r\nmain()\r\n{\r\n";
			for (const auto& [name, id] : ids)
			{
				const auto path = loadfx_path(name);
				table += utils::string::va("\tlevel._effect[ \"%s\" ] = LoadFX( \"%s\" );\r\n", id.data(), path.data());
				rows.push_back("vfx," + iw7_effect_name(name));
			}

			table += "\tlevel.t7_fx_aimed = [];\r\n";
			for (const auto& [name, id] : ids)
			{
				const auto parent = iw7_effect_name(name);
				std::vector<const particlesystem::aimed_light*> aimed;
				for (const auto& a : particlesystem::aimed_lights())
				{
					if (a.effect == parent)
					{
						aimed.push_back(&a);
					}
				}
				if (aimed.empty())
				{
					continue;
				}
				if (std::ranges::any_of(placed, [&](const placement& p) { return p.effect == name; }))
				{
					ZONETOOL_WARNING("effect \"%s\": the map places it, but its %zu aimed spot lights only play where a script plays it", name.data(), aimed.size());
				}
				table += "\tlights = [];\r\n";
				const auto fixed = [](const float v)
				{
					std::string text = utils::string::va("%.5f", std::abs(v) < 0.000005f ? 0.0f : v);
					text.erase(text.find_last_not_of('0') + 1);
					if (text.back() == '.')
					{
						text.pop_back();
					}
					return text;
				};
				for (const auto* a : aimed)
				{
					const auto light_id = id + a->light.substr(parent.size());
					auto path = a->light + ".vfx";
					if (path.size() > max_fx_path)
					{
						path = a->light;
					}
					if (path.size() > max_fx_path)
					{
						ZONETOOL_ERROR("effect path %s is longer than the %zu characters IW7's client reads", path.data(), max_fx_path);
					}
					table += utils::string::va("\tlevel._effect[ \"%s\" ] = LoadFX( \"%s\" );\r\n", light_id.data(), path.data());
					table += utils::string::va("\tlights[ lights.size ] = [ \"%s\", ( %s, %s, %s ), ( %s, %s, %s ), ( %s, %s, %s ) ];\r\n",
						light_id.data(), fixed(a->origin[0]).data(), fixed(a->origin[1]).data(), fixed(a->origin[2]).data(),
						fixed(a->forward[0]).data(), fixed(a->forward[1]).data(), fixed(a->forward[2]).data(),
						fixed(a->up[0]).data(), fixed(a->up[1]).data(), fixed(a->up[2]).data());
					rows.push_back("vfx," + a->light);
				}
				table += utils::string::va("\tlevel.t7_fx_aimed[ \"%s\" ] = lights;\r\n", id.data());
			}
			table += "}\r\n";

			std::string gen = "//_createfx generated. Do not touch!!\r\n#include scripts\\common\\utility;\r\n#include scripts\\common\\createfx;\r\n\r\nmain()\r\n{\r\n";
			auto count = 0u, exploding = 0u;
			std::string entries;
			for (const auto& p : placed)
			{
				const auto id = ids.find(p.effect);
				if (id == ids.end())
				{
					continue;
				}
				const auto exploder = !p.exploder.empty() && !p.on_at_start;
				entries += utils::string::va("\tent = %s( \"%s\" );\r\n", exploder ? "createExploder" : "createOneshotEffect", id->second.data());
				entries += "\tent set_origin_and_angles( (" + number(p.origin[0]) + ", " + number(p.origin[1]) + ", " + number(p.origin[2]) +
					"), (" + number(p.angles[0]) + ", " + number(p.angles[1]) + ", " + number(p.angles[2]) + ") );\r\n";
				entries += utils::string::va("\tent.v[ \"fxid\" ] = \"%s\";\r\n", id->second.data());
				const auto delay_ms = exploder && p.delay_on_ms > 0 ? p.delay_on_ms : p.delay_ms;
				entries += "\tent.v[ \"delay\" ] = " + number(static_cast<float>(delay_ms) / 1000.0f) + ";\r\n";
				if (exploder)
				{
					entries += utils::string::va("\tent.v[ \"exploder\" ] = \"%u\";\r\n", exploder_ids[p.exploder]);
					exploding++;
				}
				entries += "\r\n";
				count++;
			}
			gen += utils::string::va("\t// CreateFX fx entities placed: %u\r\n", count) + entries + "}\r\n";
			if (ids.size() > 256) // client createfx tables keep the first 256 (0x140766760, 0x1407673F0)
			{
				ZONETOOL_ERROR("%zu placed effects; IW7's client reads the first 256 LoadFX entries only", ids.size());
			}
			if (exploding > 256)
			{
				ZONETOOL_ERROR("%u exploder entries; IW7's client keeps the first 256 only", exploding);
			}

			const std::string mode = map.starts_with("cp_") ? "cp" : "mp";
			const auto folder = "scripts\\" + mode + "\\maps\\" + map + "\\";
			write_text(folder + map + "_fx.gsc", table);
			write_text(folder + "gen\\" + map + "_fx.gsc", gen);
			rows.push_back("rawfile,scripts/" + mode + "/maps/" + map + "/" + map + "_fx.gsc");
			rows.push_back("rawfile,scripts/" + mode + "/maps/" + map + "/gen/" + map + "_fx.gsc");

			std::string exploder_list;
			for (const auto& [name, id] : exploder_ids)
			{
				exploder_list += utils::string::va(" %u=%s", id, name.data());
			}
			ZONETOOL_INFO("map effects: %zu effects converted (%zu placed), %u placements of which %u in exploders:%s", effects.size(),
				ids.size(), count, exploding, exploder_list.data());
			effect_material::clear();
			return rows;
		}
	}
}
