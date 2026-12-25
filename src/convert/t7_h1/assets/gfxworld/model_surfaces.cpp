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

		using lod_mesh = std::pair<XModelMesh*, std::vector<const Material*>>;

		bool is_foliage(const std::vector<lod_mesh>& lods) // grid lit like stock trees
		{
			const auto& [mesh, materials] = lods.front();
			auto triangles = 0u;
			auto alpha_tested = 0u;
			for (auto i = 0u; i < materials.size(); i++)
			{
				triangles += mesh->surfs[i].triCount;
				alpha_tested += materials[i] && material::is_alpha_tested(materials[i]) ? mesh->surfs[i].triCount : 0u;
			}

			return lods.size() > 1 && alpha_tested * 2 > triangles;
		}

		bool needs_surfaces(const GfxStaticModelDrawInst& inst, const std::vector<lod_mesh>& lods)
		{
			const auto is_large = inst.model->radius * inst.placement.scale > max_grid_lit_radius;
			return (is_large && !is_foliage(lods)) || std::ranges::any_of(lods, [](const lod_mesh& lod) { return lod.first->numSurfs > max_lod_surfaces; });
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

		using skin_matrix = std::array<float, 12>;

		std::vector<skin_matrix> get_pose(const GfxStaticModelDrawInst& inst, XModelMesh* mesh)
		{
			std::vector<skin_matrix> pose;
			for (const auto& bone : std::span(inst.posedBones, inst.posedBones ? inst.numPosedBones : 0))
			{
				std::memcpy(pose.emplace_back().data(), bone.m, sizeof(skin_matrix));
			}

			auto is_complete = true;
			stage::xmodel_mesh::for_each_vertex(mesh, [&](const float*, const stage::xmodel_mesh::vertex_bones& vertex)
			{
				is_complete &= std::ranges::all_of(std::span(vertex.bone).first(vertex.count), [&](const std::uint16_t bone)
				{
					return bone < pose.size();
				});
			});

			return is_complete ? pose : std::vector<skin_matrix>{};
		}

		target::GfxWorldVertex convert_posed_vertex(const zonetool::iw7::GfxPackedVertex& source)
		{
			target::GfxWorldVertex vertex{};
			std::ranges::copy(source.xyz, vertex.xyz);
			vertex.binormalSign = source.tangent.packed >> 30 ? -1.0f : 1.0f;
			std::memcpy(vertex.color.array, source.color.array, sizeof(vertex.color.array));
			vertex.texCoord[0] = half_float::half_to_float(static_cast<std::uint16_t>(source.texCoord.packed & 0xFFFF));
			vertex.texCoord[1] = half_float::half_to_float(static_cast<std::uint16_t>(source.texCoord.packed >> 16));
			vertex.normal.packed = source.normal.packed;
			vertex.tangent.packed = source.tangent.packed;
			return vertex;
		}

		bool add_geometry(const GfxStaticModelDrawInst& inst, XModelMesh* mesh, const unsigned int index, const std::vector<skin_matrix>& pose,
			world_surface& surface)
		{
			const auto& placement = inst.placement;
			if (pose.empty())
			{
				std::vector<zonetool::iw7::GfxWorldVertex> vertices;
				const auto added = stage::xmodel_mesh::append_placed_world(mesh, index, 0, mesh->surfs[index].triCount, placement.origin, placement.axis,
					placement.scale, vertices, surface.indices, std::numeric_limits<unsigned short>::max());
				surface.vertices = convert_vertices(vertices);
				return added;
			}

			constexpr float center[3]{};
			std::vector<zonetool::iw7::GfxPackedVertex> vertices;
			std::vector<zonetool::iw7::Face> faces;
			if (!stage::xmodel_mesh::append_posed(mesh, index, {}, pose, placement.origin, placement.axis, placement.scale, center, vertices, faces))
			{
				return false;
			}

			std::ranges::transform(vertices, std::back_inserter(surface.vertices), convert_posed_vertex);
			for (const auto& face : faces)
			{
				surface.indices.insert(surface.indices.end(), {face.v1, face.v2, face.v3});
			}

			return true;
		}

		std::string get_world_material_name(const Material* material)
		{
			const std::string_view name = material->name;
			return std::format("mopw/{}", name.substr(name.find('/') + 1));
		}
	}

	bool draws_as_surfaces(const GfxStaticModelDrawInst& inst)
	{
		if (inst.targetname || inst.sanim)
		{
			return false;
		}

		const auto lods = stage::xmodel::lod_meshes(inst.model);
		return !lods.empty() && (inst.numPosedBones || needs_surfaces(inst, lods));
	}

	bool add_model_surfaces(world_build& build, const unsigned int instance)
	{
		const auto& inst = build.source.gfx_world->dpvs.smodelDrawInsts[instance];
		if (!draws_as_surfaces(inst))
		{
			return false;
		}

		const auto lods = stage::xmodel::lod_meshes(inst.model);
		const auto pose = inst.numPosedBones ? get_pose(inst, lods.front().first) : std::vector<skin_matrix>{};
		if (inst.numPosedBones && pose.empty())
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
			if (!add_geometry(inst, mesh, i, pose, surface))
			{
				return false;
			}

			surface.material = material::use(materials[i], get_world_material_name(materials[i]), false);
			surface.source_material = materials[i];
			surface.decal_layer = materials[i]->info.layerSortDecal;
			surface.source_model = instance;
			surface.casts_sun_shadow = !(inst.flags & STATIC_MODEL_CASTS_NO_SHADOW) && casts_shadow(materials[i]);
			if (!surface.indices.empty())
			{
				surfaces.emplace_back(std::move(surface));
			}
		}

		std::ranges::move(surfaces, std::back_inserter(build.surfaces));
		return true;
	}
}
