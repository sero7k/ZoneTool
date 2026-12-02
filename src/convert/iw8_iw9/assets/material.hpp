#pragma once

namespace zonetool::iw8::converter::iw9::material
{
	struct stock_texture
	{
		unsigned char index;
		std::uint64_t image;
		bool common;
	};

	struct stock_material
	{
		std::uint64_t techset;
		bool techset_common;
		unsigned int material_type;
		unsigned int contents;
		unsigned char camera_region;
		unsigned char sort_key;
		unsigned char unknown17;
		unsigned char unknown1A;
		char unknown40[0x18];
		int layer_count;
		int used_layer_count;
		bool alpha;
		bool alpha_test;
		bool wind;
		bool two_sided;
		bool no_cull;
		bool sky;
		bool atlas;
		bool has_fade;
		bool has_glass_parms;
		std::vector<stock_texture> textures;
		std::vector<zonetool::iw9::MaterialConstantDef> constants;
	};

	zonetool::iw9::XHash name(const char* name);
	zonetool::iw9::Material* reference(const Material* asset, utils::memory::allocator& allocator);
	zonetool::iw9::Material* convert(const Material* asset, utils::memory::allocator& allocator);
	void dump(Material* asset);
	void dump_compass_material(GfxImage* image);
	zonetool::iw9::Material* dump_sky_material(GfxImage* image, utils::memory::allocator& allocator, const Material* source_sky = nullptr);
	void dump_donor_techsets();
}
