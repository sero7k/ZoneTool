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

		std::optional<played_sound> use(const std::string& alias, bool loop);
		std::vector<std::string> used();
		const script_sound* find_script_sound(const std::string& notify);

		std::vector<std::string> dump_emitters(const std::string& script, const std::vector<map_entities::entity>& ents);
		std::vector<std::string> dump_bank(const std::string& map, const std::string& t7_map, const std::vector<map_entities::entity>& ents);
		void clear();
	}
}
