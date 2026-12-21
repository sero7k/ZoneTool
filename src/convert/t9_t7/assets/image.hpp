#pragma once

namespace zonetool::t9::converter::t7::image
{
	std::uint32_t hash_name(const std::string& name);
	std::string dump_grade_lut(const std::string& name, const GfxImage* grade, unsigned int table);
	zonetool::t7::GfxImage* dump_white_cookie_array(utils::memory::allocator& allocator);
	zonetool::t7::GfxImage* dump_blank(const std::string& name, DXGI_FORMAT format, unsigned int width, unsigned int height,
		utils::memory::allocator& allocator);
	zonetool::t7::GfxImage* convert(const GfxImage* asset, zonetool::t7::GfxImageSemantic semantic, utils::memory::allocator& allocator);
	std::optional<std::string> dump_with_alpha(const GfxImage* color, const GfxImage* alpha, zonetool::t7::GfxImageSemantic semantic);
	std::optional<std::string> dump_tinted(const GfxImage* color, const std::array<float, 3>& tint, const GfxImage* mask, zonetool::t7::GfxImageSemantic semantic);
	bool dump(const GfxImage* asset, zonetool::t7::GfxImageSemantic semantic = zonetool::t7::IMG_SEMANTIC_UNKNOWN);
	void clear();
}
