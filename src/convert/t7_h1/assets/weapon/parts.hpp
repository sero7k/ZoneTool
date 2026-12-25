#pragma once

#include "../../include.hpp"
#include "../xmodel.hpp"
#include "view_anim.hpp"

namespace zonetool::t7::converter::h1::weapon
{
	struct class_values // stock H1 guns of the class
	{
		target::weapClass_t weap_class;
		target::playerAnimType_t player_anim;
		const char* sound_size;
		const char* melee_sound;
		const char* phys_preset;
		const char* mantle_suffix;
		int position_reload_time;
		float shot_volume; // of the player
	};

	struct shot_sounds
	{
		std::string world;
		std::string player;
	};

	struct anim_set
	{
		view_anim::hip_pose hip;
		std::vector<std::string> sounds;
	};

	const class_values& get_class_values(const WeaponDef* def);
	shot_sounds find_shot_sounds(const WeaponDef* def);
	shot_sounds find_shot_sounds(const WeaponAttachmentUnique* unique, const WeaponAttachmentUnique* none); // "" keeps the gun's
	shot_sounds convert_shot_sounds(const shot_sounds& sounds, const shot_sounds& gun, const class_values& values);

	target::XModel* convert_model(const XModel* asset, utils::memory::allocator& allocator);
	target::XModel* convert_model(const std::string& name, const XModel* asset, xmodel::additions added, const WeaponCamo* camo, utils::memory::allocator& allocator);
	target::XModel* convert_attached_model(const std::string& name, const std::string& root, xmodel::additions added, const WeaponCamo* camo, utils::memory::allocator& allocator);
	const char* use_string(const char* name);
	std::map<std::string, std::string> take_strings();
	target::snd_alias_list_t* make_sound(const std::string& name, utils::memory::allocator& allocator);
	target::snd_alias_list_t* convert_sound(const char* name, utils::memory::allocator& allocator);
	target::FxEffectDef* convert_effect(const FxEffectDef* asset, utils::memory::allocator& allocator);
	target::TracerDef* convert_tracer(const TracerDef* asset, utils::memory::allocator& allocator);

	template <typename T>
	T* make_reference(const std::string_view type, const std::string& name, utils::memory::allocator& allocator)
	{
		add_csv_row(type, name, true);
		auto* asset = allocator.allocate<T>();
		asset->name = allocator.duplicate_string(name);
		return asset;
	}

	std::vector<target::weapAnimFiles_t> find_slots(int source_slot);
	std::string convert_anim(int source_slot, const char* name, anim_set& anims);
	target::XAnimParts** convert_anims(const char** names, const class_values& values, anim_set& anims, utils::memory::allocator& allocator);
	int get_anim_length(const char* name);
	float get_zoom_fov(float focal_length);
}
