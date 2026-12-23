#include <std_include.hpp>
#include "t7.hpp"
#include "surface_shader.hpp"

namespace zonetool::t7::surface_shader
{
	namespace
	{
		constexpr std::uint32_t techset_deferred = 2;
		constexpr std::uint32_t techset_decal = 8;
		constexpr std::uint32_t gbuffer_targets = 3;

		struct element
		{
			std::string_view name;
			std::uint32_t index;
		};

		std::vector<element> read_signature(const std::string_view program, const std::string_view tag)
		{
			const auto read = [&](const std::size_t offset)
			{
				std::uint32_t value = 0;
				if (offset + sizeof(value) <= program.size())
				{
					std::memcpy(&value, program.data() + offset, sizeof(value));
				}

				return value;
			};

			std::vector<element> result;
			for (auto i = 0u; i < read(28); i++)
			{
				const auto chunk = static_cast<std::size_t>(read(32 + i * 4));
				if (chunk + 16 > program.size() || program.substr(chunk, 4) != tag)
				{
					continue;
				}

				for (auto e = 0u; e < read(chunk + 8); e++)
				{
					const auto entry = chunk + 16 + e * 24;
					const auto name = chunk + 8 + read(entry);
					if (name < program.size())
					{
						result.emplace_back(program.data() + name, read(entry + 4));
					}
				}
			}

			return result;
		}

		bool is_gbuffer(const MaterialTechnique* technique)
		{
			return technique && technique->name && std::string_view(technique->name).ends_with("gbuffer");
		}
	}

	std::optional<surface> find(const Material* material)
	{
		const auto* techset = material ? material->techniqueSet : nullptr;
		if (!techset || !(techset->renderFlags & techset_deferred))
		{
			return {};
		}

		for (auto i = 0u; i < std::size(techset->techniques); i++)
		{
			const auto* technique = techset->techniques[i];
			const auto* shader = is_gbuffer(technique) ? technique->drawMethods[0].pixelShader : nullptr;
			if (!shader || !shader->prog.loadDef.program || !shader->prog.loadDef.programSize)
			{
				continue;
			}

			const std::string_view program(reinterpret_cast<const char*>(shader->prog.loadDef.program), shader->prog.loadDef.programSize);
			const auto projected = std::ranges::any_of(read_signature(program, "ISGN"), [](const element& input)
			{
				return input.name == "TEXCOORD" && input.index == 4;
			});
			if (projected || read_signature(program, "OSGN").size() != gbuffer_targets)
			{
				return {};
			}

			return surface{shader, i, (techset->renderFlags & techset_decal) != 0};
		}

		return {};
	}
}
