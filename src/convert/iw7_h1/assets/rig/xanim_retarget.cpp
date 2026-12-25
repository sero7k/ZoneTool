#include <std_include.hpp>

#include "../../include.hpp"
#include "../techset.hpp"
#include "xanim_retarget.hpp"
#include "xanim_tracks.hpp"

namespace zonetool::iw7::converter::h1::xanim_retarget
{
	using namespace zonetool::bone_rig;

	struct arm_rigs
	{
		skeleton iw7;
		skeleton h1;
		std::unordered_map<std::string, std::string> h1_to_iw7;
		std::vector<bool> h1_arm_bones;
		std::vector<bool> iw7_body_bones;
		int iw7_body;
		int iw7_gun;
		int h1_body;
		int h1_weapon;
		bool keeps_arm_directions;
	};

	namespace
	{
		namespace cs = zonetool::cast;

		constexpr std::array sides{"le", "ri"};
		constexpr std::array fingers{"index", "mid", "ring", "pinky", "thumb"};
		constexpr std::array thumb_web_fingers{"index", "thumb"};
		constexpr auto h1_first_finger_joint = 0;
		constexpr auto iw7_first_finger_joint = 1;

		std::shared_ptr<const arm_rigs> loaded_rigs;
		bool rigs_attempted = false;

		std::string finger_bone(const char* finger, const char* side, const int joint)
		{
			return std::format("j_{}_{}_{}", finger, side, joint);
		}

		bool is_twist(const std::string& name)
		{
			return name.find("twist") != std::string::npos;
		}

		std::unordered_map<std::string, std::string> build_bone_map(const skeleton& iw7, const skeleton& h1, const source_bones& bones)
		{
			std::unordered_map<std::string, std::string> map;
			for (const auto* side : sides)
			{
				for (const auto* joint : {"shoulder", "elbow", "wrist"})
				{
					map.emplace(side_bone(joint, side), side_bone(joint, side));
				}

				map.emplace(side_bone("pinkypalm", side), bones.palm("pinky", side));
				map.emplace(side_bone("ringpalm", side), bones.palm("ring", side));
				for (const auto* finger : fingers)
				{
					for (auto joint = 0; joint < 3; joint++)
					{
						map.emplace(finger_bone(finger, side, h1_first_finger_joint + joint), finger_bone(finger, side, iw7_first_finger_joint + joint));
					}
				}

				const auto shoulder = h1.find(side_bone("shoulder", side));
				for (auto i = 0u; i < h1.names.size(); i++)
				{
					if (h1.names[i].starts_with("tag_") && h1.has_ancestor(static_cast<int>(i), shoulder) && iw7.has(h1.names[i]))
					{
						map.emplace(h1.names[i], h1.names[i]);
					}
				}
			}

			std::erase_if(map, [&](const auto& entry)
			{
				return !h1.has(entry.first) || !iw7.has(entry.second);
			});

			return map;
		}

