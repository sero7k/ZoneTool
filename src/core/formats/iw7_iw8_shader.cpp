#include <std_include.hpp>

#include "iw7_iw8_shader.hpp"

#include <utils/string.hpp>

namespace iw7_iw8_shader
{
	namespace
	{
		enum blend_factor : std::uint32_t // IW7 load bits (0x141553700), IW8 uses the same order
		{
			BLEND_ZERO = 1,
			BLEND_ONE = 2,
			BLEND_SRC_COLOR = 3,
			BLEND_DEST_COLOR = 9,
			BLEND_SRC1_COLOR = 11,
			BLEND_INV_SRC1_ALPHA = 14,
		};

		struct blend_equation
		{
			std::uint32_t source;
			std::uint32_t destination;
			std::uint32_t operation;
		};

		void check_factor(const std::uint32_t factor)
		{
			if (factor > BLEND_INV_SRC1_ALPHA)
			{
				throw std::runtime_error(utils::string::va("blend factor %u has no iw8 code", factor));
			}
		}

		std::uint64_t to_iw8_source(const std::uint32_t factor)
		{
			check_factor(factor);
			return factor <= BLEND_ZERO ? 1 : factor == BLEND_ONE ? 0 : factor - 1;
		}

		std::uint64_t to_iw8_destination(const std::uint32_t factor)
		{
			check_factor(factor);
			return factor <= BLEND_ZERO ? 0 : factor - 1;
		}

		std::uint32_t from_iw8_source(const std::uint32_t code)
		{
			return code == 0 ? BLEND_ONE : code == 1 ? BLEND_ZERO : code + 1;
		}

		std::uint32_t from_iw8_destination(const std::uint32_t code)
		{
			return code + 1;
		}

		std::uint64_t to_iw8_equation(const blend_equation& blend)
		{
			return to_iw8_source(blend.source) | to_iw8_destination(blend.destination) << 4 | static_cast<std::uint64_t>(blend.operation - 1) << 8;
		}

		std::uint32_t to_iw7_equation(const std::uint32_t bits)
		{
			return from_iw8_source(bits & 0xF) | from_iw8_destination(bits >> 4 & 0xF) << 4 | ((bits >> 8 & 7) + 1) << 8;
		}

		blend_equation read_equation(const std::uint32_t bits)
		{
			return {bits & 0xF, bits >> 4 & 0xF, bits >> 8 & 7};
		}
	}

	std::uint32_t to_iw8_sampler(const std::uint8_t sampler_state)
	{
		const auto clamp_u = (sampler_state & IW7_SAMPLER_CLAMP_U) != 0;
		const auto clamp_v = (sampler_state & IW7_SAMPLER_CLAMP_V) != 0;
		switch (sampler_state & IW7_SAMPLER_FILTER_MASK)
		{
		case 0x00:
		case 0x01:
			return clamp_u && clamp_v ? IW8_SAMPLER_POINT_CLAMP : IW8_SAMPLER_POINT_WRAP;
		case 0x02:
			return clamp_u && clamp_v ? IW8_SAMPLER_BILINEAR_CLAMP : IW8_SAMPLER_BILINEAR_WRAP;
		case 0x0A:
			if (clamp_u && clamp_v)
			{
				return IW8_SAMPLER_TRILINEAR_CLAMP;
			}
			break;
		default:
			break;
		}

		return clamp_u ? (clamp_v ? IW8_SAMPLER_ANISO_CLAMP : IW8_SAMPLER_ANISO_CLAMP_WRAP)
			: (clamp_v ? IW8_SAMPLER_ANISO_WRAP_CLAMP : IW8_SAMPLER_ANISO_WRAP);
	}

	std::uint8_t to_iw7_sampler(const std::uint32_t sampler)
	{
		switch (sampler)
		{
		case IW8_SAMPLER_ANISO_WRAP:
		case IW8_SAMPLER_LINEAR_WRAP:
			return 0x13;
		case IW8_SAMPLER_ANISO_CLAMP_WRAP:
		case IW8_SAMPLER_LINEAR_CLAMP_WRAP:
			return 0x33;
		case IW8_SAMPLER_ANISO_WRAP_CLAMP:
		case IW8_SAMPLER_LINEAR_WRAP_CLAMP:
			return 0x53;
		case IW8_SAMPLER_ANISO_CLAMP:
		case IW8_SAMPLER_LINEAR_CLAMP:
			return 0x73;
		case IW8_SAMPLER_TRILINEAR_CLAMP:
			return 0x6A;
		case IW8_SAMPLER_BILINEAR_CLAMP:
			return 0x62;
		case IW8_SAMPLER_BILINEAR_WRAP:
			return 0x02;
		case IW8_SAMPLER_POINT_CLAMP:
		case IW8_SAMPLER_POINT_MIP_LINEAR_CLAMP:
			return 0x61;
		case IW8_SAMPLER_POINT_WRAP:
			return 0x01;
		default:
			throw std::runtime_error(utils::string::va("sampler s%u has no iw7 state", sampler));
		}
	}

