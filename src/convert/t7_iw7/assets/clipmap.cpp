#include <std_include.hpp>
#include "../include.hpp"
#include "clipmap.hpp"
#include "exposure_zones.hpp"
#include "sound_rooms.hpp"
#include "xmodel_collision.hpp"
#include "xanim.hpp"
#include "xmodel.hpp"
#include "static_model_clusters.hpp"

#include "../convex.hpp"
#include "../map_common.hpp"
#include "../map_logic.hpp"
#include "../surface_parms.hpp"
#include "../zombies_ents.hpp"

#include <iw7/assets/clipmap.hpp>
#include <iw7/assets/mapents.hpp>
#include <iw7/assets/physics_asset.hpp>
#include <iw7/common/havok_builder.hpp>
#include <iw7/common/map_ents_builder.hpp>
#include <xsk/gsc/engine/iw7.hpp>

#include <utils/string.hpp>

#include <array>
#include <unordered_map>

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace clipmap
		{
			namespace
			{
				namespace builder = zonetool::iw7::havok::builder;

				xsk::gsc::iw7::context& iw7_script_context()
				{
					static auto context = []
					{
						auto result = std::make_unique<xsk::gsc::iw7::context>(xsk::gsc::instance::server);
						result->init(xsk::gsc::build::prod, {});
						return result;
					}();
					return *context;
				}

				using vec3 = std::array<float, 3>;

				constexpr auto havok_scale = 1.0f / 32.0f;

				using surface_parms::user_data_brush;
				using surface_parms::bo3_caulk;
				using surface_parms::bo3_nodraw;
				using surface_parms::surface_flags;
				using surface_parms::contents;
				using surface_parms::material_crc;

				constexpr auto trigger_physics_asset = "triggermodeldummydefault";
				constexpr auto brushmodel_physics_asset = "scriptbrushmodeldummydefault";

				constexpr std::uint32_t iw7_trigger_contents = 0x28000001;
				constexpr std::uint32_t iw7_use_trigger_contents = 0x28004000;
				constexpr std::uint32_t bo3_trigger_contents = 0x20000001;
				constexpr std::uint32_t ents_trigger_contents = 0xC7FFBFFF;
				constexpr std::uint64_t ents_trigger_user_data = user_data_brush | 0x40080;

				zonetool::iw7::XModel* model_reference(const XModel* model, utils::memory::allocator& allocator)
				{
					auto* reference = allocator.allocate<zonetool::iw7::XModel>();
					reference->name = allocator.duplicate_string(xmodel::iw7_name(model->name));
					return reference;
				}

				map_entities::entity jointed_prop(const DynEntityDef& def)
				{
					const auto& o = def.pose.origin;
					const auto& q = def.pose.quat;
					const float axis[3][3] =
					{
						{ 1.0f - 2.0f * (q[1] * q[1] + q[2] * q[2]), 2.0f * (q[0] * q[1] + q[2] * q[3]), 2.0f * (q[0] * q[2] - q[1] * q[3]) },
						{ 2.0f * (q[0] * q[1] - q[2] * q[3]), 1.0f - 2.0f * (q[0] * q[0] + q[2] * q[2]), 2.0f * (q[1] * q[2] + q[0] * q[3]) },
						{ 2.0f * (q[0] * q[2] + q[1] * q[3]), 2.0f * (q[1] * q[2] - q[0] * q[3]), 1.0f - 2.0f * (q[0] * q[0] + q[1] * q[1]) },
					};
					float angles[3]{};
					AxisToAngles(axis, angles);

					map_entities::entity e{};
					e.set("classname", "script_model");
					e.set("model", xmodel::iw7_name(def.xModel->name));
					e.set("origin", utils::string::va("%g %g %g", o[0], o[1], o[2]));
					e.set("angles", utils::string::va("%g %g %g", angles[0], angles[1], angles[2]));
					return e;
				}

				void convert_prop(const DynEntityDef& src, zonetool::iw7::MapEnts* mapents, const unsigned int index,
					utils::memory::allocator& allocator)
				{
					auto& dyn = mapents->dynEntDefList[0][index];
					dyn.type = zonetool::iw7::DYNENT_TYPE_CLUTTER;
					std::memcpy(&dyn.pose, &src.pose, sizeof(dyn.pose));
					dyn.initialPose = dyn.pose;
					dyn.baseModel = model_reference(src.xModel, allocator);
					dyn.unk6 = 0x666;
					dyn.spawnEnabled = true;
					for (auto& basis : mapents->dynEntPoseList)
					{
						auto& pose = basis[0][index];
						pose.pose = dyn.pose;
						pose.numPoses = 1;
						pose.poses = allocator.allocate_array<zonetool::iw7::GfxPlacement>(1);
						pose.poses[0] = dyn.pose;
						pose.detailBodyToBoneMap = allocator.allocate_array<char>(1);
					}
				}

				void report_dynents(const clipMap_t* asset, const map::model_dynents& dynents)
				{
					auto effects_only = 0u, breakable = 0u;
					for (auto list = 0; list < 2; list++)
					{
						for (auto i = 0; i < asset->dynEntCount[list]; i++)
						{
							const auto& def = asset->dynEntDefList[list][i];
							effects_only += !def.xModel && (def.rattleFx || def.destroyFx) ? 1 : 0;
							breakable += def.xModel && (def.destroyFx || def.destroyedxModel) ? 1 : 0;
						}
					}
					ZONETOOL_INFO("clipmap: %zu BO3 dynents with a model placed as clutter dynents, %zu of several bones as script_models",
						dynents.props.size(), dynents.jointed.size());
					if (effects_only || breakable)
					{
						ZONETOOL_WARNING("clipmap: %u BO3 dynents have no model, the map script plays their rattle effects; %u break in BO3 and do not in IW7",
							effects_only, breakable);
					}
				}

				void mark_leaf_brushes(const ClipInfo& info, const std::int64_t root, std::vector<bool>& out) // negative leafBrushCount: the straddling brushes continue in the next node
				{
					std::vector<bool> visited(info.leafbrushNodesCount, false);
					std::vector<std::int64_t> stack{root};
					while (!stack.empty())
					{
						const auto index = stack.back();
						stack.pop_back();
						if (index < 0 || index >= static_cast<std::int64_t>(info.leafbrushNodesCount) || visited[index])
						{
							continue;
						}
						visited[index] = true;

						const auto& node = info.leafbrushNodes[index];
						if (node.leafBrushCount > 0)
						{
							for (auto i = 0; i < node.leafBrushCount; i++)
							{
								const auto brush = node.data.leaf.brushes[i];
								if (brush < info.numBrushes)
								{
									out[brush] = true;
								}
							}
							continue;
						}
						if (node.leafBrushCount < 0)
						{
							stack.push_back(index + 1);
						}
						stack.push_back(index + node.data.children.childOffset[0]);
						stack.push_back(index + node.data.children.childOffset[1]);
					}
				}

				void mark_tree_partitions(const clipMap_t* clip, const int root, std::vector<bool>& out)
				{
					std::vector<int> stack{root};
					while (!stack.empty())
					{
						const auto index = stack.back();
						stack.pop_back();
						if (index < 0 || index >= clip->aabbTreeCount)
						{
							continue;
						}
						const auto& tree = clip->aabbTrees[index];
						if (tree.childCount == 0)
						{
							if (tree.u.partitionIndex >= 0 && tree.u.partitionIndex < clip->partitionCount)
							{
								out[tree.u.partitionIndex] = true;
							}
							continue;
						}
						for (auto c = 0; c < tree.childCount; c++)
						{
							stack.push_back(tree.u.firstChildIndex + c);
						}
					}
				}

				bool is_ladder(const std::uint32_t bo3_surface_flags)
				{
					return (bo3_surface_flags >> 27 & 7) == 1;
				}

				struct solid
				{
					convex::hull hull;
					std::vector<std::uint32_t> face_flags;
				};

				bool brush_solid(const cbrush_t& brush, solid& out)
				{
					std::vector<convex::plane> planes;
					std::vector<std::uint32_t> flags;
					const auto add = [&](const float nx, const float ny, const float nz, const float dist, const std::uint32_t sflags)
					{
						for (const auto& p : planes)
						{
							if (std::fabs(p[0] - nx) < 1e-4f && std::fabs(p[1] - ny) < 1e-4f && std::fabs(p[2] - nz) < 1e-4f
								&& std::fabs(p[3] - dist) < 0.01f)
							{
								return;
							}
						}
						planes.push_back({nx, ny, nz, dist});
						flags.push_back(sflags);
					};

					for (auto side = 0; side < 2; side++)
					{
						for (auto axis = 0; axis < 3; axis++)
						{
							float n[3] = {0.0f, 0.0f, 0.0f};
							n[axis] = side ? 1.0f : -1.0f;
							add(n[0], n[1], n[2], side ? brush.maxs[axis] : -brush.mins[axis], brush.axial_sflags[side][axis]);
						}
					}
					for (auto s = 0u; s < brush.numsides; s++)
					{
						const auto* plane = brush.sides[s].plane;
						if (plane)
						{
							add(plane->normal[0], plane->normal[1], plane->normal[2], plane->dist, brush.sides[s].sflags);
						}
					}

					if (!convex::from_planes(planes, out.hull))
					{
						return false;
					}

					out.face_flags.resize(out.hull.faces.size());
					for (auto f = 0u; f < out.hull.faces.size(); f++)
					{
						const auto it = std::find(planes.begin(), planes.end(), out.hull.faces[f].p);
						out.face_flags[f] = flags[std::distance(planes.begin(), it)];
					}
					return true;
				}

				double face_area(const convex::hull& hull, const convex::face& face)
				{
					const auto& o = hull.vertices[face.indices[0]];
					double c[3] = {0.0, 0.0, 0.0};
					for (auto k = 1u; k + 1 < face.indices.size(); k++)
					{
						const auto& a = hull.vertices[face.indices[k]];
						const auto& b = hull.vertices[face.indices[k + 1]];
						const double e1[3] = {a[0] - o[0], a[1] - o[1], a[2] - o[2]};
						const double e2[3] = {b[0] - o[0], b[1] - o[1], b[2] - o[2]};
						c[0] += e1[1] * e2[2] - e1[2] * e2[1];
						c[1] += e1[2] * e2[0] - e1[0] * e2[2];
						c[2] += e1[0] * e2[1] - e1[1] * e2[0];
					}
					return 0.5 * std::sqrt(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]);
				}

				struct surface_vote
				{
					std::map<std::uint32_t, double> visible;
					std::map<std::uint32_t, double> hidden;

					void add(const std::uint32_t bo3_flags, const double area)
					{
						((bo3_flags & (bo3_caulk | bo3_nodraw)) ? hidden : visible)[bo3_flags] += area;
					}

					void add(const solid& s)
					{
						for (auto f = 0u; f < s.hull.faces.size(); f++)
						{
							this->add(s.face_flags[f], face_area(s.hull, s.hull.faces[f]));
						}
					}

					std::uint32_t winner() const
					{
						const auto& pool = visible.empty() ? hidden : visible;
						std::uint32_t best = 0;
						auto best_area = -1.0;
						for (const auto& [flags, area] : pool)
						{
							if (area > best_area)
							{
								best = flags;
								best_area = area;
							}
						}
						return best;
					}
				};

				builder::polytope to_polytope(const convex::hull& hull)
				{
					builder::polytope out{};
					out.verts = hull.vertices;
					for (const auto& face : hull.faces)
					{
						builder::polytope_face f{};
						std::memcpy(f.plane, face.p.data(), sizeof(f.plane));
						for (const auto index : face.indices)
						{
							f.indices.push_back(static_cast<std::uint8_t>(index));
						}
						out.faces.push_back(std::move(f));
					}
					return out;
				}

				builder::polytope triangle_polytope(const vec3& a, const vec3& b, const vec3& c)
				{
					builder::polytope out{};
					out.verts = {a, b, c};
					const double e1[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
					const double e2[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
					double n[3] = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
					const auto length = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
					for (auto& v : n)
					{
						v /= length;
					}
					const auto d = n[0] * a[0] + n[1] * a[1] + n[2] * a[2];
					out.faces.push_back({{static_cast<float>(n[0]), static_cast<float>(n[1]), static_cast<float>(n[2]),
						static_cast<float>(d)}, {0, 1, 2}});
					out.faces.push_back({{static_cast<float>(-n[0]), static_cast<float>(-n[1]), static_cast<float>(-n[2]),
						static_cast<float>(-d)}, {0, 2, 1}});
					return out;
				}

				std::uint64_t spread_bits(std::uint64_t v)
				{
					v &= 0x1FFFFF;
					v = (v | v << 32) & 0x1F00000000FFFFull;
					v = (v | v << 16) & 0x1F0000FF0000FFull;
					v = (v | v << 8) & 0x100F00F00F00F00Full;
					v = (v | v << 4) & 0x10C30C30C30C30C3ull;
					v = (v | v << 2) & 0x1249249249249249ull;
					return v;
				}

				template <typename T, typename Centre>
				void sort_spatially(std::vector<T>& items, const Centre& centre)
				{
					if (items.size() < 2)
					{
						return;
					}

					std::vector<vec3> centres(items.size());
					vec3 lo{FLT_MAX, FLT_MAX, FLT_MAX};
					vec3 hi{-FLT_MAX, -FLT_MAX, -FLT_MAX};
					for (auto i = 0u; i < items.size(); i++)
					{
						centres[i] = centre(items[i]);
						for (auto k = 0; k < 3; k++)
						{
							lo[k] = std::min(lo[k], centres[i][k]);
							hi[k] = std::max(hi[k], centres[i][k]);
						}
					}

					std::vector<std::pair<std::uint64_t, std::uint32_t>> keys(items.size());
					for (auto i = 0u; i < items.size(); i++)
					{
						std::uint64_t code = 0;
						for (auto k = 0; k < 3; k++)
						{
							const auto extent = hi[k] - lo[k];
							const auto q = extent > 0.0f ? static_cast<std::uint64_t>((centres[i][k] - lo[k]) / extent * 2097151.0f) : 0;
							code |= spread_bits(q) << k;
						}
						keys[i] = {code, i};
					}
					std::sort(keys.begin(), keys.end());

					std::vector<T> sorted;
					sorted.reserve(items.size());
					for (const auto& key : keys)
					{
						sorted.push_back(std::move(items[key.second]));
					}
					items = std::move(sorted);
				}

				bool trigger_hull_solid(const zonetool::iw7::TriggerHull& hull, const zonetool::iw7::TriggerSlab* slabs,
					convex::hull& out)
				{
					std::vector<convex::plane> planes;
					for (auto axis = 0; axis < 3; axis++)
					{
						convex::plane lo{0.0f, 0.0f, 0.0f, -(hull.bounds.midPoint[axis] - hull.bounds.halfSize[axis])};
						convex::plane hi{0.0f, 0.0f, 0.0f, hull.bounds.midPoint[axis] + hull.bounds.halfSize[axis]};
						lo[axis] = -1.0f;
						hi[axis] = 1.0f;
						planes.push_back(lo);
						planes.push_back(hi);
					}
					for (auto s = 0; s < hull.slabCount; s++)
					{
						const auto& slab = slabs[hull.firstSlab + s];
						planes.push_back({slab.dir[0], slab.dir[1], slab.dir[2], slab.midPoint + slab.halfSize});
						planes.push_back({-slab.dir[0], -slab.dir[1], -slab.dir[2], -(slab.midPoint - slab.halfSize)});
					}
					return convex::from_planes(planes, out);
				}

				void brush_trigger_hull(const cbrush_t& brush, std::vector<zonetool::iw7::TriggerHull>& hulls,
					std::vector<zonetool::iw7::TriggerSlab>& slabs)
				{
					zonetool::iw7::TriggerHull hull{};
					for (auto k = 0; k < 3; k++)
					{
						hull.bounds.midPoint[k] = (brush.mins[k] + brush.maxs[k]) * 0.5f;
						hull.bounds.halfSize[k] = (brush.maxs[k] - brush.mins[k]) * 0.5f;
					}
					hull.contents = iw7_trigger_contents;
					hull.firstSlab = static_cast<unsigned short>(slabs.size());

					std::vector<bool> used(brush.numsides, false);
					for (auto s = 0u; s < brush.numsides; s++)
					{
						const auto* plane = brush.sides[s].plane;
						if (used[s] || !plane)
						{
							continue;
						}
						const auto* n = plane->normal;
						if (std::fabs(n[0]) > 0.9999f || std::fabs(n[1]) > 0.9999f || std::fabs(n[2]) > 0.9999f)
						{
							continue;
						}
						used[s] = true;

						auto low = 0.0f;
						auto matched = false;
						for (auto o = s + 1; o < brush.numsides; o++)
						{
							const auto* other = brush.sides[o].plane;
							if (!used[o] && other && std::fabs(other->normal[0] + n[0]) < 1e-4f
								&& std::fabs(other->normal[1] + n[1]) < 1e-4f && std::fabs(other->normal[2] + n[2]) < 1e-4f)
							{
								used[o] = true;
								low = -other->dist;
								matched = true;
								break;
							}
						}
						if (!matched)
						{
							low = FLT_MAX;
							for (auto corner = 0; corner < 8; corner++)
							{
								const float p[3] = {(corner & 1) ? brush.maxs[0] : brush.mins[0], (corner & 2) ? brush.maxs[1] : brush.mins[1],
									(corner & 4) ? brush.maxs[2] : brush.mins[2]};
								low = std::min(low, p[0] * n[0] + p[1] * n[1] + p[2] * n[2]);
							}
						}

						zonetool::iw7::TriggerSlab slab{};
						std::memcpy(slab.dir, n, sizeof(slab.dir));
						slab.midPoint = (plane->dist + low) * 0.5f;
						slab.halfSize = (plane->dist - low) * 0.5f;
						slabs.push_back(slab);
					}
					hull.slabCount = static_cast<unsigned short>(slabs.size() - hull.firstSlab);
					hulls.push_back(hull);
				}

				struct entity_edit
				{
					std::string model;
					std::string physics_asset;
				};

				std::string edit_entities(const std::string& source,
					const std::function<entity_edit(const std::string& classname, const std::string& model)>& edit)
				{
					std::string out;
					out.reserve(source.size() + 0x10000);

					std::size_t cursor = 0;
					while (cursor < source.size())
					{
						const auto open = source.find('{', cursor);
						if (open == std::string::npos)
						{
							out.append(source, cursor, std::string::npos);
							break;
						}
						const auto close = source.find('}', open);
						if (close == std::string::npos)
						{
							out.append(source, cursor, std::string::npos);
							break;
						}
						out.append(source, cursor, open - cursor);

						std::vector<std::string> lines;
						std::string classname, model;
						std::size_t model_line = std::string::npos;
						const auto body = source.substr(open + 1, close - open - 1);
						std::size_t start = 0;
						while (start <= body.size())
						{
							auto end = body.find('\n', start);
							if (end == std::string::npos)
							{
								end = body.size();
							}
							const auto line = body.substr(start, end - start);
							lines.push_back(line);

							const auto key_open = line.find('"');
							const auto key_close = key_open == std::string::npos ? key_open : line.find('"', key_open + 1);
							const auto value_open = key_close == std::string::npos ? key_close : line.find('"', key_close + 1);
							const auto value_close = value_open == std::string::npos ? value_open : line.find('"', value_open + 1);
							if (value_close != std::string::npos)
							{
								const auto key = line.substr(key_open + 1, key_close - key_open - 1);
								const auto value = line.substr(value_open + 1, value_close - value_open - 1);
								if (key == "classname")
								{
									classname = value;
								}
								else if (key == "model")
								{
									model = value;
									model_line = lines.size() - 1;
								}
							}
							start = end + 1;
						}

						const auto change = edit(classname, model);
						if (!change.model.empty() && model_line != std::string::npos)
						{
							lines[model_line] = "\"model\" \"" + change.model + "\"";
						}

						out.push_back('{');
						for (auto i = 0u; i < lines.size(); i++)
						{
							if (i + 1 == lines.size() && !change.physics_asset.empty())
							{
								out.append(map_entities::physics_asset_key);
								out.append(" \"" + change.physics_asset + "\"\n");
							}
							out.append(lines[i]);
							if (i + 1 < lines.size())
							{
								out.push_back('\n');
							}
						}
						out.push_back('}');
						cursor = close + 1;
					}
					return out;
				}

				void convert_scriptable(const zombies_ents::scriptable& src, zonetool::iw7::ScriptableInstance& dst, unsigned int& server_parts,
					unsigned int& client_parts, utils::memory::allocator& allocator)
				{
					auto* def = allocator.allocate<zonetool::iw7::ScriptableDef>();
					def->name = src.size->def;
					const auto set_context = [&](auto& context, const unsigned int part, const unsigned int events)
					{
						context.def = def;
						std::ranges::copy(src.origin, context.initialOrigin);
						std::ranges::copy(src.origin, context.origin);
						std::ranges::copy(src.angles, context.initialAngles);
						std::ranges::copy(src.angles, context.angles);
						context.partStateIndex = part;
						context.eventStreamBufferSize = events;
						context.eventStreamBuffer = events ? allocator.allocate_array<char>(events) : nullptr;
					};
					set_context(dst.contextHeader.context, server_parts, src.size->server_events);
					dst.contextHeader.unk02[0] = -1;
					dst.contextHeader.unk02[1] = -1;
					for (auto& client : dst.contextHeaderLocalClient)
					{
						set_context(client.context, client_parts, src.size->client_events);
						std::fill_n(client.unk02, 3, -1);
					}
					dst.targetname = static_cast<zonetool::iw7::scr_string_t>(SL_GetString(src.targetname.data()));
					dst.debugName = allocator.duplicate_string(src.debug_name);
					dst.debugNameScr = static_cast<zonetool::iw7::scr_string_t>(SL_GetString(src.debug_name.data()));
					server_parts += src.size->server_parts;
					client_parts += src.size->client_parts;
				}

				zonetool::iw7::PhysicsAsset* dummy_physics_asset(const std::string& name, const std::string& body_name,
					utils::memory::allocator& allocator)
				{
					builder::physics_asset_input input{};
					input.body_name = body_name;
					const auto blob = builder::build_physics_asset(input);
					if (blob.empty())
					{
						ZONETOOL_FATAL("clipmap: could not build the \"%s\" physics asset", name.data());
					}

					auto* asset = allocator.allocate<zonetool::iw7::PhysicsAsset>();
					asset->name = allocator.duplicate_string(name);
					asset->havokData = allocator.allocate_array<char>(blob.size());
					std::memcpy(asset->havokData, blob.data(), blob.size());
					asset->havokDataSize = static_cast<unsigned int>(blob.size());
					asset->numRigidBodies = 1;
					asset->numConstraints = 0;
					asset->numSFXEventAssets = 1;
					asset->sfxEventAssets = allocator.allocate_array<zonetool::iw7::PhysicsSFXEventAsset*>(1);
					asset->numVFXEventAssets = 1;
					asset->vfxEventAssets = allocator.allocate_array<zonetool::iw7::PhysicsVFXEventAsset*>(1);
					return asset;
				}

				char* copy_blob(const std::vector<std::uint8_t>& blob, utils::memory::allocator& allocator)
				{
					auto* memory = allocator.allocate_array<char>(blob.size());
					std::memcpy(memory, blob.data(), blob.size());
					return memory;
				}

				builder::triangle transform_triangle(const xmodel_collision::triangle& src, const float origin[3], const float axis[3][3],
					const bool mirrored)
				{
					builder::triangle tri{};
					for (auto c = 0; c < 3; c++)
					{
						const auto& p = src.verts[mirrored && c ? 3 - c : c];
						for (auto k = 0; k < 3; k++)
						{
							const auto w = origin[k] + p[0] * axis[0][k] + p[1] * axis[1][k] + p[2] * axis[2][k];
							tri.verts[c][k] = w * havok_scale;
						}
					}
					tri.surface_tag = 0;
					tri.contents = static_cast<int>(src.contents);
					tri.material_crc = material_crc(src.flags);
					tri.user_data = src.flags;
					return tri;
				}

				struct client_trigger
				{
					unsigned char type;
					std::string name;
					std::vector<zonetool::iw7::TriggerHull> hulls;
				};

				zonetool::iw7::TriggerHull make_zone_hull(const exposure_zones::zone& zone)
				{
					zonetool::iw7::TriggerHull hull{};
					hull.contents = iw7_trigger_contents;
					for (auto axis = 0; axis < 3; axis++)
					{
						hull.bounds.midPoint[axis] = (zone.mins[axis] + zone.maxs[axis]) * 0.5f;
						hull.bounds.halfSize[axis] = (zone.maxs[axis] - zone.mins[axis]) * 0.5f;
					}
					return hull;
				}

				void write_client_triggers(const std::vector<client_trigger>& source, const std::vector<zonetool::iw7::TriggerSlab>& slabs,
					zonetool::iw7::ClientTriggers& triggers, utils::memory::allocator& allocator)
				{
					if (source.empty())
					{
						return;
					}

					std::map<std::string, short> names;
					std::string strings;
					auto hull_count = 0u;
					for (const auto& trigger : source)
					{
						hull_count += static_cast<unsigned int>(trigger.hulls.size());
						if (names.try_emplace(trigger.name, static_cast<short>(strings.size())).second)
						{
							strings += trigger.name;
							strings.push_back('\0');
						}
					}

					const auto count = static_cast<unsigned int>(source.size());
					const auto unused = [&]
					{
						auto* values = allocator.allocate_array<short>(count);
						std::fill_n(values, count, static_cast<short>(-1));
						return values;
					};
					triggers.trigger.count = count;
					triggers.trigger.models = allocator.allocate_array<zonetool::iw7::TriggerModel>(count);
					triggers.trigger.hullCount = hull_count;
					triggers.trigger.hulls = allocator.allocate_array<zonetool::iw7::TriggerHull>(hull_count);
					triggers.trigger.slabCount = static_cast<unsigned int>(slabs.size());
					triggers.trigger.slabs = allocator.allocate_array<zonetool::iw7::TriggerSlab>(slabs.size());
					std::ranges::copy(slabs, triggers.trigger.slabs);
					triggers.triggerStringLength = static_cast<int>(strings.size());
					triggers.triggerString = allocator.allocate_array<char>(strings.size());
					std::memcpy(triggers.triggerString, strings.data(), strings.size());
					triggers.visionSetTriggers = unused();
					triggers.triggerType = allocator.allocate_array<unsigned char>(count);
					triggers.origins = allocator.allocate_array<zonetool::iw7::vec3_t>(count);
					triggers.scriptDelay = allocator.allocate_array<float>(count);
					triggers.audioTriggers = unused();
					triggers.blendLookup = unused();
					triggers.npcTriggers = unused();
					triggers.audioStateIds = unused();
					triggers.audioRvbPanInfo = allocator.allocate_array<zonetool::iw7::CTAudRvbPanInfo>(count);
					triggers.transientIndex = allocator.allocate_array<short>(count);
					triggers.linkTo = allocator.allocate_array<zonetool::iw7::ClientEntityLinkToDef*>(count);
					auto first_hull = 0u;
					for (auto i = 0u; i < count; i++)
					{
						const auto& trigger = source[i];
						auto& model = triggers.trigger.models[i];
						model.contents = iw7_trigger_contents;
						model.hullCount = static_cast<unsigned short>(trigger.hulls.size());
						model.firstHull = static_cast<unsigned short>(first_hull);
						std::ranges::copy(trigger.hulls, triggers.trigger.hulls + first_hull);
						first_hull += model.hullCount;
						std::memcpy(&triggers.origins[i], trigger.hulls.front().bounds.midPoint, sizeof(triggers.origins[i]));
						const auto is_vision = trigger.type == zonetool::iw7::CLIENT_TRIGGER_VISIONSET;
						(is_vision ? triggers.visionSetTriggers : triggers.audioTriggers)[i] = names.at(trigger.name);
						triggers.triggerType[i] = trigger.type;
						triggers.scriptDelay[i] = is_vision ? 0.5f : 0.0f;
					}
				}

				bool parse_vec3(const std::string* text, float (&out)[3])
				{
					if (!text)
					{
						return false;
					}
					return std::sscanf(text->data(), "%f %f %f", &out[0], &out[1], &out[2]) == 3;
				}
			}

			std::unordered_set<const XModel*> collision_models(const clipMap_t* asset, const std::unordered_set<const XModel*>& split_models)
			{
				std::vector<std::pair<std::size_t, XModel*>> models;
				std::unordered_map<const XModel*, std::size_t> index;
				auto total = static_cast<std::size_t>(asset->triCount);
				for (auto i = 0u; i < asset->numStaticModels; i++)
				{
					const auto& sm = asset->staticModelList[i];
					if (sm.numBoneMtxs > 0 || !static_model_clusters::only_clustered(sm.xmodel) || split_models.contains(sm.xmodel))
					{
						continue;
					}
					const auto [entry, added] = index.try_emplace(sm.xmodel, models.size());
					if (added)
					{
						models.emplace_back(0, sm.xmodel);
					}
					models[entry->second].first++;
				}
				for (auto& [triangles, model] : models)
				{
					triangles *= xmodel_collision::triangles(model).size();
					total += triangles;
				}
				std::unordered_set<const XModel*> out;
				if (total <= 32767 * 120) // section index is 15 bits
				{
					return out;
				}
				std::ranges::stable_sort(models, std::greater{}, &std::pair<std::size_t, XModel*>::first);
				for (const auto& [triangles, model] : models)
				{
					if (total <= 1500000)
					{
						break;
					}
					out.insert(model);
					total -= triangles;
				}
				ZONETOOL_INFO("clipmap: %zu merged static models keep their own collision as instances, %zu triangles stay in the world shape",
					out.size(), total);
				return out;
			}

			void dump(clipMap_t* asset, const std::unordered_set<const XModel*>& split_models,
				const std::unordered_set<const XModel*>& collision_only)
			{
				utils::memory::allocator allocator;
				const auto& info = asset->info;
				const auto* source_ents = asset->mapEnts;
				if (!source_ents)
				{
					ZONETOOL_FATAL("clipmap \"%s\" has no MapEnts", asset->name);
				}

				const auto name = map::bsp_name(asset->name);
				surface_parms::stats stats{};

				std::vector<bool> model_brushes(info.numBrushes, false);
				std::vector<bool> model_partitions(std::max(asset->partitionCount, 0), false);
				std::vector<std::vector<int>> brushes_of(asset->numSubModels);
				std::vector<std::vector<int>> partitions_of(asset->numSubModels);
				for (auto m = 1u; m < asset->numSubModels; m++)
				{
					const auto& leaf = asset->cmodels[m].leaf;
					std::vector<bool> brushes(info.numBrushes, false);
					mark_leaf_brushes(info, leaf.leafBrushNode, brushes);
					std::vector<bool> parts(model_partitions.size(), false);
					for (auto k = 0u; k < leaf.collAabbCount; k++)
					{
						mark_tree_partitions(asset, static_cast<int>(leaf.firstCollAabbIndex + k), parts);
					}
					for (auto b = 0; b < info.numBrushes; b++)
					{
						if (brushes[b])
						{
							if (model_brushes[b])
							{
								ZONETOOL_FATAL("clipmap: brush %d belongs to two brush models", b);
							}
							model_brushes[b] = true;
							brushes_of[m].push_back(b);
						}
					}
					for (auto p = 0u; p < parts.size(); p++)
					{
						if (parts[p])
						{
							model_partitions[p] = true;
							partitions_of[m].push_back(static_cast<int>(p));
						}
					}
				}

				std::vector<int> partition_material(model_partitions.size(), -1);
				for (auto i = 0; i < asset->aabbTreeCount; i++)
				{
					const auto& tree = asset->aabbTrees[i];
					if (tree.childCount == 0 && tree.u.partitionIndex >= 0 && tree.u.partitionIndex < asset->partitionCount)
					{
						partition_material[tree.u.partitionIndex] = tree.materialIndex;
					}
				}

				const auto triangle = [&](const int tri, vec3 (&out)[3])
				{
					const auto* indices = &asset->triIndices[tri * 3];
					const unsigned int order[3] = {indices[0], indices[2], indices[1]};
					for (auto c = 0; c < 3; c++)
					{
						std::memcpy(out[c].data(), asset->verts[order[c]], sizeof(float[3]));
					}
				};

				constexpr auto static_model_physics_budget = 32000ull; // Havok compound caps at 32767 instances (0x14108C3A0, 0x140FB9C10): the fewest-triangle models go to the world trisoup
				std::unordered_map<const XModel*, xmodel_collision::physics_cost> model_cost;
				std::unordered_map<const XModel*, std::vector<xmodel_collision::triangle>> model_tris;
				std::vector<bool> baked_static_model(asset->numStaticModels, false);
				auto baked_count = 0u;
				{
					unsigned long long bodies = 0, lod_shapes = 0;
					for (auto i = 0u; i < asset->numStaticModels; i++)
					{
						auto* model = asset->staticModelList[i].xmodel;
						if (!model_cost.contains(model))
						{
							model_cost[model] = xmodel_collision::cost(model);
							model_tris[model] = xmodel_collision::triangles(model);
						}
						if (static_model_clusters::only_clustered(model) && !split_models.contains(model)
							&& (!collision_only.contains(model) || asset->staticModelList[i].numBoneMtxs > 0))
						{
							baked_static_model[i] = true;
							baked_count++;
							continue;
						}
						bodies += model_cost[model].bodies;
						lod_shapes += model_cost[model].lod_shapes;
					}
					if (!static_model_clusters::keep_separate() && (bodies > static_model_physics_budget || lod_shapes > static_model_physics_budget))
					{
						std::vector<unsigned int> order(asset->numStaticModels);
						for (auto i = 0u; i < asset->numStaticModels; i++)
						{
							order[i] = i;
						}
						std::stable_sort(order.begin(), order.end(), [&](const unsigned int a, const unsigned int b)
						{
							return model_tris[asset->staticModelList[a].xmodel].size() > model_tris[asset->staticModelList[b].xmodel].size();
						});
						bodies = lod_shapes = 0;
						for (const auto i : order)
						{
							if (baked_static_model[i])
							{
								continue;
							}
							const auto& c = model_cost[asset->staticModelList[i].xmodel];
							if (bodies + c.bodies <= static_model_physics_budget && lod_shapes + c.lod_shapes <= static_model_physics_budget)
							{
								bodies += c.bodies;
								lod_shapes += c.lod_shapes;
								continue;
							}
							baked_static_model[i] = true;
							baked_count++;
						}
					}
				}

				builder::mesh_input world{};
				auto ladder_brushes = 0u;
				auto skipped_empty_brushes = 0u, failed_brushes = 0u, face_fallback = 0u, skipped_empty_tris = 0u;
				auto unreferenced_partitions = 0u, unreferenced_tris = 0u;
				std::map<std::uint32_t, unsigned int> contents_hist;

				for (auto b = 0; b < info.numBrushes; b++)
				{
					if (model_brushes[b])
					{
						continue;
					}
					const auto& brush = info.brushes[b];
					const auto brush_contents = contents(brush.contents, stats);
					if (!brush_contents)
					{
						skipped_empty_brushes++;
						continue;
					}

					solid s{};
					if (!brush_solid(brush, s))
					{
						failed_brushes++;
						continue;
					}

					surface_vote vote{};
					vote.add(s);
					const auto flags = surface_flags(vote.winner(), stats);
					contents_hist[brush_contents]++;

					builder::convex cvx{};
					for (const auto& v : s.hull.vertices)
					{
						cvx.verts.push_back({v[0] * havok_scale, v[1] * havok_scale, v[2] * havok_scale});
					}
					cvx.surface_tag = 0;
					cvx.contents = static_cast<int>(brush_contents);
					cvx.material_crc = material_crc(flags);
					cvx.user_data = user_data_brush | flags;

					const auto ladder_sides = std::ranges::count_if(s.face_flags, is_ladder);
					const auto is_partly_ladder = ladder_sides && ladder_sides != std::ranges::ssize(s.face_flags); // a convex has one surface
					ladder_brushes += ladder_sides ? 1 : 0;
					if (!is_partly_ladder && !builder::convex_rejection(cvx.verts))
					{
						world.convexes.push_back(std::move(cvx));
						continue;
					}

					face_fallback++;
					for (auto f = 0u; f < s.hull.faces.size(); f++)
					{
						const auto& face = s.hull.faces[f];
						const auto face_flags = surface_flags(s.face_flags[f], stats);
						for (auto k = 1u; k + 1 < face.indices.size(); k++)
						{
							builder::triangle tri{};
							const unsigned int corner[3] = {face.indices[0], face.indices[k], face.indices[k + 1]};
							for (auto c = 0; c < 3; c++)
							{
								for (auto a = 0; a < 3; a++)
								{
									tri.verts[c][a] = s.hull.vertices[corner[c]][a] * havok_scale;
								}
							}
							tri.surface_tag = 0;
							tri.contents = static_cast<int>(brush_contents);
							tri.material_crc = material_crc(face_flags);
							tri.user_data = user_data_brush | face_flags;
							world.triangles.push_back(tri);
						}
					}
				}

				auto world_tris = 0u;
				for (auto p = 0; p < asset->partitionCount; p++)
				{
					if (model_partitions[p])
					{
						continue;
					}
					const auto material = partition_material[p];
					if (material < 0 || static_cast<unsigned int>(material) >= info.numMaterials)
					{
						unreferenced_partitions++;
						unreferenced_tris += asset->partitions[p].triCount;
						continue;
					}
					const auto& clip_material = info.materials[material];
					const auto tri_contents = contents(clip_material.contentFlags, stats);
					const auto& partition = asset->partitions[p];
					if (!tri_contents)
					{
						skipped_empty_tris += partition.triCount;
						continue;
					}
					const auto flags = surface_flags(clip_material.surfaceFlags, stats);

					for (auto t = 0; t < partition.triCount; t++)
					{
						vec3 corners[3];
						triangle(partition.firstTri + t, corners);

						builder::triangle tri{};
						for (auto c = 0; c < 3; c++)
						{
							for (auto a = 0; a < 3; a++)
							{
								tri.verts[c][a] = corners[c][a] * havok_scale;
							}
						}
						tri.surface_tag = 0;
						tri.contents = static_cast<int>(tri_contents);
						tri.material_crc = material_crc(flags);
						tri.user_data = flags;
						world.triangles.push_back(tri);
						world_tris++;
					}
				}

				auto baked_tris = 0u, baked_posed = 0u, baked_outside = 0u;
				for (auto i = 0u; i < asset->numStaticModels; i++)
				{
					if (!baked_static_model[i])
					{
						continue;
					}
					const auto& sm = asset->staticModelList[i];
					double m[3][3];
					for (auto r = 0; r < 3; r++)
					{
						for (auto c = 0; c < 3; c++)
						{
							m[r][c] = sm.invScaledAxis[r][c];
						}
					}
					const auto det = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
						+ m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
					if (std::fabs(det) < 1e-12)
					{
						ZONETOOL_FATAL("clipmap: static model %u (%s) has a singular invScaledAxis", i, sm.xmodel->name);
					}
					double inv[3][3];
					inv[0][0] = (m[1][1] * m[2][2] - m[1][2] * m[2][1]) / det;
					inv[0][1] = (m[0][2] * m[2][1] - m[0][1] * m[2][2]) / det;
					inv[0][2] = (m[0][1] * m[1][2] - m[0][2] * m[1][1]) / det;
					inv[1][0] = (m[1][2] * m[2][0] - m[1][0] * m[2][2]) / det;
					inv[1][1] = (m[0][0] * m[2][2] - m[0][2] * m[2][0]) / det;
					inv[1][2] = (m[0][2] * m[1][0] - m[0][0] * m[1][2]) / det;
					inv[2][0] = (m[1][0] * m[2][1] - m[1][1] * m[2][0]) / det;
					inv[2][1] = (m[0][1] * m[2][0] - m[0][0] * m[2][1]) / det;
					inv[2][2] = (m[0][0] * m[1][1] - m[0][1] * m[1][0]) / det;
					const auto mirrored = det < 0.0;
					baked_posed += sm.numBoneMtxs > 0 ? 1 : 0;
					std::vector<xmodel_collision::bone_frame> base, pose;
					for (auto b = 0; b < sm.numBoneMtxs; b++)
					{
						base.push_back(xmodel_collision::frame_of(reinterpret_cast<const zonetool::iw7::DObjAnimMat&>(sm.xmodel->baseMat[b])));
						pose.push_back(xmodel_collision::frame_of(reinterpret_cast<const zonetool::iw7::DObjAnimMat&>(sm.boneMtxs[b])));
					}
					auto outside = false;
					for (auto t : model_tris[sm.xmodel])
					{
						t.contents = surface_parms::shot_contents(t.contents);
						if (t.bone < sm.numBoneMtxs)
						{
							for (auto& v : t.verts)
							{
								v = xmodel_collision::from_bone(pose[t.bone], xmodel_collision::to_bone(base[t.bone], v));
							}
						}
						float axis[3][3]{};
						for (auto r = 0; r < 3; r++)
						{
							for (auto c = 0; c < 3; c++)
							{
								axis[r][c] = static_cast<float>(inv[r][c]);
							}
						}
						const auto tri = transform_triangle(t, sm.origin, axis, mirrored);
						for (auto c = 0; c < 3; c++)
						{
							for (auto k = 0; k < 3; k++)
							{
								const auto w = tri.verts[c][k] / havok_scale;
								outside |= w < sm.absmin[k] - 1.0f || w > sm.absmax[k] + 1.0f;
							}
						}
						world.triangles.push_back(tri);
						baked_tris++;
					}
					baked_outside += outside ? 1 : 0;
				}
				if (baked_count)
				{
					ZONETOOL_INFO("clipmap: the collision of %u of %u static models (merged ones, %u posed, and those past the physics "
						"budget of %llu) went into the world shape as %u trisoup triangles", baked_count, asset->numStaticModels,
						baked_posed, static_model_physics_budget, baked_tris);
					if (baked_outside > std::max(1u, baked_count / 100))
					{
						ZONETOOL_FATAL("clipmap: %u of the %u baked static models landed outside their absmin / absmax: the "
							"placement convention is wrong", baked_outside, baked_count);
					}
					if (baked_outside)
					{
						ZONETOOL_WARNING("clipmap: %u baked static models have collision more than 1 unit outside their "
							"absmin / absmax", baked_outside);
					}
				}

				if (source_ents && source_ents->entityString)
				{
					const auto parsed = map_entities::parse(std::string(source_ents->entityString,
						strnlen(source_ents->entityString, source_ents->numEntityChars)));
					auto baked_vehicles = 0u, baked_vehicle_tris = 0u;
					for (const auto& e : parsed)
					{
						if (!e.is("classname", "script_model") || !e.is("targetname", "destructible"))
						{
							continue;
						}
						XModel* veh_model = nullptr;
						if (const auto* mname = e.get("model"); mname && !mname->empty())
						{
							veh_model = find_asset<XModel>(ASSET_TYPE_XMODEL, mname->data());
						}
						if (!veh_model)
						{
							constexpr std::string_view prefix = "destructibledef/";
							if (const auto* script = e.get("script"); script && script->starts_with(prefix))
							{
								if (const auto* def = find_asset<DestructibleDef>(ASSET_TYPE_DESTRUCTIBLEDEF, script->substr(prefix.size()).data());
									def && def->model)
								{
									veh_model = def->model;
								}
							}
						}
						if (!veh_model || !veh_model->name || !std::string_view(veh_model->name).starts_with("veh_"))
						{
							continue;
						}
						float origin[3]{};
						if (!parse_vec3(e.get("origin"), origin))
						{
							continue;
						}
						float angles[3]{};
						parse_vec3(e.get("angles"), angles);
						float axis[3][3]{};
						map::angles_to_axis(angles, axis);

						auto tris_it = model_tris.find(veh_model);
						if (tris_it == model_tris.end())
						{
							tris_it = model_tris.emplace(veh_model, xmodel_collision::triangles(veh_model)).first;
						}
						for (const auto& t : tris_it->second)
						{
							world.triangles.push_back(transform_triangle(t, origin, axis, false));
							baked_vehicle_tris++;
						}
						baked_vehicles++;
					}
					if (baked_vehicles)
					{
						ZONETOOL_INFO("clipmap: %u destructible vehicle script_models baked into the world shape (%u triangles)",
							baked_vehicles, baked_vehicle_tris);
					}
				}

				sort_spatially(world.triangles, [](const builder::triangle& t)
				{
					return vec3{(t.verts[0][0] + t.verts[1][0] + t.verts[2][0]) / 3.0f, (t.verts[0][1] + t.verts[1][1] + t.verts[2][1]) / 3.0f,
						(t.verts[0][2] + t.verts[1][2] + t.verts[2][2]) / 3.0f};
				});
				sort_spatially(world.convexes, [](const builder::convex& c)
				{
					vec3 lo{FLT_MAX, FLT_MAX, FLT_MAX}, hi{-FLT_MAX, -FLT_MAX, -FLT_MAX};
					for (const auto& v : c.verts)
					{
						for (auto k = 0; k < 3; k++)
						{
							lo[k] = std::min(lo[k], v[k]);
							hi[k] = std::max(hi[k], v[k]);
						}
					}
					return vec3{(lo[0] + hi[0]) * 0.5f, (lo[1] + hi[1]) * 0.5f, (lo[2] + hi[2]) * 0.5f};
				});

				if (const char* export_path = option("collision_export"))
				{
					if (auto* f = std::fopen(export_path, "wb"))
					{
						const auto u32 = [&](const std::uint32_t v) { std::fwrite(&v, 4, 1, f); };
						const auto f32 = [&](const float v) { std::fwrite(&v, 4, 1, f); };
						std::vector<std::pair<std::array<float, 9>, std::uint32_t>> tris;
						for (const auto& t : world.triangles)
						{
							std::array<float, 9> v{};
							for (auto c = 0; c < 3; c++)
							{
								for (auto k = 0; k < 3; k++)
								{
									v[c * 3 + k] = t.verts[c][k] / havok_scale;
								}
							}
							tris.emplace_back(v, static_cast<std::uint32_t>(t.contents));
						}
						for (auto i = 0u; i < asset->numStaticModels; i++)
						{
							if (baked_static_model[i])
							{
								continue;
							}
							const auto& sm = asset->staticModelList[i];
							double m[3][3];
							for (auto r = 0; r < 3; r++)
							{
								for (auto c = 0; c < 3; c++)
								{
									m[r][c] = sm.invScaledAxis[r][c];
								}
							}
							const auto det = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
								+ m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
							if (std::fabs(det) < 1e-12)
							{
								continue;
							}
							double inv[3][3];
							inv[0][0] = (m[1][1] * m[2][2] - m[1][2] * m[2][1]) / det;
							inv[0][1] = (m[0][2] * m[2][1] - m[0][1] * m[2][2]) / det;
							inv[0][2] = (m[0][1] * m[1][2] - m[0][2] * m[1][1]) / det;
							inv[1][0] = (m[1][2] * m[2][0] - m[1][0] * m[2][2]) / det;
							inv[1][1] = (m[0][0] * m[2][2] - m[0][2] * m[2][0]) / det;
							inv[1][2] = (m[0][2] * m[1][0] - m[0][0] * m[1][2]) / det;
							inv[2][0] = (m[1][0] * m[2][1] - m[1][1] * m[2][0]) / det;
							inv[2][1] = (m[0][1] * m[2][0] - m[0][0] * m[2][1]) / det;
							inv[2][2] = (m[0][0] * m[1][1] - m[0][1] * m[1][0]) / det;
							const auto mirrored = det < 0.0;
							for (const auto& t : model_tris[sm.xmodel])
							{
								std::array<float, 9> v{};
								for (auto c = 0; c < 3; c++)
								{
									const auto& p = t.verts[mirrored && c ? 3 - c : c];
									for (auto k = 0; k < 3; k++)
									{
										v[c * 3 + k] = static_cast<float>(sm.origin[k] + p[0] * inv[0][k] + p[1] * inv[1][k] + p[2] * inv[2][k]);
									}
								}
								tris.emplace_back(v, static_cast<std::uint32_t>(t.contents));
							}
						}
						std::fwrite("T7CS", 1, 4, f);
						u32(1);
						u32(static_cast<std::uint32_t>(tris.size()));
						for (const auto& [v, c] : tris)
						{
							for (const auto x : v)
							{
								f32(x);
							}
							u32(c);
						}
						u32(static_cast<std::uint32_t>(world.convexes.size()));
						for (const auto& c : world.convexes)
						{
							u32(static_cast<std::uint32_t>(c.contents));
							u32(static_cast<std::uint32_t>(c.verts.size()));
							for (const auto& v : c.verts)
							{
								for (auto k = 0; k < 3; k++)
								{
									f32(v[k] / havok_scale);
								}
							}
						}
						std::fclose(f);
						ZONETOOL_INFO("clipmap: collision export %s: %zu triangles, %zu convexes", export_path, tris.size(), world.convexes.size());
					}
				}

				ZONETOOL_INFO("clipmap: world shape from %zu brushes as convex primitives (%u as faces), %u trisoup triangles; "
					"%u non-colliding brushes and %u non-colliding triangles left out", world.convexes.size(), face_fallback,
					world_tris, skipped_empty_brushes, skipped_empty_tris);
				if (unreferenced_partitions)
				{
					ZONETOOL_INFO("clipmap: %u partitions (%u triangles) no collision tree leaf names left out (BO3 never traces them)",
						unreferenced_partitions, unreferenced_tris);
				}
				if (failed_brushes)
				{
					ZONETOOL_WARNING("clipmap: %u brushes have no closed hull and are not in the world shape", failed_brushes);
				}
				if (face_fallback)
				{
					ZONETOOL_WARNING("clipmap: %u brushes are not usable convex primitives and went in as their faces; the "
						"player movement cast does not collide with loose faces", face_fallback);
				}

				std::vector<builder::shape_tag> world_tags;
				const auto world_blob = builder::build_world_shape(world, &world_tags);
				if (world_blob.empty())
				{
					ZONETOOL_FATAL("clipmap: the world shape could not be built");
				}
				decltype(world.triangles){}.swap(world.triangles);
				decltype(world.convexes){}.swap(world.convexes);
				ZONETOOL_INFO("clipmap: %u ladder brushes", ladder_brushes);

				const auto& source_triggers = source_ents->trigger;
				std::vector<zonetool::iw7::TriggerModel> trigger_models;
				std::vector<zonetool::iw7::TriggerHull> trigger_hulls;
				std::vector<zonetool::iw7::TriggerSlab> trigger_slabs;
				for (auto t = 0u; t < source_triggers.count; t++)
				{
					const auto& src = source_triggers.models[t];
					if (src.contents != bo3_trigger_contents)
					{
						ZONETOOL_WARNING("clipmap: trigger %u has contents 0x%08X, converted as a plain trigger", t, src.contents);
					}
					zonetool::iw7::TriggerModel model{};
					model.contents = iw7_trigger_contents;
					model.hullCount = src.hullCount;
					model.firstHull = src.firstHull;
					model.physicsShapeOverrideIdx = 0xFFFF;
					trigger_models.push_back(model);
				}
				for (auto h = 0u; h < source_triggers.hullCount; h++)
				{
					const auto& src = source_triggers.hulls[h];
					if (src.contents != bo3_trigger_contents)
					{
						ZONETOOL_WARNING("clipmap: trigger hull %u has contents 0x%08X, converted as a plain trigger", h, src.contents);
					}
					zonetool::iw7::TriggerHull hull{};
					std::memcpy(&hull.bounds, &src.bounds, sizeof(hull.bounds));
					hull.contents = iw7_trigger_contents;
					hull.slabCount = src.slabCount;
					hull.firstSlab = src.firstSlab;
					trigger_hulls.push_back(hull);
				}
				for (auto s = 0u; s < source_triggers.slabCount; s++)
				{
					zonetool::iw7::TriggerSlab slab{};
					std::memcpy(&slab, &source_triggers.slabs[s], sizeof(slab));
					trigger_slabs.push_back(slab);
				}

				std::string source_string(source_ents->entityString, source_ents->numEntityChars);
				while (!source_string.empty() && source_string.back() == '\0')
				{
					source_string.pop_back();
				}
				std::vector<std::string> model_classname(asset->numSubModels);
				edit_entities(source_string, [&](const std::string& classname, const std::string& model) -> entity_edit
				{
					if (model.size() > 1 && model[0] == '*')
					{
						const auto index = std::strtoul(model.data() + 1, nullptr, 10);
						if (index < model_classname.size())
						{
							model_classname[index] = classname;
						}
					}
					return {};
				});
				auto source_entities = map_entities::parse(source_string);
				const auto joined_clips = map_entities::join_bomb_clips(source_entities);
				source_string = map_entities::write(source_entities);

				std::vector<int> volume_trigger(asset->numSubModels, -1);
				for (auto m = 1u; m < asset->numSubModels; m++)
				{
					if (model_classname[m] != "info_volume")
					{
						continue;
					}
					if (!partitions_of[m].empty())
					{
						ZONETOOL_FATAL("clipmap: info_volume brush model %u has trisoup, which a trigger hull cannot hold", m);
					}
					zonetool::iw7::TriggerModel model{};
					model.contents = iw7_trigger_contents;
					model.firstHull = static_cast<unsigned short>(trigger_hulls.size());
					for (const auto b : brushes_of[m])
					{
						brush_trigger_hull(info.brushes[b], trigger_hulls, trigger_slabs);
					}
					model.hullCount = static_cast<unsigned short>(trigger_hulls.size() - model.firstHull);
					model.physicsShapeOverrideIdx = 0xFFFF;
					volume_trigger[m] = static_cast<int>(trigger_models.size());
					trigger_models.push_back(model);
				}
				if (map::zombies_map(asset->name))
				{
					zonetool::iw7::TriggerHull hull{};
					hull.bounds.halfSize[0] = hull.bounds.halfSize[1] = hull.bounds.halfSize[2] = zombies_ents::use_trigger_half_size;
					hull.contents = iw7_trigger_contents;
					zonetool::iw7::TriggerModel model{};
					model.contents = iw7_use_trigger_contents;
					model.hullCount = 1;
					model.firstHull = static_cast<unsigned short>(trigger_hulls.size());
					model.physicsShapeOverrideIdx = 0xFFFF;
					source_string += map_entities::write(zombies_ents::use_triggers(source_entities, trigger_models.size()));
					trigger_hulls.push_back(hull);
					trigger_models.push_back(model);
				}

				builder::ents_input ents{};
				ents.world_tags = world_tags;
				std::vector<unsigned short> cmodel_shape(asset->numSubModels, 0xFFFF);
				std::vector<unsigned short> trigger_shape(trigger_models.size(), 0xFFFF);
				auto flat_triangles = 0u;

				for (auto m = 1u; m < asset->numSubModels; m++)
				{
					if (model_classname[m] != "script_brushmodel")
					{
						continue;
					}

					builder::ents_shape shape{};
					std::uint32_t shape_contents = 0;
					surface_vote vote{};
					for (const auto b : brushes_of[m])
					{
						const auto& brush = info.brushes[b];
						const auto brush_contents = contents(brush.contents, stats);
						if (!brush_contents)
						{
							continue;
						}
						solid s{};
						if (!brush_solid(brush, s))
						{
							ZONETOOL_FATAL("clipmap: brush %d of brush model %u has no closed hull", b, m);
						}
						vote.add(s);
						shape_contents |= brush_contents;
						shape.convexes.push_back(to_polytope(s.hull));
					}
					for (const auto p : partitions_of[m])
					{
						const auto& clip_material = info.materials[partition_material[p]];
						const auto tri_contents = contents(clip_material.contentFlags, stats);
						if (!tri_contents)
						{
							continue;
						}
						shape_contents |= tri_contents;
						const auto& partition = asset->partitions[p];
						for (auto t = 0; t < partition.triCount; t++)
						{
							vec3 corners[3];
							triangle(partition.firstTri + t, corners);
							convex::hull flat{};
							flat.vertices = {corners[0], corners[1], corners[2]};
							vote.add(clip_material.surfaceFlags, face_area(flat, {{}, {0, 1, 2}}));
							shape.convexes.push_back(triangle_polytope(corners[0], corners[1], corners[2]));
							flat_triangles++;
						}
					}
					if (shape.convexes.empty())
					{
						continue;
					}

					const auto flags = surface_flags(vote.winner(), stats);
					shape.contents = static_cast<int>(shape_contents);
					shape.entity_contents = shape_contents;
					shape.material_crc = material_crc(flags);
					shape.user_data = user_data_brush | flags;
					shape.name = name + ":brushmodel " + std::to_string(m);
					cmodel_shape[m] = static_cast<unsigned short>(ents.shapes.size());
					ents.shapes.push_back(std::move(shape));
				}

				for (const auto& clip : joined_clips)
				{
					for (auto convex : ents.shapes[cmodel_shape[clip.part]].convexes)
					{
						for (auto& vertex : convex.verts)
						{
							for (auto i = 0; i < 3; i++)
							{
								vertex[i] += clip.offset[i];
							}
						}
						for (auto& face : convex.faces)
						{
							face.plane[3] += face.plane[0] * clip.offset[0] + face.plane[1] * clip.offset[1] + face.plane[2] * clip.offset[2];
						}
						ents.shapes[cmodel_shape[clip.model]].convexes.push_back(std::move(convex));
					}
				}

				for (auto t = 0u; t < trigger_models.size(); t++)
				{
					builder::ents_shape shape{};
					const auto& model = trigger_models[t];
					for (auto h = 0; h < model.hullCount; h++)
					{
						convex::hull hull{};
						if (!trigger_hull_solid(trigger_hulls[model.firstHull + h], trigger_slabs.data(), hull))
						{
							ZONETOOL_WARNING("clipmap: hull %d of trigger %u has no closed shape; left out", model.firstHull + h, t);
							continue;
						}
						shape.convexes.push_back(to_polytope(hull));
					}
					if (shape.convexes.empty())
					{
						continue;
					}
					shape.contents = static_cast<int>(ents_trigger_contents);
					shape.entity_contents = ents_trigger_contents;
					shape.user_data = ents_trigger_user_data;
					shape.name = name + ":trigger " + std::to_string(t);
					trigger_shape[t] = static_cast<unsigned short>(ents.shapes.size());
					ents.shapes.push_back(std::move(shape));
				}

				builder::ents_tag_merge merge{};
				const auto ents_blob = builder::build_ents_shape_list(ents, &merge);
				if (ents_blob.empty())
				{
					ZONETOOL_FATAL("clipmap: the entity shapes could not be built");
				}

				auto* trigger_physics = dummy_physics_asset(trigger_physics_asset, "triggermodeldummy", allocator);
				auto* brushmodel_physics = dummy_physics_asset(brushmodel_physics_asset, "scriptbrushmodeldummy", allocator);

				auto* mapents = allocator.allocate<zonetool::iw7::MapEnts>();
				mapents->name = allocator.duplicate_string(name);

				auto shaped_brushmodels = 0u, shaped_triggers = 0u, volumes = 0u;
				auto entity_string = edit_entities(source_string,
					[&](const std::string& classname, const std::string& model) -> entity_edit
				{
					if (model.size() < 2)
					{
						return {};
					}
					const auto index = std::strtoul(model.data() + 1, nullptr, 10);
					if (model[0] == '?' && index < trigger_shape.size())
					{
						if (trigger_shape[index] == 0xFFFF)
						{
							return {};
						}
						shaped_triggers++;
						return {{}, trigger_physics_asset};
					}
					if (model[0] == '*' && index < asset->numSubModels)
					{
						if (volume_trigger[index] >= 0)
						{
							volumes++;
							shaped_triggers++;
							return {"?" + std::to_string(volume_trigger[index]), trigger_physics_asset};
						}
						if (cmodel_shape[index] != 0xFFFF)
						{
							shaped_brushmodels++;
							return {{}, brushmodel_physics_asset};
						}
					}
					return {};
				});
				auto entities = map_entities::parse(entity_string);
				{
					std::vector<map_entities::entity> render_volumes;
					for (auto i = 0u; i < entities.size(); i++)
					{
						const auto* classname = entities[i].get("classname");
						if (classname && ((i == 0 && *classname == "worldspawn") || classname->starts_with("volume_")))
						{
							render_volumes.push_back(entities[i]);
						}
					}
					const auto volumes_text = map_entities::write(render_volumes);
					filesystem::file file(name.substr(0, name.rfind('.')) + "_bo3_volumes.ents");
					file.open("wb");
					file.write(volumes_text.data(), volumes_text.size(), 1);
					file.close();
				}
				{
					std::vector<map_entities::entity> more_objects;
					for (auto& e : entities)
					{
						const auto spawns = map::auto_run_scene(e);
						if (spawns.empty())
						{
							continue;
						}
						const auto origin = e.get("origin") ? *e.get("origin") : "0 0 0"s;
						const auto angles = e.get("angles") ? *e.get("angles") : "0 0 0"s;
						std::vector<map_entities::entity> fxanims;
						for (const auto& spawn : spawns)
						{
							auto& fxanim = fxanims.emplace_back();
							fxanim.keys.push_back({ "classname", "script_model" });
							fxanim.keys.push_back({ "model", xmodel::iw7_name(spawn.model->name) });
							fxanim.keys.push_back({ "targetname", xanim::has_root_motion(spawn.anim) ? "t7_fxanim_moving" : "t7_fxanim" });
							fxanim.keys.push_back({ "script_noteworthy", spawn.anim->name });
							fxanim.keys.push_back({ "origin", origin });
							fxanim.keys.push_back({ "angles", angles });
							if (spawn.delay_min > 0.0f)
							{
								fxanim.keys.push_back({ "script_delay_min", std::format("{:g}", spawn.delay_min) });
							}
							if (spawn.delay_max > spawn.delay_min)
							{
								fxanim.keys.push_back({ "script_delay_max", std::format("{:g}", spawn.delay_max) });
							}
						}
						e = std::move(fxanims.front());
						std::move(fxanims.begin() + 1, fxanims.end(), std::back_inserter(more_objects));
					}
					if (!more_objects.empty())
					{
						ZONETOOL_INFO("clipmap: %zu more script_models for the auto-run scenes with more than one object", more_objects.size());
					}
					std::ranges::move(more_objects, std::back_inserter(entities));
				}
				map_logic::convert_entities(entities);
				map_entities::keep_spawnable(entities);
				const auto dynents = map::placed_dynents();
				for (const auto* def : dynents.jointed)
				{
					entities.push_back(jointed_prop(*def));
				}
				{
					auto resolved_destructibles = 0u;
					for (auto& e : entities)
					{
						const auto* model = e.get("model");
						const auto* script = e.get("script");
						if (!model || model->empty() || (*model)[0] == '*' || (*model)[0] == '?'
							|| find_asset<XModel>(ASSET_TYPE_XMODEL, model->data()))
						{
							continue;
						}
						constexpr std::string_view prefix = "destructibledef/";
						if (!script || !script->starts_with(prefix))
						{
							continue;
						}
						if (const auto* def = find_asset<DestructibleDef>(ASSET_TYPE_DESTRUCTIBLEDEF, script->substr(prefix.size()).data());
							def && def->model && def->model->name)
						{
							e.set("model", xmodel::iw7_name(def->model->name));
							resolved_destructibles++;
						}
					}
					if (resolved_destructibles)
					{
						ZONETOOL_INFO("clipmap: %u destructible entities resolved to their DestructibleDef intact model", resolved_destructibles);
					}
					const auto initial_count = entities.size();
					auto attached_companions = 0u;
					for (std::size_t idx = 0; idx < initial_count; idx++)
					{
						const auto& e = entities[idx];
						const auto* model = e.get("model");
						const auto* origin = e.get("origin");
						if (!e.is("classname", "script_model") || !model || !origin)
						{
							continue;
						}
						const auto companions = map::supercar_companions(*model);
						if (companions.empty())
						{
							continue;
						}
						const auto origin_val = *origin;
						const auto has_angles = e.get("angles") != nullptr;
						const auto angles_val = has_angles ? *e.get("angles") : std::string{};
						for (const auto& cname : companions)
						{
							if (!find_asset<XModel>(ASSET_TYPE_XMODEL, cname.data()))
							{
								continue;
							}
							map_entities::entity comp{};
							comp.keys.push_back({ "classname", "script_model" });
							comp.keys.push_back({ "model", xmodel::iw7_name(cname.data()) });
							comp.keys.push_back({ "origin", origin_val });
							if (has_angles)
							{
								comp.keys.push_back({ "angles", angles_val });
							}
							comp.keys.push_back({ "targetname", "supercar_part" });
							entities.push_back(std::move(comp));
							attached_companions++;
						}
					}
					if (attached_companions)
					{
						ZONETOOL_INFO("clipmap: %u supercar companion script_models attached", attached_companions);
					}
				}
				std::vector<zombies_ents::scriptable> map_scriptables;
				if (map::zombies_map(asset->name))
				{
					map_scriptables = zombies_ents::convert(entities, map::t7_map_name(asset->name));
					for (const auto& scriptable : map_scriptables)
					{
						map::reference_stock_asset("scriptable", scriptable.size->def);
					}
				}
				else
				{
					for (auto& e : entities)
					{
						const auto* type = e.get("script_type");
						if (!e.is("classname", "script_struct") || !type || !type->starts_with("mp_")
							|| (type->find("_spawn") == std::string::npos && *type != "mp_global_intermission"))
						{
							continue;
						}
						const auto classname = *type;
						std::erase_if(e.keys, [](const map_entities::key_value& kv) { return kv.key == "classname" || kv.key == "script_type"; });
						e.keys.insert(e.keys.begin(), { "classname", classname });
					}
					map_entities::convert_game_modes(entities, trigger_models, trigger_hulls);
				}
				for (auto& e : entities)
				{
					const auto rotation_time = std::ranges::find(e.keys, "script_float", &map_entities::key_value::key);
					if (rotation_time != e.keys.end() && e.is("targetname", "rotating_object"))
					{
						rotation_time->key = "script_duration"; // script_float has no token
					}
				}
				{
					std::string table = "classname,origin,targetname,key,value\n"; // keys IW7 script has no token for are dropped at load: values go to <map>_bo3_keys.csv
					std::map<std::string, unsigned int> moved;
					for (auto& e : entities)
					{
						const auto field = [&](const char* key)
						{
							const auto* v = e.get(key);
							return v ? *v : std::string{};
						};
						const auto where = field("classname") + "," + field("origin") + "," + field("targetname") + ",";
						std::erase_if(e.keys, [&](const map_entities::key_value& kv)
						{
							if (!kv.quoted || iw7_script_context().token_id(utils::string::to_lower(kv.key)) != 0)
							{
								return false;
							}
							table += where + kv.key + "," + kv.value + "\n";
							moved[kv.key]++;
							return true;
						});
					}
					if (!moved.empty())
					{
						const auto table_path = name.substr(0, name.rfind('.')) + "_bo3_keys.csv";
						filesystem::file file(table_path);
						file.open("wb");
						file.write(table.data(), table.size(), 1);
						file.close();
						std::string summary;
						for (const auto& [key, count] : moved)
						{
							summary += utils::string::va(" %s %u", key.data(), count);
						}
						ZONETOOL_INFO("map_ents: keys IW7 has no script token for moved to %s:%s", table_path.data(), summary.data());
					}
				}
				entity_string = map_entities::write(entities);
				if (!map::zombies_map(asset->name))
				{
					entity_string = zonetool::iw7::map_ents_builder::make_spawn_list(entity_string, mapents->spawnList, allocator);
				}
				mapents->entityString = allocator.duplicate_string(entity_string);
				mapents->numEntityChars = static_cast<int>(entity_string.size()) + 1;

				mapents->trigger.count = static_cast<unsigned int>(trigger_models.size());
				mapents->trigger.models = allocator.allocate_array<zonetool::iw7::TriggerModel>(trigger_models.size());
				for (auto t = 0u; t < trigger_models.size(); t++)
				{
					mapents->trigger.models[t] = trigger_models[t];
					mapents->trigger.models[t].physicsAsset = trigger_shape[t] != 0xFFFF ? trigger_physics : nullptr;
					mapents->trigger.models[t].physicsShapeOverrideIdx = trigger_shape[t];
				}
				mapents->trigger.hullCount = static_cast<unsigned int>(trigger_hulls.size());
				mapents->trigger.hulls = allocator.allocate_array<zonetool::iw7::TriggerHull>(trigger_hulls.size());
				std::memcpy(mapents->trigger.hulls, trigger_hulls.data(), trigger_hulls.size() * sizeof(zonetool::iw7::TriggerHull));
				mapents->trigger.slabCount = static_cast<unsigned int>(trigger_slabs.size());
				mapents->trigger.slabs = allocator.allocate_array<zonetool::iw7::TriggerSlab>(trigger_slabs.size());
				std::memcpy(mapents->trigger.slabs, trigger_slabs.data(), trigger_slabs.size() * sizeof(zonetool::iw7::TriggerSlab));

				std::vector<client_trigger> client_triggers;
				for (const auto& [model, zone] : sound_rooms::find_triggers(source_entities))
				{
					if (model < source_triggers.count && trigger_models[model].hullCount)
					{
						const auto hulls = trigger_hulls.begin() + trigger_models[model].firstHull;
						client_triggers.push_back({zonetool::iw7::CLIENT_TRIGGER_AUDIO, zone, {hulls, hulls + trigger_models[model].hullCount}});
					}
				}
				for (const auto& zone : exposure_zones::current().zones)
				{
					client_triggers.push_back({zonetool::iw7::CLIENT_TRIGGER_VISIONSET, exposure_zones::vision_name(map::map_name(asset->name), zone.level), {make_zone_hull(zone)}});
				}
				ZONETOOL_INFO("clipmap: %zu client triggers, %zu of them for exposure", client_triggers.size(), exposure_zones::current().zones.size());
				write_client_triggers(client_triggers, trigger_slabs, mapents->clientTrigger, allocator);

				mapents->havokEntsShapeData = copy_blob(ents_blob, allocator);
				mapents->havokEntsShapeDataSize = static_cast<unsigned int>(ents_blob.size());

				auto* planes = allocator.allocate_array<zonetool::iw7::cplane_s>(info.planeCount);
				for (auto i = 0; i < info.planeCount; i++)
				{
					std::memcpy(planes[i].normal, info.planes[i].normal, sizeof(planes[i].normal));
					planes[i].dist = info.planes[i].dist;
					planes[i].type = info.planes[i].type;
				}

				auto* model_info = allocator.allocate<zonetool::iw7::ClipInfo>();
				model_info->planeCount = info.planeCount;
				model_info->planes = planes;

				mapents->numSubModels = asset->numSubModels;
				mapents->cmodels = allocator.allocate_array<zonetool::iw7::cmodel_t>(asset->numSubModels);
				for (auto m = 0u; m < asset->numSubModels; m++)
				{
					const auto& src = asset->cmodels[m];
					auto& dst = mapents->cmodels[m];
					for (auto k = 0; k < 3; k++)
					{
						dst.bounds.midPoint[k] = (src.mins[k] + src.maxs[k]) * 0.5f;
						dst.bounds.halfSize[k] = (src.maxs[k] - src.mins[k]) * 0.5f;
					}
					dst.radius = src.radius;
					dst.info = model_info;
					dst.physicsShapeOverrideIdx = m == 0 ? 0 : cmodel_shape[m];
					dst.physicsAsset = cmodel_shape[m] != 0xFFFF && m != 0 ? brushmodel_physics : nullptr;
					dst.navObstacleIdx = m == 0 ? 0 : 0xFFFF;
					dst.edgeFirstIndex = 0;
				}
				for (const auto& clip : joined_clips)
				{
					auto& bounds = mapents->cmodels[clip.model].bounds;
					const auto& part = mapents->cmodels[clip.part].bounds;
					vec3 corner{};
					for (auto i = 0; i < 3; i++)
					{
						const auto mins = std::min(bounds.midPoint[i] - bounds.halfSize[i], part.midPoint[i] + clip.offset[i] - part.halfSize[i]);
						const auto maxs = std::max(bounds.midPoint[i] + bounds.halfSize[i], part.midPoint[i] + clip.offset[i] + part.halfSize[i]);
						bounds.midPoint[i] = (mins + maxs) * 0.5f;
						bounds.halfSize[i] = (maxs - mins) * 0.5f;
						corner[i] = std::max(std::abs(mins), std::abs(maxs));
					}
					mapents->cmodels[clip.model].radius = std::hypot(corner[0], corner[1], corner[2]);
				}

				constexpr auto reserved_dynents = map::reserved_dynents;
				constexpr unsigned int runtime_scriptables = 500;
				const auto dynent_count = static_cast<unsigned short>(reserved_dynents + dynents.props.size());
				mapents->dynEntCount[0] = dynent_count;
				mapents->dynEntCount[1] = 0;
				mapents->dynEntCountTotal = dynent_count;
				mapents->dynEntDefList[0] = allocator.allocate_array<zonetool::iw7::DynEntityDef>(dynent_count);
				mapents->dynEntPoseList[0][0] = allocator.allocate_array<zonetool::iw7::DynEntityPose>(dynent_count);
				mapents->dynEntPoseList[1][0] = allocator.allocate_array<zonetool::iw7::DynEntityPose>(dynent_count);
				mapents->dynEntClientList[0][0] = allocator.allocate_array<zonetool::iw7::DynEntityClient>(dynent_count);
				mapents->dynEntClientList[1][0] = allocator.allocate_array<zonetool::iw7::DynEntityClient>(dynent_count);
				for (auto i = 0; i < reserved_dynents; i++)
				{
					auto& dyn = mapents->dynEntDefList[0][i];
					dyn.type = zonetool::iw7::DYNENT_TYPE_SCRIPTABLEINST;
					dyn.instanceIndex = static_cast<short>(runtime_scriptables);
					dyn.unk4 = static_cast<short>(i);
					dyn.spawnActive = true;
					dyn.unk5 = 4;
					dyn.unk6 = 0x666;
					dyn.spawnEnabled = true;
				}
				for (auto i = 0u; i < dynents.props.size(); i++)
				{
					convert_prop(*dynents.props[i], mapents, reserved_dynents + i, allocator);
				}
				report_dynents(asset, dynents);
				mapents->dynEntGlobalIdList[0] = allocator.allocate_array<zonetool::iw7::DynEntityGlobalId>(dynent_count);
				mapents->dynEntGlobalIdList[1] = allocator.allocate_array<zonetool::iw7::DynEntityGlobalId>(dynent_count);
				for (auto i = 0u; i < dynent_count; i++)
				{
					mapents->dynEntGlobalIdList[0][i] = {0, i};
					mapents->dynEntGlobalIdList[1][i] = {1, i};
				}
				std::fill_n(&mapents->dynEntPhysicsSetupHead[0][0], 4, static_cast<unsigned short>(0xFFFF));
				std::fill_n(&mapents->dynEntPhysicsSetupTail[0][0], 4, static_cast<unsigned short>(0xFFFF));

				auto& scriptables = mapents->scriptableMapEnts;
				const auto scriptable_count = runtime_scriptables + static_cast<unsigned int>(map_scriptables.size());
				scriptables.totalInstanceCount = scriptable_count;
				scriptables.runtimeInstanceCount = runtime_scriptables;
				scriptables.reservedInstanceCount = scriptable_count;
				scriptables.instances = allocator.allocate_array<zonetool::iw7::ScriptableInstance>(scriptable_count);
				auto server_parts = 0u, client_parts = 0u;
				for (auto i = 0u; i < map_scriptables.size(); i++)
				{
					convert_scriptable(map_scriptables[i], scriptables.instances[runtime_scriptables + i], server_parts, client_parts, allocator);
					scriptables.ffMemCost += static_cast<int>(map_scriptables[i].size->memory);
				}
				server_parts = std::max(server_parts, runtime_scriptables);
				client_parts = std::max(client_parts, runtime_scriptables);
				scriptables.runtimeData.partRuntimeCount = static_cast<int>(server_parts);
				scriptables.runtimeData.partRuntime = allocator.allocate_array<zonetool::iw7::ScriptablePartRuntime>(server_parts);
				scriptables.runtimeData.partRuntimeLocalClientCount = static_cast<int>(client_parts);
				scriptables.runtimeData.partRuntimeLocalClient[0] = allocator.allocate_array<zonetool::iw7::ScriptablePartRuntime>(client_parts);
				scriptables.runtimeData.partRuntimeLocalClient[1] = allocator.allocate_array<zonetool::iw7::ScriptablePartRuntime>(client_parts);
				for (auto i = 0; i < 2; i++)
				{
					scriptables.reservedDynents[i].numReservedDynents = reserved_dynents;
					scriptables.reservedDynents[i].reservedDynents = allocator.allocate_array<zonetool::iw7::ScriptableReservedDynent>(reserved_dynents);
				}

				auto* clip = allocator.allocate<zonetool::iw7::clipMap_t>();
				clip->name = allocator.duplicate_string(name);
				clip->info.planeCount = info.planeCount;
				clip->info.planes = planes;
				clip->pInfo = &clip->info;

				std::unordered_map<const XModel*, zonetool::iw7::XModel*> model_stubs;
				const auto kept_static_models = asset->numStaticModels - baked_count;
				clip->numStaticModels = kept_static_models;
				clip->staticModelList = allocator.allocate_array<zonetool::iw7::cStaticModel_s>(kept_static_models);
				clip->staticModelCollisionModelList.numModels = kept_static_models;
				clip->staticModelCollisionModelList.staticModelIndex = allocator.allocate_array<int>(kept_static_models);
				for (auto i = 0u, k = 0u; i < asset->numStaticModels; i++)
				{
					if (baked_static_model[i])
					{
						continue;
					}
					const auto& src = asset->staticModelList[i];
					auto& dst = clip->staticModelList[k];
					auto& stub = model_stubs[src.xmodel];
					if (!stub)
					{
						stub = model_reference(src.xmodel, allocator);
						if (collision_only.contains(src.xmodel))
						{
							stub->name = allocator.duplicate_string(xmodel::collision_name(src.xmodel));
						}
					}
					dst.xmodel = stub;
					std::memcpy(dst.origin, src.origin, sizeof(dst.origin));
					std::memcpy(dst.invScaledAxis, src.invScaledAxis, sizeof(dst.invScaledAxis));
					clip->staticModelCollisionModelList.staticModelIndex[k] = static_cast<int>(k);
					k++;
				}

				clip->mapEnts = mapents;

				clip->stageCount = 1;
				clip->stages = allocator.allocate<zonetool::iw7::Stage>();
				clip->stages->name = "stage 0";
				clip->stages->triggerIndex = 1024;
				clip->stages->sunPrimaryLightIndex = 1;
				clip->stages->luminanceScale = 0.001f;
				clip->stages->entityUID = 0x18D63BD6; // "stage 0"

				for (auto k = 0; k < 3; k++)
				{
					clip->broadphaseMin[k] = -131072.0f;
					clip->broadphaseMax[k] = 131072.0f;
				}

				clip->havokWorldShapeData = copy_blob(world_blob, allocator);
				clip->havokWorldShapeDataSize = static_cast<unsigned int>(world_blob.size());
				clip->checksum = asset->checksum;

				surface_parms::report(stats, "clipmap");

				ZONETOOL_INFO("clipmap \"%s\": %zu world tags; %u static models (%zu models); %u brush models (%u with a shape, "
					"%u flat trisoup triangles), %u info_volumes as trigger models, %zu trigger models (%zu hulls, %zu slabs); "
					"entity tags %zu (%zu from the world table, %zu new)", name.data(), world_tags.size(), clip->numStaticModels,
					model_stubs.size(), asset->numSubModels - 1, shaped_brushmodels, flat_triangles, volumes, trigger_models.size(),
					trigger_hulls.size(), trigger_slabs.size(), merge.total, merge.prefix, merge.appended);
				for (const auto& [value, count] : contents_hist)
				{
					if (count)
					{
						ZONETOOL_INFO("clipmap: %6u world brushes with contents 0x%08X", count, value);
					}
				}

				zonetool::iw7::physics_asset::dump(trigger_physics);
				zonetool::iw7::physics_asset::dump(brushmodel_physics);
				zonetool::iw7::map_ents::dump(mapents);
				zonetool::iw7::clip_map::dump(clip);
			}
		}
	}
}
