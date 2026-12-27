#include <std_include.hpp>
#include <timing.hpp>

#include "../include.hpp"
#include "clipmap.hpp"
#include "particle_system.hpp"
#include "xmodel.hpp"

#include <iw7/assets/clipmap.hpp>
#include <iw7/assets/mapents.hpp>
#include <iw7/common/clip_collision.hpp>
#include <iw7/common/havok_builder.hpp>
#include <iw7/common/map_ents_builder.hpp>
#include <iw7/common/navpower_builder.hpp>

#include <xsk/gsc/engine/h1.hpp>

namespace zonetool::h1
{
	namespace converter::iw7
	{
		namespace clip_map
		{
			namespace
			{
				namespace target = zonetool::iw7;
				namespace shared = zonetool::iw7::clip_collision;
				namespace builder = zonetool::iw7::havok::builder;
				namespace map_ents_builder = zonetool::iw7::map_ents_builder;

				constexpr unsigned short reserved_dynents = 64;

				target::XModel* model_reference(const char* name, utils::memory::allocator& allocator)
				{
					const auto reference = allocator.manual_allocate<target::XModel>(sizeof(const char*));
					reference->name = name;
					return reference;
				}

				shared::bounds to_bounds(const Bounds& bounds)
				{
					shared::bounds result{};
					std::memcpy(result.mid_point, bounds.midPoint, sizeof(result.mid_point));
					std::memcpy(result.half_size, bounds.halfSize, sizeof(result.half_size));
					return result;
				}

				shared::source make_source(clipMap_t* clipmap)
				{
					shared::source result{};
					const auto& info = clipmap->info;

					result.name = clipmap->name ? clipmap->name : "";
					result.static_model_count = info.sCollisionData.numStaticModels;
					result.trigger_model_count = clipmap->mapEnts ? clipmap->mapEnts->trigger.count : 0u;

					for (auto i = 0u; info.materials && i < info.numMaterials; i++)
					{
						const auto& material = info.materials[i];
						result.materials.push_back({material.name ? material.name : "?", material.surfaceFlags, material.contents,
							static_cast<std::uint32_t>(xmodel::convert_surface_flags(material.surfaceFlags))});
					}

					const auto& brushes = info.bCollisionData;
					for (auto b = 0u; brushes.brushes && brushes.brushBounds && b < brushes.numBrushes; b++)
					{
						const auto& brush = brushes.brushes[b];

						shared::source_brush out{};
						out.bounds = to_bounds(brushes.brushBounds[b]);
						out.contents = brushes.brushContents ? brushes.brushContents[b] : 0;
						out.glass_piece_index = brush.glassPieceIndex;
						std::memcpy(out.axial_material, brush.axialMaterialNum, sizeof(out.axial_material));

						for (auto i = 0; brush.sides && i < brush.numsides; i++)
						{
							const auto& side = brush.sides[i];
							if (!info.planes || side.planeIndex >= static_cast<unsigned int>(info.planeCount))
							{
								continue;
							}

							const auto& plane = info.planes[side.planeIndex];
							shared::source_brush_side out_side{};
							std::memcpy(out_side.plane.normal, plane.normal, sizeof(out_side.plane.normal));
							out_side.plane.dist = plane.dist;
							out_side.material = side.materialNum;
							out.sides.push_back(out_side);
						}

						result.brushes.emplace_back(std::move(out));
					}

					const auto& tree = info.bCollisionTree;
					for (auto i = 0u; tree.leafbrushNodes && i < tree.leafbrushNodesCount; i++)
					{
						const auto& node = tree.leafbrushNodes[i];

						shared::source_leafbrush_node out{};
						out.leaf_brush_count = node.leafBrushCount;
						if (node.leafBrushCount > 0)
						{
							out.brushes = node.data.leaf.brushes;
						}
						else
						{
							out.child_offset[0] = node.data.children.childOffset[0];
							out.child_offset[1] = node.data.children.childOffset[1];
						}
						result.leafbrush_nodes.push_back(out);
					}

					for (auto i = 0; info.pCollisionTree.aabbTrees && i < info.pCollisionTree.aabbTreeCount; i++)
					{
						const auto& aabb = info.pCollisionTree.aabbTrees[i];
						result.aabb_trees.push_back({aabb.materialIndex, aabb.childCount, aabb.u.firstChildIndex});
					}

					const auto& patches = info.pCollisionData;
					if (patches.partitions && patches.triIndices && patches.verts && patches.triCount > 0 && patches.vertCount > 0)
					{
						for (auto i = 0; i < patches.partitionCount; i++)
						{
							const auto& partition = patches.partitions[i];
							result.partitions.push_back({partition.triCount, partition.firstTri, partition.firstVertSegment});
						}

						result.tri_indices.assign(patches.triIndices, patches.triIndices + patches.triCount * 3);
						for (auto i = 0u; i < patches.vertCount; i++)
						{
							result.verts.push_back({patches.verts[i][0], patches.verts[i][1], patches.verts[i][2]});
						}
					}

					for (auto i = 0u; clipmap->cmodels && i < clipmap->numSubModels; i++)
					{
						const auto& cmodel = clipmap->cmodels[i];

						shared::source_cmodel out{};
						out.bounds = to_bounds(cmodel.bounds);
						out.leaf_bounds = to_bounds(cmodel.leaf.bounds);
						out.radius = cmodel.radius;
						out.leaf_brush_node = cmodel.leaf.leafBrushNode;
						out.first_coll_aabb = cmodel.leaf.firstCollAabbIndex;
						out.coll_aabb_count = cmodel.leaf.collAabbCount;
						out.brush_contents = cmodel.leaf.brushContents;
						result.cmodels.push_back(out);
					}

					return result;
				}

