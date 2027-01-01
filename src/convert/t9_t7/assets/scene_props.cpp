#include <std_include.hpp>
#include "map_rules.hpp"
#include "scene_props.hpp"
#include "train.hpp"
#include "xanim.hpp"
#include "xmodel.hpp"

namespace zonetool::t9::converter::t7::scene_props
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto max_bones = 194u; // largest stock model of mp_common

		struct animated_model
		{
			std::string model;
			std::string animation;
			std::string first_animation; // until a script plays the scene
			bool first_loops;
		};

		struct shot_animations
		{
			const XAnim* first;
			const XAnim* second;
		};

		std::span<const ScriptBundleKeyValue> get_values(const ScriptBundleObject& object)
		{
			return {object.keyValues, object.keyValues ? object.keyValueCount : 0};
		}

		void for_each_object(const ScriptBundleObject& parent, const std::function<void(const ScriptBundleObject&)>& callback)
		{
			for (const auto& list : std::span(parent.lists, parent.lists ? parent.listCount : 0))
			{
				for (const auto& object : std::span(list.objects, list.objects ? list.objectCount : 0))
				{
					callback(object);
				}
			}
		}

		void find_animations(const ScriptBundleObject& object, std::vector<const XAnim*>& animations)
		{
			for (const auto& value : get_values(object))
			{
				if (const auto* animation = value.hashValue.value ? db_find_asset(ASSET_TYPE_XANIM, xhash_name(value.hashValue)) : nullptr)
				{
					animations.push_back(static_cast<const XAnim*>(animation));
				}
			}

			for_each_object(object, [&](const ScriptBundleObject& child) { find_animations(child, animations); });
		}

		shot_animations find_shot_animations(const ScriptBundleObject& object)
		{
			std::vector<const XAnim*> found;
			for_each_object(object, [&](const ScriptBundleObject& shot)
			{
				std::vector<const XAnim*> animations;
				find_animations(shot, animations);
				if (!animations.empty())
				{
					found.push_back(animations.front());
				}
			});

			return {found.empty() ? nullptr : found[0], found.size() < 2 ? nullptr : found[1]};
		}

		std::vector<const ScriptBundle*> find_event_bundles()
		{
			std::vector<const ScriptBundle*> bundles;
			const auto* event = map_rules::find_scene_event();
			for (const auto& name : event ? event->bundles : std::vector<std::string>{})
			{
				const auto* bundle = static_cast<const ScriptBundle*>(db_find_asset(ASSET_TYPE_SCRIPTBUNDLE, xhash_name(xhash_from_name(name))));
				if (!bundle)
				{
					ZONETOOL_WARNING("scene event: \"%s\" is in no loaded zone", name.data());
					continue;
				}

				bundles.push_back(bundle);
			}

			return bundles;
		}

		bool has_bones(const XSkeleton* skeleton, const XAnim* animation)
		{
			const std::span bones(skeleton->boneNames, xmodel::count_bones(skeleton));
			return std::ranges::all_of(std::span(animation->boneNames, animation->boneNameCount), [&](const std::uint32_t name) { return std::ranges::contains(bones, name); });
		}

		target::ScriptBundleKVP make_value(const std::string& key, const std::string& value, const target::ScriptBundleValueType type = target::SCRIPTBUNDLE_VALUE_STRING)
		{
			target::ScriptBundleKVP result{};
			result.key = zonetool::SL_GetString(key.data());
			result.value = zonetool::SL_GetString(value.data());
			result.type = type;
			result.number = type == target::SCRIPTBUNDLE_VALUE_INT ? std::stoi(value) : 0;
			return result;
		}

		target::ScriptBundleKVP make_animation_value(const std::string& key, const std::string& name, utils::memory::allocator& allocator)
		{
			auto value = make_value(key, name, target::SCRIPTBUNDLE_VALUE_XANIM);
			value.asset.anim = allocator.allocate<target::XAnimParts>();
			value.asset.anim->name = allocator.duplicate_string(name);
			return value;
		}

		target::ScriptBundleKVP* copy_values(const std::vector<target::ScriptBundleKVP>& values, utils::memory::allocator& allocator)
		{
			auto* result = allocator.allocate_array<target::ScriptBundleKVP>(values.size());
			std::ranges::copy(values, result);
			return result;
		}

		std::string get_output_name(const XModel* model)
		{
			return xhash_name(model->name) + "_anim";
		}

		const XSkeleton* find_moving_skeleton(const XModel* model)
		{
			const auto* skeleton = model ? xmodel::find_skeleton(model) : nullptr;
			const auto bone_count = xmodel::count_bones(skeleton);
			return !bone_count || bone_count > max_bones ? nullptr : skeleton;
		}

		const XAnim* find_longest_animation(const ScriptBundleObject& object, const bool waits)
		{
			std::vector<const XAnim*> animations;
			if (const auto* first = waits ? find_shot_animations(object).first : nullptr)
			{
				animations.push_back(first);
			}
			else
			{
				find_animations(object, animations);
			}

			const auto longest = std::ranges::max_element(animations, {}, &XAnim::numframes);
			return longest != animations.end() ? *longest : nullptr;
		}

		const XAnim* find_animation(const ScriptBundleObject& object, const XModel* model, const bool waits) // TODO: characters stay in their rest pose
		{
			const auto* skeleton = find_moving_skeleton(model);
			const auto* longest = skeleton ? find_longest_animation(object, waits) : nullptr;
			return longest && !longest->streamKey && has_bones(skeleton, longest) ? longest : nullptr;
		}

		std::vector<animated_model> dump_event_models(const ScriptBundle* bundle)
		{
			std::vector<animated_model> models;
			for_each_object(bundle->object, [&](const ScriptBundleObject& object)
			{
				const auto* model = find_model(object);
				const auto* skeleton = find_moving_skeleton(model);
				const auto [first, second] = find_shot_animations(object);
				if (!skeleton || !first || !second || !has_bones(skeleton, first) || !has_bones(skeleton, second))
				{
					ZONETOOL_WARNING("scene event \"%s\": model \"%s\" has %u bones, animations %d %d", xhash_name(bundle->name).data(), model ? xhash_name(model->name).data() : "",
						xmodel::count_bones(model ? xmodel::find_skeleton(model) : nullptr), first != nullptr, second != nullptr);
					return;
				}

				const auto name = get_output_name(model);
				if (xmodel::dump_animated(model, name) && xanim::dump(first, first->looping) && xanim::dump(second, false))
				{
					models.emplace_back(name, xhash_name(second->name), xhash_name(first->name), first->looping);
				}
			});

			return models;
		}

		std::vector<animated_model> dump_models(const ScriptBundle* bundle, const bool waits)
		{
			std::vector<animated_model> models;
			for_each_object(bundle->object, [&](const ScriptBundleObject& object)
			{
				if (dump_object(object, waits))
				{
					const auto* model = find_model(object);
					models.emplace_back(get_output_name(model), xhash_name(find_animation(object, model, waits)->name));
				}
			});

			return models;
		}

		void write_bundle(const std::string& name, const std::vector<animated_model>& models)
		{
			utils::memory::allocator allocator;
			auto* bundle = allocator.allocate<target::ScriptBundle>();
			bundle->name = allocator.duplicate_string(name);
			bundle->type = zonetool::SL_GetString("scene");
			bundle->scope = target::SCRIPTBUNDLE_SCOPE_CLIENT; // sub_1401615A0
			const std::vector values
			{
				make_value("scenetype", "fxanim"),
				make_value("allowmultiple", "1", target::SCRIPTBUNDLE_VALUE_INT),
				make_value("vmtype", "client"),
				make_value("nextscenemode", "init"),
				make_value("name", name),
				make_value("type", "scene"),
			};
			bundle->kvpCount = static_cast<std::uint32_t>(values.size());
			bundle->kvps = copy_values(values, allocator);
			bundle->objectCount = static_cast<std::uint32_t>(models.size());
			bundle->objects = allocator.allocate_array<target::ScriptBundleObject>(models.size());
			for (auto i = 0u; i < models.size(); i++)
			{
				auto model = make_value("model", models[i].model, target::SCRIPTBUNDLE_VALUE_XMODEL);
				model.asset.model = allocator.allocate<target::XModel>();
				model.asset.model->name = allocator.duplicate_string(models[i].model);
				std::vector object_values
				{
					model,
					make_value("player", "1", target::SCRIPTBUNDLE_VALUE_INT),
					make_value("vmtype", "server"),
					make_animation_value("mainanim", models[i].animation, allocator),
					make_value("playerstance", "stand"),
					make_value("spawnoninit", "1", target::SCRIPTBUNDLE_VALUE_INT),
					make_value("name", std::format("{}_{}", name, i)),
					make_value("type", "prop"),
				};
				if (!models[i].first_animation.empty())
				{
					object_values.push_back(make_animation_value(models[i].first_loops ? "initanimloop" : "initanim", models[i].first_animation, allocator));
					object_values.push_back(make_value("deletewhenfinished", "1", target::SCRIPTBUNDLE_VALUE_INT));
				}

				bundle->objects[i].kvpCount = static_cast<std::uint32_t>(object_values.size());
				bundle->objects[i].kvps = copy_values(object_values, allocator);
			}

			write_asset(target::ASSET_TYPE_SCRIPTBUNDLE, bundle, name);
		}
	}

	const XModel* find_model(const ScriptBundleObject& object)
	{
		const auto values = get_values(object);
		const auto found = std::ranges::find(values, SCRIPT_BUNDLE_KEY_MODEL, &ScriptBundleKeyValue::key);
		return found != values.end() ? static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(found->hashValue))) : nullptr;
	}

	bool is_drawn(const XModel* model) // T9 has materials in no draw list
	{
		auto drawn = false;
		xmodel::for_each_triangle(model, [&](const float*, const float*, const float*, const xmodel::triangle_uvs&, const Material* material)
		{
			drawn |= material::get_world_list(material) != material::world_list::hidden;
		});

		return drawn;
	}

	bool dump_object(const ScriptBundleObject& object, const bool waits)
	{
		const auto* model = find_model(object);
		const auto* animation = find_animation(object, model, waits);
		if (!animation)
		{
			return false;
		}

		const auto name = get_output_name(model);
		try
		{
			return xmodel::dump_animated(model, name) && xanim::dump(animation);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("scene prop \"%s\": %s", name.data(), e.what());
			return false;
		}
	}

	namespace
	{
		std::string find_still_reason(const ScriptBundleObject& object, const bool waits) // empty without an animation
		{
			const auto* animation = find_longest_animation(object, waits);
			if (!animation)
			{
				return {};
			}

			const auto* model = find_model(object);
			const auto* skeleton = model ? xmodel::find_skeleton(model) : nullptr;
			const auto bone_count = xmodel::count_bones(skeleton);
			const auto text = std::format("animation \"{}\", {} frames, {} tracks: ", xhash_name(animation->name), animation->numframes, animation->boneNameCount);
			return text + (animation->streamKey ? "it is streamed" : !bone_count || bone_count > max_bones ? std::format("the model has {} bones", bone_count)
				: !has_bones(skeleton, animation) ? "the model lacks bones of it" : "the model or the animation is not converted");
		}

		void log_still_props(const std::vector<mapents::placed_scene>& scenes)
		{
			std::map<std::string, unsigned int> still;
			for (const auto& scene : scenes)
			{
				const auto* bundle = scene.plays ? static_cast<const ScriptBundle*>(db_find_asset(ASSET_TYPE_SCRIPTBUNDLE, scene.bundle)) : nullptr;
				if (!bundle)
				{
					continue;
				}

				for_each_object(bundle->object, [&](const ScriptBundleObject& object)
				{
					const auto* model = find_model(object);
					const auto reason = model && !dump_object(object, scene.waits) ? find_still_reason(object, scene.waits) : std::string();
					if (!reason.empty() && is_drawn(model))
					{
						still[std::format("\"{}\" stands still, {}", xhash_name(model->name), reason)]++;
					}
				});
			}

			for (const auto& [text, count] : still)
			{
				ZONETOOL_WARNING("scene props: %u x %s", count, text.data());
			}
		}
	}

	bool is_animated(const mapents::placed_scene& scene) // the others stand as static models
	{
		const auto* bundle = scene.plays ? static_cast<const ScriptBundle*>(db_find_asset(ASSET_TYPE_SCRIPTBUNDLE, scene.bundle)) : nullptr;
		return bundle && !dump_models(bundle, scene.waits).empty();
	}

	std::set<std::string> dump(const EntityList* entities)
	{
		std::set<std::string> bundles;
		auto count = 0u;
		const auto scenes = mapents::find_scenes(entities);
		for (const auto& scene : scenes)
		{
			const auto* bundle = scene.plays ? static_cast<const ScriptBundle*>(db_find_asset(ASSET_TYPE_SCRIPTBUNDLE, scene.bundle)) : nullptr;
			if (bundle && !bundles.contains(scene.bundle))
			{
				if (const auto models = dump_models(bundle, scene.waits); !models.empty())
				{
					write_bundle(scene.bundle, models);
					bundles.emplace(scene.bundle);
				}
			}

			count += scene.plays && bundles.contains(scene.bundle);
		}

		for (const auto* bundle : find_event_bundles())
		{
			if (const auto models = dump_event_models(bundle); !models.empty())
			{
				write_bundle(xhash_name(bundle->name), models);
				bundles.emplace(xhash_name(bundle->name));
			}
		}

		log_still_props(scenes);
		ZONETOOL_INFO("scene props: %u animated scenes, %zu script bundles", count, bundles.size());
		return bundles;
	}

	std::vector<std::string> find_sounds()
	{
		std::vector<std::string> sounds;
		for (const auto* bundle : find_event_bundles())
		{
			std::vector<const XAnim*> animations;
			find_animations(bundle->object, animations);
			for (const auto* animation : animations)
			{
				for (const auto& notify : std::span(animation->startupNotifies, animation->startupNotifyCount))
				{
					sounds.push_back(xhash_name(notify.effect));
				}
			}
		}

		return sounds;
	}

	event_script find_event_script()
	{
		event_script result;
		const auto* event = map_rules::find_scene_event();
		result.rumble = event && !event->rumble.empty() ? train::dump_rumble(xhash_from_name(event->rumble).value) : "";
		for (const auto* bundle : find_event_bundles())
		{
			result.bundles.push_back(xhash_name(bundle->name));
			for_each_object(bundle->object, [&](const ScriptBundleObject& object)
			{
				const auto* animation = find_shot_animations(object).second;
				for (const auto& notify : animation ? std::span(animation->notifies, animation->notifyCount) : std::span<const XAnimNotify>{})
				{
					if (!notify.effect.value && notify.time > 0.01f && notify.time < 1.0f) // napalm_rumble
					{
						result.rumble_seconds.push_back(notify.time / animation->frequency);
					}
				}
			});
		}

		return result;
	}
}
