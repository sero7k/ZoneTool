#pragma once
#include "material.hpp"

namespace zonetool::t9::converter::t7::xmodel
{
	using triangle_uvs = std::array<std::array<float, 2>, 3>;
	using triangle_callback = std::function<void(const float* a, const float* b, const float* c, const triangle_uvs& uvs, const Material* material)>;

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

	struct kept_bone
	{
		std::string name;
		const DObjAnimMat* rest;
	};

	struct physical_options // a model that moves or breaks
	{
		float scale = 1.0f;
		std::vector<kept_bone> bones; // after the root, all children of it
		std::vector<std::uint32_t> bone_map; // T9 bone to the bone of the converted model
		const XModel* wreck = nullptr;
		std::uint32_t wreck_bone = 0;
	};

	const XModel* apply_overrides(const XModel* asset, material::override_list overrides);
	std::vector<model_surface> read_surfaces(const XModel* asset, bool lowest_detail);
	bool for_each_triangle(const XModel* asset, const triangle_callback& callback);
	bool dump(const XModel* asset);
	bool dump(const XModel* asset, const std::string& output_name, const std::string& material_name);
	bool dump(const XModel* asset, const std::string& output_name, const std::string& material_name, const XSkeleton* skeleton, const physical_options* physics = nullptr,
		std::uint32_t siege_parts = 0);
	const XSkeleton* find_skeleton(const XModel* asset);
	std::uint32_t count_bones(const XSkeleton* skeleton);
	bool dump_physical(const XModel* asset, const std::string& output_name, const physical_options& options);
	bool dump_siege(const XModel* asset, const std::string& output_name, std::uint32_t part_count);
	bool dump_animated(const XModel* asset, const std::string& output_name);
}
