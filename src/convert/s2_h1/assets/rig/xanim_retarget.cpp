#include <std_include.hpp>

#include "../../include.hpp"
#include "bone_rig.hpp"
#include "xanim_retarget.hpp"

namespace zonetool::s2::converter::h1::xanim_retarget
{
	namespace
	{
		namespace cs = zonetool::cast;
		using namespace bone_rig;

		constexpr std::array sides{"le", "ri"};
		constexpr std::array straight_fingers{"index", "mid", "thumb"};
		constexpr std::array palm_fingers{"ring", "pinky"};
		constexpr std::array thumb_web_fingers{"index", "thumb"};
		constexpr auto arm_rig_name = "viewmodel_base_viewhands";
		constexpr auto torso_tag = "tag_torso";
		constexpr auto s2_arm_root = "j_mainroot";

		struct arm_rigs
		{
			skeleton s2;
			skeleton h1;
			std::unordered_map<std::string, std::string> h1_to_s2;
			std::vector<bool> h1_arm_bones;
			std::vector<bool> s2_arm_bones;
			int s2_torso;
			int h1_torso;
		};

		std::optional<arm_rigs> loaded_rigs;
		bool rigs_attempted = false;

		std::string finger_bone(const char* finger, const char* side, const int joint)
		{
			return std::format("j_{}_{}_{}", finger, side, joint);
		}

		bool is_twist(const std::string& name)
		{
			return name.find("twist") != std::string::npos;
		}

		std::unordered_map<std::string, std::string> build_bone_map(const skeleton& h1, const skeleton& s2)
		{
			std::unordered_map<std::string, std::string> map;
			for (const auto* side : sides)
			{
				for (const auto* joint : {"shoulder", "elbow", "wrist"})
				{
					map.emplace(side_bone(joint, side), side_bone(joint, side));
				}

				for (const auto* finger : straight_fingers)
				{
					for (auto joint = 0; joint < 3; joint++)
					{
						map.emplace(finger_bone(finger, side, joint), finger_bone(finger, side, joint + 1));
					}
				}

				for (const auto* finger : palm_fingers)
				{
					map.emplace(side_bone(std::format("{}palm", finger).data(), side), finger_bone(std::format("meta{}", finger).data(), side, 1));
					for (auto joint = 0; joint < 3; joint++)
					{
						map.emplace(finger_bone(finger, side, joint), finger_bone(finger, side, joint + 1));
					}
				}

				for (const auto* tag : {"tag_weapon_left", "tag_weapon_right", "tag_knife_attach", "tag_knife_attach2"})
				{
					map.emplace(tag, tag);
				}
			}

			std::erase_if(map, [&](const auto& entry)
			{
				return !h1.has(entry.first) || !s2.has(entry.second);
			});

			return map;
		}

		int aim_child(const skeleton& rig, const int bone)
		{
			auto result = -1;
			for (auto i = 0u; i < rig.names.size(); i++)
			{
				if (rig.parents[i] == bone && rig.names[i].starts_with("j_") && !is_twist(rig.names[i]) && rig.names[i].find("sleave") == std::string::npos)
				{
					if (result >= 0)
					{
						return -1;
					}

					result = static_cast<int>(i);
				}
			}

			return result;
		}

		bool compute_anatomy(skeleton& rig, const std::unordered_map<std::string, std::string>& h1_to_rig)
		{
			const auto bone = [&](const std::string& h1_name)
			{
				const auto found = h1_to_rig.find(h1_name);
				return found == h1_to_rig.end() ? -1 : rig.find(found->second);
			};

			const auto position = [&](const int index)
			{
				return rig.bind_world[index].position;
			};

			const auto set_anatomy = [&](const int index, const cs::quat_t& frame)
			{
				rig.anatomy[index] = multiply(inverse(rig.bind_world[index].rotation), frame);
			};

			for (const auto* side : sides)
			{
				const auto shoulder = bone(side_bone("shoulder", side));
				const auto elbow = bone(side_bone("elbow", side));
				const auto wrist = bone(side_bone("wrist", side));
				const auto index = bone(finger_bone("index", side, 0));
				const auto mid = bone(finger_bone("mid", side, 0));
				const auto pinky = bone(finger_bone("pinky", side, 0));
				if (shoulder < 0 || elbow < 0 || wrist < 0 || index < 0 || mid < 0 || pinky < 0)
				{
					return false;
				}

				const auto arm_normal = bend_normal(position(shoulder), position(elbow), position(wrist));
				const auto palm_normal = normalize(cross(sub(position(index), position(wrist)), sub(position(pinky), position(wrist))));
				set_anatomy(shoulder, frame_rotation(sub(position(elbow), position(shoulder)), arm_normal));
				set_anatomy(elbow, frame_rotation(sub(position(wrist), position(elbow)), arm_normal));
				set_anatomy(wrist, frame_rotation(sub(position(mid), position(wrist)), palm_normal));

				for (const auto& rig_bone_name : h1_to_rig | std::views::values)
				{
					const auto joint = rig.find(rig_bone_name);
					if (joint < 0 || joint == shoulder || joint == elbow || joint == wrist || !rig_bone_name.starts_with("j_") || !rig.has_ancestor(joint, wrist))
					{
						continue;
					}

					const auto child = aim_child(rig, joint);
					const auto aim = child >= 0 ? sub(position(child), position(joint)) : sub(position(joint), position(rig.parents[joint]));
					set_anatomy(joint, frame_rotation(aim, palm_normal));
				}
			}

			return true;
		}

