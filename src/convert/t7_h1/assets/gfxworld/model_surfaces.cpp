#include <std_include.hpp>
#include "model_surfaces.hpp"

#include "surfaces.hpp"
#include "../material.hpp"

#include <t7_iw7/assets/xmodel.hpp>
#include <t7_iw7/assets/xmodel_mesh.hpp>

namespace zonetool::t7::converter::h1::gfxworld
{
	namespace
	{
		namespace stage = zonetool::t7::converter::iw7;

		constexpr auto max_grid_lit_radius = 256.0f;
		constexpr auto max_lod_surfaces = 16; // buildzone turns more into script models
		constexpr auto static_model_casts_no_shadow = 1;

		using lod_mesh = std::pair<XModelMesh*, std::vector<const Material*>>;

		bool needs_surfaces(const GfxStaticModelDrawInst& inst, const std::vector<lod_mesh>& lods)
		{
			const auto is_large = inst.model->radius * inst.placement.scale > max_grid_lit_radius;
			return is_large || std::ranges::any_of(lods, [](const lod_mesh& lod) { return lod.first->numSurfs > max_lod_surfaces; });
		}

		std::vector<target::GfxWorldVertex> convert_vertices(const std::vector<zonetool::iw7::GfxWorldVertex>& source)
		{
			static_assert(sizeof(target::GfxWorldVertex) == sizeof(zonetool::iw7::GfxWorldVertex));
			std::vector<target::GfxWorldVertex> result(source.size());
			std::ranges::transform(source, result.begin(), [](const zonetool::iw7::GfxWorldVertex& vertex)
			{
				return std::bit_cast<target::GfxWorldVertex>(vertex);
			});

			return result;
		}

		std::string get_world_material_name(const Material* material)
		{
			const std::string_view name = material->name;
			return std::format("mopw/{}", name.substr(name.find('/') + 1));
		}
	}

	bool add_model_surfaces(world_build& build, const GfxStaticModelDrawInst& inst)
	{
		if (inst.numPosedBones || inst.targetname || inst.sanim)
		{
			return false;
		}

		const auto lods = stage::xmodel::lod_meshes(inst.model);
		if (lods.empty() || !needs_surfaces(inst, lods))
		{
			return false;
		}

		std::vector<world_surface> surfaces;
		const auto& [mesh, materials] = lods.front();
		for (auto i = 0u; i < materials.size(); i++)
		{
			if (!materials[i])
			{
				return false;
			}

			world_surface surface{};
			std::vector<zonetool::iw7::GfxWorldVertex> vertices;
			if (!stage::xmodel_mesh::append_placed_world(mesh, i, 0, mesh->surfs[i].triCount, inst.placement.origin, inst.placement.axis, inst.placement.scale,
				vertices, surface.indices, std::numeric_limits<unsigned short>::max()))
			{
				return false;
			}

			surface.material = material::use(materials[i], get_world_material_name(materials[i]), false);
			surface.source_material = materials[i];
			surface.casts_sun_shadow = !(inst.flags & static_model_casts_no_shadow) && casts_shadow(materials[i]);
			surface.vertices = convert_vertices(vertices);
			if (!surface.indices.empty())
			{
				surfaces.emplace_back(std::move(surface));
			}
		}

		std::ranges::move(surfaces, std::back_inserter(build.surfaces));
		return true;
	}
}
