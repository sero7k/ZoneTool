#pragma once

#include "../map_entities.hpp"

namespace zonetool::t7
{
	namespace converter::iw7::sound
	{
		struct asset_bank
		{
			std::string path;
			bool streamed;
			std::unordered_map<std::uint32_t, SndAssetBankEntry> entries;
			std::vector<std::string> dependencies;
		};

		struct audio
		{
			std::string flac;
			bool streamed;
		};

		struct wanted_sound
		{
			std::string alias;
			bool loop;
		};

		struct played_sound
		{
			std::string name;
			bool loop;
			float range;
		};

		struct script_sound
		{
			const char* notify;
			const char* alias;
			std::array<float, 3> origin;
			float seconds;
		};

		struct found_sound
		{
			const SndBank* bank;
			const SndAliasList* list;
		};

		std::optional<found_sound> find(const std::string& alias);
		std::string file_name(const SndAlias& alias);
		std::optional<std::string> read_flac(const SndBank* bank, const SndAlias& alias); // with a seek table

		std::optional<played_sound> use(const std::string& alias, bool loop);
		std::optional<played_sound> use_once(const std::string& alias); // also when BO3 repeats it
		std::vector<std::string> used();
		const script_sound* find_script_sound(const std::string& notify);

		std::vector<std::string> dump_emitters(const std::string& script, const std::vector<map_entities::entity>& ents);
		std::vector<std::string> dump_bank(const std::string& map);
		void clear();
	}
}
