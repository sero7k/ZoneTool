#pragma once

#include "stage.hpp"

namespace zonetool::iw7::converter::iw8::techset::native
{
	struct native_techset
	{
		std::string name;
		zonetool::iw8::MaterialGeometryType type;
		std::vector<std::uint32_t> textures; // name hash by material index
		std::vector<std::uint32_t> constants;
		bool blended;
		bool reads_scene;
		bool sky;
		bool lit;
		bool effect;
		bool interface_2d;
		bool scope_stencil;
		bool visible;
		bool casts_shadow;
	};

	const native_techset* convert(const Material* asset, geometry type);
	const MaterialTechniqueSet* find_loaded_techset(const Material* asset);
	const char* find_map_image(std::uint32_t hash);

	struct technique_plan
	{
		zonetool::iw8::MaterialTechniqueType type;
		const char* name;
		std::vector<zonetool::iw8::MaterialRenderTargetFormat> formats;
		unsigned char color_count;
		std::uint64_t buffer_flags;
		unsigned char layout;
		state_bits state;
	};

	struct converted_pass
	{
		std::shared_ptr<shader_stage> vertex;
		std::shared_ptr<shader_stage> pixel;
		std::vector<technique_plan> plans;
	};

	struct converted_techset
	{
		std::optional<native_techset> result;
	};
}
