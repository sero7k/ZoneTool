#pragma once

namespace zonetool::iw7::converter::h1::xmodel
{
	struct reticle_surface
	{
		std::string bone;
		std::string material;
		float half_size;
	};

	void dump(XModel* asset, const reticle_surface* reticle = nullptr);
	void dump_used(const std::string& name, const reticle_surface* reticle = nullptr);
	bool is_dumped(const std::string& name);
	void dump_reticle(const std::string& name, scr_string_t bone_name, const std::string& material, float half_size, float lod_dist);
}
