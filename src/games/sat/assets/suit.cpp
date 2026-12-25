#include <std_include.hpp>
#include "suit.hpp"
#include "rawfile.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void suit_def::walk(Walk walk, SuitDef& asset)
	{
		walk_bundle_data(walk, asset.data);
		walk.asset(ASSET_TYPE_CAMERA, asset.unknown568);
		for (auto& reference : asset.unknownBE8)
		{
			walk.asset(ASSET_TYPE_CURVE, reference);
		}
		for (auto& reference : asset.unknown1350)
		{
			walk.asset(ASSET_TYPE_IMPULSEMOTION, reference);
		}
		for (auto& reference : asset.unknown1368)
		{
			walk.asset(ASSET_TYPE_CURVE, reference);
		}
		walk.asset(ASSET_TYPE_SUITANIMPACKAGE, asset.unknown4E8);
		for (auto& reference : asset.unknown508)
		{
			walk.asset(ASSET_TYPE_SUITANIMPACKAGE, reference);
		}
		for (auto& reference : asset.unknown4F0)
		{
			walk.asset(ASSET_TYPE_SUITANIMPACKAGE, reference);
		}
		walk.asset(ASSET_TYPE_AI_ASM, asset.unknownC8);
		walk.asset(ASSET_TYPE_XANIMSET, asset.unknownC0);
		walk.asset(ASSET_TYPE_SCRIPTABLE, asset.unknown4E0);
		walk.asset(ASSET_TYPE_XMODEL, asset.unknown8F8);
		walk.asset(ASSET_TYPE_SCRIPTABLE, asset.unknown900);
		walk.asset(ASSET_TYPE_SCRIPTABLE, asset.unknown910);
		walk.asset(ASSET_TYPE_SCRIPTABLE, asset.unknown920);
		walk.asset(ASSET_TYPE_SCRIPTABLE, asset.unknown930);
		for (auto& reference : asset.unknown1E08)
		{
			walk.asset(ASSET_TYPE_IMPULSEMOTION, reference);
		}
		for (auto& reference : asset.unknown4B0)
		{
			walk.asset(ASSET_TYPE_RUMBLE, reference);
		}
		for (auto& reference : asset.unknown4D0)
		{
			walk.asset(ASSET_TYPE_RUMBLE, reference);
		}
		walk.asset(ASSET_TYPE_RUMBLE, asset.unknown4C8);
		walk.asset(ASSET_TYPE_RUMBLE, asset.unknown4C0);
		walk.asset(ASSET_TYPE_RUMBLE, asset.unknown4A8);
		walk.asset(ASSET_TYPE_FOOTSTEPSFXTABLE, asset.unknown640);
		walk.asset(ASSET_TYPE_FOOTSTEPSFXTABLE, asset.unknown650);
		walk.asset(ASSET_TYPE_FOOTSTEPSFXTABLE, asset.unknown648);
		walk.asset(ASSET_TYPE_FOOTSTEPSFXTABLE, asset.unknown638);
		for (auto& reference : asset.unknown698)
		{
			walk.asset(ASSET_TYPE_FOOTSTEP_VFX, reference);
		}
		walk.asset(ASSET_TYPE_FOOTSTEP_VFX, asset.unknown6F8);
		walk.asset(ASSET_TYPE_FOOTSTEP_VFX, asset.unknown6F0);
		for (auto& reference : asset.unknown700)
		{
			walk.asset(ASSET_TYPE_FOOTSTEP_VFX, reference);
		}
		for (auto& reference : asset.unknown728)
		{
			walk.asset(ASSET_TYPE_VFX, reference);
		}
		for (auto& entry : asset.unknown7D0)
		{
			walk.asset(ASSET_TYPE_VFX, entry.effect);
		}
		walk.asset(ASSET_TYPE_CINEMATIC_MOTION, asset.unknown5B0);
		walk.asset(ASSET_TYPE_IMPULSEMOTION, asset.unknown18E8);
		walk.asset(ASSET_TYPE_CURVE, asset.unknown1F28);
		for (auto& reference : asset.unknown548)
		{
			walk.asset(ASSET_TYPE_XMODEL, reference);
		}
		walk.asset(ASSET_TYPE_CINEMATIC_MOTION, asset.unknown598);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown368);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown380);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown360);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown378);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown370);
		for (auto& reference : asset.unknown388)
		{
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, reference);
		}
		walk.asset(ASSET_TYPE_CINEMATIC_MOTION, asset.unknown590);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown310);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown330);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown308);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown328);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown320);
		for (auto& reference : asset.unknown340)
		{
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, reference);
		}
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown318);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown338);
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown300);
		for (auto& reference : asset.unknown350)
		{
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, reference);
		}
		for (auto& reference : asset.unknown498)
		{
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, reference);
		}
		for (auto& reference : asset.unknown228)
		{
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, reference);
		}
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown3C0);
		for (auto& entry : asset.unknown418)
		{
			walk_keyed_curve(walk, entry);
		}
		walk.asset(ASSET_TYPE_RUMBLE_GRAPH, asset.unknown3B8);
		for (auto& entry : asset.unknown458)
		{
			walk_keyed_curve(walk, entry);
		}
		walk_keyed_curve(walk, asset.unknown3F8);
		walk_keyed_curve(walk, asset.unknown448);
		for (auto& reference : asset.unknown488)
		{
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, reference);
		}
		walk_keyed_curve(walk, asset.unknown3E8);
		walk_keyed_curve(walk, asset.unknown438);
		walk_keyed_curve(walk, asset.unknown408);
		for (auto& reference : asset.unknown478)
		{
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, reference);
		}
		walk_keyed_curve(walk, asset.unknown3D8);
		walk_keyed_curve(walk, asset.unknown3A8);
		walk_keyed_curve(walk, asset.unknown3C8);
		walk_keyed_curve(walk, asset.unknown11E8);
		for (auto& reference : asset.unknown5A0)
		{
			walk.asset(ASSET_TYPE_CINEMATIC_MOTION, reference);
		}
		for (auto& reference : asset.unknown570)
		{
			walk.asset(ASSET_TYPE_CAMERA, reference);
		}
		for (auto& reference : asset.unknown260)
		{
			walk.asset(ASSET_TYPE_RUMBLE_GRAPH, reference);
		}
		for (auto& entry : asset.unknown288)
		{
			walk_keyed_curve(walk, entry);
		}
		for (auto& entry : asset.unknown2A8)
		{
			walk.asset(ASSET_TYPE_VFX, entry.effect);
		}
		for (auto& reference : asset.unknown2E8)
		{
			walk.asset(ASSET_TYPE_RUMBLE, reference);
		}
		walk.asset(ASSET_TYPE_CINEMATIC_MOTION, asset.unknown588);
		for (auto& reference : asset.unknown528)
		{
			walk.asset(ASSET_TYPE_XMODEL, reference);
		}
		walk.asset(ASSET_TYPE_CURVE, asset.unknown5E0);
		walk.asset(ASSET_TYPE_CURVE, asset.unknown5C8);
		walk.asset(ASSET_TYPE_CURVE, asset.unknown5B8);
		walk.asset(ASSET_TYPE_CURVE, asset.unknown5D8);
		walk.asset(ASSET_TYPE_CURVE, asset.unknown5E8);
		walk.asset(ASSET_TYPE_CURVE, asset.unknown5C0);
		for (auto& reference : asset.unknown5F0)
		{
			walk.asset(ASSET_TYPE_CURVE, reference);
		}
		walk.asset(ASSET_TYPE_CURVE, asset.unknown5D0);
		for (auto& reference : asset.unknown850.curves)
		{
			walk.asset(ASSET_TYPE_CURVE, reference);
		}
		for (auto& reference : asset.unknown850.tables)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, reference);
		}
		walk.asset(ASSET_TYPE_IMPACTSFXTABLE, asset.unknown1530);
		walk.asset(ASSET_TYPE_IMPULSEMOTION, asset.unknown1538);
		for (auto& reference : asset.unknown16B8)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, reference);
		}
		walk.asset(ASSET_TYPE_IMPULSEMOTION, asset.unknown15A8);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown1610);
		walk.asset(ASSET_TYPE_FOOTSTEP_VFX, asset.unknown1618);
		walk.asset(ASSET_TYPE_IMPULSEMOTION, asset.unknown1740);
		walk.asset(ASSET_TYPE_IMPULSEMOTION, asset.unknown17B0);
		walk.asset(ASSET_TYPE_IMPULSEMOTION, asset.unknown1820);
		walk.asset(ASSET_TYPE_IMPULSEMOTION, asset.unknown1868);
		walk.asset(ASSET_TYPE_CURVE, asset.unknown940);
		walk.asset(ASSET_TYPE_CURVE, asset.unknown1F90);
		walk.asset(ASSET_TYPE_CURVE, asset.unknown1FA0);
		walk.asset(ASSET_TYPE_CURVE, asset.unknown1FB0);
		walk.asset(ASSET_TYPE_CURVE, asset.unknown1FC0);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown138);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown150);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknownF0);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown100);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown110);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknownE0);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknownD0);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown1E0);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown1B0);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown1C8);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown1F8);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown208);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown180);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown198);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown168);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown120);
		walk.asset(ASSET_TYPE_HANDPLANTSFXTABLE, asset.unknown658);
		for (auto& reference : asset.unknown668)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, reference);
		}
		walk.asset(ASSET_TYPE_FOLIAGEIMPACTFXTABLE, asset.unknown628);
		for (auto& reference : asset.unknown140)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, reference);
		}
		for (auto& reference : asset.unknown158)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, reference);
		}
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknownF8);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown108);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown118);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknownE8);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknownD8);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown1E8);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown1B8);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown1D0);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown1F0);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown1C0);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown1D8);
		walk.asset(ASSET_TYPE_MATERIALSFXTABLE, asset.unknown200);
		for (auto& reference : asset.unknown210)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, reference);
		}
		for (auto& reference : asset.unknown188)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, reference);
		}
		for (auto& reference : asset.unknown1A0)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, reference);
		}
		for (auto& reference : asset.unknown170)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, reference);
		}
		for (auto& reference : asset.unknown128)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, reference);
		}
		walk.asset(ASSET_TYPE_HANDPLANTSFXTABLE, asset.unknown660);
		for (auto& reference : asset.unknown678)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, reference);
		}
		walk.asset(ASSET_TYPE_FOLIAGEIMPACTFXTABLE, asset.unknown630);
		for (auto& reference : asset.unknown1FE8)
		{
			walk.asset(ASSET_TYPE_FOOTSTEP_VFX, reference);
		}
		walk.asset(ASSET_TYPE_VFX, asset.unknown2050);
		walk.asset(ASSET_TYPE_MATERIALFLOATTABLE, asset.unknown2068);
		walk.asset(ASSET_TYPE_MATERIALFLOATTABLE, asset.unknown20B8);
		walk.asset(ASSET_TYPE_MATERIALFLOATTABLE, asset.unknown20D8);
		walk.asset(ASSET_TYPE_MATERIALFLOATTABLE, asset.unknown20E8);
		walk.asset(ASSET_TYPE_MATERIALFLOATTABLE, asset.unknown20F8);
		walk.asset(ASSET_TYPE_MATERIALFLOATTABLE, asset.unknown2108);
		walk.asset(ASSET_TYPE_MATERIALFLOATTABLE, asset.unknown2118);
		walk.asset(ASSET_TYPE_MATERIALFLOATTABLE, asset.unknown2128);
		walk.asset(ASSET_TYPE_MATERIALFLOATTABLE, asset.unknown2138);
		walk.asset(ASSET_TYPE_MATERIALFLOATTABLE, asset.unknown2148);
		for (auto& reference : asset.unknown2158)
		{
			walk.asset(ASSET_TYPE_CURVE, reference);
		}
		for (auto& reference : asset.unknown2258)
		{
			walk.asset(ASSET_TYPE_XMODEL, reference);
		}
		for (auto& reference : asset.unknown2288)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, reference);
		}
		for (auto& reference : asset.unknown23B8)
		{
			walk.asset(ASSET_TYPE_MATERIALFLOATTABLE, reference);
		}
		walk.asset(ASSET_TYPE_MATERIALFLOATTABLE, asset.unknown23E0);
		walk.asset(ASSET_TYPE_MATERIALFLOATTABLE, asset.unknown23F8);
		for (auto& reference : asset.unknown2400)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, reference);
		}
	}

	template class walked_asset<suit_def, SuitDef, ASSET_TYPE_SUIT>;
}