				void convert_map_triggers(const MapTriggers& source, target::MapTriggers& destination, utils::memory::allocator& allocator)
				{
					destination.count = source.count;
					destination.models = allocator.allocate_array<target::TriggerModel>(source.count);
					for (auto i = 0u; i < source.count; i++)
					{
						destination.models[i].contents = source.models[i].contents;
						destination.models[i].hullCount = source.models[i].hullCount;
						destination.models[i].firstHull = source.models[i].firstHull;
						destination.models[i].physicsShapeOverrideIdx = 0xFFFF;
					}

					static_assert(sizeof(target::TriggerHull) == sizeof(TriggerHull));
					static_assert(sizeof(target::TriggerSlab) == sizeof(TriggerSlab));

					destination.hullCount = source.hullCount;
					destination.hulls = reinterpret_cast<target::TriggerHull*>(source.hulls);
					destination.slabCount = source.slabCount;
					destination.slabs = reinterpret_cast<target::TriggerSlab*>(source.slabs);
				}

				const xsk::gsc::h1::context& h1_tokens()
				{
					static const auto context = []
					{
						auto result = std::make_unique<xsk::gsc::h1::context>(xsk::gsc::instance::server);
						result->init(xsk::gsc::build::prod, {});
						return result;
					}();
					return *context;
				}

				std::string decode_entity_keys(const std::string& source)
				{
					static const std::regex line_expr(R"entity(^\s*(\d+)(\s+"[^"]*"\s*)$)entity");
					static const std::regex literal_expr(R"entity(^\s*0\s+("[^"]*"\s+"[^"]*"\s*)$)entity");

					std::string result;
					result.reserve(source.size());
					for (const auto& line : utils::string::split(source, '\n'))
					{
						std::smatch match{};
						if (std::regex_match(line, match, literal_expr))
						{
							result.append(match[1].str());
							result.push_back('\n');
							continue;
						}
						if (std::regex_match(line, match, line_expr))
						{
							const auto name = h1_tokens().token_name(static_cast<std::uint32_t>(std::stoul(match[1].str())));
							if (!name.starts_with("_id_"))
							{
								result.append(std::format("\"{}\"{}\n", name, match[2].str()));
								continue;
							}
						}

						result.append(line);
						result.push_back('\n');
					}

					return result;
				}

				std::vector<std::string> g_scriptable_anims;
				std::unordered_map<std::string, std::vector<scriptable_anim_notetrack>> g_scriptable_anim_notetracks;
				std::vector<scriptable_flicker> g_scriptable_flickers;
				std::optional<float> g_playable_eye_z;

				void collect_scriptable_notetracks(const std::string& anim, const ScriptableDef* def)
				{
					if (!def || !def->notetracks || !def->notetrackCount)
					{
						return;
					}

					auto& list = g_scriptable_anim_notetracks[anim];
					for (unsigned char n = 0; n < def->notetrackCount; n++)
					{
						const auto& nt = def->notetracks[n];
						const auto* nt_name = SL_ConvertToString(nt.name);
						if (!nt_name || !*nt_name)
						{
							continue;
						}

						scriptable_anim_notetrack entry{};
						entry.notetrack = nt_name;
						if (nt.type == SCRIPTABLE_NT_FX)
						{
							auto* fx = nt.data.playFx.handle;
							const auto* tag = SL_ConvertToString(nt.data.playFx.tagName);
							if (!fx || !fx->name || !*fx->name || !tag || !*tag)
							{
								continue;
							}
							if (!fx->elemDefs)
							{
								if (auto* full = db_find_x_asset_header_safe(ASSET_TYPE_FX, fx->name).fx)
								{
									fx = full;
								}
							}
							particle_system::dump(fx);
							entry.is_sound = false;
							entry.asset_name = fx->name;
							entry.tag_name = tag;
						}
						else if (nt.type == SCRIPTABLE_NT_SOUND)
						{
							const auto* alias = nt.data.playSound.alias;
							if (!alias || !alias->aliasName || !*alias->aliasName)
							{
								continue;
							}
							entry.is_sound = true;
							entry.asset_name = alias->aliasName;
						}
						else
						{
							continue;
						}

						if (std::ranges::find(list, entry) == list.end())
						{
							list.push_back(std::move(entry));
						}
					}
				}

				std::string find_scriptable_idle_anim(const ScriptableDef* def)
				{
					if (!def || !def->parts)
					{
						return {};
					}
					for (unsigned char p = 0; p < def->partCount; p++)
					{
						const auto& part = def->parts[p];
						if (!part.states || part.stateCount == 0)
						{
							continue;
						}
						const auto& state = part.states[0];
						for (unsigned char e = 0; e < state.onEnterEventCount; e++)
						{
							const auto& ev = state.onEnterEvents[e];
							if (ev.type == SCRIPTABLE_EVENT_ANIMATION && ev.data.playAnim.animName && *ev.data.playAnim.animName)
							{
								return ev.data.playAnim.animName;
							}
						}
					}
					return {};
				}

				float light_luminance(const float* color)
				{
					return 0.2126f * color[0] + 0.7152f * color[1] + 0.0722f * color[2]; // SP_light (0x1404003E0)
				}

				const XModel* scriptable_model(const ScriptableInstance& instance)
				{
					const auto* model = instance.currentModel ? instance.currentModel : (instance.def ? instance.def->baseModel : nullptr);
					return model && model->name && *model->name ? model : nullptr;
				}

