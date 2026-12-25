#pragma once

#include "material_texture.hpp"

namespace zonetool::t7
{
	namespace converter::iw7::water_layers
	{
		enum class layer : std::uint32_t
		{
			none,
			hidden,
			water,
			foam,
		};

		struct surface
		{
			const Material* material = nullptr;
			bool model = false;
			std::vector<zonetool::iw7::GfxWorldVertex> verts;
			std::vector<unsigned short> indices;
		};

		struct foam_look
		{
			std::shared_ptr<const material_texture::texture> texture;
			float scale = 0.0f;
			std::array<std::array<float, 2>, 4> repeats{};
			std::array<std::uint32_t, 2> size{};
			std::array<float, 2> origin{};
			std::array<float, 2> period{};
			std::array<float, 2> scroll{};
			float base_power = 0.0f;
			float reveal_power = 1.0f;
			float reveal_floor = 0.0f;
			float softness = 1.0f;

			float base(float amount) const;
			float threshold(float amount) const;
			float amount(float u, float v, float texel_u, float texel_v) const;
		};

		struct foam_target
		{
			float power;
			float cover;
		};

		struct layer_material
		{
			layer kind = layer::none;
			const Material* source = nullptr;
			std::string name;
			Material material{};
			foam_look foam;
		};

		bool layered(const Material* material);
		layer layer_of(const Material* material);
		const layer_material& material_of(const Material* material);

		std::vector<surface> build(const GfxWorld* asset, std::vector<surface> sources);
	}
}
