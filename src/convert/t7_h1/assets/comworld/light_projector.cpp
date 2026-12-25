#include <std_include.hpp>
#include "light_projector.hpp"

#include <h1/assets/gfxlightdef.hpp>
#include <iw7_h1/assets/gfximage.hpp>
#include <t7_iw7/assets/light_cookies.hpp>

#include <list>

namespace zonetool::t7::converter::h1::comworld::light_projector
{
	namespace
	{
		namespace light_cookies = zonetool::t7::converter::iw7::light_cookies;
		namespace stage = zonetool::iw7::converter::h1;

		std::unordered_map<int, std::optional<light_cookies::slice>> cookies;
		std::unordered_map<int, std::string> light_defs;
		std::string shape_def;
		std::list<std::string> cone_defs;

		void dump_image(const std::string& name, const light_cookies::slice& picture, const std::size_t levels, const DXGI_FORMAT format)
		{
			DirectX::ScratchImage image;
			if (FAILED(image.Initialize2D(DXGI_FORMAT_R32G32B32A32_FLOAT, picture.width, picture.height, 1, 1)) || image.GetPixelsSize() != picture.rgba.size() * sizeof(float))
			{
				ZONETOOL_WARNING("Cannot make light image \"%s\"", name.data());
				return;
			}

			std::memcpy(image.GetPixels(), picture.rgba.data(), image.GetPixelsSize());
			if (levels != 1)
			{
				DirectX::ScratchImage mips;
				if (FAILED(DirectX::GenerateMipMaps(*image.GetImage(0, 0, 0), DirectX::TEX_FILTER_FORCE_NON_WIC, levels, mips)))
				{
					ZONETOOL_WARNING("Cannot make the mip levels of light image \"%s\"", name.data());
					return;
				}
				image = std::move(mips);
			}

			stage::gfximage::dump_chain(name, image, format, target::TS_2D, target::IMG_CATEGORY_AUTO_GENERATED); // streams need a material (0x1402CB5E0)
		}

		void dump_light_def(const std::string& name, const light_cookies::slice& picture, const std::size_t levels, const DXGI_FORMAT format = DXGI_FORMAT_BC6H_UF16)
		{
			dump_image(name, picture, levels, format);

			target::GfxImage white{};
			white.name = "$white";
			target::GfxImage image{};
			image.name = name.data();
			target::GfxLightDef def{};
			def.name = name.data();
			def.attenuation.image = &white; // physically based lights do not read it
			def.attenuation.samplerState = target::SAMPLER_FILTER_LINEAR | target::SAMPLER_CLAMP_U | target::SAMPLER_CLAMP_V;
			def.cucoloris.image = &image;
			def.cucoloris.samplerState = target::SAMPLER_FILTER_LINEAR | target::SAMPLER_MIPMAP_LINEAR;
			target::gfx_light_def::dump(&def);
			add_csv_row("image", white.name, true);
		}

		const std::string& get_light_def(const int index, const light_cookies::slice& cookie)
		{
			const auto [entry, inserted] = light_defs.try_emplace(index);
			if (inserted)
			{
				entry->second = std::format("light_cuc_{}_{}", filesystem::get_fastfile(), index);
				dump_light_def(entry->second, cookie, 0);
			}

			return entry->second;
		}

		const std::string& get_cone_def(const light_cookies::slice& cookie, const light_shape::shape_image& cone)
		{
			auto picture = cookie;
			for (auto row = 0u; row < picture.height; row++)
			{
				for (auto column = 0u; column < picture.width; column++)
				{
					const auto x = (column + 0.5) / picture.width * 2.0 - 1.0, y = 1.0 - (row + 0.5) / picture.height * 2.0;
					picture.rgba[(static_cast<std::size_t>(row) * picture.width + column) * 4 + 3] = static_cast<float>(light_shape::get_level(cone, x, y)); // the shaders read it apart (read_light_cones)
				}
			}

			const auto& name = cone_defs.emplace_back(std::format("light_cone_{}_{}", filesystem::get_fastfile(), cone_defs.size()));
			dump_light_def(name, picture, 0, DXGI_FORMAT_BC7_UNORM);
			return name;
		}
	}

	const light_cookies::slice* get_cookie(const GfxWorld* world, const ComPrimaryLight& source)
	{
		if (!world || source.cookieIndex <= 0)
		{
			return nullptr;
		}

		const auto [entry, inserted] = cookies.try_emplace(source.cookieIndex);
		if (inserted)
		{
			entry->second = light_cookies::decode(world->draw.cookieArray, source.cookieIndex - 1);
		}

		return entry->second ? &*entry->second : nullptr;
	}

	bool can_project(const GfxWorld* world, const ComPrimaryLight& source) // H1 finds the image coordinates with the shadow map matrix
	{
		return source.config.type == LIGHT_TYPE_SPOT && source.config.shadowQuality != SHADOW_QUALITY_NONE
			&& source.config.shadowQuality != SHADOW_QUALITY_INVALID && get_cookie(world, source);
	}

