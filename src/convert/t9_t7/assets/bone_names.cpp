#include <std_include.hpp>
#include "bone_names.hpp"

#include <t9/zone/loader.hpp>

namespace zonetool::t9::converter::t7::bone_names
{
	namespace
	{
		constexpr const char* target_bones[] =
		{
			"j_elbow_bulge_le", "j_elbow_bulge_ri", "j_elbow_le", "j_elbow_ri", "j_index_le_1", "j_index_le_2",
			"j_index_le_3", "j_index_ri_1", "j_index_ri_2", "j_index_ri_3", "j_indexbase_le", "j_indexbase_ri", "j_indexretract_le", "j_indexretract_ri",
			"j_mid_le_1", "j_mid_le_2", "j_mid_le_3", "j_mid_ri_1", "j_mid_ri_2", "j_mid_ri_3", "j_pinky_le_1", "j_pinky_le_2", "j_pinky_le_3",
			"j_pinky_ri_1", "j_pinky_ri_2", "j_pinky_ri_3", "j_pinkybase_le", "j_pinkybase_ri", "j_ring_le_1", "j_ring_le_2", "j_ring_le_3", "j_ring_ri_1",
			"j_ring_ri_2", "j_ring_ri_3", "j_ringbase_le", "j_ringbase_ri", "j_shoulder_le", "j_shoulder_ri", "j_thumb_le_1", "j_thumb_le_2", "j_thumb_le_3",
			"j_thumb_ri_1", "j_thumb_ri_2", "j_thumb_ri_3", "j_wrist_le", "j_wrist_ri", "j_wristcrease2_le", "j_wristcrease2_ri", "j_wristcrease_le",
			"j_wristcrease_ri", "j_wristtwist1_le", "j_wristtwist1_ri", "j_wristtwist2_le", "j_wristtwist2_ri", "j_wristtwist3_le", "j_wristtwist3_ri",
			"j_wristtwist4_le", "j_wristtwist4_ri", "j_wristtwist5_le", "j_wristtwist5_ri", "j_wristtwist6_le", "j_wristtwist6_ri", "j_wristtwist_le",
			"j_wristtwist_ri", "tag_accessory_left", "tag_accessory_right", "tag_ads", "tag_bullet_animate", "tag_cambone", "tag_camera", "tag_clip",
			"tag_ext_mag_animate", "tag_ext_mag_bullet_animate", "tag_fast_mag_animate", "tag_flashlight", "tag_hammer", "tag_hammer_animate",
			"tag_hammer_attach_animate", "tag_ik_loc_le", "tag_ik_loc_ri", "tag_origin", "tag_slide_animate", "tag_torso", "tag_view", "tag_weapon",
			"tag_weapon_left", "tag_weapon_right",
		};

		constexpr const char* source_bones[] =
		{
			"j_bicep_le", "j_bicep_ri", "j_clavicle_le", "j_clavicle_ri", "j_forearm_le", "j_index_inner_pad_le", "j_index_inner_pad_ri", "j_index_knuckle_le", "j_index_knuckle_ri",
			"j_index_tendon_aim_target_le", "j_index_tendon_aim_target_ri", "j_index_tendon_aim_up_le", "j_index_tendon_aim_up_ri", "j_index_tendon_le",
			"j_index_tendon_le_end", "j_index_tendon_ri", "j_index_tendon_ri_end", "j_mid_tendon_aim_target_le", "j_mid_tendon_aim_target_ri",
			"j_mid_tendon_aim_up_le", "j_mid_tendon_aim_up_ri", "j_mid_tendon_le", "j_mid_tendon_le_end", "j_mid_tendon_ri", "j_mid_tendon_ri_end",
			"j_mid_web_le", "j_mid_web_ri", "j_pinky_knuckle_le", "j_pinky_knuckle_ri", "j_pinky_tendon_aim_target_le", "j_pinky_tendon_aim_target_ri",
			"j_pinky_tendon_aim_up_le", "j_pinky_tendon_aim_up_ri", "j_pinky_tendon_le", "j_pinky_tendon_le_end", "j_pinky_tendon_ri",
			"j_pinky_tendon_ri_end", "j_ring_tendon_aim_target_le", "j_ring_tendon_aim_target_ri", "j_ring_tendon_aim_up_le", "j_ring_tendon_aim_up_ri",
			"j_ring_tendon_le", "j_ring_tendon_le_end", "j_ring_tendon_ri", "j_ring_tendon_ri_end", "j_shoulderraise_le", "j_shoulderraise_ri",
			"j_shouldertwist_le", "j_shouldertwist_ri", "j_thenar_web_index_driven2_le", "j_thenar_web_index_driven2_ri", "j_thenar_web_index_driven_le",
			"j_thenar_web_index_driven_ri", "j_thenar_web_index_driver_aim_le", "j_thenar_web_index_driver_aim_ri", "j_thenar_web_index_driver_aim_up_le",
			"j_thenar_web_index_driver_aim_up_ri", "j_thenar_web_index_le", "j_thenar_web_index_ri", "j_thenar_web_thumb_driven2_le",
			"j_thenar_web_thumb_driven2_ri", "j_thenar_web_thumb_driven_le", "j_thenar_web_thumb_driven_ri", "j_thenar_web_thumb_driver_aim_le",
			"j_thenar_web_thumb_driver_aim_ri", "j_thenar_web_thumb_driver_aim_up_le", "j_thenar_web_thumb_driver_aim_up_ri", "j_thenar_web_thumb_le",
			"j_thenar_web_thumb_ri", "j_thumb_inner_pad_le", "j_thumb_inner_pad_ri", "j_thumb_metacarpal_le", "j_thumb_metacarpal_ri",
			"j_thumb_tendon_aim_target_le", "j_thumb_tendon_aim_target_ri", "j_thumb_tendon_le", "j_thumb_tendon_le_end", "j_thumb_tendon_ri",
			"j_thumb_tendon_ri_end", "j_thumb_web_le", "j_thumb_web_ri", "tag_bolt_animate", "tag_brass", "tag_eye", "tag_flash", "tag_inhand",
			"tag_mag_release_animate", "tag_player", "tag_safety_animate", "tag_slide_release_animate", "tag_sync", "tag_trigger", "tag_trigger_animate",
			"tag_weapon_chest",
		};

