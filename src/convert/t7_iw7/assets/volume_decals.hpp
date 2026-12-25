#pragma once

namespace zonetool::t7
{
	namespace converter::iw7::volume_decals
	{
		struct vertex
		{
			float xyz[3];
			float uv[2];
			std::uint8_t alpha;
		};

		struct projected
		{
			const Material* material = nullptr;
			const GfxVolumeDecal* source = nullptr;
			float origin[3]{};
			float normal[3]{};
			float tangent[3]{};
			float binormal_sign = 1.0f;
			std::uint8_t layer = 0;
			std::vector<vertex> verts;
			std::vector<unsigned short> indices;
		};

		struct point
		{
			std::array<double, 3> world;
			std::array<double, 3> local;
		};
		using polygon = std::vector<point>;

		struct box
		{
			projected out;
			float mins[3]{};
			float maxs[3]{};
			std::array<std::vector<double>, 3> cuts;
			std::shared_ptr<const material_texture::decoded> reveal;
		};

		std::vector<const Material*> prepare(const GfxWorld* asset);
		std::vector<projected> build(const GfxWorld* asset);
	}
}
