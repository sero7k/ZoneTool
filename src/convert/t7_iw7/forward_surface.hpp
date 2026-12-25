#pragma once

namespace zonetool::t7
{
	namespace converter::iw7::forward_surface
	{
		enum class role : std::uint32_t
		{
			albedo,
			alpha,
			normal,
			specular,
			gloss,
			occlusion,
			count,
		};

		struct surface_program
		{
			std::vector<std::uint8_t> bytecode;
			std::string reason;
			std::uint32_t labelled = 0;
			std::uint32_t from_decal_blend = 0;
			std::uint32_t anchored = 0;
			std::uint32_t literal = 0;
			std::optional<float> constant_specular;
			bool conditional_occlusion = false;
			std::uint32_t cut_at = 0;
			bool emission = false; // render target 3, w is relativeHDR
			bool only_emission = false;
			bool specular_boost = false; // specular is above 1
			bool final_alpha = false; // alpha is the one that the full program writes
		};

		const surface_program& get(const std::uint8_t* bytecode, std::size_t size, bool emission = false);

		const surface_program& coverage(const std::uint8_t* bytecode, std::size_t size);

		void clear();
	}
}
