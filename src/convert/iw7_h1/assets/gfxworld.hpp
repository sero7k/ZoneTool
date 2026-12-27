#pragma once

namespace zonetool::iw7::converter::h1::gfxworld
{
	struct static_model
	{
		std::string name;
		bool native;
		bool converted;
	};

	float get_lod_scale(unsigned short iw7_flags);
	void dump(GfxWorld* asset);
	void add_transient_zone(GfxWorldTransientZone* zone);
	void reference_assets();
	void finish();
}
