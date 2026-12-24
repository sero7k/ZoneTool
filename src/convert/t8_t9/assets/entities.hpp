#pragma once
#include "xmodel.hpp"

namespace zonetool::t8::converter::t9::entities
{
	EntityList* convert(const EntityList* source, converted_assets& assets); // T8 structs with the keys of T9, the order stays
	void convert_models(const EntityList* source, converted_assets& assets); // the models that entities name
	TriggerList* convert(const TriggerList* source, converted_assets& assets);
}
