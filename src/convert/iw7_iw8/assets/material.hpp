#pragma once

#include "techset/native.hpp"

namespace zonetool::iw7::converter::iw8::material
{
	void dump(Material* asset);
	void dump_effect(Material* asset);
	void dump_sun(Material* asset);
	std::string dump_decal(Material* asset);
	void dump_2d(Material* asset);
	std::string dump_lit(Material* asset, techset::native::geometry type);
	std::string dump_glass_piece(Material* asset, bool shattered);
	std::string dump_sky(Material* asset, const std::array<float, 3>& rotation_angles);
	unsigned char get_world_sort_key(Material* asset);
	zonetool::iw8::GfxSModelSurfCullType get_smodel_cull_type(Material* asset);
	zonetool::iw8::CameraRegion get_smodel_camera_region(Material* asset);
	bool is_animated(Material* asset);
	bool is_visible(Material* asset);
	bool is_native_effect(Material* asset);
	zonetool::iw8::GfxSModelSurfEmitType get_smodel_emit_type(Material* asset);
	shader::vertex_layer_format get_world_layer_format(Material* asset);
}