				const ScriptablePartDef* find_flicker_part(const ScriptableInstance& instance)
				{
					const auto* def = instance.def;
					if (!def || !def->parts || !scriptable_model(instance) || !find_scriptable_idle_anim(def).empty())
					{
						return nullptr;
					}

					for (unsigned char p = 0; p < def->partCount; p++)
					{
						const auto& part = def->parts[p];
						if (!part.states || !part.stateCount)
						{
							continue;
						}

						const auto& initial = part.states[0]; // ScriptableSv_InitServerInstances (0x1403EB6C7)
						if (std::any_of(initial.onEnterEvents, initial.onEnterEvents + initial.onEnterEventCount,
							[](const ScriptableEventDef& event) { return event.type == SCRIPTABLE_EVENT_STATECHANGE; }))
						{
							return &part;
						}
					}

					return nullptr;
				}

				unsigned int event_light_index(const ScriptableInstance& instance, const ScriptableEventLightSettingsDef& light)
				{
					unsigned int index{};
					if (!(light.flags & SCRIPTABLE_LIGHT_SETTINGS_TARGET_LIGHTS) && instance.eventConstantsBuf
						&& light.lightIndexConstIndex + sizeof(index) <= instance.def->eventConstantsSize)
					{
						std::memcpy(&index, instance.eventConstantsBuf + light.lightIndexConstIndex, sizeof(index));
					}
					return index;
				}

				unsigned int find_flicker_light(const ScriptableInstance& instance, const ScriptablePartDef& part, const unsigned int light_count)
				{
					for (unsigned char s = 0; s < part.stateCount; s++)
					{
						const auto& state = part.states[s];
						for (unsigned char e = 0; e < state.onEnterEventCount; e++)
						{
							const auto& event = state.onEnterEvents[e];
							if (event.type != SCRIPTABLE_EVENT_LIGHTSETTINGS)
							{
								continue;
							}

							const auto index = event_light_index(instance, event.data.lightSettings);
							if (index && index < light_count)
							{
								return index;
							}
						}
					}

					return 0;
				}

				scriptable_state convert_flicker_state(const ScriptableInstance& instance, const ScriptableStateDef& source,
					const unsigned int light_index, const float* light_color)
				{
					scriptable_state state{};
					for (unsigned char e = 0; e < source.onEnterEventCount; e++)
					{
						const auto& event = source.onEnterEvents[e];
						if (event.type == SCRIPTABLE_EVENT_MODEL && event.data.setModel.model && event.data.setModel.model->name)
						{
							state.model = event.data.setModel.model->name;
						}
						else if (event.type == SCRIPTABLE_EVENT_STATECHANGE)
						{
							const auto& change = event.data.stateChange;
							state.changes.push_back({change.targetIndex, change.delayMin, change.delayMax});
						}
						else if (event.type == SCRIPTABLE_EVENT_LIGHTSETTINGS)
						{
							const auto& light = event.data.lightSettings;
							const auto index = event_light_index(instance, light);
							if (!light_color || index != light_index)
							{
								ZONETOOL_WARNING("scriptable \"%s\": light event of state \"%s\" is not converted (light %u)",
									instance.def->name, SL_ConvertToString(source.name), index);
								continue;
							}

							auto scale = 1.0f;
							if (light.flags & SCRIPTABLE_LIGHT_SETTINGS_USE_COLOR)
							{
								const float color[3] = {light.color[0] / 255.0f, light.color[1] / 255.0f, light.color[2] / 255.0f};
								const auto base = light_luminance(light_color);
								scale = base > 0.0f ? light_luminance(color) / base : 0.0f;
								ZONETOOL_WARNING("scriptable \"%s\": state \"%s\" sets the light color, only its intensity is converted",
									instance.def->name, SL_ConvertToString(source.name));
							}

							if (light.radiusScaleMin != 655 || light.radiusScaleMax != 655) // 1.0 (0x1403E52EA)
							{
								ZONETOOL_WARNING("scriptable \"%s\": state \"%s\" radius scale is not converted", instance.def->name,
									SL_ConvertToString(source.name));
							}

							state.has_light = true;
							state.light_scale_min = light.intensityScaleMin * scale;
							state.light_scale_max = light.intensityScaleMax * scale;
							state.transition_min = light.transitionTimeMin;
							state.transition_max = light.transitionTimeMax;
							state.transition_until_change = (light.flags & SCRIPTABLE_LIGHT_SETTINGS_USE_STATE_TRANSITION_TIME) != 0;
						}
					}

					return state;
				}

				const scriptable_flicker& add_scriptable_flicker(const ScriptableInstance& instance, const ScriptablePartDef& part,
					const unsigned int light_index, const float* light_color)
				{
					scriptable_flicker flicker{};
					for (unsigned char s = 0; s < part.stateCount; s++)
					{
						flicker.states.push_back(convert_flicker_state(instance, part.states[s], light_index, light_color));
					}

					for (auto n = 0u;; n++)
					{
						flicker.targetname = n ? std::format("zt_flicker_{}_{}", instance.def->name, n) : std::format("zt_flicker_{}", instance.def->name);
						const auto existing = std::ranges::find(g_scriptable_flickers, flicker.targetname, &scriptable_flicker::targetname);
						if (existing == g_scriptable_flickers.end())
						{
							return g_scriptable_flickers.emplace_back(std::move(flicker));
						}

						if (existing->states == flicker.states)
						{
							return *existing;
						}
					}
				}

