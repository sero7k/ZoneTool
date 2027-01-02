#include <std_include.hpp>
#include "destructibles.hpp"
#include "placements.hpp"
#include "sound.hpp"
#include "sound/audio_file.hpp"
#include "sound/bank_file.hpp"
#include "sound/mix.hpp"
#include "sound/rooms.hpp"

#include <utils/flags.hpp>

namespace zonetool::h1::converter::t7::sound
{
	namespace
	{
		namespace target = zonetool::t7;

		const snd_alias_list_t* find_alias(const std::string& name)
		{
			const auto* list = name.empty() ? nullptr : static_cast<const snd_alias_list_t*>(db_find_asset(ASSET_TYPE_SOUND, name));
			return list && list->head && list->count ? list : nullptr;
		}

		bool is_enabled()
		{
			return !utils::flags::has_flag("no_map_sound");
		}

		class bank
		{
		public:
			explicit bank(std::string map_name) : map_name_(std::move(map_name))
			{
			}

			void add(const std::string& name, const bool looping)
			{
				if (name.empty() || !this->known_.insert(name).second)
				{
					return;
				}

				const auto* source = find_alias(name);
				if (!source)
				{
					ZONETOOL_WARNING("sound \"%s\" is in no loaded zone of MWR", name.data());
					return;
				}

				std::vector<target::SndAlias> versions;
				for (const auto& version : std::span(source->head, source->count))
				{
					if (const auto file = this->add_file(version, looping))
					{
						const auto secondary = find_alias(version.secondaryAliasName ? version.secondaryAliasName : "") ? version.secondaryAliasName : "";
						versions.push_back(this->make_alias(version, name, secondary, *file, looping));
						this->add(secondary, looping);
					}
				}

				if (!versions.empty())
				{
					this->add_list(name, versions);
				}
			}

			void dump(const std::vector<rooms::zone>& zones)
			{
				auto* asset = this->allocator_.allocate<target::SndBank>();
				asset->name = this->allocator_.duplicate_string(this->map_name_ + ".all");
				asset->zone = this->allocator_.duplicate_string(this->map_name_);
				asset->language = this->allocator_.duplicate_string("all");
				asset->unknown18 = asset->language;
				asset->aliasCount = static_cast<std::int32_t>(this->lists_.size());
				asset->alias = this->lists_.data();

				std::vector<std::uint32_t> ids;
				std::ranges::transform(this->lists_, std::back_inserter(ids), &target::SndAliasList::id);
				auto index = bank_file::make_index(ids);
				asset->aliasIndex = index.data();
				rooms::add(zones, *asset, this->allocator_);

				bank_file::dump(this->files_, this->map_name_);
				write_asset(target::ASSET_TYPE_SOUND, asset, asset->name);
				ZONETOOL_INFO("sound \"%s\": %zu of %zu aliases, %zu files, %d rooms, %d reverbs", this->map_name_.data(), this->lists_.size(), this->known_.size(),
					this->files_.size(), asset->roomCount, asset->reverbCount);
			}

		private:
			std::string map_name_;
			std::set<std::string> known_;
			std::vector<bank_file::entry> files_;
			std::vector<target::SndAliasList> lists_;
			utils::memory::allocator allocator_;

			std::optional<std::size_t> add_file(const snd_alias_t& source, const bool looping)
			{
				constexpr auto longest_loaded = 5.0f; // seconds, stock sounds that play once
				const auto make_name = [&](const bool streamed)
				{
					return std::format("mwr\\{}.{}{}100.pc.snd", audio_file::find_name(source), streamed ? 'S' : 'L', looping ? 'L' : 'N'); // names of stock files
				};

				for (const auto streamed : {false, true})
				{
					const auto known = std::ranges::find(this->files_, make_name(streamed), &bank_file::entry::name);
					if (known != this->files_.end())
					{
						return known - this->files_.begin();
					}
				}

				auto audio = audio_file::read(source);
				const auto length = audio ? bank_file::find_length(audio->flac) : std::nullopt;
				if (!length)
				{
					ZONETOOL_WARNING("sound \"%s\": \"%s\" %s", source.aliasName, audio_file::find_name(source).data(), audio ? "has a frame rate or sample size BO3 does not play" : "has no audio data");
					return {};
				}

				const auto streamed = looping ? mix::is_2d(source) : *length > longest_loaded; // stock maps stream their beds and load the other loops
				this->files_.push_back({make_name(streamed), std::move(audio->flac), looping, streamed});
				return this->files_.size() - 1;
			}

