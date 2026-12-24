#include <std_include.hpp>
#include "physpreset.hpp"

namespace zonetool::t8::converter::t7::physpreset
{
	zonetool::t7::PhysPreset* convert(const PhysPreset* asset, utils::memory::allocator& allocator)
	{
		auto* converted = allocator.allocate<zonetool::t7::PhysPreset>();
		converted->name = allocator.duplicate_string(xhash_name(asset->name));
		converted->flags = asset->flags;
		converted->mass = asset->mass;
		converted->bounce = asset->bounce;
		converted->friction = asset->friction;
		converted->damping_linear = asset->damping_linear;
		converted->damping_angular = asset->damping_angular;
		converted->bulletForceScale = asset->bulletForceScale;
		converted->explosiveForceScale = asset->explosiveForceScale;
		converted->sndAliasPrefix = "";
		converted->canFloat = asset->canFloat;
		converted->gravityScale = asset->gravityScale;
		for (auto axis = 0; axis < 3; axis++)
		{
			converted->centerOfMassOffset[axis] = asset->centerOfMassOffset[axis];
			converted->buoyancyBoxMin[axis] = asset->buoyancyBoxMin[axis];
			converted->buoyancyBoxMax[axis] = asset->buoyancyBoxMax[axis];
		}

		if (asset->fx || asset->impactFxTable || asset->impactSoundsTable)
		{
			ZONETOOL_WARNING("Physics preset \"%s\" loses its effects and impact sounds", converted->name);
		}

		return converted;
	}

	void dump(const PhysPreset* asset)
	{
		utils::memory::allocator allocator;
		auto* converted = convert(asset, allocator);
		write_asset(zonetool::t7::ASSET_TYPE_PHYSPRESET, converted, converted->name);
	}
}