				std::string append_scriptable_models(const clipMap_t* clipmap)
				{
					std::string result;
					const auto& sm = clipmap->scriptableMapEnts;
					if (!sm.instances || !sm.instanceCount)
					{
						return result;
					}

					const auto* world = db_find_x_asset_header_safe(ASSET_TYPE_COMWORLD, clipmap->name).comWorld;
					const auto light_count = world ? world->primaryLightCount : 0u;
					std::set<unsigned int> lights;
					unsigned int converted = 0;
					for (unsigned int i = 0; i < sm.instanceCount; i++)
					{
						const auto& inst = sm.instances[i];
						const auto* model = scriptable_model(inst);
						if (!model)
						{
							continue;
						}
						particle_system::require_model(model->name);

						const auto anim = find_scriptable_idle_anim(inst.def);
						result.append("{\n");
						result.append("\"classname\" \"script_model\"\n");
						result.append(std::format("\"model\" \"{}\"\n", model->name));
						result.append(std::format("\"origin\" \"{} {} {}\"\n", inst.origin[0], inst.origin[1], inst.origin[2]));
						result.append(std::format("\"angles\" \"{} {} {}\"\n", inst.angles[0], inst.angles[1], inst.angles[2]));
						if (!anim.empty())
						{
							result.append(std::format("\"targetname\" \"zt_anim_{}\"\n", anim));
							if (std::ranges::find(g_scriptable_anims, anim) == g_scriptable_anims.end())
							{
								g_scriptable_anims.push_back(anim);
							}
							collect_scriptable_notetracks(anim, inst.def);
						}
						else if (const auto* part = find_flicker_part(inst))
						{
							const auto light_index = find_flicker_light(inst, *part, light_count);
							const auto* light_color = light_index ? world->primaryLights[light_index].color : nullptr;
							const auto& flicker = add_scriptable_flicker(inst, *part, light_index, light_color);
							for (const auto& state : flicker.states)
							{
								if (!state.model.empty())
								{
									particle_system::require_model(state.model.c_str());
								}
							}

							result.append(std::format("\"targetname\" \"{}\"\n", flicker.targetname));
							if (light_index)
							{
								result.append(std::format("\"target\" \"zt_light_{}\"\n", light_index));
								lights.insert(light_index);
							}
						}
						result.append("}\n");
						converted++;
					}

					for (const auto index : lights)
					{
						const auto& light = world->primaryLights[index];
						result.append("{\n");
						result.append("\"classname\" \"light\"\n");
						result.append(std::format("\"pl#\" \"{}\"\n", index));
						result.append(std::format("\"origin\" \"{} {} {}\"\n", light.origin[0], light.origin[1], light.origin[2]));
						result.append(std::format("\"targetname\" \"zt_light_{}\"\n", index));
						result.append("}\n");
					}

					ZONETOOL_INFO("mapents: converted %u/%u scriptable instances to script_model (%zu anims, %zu flickers, %zu lights)",
						converted, sm.instanceCount, g_scriptable_anims.size(), g_scriptable_flickers.size(), lights.size());
					return result;
				}

				std::string append_spawn_list(const SpawnPointRecordList& spawn_list)
				{
					std::string result;
					for (auto i = 0u; spawn_list.spawns && i < spawn_list.spawnsCount; i++)
					{
						const auto& spawn = spawn_list.spawns[i];
						const auto classname = SL_ConvertToString(spawn.name);
						if (!classname || !*classname)
						{
							continue;
						}

						result.append("{\n");
						result.append(std::format("\"classname\" \"{}\"\n", classname));
						result.append(std::format("\"origin\" \"{} {} {}\"\n", spawn.origin[0], spawn.origin[1], spawn.origin[2]));
						result.append(std::format("\"angles\" \"{} {} {}\"\n", spawn.angles[0], spawn.angles[1], spawn.angles[2]));
						if (const auto target = SL_ConvertToString(spawn.target); target && *target)
						{
							result.append(std::format("\"target\" \"{}\"\n", target));
						}
						if (const auto noteworthy = SL_ConvertToString(spawn.script_noteworthy); noteworthy && *noteworthy)
						{
							result.append(std::format("\"script_noteworthy\" \"{}\"\n", noteworthy));
						}
						if (const auto targetname = SL_ConvertToString(spawn.targetname); targetname && *targetname)
						{
							result.append(std::format("\"targetname\" \"{}\"\n", targetname));
						}
						result.append("}\n");
					}
					return result;
				}

				std::uint8_t convert_client_trigger_type(const short type)
				{
					std::uint8_t result = 0;
					const auto convert = [&](const clientTriggerType_t from, const target::clientTriggerType_t to)
					{
						if ((type & from) != 0)
						{
							result |= to;
						}
					};

					convert(CLIENT_TRIGGER_VISIONSET, target::CLIENT_TRIGGER_VISIONSET);
					convert(CLIENT_TRIGGER_AUDIO, target::CLIENT_TRIGGER_AUDIO);
					convert(CLIENT_TRIGGER_BLEND_VISION, target::CLIENT_TRIGGER_BLEND_VISION);
					convert(CLIENT_TRIGGER_BLEND_AUDIO, target::CLIENT_TRIGGER_BLEND_AUDIO);
					convert(CLIENT_TRIGGER_NPC, target::CLIENT_TRIGGER_AUDIO_NPC);
					return result;
				}

