#include <std_include.hpp>

#include "../../include.hpp"
#include "decls.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		namespace target = zonetool::h1;

		std::uint8_t convert_dest(const std::uint8_t dest)
		{
			return static_cast<std::uint8_t>(dest >= STREAM_DST_TEXCOORD_0 ? target::STREAM_DST_TEXCOORD_0 + (dest - STREAM_DST_TEXCOORD_0) : dest);
		}

		void extend_stream(std::vector<target::MaterialStreamRouting>& streams, const target::MaterialStreamRoutingSource source, const std::uint8_t mask)
		{
			const auto stream = std::ranges::find_if(streams, [&](const target::MaterialStreamRouting& routing)
			{
				return routing.source == source;
			});

			if (stream == streams.end())
			{
				throw std::runtime_error(utils::string::va("vertexdecl has no stream source %u", source));
			}

			stream->mask |= mask;
		}
	}

	converted_decl convert_decl(const MaterialVertexDeclaration* decl, const lighting_stream lighting, utils::memory::allocator& allocator)
	{
		converted_decl result{};
		if (!decl)
		{
			return result;
		}

		std::vector<target::MaterialStreamRouting> streams;
		for (auto i = 0u; i < decl->streamCount; i++)
		{
			const auto& routing = decl->routing.data[i];
			switch (routing.source)
			{
			case STREAM_SRC_SELF_VISIBILITY:
				result.self_visibility = true;
				break;
			case STREAM_SRC_PROBE_INDICES:
			case STREAM_SRC_PROBE_WEIGHTS:
				result.probe_tuple = true;
				break;
			default:
				if (routing.source >= target::STREAM_SRC_COUNT)
				{
					throw std::runtime_error(utils::string::va("stream source %u has no h1 source", routing.source));
				}

				streams.emplace_back(routing.source, convert_dest(routing.dest), routing.mask);
				break;
			}
		}

		if (result.self_visibility)
		{
			extend_stream(streams, target::STREAM_SRC_POSITION, 0x8);
		}

		std::string suffix;
		if (lighting == lighting_stream::world_lightmap)
		{
			suffix = "_wm";
			extend_stream(streams, target::STREAM_SRC_TEXCOORD_0, 0xC);
		}
		else if (lighting == lighting_stream::lightmap_unwrap && result.probe_tuple)
		{
			suffix = "_sm";
			streams.emplace_back(static_cast<unsigned char>(target::STREAM_SRC_LMAP_UNWRAP), static_cast<unsigned char>(target::STREAM_DST_TEXCOORD_4), static_cast<unsigned char>(0x3));
		}

		auto* converted = allocator.allocate<target::MaterialVertexDeclaration>();
		converted->name = allocator.duplicate_string(::game::add_source_postfix(std::string(decl->name) + suffix, ::game::iw7));
		converted->streamCount = static_cast<unsigned char>(streams.size());
		converted->hasOptionalSource = decl->hasOptionalSource;
		std::ranges::copy(streams, converted->routing.data);
		result.decl = converted;
		return result;
	}
}
