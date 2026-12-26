#pragma once
#include "xanim.hpp"

namespace zonetool::t9::converter::t7::weapon_anim
{
	struct bone_pose
	{
		DirectX::XMFLOAT4 rotation{0.0f, 0.0f, 0.0f, 1.0f};
		DirectX::XMFLOAT3 position{};
	};

	struct rig_bone
	{
		std::string name;
		std::optional<std::uint32_t> parent;
		bone_pose rest; // local
	};

	struct target_track
	{
		std::string name;
		std::vector<bone_pose> poses; // one for each frame
	};

	enum class rotation_kind
	{
		none,
		moving,
		fixed,
	};

	class rig
	{
	public:
		void add(rig_bone bone);
		std::vector<bone_pose> get_world(const std::vector<bone_pose>& local) const;
		std::vector<bone_pose> get_rest() const;
		std::optional<std::uint32_t> find(const std::string& name) const;
		const std::vector<rig_bone>& bones() const;

	private:
		std::vector<rig_bone> bones_; // parents first
	};

	struct view_rigs
	{
		rig source;
		rig target;
		std::set<std::string> gun_bones;
	};

	const XSkeleton* find_source_arms(const XAnim* idle);
	std::optional<view_rigs> find_rigs(const XSkeleton* source); // the BO3 arms with the most bones
	bool dump(const XAnim* asset, const view_rigs& rigs, bool is_sway = false);
}