			target::SndAlias make_alias(const snd_alias_t& source, const std::string& name, const std::string& secondary, const std::size_t file_index, const bool looping)
			{
				const auto& file = this->files_[file_index];
				target::SndAlias alias{};
				mix::convert(source, looping, alias);
				alias.name = this->allocator_.duplicate_string(name);
				alias.id = bank_file::hash_name(name);
				alias.secondaryName = secondary.empty() ? nullptr : this->allocator_.duplicate_string(secondary);
				alias.secondaryId = secondary.empty() ? 0 : bank_file::hash_name(secondary);
				alias.assetFileName = this->allocator_.duplicate_string(file.name);
				alias.assetId = bank_file::hash_name(file.name);
				alias.flags |= file.streamed ? target::SND_ALIAS_STORAGE_STREAMED : target::SND_ALIAS_STORAGE_LOADED;
				return alias;
			}

			void add_list(const std::string& name, const std::vector<target::SndAlias>& versions)
			{
				target::SndAliasList list{};
				list.name = versions.front().name;
				list.id = bank_file::hash_name(name);
				list.count = static_cast<std::int32_t>(versions.size());
				list.head = this->allocator_.allocate_array<target::SndAlias>(versions.size());
				std::ranges::copy(versions, list.head);
				const auto range = std::ranges::max(versions | std::views::transform(&target::SndAlias::distMaxDry));
				list.radius = static_cast<float>(range) / mix::distance_scale;
				this->lists_.push_back(list);
			}
		};
	}

	bool exists(const std::string& alias)
	{
		return is_enabled() && find_alias(alias) != nullptr;
	}

	std::vector<std::optional<room>> read_rooms(const MapEnts* map_ents)
	{
		const auto& triggers = map_ents->clientTrigger;
		std::vector<std::optional<room>> rooms(triggers.trigger.count);
		const auto find_text = [&](const short* offsets, const std::size_t index) -> std::string
		{
			const auto known = offsets && triggers.triggerString && offsets[index] >= 0 && static_cast<std::uint32_t>(offsets[index]) < triggers.triggerStringLength;
			return known ? triggers.triggerString + offsets[index] : "";
		};

		for (std::size_t i = 0; is_enabled() && i < rooms.size(); i++)
		{
			const auto type = triggers.triggerType ? triggers.triggerType[i] : 0;
			const auto name = type & CLIENT_TRIGGER_AUDIO ? find_text(triggers.audioTriggers, i) : "";
			if (!name.empty())
			{
				const auto indoor = type & CLIENT_TRIGGER_CONTEXT && find_text(triggers.contextTriggers, i).starts_with("wpn_int");
				rooms[i] = room{name, indoor};
			}
		}

		return rooms;
	}

	void dump(const map_source& map)
	{
		if (!map.map_ents || !is_enabled())
		{
			return;
		}

		bank sounds(map.name);
		for (const auto& placed : placements::read(map.name).sounds)
		{
			sounds.add(placed.alias, !placed.pause);
		}

		const auto zones = rooms::read_zones(map);
		for (const auto& zone : zones)
		{
			sounds.add(zone.bed, true);
		}

		for (const auto& [alias, looping] : destructibles::find_sounds(map))
		{
			sounds.add(alias, looping);
		}

		sounds.dump(zones);
	}
}