		constexpr const char* body_bones[] =
		{
			"j_ankle_le", "j_ankle_ri", "j_ball_le", "j_ball_ri", "j_clavicle_le", "j_clavicle_ri", "j_elbow_bulge_le", "j_elbow_bulge_ri", "j_elbow_le",
			"j_elbow_ri", "j_eyeball_le", "j_eyeball_ri", "j_head", "j_hip_le", "j_hip_ri", "j_hipbackpush_le", "j_hipbackpush_ri", "j_hipfrontraise_le",
			"j_hipfrontraise_ri", "j_hiptwist_le", "j_hiptwist_ri", "j_index_le_1", "j_index_le_2", "j_index_le_3", "j_index_ri_1", "j_index_ri_2",
			"j_index_ri_3", "j_indexbase_le", "j_indexbase_ri", "j_knee_bulge_le", "j_knee_bulge_ri", "j_knee_le", "j_knee_ri", "j_mainroot", "j_mid_le_1",
			"j_mid_le_2", "j_mid_le_3", "j_mid_ri_1", "j_mid_ri_2", "j_mid_ri_3", "j_midbase_le", "j_midbase_ri", "j_neck", "j_neck2", "j_pinky_le_1",
			"j_pinky_le_2", "j_pinky_le_3", "j_pinky_ri_1", "j_pinky_ri_2", "j_pinky_ri_3", "j_pinkybase_le", "j_pinkybase_ri", "j_ring_le_1", "j_ring_le_2",
			"j_ring_le_3", "j_ring_ri_1", "j_ring_ri_2", "j_ring_ri_3", "j_ringbase_le", "j_ringbase_ri", "j_shoulder_le", "j_shoulder_ri",
			"j_shoulderraise_le", "j_shoulderraise_ri", "j_shouldertwist_le", "j_shouldertwist_ri", "j_spine4", "j_spinelower", "j_spineupper",
			"j_teeth_lower", "j_teeth_upper", "j_thumb_le_1", "j_thumb_le_2", "j_thumb_le_3", "j_thumb_ri_1", "j_thumb_ri_2", "j_thumb_ri_3",
			"j_thumbbase_le", "j_thumbbase_ri", "j_tongue", "j_wrist_le", "j_wrist_ri", "j_wristtwist1_le", "j_wristtwist1_ri", "j_wristtwist2_le",
			"j_wristtwist2_ri", "j_wristtwist3_le", "j_wristtwist3_ri", "j_wristtwist4_le", "j_wristtwist4_ri", "j_wristtwist5_le", "j_wristtwist5_ri",
			"j_wristtwist6_le", "j_wristtwist6_ri", "j_wristtwist_le", "j_wristtwist_ri", "tag_accessory_left", "tag_accessory_right", "tag_aim",
			"tag_camera", "tag_camera_cinematic", "tag_eye", "tag_inhand", "tag_sync", "tag_weapon_chest", "tag_weapon_left", "tag_weapon_right",
		};

		constexpr std::size_t string_header_size = 3; // method, unknown, length + 1

