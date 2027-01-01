#pragma once
#include "../../include.hpp"

namespace zonetool::h1::converter::t7::sound::audio_file
{
	struct audio
	{
		std::string name;
		std::string flac;
	};

	std::string find_name(const snd_alias_t& alias);
	std::optional<audio> read(const snd_alias_t& alias);
}
