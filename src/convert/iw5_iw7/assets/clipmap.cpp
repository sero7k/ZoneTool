#include <std_include.hpp>

#include "../include.hpp"
#include "clipmap.hpp"
#include "clipmap_collision.hpp"
#include "particle_system.hpp"
#include "xmodel.hpp"

#include <iw7/assets/clipmap.hpp>
#include <iw7/assets/mapents.hpp>
#include <iw7/assets/scriptabledef.hpp>
#include <iw7/common/havok_builder.hpp>
#include <iw7/common/navpower_builder.hpp>
#include <iw7/common/map_ents_builder.hpp>
#include <iw7/assets/navmesh.hpp>

#include <xsk/gsc/engine/iw5_pc.hpp>

namespace zonetool::iw5::converter::iw7
{
	namespace clipmap
	{
		namespace
		{
			namespace builder = zonetool::iw7::havok::builder;
			namespace map_ents_builder = zonetool::iw7::map_ents_builder;

			constexpr unsigned short reserved_dynents = 64;

			template <typename Source>
			auto raw_pointer(const Source& pointer)
			{
				return pointer.get();
			}

			zonetool::iw7::XModel* model_reference(const char* name, utils::memory::allocator& allocator)
			{
				const auto reference = allocator.manual_allocate<zonetool::iw7::XModel>(sizeof(const char*));
				reference->name = name;
				return reference;
			}

			void unit_quaternion_to_angles(const float* quat, float angles[3])
			{
				const auto x = quat[0];
				const auto y = quat[1];
				const auto z = quat[2];
				const auto w = quat[3];

				float axis[3][3];
				axis[0][0] = 1.0f - 2.0f * (y * y + z * z);
				axis[0][1] = 2.0f * (x * y + z * w);
				axis[0][2] = 2.0f * (x * z - y * w);
				axis[1][0] = 2.0f * (x * y - z * w);
				axis[1][1] = 1.0f - 2.0f * (x * x + z * z);
				axis[1][2] = 2.0f * (y * z + x * w);
				axis[2][0] = 2.0f * (x * z + y * w);
				axis[2][1] = 2.0f * (y * z - x * w);
				axis[2][2] = 1.0f - 2.0f * (x * x + y * y);

				AxisToAngles(axis, angles);
			}

			void convert_map_triggers(const MapTriggers& source, zonetool::iw7::MapTriggers& destination,
				utils::memory::allocator& allocator)
			{
				destination.count = source.count;
				destination.models = allocator.allocate_array<zonetool::iw7::TriggerModel>(source.count);
				for (unsigned int i = 0; i < source.count; i++)
				{
					destination.models[i].contents = source.models[i].contents;
					destination.models[i].hullCount = source.models[i].hullCount;
					destination.models[i].firstHull = source.models[i].firstHull;
					destination.models[i].windingCount = 0;
					destination.models[i].firstWinding = 0;
					destination.models[i].flags = 0;
					destination.models[i].physicsAsset = nullptr;
					destination.models[i].physicsShapeOverrideIdx = 0xFFFF;
				}

				static_assert(sizeof(zonetool::iw7::TriggerHull) == sizeof(TriggerHull));
				static_assert(sizeof(zonetool::iw7::TriggerSlab) == sizeof(TriggerSlab));

				destination.hullCount = source.hullCount;
				destination.hulls = reinterpret_cast<zonetool::iw7::TriggerHull*>(source.hulls.get());
				destination.slabCount = source.slabCount;
				destination.slabs = reinterpret_cast<zonetool::iw7::TriggerSlab*>(source.slabs.get());

				destination.windingCount = 0;
				destination.windings = nullptr;
				destination.windingPointCount = 0;
				destination.windingPoints = nullptr;
			}