				void convert_client_triggers(const ClientTriggers& source, target::ClientTriggers& destination, utils::memory::allocator& allocator)
				{
					convert_map_triggers(source.trigger, destination.trigger, allocator);

					const auto count = source.trigger.count;
					const auto copy_shorts = [&](const short* values)
					{
						const auto memory = allocator.allocate_array<short>(count);
						for (auto i = 0u; i < count; i++)
						{
							memory[i] = values ? values[i] : -1;
						}
						return memory;
					};

					destination.triggerStringLength = source.triggerStringLength;
					destination.triggerString = source.triggerString;
					destination.visionSetTriggers = copy_shorts(source.visionSetTriggers);
					destination.triggerType = allocator.allocate_array<unsigned char>(count);
					for (auto i = 0u; source.triggerType && i < count; i++)
					{
						destination.triggerType[i] = convert_client_trigger_type(source.triggerType[i]);
					}

					destination.origins = allocator.allocate_array<target::vec3_t>(count);
					destination.scriptDelay = allocator.allocate_array<float>(count);
					for (auto i = 0u; i < count; i++)
					{
						if (source.origins)
						{
							std::memcpy(destination.origins[i], source.origins[i], sizeof(destination.origins[i]));
						}
						destination.scriptDelay[i] = source.scriptDelay ? source.scriptDelay[i] : 0.0f;
					}

					destination.audioTriggers = copy_shorts(source.audioTriggers);
					destination.blendLookup = copy_shorts(source.blendLookup);
					destination.npcTriggers = copy_shorts(source.npcTriggers);
					destination.audioStateIds = copy_shorts(nullptr);
					destination.audioRvbPanInfo = allocator.allocate_array<target::CTAudRvbPanInfo>(count);
					destination.transientIndex = allocator.allocate_array<short>(count);
					destination.linkTo = allocator.allocate_array<target::ClientEntityLinkToDef*>(count);
				}

				void convert_client_trigger_blend(const ClientTriggerBlend& source, target::ClientTriggerBlend& destination, utils::memory::allocator& allocator)
				{
					if (!source.blendNodes || !source.numClientTriggerBlendNodes)
					{
						return;
					}

					destination.numClientTriggerBlendNodes = source.numClientTriggerBlendNodes;
					destination.blendNodes = allocator.allocate_array<target::ClientTriggerBlendNode>(source.numClientTriggerBlendNodes);
					for (auto i = 0u; i < source.numClientTriggerBlendNodes; i++)
					{
						const auto& node = source.blendNodes[i];
						auto& new_node = destination.blendNodes[i];
						std::memcpy(new_node.pointA, node.pointA, sizeof(new_node.pointA));
						std::memcpy(new_node.pointB, node.pointB, sizeof(new_node.pointB));
						new_node.triggerA = node.triggerA;
						new_node.triggerB = node.triggerB;
					}
				}

				void convert_dynents(clipMap_t* clipmap, target::MapEnts* new_asset, utils::memory::allocator& allocator)
				{
					new_asset->dynEntCount[0] = clipmap->dynEntCount[0] + reserved_dynents;
					new_asset->dynEntCount[1] = clipmap->dynEntCount[1];
					new_asset->dynEntCountTotal = new_asset->dynEntCount[0] + new_asset->dynEntCount[1];

					for (auto list = 0; list < 2; list++)
					{
						const auto count = new_asset->dynEntCount[list];
						new_asset->dynEntDefList[list] = allocator.allocate_array<target::DynEntityDef>(count);
						for (auto basis = 0; basis < 2; basis++)
						{
							new_asset->dynEntPoseList[basis][list] = allocator.allocate_array<target::DynEntityPose>(count);
							new_asset->dynEntClientList[basis][list] = allocator.allocate_array<target::DynEntityClient>(count);
						}
						new_asset->dynEntGlobalIdList[list] = allocator.allocate_array<target::DynEntityGlobalId>(new_asset->dynEntCountTotal);
					}

					std::array<unsigned int, DYNENT_TYPE_COUNT> dropped{};
					auto destruct_as_clutter = 0u;
					std::unordered_set<std::string> clutter_models;
					for (auto list = 0; list < 2; list++)
					{
						for (auto i = 0; i < clipmap->dynEntCount[list]; i++)
						{
							const auto dynent_def = &clipmap->dynEntDefList[list][i];
							const auto new_dynent_def = &new_asset->dynEntDefList[list][i];

							switch (dynent_def->type)
							{
							case DYNENT_TYPE_CLUTTER:
							case DYNENT_TYPE_DESTRUCT: // IW7 has no destruct dynents
								destruct_as_clutter += dynent_def->type == DYNENT_TYPE_DESTRUCT;
								new_dynent_def->type = target::DYNENT_TYPE_CLUTTER;
								std::memcpy(&new_dynent_def->initialPose, &dynent_def->pose, sizeof(GfxPlacement));
								if (dynent_def->baseModel && dynent_def->baseModel->name && *dynent_def->baseModel->name)
								{
									const float mass = dynent_def->physPreset && dynent_def->physPreset->mass > 0.0f
										? dynent_def->physPreset->mass : 0.0f;
									xmodel::request_dynamic_physics(dynent_def->baseModel->name, mass);
									clutter_models.insert(dynent_def->baseModel->name);
								}
								break;
							case DYNENT_TYPE_HINGE:
								new_dynent_def->type = target::DYNENT_TYPE_HINGE;
								break;
							default:
								new_dynent_def->type = target::DYNENT_TYPE_INVALID;
								dropped[dynent_def->type < DYNENT_TYPE_COUNT ? dynent_def->type : DYNENT_TYPE_INVALID]++;
								break;
							}

							std::memcpy(&new_dynent_def->pose, &dynent_def->pose, sizeof(GfxPlacement));
							if (dynent_def->baseModel && dynent_def->baseModel->name && *dynent_def->baseModel->name)
							{
								particle_system::require_model(dynent_def->baseModel->name);
							}
							new_dynent_def->baseModel = dynent_def->baseModel ? model_reference(dynent_def->baseModel->name, allocator) : nullptr;
							new_dynent_def->brushModel = dynent_def->brushModel;
							new_dynent_def->noPhysics = false;
							new_dynent_def->spawnEnabled = true;

							const auto source_pose = &clipmap->dynEntPoseList[list][i];
							for (auto basis = 0; basis < 2; basis++)
							{
								const auto pose = &new_asset->dynEntPoseList[basis][list][i];
								std::memcpy(&pose->pose, &source_pose->pose, sizeof(GfxPlacement));
								pose->numPoses = 1;
								pose->poses = allocator.allocate_array<target::GfxPlacement>(1);
								std::memcpy(&pose->poses[0], &pose->pose, sizeof(target::GfxPlacement));
								pose->radius = source_pose->radius;
								pose->detailBodyToBoneMap = basis == target::DYNENT_BASIS_MODEL ? allocator.allocate_array<char>(1) : nullptr;
							}
						}
					}

					for (const auto& model_name : clutter_models)
					{
						if (auto* model = db_find_x_asset_header_safe(ASSET_TYPE_XMODEL, model_name.c_str()).model)
						{
							xmodel::dump(model);
						}
					}

					if (destruct_as_clutter)
					{
						ZONETOOL_WARNING("mapents: %u destruct dynents converted to clutter, they do not break", destruct_as_clutter);
					}
					for (auto type = 0; type < DYNENT_TYPE_COUNT; type++)
					{
						if (dropped[type])
						{
							ZONETOOL_WARNING("mapents: %u dynents of type %d are not converted", dropped[type], type);
						}
					}
					ZONETOOL_INFO("mapents: dynents %u + %u (%u reserved)", new_asset->dynEntCount[0], new_asset->dynEntCount[1], reserved_dynents);

					const auto reserved_base = clipmap->dynEntCount[0];
					for (unsigned short i = 0; i < reserved_dynents; i++)
					{
						const auto dynent = &new_asset->dynEntDefList[0][reserved_base + i];
						dynent->type = target::DYNENT_TYPE_SCRIPTABLEINST;
						dynent->instanceIndex = 500;
						dynent->unk4 = static_cast<short>(i);
						dynent->spawnActive = true;
						dynent->unk5 = 4;
						dynent->unk6 = 0x666;
						dynent->spawnEnabled = true;
					}

					for (auto i = 0u; i < new_asset->dynEntCountTotal; i++)
					{
						new_asset->dynEntGlobalIdList[0][i].basis = 0;
						new_asset->dynEntGlobalIdList[0][i].id = i;
						new_asset->dynEntGlobalIdList[1][i].basis = 1;
						new_asset->dynEntGlobalIdList[1][i].id = i;
					}

					std::fill_n(&new_asset->dynEntPhysicsSetupHead[0][0], 4, static_cast<unsigned short>(0xFFFF));
					std::fill_n(&new_asset->dynEntPhysicsSetupTail[0][0], 4, static_cast<unsigned short>(0xFFFF));
				}

