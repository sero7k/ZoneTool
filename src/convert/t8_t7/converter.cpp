#include <std_include.hpp>
#include "converter.hpp"

#include <t9_t7/look.hpp>
#include <t8/xpak.hpp>
#include <t9/xpak.hpp>

#include <game.hpp>

namespace zonetool::convert::t9_t7
{
	const converter& definition();
}

namespace zonetool::convert::t8_t7
{
	namespace
	{
		namespace source = zonetool::t8;
		namespace middle = zonetool::t9;

		std::map<source::XAssetType, std::size_t> skipped_assets;
		const source::GfxWorld* zone_world;
		const source::Lighting* zone_lighting;
		const source::ComWorld* zone_lights;
		const source::ClipMap* zone_clip_map;
		const source::EntityList* zone_entities;
		const source::TriggerList* zone_triggers;
		const source::StaticLevelFxList* zone_effects;
		const source::Glasses* zone_glasses;
		const source::NavMesh* zone_navmesh;
		const source::NavVolume* zone_navvolume;
		const source::Maptableentrylevelassets* zone_level_assets;
		std::vector<const source::SndBank*> zone_sound_banks;

		void clear()
		{
			skipped_assets.clear();
			zone_world = nullptr;
			zone_lighting = nullptr;
			zone_lights = nullptr;
			zone_clip_map = nullptr;
			zone_entities = nullptr;
			zone_triggers = nullptr;
			zone_effects = nullptr;
			zone_glasses = nullptr;
			zone_navmesh = nullptr;
			zone_navvolume = nullptr;
			zone_level_assets = nullptr;
			zone_sound_banks.clear();
		}

		void dump_asset(const std::int32_t type, void* header)
		{
			switch (type)
			{
			case source::ASSET_TYPE_GFX_MAP:
				zone_world = static_cast<const source::GfxWorld*>(header);
				break;
			case source::ASSET_TYPE_LIGHTING:
				zone_lighting = static_cast<const source::Lighting*>(header);
				break;
			case source::ASSET_TYPE_COM_MAP:
				zone_lights = static_cast<const source::ComWorld*>(header);
				break;
			case source::ASSET_TYPE_COL_MAP:
				zone_clip_map = static_cast<const source::ClipMap*>(header);
				break;
			case source::ASSET_TYPE_ENTITYLIST:
				zone_entities = static_cast<const source::EntityList*>(header);
				break;
			case source::ASSET_TYPE_TRIGGERLIST:
				zone_triggers = static_cast<const source::TriggerList*>(header);
				break;
			case source::ASSET_TYPE_STATICLEVELFXLIST:
				zone_effects = static_cast<const source::StaticLevelFxList*>(header);
				break;
			case source::ASSET_TYPE_GLASSES:
				zone_glasses = static_cast<const source::Glasses*>(header);
				break;
			case source::ASSET_TYPE_NAVMESH:
				zone_navmesh = static_cast<const source::NavMesh*>(header);
				break;
			case source::ASSET_TYPE_NAVVOLUME:
				zone_navvolume = static_cast<const source::NavVolume*>(header);
				break;
			case source::ASSET_TYPE_MAPTABLEENTRYLEVELASSETS:
				zone_level_assets = static_cast<const source::Maptableentrylevelassets*>(header);
				break;
			case source::ASSET_TYPE_SOUND:
				zone_sound_banks.push_back(static_cast<const source::SndBank*>(header));
				break;
			case source::ASSET_TYPE_KLF:
			case source::ASSET_TYPE_FX:
			case source::ASSET_TYPE_LIGHTDESCRIPTION:
			case source::ASSET_TYPE_XMODEL:
			case source::ASSET_TYPE_XMODELMESH:
			case source::ASSET_TYPE_MATERIAL:
			case source::ASSET_TYPE_TECHSET:
			case source::ASSET_TYPE_IMAGE:
				break; // the map converts what it uses
			default:
				skipped_assets[static_cast<source::XAssetType>(type)]++;
				break;
			}
		}

