#include <std_include.hpp>
#include "camo.hpp"
#include "parts.hpp"
#include "reticle.hpp"
#include "../effects.hpp"
#include "../material.hpp"
#include "../sound.hpp"

#include <h1/assets/tracerdef.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/material.hpp>
#include <t7_iw7/assets/xmodel.hpp>

namespace zonetool::t7::converter::h1::weapon
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;

		constexpr class_values rifle{target::WEAPCLASS_RIFLE, target::PLAYERANIMTYPE_AUTORIFLE, "med", "melee_swing_large", "weapon_heavy", "", 450, 0.365f};
		constexpr class_values sniper{target::WEAPCLASS_SNIPER, target::PLAYERANIMTYPE_SNIPER, "lrg", "melee_swing_large", "weapon_heavy", "", 600, 0.47f};
		constexpr class_values mg{target::WEAPCLASS_MG, target::PLAYERANIMTYPE_AUTORIFLE, "lrg", "melee_swing_large", "weapon_heavy", "", 450, 0.42f};
		constexpr class_values smg{target::WEAPCLASS_SMG, target::PLAYERANIMTYPE_SMG, "sml", "melee_swing_small", "weapon_heavy", "", 300, 0.395f};
		constexpr class_values spread{target::WEAPCLASS_SPREAD, target::PLAYERANIMTYPE_AUTORIFLE, "med", "melee_swing_large", "weapon_heavy", "", 500, 0.435f};
		constexpr class_values pistol{target::WEAPCLASS_PISTOL, target::PLAYERANIMTYPE_PISTOL, "handgun", "melee_swing_small", "weapon_light", "_pistol", 150, 0.335f};
		constexpr class_values pistol_spread{target::WEAPCLASS_SPREAD, target::PLAYERANIMTYPE_PISTOL, "handgun", "melee_swing_small", "weapon_light", "_pistol", 150, 0.435f};
		constexpr class_values launcher{target::WEAPCLASS_ROCKETLAUNCHER, target::PLAYERANIMTYPE_ROCKET_LAUNCHER, "lrg", "melee_swing_large", "weapon_heavy", "", 450, 0.47f};

		struct anim_slot
		{
			weapAnimFiles_t source;
			std::vector<target::weapAnimFiles_t> slots;
		};

		const anim_slot anim_slots[]
		{
			{WEAP_ANIM_IDLE, {target::WEAP_ANIM_IDLE}},
			{WEAP_ANIM_EMPTY_IDLE, {target::WEAP_ANIM_EMPTY_IDLE}},
			{WEAP_ANIM_FIRE, {target::WEAP_ANIM_FIRE}},
			{WEAP_ANIM_HOLD_FIRE, {target::WEAP_ANIM_HOLD_FIRE}},
			{WEAP_ANIM_LASTSHOT, {target::WEAP_ANIM_LASTSHOT}},
			{WEAP_ANIM_RECHAMBER, {target::WEAP_ANIM_RECHAMBER}},
			{WEAP_ANIM_MELEE_SWIPE, {target::WEAP_ANIM_MELEE_SWIPE}},
			{WEAP_ANIM_MELEE_FATAL, {target::WEAP_ANIM_MELEE_FATAL}},
			{WEAP_ANIM_RELOAD, {target::WEAP_ANIM_RELOAD}},
			{WEAP_ANIM_RELOAD_EMPTY, {target::WEAP_ANIM_RELOAD_EMPTY}},
			{WEAP_ANIM_RELOAD_START, {target::WEAP_ANIM_RELOAD_START}},
			{WEAP_ANIM_RELOAD_END, {target::WEAP_ANIM_RELOAD_END}},
			{WEAP_ANIM_RAISE, {target::WEAP_ANIM_RAISE}},
			{WEAP_ANIM_FIRST_RAISE, {target::WEAP_ANIM_FIRST_RAISE}},
			{WEAP_ANIM_DROP, {target::WEAP_ANIM_DROP}},
			{WEAP_ANIM_ALT_RAISE, {target::WEAP_ANIM_ALT_RAISE}},
			{WEAP_ANIM_ALT_DROP, {target::WEAP_ANIM_ALT_DROP}},
			{WEAP_ANIM_QUICK_RAISE, {target::WEAP_ANIM_QUICK_RAISE}},
			{WEAP_ANIM_QUICK_DROP, {target::WEAP_ANIM_QUICK_DROP}},
			{WEAP_ANIM_EMPTY_RAISE, {target::WEAP_ANIM_EMPTY_RAISE}},
			{WEAP_ANIM_EMPTY_DROP, {target::WEAP_ANIM_EMPTY_DROP}},
			{WEAP_ANIM_SPRINT_IN, {target::WEAP_ANIM_SPRINT_IN}},
			{WEAP_ANIM_SPRINT_LOOP, {target::WEAP_ANIM_SPRINT_LOOP}},
			{WEAP_ANIM_SPRINT_OUT, {target::WEAP_ANIM_SPRINT_OUT}},
			{WEAP_ANIM_MANTLE_WALL_IN, {target::WEAP_ANIM_MANTLE_UP_64, target::WEAP_ANIM_MANTLE_UP_56, target::WEAP_ANIM_MANTLE_UP_48}},
			{WEAP_ANIM_MANTLE_WALL_IN_LOW, {target::WEAP_ANIM_MANTLE_UP_40, target::WEAP_ANIM_MANTLE_UP_32}},
			{WEAP_ANIM_MANTLE_OVER, {target::WEAP_ANIM_MANTLE_OVER_64, target::WEAP_ANIM_MANTLE_OVER_56, target::WEAP_ANIM_MANTLE_OVER_48,
				target::WEAP_ANIM_MANTLE_OVER_40, target::WEAP_ANIM_MANTLE_OVER_32}},
			{WEAP_ANIM_DETONATE, {target::WEAP_ANIM_DETONATE}},
			{WEAP_ANIM_ADS_FIRE, {target::WEAP_ANIM_ADS_FIRE}},
			{WEAP_ANIM_ADS_LASTSHOT, {target::WEAP_ANIM_ADS_LASTSHOT}},
			{WEAP_ANIM_ADS_RECHAMBER, {target::WEAP_ANIM_ADS_RECHAMBER}},
			{WEAP_ANIM_ADS_UP, {target::WEAP_ANIM_ADS_UP}},
			{WEAP_ANIM_ADS_DOWN, {target::WEAP_ANIM_ADS_DOWN}},
			{WEAP_ANIM_JUMP, {target::WEAP_ANIM_ADDITIVE_JUMP, target::WEAP_ANIM_ADDITIVE_JUMP_BOOST}},
			{WEAP_ANIM_JUMP_LAND, {target::WEAP_ANIM_ADDITIVE_JUMP_LAND}},
			{WEAP_ANIM_WALK, {target::WEAP_ANIM_ADDITIVE_WALK}},
		};

		const std::pair<target::weapAnimFiles_t, const char*> stock_anims[]
		{
			{target::WEAP_ANIM_BLAST_FRONT, "vm_ar_explosion_f"},
			{target::WEAP_ANIM_BLAST_RIGHT, "vm_ar_explosion_r"},
			{target::WEAP_ANIM_BLAST_BACK, "vm_ar_explosion_b"},
			{target::WEAP_ANIM_BLAST_LEFT, "vm_ar_explosion_l"},
			{target::WEAP_ANIM_ADDITIVE_JUMP_LAND_HEAVY, "vm_land_heavy"},
			{target::WEAP_ANIM_ADDITIVE_CRAWL_IN, "vm_crawl_in"},
			{target::WEAP_ANIM_ADDITIVE_CRAWL_LOOP, "vm_crawl_f"},
			{target::WEAP_ANIM_ADDITIVE_PRONE_DROP, "vm_prone_drop"},
		};

		const std::pair<target::weapAnimFiles_t, const char*> stock_mantle_anims[]
		{
			{target::WEAP_ANIM_ADDITIVE_MANTLE_UP_24, "h1_vm_mp_mantle_27_up"},
			{target::WEAP_ANIM_ADDITIVE_MANTLE_UP_16, "h1_vm_mp_mantle_21_up"},
			{target::WEAP_ANIM_ADDITIVE_MANTLE_OVER_24, "h1_vm_mp_mantle_27_over"},
			{target::WEAP_ANIM_ADDITIVE_MANTLE_OVER_16, "h1_vm_mp_mantle_21_over"},
		};

		std::string find_first(const std::initializer_list<const char*> names)
		{
			const auto name = std::ranges::find_if(names, [](const char* entry) { return entry && *entry; });
			return name != names.end() ? *name : "";
		}

		bool is_thermal_screen(const Material* asset)
		{
			return asset->techniqueSet && asset->techniqueSet->name && std::string_view(asset->techniqueSet->name).find("/thermal_scope#") != std::string_view::npos;
		}

		void use_materials(const XModel* asset)
		{
			asset = asset->name[0] == ',' ? stage::find_asset<XModel>(ASSET_TYPE_XMODEL, asset->name + 1) : asset;
			for (const auto* material : asset ? stage::xmodel::materials(asset) : std::vector<const Material*>{})
			{
				if (!material)
				{
					continue;
				}

				const auto name = stage::material::get_converted_name(const_cast<Material*>(material));
				if (reticle::is_reticle(material))
				{
					reticle::use(material, name);
				}
				else if (is_thermal_screen(material))
				{
					ZONETOOL_WARNING("Material \"%s\" shows the thermal scene, H1 has no such screen: the scope is clear", material->name);
					material::use_invisible(name);
				}
				else
				{
					material::use(material, name, true);
				}
			}
		}

		target::XModel* make_model(const std::string& name, utils::memory::allocator& allocator)
		{
			if (name.empty())
			{
				return nullptr;
			}

			auto* model = allocator.allocate<target::XModel>();
			model->name = allocator.duplicate_string(name);
			return model;
		}

		std::set<std::string> find_materials(const XModel* base, const std::vector<xmodel::part>& parts)
		{
			std::vector models{base};
			std::ranges::transform(parts, std::back_inserter(models), &xmodel::part::model);
			std::set<std::string> names;
			for (const auto* model : models)
			{
				model = model && model->name[0] == ',' ? stage::find_asset<XModel>(ASSET_TYPE_XMODEL, model->name + 1) : model;
				for (const auto* material : model ? stage::xmodel::materials(model) : std::vector<const Material*>{})
				{
					if (material)
					{
						names.emplace(material->name + (material->name[0] == ',' ? 1 : 0));
					}
				}
			}

			return names;
		}

		void use_materials(const std::vector<xmodel::part>& parts)
		{
			for (const auto& part : parts)
			{
				use_materials(part.model);
			}
		}

		std::string convert_tracer_material(const Material* asset)
		{
			FxElemVisStateSample visible{};
			std::ranges::fill(visible.base.color, static_cast<std::uint8_t>(255));
			visible.base.intensity = 1.0f;
			FxElemDef elem{};
			elem.elemType = FX_ELEM_TYPE_TAIL;
			elem.alphaDissolve = 1.0f;
			elem.visSamples = &visible;
			return material::use_effect(asset, &elem, 0.0f).name;
		}

		const XAnimParts* find_anim(const char* name)
		{
			return name && *name ? stage::find_asset<XAnimParts>(ASSET_TYPE_XANIMPARTS, name) : nullptr;
		}
	}

	const class_values& get_class_values(const WeaponDef* def)
	{
		switch (def->weaponClass)
		{
		case WEAPCLASS_MG: return mg;
		case WEAPCLASS_SMG: return smg;
		case WEAPCLASS_SPREAD: return spread;
		case WEAPCLASS_PISTOL: return pistol;
		case WEAPCLASS_PISTOL_SPREAD: return pistol_spread;
		case WEAPCLASS_GRENADE:
		case WEAPCLASS_ROCKETLAUNCHER: return launcher;
		case WEAPCLASS_RIFLE: return def->playerAnimType == PLAYERANIMTYPE_SNIPER ? sniper : rifle;
		default: throw std::runtime_error(std::format("weapon class {} is not supported", static_cast<int>(def->weaponClass)));
		}
	}

	shot_sounds find_shot_sounds(const WeaponDef* def)
	{
		return {find_first({def->fireSound, def->loopFireSound, def->killcamStartFireSound}), find_first({def->fireSoundPlayer, def->loopFireSoundPlayer, def->killcamStartFireSoundPlayer})};
	}

	shot_sounds find_shot_sounds(const WeaponAttachmentUnique* unique, const WeaponAttachmentUnique* none)
	{
		const auto find = [](const WeaponAttachmentUnique* asset)
		{
			return asset ? shot_sounds{find_first({asset->fireSound, asset->loopFireSound, asset->killcamStartFireSound}),
				find_first({asset->fireSoundPlayer, asset->loopFireSoundPlayer, asset->killcamStartFireSoundPlayer})} : shot_sounds{};
		};

		auto sounds = find(unique);
		const auto unchanged = find(none);
		sounds.world = sounds.world == unchanged.world ? "" : sounds.world;
		sounds.player = sounds.player == unchanged.player ? "" : sounds.player;
		return sounds;
	}

	shot_sounds convert_shot_sounds(const shot_sounds& sounds, const shot_sounds& gun, const class_values& values)
	{
		constexpr auto world_volume = 0.708f; // stock guns
		return {sound::use_shot(sounds.world, gun.world, world_volume), sound::use_shot(sounds.player, gun.player, values.shot_volume)};
	}

	target::XModel* convert_model(const XModel* asset, utils::memory::allocator& allocator)
	{
		if (!asset)
		{
			return nullptr;
		}

		use_materials(asset);
		return make_model(xmodel::use(asset), allocator);
	}

	target::XModel* convert_model(const std::string& name, const XModel* asset, xmodel::additions added, const WeaponCamo* camo, utils::memory::allocator& allocator)
	{
		added.overlays = asset ? camo::use(camo, find_materials(asset, added.parts)) : std::vector<xmodel::overlay>{};
		if (!asset)
		{
			return nullptr;
		}

		added.second_names = {{"tag_flash", "tag_flash_silenced"}, {"tag_laser1", "tag_laser"}}; // 0x1401FEA60, 0x140969E40

		use_materials(asset);
		use_materials(added.parts);
		return make_model(xmodel::use_merged(name, asset, added), allocator);
	}

	target::XModel* convert_attached_model(const std::string& name, const std::string& root, xmodel::additions added, const WeaponCamo* camo, utils::memory::allocator& allocator)
	{
		use_materials(added.parts);
		added.overlays = camo::use(camo, find_materials(nullptr, added.parts));
		return make_model(xmodel::use_attached(name, root, added), allocator);
	}

	target::snd_alias_list_t* make_sound(const std::string& name, utils::memory::allocator& allocator)
	{
		if (name.empty())
		{
			return nullptr;
		}

		auto* list = allocator.allocate<target::snd_alias_list_t>();
		list->name = allocator.duplicate_string(name);
		return list;
	}

	target::snd_alias_list_t* convert_sound(const char* name, utils::memory::allocator& allocator)
	{
		return make_sound(name ? sound::use_foley(name) : "", allocator);
	}

	target::FxEffectDef* convert_effect(const FxEffectDef* asset, utils::memory::allocator& allocator)
	{
		const auto name = effects::use(asset);
		if (name.empty())
		{
			return nullptr;
		}

		auto* effect = allocator.allocate<target::FxEffectDef>();
		effect->name = allocator.duplicate_string(name);
		return effect;
	}

	target::TracerDef* convert_tracer(const TracerDef* asset, utils::memory::allocator& allocator)
	{
		asset = asset && asset->name[0] == ',' ? stage::find_asset<TracerDef>(ASSET_TYPE_TRACER, asset->name + 1) : asset;
		if (!asset)
		{
			return nullptr;
		}

		if (asset->type)
		{
			return nullptr; // trail::use
		}

		auto* tracer = allocator.allocate<target::TracerDef>();
		tracer->name = allocator.duplicate_string(std::format("bo3_{}", asset->name));
		tracer->drawInterval = asset->drawInterval;
		tracer->speed = asset->speed;
		tracer->beamLength = asset->beamLength;
		tracer->beamWidth = asset->beamWidth;
		tracer->screwRadius = asset->screwRadius;
		tracer->screwDist = asset->screwDist;
		std::memcpy(tracer->colors, asset->colors, sizeof(tracer->colors));
		if (const auto material = asset->material ? convert_tracer_material(asset->material) : ""; !material.empty())
		{
			tracer->material = allocator.allocate<target::Material>();
			tracer->material->name = allocator.duplicate_string(material);
		}

		target::tracer_def::dump(tracer);
		add_csv_row("tracer", tracer->name);
		return tracer;
	}

	std::vector<target::weapAnimFiles_t> find_slots(const int source_slot)
	{
		const auto slot = std::ranges::find(anim_slots, source_slot, &anim_slot::source);
		return slot != std::end(anim_slots) ? slot->slots : std::vector<target::weapAnimFiles_t>{};
	}

	std::string convert_anim(const int source_slot, const char* name, anim_set& anims)
	{
		const auto* anim = find_anim(name);
		if (!anim)
		{
			return {};
		}

		const auto is_ads = source_slot == WEAP_ANIM_ADS_UP || source_slot == WEAP_ANIM_ADS_DOWN;
		const auto is_additive = source_slot == WEAP_ANIM_JUMP || source_slot == WEAP_ANIM_JUMP_LAND || source_slot == WEAP_ANIM_WALK;
		const auto converted = is_ads ? view_anim::use_ads(anim, anims.hip) : is_additive ? view_anim::use_additive(anim) : view_anim::use_arms(anim, anims.hip);
		for (const auto& sound : view_anim::sounds(converted))
		{
			if (!std::ranges::contains(anims.sounds, sound))
			{
				anims.sounds.emplace_back(sound);
			}
		}

		return converted;
	}

	target::XAnimParts** convert_anims(const char** names, const class_values& values, anim_set& anims, utils::memory::allocator& allocator)
	{
		auto** converted = allocator.allocate_array<target::XAnimParts*>(target::NUM_WEAP_ANIMS);
		for (auto i = 0; names && i < NUM_WEAP_ANIMS; i++)
		{
			const auto slots = names[i] && *names[i] ? find_slots(i) : std::vector<target::weapAnimFiles_t>{};
			if (slots.empty())
			{
				continue;
			}

			const auto name = convert_anim(i, names[i], anims);
			if (name.empty())
			{
				ZONETOOL_WARNING("Weapon anim \"%s\" is not converted", names[i]);
				continue;
			}

			auto* anim = allocator.allocate<target::XAnimParts>();
			anim->name = allocator.duplicate_string(name);
			std::ranges::for_each(slots, [&](const auto slot) { converted[slot] = anim; });
		}

		for (const auto& [slot, name] : stock_anims)
		{
			converted[slot] = make_reference<target::XAnimParts>("xanim", name, allocator);
		}

		for (const auto& [slot, name] : stock_mantle_anims)
		{
			converted[slot] = make_reference<target::XAnimParts>("xanim", name + std::string(values.mantle_suffix), allocator);
		}

		return converted;
	}

	int get_anim_length(const char* name)
	{
		return view_anim::length(find_anim(name));
	}

	float get_zoom_fov(const float focal_length)
	{
		constexpr auto half_film_width = 28.0f / 3.0f;
		return std::atan(half_film_width / focal_length) * 360.0f / std::numbers::pi_v<float>;
	}
}
