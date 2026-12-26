#include <std_include.hpp>
#include "outdoor_image.hpp"

#include <iw7_h1/assets/gfximage.hpp>
#include <t7_iw7/parallel.hpp>

namespace zonetool::t7::converter::h1::world_light::outdoor_image
{
	namespace
	{
		box get_play_area(const gfxworld::world_build& build, const light_scene& scene)
		{
			box result;
			for (const auto& bounds : scene.get_detailed_boxes())
			{
				result.add(bounds);
			}

			const auto* world = build.source.gfx_world;
			return result.is_empty() ? box{to_vector(world->mins), to_vector(world->maxs)} : result;
		}

		std::vector<float> draw_roofs(const light_scene& scene, const box& area, const float sky, const std::uint32_t image_size)
		{
			constexpr auto channel_count = 4u;
			std::vector<float> texels(static_cast<std::size_t>(image_size) * image_size * channel_count);
			const auto size = area.maxs - area.mins;
			iw7::parallel_for(image_size, [&](const std::uint32_t row, std::uint32_t)
			{
				for (auto column = 0u; column < image_size; column++)
				{
					const vector3 ground{area.mins.x + size.x * (column + 0.5f) / image_size, area.mins.y + size.y * (row + 0.5f) / image_size, area.mins.z};
					const auto roof = scene.find_roof(ground, std::max(sky, area.maxs.z)).value_or(area.mins.z);
					const auto level = std::clamp((roof - area.mins.z) / size.z, 0.0f, 1.0f);
					std::fill_n(texels.begin() + (static_cast<std::size_t>(row) * image_size + column) * channel_count, channel_count, level);
				}
			});

			return texels;
		}
	}

	void build(gfxworld::world_build& build, const light_scene& scene) // effects are drawn above it only
	{
		constexpr auto image_size = 512u;
		constexpr auto* image_name = "$outdoor";
		const auto area = get_play_area(build, scene);
		const auto texels = draw_roofs(scene, area, build.source.gfx_world->maxs[2], image_size);

		DirectX::ScratchImage image;
		if (FAILED(image.Initialize2D(DXGI_FORMAT_R32G32B32A32_FLOAT, image_size, image_size, 1, 1)) || image.GetPixelsSize() != texels.size() * sizeof(float))
		{
			throw std::runtime_error("cannot make the outdoor image");
		}

		std::memcpy(image.GetPixels(), texels.data(), image.GetPixelsSize());
		if (!zonetool::iw7::converter::h1::gfximage::dump_chain(image_name, image, DXGI_FORMAT_R8_UNORM, target::TS_FUNCTION, target::IMG_CATEGORY_AUTO_GENERATED))
		{
			throw std::runtime_error("cannot write the outdoor image");
		}

		auto* world = build.world;
		world->outdoorImage = build.allocator.allocate<target::GfxImage>();
		world->outdoorImage->name = image_name;
		const std::array mins{area.mins.x, area.mins.y, area.mins.z};
		const std::array maxs{area.maxs.x, area.maxs.y, area.maxs.z};
		for (auto axis = 0; axis < 3; axis++)
		{
			world->outdoorLookupMatrix[axis][axis] = 1.0f / (maxs[axis] - mins[axis]);
			world->outdoorLookupMatrix[3][axis] = -mins[axis] / (maxs[axis] - mins[axis]);
		}

		world->outdoorLookupMatrix[3][3] = 1.0f;
		ZONETOOL_INFO("GfxWorld outdoor image: (%.0f %.0f %.0f) to (%.0f %.0f %.0f)", mins[0], mins[1], mins[2], maxs[0], maxs[1], maxs[2]);
	}
}