		std::vector<bool> find_arm_bones(const skeleton& rig, const std::vector<int>& roots)
		{
			std::vector<bool> result(rig.names.size());
			for (auto i = 0u; i < rig.names.size(); i++)
			{
				for (const auto root : roots)
				{
					if (root >= 0 && rig.has_ancestor(static_cast<int>(i), root))
					{
						result[i] = true;
					}
				}
			}

			return result;
		}

		std::optional<arm_rigs> load_rigs()
		{
			auto s2 = load_s2_skeleton(arm_rig_name);
			auto h1 = load_h1_skeleton(arm_rig_name);
			if (!s2 || !h1 || !s2->has(s2_arm_root) || !s2->has(torso_tag) || !h1->has(torso_tag))
			{
				ZONETOOL_WARNING("the s2 or h1 \"%s\" arm rig is not loaded, viewmodel anims keep the s2 arm bones", arm_rig_name);
				return {};
			}

			arm_rigs result{.s2 = std::move(*s2), .h1 = std::move(*h1)};
			result.s2_torso = result.s2.find(torso_tag);
			result.h1_torso = result.h1.find(torso_tag);
			result.h1_to_s2 = build_bone_map(result.h1, result.s2);

			std::unordered_map<std::string, std::string> h1_to_h1;
			for (const auto& h1_name : result.h1_to_s2 | std::views::keys)
			{
				h1_to_h1.emplace(h1_name, h1_name);
			}

			if (!compute_anatomy(result.h1, h1_to_h1) || !compute_anatomy(result.s2, result.h1_to_s2))
			{
				ZONETOOL_WARNING("the s2 and h1 \"%s\" arm rigs do not have the expected arm and finger bones", arm_rig_name);
				return {};
			}

			result.h1_arm_bones = find_arm_bones(result.h1, {result.h1.find("j_shoulder_le"), result.h1.find("j_shoulder_ri")});
			result.s2_arm_bones = find_arm_bones(result.s2, {result.s2.find(s2_arm_root)});
			return result;
		}

		const arm_rigs* get_rigs()
		{
			if (!rigs_attempted)
			{
				rigs_attempted = true;
				loaded_rigs = load_rigs();
			}

			return loaded_rigs ? &*loaded_rigs : nullptr;
		}

		class arm_solver
		{
		public:
			arm_solver(const arm_rigs& rigs, const std::unordered_map<std::string, bone_keys>& keys)
				: rigs_(rigs)
				, keys_(keys)
			{
				const auto& h1 = this->rigs_.h1;
				for (const auto* side : sides)
				{
					const auto shoulder = h1.bind_world[h1.find(side_bone("shoulder", side))].position;
					const auto elbow = h1.bind_world[h1.find(side_bone("elbow", side))].position;
					const auto wrist = h1.bind_world[h1.find(side_bone("wrist", side))].position;
					this->last_normal_.emplace(side, bend_normal(shoulder, elbow, wrist));
				}
			}

			std::vector<transform> solve(const std::uint32_t frame)
			{
				const auto& s2 = this->rigs_.s2;
				const auto& h1 = this->rigs_.h1;

				this->s2_locals_ = sample_locals(s2, this->keys_, frame);
				this->s2_world_ = forward_kinematics(s2, this->s2_locals_);

				this->h1_world_.assign(h1.names.size(), {});
				for (auto i = 0u; i < h1.names.size(); i++)
				{
					if (this->rigs_.h1_arm_bones[i])
					{
						continue;
					}

					const auto parent = h1.parents[i] < 0 ? transform{} : this->h1_world_[h1.parents[i]];
					const auto s2_bone = s2.find(h1.names[i]);
					this->h1_world_[i] = compose(parent, s2_bone >= 0 ? this->s2_locals_[s2_bone] : h1.pose_local[i]);
				}

				for (auto i = 0u; i < h1.names.size(); i++)
				{
					if (this->rigs_.h1_arm_bones[i])
					{
						this->h1_world_[i] = this->solve_bone(static_cast<int>(i));
					}
				}

				return to_locals(h1, this->h1_world_);
			}

