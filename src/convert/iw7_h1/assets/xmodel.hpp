#pragma once

#include "techset/native.hpp"
#include "xsurface.hpp"

namespace zonetool::iw7::converter::h1::xmodel
{
	struct reticle_surface
	{
		std::string bone;
		std::string material;
		float half_size;
	};

	struct model_surface
	{
		xsurface::surface_kind kind;
		std::string material;
	};

	struct rigid_list
	{
		Bounds bounds;
		int bone;
		const Material* material;
		bool drawn;
	};

	struct queued_model
	{
		const XModel* asset;
		std::optional<reticle_surface> reticle;
		std::vector<model_surface> static_surfaces;
		bool is_static;
		bool is_dynamic;
		bool is_world;
	};

	inline unsigned short pack_inv_radius(const float radius) // 1 / 65536 units (0x1402CB0F0)
	{
		return static_cast<unsigned short>(std::clamp(std::lround(65536.0f / std::max(radius, 1.0f)), 1l, 65535l));
	}

	const Material* find_material(const Material* material);
	const MaterialTechniqueSet* find_native_techset(const Material* material); // null: stock shaders
	void dump(XModel* asset, const reticle_surface* reticle = nullptr);
	void dump_used(const std::string& name, const reticle_surface* reticle = nullptr);
	std::optional<std::string> dump_static(const XModel* asset); // no name: use the dynamic variant
	void use_in_world(const XModel* asset);
	std::uint32_t add_reactive_probe_tuples(const XModel* asset); // highest index
	std::unordered_set<std::string> get_dynamic_models();
	bool is_dumped(const std::string& name);
	void dump_reticle(const std::string& name, scr_string_t bone_name, const std::string& material, float half_size, float lod_dist);
	void finish();
}
