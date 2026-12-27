#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::weather
{
	void dump(WeatherDef* asset);
	void dump(WeatherStateDef* asset);
	void dump(WeatherMapDef* asset);
}
