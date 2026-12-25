#pragma once

#include <t7/zone/loader.hpp>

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
			std::uint8_t sort{};
			float origin[3]{};
			float normal[3]{};
			float tangent[3]{};
			float binormal_sign = 1.0f;
			std::vector<vertex> verts;
			std::vector<unsigned short> indices;
		};

		struct point
		{
			std::array<double, 3> world;
			std::array<double, 4> local; // the last one is the cosine to the normal of the decal
		};
		using polygon = std::vector<point>;

		struct box
		{
			projected out;
			const GfxVolumeDecal* source = nullptr;
			float mins[3]{};
			float maxs[3]{};
			std::array<std::vector<double>, 3> cuts;
			std::shared_ptr<const material_texture::decoded> reveal;
		};

		struct techset_lender
		{
			std::shared_ptr<database> assets;
			std::unique_ptr<loaded_zone> zone;
		};

		void load_mesh_techsets(const GfxWorld* asset);
		std::vector<const Material*> prepare(const GfxWorld* asset);
		std::vector<projected> build(const GfxWorld* asset);
	}
}