		void setup(const std::filesystem::path& target_game_path)
		{
			clear();
			middle::xpak::set_reader([](const std::uint64_t key, const std::size_t size)
			{
				if (auto sound = source::converter::t9::sound::read(key))
				{
					return sound;
				}

				return size ? source::xpak::read(key, size) : source::xpak::read_whole(key);
			});
			middle::converter::t7::set_source_game("Black Ops 4");
			middle::converter::t7::look_settings look; // T8 draws with the light law of BO3, no matches with Cold War
			look.sky_picture = 1.0f;
			look.sun_light = {1.0f, 1.0f, 1.0f};
			look.direct_light = 1.0f;
			look.leaf_light = 1.0f;
			look.wall_shadow_offset = 0.0f; // TODO: law of T8 not read
			look.picture_meter = 0.0f;
			look.wide_scene = 0.0f;
			look.probe_blur = 0.0f;
			look.sun_haze = 1.0f;
			look.effect_glow = 65504.0f;
			look.lens_flare = 1.0f;
			look.mist = 1.0f;
			look.mist_light = 1.0f;
			look.effect_flash = 65504.0f;
			middle::converter::t7::set_default_look(look);
			source::converter::t9::material::set_reflection_writer([](const std::uint8_t* bytecode, const source::converter::t9::material::reflection& reflection)
			{
				middle::converter::t7::material::set_reflection(bytecode, {reflection.constant_buffers, reflection.texture_names, reflection.color_mask});
			});
			middle::converter::t7::image::set_exposure_ratio(1.0f);
			middle::converter::t7::dynents::use_target_flags(true);
			t9_t7::definition().setup(target_game_path);
		}

		void set_probe_volume()
		{
			middle::converter::t7::sun::set_exposure_bias(zone_lighting && zone_lighting->volumeCount ? zone_lighting->volumes[0].states[0].exposureBias : 0.0f);
			const auto* volume = source::converter::t9::lighting::find_probe_volume(zone_lighting);
			if (!volume || !volume->images[0] || !volume->pixelData)
			{
				return;
			}

			const auto& pixels = *volume->pixelData;
			auto data = pixels.streaming ? source::xpak::read(pixels.streamKey, pixels.size) : std::optional(std::string(reinterpret_cast<const char*>(pixels.data), pixels.size));
			if (!data)
			{
				ZONETOOL_WARNING("light grid: the stream 0x%llX of 0x%X bytes is not in an xpak", static_cast<unsigned long long>(pixels.streamKey), pixels.size);
				return;
			}

			const auto& image = *source::converter::t9::resolve(source::ASSET_TYPE_IMAGE, volume->images[0]);
			middle::converter::t7::sun::set_probe_volume({{image.width, image.height, image.depth}, static_cast<DXGI_FORMAT>(image.format), std::move(*data)});
		}

		void set_navigation()
		{
			const auto read = [](const auto* data, const std::uint32_t size) { return data ? std::string(reinterpret_cast<const char*>(data), size) : std::string(); };
			middle::converter::t7::navmesh::native_navigation navigation;
			if (zone_navmesh)
			{
				navigation.settings = read(zone_navmesh->unknown18, zone_navmesh->unknown18Count);
				navigation.graph = read(zone_navmesh->unknown28, zone_navmesh->unknown28Count);
				navigation.mesh = read(zone_navmesh->unknown38, zone_navmesh->unknown38Count);
			}

			for (auto i = 0u; zone_navvolume && i < navigation.volume.size(); i++)
			{
				navigation.volume[i] = read(zone_navvolume->blobs[i].data, zone_navvolume->blobs[i].size);
			}

			middle::converter::t7::navmesh::set_native(std::move(navigation));
		}

		void add_assets(const source::converter::t9::converted_assets& assets, const std::map<const void*, std::pair<middle::XAssetType, std::string>>& names)
		{
			for (const auto& [asset, name] : names)
			{
				if (const auto found = assets.known.find(asset); found != assets.known.end())
				{
					db_add_asset(name.first, name.second, found->second);
				}
			}
		}

		const source::GfxImage* find_loading_picture(const std::string& map_name)
		{
			const source::GfxImage* picture{};
			db_enum_assets(source::ASSET_TYPE_MAPTABLE, [&](void* header)
			{
				const auto* table = static_cast<const source::MapTable*>(header);
				const auto* images = static_cast<const source::Maptableloadingimages*>(db_find_asset(source::ASSET_TYPE_MAPTABLELOADINGIMAGES, xhash_name(table->name)));
				for (auto i = 0u; images && i < table->unknown18Count && i * 2 < images->unknown18Count; i++)
				{
					if (table->unknown18[i].unknown0 && map_name == table->unknown18[i].unknown0)
					{
						picture = images->unknown18[i * 2];
					}
				}
			});

			return picture;
		}

