#include <std_include.hpp>
#include "light_projector.hpp"

#include <h1/assets/gfxlightdef.hpp>
#include <iw7_h1/assets/gfximage.hpp>
#include <t7_iw7/assets/light_cookies.hpp>

namespace zonetool::t7::converter::h1::comworld::light_projector
{
	namespace
	{
		namespace light_cookies = zonetool::t7::converter::iw7::light_cookies;
		namespace stage = zonetool::iw7::converter::h1;

		std::unordered_map<int, std::optional<light_cookies::slice>> cookies;
		std::unordered_map<int, std::string> light_defs;

		const std::string& get_light_def(const int index, const light_cookies::slice& cookie)
		{
			const auto [entry, inserted] = light_defs.try_emplace(index);
			if (inserted)
			{
				entry->second = std::format("light_cuc_{}_{}", filesystem::get_fastfile(), index);
				stage::gfximage::dump_rgba(entry->second, cookie.width, cookie.height, cookie.rgba, DXGI_FORMAT_BC6H_UF16, target::TS_2D, false);

				target::GfxImage white{};
				white.name = "$white";
				target::GfxImage image{};
				image.name = entry->second.data();
				target::GfxLightDef def{};
				def.name = entry->second.data();
				def.attenuation.image = &white; // physically based lights do not read it
				def.attenuation.samplerState = target::SAMPLER_FILTER_LINEAR | target::SAMPLER_CLAMP_U | target::SAMPLER_CLAMP_V;
				def.cucoloris.image = &image;
				def.cucoloris.samplerState = target::SAMPLER_FILTER_LINEAR | target::SAMPLER_MIPMAP_LINEAR;
				target::gfx_light_def::dump(&def);
				add_csv_row("image", white.name, true);
			}

			return entry->second;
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
		light.defName = get_light_def(source.cookieIndex, *get_cookie(world, source)).data();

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

	void clear()
	{
		cookies.clear();
		light_defs.clear();
	}
}