	bool is_still(const GfxWorld* world, const ComPrimaryLight& source)
	{
		constexpr auto largest_tint = 0.05f;
		const auto& config = source.config;
		const auto& texels = get_cookie(world, source)->rgba;
		for (std::size_t i = 0; i + 3 < texels.size(); i += 4)
		{
			const auto [low, high] = std::minmax({texels[i], texels[i + 1], texels[i + 2]});
			if (high - low > largest_tint)
			{
				return false;
			}
		}

		return config.cookieRotation == 0.0f && config.cookieScroll[0] == 0.0f && config.cookieScroll[1] == 0.0f;
	}

	float get_level(const GfxWorld* world, const ComPrimaryLight& source, const std::array<double, 3>& position)
	{
		const auto& config = source.config;
		const auto& m = config.nonSunShadowTransform;
		std::array<double, 4> projected{};
		for (auto i = 0; i < 4; i++)
		{
			projected[i] = position[0] * m[0][i] + position[1] * m[1][i] + position[2] * m[2][i] + m[3][i];
		}

		if (projected[3] < 1.0)
		{
			return 0.0f;
		}

		return static_cast<float>(iw7::light_fit::cookie_level(config, *get_cookie(world, source), projected[0] / projected[3], projected[1] / projected[3]));
	}

	void project(const GfxWorld* world, const ComPrimaryLight& source, light_shape::converted_light& converted)
	{
		const auto& config = source.config;
		auto& light = converted.light;
		const auto& cookie = *get_cookie(world, source);
		light.defName = (converted.image ? get_cone_def(cookie, *converted.image) : get_light_def(source.cookieIndex, cookie)).data();

		const auto tangent = std::sqrt(1.0f - light.cosHalfFovOuter * light.cosHalfFovOuter) / light.cosHalfFovOuter;
		light.cucRotationOffsetRad = config.cookieAngle; // 0x141C4BB20 and sub_1405C4B60 have the same formula
		light.cucRotationSpeedRad = config.cookieRotation;
		for (auto i = 0; i < 2; i++)
		{
			light.cucScaleVector[i] = config.cookieScale[i] * tangent / static_cast<float>(converted.cone.slope[i]);
			light.cucScrollVector[i] = config.cookieScroll[i];
			light.cucTransVector[i] = config.cookieOffset[i];
		}
	}

	void project_shapes(const std::span<const shaped_light> lights) // on one picture, H1 holds 32 light defs (0x10B3C80)
	{
		if (lights.empty())
		{
			return;
		}

		constexpr auto size = light_shape::shape_image_size;
		const auto columns = static_cast<std::uint32_t>(std::ceil(std::sqrt(static_cast<double>(lights.size()))));
		light_cookies::slice picture{columns * size, columns * size, std::vector<float>(static_cast<std::size_t>(columns) * columns * size * size * 4)};
		shape_def = std::format("light_shapes_{}", filesystem::get_fastfile());
		for (auto i = 0u; i < lights.size(); i++)
		{
			const std::array place{i % columns, i / columns};
			for (auto texel = 0u; texel < size * size; texel++)
			{
				const auto row = place[1] * size + texel / size;
				const auto column = place[0] * size + texel % size;
				std::fill_n(picture.rgba.begin() + (static_cast<std::size_t>(row) * picture.width + column) * 4, 3, lights[i].image->levels[texel]);
			}

			auto& light = *lights[i].light;
			light.defName = shape_def.data();
			for (auto axis = 0; axis < 2; axis++)
			{
				light.cucScaleVector[axis] = (size - 1.0f) / picture.width;
				light.cucTransVector[axis] = (place[axis] + 0.5f) / columns - 0.5f;
			}
		}

		dump_light_def(shape_def, picture, 1);
	}

	void keep_strongest_cones(const std::vector<const ComPrimaryLight*>& sources, std::vector<light_shape::converted_light>& lights, std::vector<light_shape::converted_light>& cones)
	{
		constexpr auto max_defs = 26u; // of 32 (0x10B3C80), 2 are in the common zones
		std::set<int> used;
		std::vector<std::size_t> order;
		auto has_shapes = 0u;
		for (std::size_t i = 0; i < lights.size(); i++)
		{
			has_shapes |= !sources[i] && lights[i].image ? 1u : 0u;
			if (sources[i])
			{
				used.insert(sources[i]->cookieIndex);
			}
			if (sources[i] && cones[i].image && cones[i].error < lights[i].error)
			{
				order.push_back(i);
			}
		}

		std::ranges::sort(order, std::greater{}, [&](const std::size_t i) { return lights[i].error - cones[i].error; });
		order.resize(std::min<std::size_t>(order.size(), max_defs - std::min<std::size_t>(max_defs, used.size() + has_shapes)));
		for (const auto i : order)
		{
			lights[i] = std::move(cones[i]);
		}
	}

	void clear()
	{
		cone_defs.clear();
		shape_def.clear();
		cookies.clear();
		light_defs.clear();
	}
}
