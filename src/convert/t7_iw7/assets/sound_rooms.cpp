#include <std_include.hpp>
#include "../include.hpp"
#include "sound.hpp"
#include "sound_rooms.hpp"

#include <utils/string.hpp>

namespace zonetool::t7
{
	namespace converter::iw7::sound_rooms
	{
		namespace
		{
			std::map<std::string, const SndRoom*> find_rooms()
			{
				std::map<std::string, const SndRoom*> rooms;
				db_enum_assets(ASSET_TYPE_SOUND, [&](void* header)
				{
					const auto* bank = static_cast<const SndBank*>(header);
					for (auto i = 0; bank->rooms && i < bank->roomCount; i++)
					{
						rooms.try_emplace(utils::string::to_lower(bank->rooms[i].name), &bank->rooms[i]);
					}
				});

				return rooms;
			}

			const SndRoom* find_default_room(const std::string& t7_map)
			{
				const SndRoom* result{};
				db_enum_assets(ASSET_TYPE_SOUND, [&](void* header)
				{
					const auto* bank = static_cast<const SndBank*>(header);
					if (!bank->name || !std::string_view(bank->name).starts_with(t7_map + "."))
					{
						return;
					}

					for (auto i = 0; bank->rooms && i < bank->roomCount; i++)
					{
						if (bank->rooms[i].defaultRoom)
						{
							result = &bank->rooms[i];
						}
					}
				});

				return result;
			}

			std::string find_alias_name(const std::uint32_t id)
			{
				std::string name;
				db_enum_assets(ASSET_TYPE_SOUND, [&](void* header)
				{
					const auto* bank = static_cast<const SndBank*>(header);
					for (auto i = 0; id && name.empty() && bank->alias && i < bank->aliasCount; i++)
					{
						const auto& list = bank->alias[i];
						if (list.name && list.head && list.count > 0 && list.head->id == id)
						{
							name = list.name;
						}
					}
				});

				return name;
			}

			std::string get_room_type(const std::string& reverb)
			{
				static const std::map<std::string, std::string> room_types // TODO: the BO3 reverb has other parameters than the IW7 reverb
				{
					{"global_hallway", "gen_md_hallway"},
					{"global_largeroom", "gen_lg_room"},
					{"global_mediumroom", "gen_md_room"},
					{"global_partialroom", "gen_md_partcover"},
					{"global_sewerpipe", "gen_sm_pipe"},
					{"global_smallroom", "gen_sm_room"},
					{"global_traincar", "gen_sm_container"},
					{"global_tunnel", "gen_lg_tunnel"},
					{"global_underwater", "underwater"},
					{"global_urban_outdoor", "gen_ext_street"},
				};
				const auto type = room_types.find(reverb);
				if (type == room_types.end())
				{
					ZONETOOL_WARNING("sound rooms: reverb \"%s\" has no IW7 room type, \"generic\" is used", reverb.data());
					return "generic";
				}

				return type->second;
			}

			class table_builder
			{
			public:
				explicit table_builder(utils::memory::allocator& allocator)
					: allocator_(allocator)
				{
				}

				void add_zone(const SndRoom& room, const std::string& name)
				{
					auto& zone = this->zones_.emplace_back();
					zone.zoneName = this->allocator_.duplicate_string(name);
					zone.id = snd_hash_name(zone.zoneName);
					zone.reverbName = this->allocator_.duplicate_string(get_room_type(room.reverb));
					zone.reverbIndex = this->add_reverb(zone.reverbName);
					zone.startOcclusionIndex = -1;
					zone.startFilterIndex = -1;
					zone.startMixIndex = -1;
					zone.startAdsrZoneIndex = -1;
					zone.startNPCAdsrZoneIndex = -1;
					zone.ambientDefIndex = -1;
					zone.unkIndex = -1;
					zone.startFullOccIndex = -1;
					zone.startPlayerBreathStateIndex = -1;

					const auto tone = find_alias_name(room.toneId);
					const auto stream = tone.empty() ? std::nullopt : sound::use(tone, true);
					if (stream)
					{
						zone.ambientStream = this->allocator_.duplicate_string(stream->name);
					}

					ZONETOOL_INFO("sound zone \"%s\": BO3 room \"%s\", reverb \"%s\" as \"%s\", tone \"%s\"", name.data(), room.name, room.reverb, zone.reverbName,
						stream ? stream->name.data() : "");
				}

				void write(zonetool::iw7::SoundTable& table) const
				{
					table.zoneCount = static_cast<unsigned int>(this->zones_.size());
					table.zones = this->allocator_.allocate_array<zonetool::iw7::ZoneDef>(this->zones_.size());
					std::ranges::copy(this->zones_, table.zones);
					table.reverbCount = static_cast<unsigned int>(this->reverbs_.size());
					table.reverbs = this->allocator_.allocate_array<zonetool::iw7::ReverbDef>(this->reverbs_.size());
					std::ranges::copy(this->reverbs_, table.reverbs);
				}

			private:
				utils::memory::allocator& allocator_;
				std::vector<zonetool::iw7::ZoneDef> zones_;
				std::vector<zonetool::iw7::ReverbDef> reverbs_;

				short add_reverb(const std::string& room_type)
				{
					const auto known = std::ranges::find(this->reverbs_, room_type, [](const auto& reverb) { return std::string(reverb.roomType); });
					const auto index = static_cast<short>(known - this->reverbs_.begin());
					if (known != this->reverbs_.end())
					{
						return index;
					}

					auto& reverb = this->reverbs_.emplace_back();
					reverb.id = snd_hash_name(room_type.data());
					reverb.roomTypeId = reverb.id;
					std::ranges::copy(room_type, reverb.roomType);
					reverb.dryLevel = 1.0f; // every room of the stock maps
					reverb.wetLevel = 0.9f;
					reverb.fadeTime = 0.66f;
					return index;
				}
			};
		}

		std::vector<room_trigger> find_triggers(const std::vector<map_entities::entity>& ents)
		{
			const auto rooms = find_rooms();
			std::vector<room_trigger> triggers;
			std::set<std::string> missing;
			for (const auto& ent : ents)
			{
				const auto* room = ent.get("script_ambientroom");
				const auto* model = ent.get("model");
				if (!room || room->empty() || !model || !model->starts_with('?'))
				{
					continue;
				}

				const auto zone = utils::string::to_lower(*room);
				if (!rooms.contains(zone))
				{
					missing.insert(zone);
					continue;
				}

				triggers.push_back({static_cast<unsigned int>(std::strtoul(model->data() + 1, nullptr, 10)), zone});
			}

			for (const auto& name : missing)
			{
				ZONETOOL_WARNING("sound room \"%s\" is in no loaded BO3 sound bank", name.data());
			}

			return triggers;
		}

		void add_zones(zonetool::iw7::SoundTable& table, const std::string& map, const std::string& t7_map, const std::vector<map_entities::entity>& ents,
			utils::memory::allocator& allocator)
		{
			const auto* default_room = find_default_room(t7_map);
			if (!default_room)
			{
				ZONETOOL_WARNING("sound rooms: \"%s\" has no default room", t7_map.data());
				return;
			}

			table_builder builder(allocator);
			builder.add_zone(*default_room, map);
			const auto rooms = find_rooms();
			std::set<std::string> added;
			for (const auto& trigger : find_triggers(ents))
			{
				if (added.insert(trigger.zone).second)
				{
					builder.add_zone(*rooms.at(trigger.zone), trigger.zone);
				}
			}

			builder.write(table);
		}
	}
}