		private:
			transform s2_anatomy(const int bone) const
			{
				const auto& world = this->s2_world_[bone];
				return {multiply(world.rotation, this->rigs_.s2.anatomy[bone]), world.position};
			}

			transform h1_anatomy(const int bone) const
			{
				const auto& world = this->h1_world_[bone];
				return {multiply(world.rotation, this->rigs_.h1.anatomy[bone]), world.position};
			}

			cs::quat_t h1_rotation(const int bone, const cs::quat_t& anatomy) const
			{
				return multiply(anatomy, inverse(this->rigs_.h1.anatomy[bone]));
			}

			transform bind_under_parent(const int bone) const
			{
				const auto parent = this->rigs_.h1.parents[bone];
				return compose(parent < 0 ? transform{} : this->h1_world_[parent], this->rigs_.h1.bind_local[bone]);
			}

			int s2_bone(const int h1_bone) const
			{
				const auto found = this->rigs_.h1_to_s2.find(this->rigs_.h1.names[h1_bone]);
				return found == this->rigs_.h1_to_s2.end() ? -1 : this->rigs_.s2.find(found->second);
			}

			const char* side_of(const int h1_bone) const
			{
				for (const auto* side : sides)
				{
					if (this->rigs_.h1.has_ancestor(h1_bone, this->rigs_.h1.find(side_bone("shoulder", side))))
					{
						return side;
					}
				}

				return nullptr;
			}

			transform solve_bone(const int bone)
			{
				const auto& name = this->rigs_.h1.names[bone];
				const auto* side = this->side_of(bone);
				if (side && name == side_bone("shoulder", side))
				{
					return this->solve_shoulder(bone, side);
				}

				if (side && name == side_bone("elbow", side))
				{
					return this->solve_elbow(bone, side);
				}

				if (is_twist(name))
				{
					return this->solve_twist(bone);
				}

				const auto s2 = this->s2_bone(bone);
				if (s2 < 0)
				{
					return this->bind_under_parent(bone);
				}

				if (side && name == side_bone("wrist", side))
				{
					return {this->h1_rotation(bone, this->s2_anatomy(s2).rotation), this->arms_.at(side).wrist};
				}

				return this->solve_finger_or_tag(bone, s2);
			}

			cs::vec3_t shoulder_start(const int shoulder, const char* side) const
			{
				const auto& s2 = this->rigs_.s2;
				const auto& h1 = this->rigs_.h1;
				const auto s2_shoulder = s2.find(side_bone("shoulder", side));
				const auto s2_offset = sub(to_local(this->s2_world_[this->rigs_.s2_torso], this->s2_world_[s2_shoulder].position),
					to_local(s2.bind_world[this->rigs_.s2_torso], s2.bind_world[s2_shoulder].position));
				const auto h1_offset = to_local(h1.bind_world[this->rigs_.h1_torso], h1.bind_world[shoulder].position);
				return to_world(this->h1_world_[this->rigs_.h1_torso], add(h1_offset, s2_offset));
			}

			transform solve_shoulder(const int shoulder, const char* side)
			{
				const auto& s2 = this->rigs_.s2;
				const auto& h1 = this->rigs_.h1;
				const auto elbow = h1.find(side_bone("elbow", side));
				const auto wrist = h1.find(side_bone("wrist", side));
				const auto s2_shoulder = this->s2_world_[s2.find(side_bone("shoulder", side))].position;
				const auto s2_elbow = this->s2_world_[s2.find(side_bone("elbow", side))].position;
				const auto s2_wrist = this->s2_world_[s2.find(side_bone("wrist", side))].position;

				const auto start = this->shoulder_start(shoulder, side);
				const auto upper = length(h1.bind_local[elbow].position);
				const auto lower = length(h1.bind_local[wrist].position);

				auto& last_normal = this->last_normal_.at(side);
				if (const auto normal = bend_normal(s2_shoulder, s2_elbow, s2_wrist); length(normal) > epsilon)
				{
					last_normal = normal;
				}

				auto& arm = this->arms_[side];
				arm = solve_two_bone(start, this->wrist_target(side), upper, lower, last_normal);
				return {this->h1_rotation(shoulder, frame_rotation(sub(arm.elbow, start), arm.normal)), start};
			}