				void reserve_scriptables(target::MapEnts* new_asset, utils::memory::allocator& allocator)
				{
					auto& scriptable = new_asset->scriptableMapEnts;
					scriptable.totalInstanceCount = 500;
					scriptable.runtimeInstanceCount = 500;
					scriptable.reservedInstanceCount = 500;
					scriptable.instances = allocator.allocate_array<target::ScriptableInstance>(scriptable.totalInstanceCount);

					const auto capacity = scriptable.totalInstanceCount;
					scriptable.runtimeData.partRuntimeCount = static_cast<int>(capacity);
					scriptable.runtimeData.partRuntime = allocator.allocate_array<target::ScriptablePartRuntime>(capacity);
					scriptable.runtimeData.partRuntimeLocalClientCount = static_cast<int>(capacity);
					scriptable.runtimeData.partRuntimeLocalClient[0] = allocator.allocate_array<target::ScriptablePartRuntime>(capacity);
					scriptable.runtimeData.partRuntimeLocalClient[1] = allocator.allocate_array<target::ScriptablePartRuntime>(capacity);

					for (auto client = 0; client < 2; client++)
					{
						scriptable.reservedDynents[client].numReservedDynents = reserved_dynents;
						scriptable.reservedDynents[client].reservedDynents = allocator.allocate_array<target::ScriptableReservedDynent>(reserved_dynents);
					}
				}

