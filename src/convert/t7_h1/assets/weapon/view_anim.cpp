#include <std_include.hpp>
#include "view_anim.hpp"
#include "../sound.hpp"
#include "../xmodel/skeleton.hpp"

#include <h1/assets/xanim.hpp>
#include <iw7_h1/assets/rig/xanim_retarget.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/xanim.hpp>

namespace zonetool::t7::converter::h1::view_anim
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;
		namespace retarget = zonetool::iw7::converter::h1::xanim_retarget;
		namespace tracks = zonetool::iw7::converter::h1::xanim_tracks;

		constexpr auto arms_model = "c_t7_mp_warrior_viewarms1_skin1"; // every view arm model of BO3 has this skeleton
		constexpr auto ads_bone = "tag_ads";
		constexpr auto ads_swap_fraction = 0.9f; // 0x14044D1B2
		constexpr auto min_ads_frames = 200u; // the swap takes one
		constexpr auto gun_bone = "tag_weapon";
		constexpr std::string_view left_suffix = "_le";

		const hip_pose no_pose{{{0.0f, 0.0f, 0.0f, 1.0f}}, {}};

		struct view_track
		{
			std::vector<tracks::bone_track> bones;
			std::uint32_t last_frame;
		};

		std::unordered_map<hands, std::shared_ptr<const retarget::arm_rigs>> arm_rigs;
		std::unordered_map<std::string, std::vector<std::pair<hip_pose, std::string>>> anims;
		std::unordered_map<std::string, std::vector<std::string>> anim_sounds;

		std::string palm_bone(const char* finger, const char* side)
		{
			return std::format("j_{}base_{}", finger, side);
		}

		const XAnimParts* find_anim(const XAnimParts* asset)
		{
			return asset && asset->name && asset->name[0] == ',' ? stage::find_asset<XAnimParts>(ASSET_TYPE_XANIMPARTS, asset->name + 1) : asset;
		}

		std::optional<bone_rig::skeleton> load_arms(const char* gun_parent)
		{
			const auto* model = stage::find_asset<XModel>(ASSET_TYPE_XMODEL, arms_model);
			if (!model || !model->boneNames || !model->baseMat)
			{
				return {};
			}

			bone_rig::skeleton arms;
			const auto* angles = reinterpret_cast<const XModelAngle*>(model->tagAngles);
			const auto* positions = reinterpret_cast<const vec3_t*>(model->tagPositions);
			for (auto i = 0; i < model->numBones; i++)
			{
				const auto child = i - model->numRootBones;
				arms.names.emplace_back(SL_ConvertToString(static_cast<std::uint32_t>(model->boneNames[i])));
				arms.parents.emplace_back(child < 0 ? -1 : i - model->parentList[child]);
				arms.bind_world.emplace_back(bone_rig::to_transform(model->baseMat[i]));
				if (child < 0)
				{
					arms.pose_local.emplace_back(arms.bind_world.back());
					continue;
				}

				const auto unpack = [](const short value) { return half_float::half_to_float(value); };
				arms.pose_local.push_back({cast::quat_normalize({{unpack(angles[child].x), unpack(angles[child].y), unpack(angles[child].z), unpack(angles[child].w)}}),
					{{positions[child][0], positions[child][1], positions[child][2]}}});
			}

			const auto parent = static_cast<int>(std::ranges::find(arms.names, gun_parent) - arms.names.begin());
			if (parent == static_cast<int>(arms.names.size()))
			{
				return {};
			}

			arms.names.emplace_back(gun_bone);
			arms.parents.emplace_back(parent);
			arms.bind_world.emplace_back(arms.bind_world[parent]);
			arms.pose_local.push_back(no_pose);
			arms.finish();
			return arms;
		}

		const retarget::arm_rigs& get_arm_rigs(const hands shown)
		{
			auto& rigs = arm_rigs[shown];
			if (!rigs)
			{
				const auto* gun_parent = shown == hands::left ? "tag_weapon_left" : "tag_weapon_right";
				rigs = retarget::make_rigs(load_arms(gun_parent), {bone_rig::body_tag, gun_bone, palm_bone, true});
				if (!rigs)
				{
					throw std::runtime_error(std::format("the arms \"{}\" or H1's are not loaded", arms_model));
				}
			}

			return *rigs;
		}

		bool is_left_gun_bone(const std::string& name)
		{
			return name.starts_with("tag_") && name.ends_with(left_suffix);
		}

		// H1 draws the gun of each hand with its own anims, BO3 moves both guns in one
		void keep_gun(std::vector<tracks::bone_track>& bones, const hands shown)
		{
			if (shown != hands::left)
			{
				std::erase_if(bones, [](const tracks::bone_track& bone) { return is_left_gun_bone(bone.name); });
				return;
			}

			std::unordered_set<std::string> gun_bones;
			for (const auto& bone : bones)
			{
				if (is_left_gun_bone(bone.name))
				{
					gun_bones.insert(bone.name.substr(0, bone.name.size() - left_suffix.size()));
				}
			}

			std::erase_if(bones, [&](const tracks::bone_track& bone) { return gun_bones.contains(bone.name); });
			for (auto& bone : bones)
			{
				if (is_left_gun_bone(bone.name))
				{
					bone.name.resize(bone.name.size() - left_suffix.size());
				}
			}
		}

		void hide_other_arm(std::vector<tracks::bone_track>& bones, const hands shown)
		{
			if (shown == hands::both)
			{
				return;
			}

			const auto shoulder = bone_rig::side_bone("shoulder", shown == hands::left ? "ri" : "le");
			for (auto& bone : bones)
			{
				if (bone.name == shoulder)
				{
					bone.translation = {{0, {{-xmodel::skeleton::hidden_distance, 0.0f, 0.0f}}}};
				}
			}
		}

		view_track decode(const XAnimParts* asset, utils::memory::allocator& allocator)
		{
			const auto* source = stage::xanim::convert(const_cast<XAnimParts*>(asset), allocator);
			auto bones = tracks::decode(source);
			for (auto& bone : bones)
			{
				if (bone.rotation.empty())
				{
					bone.rotation.emplace_back(0, cast::quat_t{}); // not the rest pose
				}
			}

			return {std::move(bones), source->numframes};
		}

		std::string rumble_note(const std::string_view rumble)
		{
			if (rumble == "reload_small")
			{
				return "viewmodel_small";
			}

			if (rumble == "reload_medium" || rumble == "reload_clipin" || rumble == "reload_clipout" || rumble == "reload_rechamber")
			{
				return "viewmodel_medium";
			}

			return rumble == "reload_large" ? "viewmodel_large" : "";
		}

		void convert_notes(const XAnimParts* asset, target::XAnimParts* new_asset, std::vector<std::string>& sounds, utils::memory::allocator& allocator)
		{
			std::vector<std::pair<std::string, float>> notes;
			for (const auto& note : std::span(asset->notify, asset->notifyCount))
			{
				const std::string_view type = SL_ConvertToString(static_cast<std::uint32_t>(note.type));
				const std::string value = SL_ConvertToString(static_cast<std::uint32_t>(note.param1));
				auto name = type == "sound" ? sound::use_foley(value) : type == "rumble" ? rumble_note(value) : "";
				if (name.empty())
				{
					continue;
				}

				if (type == "sound" && !std::ranges::contains(sounds, name))
				{
					sounds.emplace_back(name);
				}

				notes.emplace_back(std::move(name), note.time);
			}

			std::ranges::stable_sort(notes, {}, &std::pair<std::string, float>::second);
			notes.emplace_back("end", 1.0f);
			if (notes.size() > std::numeric_limits<unsigned char>::max())
			{
				throw std::runtime_error(std::format("{} notetracks", notes.size()));
			}

			new_asset->notifyCount = static_cast<unsigned char>(notes.size());
			new_asset->notify = allocator.allocate_array<target::XAnimNotifyInfo>(notes.size());
			for (auto i = 0u; i < notes.size(); i++)
			{
				new_asset->notify[i].name = static_cast<target::scr_string_t>(SL_GetString(notes[i].first.data()));
				new_asset->notify[i].time = notes[i].second;
			}
		}

		void dump(const XAnimParts* asset, const std::string& name, const std::vector<tracks::bone_track>& bones, const std::uint32_t last_frame, utils::memory::allocator& allocator)
		{
			auto* new_asset = allocator.allocate<target::XAnimParts>();
			new_asset->name = name.data();
			new_asset->numframes = static_cast<unsigned short>(last_frame);
			new_asset->flags = asset->bLoop ? target::ANIM_LOOP : 0;
			new_asset->assetType = asset->assetType;
			new_asset->framerate = asset->numframes ? asset->framerate * static_cast<float>(last_frame) / static_cast<float>(asset->numframes) : asset->framerate;
			new_asset->frequency = asset->frequency;
			convert_notes(asset, new_asset, anim_sounds[name], allocator);
			tracks::encode(new_asset, bones, allocator);
			target::xanim_parts::dump(new_asset);
			add_csv_row("xanim", name);
		}

		bool is_near(const hip_pose& a, const hip_pose& b)
		{
			const auto distance = bone_rig::length(bone_rig::sub(a.position, b.position));
			return distance < 0.01f && std::abs(cast::quat_dot(a.rotation, b.rotation)) > 0.99999f;
		}

		void set_hip(std::vector<tracks::bone_track>& bones, const hip_pose& hip)
		{
			const auto is_body = [](const tracks::bone_track& bone) { return bone.name == bone_rig::body_tag; };
			if (std::ranges::any_of(bones, is_body))
			{
				throw std::runtime_error("it moves tag_torso"); // the ADS anim owns it
			}

			bones.push_back({bone_rig::body_tag, {{0, hip.rotation}}, {{0, hip.position}}});
		}

		void add_scope_swap(std::vector<tracks::bone_track>& bones, const bool is_up, const std::uint32_t last_frame)
		{
			namespace skeleton = xmodel::skeleton;
			const auto swap = static_cast<std::uint32_t>(std::lround((is_up ? ads_swap_fraction : 1.0f - ads_swap_fraction) * static_cast<float>(last_frame)));
			for (const auto* name : {skeleton::hip_bone, skeleton::ads_bone})
			{
				const cast::vec3_t moved{{name == skeleton::hip_bone ? -skeleton::hidden_distance : skeleton::hidden_distance, 0.0f, 0.0f}};
				const std::vector<std::pair<std::uint32_t, cast::vec3_t>> keys{{0, is_up ? cast::vec3_t{} : moved}, {swap - 1, is_up ? cast::vec3_t{} : moved},
					{swap, is_up ? moved : cast::vec3_t{}}, {last_frame, is_up ? moved : cast::vec3_t{}}};
				for (const auto* suffix : {"", skeleton::taken_suffix})
				{
					bones.push_back({std::string(name) + suffix, {}, keys});
				}
			}
		}

		std::vector<tracks::bone_track> convert_ads(view_track& anim, const hip_pose& hip)
		{
			const auto keys = tracks::to_keys(anim.bones);
			const auto from_hip = bone_rig::invert(hip);
			tracks::bone_track track{.name = ads_bone};
			const auto steps = anim.last_frame ? (min_ads_frames + anim.last_frame - 1) / anim.last_frame : 1;
			for (auto frame = 0u; frame <= anim.last_frame; frame++)
			{
				const auto torso = bone_rig::sample_local(keys, bone_rig::body_tag, no_pose, frame);
				const auto place = bone_rig::compose(torso, from_hip);
				track.rotation.emplace_back(frame * steps, place.rotation);
				track.translation.emplace_back(frame * steps, place.position);
			}

			const auto distance = [&](const std::uint32_t frame)
			{
				return bone_rig::length(bone_rig::sub(bone_rig::sample_local(keys, bone_rig::body_tag, no_pose, frame).position, hip.position));
			};

			const auto is_up = distance(0) <= distance(anim.last_frame);
			anim.last_frame *= steps;
			std::vector bones{track};
			add_scope_swap(bones, is_up, anim.last_frame);
			return bones;
		}

		using bone_tracks = std::vector<tracks::bone_track>;

		std::string use(const XAnimParts* asset, const hip_pose& hip, const std::string& suffix, const std::function<bone_tracks(view_track&)>& convert_bones)
		{
			asset = find_anim(asset);
			if (!asset || !asset->name)
			{
				return {};
			}

			const auto base = asset->name + suffix;
			auto& poses = anims[base];
			const auto known = std::ranges::find_if(poses, [&](const auto& pose) { return is_near(pose.first, hip); });
			if (known != poses.end())
			{
				return known->second;
			}

			auto name = poses.empty() ? base : std::format("{}_hip{}", base, poses.size());
			try
			{
				utils::memory::allocator allocator;
				auto anim = decode(asset, allocator);
				const auto bones = convert_bones(anim);
				dump(asset, name, bones, anim.last_frame, allocator);
			}
			catch (const std::exception& e)
			{
				ZONETOOL_WARNING("XAnim \"%s\" is not converted: %s", asset->name, e.what());
				name.clear();
			}

			return poses.emplace_back(hip, name).second;
		}
	}

	hip_pose find_hip(const XAnimParts* ads_up)
	{
		ads_up = find_anim(ads_up);
		if (!ads_up)
		{
			return no_pose;
		}

		utils::memory::allocator allocator;
		const auto keys = tracks::to_keys(decode(ads_up, allocator).bones);
		return bone_rig::sample_local(keys, bone_rig::body_tag, no_pose, 0);
	}

	int length(const XAnimParts* asset)
	{
		asset = find_anim(asset);
		return asset && asset->framerate > 0.0f ? static_cast<int>(std::lround(static_cast<float>(asset->numframes) / asset->framerate * 1000.0f)) : 0;
	}

	std::string use_arms(const XAnimParts* asset, const hip_pose& hip, const hands shown)
	{
		const auto* suffix = shown == hands::left ? "_l" : shown == hands::right ? "_r" : "";
		return use(asset, hip, suffix, [&](view_track& anim)
		{
			keep_gun(anim.bones, shown);
			set_hip(anim.bones, hip);
			auto bones = retarget::retarget_tracks(anim.bones, tracks::to_keys(anim.bones), get_arm_rigs(shown), anim.last_frame);
			hide_other_arm(bones, shown);
			return bones;
		});
	}

	std::string use_ads(const XAnimParts* asset, const hip_pose& hip)
	{
		return use(asset, hip, {}, [&](view_track& anim) { return convert_ads(anim, hip); });
	}

	std::string use_additive(const XAnimParts* asset)
	{
		return use(asset, no_pose, {}, [](const view_track& anim) { return anim.bones; });
	}

	const std::vector<std::string>& sounds(const std::string& name)
	{
		return anim_sounds[name];
	}

	void finish()
	{
		arm_rigs.clear();
		anims.clear();
		anim_sounds.clear();
	}
}