	state_bits to_iw8_state(const iw7_load_state& state)
	{
		state_bits result{};
		auto& depth = result.depth_stencil_rasterizer;

		const auto cull = state[0] >> IW7_BITS0_CULL_SHIFT & 3;
		depth |= cull == IW7_BITS0_CULL_BACK ? IW8_DEPTH_CULL_BACK : 0;
		depth |= cull == IW7_BITS0_CULL_FRONT ? IW8_DEPTH_CULL_FRONT : 0;
		depth |= state[1] & IW7_BITS1_DEPTH_WRITE ? IW8_DEPTH_WRITE : 0;
		if (!(state[1] & IW7_BITS1_DEPTH_TEST_DISABLE))
		{
			depth |= static_cast<std::uint64_t>(state[1] >> IW7_BITS1_DEPTH_TEST_SHIFT & 3) << IW8_DEPTH_TEST_SHIFT;
		}

		const auto offset = state[1] & IW7_BITS1_OFFSET_MASK;
		depth |= offset == IW7_BITS1_OFFSET_SHADOW ? IW8_DEPTH_OFFSET_SHADOW : offset ? IW8_DEPTH_OFFSET_DECAL : 0;

		const auto color = read_equation(state[2]);
		if (color.operation)
		{
			const auto alpha = read_equation(state[2] >> 12);
			result.blend = to_iw8_equation(color) | (alpha.operation ? to_iw8_equation(alpha) << 11 : 0);
		}

		return result;
	}

	iw7_load_state to_iw7_state(const state_bits& state)
	{
		iw7_load_state result{};
		const auto depth = state.depth_stencil_rasterizer;
		const auto cull = depth & IW8_DEPTH_CULL_MASK;
		const auto iw7_cull = cull == IW8_DEPTH_CULL_BACK ? IW7_BITS0_CULL_BACK : cull == IW8_DEPTH_CULL_FRONT ? IW7_BITS0_CULL_FRONT : 1;
		result[0] = static_cast<std::uint32_t>(iw7_cull) << IW7_BITS0_CULL_SHIFT | 0x40 | (depth & IW8_DEPTH_ALPHA_TEST ? 0x6 : 0x0);

		result[1] = depth & IW8_DEPTH_WRITE ? IW7_BITS1_DEPTH_WRITE : 0;
		result[1] |= static_cast<std::uint32_t>(depth >> IW8_DEPTH_TEST_SHIFT & 3) << IW7_BITS1_DEPTH_TEST_SHIFT;
		result[1] |= depth & IW8_DEPTH_OFFSET_SHADOW ? IW7_BITS1_OFFSET_SHADOW : depth & IW8_DEPTH_OFFSET_DECAL ? IW7_BITS1_OFFSET_DECAL : 0;

		const auto blend = static_cast<std::uint32_t>(state.blend & 0x3FFFFF);
		const auto unused = static_cast<std::uint32_t>(state.blend >> 32);
		for (auto target = 0u; target < 3; target++)
		{
			auto& bits = result[2 + target];
			bits = blend ? to_iw7_equation(blend & 0x7FF) | to_iw7_equation(blend >> 11) << 12 : 0x12012;
			bits |= (~(unused >> target * 4) & 0xF) << IW7_BLEND_WRITE_MASK_SHIFT;
		}

		return result;
	}

	bool is_dual_source_blend(const std::uint32_t iw7_blend)
	{
		const auto color = read_equation(iw7_blend);
		return color.operation && (color.source >= BLEND_SRC1_COLOR || color.destination >= BLEND_SRC1_COLOR);
	}

	bool is_multiply_blend(const std::uint32_t iw7_blend)
	{
		const auto color = read_equation(iw7_blend);
		return color.operation && (color.source == BLEND_DEST_COLOR || color.destination == BLEND_SRC_COLOR);
	}
}