				target::MapEnts* generate_mapents(clipMap_t* clipmap, const shared::source& clip, utils::memory::allocator& allocator,
					const std::vector<builder::shape_tag>& world_tags)
				{
					const auto asset = clipmap->mapEnts;
					if (!asset)
					{
						ZONETOOL_ERROR("clipmap \"%s\" has no mapents, entities and triggers cannot be converted", clipmap->name);
						return nullptr;
					}

					const auto new_asset = allocator.allocate<target::MapEnts>();
					new_asset->name = asset->name;

					convert_map_triggers(asset->trigger, new_asset->trigger, allocator);
					convert_client_triggers(asset->clientTrigger, new_asset->clientTrigger, allocator);

					std::vector<shared::bounds> cmodel_bounds;
					for (const auto& cmodel : clip.cmodels)
					{
						cmodel_bounds.push_back(cmodel.bounds);
					}

					const auto entity_length = strnlen(asset->entityString, static_cast<std::size_t>(asset->numEntityChars));
					auto entity_string = decode_entity_keys(std::string{asset->entityString, entity_length});
					entity_string.append(append_spawn_list(asset->spawnList));
					entity_string = map_ents_builder::fix_entity_model_references(entity_string, cmodel_bounds, new_asset->trigger);
					entity_string = map_ents_builder::add_default_entities(entity_string, cmodel_bounds.empty() ? nullptr : &cmodel_bounds[0]);
					entity_string = map_ents_builder::make_spawn_list(entity_string, new_asset->spawnList, allocator);
					if (new_asset->spawnList.spawns && new_asset->spawnList.spawnsCount > 0)
					{
						std::vector<float> spawn_zs;
						spawn_zs.reserve(new_asset->spawnList.spawnsCount);
						for (auto i = 0u; i < new_asset->spawnList.spawnsCount; i++)
						{
							spawn_zs.push_back(new_asset->spawnList.spawns[i].origin[2]);
						}
						std::ranges::sort(spawn_zs);
						g_playable_eye_z = spawn_zs[spawn_zs.size() / 2] + 60.0f;
					}
					else if (!cmodel_bounds.empty())
					{
						g_playable_eye_z = cmodel_bounds[0].mid_point[2];
					}
					entity_string.append(append_scriptable_models(clipmap));
					entity_string = map_ents_builder::convert_entity_keys(entity_string);
					new_asset->entityString = allocator.duplicate_string(entity_string);
					new_asset->numEntityChars = static_cast<int>(entity_string.size());

					map_ents_builder::audit_trigger_references(new_asset->entityString, new_asset->numEntityChars, new_asset->trigger.count);

					convert_client_trigger_blend(asset->clientTriggerBlend, new_asset->clientTriggerBlend, allocator);
					if (asset->splineList.splineCount)
					{
						ZONETOOL_WARNING("mapents: %u splines are not converted", asset->splineList.splineCount);
					}

					const auto cmodel_shape_index = map_ents_builder::build_entity_shapes(new_asset, clip, world_tags, allocator);
					static_assert(sizeof(target::cplane_s) == sizeof(cplane_s));
					map_ents_builder::build_cmodels(new_asset, clip, reinterpret_cast<const target::cplane_s*>(clipmap->info.planes),
						clipmap->info.planeCount, cmodel_shape_index, allocator);

					convert_dynents(clipmap, new_asset, allocator);
					reserve_scriptables(new_asset, allocator);

					return new_asset;
				}

				void add_static_model_triangles(clipMap_t* asset, std::vector<target::navpower::builder::triangle>& triangles)
				{
					const auto& models = asset->info.sCollisionData;
					std::unordered_map<const XModel*, decltype(xmodel::collision_triangles(nullptr))> model_tri_cache;
					for (auto i = 0u; models.staticModelList && i < models.numStaticModels; i++)
					{
						const auto& model = models.staticModelList[i];
						if (!model.xmodel)
						{
							continue;
						}

						auto it = model_tri_cache.find(model.xmodel);
						if (it == model_tri_cache.end())
						{
							it = model_tri_cache.emplace(model.xmodel, xmodel::collision_triangles(model.xmodel)).first;
						}

						for (const auto& source : it->second)
						{
							if ((source.contents & (target::PHYSICS_CONTENTS_SOLID | target::PHYSICS_CONTENTS_PLAYERCLIP)) == 0)
							{
								continue;
							}

							target::navpower::builder::triangle tri{};
							for (auto v = 0; v < 3; v++)
							{
								for (auto k = 0; k < 3; k++)
								{
									tri.verts[v][k] = model.origin[k];
								}

								for (auto axis = 0; axis < 3; axis++)
								{
									const auto& m = model.invScaledAxis;
									const auto length_squared = m[0][axis] * m[0][axis] + m[1][axis] * m[1][axis] + m[2][axis] * m[2][axis];
									for (auto k = 0; k < 3; k++)
									{
										tri.verts[v][k] += source.verts[v][axis] * m[k][axis] / length_squared;
									}
								}
							}

							triangles.push_back(tri);
						}
					}
				}

				void dump_navmesh(clipMap_t* asset, const shared::source& clip)
				{
					std::vector<target::navpower::builder::triangle> floors;
					for (const auto& source : shared::extract(clip, 1.0f))
					{
						if ((source.contents & (target::PHYSICS_CONTENTS_SOLID | target::PHYSICS_CONTENTS_PLAYERCLIP)) == 0)
						{
							continue;
						}

						target::navpower::builder::triangle tri{};
						std::memcpy(tri.verts, source.verts, sizeof(tri.verts));
						floors.push_back(tri);

						if (source.is_quad)
						{
							std::memcpy(tri.verts[1], source.verts[2], sizeof(tri.verts[1]));
							std::memcpy(tri.verts[2], source.vert3, sizeof(tri.verts[2]));
							floors.push_back(tri);
						}
					}

					add_static_model_triangles(asset, floors);

					std::vector<std::array<float, 3>> spawns;
					if (asset->mapEnts && asset->mapEnts->entityString)
					{
						spawns = map_ents_builder::find_spawn_origins(
							decode_entity_keys({asset->mapEnts->entityString, static_cast<std::size_t>(asset->mapEnts->numEntityChars)}));
					}
					if (asset->mapEnts)
					{
						const auto& spawn_list = asset->mapEnts->spawnList;
						for (auto i = 0u; spawn_list.spawns && i < spawn_list.spawnsCount; i++)
						{
							const auto& s = spawn_list.spawns[i];
							spawns.push_back({s.origin[0], s.origin[1], s.origin[2]});
						}
					}
					map_ents_builder::dump_navmesh(asset->name, floors, spawns);
				}
			}