			cs::vec3_t wrist_target(const char* side) const
			{
				const auto& s2 = this->rigs_.s2;
				const auto& h1 = this->rigs_.h1;
				const auto s2_wrist = s2.find(side_bone("wrist", side));
				const auto h1_wrist = h1.find(side_bone("wrist", side));

				cs::vec3_t s2_web{};
				cs::vec3_t h1_web{};
				for (const auto* finger : thumb_web_fingers)
				{
					const auto s2_joint = s2.find(finger_bone(finger, side, 1));
					const auto h1_joint = h1.find(finger_bone(finger, side, 0));
					if (s2_joint < 0 || h1_joint < 0)
					{
						return this->s2_world_[s2_wrist].position;
					}

					s2_web = add(s2_web, this->s2_world_[s2_joint].position);
					h1_web = add(h1_web, to_local(h1.bind_world[h1_wrist], h1.bind_world[h1_joint].position));
				}

				const auto rotation = this->h1_rotation(h1_wrist, this->s2_anatomy(s2_wrist).rotation);
				const auto weight = 1.0f / static_cast<float>(thumb_web_fingers.size());
				return sub(scale(s2_web, weight), cs::quat_rotate(rotation, scale(h1_web, weight)));
			}

			transform solve_elbow(const int elbow, const char* side) const
			{
				const auto& arm = this->arms_.at(side);
				return {this->h1_rotation(elbow, frame_rotation(sub(arm.wrist, arm.elbow), arm.normal)), arm.elbow};
			}

			transform solve_finger_or_tag(const int bone, const int s2) const
			{
				const auto& h1 = this->rigs_.h1;
				auto ancestor = h1.parents[bone];
				while (ancestor >= 0 && this->s2_bone(ancestor) < 0)
				{
					ancestor = h1.parents[ancestor];
				}

				if (ancestor < 0)
				{
					return this->bind_under_parent(bone);
				}

				const auto relative = compose(invert(this->s2_anatomy(this->s2_bone(ancestor))), this->s2_anatomy(s2));
				const auto anatomy = compose(this->h1_anatomy(ancestor), relative);
				if (h1.names[bone].starts_with("tag_"))
				{
					return {this->h1_rotation(bone, anatomy.rotation), anatomy.position};
				}

				const auto position = this->bind_under_parent(bone).position;
				const auto child = aim_child(h1, bone);
				const auto s2_child = child >= 0 ? this->s2_bone(child) : -1;
				if (s2_child < 0)
				{
					return {this->h1_rotation(bone, anatomy.rotation), position};
				}

				const auto palm_normal = cs::quat_rotate(this->s2_anatomy(s2).rotation, {{0.0f, 0.0f, 1.0f}});
				const auto s2_reach = length(sub(this->s2_world_[s2_child].position, this->s2_world_[s2].position));
				const auto h1_reach = length(h1.bind_local[child].position);
				const auto aim = scale(normalize(sub(this->s2_world_[s2_child].position, this->s2_world_[s2].position)), s2_reach > epsilon ? h1_reach : 0.0f);
				if (length(aim) <= epsilon)
				{
					return {this->h1_rotation(bone, anatomy.rotation), position};
				}

				return {this->h1_rotation(bone, frame_rotation(aim, palm_normal)), position};
			}

			transform solve_twist(const int twist) const
			{
				const auto& h1 = this->rigs_.h1;
				const auto parent = h1.parents[twist];
				const auto driver = aim_child(h1, parent);
				if (driver < 0 || parent < 0)
				{
					return this->bind_under_parent(twist);
				}

				const auto driver_world = this->h1_world_[driver];
				const auto driver_local = compose(invert(this->h1_world_[parent]), driver_world);
				const auto delta = multiply(driver_local.rotation, inverse(h1.bind_local[driver].rotation));
				const auto axis = normalize(h1.bind_local[driver].position);
				const auto weight = std::clamp(length(h1.bind_local[twist].position) / std::max(length(h1.bind_local[driver].position), epsilon), 0.0f, 1.0f);
				const auto twist_rotation = cs::quat_slerp(cs::quat_t{}, twist_about(delta, axis), weight);
				return compose(this->h1_world_[parent], {multiply(twist_rotation, h1.bind_local[twist].rotation), h1.bind_local[twist].position});
			}

			const arm_rigs& rigs_;
			const std::unordered_map<std::string, bone_keys>& keys_;
			std::vector<transform> s2_locals_;
			std::vector<transform> s2_world_;
			std::vector<transform> h1_world_;
			std::unordered_map<std::string, arm_pose> arms_;
			std::unordered_map<std::string, cs::vec3_t> last_normal_;
		};