		void set_map_pictures(const std::string& map_name, middle::MapTableEntry& entry, middle::MapTableCompassSet& compass, source::converter::t9::converted_assets& assets)
		{
			const auto convert_picture = [&](const source::GfxImage* picture)
			{
				return source::converter::t9::image::convert(source::converter::t9::resolve(source::ASSET_TYPE_IMAGE, picture), assets);
			};

			entry.name = assets.allocator.duplicate_string(map_name);
			if (const auto* picture = find_loading_picture(map_name))
			{
				entry.previewImages[1] = convert_picture(picture);
			}

			if (zone_level_assets && zone_level_assets->unknown20 && zone_level_assets->unknown40Count)
			{
				compass.images[1] = convert_picture(zone_level_assets->unknown20);
				compass.images[2] = convert_picture(zone_level_assets->unknown40[0]);
				entry.compassSetCount = 1;
				entry.compassSets = &compass;
			}
		}

		void convert_map(const std::string& zone_name)
		{
			source::converter::t9::converted_assets assets;
			zone_entities = source::converter::t9::entities::convert(zone_entities, assets);
			zone_triggers = source::converter::t9::entities::convert(zone_triggers, assets);
			auto* lighting = source::converter::t9::lighting::convert(zone_lighting, zone_lights, assets);
			auto* districts = source::converter::t9::gfxworld::convert(zone_world, lighting, assets);
			auto* glasses = source::converter::t9::fx::convert_glasses(zone_glasses, assets);
			zonetool::t9::ClipMap* props = nullptr;
			if (zone_clip_map)
			{
				props = source::converter::t9::dynents::convert(zone_clip_map, assets);
				for (auto i = 0u; i < zone_clip_map->numStaticModels; i++)
				{
					source::converter::t9::xmodel::convert(zone_clip_map->staticModelList[i].xmodel, assets);
				}

				auto collision = source::converter::t7::clipmap::convert(zone_clip_map, zone_entities, props, assets);
				for (auto i = 0u; glasses && i < glasses->entryCount; i++)
				{
					const auto& entry = glasses->entries[i];
					if (entry.def && entry.clipMesh[0] && entry.clipMesh[0] <= collision.brush_models.size())
					{
						collision.panes.push_back({&entry, &collision.brush_models[entry.clipMesh[0] - 1], entry.clipMesh[0]});
					}
				}

				middle::converter::t7::set_native_collision(std::move(collision));
			}

			source::converter::t9::material::convert(source::converter::t9::resolve(source::ASSET_TYPE_MATERIAL, zone_world->lutMaterial), assets);
			auto* effects = source::converter::t9::fx::convert_placed(zone_effects, assets);
			source::converter::t9::entities::convert_models(zone_entities, assets);
			source::converter::t9::scene::convert_placed(zone_entities, assets);
			set_probe_volume();
			set_navigation();

			middle::MapTableEntry map_table{};
			middle::MapTableCompassSet compass{};
			set_map_pictures(zone_name, map_table, compass, assets);


			std::vector<middle::SndBank*> sound_banks;
			for (const auto* bank : zone_sound_banks)
			{
				sound_banks.push_back(source::converter::t9::sound::convert(bank, assets));
			}

			auto models = std::make_shared<std::unordered_map<const middle::XModel*, const source::XModel*>>();
			std::map<const void*, std::pair<middle::XAssetType, std::string>> names;
			db_enum_assets(source::ASSET_TYPE_XMODEL, [&](void* header)
			{
				const auto* model = static_cast<const source::XModel*>(header);
				names.try_emplace(model, middle::ASSET_TYPE_XMODEL, xhash_name(model->name));
				if (const auto found = assets.known.find(model); found != assets.known.end())
				{
					models->emplace(static_cast<const middle::XModel*>(found->second), model);
				}
			});
			db_enum_assets(source::ASSET_TYPE_MATERIAL, [&](void* header)
			{
				names.try_emplace(header, middle::ASSET_TYPE_MATERIAL, xhash_name(static_cast<const source::Material*>(header)->name));
			});
			db_enum_assets(source::ASSET_TYPE_IMAGE, [&](void* header)
			{
				names.try_emplace(header, middle::ASSET_TYPE_IMAGE, xhash_name(static_cast<const source::GfxImage*>(header)->name));
			});

			middle::converter::t7::xmodel::set_collision_reader([models](zonetool::t7::XModel& converted, const middle::XModel* model, utils::memory::allocator& allocator)
			{
				const auto found = models->find(model);
				source::converter::t7::clipmap::add_model_collision(converted, found != models->end() ? found->second : nullptr, allocator);
			});

			db_enum_assets(source::ASSET_TYPE_FX, [&](void* header)
			{
				names.try_emplace(header, middle::ASSET_TYPE_FX, xhash_name(static_cast<const source::FxEffectDef*>(header)->name));
			});

			db_enum_assets(source::ASSET_TYPE_SCRIPTBUNDLE, [&](void* header)
			{
				names.try_emplace(header, middle::ASSET_TYPE_SCRIPTBUNDLE, xhash_name(static_cast<const source::ScriptBundle*>(header)->name));
			});

			db_enum_assets(source::ASSET_TYPE_XANIM, [&](void* header)
			{
				names.try_emplace(header, middle::ASSET_TYPE_XANIM, xhash_name(static_cast<const source::XAnim*>(header)->name));
			});

			db_enum_assets(source::ASSET_TYPE_KLF, [&](void* header)
			{
				names.try_emplace(header, middle::ASSET_TYPE_KLF, source::converter::t9::klf::get_name(static_cast<const source::Klf*>(header), assets.allocator));
			});

			db_enum_assets(source::ASSET_TYPE_PHYSPRESET, [&](void* header)
			{
				names.try_emplace(header, middle::ASSET_TYPE_PHYSPRESET, xhash_name(static_cast<const source::PhysPreset*>(header)->name));
			});

			db_clear(); // the asset types of the two games have the same numbers
			add_assets(assets, names);
			db_add_asset(middle::ASSET_TYPE_MAPTABLEENTRY, zone_name, &map_table);

			const auto& next = t9_t7::definition();
			next.dump_asset(middle::ASSET_TYPE_DISTRICTS, districts);
			for (auto* bank : sound_banks)
			{
				next.dump_asset(middle::ASSET_TYPE_SOUND_BANK, bank);
			}

			if (props)
			{
				next.dump_asset(middle::ASSET_TYPE_COL_MAP, props);
			}

			if (glasses)
			{
				next.dump_asset(middle::ASSET_TYPE_GLASSES, glasses);
			}

			if (effects)
			{
				next.dump_asset(middle::ASSET_TYPE_STATICLEVELFXLIST, effects);
			}

			middle::EntityList entities{};
			middle::TriggerList triggers{};
			static_assert(sizeof(middle::TriggerGroup) == sizeof(source::TriggerGroup) && sizeof(middle::TriggerEntry) == sizeof(source::TriggerEntry)
				&& offsetof(middle::TriggerEntry, value) == offsetof(source::TriggerEntry, value));
			if (zone_entities)
			{
				entities.groupCount = zone_entities->groupCount;
				entities.groups = reinterpret_cast<middle::TriggerGroup*>(zone_entities->groups);
				next.dump_asset(middle::ASSET_TYPE_ENTITYLIST, &entities);
			}

			if (zone_triggers)
			{
				triggers.modelCount = zone_triggers->modelCount;
				triggers.models = reinterpret_cast<middle::TriggerModel*>(zone_triggers->models);
				triggers.hullCount = zone_triggers->hullCount;
				triggers.hulls = reinterpret_cast<middle::TriggerHull*>(zone_triggers->hulls);
				triggers.slabCount = zone_triggers->slabCount;
				triggers.slabs = reinterpret_cast<middle::TriggerSlab*>(zone_triggers->slabs);
				triggers.groupCount = zone_triggers->groupCount;
				triggers.groups = reinterpret_cast<middle::TriggerGroup*>(zone_triggers->groups);
				next.dump_asset(middle::ASSET_TYPE_TRIGGERLIST, &triggers);
			}

			next.finish(zone_name);
			middle::converter::t7::set_native_collision({});
			middle::converter::t7::navmesh::set_native({});
			middle::converter::t7::xmodel::set_collision_reader({});
		}

		void finish(const std::string& zone_name)
		{
			for (const auto& [type, count] : skipped_assets)
			{
				ZONETOOL_WARNING("%zu assets of type %s are not converted", count, source::type_to_string(type));
			}

			if (zone_world)
			{
				convert_map(zone_name);
			}
			else
			{
				ZONETOOL_WARNING("zone \"%s\": no world, only maps are converted", zone_name.data());
			}

			source::converter::t9::sound::clear();
			clear();
		}

		std::vector<std::string> required_zones([[maybe_unused]] const std::string& zone_name)
		{
			return {"core_bootstrap", "core_common", "1080_core_common", "mp_common"};
		}
	}

	const converter& definition()
	{
		static const converter t8_t7
		{
			.source = "t8",
			.target = "t7",
			.dump_asset = dump_asset,
			.setup = setup,
			.finish = finish,
			.required_zones = required_zones,
		};

		return t8_t7;
	}
}
