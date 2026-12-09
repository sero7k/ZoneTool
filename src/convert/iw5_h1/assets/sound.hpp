#pragma once
#include "../include.hpp"

namespace zonetool::iw5::converter::h1
{
	namespace sound
	{
		void dump(zonetool::iw5::snd_alias_list_t* asset);
		void dump_loaded(zonetool::iw5::LoadedSound* asset);
	}
}
