#include <std_include.hpp>
#include "../include.hpp"
#include "model_collision.hpp"
#include <t9/assets/xcollision.hpp>

namespace zonetool::t9::converter::t7::model_collision
{
	namespace
	{
		namespace target = zonetool::t7;
		using namespace DirectX;

		constexpr auto min_triangle_area = 0.001f;

		XMVECTOR load(const std::array<float, 3>& point)
		{
			return XMVectorSet(point[0], point[1], point[2], 0.0f);
		}

		template <typename T>
		void read_strip(const XCollisionMesh& mesh, const T (*vertices)[3], const std::uint32_t strip, std::vector<triangle>& triangles)
		{
			const auto count = (strip >> 26 & 0xF) + 3;
			const auto* values = reinterpret_cast<const T*>(vertices + (strip & 0x3FFF));
			std::vector<std::array<float, 3>> points(count);
			for (auto i = 0u; i < count; i++)
			{
				for (auto axis = 0u; axis < 3; axis++)
				{
					points[i][axis] = mesh.mins[axis] + static_cast<float>(values[axis * count + i]) * 0.125f;
				}
			}

			for (auto i = 0u; i + 2 < count; i++)
			{
				triangles.push_back(i % 2 ? triangle{points[i + 1], points[i], points[i + 2]} : triangle{points[i], points[i + 1], points[i + 2]});
			}
		}

		void store(target::vec4_t& output, const XMVECTOR axis, const XMVECTOR origin)
		{
			XMStoreFloat3(reinterpret_cast<XMFLOAT3*>(&output[0]), axis);
			output[3] = XMVectorGetX(XMVector3Dot(axis, origin));
		}

		bool make_triangle(const triangle& source, target::XModelCollTri& output) // s and t are 0..1 along the two edges
		{
			const auto origin = load(source[0]);
			const auto edge_s = load(source[1]) - origin;
			const auto edge_t = load(source[2]) - origin;
			const auto cross = XMVector3Cross(edge_t, edge_s); // T9 winds clockwise
			const auto length_squared = XMVectorGetX(XMVector3LengthSq(cross));
			if (length_squared < min_triangle_area * min_triangle_area)
			{
				return false;
			}

			store(output.plane, XMVector3Normalize(cross), origin);
			store(output.svec, XMVector3Cross(cross, edge_t) / length_squared, origin);
			store(output.tvec, XMVector3Cross(edge_s, cross) / length_squared, origin);
			return true;
		}
	}

	std::optional<zonetool::t9::model_collision> read(const XModel* model)
	{
		const auto* loaded = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(model->name)));
		const auto* asset = loaded ? loaded->collision : model->collision;
		if (!asset)
		{
			return {};
		}

		const auto* collision = static_cast<const XCollision*>(db_find_asset(ASSET_TYPE_XCOLLISION, xhash_name(asset->name)));
		return read_model_collision(collision ? collision : asset);
	}

	std::vector<triangle_mesh> read_meshes(const XModel* model)
	{
		const auto collision = read(model);
		std::vector<triangle_mesh> meshes;
		for (const auto& source : collision ? collision->meshes : std::vector<XCollisionMesh>{})
		{
			auto& mesh = meshes.emplace_back(source.contents, source.surfaceFlags);
			for (auto i = 0u; i < source.stripCount; i++)
			{
				const auto strip = source.strips[i];
				if (strip >> 31)
				{
					read_strip(source, source.vertices8, strip, mesh.triangles);
				}
				else
				{
					read_strip(source, source.vertices16, strip, mesh.triangles);
				}
			}
		}

		std::erase_if(meshes, [](const triangle_mesh& mesh) { return !mesh.contents || mesh.triangles.empty(); });
		return meshes;
	}

	void add_surfaces(const XModel* asset, target::XModel& converted, utils::memory::allocator& allocator)
	{
		const auto meshes = read_meshes(asset);
		if (meshes.empty() || !converted.numLods)
		{
			return;
		}

		converted.collSurfs = allocator.allocate_array<target::XModelCollSurf>(meshes.size());
		converted.numCollSurfs = static_cast<int>(meshes.size());
		converted.collLod = converted.meshes[converted.numLods - 1];
		auto contents = 0u;
		for (auto i = 0u; i < meshes.size(); i++)
		{
			const auto& mesh = meshes[i];
			auto& surface = converted.collSurfs[i];
			surface.contents = static_cast<target::contents_t>(mesh.contents);
			surface.surfFlags = static_cast<int>(mesh.surface_flags);
			contents |= mesh.contents;
			std::fill_n(surface.mins, 3, FLT_MAX);
			std::fill_n(surface.maxs, 3, -FLT_MAX);
			surface.collTris = allocator.allocate_array<target::XModelCollTri>(mesh.triangles.size());
			for (const auto& triangle : mesh.triangles)
			{
				if (!make_triangle(triangle, surface.collTris[surface.numCollTris]))
				{
					continue;
				}

				surface.numCollTris++;
				for (const auto& point : triangle)
				{
					for (auto axis = 0; axis < 3; axis++)
					{
						surface.mins[axis] = std::min(surface.mins[axis], point[axis]);
						surface.maxs[axis] = std::max(surface.maxs[axis], point[axis]);
					}
				}
			}
		}

		converted.contents = static_cast<target::contents_t>(contents);
	}
}
