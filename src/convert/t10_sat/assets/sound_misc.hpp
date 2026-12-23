#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::sound_misc
{
	void dump(SndTable* asset);
	void dump(SndReverb* asset);
	void dump(SndAmbient* asset);
	void dump(SndAmbientElement* asset);
	void dump(SndBreathState* asset);
	void dump(SndReverbPreset* asset);
	void dump(SndAcoustics* asset);
}