			target::clipMap_t* convert(clipMap_t* asset, utils::memory::allocator& allocator, const shared::source& clip, timing::accumulator& acc)
			{
				const auto new_asset = allocator.allocate<target::clipMap_t>();

				new_asset->name = asset->name;
				new_asset->isInUse = asset->isInUse;

				new_asset->info.planeCount = asset->info.planeCount;
				new_asset->info.planes = reinterpret_cast<target::cplane_s*>(asset->info.planes);
				new_asset->pInfo = &new_asset->info;

				const auto& models = asset->info.sCollisionData;
				new_asset->numStaticModels = models.numStaticModels;
				new_asset->staticModelList = allocator.allocate_array<target::cStaticModel_s>(models.numStaticModels);
				for (auto i = 0u; i < models.numStaticModels; i++)
				{
					const auto& source = models.staticModelList[i];
					auto& model = new_asset->staticModelList[i];

					model.xmodel = source.xmodel ? model_reference(source.xmodel->name, allocator) : nullptr;
					if (source.xmodel && source.xmodel->name)
					{
						particle_system::require_model(source.xmodel->name);
					}
					std::memcpy(model.origin, source.origin, sizeof(model.origin));
					std::memcpy(model.invScaledAxis, source.invScaledAxis, sizeof(model.invScaledAxis));
				}

				new_asset->staticModelCollisionModelList.numModels = models.numStaticModels;
				new_asset->staticModelCollisionModelList.staticModelIndex = allocator.allocate_array<int>(models.numStaticModels);
				for (auto i = 0u; i < models.numStaticModels; i++)
				{
					new_asset->staticModelCollisionModelList.staticModelIndex[i] = static_cast<int>(i);
				}

				std::vector<builder::shape_tag> world_tags;
				{
					const timing::scoped_bucket b(acc, "build_world_shape");
					map_ents_builder::build_world_shape(shared::extract_world(clip), new_asset, allocator, world_tags);
				}

				{
					const timing::scoped_bucket b(acc, "generate_mapents");
					new_asset->mapEnts = generate_mapents(asset, clip, allocator, world_tags);
				}

				new_asset->stageCount = asset->stageCount;
				new_asset->stages = allocator.allocate_array<target::Stage>(asset->stageCount);
				for (auto i = 0u; i < asset->stageCount; i++)
				{
					new_asset->stages[i].name = asset->stages[i].name;
					std::memcpy(new_asset->stages[i].origin, asset->stages[i].origin, sizeof(float[3]));
					new_asset->stages[i].triggerIndex = asset->stages[i].triggerIndex;
					new_asset->stages[i].sunPrimaryLightIndex = static_cast<char>(asset->stages[i].sunPrimaryLightIndex);
					new_asset->stages[i].luminanceScale = asset->stages[i].radiometricScale > 0.0f ? asset->stages[i].radiometricScale : 0.001f;
					new_asset->stages[i].entityUID = 0;
				}

				if (new_asset->stageCount > 1)
				{
					ZONETOOL_WARNING("clipmap: %u stages but no stage triggers survive the dump, clamping stageCount to 1", new_asset->stageCount);
					new_asset->stageCount = 1;
				}

				for (auto axis = 0; axis < 3; axis++)
				{
					new_asset->broadphaseMin[axis] = -131072.0f;
					new_asset->broadphaseMax[axis] = 131072.0f;
				}

				new_asset->checksum = asset->checksum;

				return new_asset;
			}

			target::clipMap_t* convert(clipMap_t* asset, utils::memory::allocator& allocator)
			{
				timing::accumulator acc;
				const auto clip = make_source(asset);
				return convert(asset, allocator, clip, acc);
			}

			void dump(clipMap_t* asset)
			{
				timing::accumulator acc;
				shared::source clip;
				{
					const timing::scoped_bucket b(acc, "make_source");
					clip = make_source(asset);
				}

				utils::memory::allocator allocator;
				const auto new_asset = convert(asset, allocator, clip, acc);

				{
					const timing::scoped_bucket b(acc, "dump_clip_and_ents");
					if (new_asset->mapEnts)
					{
						target::map_ents::dump(new_asset->mapEnts);
					}

					target::clip_map::dump(new_asset);
				}

				{
					const timing::scoped_bucket b(acc, "dump_navmesh");
					dump_navmesh(asset, clip);
				}

				acc.print_summary("h1_iw7 clip_map::dump");
			}

			const std::vector<std::string>& scriptable_anims()
			{
				return g_scriptable_anims;
			}

			const std::unordered_map<std::string, std::vector<scriptable_anim_notetrack>>& scriptable_anim_notetracks()
			{
				return g_scriptable_anim_notetracks;
			}

			const std::vector<scriptable_flicker>& scriptable_flickers()
			{
				return g_scriptable_flickers;
			}

			std::optional<float> playable_eye_z()
			{
				return g_playable_eye_z;
			}

			std::optional<unsigned int> first_scriptable_light(const clipMap_t* asset, const unsigned int light_count)
			{
				std::optional<unsigned int> first;
				const auto& sm = asset->scriptableMapEnts;
				for (auto i = 0u; sm.instances && i < sm.instanceCount; i++)
				{
					const auto* part = find_flicker_part(sm.instances[i]);
					const auto index = part ? find_flicker_light(sm.instances[i], *part, light_count) : 0u;
					if (index)
					{
						first = std::min(first.value_or(index), index);
					}
				}

				return first;
			}

			void clear_scriptable_anims()
			{
				g_scriptable_anims.clear();
				g_scriptable_anim_notetracks.clear();
				g_scriptable_flickers.clear();
				g_playable_eye_z.reset();
			}
		}
	}
}