		bool drives_s2_arms(const cs::animation_t& animation, const arm_rigs& rigs)
		{
			return std::ranges::any_of(animation.curves, [&](const cs::curve_t& curve)
			{
				const auto bone = rigs.s2.find(curve.node_name);
				return bone >= 0 && rigs.s2_arm_bones[bone];
			});
		}

		cs::animation_t retarget_animation(const cs::animation_t& animation, const arm_rigs& rigs, const std::uint32_t last_frame)
		{
			const auto& h1 = rigs.h1;
			const auto& s2 = rigs.s2;
			const auto keys = collect_keys(animation);

			// only the bones the s2 anim keys: a written tag_ads (or tag_view, tag_camera...) holds its bind pose and fights
			// the anims that do drive it, so ADS_UP blended with an idle that keys tag_ads never reaches the sight
			const auto written = [&](const int bone)
			{
				return rigs.h1_arm_bones[bone] || (s2.has(h1.names[bone]) && keys.contains(h1.names[bone]));
			};

			const auto replaced = [&](const std::string& name)
			{
				const auto s2_bone = s2.find(name);
				const auto h1_bone = h1.find(name);
				return (s2_bone >= 0 && (rigs.s2_arm_bones[s2_bone] || s2_bone == s2.find(s2_arm_root))) || (h1_bone >= 0 && written(h1_bone));
			};

			cs::animation_t result{.name = animation.name, .framerate = animation.framerate, .looping = animation.looping};
			std::ranges::copy_if(animation.bones, std::back_inserter(result.bones), [&](const cs::bone_t& bone)
			{
				return !replaced(bone.name);
			});
			std::ranges::copy_if(animation.curves, std::back_inserter(result.curves), [&](const cs::curve_t& curve)
			{
				return !replaced(curve.node_name);
			});

			std::vector<std::vector<transform>> poses;
			arm_solver solver(rigs, keys);
			for (auto frame = 0u; frame <= last_frame; frame++)
			{
				poses.emplace_back(solver.solve(frame));
			}

			for (auto bone = 0; bone < static_cast<int>(h1.names.size()); bone++)
			{
				if (written(bone))
				{
					add_bone_curves(result.curves, h1.names[bone], poses, bone);
				}
			}

			return result;
		}

		void copy_bone_data(const XAnimParts* source, XAnimParts* target)
		{
			target->dataByteCount = source->dataByteCount;
			target->dataShortCount = source->dataShortCount;
			target->dataIntCount = source->dataIntCount;
			std::memcpy(target->boneCount, source->boneCount, sizeof(target->boneCount));
			target->randomDataByteCount = source->randomDataByteCount;
			target->randomDataShortCount = source->randomDataShortCount;
			target->randomDataIntCount = source->randomDataIntCount;
			target->indexCount = source->indexCount;
			target->names = source->names;
			target->dataByte = source->dataByte;
			target->dataShort = source->dataShort;
			target->dataInt = source->dataInt;
			target->randomDataShort = source->randomDataShort;
			target->randomDataByte = source->randomDataByte;
			target->randomDataInt = source->randomDataInt;
			target->indices = source->indices;
		}
	}

	bool retarget(XAnimParts* parts, std::optional<zone_memory>& memory)
	{
		const auto* rigs = get_rigs();
		if (!rigs || parts->assetType == XANIM_ASSET_TYPE_ADDITIVE)
		{
			return false;
		}

		cs::animation_t animation;
		try
		{
			animation = cast_xanim::to_animation(parts);
		}
		catch (const std::exception& ex)
		{
			ZONETOOL_WARNING("xanim \"%s\": %s, not retargeted", parts->name, ex.what());
			return false;
		}

		if (!drives_s2_arms(animation, *rigs))
		{
			return false;
		}

		const auto result = retarget_animation(animation, *rigs, parts->numframes);
		const XAnimParts* retargeted{};
		for (auto size = 2ull * 1024 * 1024; !retargeted; size *= 2)
		{
			try
			{
				retargeted = cast_xanim::from_animation(result, &memory.emplace(size));
			}
			catch (const std::runtime_error&)
			{
				if (size >= 256ull * 1024 * 1024)
				{
					throw;
				}
			}
		}
		if (retargeted->numframes != parts->numframes)
		{
			ZONETOOL_WARNING("xanim \"%s\": the retargeted anim has %u frames, the s2 anim has %u, not retargeted", parts->name, retargeted->numframes, parts->numframes);
			return false;
		}

		copy_bone_data(retargeted, parts);
		return true;
	}
}
