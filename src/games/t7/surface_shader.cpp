#include <std_include.hpp>
#include "t7.hpp"
#include "surface_shader.hpp"

#include <d3d11.h>

namespace zonetool::t7::surface_shader
{
	namespace
	{
		constexpr std::string_view volume_decal_prefix = "vd/";

		struct gbuffer_shader
		{
			const MaterialPixelShader* shader;
			std::uint32_t technique;
		};

		std::unordered_map<const MaterialTechniqueSet*, std::optional<gbuffer_shader>> volume_decals;
		std::mutex mutex;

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

		bool is_lit(const MaterialTechnique* technique)
		{
			const std::string_view name = technique && technique->name && technique->stateMap ? technique->name : "";
			return name.substr(name.find('.') + 1) == "lit";
		}

		std::optional<gbuffer_shader> find_gbuffer(const MaterialTechniqueSet* techset)
		{
			for (auto i = 0u; techset && i < std::size(techset->techniques); i++)
			{
				const auto* shader = is_gbuffer(techset->techniques[i]) ? techset->techniques[i]->drawMethods[0].pixelShader : nullptr;
				if (shader && shader->prog.loadDef.program && shader->prog.loadDef.programSize)
				{
					return gbuffer_shader{shader, i};
				}
			}

			return {};
		}

		std::string_view get_template(const MaterialTechniqueSet* techset)
		{
			const std::string_view name = techset->name ? techset->name : "";
			const auto slash = name.find('/');
			return slash == std::string_view::npos ? std::string_view() : name.substr(slash + 1, name.find('#') - slash - 1);
		}

		const MaterialTechniqueSet* find_world_techset(const MaterialTechniqueSet* techset) // volume decals project their uv
		{
			const MaterialTechniqueSet* result = nullptr;
			db_enum_assets(ASSET_TYPE_TECHNIQUE_SET, [&](void* header)
			{
				const auto* candidate = static_cast<const MaterialTechniqueSet*>(header);
				if (!result && candidate->name && std::string_view(candidate->name).starts_with("wc/") && get_template(candidate) == get_template(techset)
					&& find_gbuffer(candidate))
				{
					result = candidate;
				}
			});
			return result;
		}

		bool multiplies_color(const MaterialTechnique* technique)
		{
			const auto* state = technique->stateMap;
			return state && state->blend[0].rgbOp && state->blend[0].rgbSrc == D3D11_BLEND_ZERO && state->blend[0].rgbDst == D3D11_BLEND_SRC_COLOR;
		}

		std::array<std::uint8_t, 3> get_written(const MaterialTechnique* technique)
		{
			std::array<std::uint8_t, 3> result{15, 15, 15};
			const auto* state = technique->stateMap;
			for (auto i = 0u; state && i < result.size(); i++)
			{
				result[i] = static_cast<std::uint8_t>(state->blend[state->primitive.mrtBlending ? i : 0].writeMask);
			}

			return result;
		}

		std::uint32_t get_targets(const MaterialPixelShader* shader)
		{
			const std::string_view program(reinterpret_cast<const char*>(shader->prog.loadDef.program), shader->prog.loadDef.programSize);
			std::uint32_t targets = 0;
			for (const auto& output : read_signature(program, "OSGN"))
			{
				targets |= 1u << output.index;
			}

			return targets;
		}
	}

	std::optional<surface> find(const Material* material)
	{
		const auto* techset = material ? material->techniqueSet : nullptr;
		if (!techset || !techset->name || !(techset->renderFlags & TECHSET_FLAG_DEFERRED))
		{
			return {};
		}

		const auto own = find_gbuffer(techset);
		if (!own)
		{
			return {};
		}

		auto drawn = own;
		if (std::string_view(techset->name).starts_with(volume_decal_prefix))
		{
			std::lock_guard _(mutex);
			const auto [entry, inserted] = volume_decals.try_emplace(techset);
			if (inserted)
			{
				entry->second = find_gbuffer(find_world_techset(techset));
			}
			drawn = entry->second;
		}

		const auto targets = drawn ? get_targets(drawn->shader) : 0;
		if (!(targets & 1) || targets > 7)
		{
			return {};
		}

		return surface{drawn->shader, own->shader, own->technique, targets, (techset->renderFlags & TECHSET_FLAG_DECAL) != 0,
			multiplies_color(techset->techniques[own->technique]), get_written(techset->techniques[own->technique])};
	}

	void clear()
	{
		std::lock_guard _(mutex);
		volume_decals.clear();
	}

	bool writes_no_color(const Material* material)
	{
		const auto own = material ? find_gbuffer(material->techniqueSet) : std::nullopt;
		return own && (get_targets(own->shader) & 3) == 2;
	}

	std::optional<surface> find_scatter_decal(const Material* material)
	{
		const auto own = material ? find_gbuffer(material->techniqueSet) : std::nullopt;
		if (!own || get_targets(own->shader) != 4)
		{
			return {};
		}

		return surface{own->shader, own->shader, own->technique, 4, true, false, {15, 15, 15}};
	}

	std::optional<forward_surface> find_forward(const Material* material)
	{
		const auto* techset = material ? material->techniqueSet : nullptr;
		for (auto i = 0u; techset && i < std::size(techset->techniques); i++)
		{
			const auto* technique = techset->techniques[i];
			if (!is_lit(technique))
			{
				continue;
			}

			const auto* shader = technique->drawMethods[1].pixelShader;
			if (!shader || !shader->prog.loadDef.program || !shader->prog.loadDef.programSize)
			{
				return {};
			}

			const auto& blend = technique->stateMap->blend[0];
			return forward_surface{shader, i, blend.rgbOp && blend.rgbDst != D3D11_BLEND_ZERO, blend.rgbOp && blend.rgbDst == D3D11_BLEND_ONE,
				(techset->renderFlags & TECHSET_FLAG_DECAL) != 0};
		}

		return {};
	}
}
