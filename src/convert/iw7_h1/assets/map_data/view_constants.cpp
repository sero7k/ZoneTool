#include <std_include.hpp>

#include "../../include.hpp"
#include "../gfximage.hpp"
#include "../material.hpp"
#include "../vision.hpp"
#include "texture.hpp"
#include "vector3.hpp"
#include "view_constants.hpp"

namespace zonetool::iw7::converter::h1::map_data
{
	namespace
	{
		void add_sky_constant(const vision::vision_set& settings) // sub_140E3AF40, ranges at 0x141741AE0
		{
			const auto is_valid = std::ranges::all_of(settings.sky_tint, [](const float value) { return value >= 0.0f && value <= 1.0f; });
			const auto tint = is_valid ? settings.sky_tint : vision::vec3{1.0f, 1.0f, 1.0f};
			const auto intensity = settings.sky_intensity >= 0.0f && settings.sky_intensity <= 10.0f ? settings.sky_intensity : 1.0f;
			add_constant("skyIntensity", {intensity * tint[0], intensity * tint[1], intensity * tint[2], 1.0f});
		}

		void add_sky_rotation() // sub_140CE6240
		{
			const auto angles = material::get_sky_rotation_angles();
			vec3_t forward{};
			vec3_t right{};
			vec3_t up{};
			AngleVectors(angles.data(), forward, right, up);
			add_constant("skyRotation0", {forward[0], forward[1], forward[2], 0.0f});
			add_constant("skyRotation1", {-right[0], -right[1], -right[2], 0.0f});
			add_constant("skyRotation2", {up[0], up[1], up[2], 0.0f});
		}

		void add_rim_constant(const vision::rim_light_set& rim) // sub_140E3AF40
		{
			const auto range = rim.distance - rim.start_distance;
			add_constant("rimLight", {rim.scale, rim.start_distance, range > 0.0f ? 1.0f / range : 1.0f, rim.fill});
		}

		vector3 get_direction(const float pitch, const float yaw)
		{
			const auto pitch_angle = DirectX::XMConvertToRadians(pitch);
			const auto yaw_angle = DirectX::XMConvertToRadians(yaw);
			return {std::cos(pitch_angle) * std::cos(yaw_angle), std::cos(pitch_angle) * std::sin(yaw_angle), -std::sin(pitch_angle)};
		}

		void add_dust_constants(const vision::dust_set& dust) // sub_140E38FE0
		{
			const auto direction = get_direction(dust.pitch, dust.heading);
			vector3 tangent;
			vector3 binormal;
			if (direction.x != 0.0f)
			{
				binormal = normalize({0.0f, direction.z, -direction.y});
				tangent = normalize(cross(binormal, direction));
			}
			else
			{
				tangent = normalize({direction.z, 0.0f, -direction.x});
				binormal = normalize(cross(direction, tangent));
			}

			add_constant("dustDirection", {direction.x, direction.y, direction.z, dust.power});
			add_constant("dustTangent", {tangent.x, tangent.y, tangent.z, 0.0f});
			add_constant("dustBinormal", {binormal.x, binormal.y, binormal.z, 0.0f});
			add_constant("dustTiling", {dust.tiling, dust.intensity, dust.smooth_min, dust.smooth_max});
		}

		const GfxImage* find_image(const Material* material, const std::uint32_t name_hash)
		{
			for (auto i = 0; material && i < material->textureCount; i++)
			{
				if (material->textureTable[i].nameHash == name_hash)
				{
					return material->textureTable[i].image;
				}
			}

			return nullptr;
		}

		void add_dust_image(const char* name, const GfxImage* image)
		{
			const auto* source = image ? image : static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, "$white"));
			if (const auto dumped = source ? gfximage::dump_native(source) : std::nullopt)
			{
				register_texture(name, *dumped, SAMPLER_LINEAR_MIPS_WRAP);
			}
		}
	}

	void add_view_constants()
	{
		const auto settings = vision::map_vision();
		add_sky_constant(settings);
		add_sky_rotation();
		add_rim_constant(settings.rim_light);
		add_dust_constants(settings.dust);
		add_constant("exposureCompensation", {settings.gray_reference, settings.exposure_bounds, 0.0f, 0.0f});
	}

	void add_dust_images(const GfxWorld* world)
	{
		add_dust_image("dustColorMap", find_image(world->dustMaterial, 0xA0AB1041));
		add_dust_image("dustNormalMap", find_image(world->dustMaterial, 0x59D30D0F));
	}
}
