#pragma once

namespace zonetool::jup::converter::t10::fxworld
{
	void dump(FxWorld* asset);
	void dump(FxWorldTransientZone* asset);
	void dump(GlassWorld* asset);
	void dump(WaterSystem* asset);
	void dump(WaterVis* asset);
	void dump(ParticleSystemDef* asset);
}