			zonetool::iw7::ScriptableDef* generate_scriptable_def_from_dynent(const DynEntityDef* dynent, utils::memory::allocator& allocator)
			{
				const auto model_name = dynent->xModel ? dynent->xModel->name.get() : nullptr;
				const auto name = std::string(model_name ? model_name : "dynent") + "_destruct_" + std::to_string(dynent->health);

				const auto new_def = allocator.allocate<zonetool::iw7::ScriptableDef>();
				new_def->name = allocator.duplicate_string(name);
				new_def->flags = zonetool::iw7::SCRIPTABLE_DEFFLAG_HAS_HEALTH | 0x80;
				new_def->type = 0;
				new_def->nextScriptableDef = nullptr;
				new_def->numParts = 1;
				new_def->parts = allocator.allocate_array<zonetool::iw7::ScriptablePartDef>(1);
				new_def->maxNumDynEntsRequired = 0;
				new_def->partCount = 1;
				new_def->serverInstancedPartCount = 0;
				new_def->serverControlledPartCount = 0;
				new_def->maxNumDynEntPartsBase = 1;
				new_def->maxNumDynEntPartsForSpawning = 0;
				new_def->eventStreamSizeRequiredServer = 0;
				new_def->eventStreamSizeRequiredClient = 0;
				new_def->eventStreamSize = 4;
				new_def->ffMemCost = 0;
				new_def->animationTreeName = 0;
				new_def->animationTreeDef[0] = nullptr;
				new_def->animationTreeDef[1] = nullptr;
				new_def->numXModels = model_name ? 1 : 0;
				new_def->models = nullptr;

				const auto model = model_name ? model_reference(model_name, allocator) : nullptr;
				if (model)
				{
					new_def->models = allocator.allocate_array<zonetool::iw7::XModel*>(1);
					new_def->models[0] = model;
				}

				const auto part = new_def->parts;
				part->name = "";
				part->flags = 0x180;
				part->flatId = 0;
				part->serverInstanceFlatId = 0;
				part->serverControlledFlatId = 0;
				part->eventStreamBufferOffsetServer = 0;
				part->eventStreamBufferOffsetClient = 0;
				part->eventStreamSize = 0;
				part->numStates = 2;
				part->states = allocator.allocate_array<zonetool::iw7::ScriptableStateDef>(2);

				const auto healthy_state = &part->states[0];
				healthy_state->base.name = allocator.duplicate_string("healthy");
				healthy_state->base.flags = 0x80;
				healthy_state->base.numEvents = 1;
				healthy_state->base.events = allocator.allocate_array<zonetool::iw7::ScriptableEventDef>(1);
				healthy_state->type = zonetool::iw7::Scriptable_StateType_Health;
				healthy_state->data.health.base = &healthy_state->base;
				healthy_state->data.health.health = std::max(dynent->health, 1);
				healthy_state->data.health.minimumDamage = 0;
				healthy_state->data.health.damagePropagationFromParent = 1.0f;
				healthy_state->data.health.damagePropagationFromChild = 1.0f;
				healthy_state->data.health.script_id = nullptr;
				healthy_state->data.health.scrScript_id = 0;

				const auto model_event = &healthy_state->base.events[0];
				model_event->base.name = "";
				model_event->type = zonetool::iw7::Scriptable_EventType_Model;
				model_event->data.model.base = &model_event->base;
				model_event->data.model.model = model;
				model_event->data.model.dynamicSimulation = false;
				model_event->data.model.activatePhysics = false;
				model_event->data.model.hudOutlineColor = 0;
				model_event->data.model.hudOutlineActive = true;
				model_event->data.model.hudOutlineFill = false;
				model_event->data.model.neverMoves = false;

				const auto dead_state = &part->states[1];
				dead_state->base.name = allocator.duplicate_string("dead");
				dead_state->base.flags = 0;
				dead_state->base.numEvents = dynent->destroyFx ? 2 : 1;
				dead_state->base.events = allocator.allocate_array<zonetool::iw7::ScriptableEventDef>(dead_state->base.numEvents);
				dead_state->type = zonetool::iw7::Scriptable_StateType_Simple;

				dead_state->data.simple.base = allocator.allocate<zonetool::iw7::ScriptableStateBaseDef>();
				dead_state->data.simple.base->name = dead_state->base.name;
				dead_state->data.simple.base->flags = dead_state->base.flags;
				dead_state->data.simple.base->numEvents = dead_state->base.numEvents;
				dead_state->data.simple.base->events = dead_state->base.events;

				const auto hide_event = &dead_state->base.events[0];
				hide_event->base.name = "";
				hide_event->type = zonetool::iw7::Scriptable_EventType_Model;
				hide_event->data.model.base = &hide_event->base;
				hide_event->data.model.model = nullptr;
				hide_event->data.model.hudOutlineColor = 1;
				hide_event->data.model.hudOutlineActive = false;
				hide_event->data.model.hudOutlineFill = false;
				hide_event->data.model.neverMoves = false;
				hide_event->data.model.dynamicSimulation = false;
				hide_event->data.model.activatePhysics = false;

				if (dynent->destroyFx)
				{
					const auto destroy_event = &dead_state->base.events[1];
					destroy_event->base.name = "";
					destroy_event->type = zonetool::iw7::Scriptable_EventType_PFX;
					destroy_event->data.particleFX.base = &destroy_event->base;
					destroy_event->data.particleFX.stateful = false;

					const auto effect = allocator.manual_allocate<zonetool::iw7::ParticleSystemDef>(sizeof(const char*));
					effect->name = allocator.duplicate_string(particle_system::asset_name(dynent->destroyFx->name.get()));
					destroy_event->data.particleFX.effectDef.u.vfx = effect;
					destroy_event->data.particleFX.effectDef.type = zonetool::iw7::FX_COMBINED_VFX;
					destroy_event->data.particleFX.eventStreamBufferOffsetClient = 0;
				}

				return new_def;
			}

