#include <std_include.hpp>
#include "scene_props.hpp"
#include "xanim.hpp"
#include "xmodel.hpp"

namespace zonetool::t9::converter::t7::scene_props
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto max_bones = 64u;

		struct animated_model
		{
			std::string model;
			std::string animation;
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

		std::vector<animated_model> dump_models(const ScriptBundle* bundle)
		{
			std::vector<animated_model> models;
			for_each_object(bundle->object, [&](const ScriptBundleObject& object)
			{
				if (dump_object(object))
				{
					const auto* model = find_model(object);
					models.emplace_back(get_output_name(model), xhash_name(find_animation(object, model)->name));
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
				auto animation = make_value("mainanim", models[i].animation, target::SCRIPTBUNDLE_VALUE_XANIM);
				animation.asset.anim = allocator.allocate<target::XAnimParts>();
				animation.asset.anim->name = allocator.duplicate_string(models[i].animation);
				const std::vector object_values
				{
					model,
					make_value("player", "1", target::SCRIPTBUNDLE_VALUE_INT),
					make_value("vmtype", "server"),
					animation,
					make_value("playerstance", "stand"),
					make_value("spawnoninit", "1", target::SCRIPTBUNDLE_VALUE_INT),
					make_value("name", std::format("{}_{}", name, i)),
					make_value("type", "prop"),
				};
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

	const XAnim* find_animation(const ScriptBundleObject& object, const XModel* model) // TODO: characters stay in their rest pose
	{
		const auto* skeleton = model ? xmodel::find_skeleton(model) : nullptr;
		const auto bone_count = xmodel::count_bones(skeleton);
		if (bone_count < 2 || bone_count > max_bones)
		{
			return nullptr;
		}

		std::vector<const XAnim*> animations;
		find_animations(object, animations);
		const auto longest = std::ranges::max_element(animations, {}, &XAnim::numframes);
		return longest != animations.end() && !(*longest)->streamKey && !xanim::has_root_motion(*longest) && has_bones(skeleton, *longest) ? *longest : nullptr;
	}

	bool dump_object(const ScriptBundleObject& object)
	{
		const auto* model = find_model(object);
		const auto* animation = find_animation(object, model);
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

	std::set<std::string> dump(const EntityList* entities)
	{
		std::set<std::string> bundles;
		auto count = 0u;
		for (const auto& scene : mapents::find_scenes(entities))
		{
			const auto* bundle = scene.plays ? static_cast<const ScriptBundle*>(db_find_asset(ASSET_TYPE_SCRIPTBUNDLE, scene.bundle)) : nullptr;
			if (bundle && !bundles.contains(scene.bundle))
			{
				if (const auto models = dump_models(bundle); !models.empty())
				{
					write_bundle(scene.bundle, models);
					bundles.emplace(scene.bundle);
				}
			}

			count += scene.plays && bundles.contains(scene.bundle);
		}

		ZONETOOL_INFO("scene props: %u animated scenes, %zu script bundles", count, bundles.size());
		return bundles;
	}
}
