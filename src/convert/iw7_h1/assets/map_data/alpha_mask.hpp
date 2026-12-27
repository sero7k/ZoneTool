#pragma once

#include <DirectXTex.h>

namespace zonetool::iw7::converter::h1::map_data
{
	struct alpha_test // ps eff7a7f1a8ba4af1, 757a628caf8e823e, 5dd4b0d8f556d3e8, fe1b2f873b48287e
	{
		std::uint32_t texture;
		std::uint32_t channel;
		bool uses_vertex_alpha;
	};

	struct mask_level
	{
		std::int32_t width;
		std::int32_t height;
		std::vector<std::uint8_t> texels;
	};

	class alpha_mask
	{
	public:
		alpha_mask(const DirectX::ScratchImage& image, const alpha_test& test, std::uint8_t sampler_state);

		std::int32_t width() const;
		std::int32_t height() const;
		bool is_opaque(double s, double t, double vertex_alpha, double lod) const;

	private:
		std::vector<mask_level> levels_;
		bool uses_vertex_alpha_;
		bool clamps_s_;
		bool clamps_t_;

		double sample(const mask_level& level, double s, double t) const;
	};

	std::optional<alpha_mask> load_shadow_mask(const Material* material);
}
