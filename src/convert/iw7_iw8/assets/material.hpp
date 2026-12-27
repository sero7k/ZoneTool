#pragma once

#include "techset.hpp"

namespace zonetool::iw7::converter::iw8::material
{
	enum class donor_kind
	{
		lit,
		flag_wave,
		glass,
		frosted_glass,
		emissive,
		layered,
		trans,
		foliage,
		foliage_wave,
	};

	void dump(Material* asset);
	void dump_effect(Material* asset);
	void dump_sprite(Material* asset, bool lit);
	void dump_sun(Material* asset);
	std::string dump_decal(Material* asset);
	void dump_2d(Material* asset);
	std::string dump_lit(Material* asset, techset::generated_techset techset);
	std::string dump_glass_piece(Material* asset, bool shattered);
	std::string dump_sky(Material* asset, const GfxImage* sky_image, const std::array<float, 3>& rotation_angles);
	zonetool::iw8::GfxSModelSurfCullType get_smodel_cull_type(Material* asset);
	zonetool::iw8::CameraRegion get_smodel_camera_region(Material* asset);
	bool has_wind(Material* asset);
	bool is_visible(Material* asset);
	bool is_additive_sprite(Material* asset);
	bool is_emissive_sprite(Material* asset);
	bool is_masked_emissive_sprite(Material* asset);
	zonetool::iw8::GfxSModelSurfEmitType get_smodel_emit_type(Material* asset);
	unsigned int get_world_layer_count(Material* asset);
	bool has_world_layer_normal_transform(Material* asset, unsigned int layer);
	struct falloff_parms
	{
		std::array<float, 2> angle;
		std::array<float, 4> opaque_color;
		std::array<float, 4> transparent_color;
	};

	std::optional<std::array<float, 4>> get_zfeather_parms(Material* asset);
	std::optional<std::array<float, 4>> get_eye_offset_parms(Material* asset);
	std::optional<falloff_parms> get_falloff_parms(Material* asset);
	void dump_donor_techsets();
}
