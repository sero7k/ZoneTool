#pragma once
#include "../include.hpp"

namespace zonetool::t9::converter::t7::voice
{
	struct character_voice
	{
		const char* bundle; // BO3 specialist
		const char* prefix; // Cold War operator
	};

	struct dialog_text
	{
		std::string_view key; // start of the BO3 key
		std::string_view text; // of Cold War
	};

	std::string dump(); // name of its script, -voices
}