		struct slot_text
		{
			std::size_t length;
			std::string plain;
			std::string previous; // next names in plain text on both sides
			std::string next;
		};

		std::unordered_map<scr_string_t, std::string> resolved_names;

		bool is_identifier(const std::string_view text)
		{
			return !text.empty() && std::ranges::all_of(text, [](const unsigned char c) { return c < 0x80 && (std::isalnum(c) || c == '_'); });
		}

		slot_text read_slot(const scr_string_t id)
		{
			const auto* data = get_script_string(id);
			const std::string_view text = data ? data : "";
			if (text.empty() || static_cast<std::uint8_t>(text[0]) < 0x80)
			{
				return {.length = text.size(), .plain = std::string(text)};
			}

			const auto stored = text.size() > string_header_size ? text.substr(string_header_size) : std::string_view{};
			const auto length = text.size() < string_header_size ? 0 : static_cast<std::size_t>(static_cast<std::uint8_t>(text[2])) - 1;
			return {.length = length, .plain = is_identifier(stored) && stored.size() == length ? std::string(stored) : std::string{}};
		}

		std::string find_plain_neighbour(scr_string_t id, const int step)
		{
			for (id += step; id && get_script_string(id); id += step)
			{
				if (auto slot = read_slot(id); !slot.plain.empty())
				{
					return slot.plain;
				}
			}

			return {};
		}

		bool fits_order(const slot_text& slot, const std::string_view name)
		{
			return slot.previous.empty() || slot.next.empty() || slot.previous >= slot.next || (slot.previous < name && name < slot.next);
		}

		std::uint32_t get_score(const slot_text& slot, const std::string_view name, const bool is_target)
		{
			if (slot.length != name.size())
			{
				return 0;
			}

			if (!slot.plain.empty())
			{
				return slot.plain == name ? 50 : 0;
			}

			return !fits_order(slot, name) ? 0 : is_target ? 3 : 1;
		}

		using known_names = std::vector<std::pair<std::string_view, bool>>; // name, BO3 knows it

		void resolve(const std::set<scr_string_t>& used, known_names names) // the names are encrypted, their length and their alphabetical order are not
		{
			std::ranges::sort(names);

			const std::vector<scr_string_t> ids(used.begin(), used.end());
			std::vector<slot_text> slots;
			for (const auto id : ids)
			{
				auto& slot = slots.emplace_back(read_slot(id));
				slot.previous = find_plain_neighbour(id, -1);
				slot.next = find_plain_neighbour(id, 1);
			}

			const auto width = names.size() + 1;
			std::vector<std::uint32_t> best((ids.size() + 1) * width);
			for (auto i = ids.size(); i-- > 0;)
			{
				for (auto j = names.size(); j-- > 0;)
				{
					auto value = std::max(best[(i + 1) * width + j], best[i * width + j + 1]);
					if (const auto score = get_score(slots[i], names[j].first, names[j].second))
					{
						value = std::max(value, best[(i + 1) * width + j + 1] + score);
					}

					best[i * width + j] = value;
				}
			}

			std::size_t i = 0;
			std::size_t j = 0;
			while (i < ids.size() && j < names.size())
			{
				const auto score = get_score(slots[i], names[j].first, names[j].second);
				if (score && best[i * width + j] == best[(i + 1) * width + j + 1] + score)
				{
					resolved_names.insert_or_assign(ids[i++], std::string(names[j++].first));
				}
				else if (best[i * width + j] == best[(i + 1) * width + j])
				{
					i++;
				}
				else
				{
					j++;
				}
			}

			for (auto k = 0u; k < ids.size(); k++)
			{
				if (!slots[k].plain.empty())
				{
					resolved_names.insert_or_assign(ids[k], slots[k].plain);
				}
			}

			ZONETOOL_INFO("bone names: %zu of %zu", resolved_names.size(), ids.size());
		}
	}

	void resolve(const std::set<scr_string_t>& used)
	{
		known_names names;
		for (const auto* name : target_bones)
		{
			names.emplace_back(name, true);
		}

		for (const auto* name : source_bones)
		{
			names.emplace_back(name, false);
		}

		resolve(used, std::move(names));
	}

	void resolve_body(const std::set<scr_string_t>& used)
	{
		known_names names;
		for (const auto* name : body_bones)
		{
			names.emplace_back(name, true);
		}

		resolve(used, std::move(names));
	}

	void clear()
	{
		resolved_names.clear();
	}

	const std::string* find(const scr_string_t id)
	{
		const auto found = resolved_names.find(id);
		return found == resolved_names.end() ? nullptr : &found->second;
	}

	bool is_target_bone(const std::string& name)
	{
		return std::ranges::find(target_bones, std::string_view(name)) != std::end(target_bones);
	}
}