			const xsk::gsc::iw5_pc::context& iw5_tokens()
			{
				static const auto context = []
				{
					auto result = std::make_unique<xsk::gsc::iw5_pc::context>(xsk::gsc::instance::server);
					result->init(xsk::gsc::build::prod, {});
					return result;
				}();
				return *context;
			}

			std::string decode_entity_keys(const std::string& source)
			{
				static const std::regex line_expr(R"entity(^\s*(\d+)(\s+"[^"]*"\s*)$)entity");

				std::string result;
				result.reserve(source.size());
				for (const auto& line : utils::string::split(source, '\n'))
				{
					std::smatch match{};
					if (std::regex_match(line, match, line_expr))
					{
						const auto name = iw5_tokens().token_name(static_cast<std::uint32_t>(std::stoul(match[1].str())));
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

			zonetool::iw7::MapEnts* generate_mapents(clipMap_t* clipmap, const zonetool::iw7::clip_collision::source& clip,
				utils::memory::allocator& allocator, const std::vector<builder::shape_tag>& world_tags)
			{
				const auto asset = clipmap->mapEnts.get();
				if (!asset)
				{
					ZONETOOL_ERROR("clipmap \"%s\" has no mapents, entities and triggers cannot be converted", clipmap->name.get());
					return nullptr;
				}

				const auto new_asset = allocator.allocate<zonetool::iw7::MapEnts>();
				new_asset->name = asset->name.get();

				convert_map_triggers(asset->trigger, new_asset->trigger, allocator);
				convert_map_triggers(asset->clientTrigger.trigger, new_asset->clientTrigger.trigger, allocator);

				std::vector<zonetool::iw7::clip_collision::bounds> cmodel_bounds;
				for (const auto& cmodel : clip.cmodels)
				{
					cmodel_bounds.push_back(cmodel.bounds);
				}

				auto entity_string = decode_entity_keys(std::string{asset->entityString.get(), static_cast<std::size_t>(asset->numEntityChars)});
				entity_string = map_ents_builder::fix_entity_model_references(entity_string, cmodel_bounds, new_asset->trigger);
				entity_string = map_ents_builder::add_default_entities(entity_string, cmodel_bounds.empty() ? nullptr : &cmodel_bounds[0]);
				entity_string = map_ents_builder::make_spawn_list(entity_string, new_asset->spawnList, allocator);
				entity_string = map_ents_builder::convert_entity_keys(entity_string);
				new_asset->entityString = allocator.duplicate_string(entity_string);
				new_asset->numEntityChars = static_cast<int>(entity_string.size());

				map_ents_builder::audit_trigger_references(new_asset->entityString, new_asset->numEntityChars, new_asset->trigger.count);

				const auto client_count = asset->clientTrigger.trigger.count;

				new_asset->clientTrigger.triggerStringLength = asset->clientTrigger.triggerStringLength;
				new_asset->clientTrigger.triggerString = asset->clientTrigger.triggerString.get();

				const auto filled_shorts = [&](const short value)
				{
					const auto memory = allocator.allocate_array<short>(client_count);
					std::fill(memory, memory + client_count, value);
					return memory;
				};

				new_asset->clientTrigger.triggerType = allocator.allocate_array<unsigned char>(client_count);
				new_asset->clientTrigger.visionSetTriggers = filled_shorts(-1);

				for (unsigned int i = 0; i < client_count; i++)
				{
					if ((asset->clientTrigger.triggerType[i] & CLIENT_TRIGGER_VISIONSET) != 0)
					{
						new_asset->clientTrigger.triggerType[i] |= zonetool::iw7::CLIENT_TRIGGER_VISIONSET;
						new_asset->clientTrigger.visionSetTriggers[i] = static_cast<short>(asset->clientTrigger.triggerStringOffsets[i]);
					}
				}

				new_asset->clientTrigger.origins = reinterpret_cast<float(*)[3]>(asset->clientTrigger.origins.get());
				new_asset->clientTrigger.scriptDelay = asset->clientTrigger.scriptDelay.get();
				new_asset->clientTrigger.audioTriggers = asset->clientTrigger.audioTriggers.get();
				new_asset->clientTrigger.blendLookup = filled_shorts(-1);
				new_asset->clientTrigger.npcTriggers = filled_shorts(-1);
				new_asset->clientTrigger.audioStateIds = filled_shorts(-1);
				new_asset->clientTrigger.audioRvbPanInfo = allocator.allocate_array<zonetool::iw7::CTAudRvbPanInfo>(client_count);
				new_asset->clientTrigger.transientIndex = allocator.allocate_array<short>(client_count);
				new_asset->clientTrigger.linkTo = allocator.allocate_array<zonetool::iw7::ClientEntityLinkToDef*>(client_count);

				new_asset->clientTriggerBlend.numClientTriggerBlendNodes = 0;
				new_asset->clientTriggerBlend.blendNodes = nullptr;

				new_asset->splineList.splineCount = 0;
				new_asset->splineList.splines = nullptr;

				const auto cmodel_shape_index = map_ents_builder::build_entity_shapes(new_asset, clip, world_tags, allocator);
				map_ents_builder::build_cmodels(new_asset, clip, reinterpret_cast<const zonetool::iw7::cplane_s*>(clipmap->info.planes.get()),
					clipmap->info.planeCount, cmodel_shape_index, allocator);

				new_asset->dynEntCount[0] = clipmap->dynEntCount[0] + reserved_dynents;
				new_asset->dynEntCount[1] = clipmap->dynEntCount[1];
				new_asset->dynEntCountTotal = new_asset->dynEntCount[0] + new_asset->dynEntCount[1];

				for (auto list = 0; list < 2; list++)
				{
					const auto count = new_asset->dynEntCount[list];
					new_asset->dynEntDefList[list] = allocator.allocate_array<zonetool::iw7::DynEntityDef>(count);
					for (auto basis = 0; basis < 2; basis++)
					{
						new_asset->dynEntPoseList[basis][list] = allocator.allocate_array<zonetool::iw7::DynEntityPose>(count);
						new_asset->dynEntClientList[basis][list] = allocator.allocate_array<zonetool::iw7::DynEntityClient>(count);
					}
					new_asset->dynEntGlobalIdList[list] = allocator.allocate_array<zonetool::iw7::DynEntityGlobalId>(new_asset->dynEntCountTotal);
				}

				struct generated_scriptable
				{
					zonetool::iw7::ScriptableDef* def;
					GfxPlacement pose;
				};
				std::vector<generated_scriptable> scriptable_defs;

				const auto copy_dynents = [&](const int list)
				{
					const auto source_count = static_cast<int>(clipmap->dynEntCount[list]);
					for (auto i = 0; i < source_count; i++)
					{
						const auto new_dynent_def = &new_asset->dynEntDefList[list][i];
						const auto dynent_def = &clipmap->dynEntDefList[list][i];

						if (dynent_def->type == DYNENT_TYPE_DESTRUCT)
						{
							const auto scriptable_def = generate_scriptable_def_from_dynent(dynent_def, allocator);
							scriptable_defs.push_back({scriptable_def, dynent_def->pose});

							new_dynent_def->instanceIndex = static_cast<short>(500 + scriptable_defs.size() - 1);
							new_dynent_def->type = zonetool::iw7::DYNENT_TYPE_HINGE;
							std::memcpy(&new_dynent_def->pose, &dynent_def->pose, sizeof(GfxPlacement));
							new_dynent_def->linkTo = nullptr;
							new_dynent_def->unk5 = 1;
							new_dynent_def->unk6 = static_cast<short>(dynent_def->contents);
							new_dynent_def->spawnEnabled = true;
						}
						else
						{
							switch (dynent_def->type)
							{
							case DYNENT_TYPE_CLUTTER:
								new_dynent_def->type = zonetool::iw7::DYNENT_TYPE_CLUTTER;
								std::memcpy(&new_dynent_def->initialPose, &dynent_def->pose, sizeof(GfxPlacement));

								if (dynent_def->xModel && dynent_def->xModel->name)
								{
									const auto preset = dynent_def->physPreset.get();
									xmodel::request_dynamic_box(dynent_def->xModel->name.get(), preset && preset->mass > 0.0f ? preset->mass : 0.0f);
								}
								break;
							case DYNENT_TYPE_HINGE:
								new_dynent_def->type = zonetool::iw7::DYNENT_TYPE_HINGE;
								break;
							default:
								new_dynent_def->type = zonetool::iw7::DYNENT_TYPE_INVALID;
								break;
							}

							std::memcpy(&new_dynent_def->pose, &dynent_def->pose, sizeof(GfxPlacement));
							new_dynent_def->baseModel = dynent_def->xModel
								? model_reference(dynent_def->xModel->name.get(), allocator) : nullptr;
							new_dynent_def->brushModel = dynent_def->brushModel;
							new_dynent_def->linkTo = nullptr;
							new_dynent_def->instanceIndex = 0;
							new_dynent_def->spawnEnabled = true;
						}

						const auto source_pose = &clipmap->dynEntPoseList[list][i];
						for (auto basis = 0; basis < 2; basis++)
						{
							const auto pose = &new_asset->dynEntPoseList[basis][list][i];
							std::memcpy(&pose->pose, &source_pose->pose, sizeof(GfxPlacement));
							pose->numPoses = 1;
							pose->poses = allocator.allocate_array<zonetool::iw7::GfxPlacement>(1);
							std::memcpy(&pose->poses[0], &pose->pose, sizeof(zonetool::iw7::GfxPlacement));
							pose->radius = source_pose->radius;
							pose->detailBodyToBoneMap = basis == zonetool::iw7::DYNENT_BASIS_MODEL ? allocator.allocate_array<char>(1) : nullptr;
						}
					}
				};
				copy_dynents(0);
				copy_dynents(1);
				ZONETOOL_INFO("mapents: dynents %u + %u (%u reserved)", new_asset->dynEntCount[0], new_asset->dynEntCount[1], reserved_dynents);

				const auto reserved_base = clipmap->dynEntCount[0];
				for (unsigned short i = 0; i < reserved_dynents; i++)
				{
					const auto dynent = &new_asset->dynEntDefList[0][reserved_base + i];
					dynent->type = zonetool::iw7::DYNENT_TYPE_SCRIPTABLEINST;
					dynent->instanceIndex = static_cast<short>(500 + scriptable_defs.size());
					dynent->unk4 = static_cast<short>(i);
					dynent->spawnActive = true;
					dynent->unk5 = 4;
					dynent->unk6 = 0x666;
					dynent->spawnEnabled = true;
				}

				for (unsigned int i = 0; i < new_asset->dynEntCountTotal; i++)
				{
					new_asset->dynEntGlobalIdList[0][i].basis = 0;
					new_asset->dynEntGlobalIdList[0][i].id = i;
					new_asset->dynEntGlobalIdList[1][i].basis = 1;
					new_asset->dynEntGlobalIdList[1][i].id = i;
				}

				std::fill_n(&new_asset->dynEntPhysicsSetupHead[0][0], 4, static_cast<unsigned short>(0xFFFF));
				std::fill_n(&new_asset->dynEntPhysicsSetupTail[0][0], 4, static_cast<unsigned short>(0xFFFF));

				new_asset->dynEntTransientGroupCount = 0;
				new_asset->dynEntTransientGroups = nullptr;
				new_asset->unk3Count = 0;
				new_asset->unk3 = nullptr;
				new_asset->clientEntAnchorCount = 0;
				new_asset->clientEntAnchors = nullptr;

				auto& scriptable = new_asset->scriptableMapEnts;
				scriptable.totalInstanceCount = static_cast<unsigned int>(500 + scriptable_defs.size());
				scriptable.runtimeInstanceCount = 500;
				scriptable.reservedInstanceCount = 500;
				scriptable.instances = allocator.allocate_array<zonetool::iw7::ScriptableInstance>(scriptable.totalInstanceCount);

				const auto capacity = scriptable.totalInstanceCount;
				scriptable.runtimeData.partRuntimeCount = static_cast<int>(capacity);
				scriptable.runtimeData.partRuntime = allocator.allocate_array<zonetool::iw7::ScriptablePartRuntime>(capacity);
				scriptable.runtimeData.partRuntimeLocalClientCount = static_cast<int>(capacity);
				scriptable.runtimeData.partRuntimeLocalClient[0] = allocator.allocate_array<zonetool::iw7::ScriptablePartRuntime>(capacity);
				scriptable.runtimeData.partRuntimeLocalClient[1] = allocator.allocate_array<zonetool::iw7::ScriptablePartRuntime>(capacity);

				const auto write_placement = [](zonetool::iw7::ScriptableInstanceContext& context, const GfxPlacement& pose)
				{
					std::memcpy(context.origin, pose.origin, sizeof(pose.origin));
					unit_quaternion_to_angles(pose.quat, context.angles);
					std::memcpy(context.initialOrigin, pose.origin, sizeof(pose.origin));
					std::memcpy(context.initialAngles, context.angles, sizeof(context.angles));
				};

				for (unsigned int i = 0; i < scriptable_defs.size(); i++)
				{
					auto& instance = scriptable.instances[500 + i];
					const auto definition = scriptable_defs[i].def;
					zonetool::iw7::scriptable_def::dump(definition);

					zonetool::iw7::ScriptableInstanceContext* contexts[3] =
					{
						&instance.contextHeader.context,
						&instance.contextHeaderLocalClient[0].context,
						&instance.contextHeaderLocalClient[1].context,
					};

					const auto stream_size = static_cast<unsigned int>(definition->eventStreamSize);
					for (auto j = 0; j < 3; j++)
					{
						const auto size = stream_size + (j == 0 ? 8u : 16u);
						contexts[j]->def = definition;
						write_placement(*contexts[j], scriptable_defs[i].pose);
						contexts[j]->eventStreamBufferSize = size;
						contexts[j]->eventStreamBuffer = allocator.allocate_array<char>(size);
					}

					std::fill_n(reinterpret_cast<int*>(instance.contextHeader.unk02), 2, -1);
					std::fill_n(reinterpret_cast<int*>(instance.contextHeaderLocalClient[0].unk02), 3, -1);
					std::fill_n(reinterpret_cast<int*>(instance.contextHeaderLocalClient[1].unk02), 3, -1);
				}

				for (auto client = 0; client < 2; client++)
				{
					scriptable.reservedDynents[client].numReservedDynents = reserved_dynents;
					scriptable.reservedDynents[client].reservedDynents =
						allocator.allocate_array<zonetool::iw7::ScriptableReservedDynent>(reserved_dynents);
				}

				new_asset->numMayhemScenes = 0;
				new_asset->mayhemScenes = nullptr;
				new_asset->spawners.spawnerCount = 0;
				new_asset->spawners.spawnerList = nullptr;
				new_asset->audioPASpeakerCount = 0;
				new_asset->audioPASpeakers = nullptr;

				return new_asset;
			}

			void add_static_model_triangles(clipMap_t* asset, std::vector<zonetool::iw7::navpower::builder::triangle>& triangles)
			{
				for (auto i = 0u; asset->staticModelList && i < asset->numStaticModels; i++)
				{
					const auto& model = asset->staticModelList[i];
					if (!model.xmodel)
					{
						continue;
					}

					for (const auto& source : xmodel::collision_triangles(model.xmodel.get()))
					{
						if ((source.contents & (zonetool::iw7::PHYSICS_CONTENTS_SOLID | zonetool::iw7::PHYSICS_CONTENTS_PLAYERCLIP)) == 0)
						{
							continue;
						}

						zonetool::iw7::navpower::builder::triangle tri{};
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

			void dump_navmesh(clipMap_t* asset)
			{
				std::vector<zonetool::iw7::navpower::builder::triangle> floors;
				for (const auto& source : collision::extract(asset, 1.0f))
				{
					if ((source.contents & (zonetool::iw7::PHYSICS_CONTENTS_SOLID | zonetool::iw7::PHYSICS_CONTENTS_PLAYERCLIP)) == 0)
					{
						continue;
					}

					zonetool::iw7::navpower::builder::triangle tri{};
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
					spawns = map_ents_builder::find_spawn_origins({asset->mapEnts->entityString.get(), static_cast<std::size_t>(asset->mapEnts->numEntityChars)});
				}
				map_ents_builder::dump_navmesh(asset->name.get(), floors, spawns);
			}
		}

		zonetool::iw7::clipMap_t* convert(clipMap_t* asset, utils::memory::allocator& allocator)
		{
			const auto new_asset = allocator.allocate<zonetool::iw7::clipMap_t>();

			new_asset->name = asset->name.get();
			new_asset->isInUse = asset->isInUse;

			new_asset->info.planeCount = asset->info.planeCount;
			new_asset->info.planes = reinterpret_cast<zonetool::iw7::cplane_s*>(asset->info.planes.get());
			new_asset->pInfo = &new_asset->info;

			new_asset->numStaticModels = asset->numStaticModels;
			new_asset->staticModelList = allocator.allocate_array<zonetool::iw7::cStaticModel_s>(asset->numStaticModels);
			for (unsigned int i = 0; i < asset->numStaticModels; i++)
			{
				const auto& source = asset->staticModelList[i];
				auto& model = new_asset->staticModelList[i];

				model.xmodel = source.xmodel ? model_reference(source.xmodel->name.get(), allocator) : nullptr;
				std::memcpy(model.origin, source.origin, sizeof(model.origin));
				std::memcpy(model.invScaledAxis, source.invScaledAxis, sizeof(model.invScaledAxis));
				model.unk1 = false;
				model.unk2 = false;
				model.hasTransientModel = false;
				model.hasTransientPhysicsAsset = false;
			}

			new_asset->staticModelCollisionModelList.numModels = asset->numStaticModels;
			new_asset->staticModelCollisionModelList.staticModelIndex = allocator.allocate_array<int>(asset->numStaticModels);
			for (unsigned int i = 0; i < asset->numStaticModels; i++)
			{
				new_asset->staticModelCollisionModelList.staticModelIndex[i] = static_cast<int>(i);
			}
			new_asset->numStaticModelCollisionModelLists = 0;
			new_asset->staticModelCollisionModelLists = nullptr;

			const auto clip = collision::make_source(asset);
			std::vector<builder::shape_tag> world_tags;
			map_ents_builder::build_world_shape(zonetool::iw7::clip_collision::extract_world(clip), new_asset, allocator, world_tags);

			new_asset->mapEnts = generate_mapents(asset, clip, allocator, world_tags);

			new_asset->stageCount = asset->stageCount;
			new_asset->stages = allocator.allocate_array<zonetool::iw7::Stage>(asset->stageCount);
			for (unsigned int i = 0; i < asset->stageCount; i++)
			{
				new_asset->stages[i].name = asset->stages[i].name.get();
				std::memcpy(new_asset->stages[i].origin, asset->stages[i].origin, sizeof(float[3]));
				new_asset->stages[i].triggerIndex = asset->stages[i].triggerIndex;
				new_asset->stages[i].sunPrimaryLightIndex = static_cast<char>(asset->stages[i].sunPrimaryLightIndex);
				new_asset->stages[i].luminanceScale = 0.001f;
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

		void dump(clipMap_t* asset)
		{
			utils::memory::allocator allocator;
			const auto new_asset = convert(asset, allocator);

			if (new_asset->mapEnts)
			{
				zonetool::iw7::map_ents::dump(new_asset->mapEnts);
			}

			zonetool::iw7::clip_map::dump(new_asset);
			dump_navmesh(asset);
		}
	}
}
