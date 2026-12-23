#pragma once
#include "material.hpp"

namespace zonetool::t9::converter::t7::xmodel
{
	using triangle_callback = std::function<void(const float* a, const float* b, const float* c, const Material* material)>;

	struct model_surface
	{
		const Material* material;
		std::vector<std::array<float, 3>> positions;
		std::vector<XSurfaceVertex> vertices;
		std::vector<std::uint16_t> indices;
	};

	struct model_variant
	{
		XModel model;
		std::vector<XModelLodMaterials> lod_materials;
		std::vector<std::vector<Material*>> materials;
	};

	struct physical_options // a model that moves or breaks
	{
		float scale = 1.0f;
		std::optional<std::uint32_t> only_bone;
	};

	const XModel* apply_overrides(const XModel* asset, material::override_list overrides);
	std::vector<model_surface> read_surfaces(const XModel* asset, bool lowest_detail);
	bool for_each_triangle(const XModel* asset, const triangle_callback& callback);
	bool dump(const XModel* asset);
	bool dump(const XModel* asset, const std::string& output_name, const std::string& material_name);
	bool dump(const XModel* asset, const std::string& output_name, const std::string& material_name, const XSkeleton* skeleton, const physical_options* physics = nullptr);
	const XSkeleton* find_skeleton(const XModel* asset);
	std::uint32_t count_bones(const XSkeleton* skeleton);
	bool dump_physical(const XModel* asset, const std::string& output_name, float scale);
	bool dump_animated(const XModel* asset, const std::string& output_name);
}
