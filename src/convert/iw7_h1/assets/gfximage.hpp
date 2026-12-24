#pragma once

#include "scriptfile.hpp"
#include <DirectXTex.h>

namespace zonetool::iw7::converter::h1::gfximage
{
	std::optional<std::string> dump(const GfxImage* asset);
	std::optional<std::string> dump_used(const std::string& name);
	std::optional<std::string> dump_color(const GfxImage* color_specular, const GfxImage* alpha);
	std::optional<std::string> dump_normal(const GfxImage* normal_gloss);
	std::optional<std::string> dump_specular(const GfxImage* color_specular, const GfxImage* normal_gloss);
	std::optional<std::string> dump_matte_specular();
	std::optional<std::string> dump_occlusion(const GfxImage* normal_gloss);
	std::optional<std::string> dump_reveal(const GfxImage* alpha_reveal);
	std::optional<std::string> dump_alpha(const GfxImage* alpha);
	std::optional<std::string> dump_sky(const GfxImage* asset, const std::array<float, 3>& rotation_angles, const std::array<float, 3>& color_scale,
		const scriptfile::sky_fog_params& fog);
	std::optional<std::string> dump_rgba(const std::string& name, std::size_t width, std::size_t height, const std::vector<float>& texels,
		DXGI_FORMAT format, zonetool::h1::IMG_TS semantic, bool cube);

	std::optional<std::string> dump_native(const GfxImage* asset);
	std::optional<std::string> dump_texture(const std::string& name, const DirectX::ScratchImage& texture, zonetool::h1::MapType map_type);
	std::optional<std::string> dump_chain(const std::string& name, const DirectX::ScratchImage& rgba, DXGI_FORMAT format,
		zonetool::h1::IMG_TS semantic, zonetool::h1::IMG_CATEGORY category);
	bool write(const std::string& name, const DirectX::ScratchImage& levels, zonetool::h1::IMG_TS semantic);
	bool dump_loadscreen(const GfxImage* asset, const std::string& out_name);

	zonetool::h1::IMG_TS convert_semantic(TextureSemantic semantic);
	std::optional<DirectX::ScratchImage> read_rgba(const GfxImage* asset);
	bool is_dumped(const std::string& name);
}