		int aim_child(const skeleton& rig, const int bone)
		{
			auto result = -1;
			for (auto i = 0u; i < rig.names.size(); i++)
			{
				if (rig.parents[i] == bone && rig.names[i].starts_with("j_") && !is_twist(rig.names[i]))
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
				const auto index = bone(finger_bone("index", side, h1_first_finger_joint));
				const auto mid = bone(finger_bone("mid", side, h1_first_finger_joint));
				const auto pinky = bone(finger_bone("pinky", side, h1_first_finger_joint));
				if (shoulder < 0 || elbow < 0 || wrist < 0 || index < 0 || mid < 0 || pinky < 0)
				{
					return false;
				}

				const auto arm_normal = bend_normal(position(shoulder), position(elbow), position(wrist));
				const auto palm_normal = normalize(cross(sub(position(index), position(wrist)), sub(position(pinky), position(wrist))));
				if (length(arm_normal) < epsilon || length(palm_normal) < epsilon)
				{
					return false;
				}

				set_anatomy(shoulder, frame_rotation(sub(position(elbow), position(shoulder)), arm_normal));
				set_anatomy(elbow, frame_rotation(sub(position(wrist), position(elbow)), arm_normal));
				set_anatomy(wrist, frame_rotation(sub(position(mid), position(wrist)), palm_normal));

				for (const auto& rig_bone_name : h1_to_rig | std::views::values)
				{
					const auto joint = rig.find(rig_bone_name);
					if (joint == shoulder || joint == elbow || joint == wrist || !rig_bone_name.starts_with("j_") || !rig.has_ancestor(joint, wrist))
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

		std::vector<bool> find_h1_arm_bones(const skeleton& h1)
		{
			std::vector<bool> arm_bones(h1.names.size());
			for (const auto* side : sides)
			{
				const auto shoulder = h1.find(side_bone("shoulder", side));
				for (auto i = 0u; i < h1.names.size(); i++)
				{
					arm_bones[i] = arm_bones[i] || h1.has_ancestor(static_cast<int>(i), shoulder);
				}
			}

			return arm_bones;
		}

		std::vector<bool> find_iw7_body_bones(const skeleton& iw7, const char* arms_root)
		{
			const auto root = iw7.find(arms_root);
			std::vector<bool> body_bones;
			for (auto i = 0u; i < iw7.names.size(); i++)
			{
				body_bones.emplace_back(iw7.has_ancestor(static_cast<int>(i), root));
			}

			return body_bones;
		}

		std::optional<skeleton> load_h1_rig()
		{
			std::optional<skeleton> rig;
			techset::read_h1_zone("common_mp", [&](const zonetool::h1::loaded_zone& zone)
			{
				for (const auto& asset : zone.assets)
				{
					const auto* model = static_cast<const zonetool::h1::XModel*>(asset.header);
					if (!asset.referenced && asset.type == zonetool::h1::ASSET_TYPE_XMODEL && !std::strcmp(model->name, "viewmodel_base_viewhands"))
					{
						rig = load_skeleton<zonetool::h1::XModel, zonetool::h1::DObjAnimMat>(model);
					}
				}
			});

			return rig;
		}

		std::string iw7_palm_bone(const char* finger, const char* side)
		{
			return finger_bone(std::format("meta{}", finger).data(), side, iw7_first_finger_joint);
		}

		std::shared_ptr<const arm_rigs> load_rigs()
		{
			const auto* iw7_model = db_find_x_asset_header_safe(ASSET_TYPE_XMODEL, "viewmodel_base_viewhands_iw7").model;
			auto rigs = make_rigs(load_skeleton<XModel, DObjAnimMat>(iw7_model), {"j_mainroot", "j_gun", iw7_palm_bone, false});
			if (!rigs)
			{
				ZONETOOL_WARNING("the iw7 \"viewmodel_base_viewhands_iw7\" or h1 \"viewmodel_base_viewhands\" arm rig is not loaded or has another bind pose, viewmodel anims keep the iw7 arm bones");
			}

			return rigs;
		}

		const arm_rigs* get_rigs()
		{
			if (!rigs_attempted)
			{
				rigs_attempted = true;
				loaded_rigs = load_rigs();
			}

			return loaded_rigs.get();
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
				const auto& iw7 = this->rigs_.iw7;
				const auto& h1 = this->rigs_.h1;

				this->iw7_world_ = forward_kinematics(iw7, sample_locals(iw7, this->keys_, frame));
				this->h1_world_.assign(h1.names.size(), {});
				for (auto i = 0u; i < h1.names.size(); i++)
				{
					const auto parent = h1.parents[i] < 0 ? transform{} : this->h1_world_[h1.parents[i]];
					const auto iw7_bone = iw7.find(h1.names[i]);
					if (!this->rigs_.h1_arm_bones[i] && iw7_bone >= 0)
					{
						this->h1_world_[i] = this->iw7_world_[iw7_bone];
					}
					else
					{
						this->h1_world_[i] = compose(parent, h1.bind_local[i]);
					}
				}

				for (auto i = 0u; i < h1.names.size(); i++)
				{
					if (this->rigs_.h1_arm_bones[i] && !is_twist(h1.names[i]))
					{
						this->h1_world_[i] = this->solve_bone(static_cast<int>(i));
					}
				}

				std::vector<transform> h1_locals(h1.names.size());
				for (auto i = 0u; i < h1.names.size(); i++)
				{
					if (this->rigs_.h1_arm_bones[i] && is_twist(h1.names[i]))
					{
						h1_locals[i] = this->solve_twist(static_cast<int>(i));
						this->h1_world_[i] = compose(this->h1_world_[h1.parents[i]], h1_locals[i]);
					}
				}

				for (auto i = 0u; i < h1.names.size(); i++)
				{
					if (!this->rigs_.h1_arm_bones[i] || !is_twist(h1.names[i]))
					{
						h1_locals[i] = h1.parents[i] < 0 ? this->h1_world_[i] : compose(invert(this->h1_world_[h1.parents[i]]), this->h1_world_[i]);
					}
				}

				return h1_locals;
			}

		private:
			transform iw7_anatomy(const int bone) const
			{
				const auto& world = this->iw7_world_[bone];
				return {multiply(world.rotation, this->rigs_.iw7.anatomy[bone]), world.position};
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

			int iw7_bone(const int h1_bone) const
			{
				const auto found = this->rigs_.h1_to_iw7.find(this->rigs_.h1.names[h1_bone]);
				return found == this->rigs_.h1_to_iw7.end() ? -1 : this->rigs_.iw7.find(found->second);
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

				const auto iw7 = this->iw7_bone(bone);
				if (iw7 < 0)
				{
					return this->bind_under_parent(bone);
				}

				if (side && name == side_bone("wrist", side))
				{
					return {this->h1_rotation(bone, this->iw7_anatomy(iw7).rotation), this->arms_.at(side).hand};
				}

				return this->solve_finger_or_tag(bone, iw7);
			}

			cs::vec3_t shoulder_target(const char* side) const
			{
				const auto& iw7 = this->rigs_.iw7;
				const auto& h1 = this->rigs_.h1;
				const auto iw7_shoulder = iw7.find(side_bone("shoulder", side));
				const auto h1_shoulder = h1.find(side_bone("shoulder", side));

				const auto iw7_offset = sub(to_local(this->iw7_world_[this->rigs_.iw7_body], this->iw7_world_[iw7_shoulder].position),
					to_local(iw7.bind_world[this->rigs_.iw7_body], iw7.bind_world[iw7_shoulder].position));
				const auto h1_offset = to_local(h1.bind_world[this->rigs_.h1_body], h1.bind_world[h1_shoulder].position);
				return to_world(this->h1_world_[this->rigs_.h1_body], add(h1_offset, iw7_offset));
			}

			transform solve_shoulder(const int shoulder, const char* side)
			{
				const auto& iw7 = this->rigs_.iw7;
				const auto& h1 = this->rigs_.h1;
				const auto elbow = h1.find(side_bone("elbow", side));
				const auto wrist = h1.find(side_bone("wrist", side));
				const auto iw7_shoulder = this->iw7_world_[iw7.find(side_bone("shoulder", side))].position;
				const auto iw7_elbow = this->iw7_world_[iw7.find(side_bone("elbow", side))].position;
				const auto iw7_wrist = this->iw7_world_[iw7.find(side_bone("wrist", side))].position;

				const auto upper = length(h1.bind_local[elbow].position);
				const auto lower = length(h1.bind_local[wrist].position);

				auto& last_normal = this->last_normal_.at(side);
				if (const auto normal = bend_normal(iw7_shoulder, iw7_elbow, iw7_wrist); length(normal) > epsilon)
				{
					last_normal = normal;
				}

				auto& arm = this->arms_[side];
				auto start = this->shoulder_target(side);
				const auto hand = this->hand_position(side);
				if (this->rigs_.keeps_arm_directions)
				{
					const auto elbow_position = add(hand, scale(normalize(sub(iw7_elbow, iw7_wrist)), lower));
					start = add(elbow_position, scale(normalize(sub(iw7_shoulder, iw7_elbow)), upper));
					arm = {elbow_position, hand, last_normal, hand};
				}
				else
				{
					arm = solve_two_bone(start, hand, upper, lower, last_normal);
				}

				return {this->h1_rotation(shoulder, frame_rotation(sub(arm.elbow, start), arm.normal)), start};
			}

			cs::vec3_t hand_position(const char* side) const
			{
				const auto& iw7 = this->rigs_.iw7;
				const auto& h1 = this->rigs_.h1;
				const auto iw7_wrist = iw7.find(side_bone("wrist", side));
				const auto h1_wrist = h1.find(side_bone("wrist", side));

				cs::vec3_t iw7_web{};
				cs::vec3_t h1_web{};
				for (const auto* finger : thumb_web_fingers)
				{
					const auto iw7_joint = iw7.find(finger_bone(finger, side, iw7_first_finger_joint));
					const auto h1_joint = h1.find(finger_bone(finger, side, h1_first_finger_joint));
					if (iw7_joint < 0 || h1_joint < 0)
					{
						return this->iw7_world_[iw7_wrist].position;
					}

					iw7_web = add(iw7_web, this->iw7_world_[iw7_joint].position);
					h1_web = add(h1_web, to_local(h1.bind_world[h1_wrist], h1.bind_world[h1_joint].position));
				}

				const auto rotation = this->h1_rotation(h1_wrist, this->iw7_anatomy(iw7_wrist).rotation);
				const auto weight = 1.0f / static_cast<float>(thumb_web_fingers.size());
				return sub(scale(iw7_web, weight), cs::quat_rotate(rotation, scale(h1_web, weight)));
			}

			transform solve_elbow(const int elbow, const char* side) const
			{
				const auto& arm = this->arms_.at(side);
				return {this->h1_rotation(elbow, frame_rotation(sub(arm.wrist, arm.elbow), arm.normal)), arm.elbow};
			}

			transform solve_finger_or_tag(const int bone, const int iw7) const
			{
				const auto& h1 = this->rigs_.h1;
				auto ancestor = h1.parents[bone];
				while (ancestor >= 0 && this->iw7_bone(ancestor) < 0)
				{
					ancestor = h1.parents[ancestor];
				}

				if (ancestor < 0)
				{
					return this->bind_under_parent(bone);
				}

				const auto relative = compose(invert(this->iw7_anatomy(this->iw7_bone(ancestor))), this->iw7_anatomy(iw7));
				const auto anatomy = compose(this->h1_anatomy(ancestor), relative);
				if (h1.names[bone].starts_with("tag_"))
				{
					return {this->h1_rotation(bone, anatomy.rotation), anatomy.position};
				}

				const auto position = this->bind_under_parent(bone).position;
				const auto child = aim_child(h1, bone);
				const auto iw7_child = child >= 0 ? this->iw7_bone(child) : -1;
				if (iw7_child < 0)
				{
					return {this->h1_rotation(bone, anatomy.rotation), position};
				}

				const auto palm_normal = cs::quat_rotate(this->iw7_anatomy(iw7).rotation, {{0.0f, 0.0f, 1.0f}});
				return {this->h1_rotation(bone, frame_rotation(sub(this->iw7_world_[iw7_child].position, position), palm_normal)), position};
			}

			transform solve_twist(const int twist) const
			{
				const auto& h1 = this->rigs_.h1;
				const auto driver = h1.find(side_bone("wrist", this->side_of(twist)));
				if (driver < 0 || h1.parents[driver] != h1.parents[twist])
				{
					return h1.bind_local[twist];
				}

				const auto driver_local = compose(invert(this->h1_world_[h1.parents[twist]]), this->h1_world_[driver]);
				const auto delta = multiply(driver_local.rotation, inverse(h1.bind_local[driver].rotation));
				const auto axis = normalize(h1.bind_local[driver].position);
				const auto weight = std::clamp(length(h1.bind_local[twist].position) / std::max(length(h1.bind_local[driver].position), epsilon), 0.0f, 1.0f);
				const auto twist_rotation = cs::quat_slerp(cs::quat_t{}, twist_about(delta, axis), weight);
				return {multiply(twist_rotation, h1.bind_local[twist].rotation), h1.bind_local[twist].position};
			}

			const arm_rigs& rigs_;
			const std::unordered_map<std::string, bone_keys>& keys_;
			std::vector<transform> iw7_world_;
			std::vector<transform> h1_world_;
			std::unordered_map<std::string, arm_pose> arms_;
			std::unordered_map<std::string, cs::vec3_t> last_normal_;
		};

		bool drives_iw7_arms(const std::unordered_map<std::string, bone_keys>& keys)
		{
			for (const auto* side : sides)
			{
				if (keys.contains(side_bone("shoulder", side)) || keys.contains(side_bone("wrist", side)))
				{
					return true;
				}
			}

			return false;
		}
	}

	std::shared_ptr<const arm_rigs> make_rigs(std::optional<skeleton> source, const source_bones& bones)
	{
		auto h1 = load_h1_rig();
		if (!source || !h1 || !source->has(bones.arms_root) || !source->has(body_tag) || !h1->has(body_tag) || !h1->has("tag_weapon") || !source->has("tag_weapon") || !source->has(bones.gun))
		{
			return nullptr;
		}

		auto result = std::make_shared<arm_rigs>(arm_rigs{.iw7 = std::move(*source), .h1 = std::move(*h1)});
		result->iw7_body = result->iw7.find(body_tag);
		result->iw7_gun = result->iw7.find(bones.gun);
		result->h1_body = result->h1.find(body_tag);
		result->h1_weapon = result->h1.find("tag_weapon");
		result->keeps_arm_directions = bones.keeps_arm_directions;
		result->h1_to_iw7 = build_bone_map(result->iw7, result->h1, bones);

		std::unordered_map<std::string, std::string> h1_to_h1;
		for (const auto& h1_name : result->h1_to_iw7 | std::views::keys)
		{
			h1_to_h1.emplace(h1_name, h1_name);
		}

		if (!compute_anatomy(result->iw7, result->h1_to_iw7) || !compute_anatomy(result->h1, h1_to_h1))
		{
			return nullptr;
		}

		result->h1_arm_bones = find_h1_arm_bones(result->h1);
		result->iw7_body_bones = find_iw7_body_bones(result->iw7, bones.arms_root);
		return result;
	}

	std::vector<xanim_tracks::bone_track> retarget_tracks(const std::vector<xanim_tracks::bone_track>& tracks,
		const std::unordered_map<std::string, bone_keys>& keys, const arm_rigs& rigs, const std::uint32_t last_frame)
	{
		const auto& h1 = rigs.h1;
		const auto written = [&](const int bone)
		{
			return rigs.h1_arm_bones[bone] || bone == rigs.h1_body || bone == rigs.h1_weapon;
		};

		const auto replaced = [&](const std::string& name)
		{
			const auto h1_bone = h1.find(name);
			const auto iw7_bone = rigs.iw7.find(name);
			return (h1_bone >= 0 && written(h1_bone)) || (iw7_bone >= 0 && rigs.iw7_body_bones[iw7_bone]) || iw7_bone == rigs.iw7_gun;
		};

		std::vector<xanim_tracks::bone_track> result;
		std::ranges::copy_if(tracks, std::back_inserter(result), [&](const xanim_tracks::bone_track& track)
		{
			return !replaced(track.name);
		});

		arm_solver solver(rigs, keys);
		std::vector<std::vector<transform>> poses;
		for (auto frame = 0u; frame <= last_frame; frame++)
		{
			poses.emplace_back(solver.solve(frame));
		}

		for (auto bone = 0; bone < static_cast<int>(h1.names.size()); bone++)
		{
			if (!written(bone))
			{
				continue;
			}

			auto& track = result.emplace_back(xanim_tracks::bone_track{.name = h1.names[bone]});
			for (auto frame = 0u; frame < poses.size(); frame++)
			{
				track.rotation.emplace_back(frame, poses[frame][bone].rotation);
				track.translation.emplace_back(frame, poses[frame][bone].position);
			}
		}

		return result;
	}

	bool bake(const layered_anim& source, zonetool::h1::XAnimParts* parts, utils::memory::allocator& allocator)
	{
		const auto* rigs = get_rigs();
		if (!rigs || !source.base || !source.motion)
		{
			return false;
		}

		const auto base_keys = xanim_tracks::to_keys(xanim_tracks::decode(source.base));
		const auto motion = xanim_tracks::decode(source.motion);
		const auto additive_keys = source.additive ? xanim_tracks::to_keys(xanim_tracks::decode(source.additive)) : std::unordered_map<std::string, bone_keys>{};
		const auto last_frame = static_cast<std::uint32_t>(source.motion->numframes);

		std::set<std::string> layered_bones;
		for (const auto& name : base_keys | std::views::keys)
		{
			layered_bones.insert(name);
		}
		for (const auto& name : additive_keys | std::views::keys)
		{
			layered_bones.insert(name);
		}
		for (const auto& track : motion)
		{
			layered_bones.erase(track.name);
		}

		auto tracks = motion;
		for (const auto& name : layered_bones)
		{
			const auto bone = rigs->iw7.find(name);
			const auto base = sample_local(base_keys, name, bone >= 0 ? rigs->iw7.pose_local[bone] : transform{}, 0);
			const auto base_found = base_keys.find(name);
			const auto additive_found = additive_keys.find(name);
			const auto has_rotation = (base_found != base_keys.end() && !base_found->second.rotation.empty()) ||
				(additive_found != additive_keys.end() && !additive_found->second.rotation.empty());
			const auto has_translation = (base_found != base_keys.end() && !base_found->second.translation.empty()) ||
				(additive_found != additive_keys.end() && !additive_found->second.translation.empty());

			auto& track = tracks.emplace_back(xanim_tracks::bone_track{.name = name});
			for (auto frame = 0u; frame <= last_frame; frame++)
			{
				const auto progress = last_frame ? static_cast<float>(frame) / static_cast<float>(last_frame) : 1.0f;
				const auto weight = source.additive_start + (source.additive_end - source.additive_start) * progress;
				const auto additive = sample_local(additive_keys, name, transform{}, frame);

				auto rotation = base.rotation;
				const auto length = std::sqrt(cs::quat_dot(additive.rotation, additive.rotation));
				if (length > 0.0f)
				{
					const cs::quat_t weighted{{additive.rotation.v[0] * weight, additive.rotation.v[1] * weight, additive.rotation.v[2] * weight,
						1.0f + weight * (additive.rotation.v[3] - length)}};
					rotation = multiply(base.rotation, weighted);
				}

				if (has_rotation)
				{
					track.rotation.emplace_back(frame, rotation);
				}

				if (has_translation)
				{
					track.translation.emplace_back(frame, add(base.position, scale(additive.position, weight)));
				}
			}
		}

		const auto keys = xanim_tracks::to_keys(tracks);
		xanim_tracks::encode(parts, retarget_tracks(tracks, keys, *rigs, last_frame), allocator);
		return true;
	}

	bool retarget(const XAnimParts* source, zonetool::h1::XAnimParts* parts, utils::memory::allocator& allocator)
	{
		const auto* rigs = get_rigs();
		if (!rigs)
		{
			return false;
		}

		const auto tracks = xanim_tracks::decode(source);
		const auto keys = xanim_tracks::to_keys(tracks);
		if (!drives_iw7_arms(keys))
		{
			return false;
		}

		if (source->assetType == XANIM_ASSET_TYPE_ADDITIVE)
		{
			ZONETOOL_WARNING("xanim \"%s\": additive anims are not retargeted, its iw7 arm bones do not match the h1 arm rig", source->name);
			return false;
		}

		xanim_tracks::encode(parts, retarget_tracks(tracks, keys, *rigs, source->numframes), allocator);
		return true;
	}
}
