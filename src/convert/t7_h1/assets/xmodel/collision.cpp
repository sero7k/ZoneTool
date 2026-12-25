#include <std_include.hpp>
#include "collision.hpp"
#include "../clipmap/surface_flags.hpp"
#include "../mapents/destructibles.hpp"

#include <h1/assets/physcollmap.hpp>
#include <h1/assets/physpreset.hpp>

#include <numbers>

namespace zonetool::t7::converter::h1::xmodel::collision
{
	namespace
	{
		namespace polytope = target::polytope;

		constexpr auto mass_scale = 1000.0f; // bucket_metal and cardboardbox_empty of both games

		std::unordered_set<std::string> dumped_presets;

		target::Bounds get_bounds(const std::span<const zonetool::iw7::GfxPackedVertex> vertices)
		{
			target::Bounds bounds{};
			for (auto axis = 0; axis < 3 && !vertices.empty(); axis++)
			{
				const auto [low, high] = std::ranges::minmax(vertices | std::views::transform([&](const zonetool::iw7::GfxPackedVertex& vertex)
				{
					return vertex.xyz[axis];
				}));
				bounds.midPoint[axis] = (low + high) * 0.5f;
				bounds.halfSize[axis] = (high - low) * 0.5f + 0.001f;
			}

			return bounds;
		}

		bool touches(const target::Bounds& bounds, const XModelCollSurf& surface)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				if (bounds.midPoint[axis] + bounds.halfSize[axis] < surface.mins[axis] || bounds.midPoint[axis] - bounds.halfSize[axis] > surface.maxs[axis])
				{
					return false;
				}
			}

			return true;
		}

		const XModelCollSurf* find_surface(const XModel* asset, const target::Bounds& bounds, const Material* material)
		{
			const auto type = material && material->info.surfaceTypeBits ? std::countr_zero(material->info.surfaceTypeBits) + 1 : 0;
			const XModelCollSurf* result = nullptr;
			for (const auto& surface : std::span(asset->collSurfs, asset->numCollSurfs))
			{
				if (!clipmap::convert_contents(surface.contents) || !touches(bounds, surface))
				{
					continue;
				}

				if ((surface.surfFlags >> 20 & 0x3F) == type)
				{
					return &surface;
				}

				result = result ? result : &surface;
			}

			return result;
		}

		std::vector<polytope::plane_t> join_similar(const std::vector<polytope::plane_t>& planes, const double cosine)
		{
			std::vector<polytope::plane_t> result;
			for (const auto& plane : planes)
			{
				if (std::ranges::none_of(result, [&](const polytope::plane_t& other) { return dot(plane.normal, other.normal) > cosine; }))
				{
					result.emplace_back(plane);
				}
			}

			return result;
		}

		target::dmPolytopeData* make_brush(const char* name, const BrushWrapper& brush, utils::memory::allocator& allocator)
		{
			std::vector<polytope::plane_t> planes;
			for (const auto& side : std::span(brush.sides, brush.sides ? brush.numsides : 0))
			{
				if (side.plane)
				{
					planes.emplace_back(polytope::to_vec3(side.plane->normal), side.plane->dist);
				}
			}

			const auto mins = polytope::to_vec3(brush.mins);
			const auto maxs = polytope::to_vec3(brush.maxs);
			auto* shape = polytope::make_polytope(mins, maxs, planes, true, allocator);
			for (auto degrees = 5; !shape && degrees <= 45; degrees += 5) // H1 counts its corners and edges in bytes
			{
				const auto joined = join_similar(planes, std::cos(degrees * std::numbers::pi / 180.0));
				shape = polytope::make_polytope(mins, maxs, joined, true, allocator);
				if (shape)
				{
					ZONETOOL_WARNING("XModel \"%s\": a physics shape of %zu sides keeps %zu, H1 allows 256 edges", name, planes.size(), joined.size());
				}
			}

			return shape;
		}

		target::dmPolytopeData* make_cylinder(const PhysGeomInfo& geom, utils::memory::allocator& allocator)
		{
			constexpr auto side_count = 16;
			const auto axis = polytope::to_vec3(geom.orientation[0]);
			const auto side = polytope::to_vec3(geom.orientation[1]);
			const auto up = polytope::to_vec3(geom.orientation[2]);
			const auto center = polytope::to_vec3(geom.offset);
			const auto half_height = static_cast<double>(geom.halfLengths[0]);
			const auto radius = static_cast<double>(geom.halfLengths[1]);
			std::vector<polytope::plane_t> planes
			{
				{axis, dot(axis, center) + half_height},
				{axis * -1.0, half_height - dot(axis, center)},
			};

			for (auto i = 0; i < side_count; i++)
			{
				const auto angle = 2.0 * std::numbers::pi * i / side_count;
				const auto normal = side * std::cos(angle) + up * std::sin(angle);
				planes.emplace_back(normal, dot(normal, center) + radius);
			}

			const auto size = 2.0 * (half_height + radius);
			const polytope::vec3 half_size{size, size, size};
			return polytope::make_polytope(center - half_size, center + half_size, planes, true, allocator);
		}

		std::vector<target::dmPolytopeData*> make_polytopes(const XModel* asset, utils::memory::allocator& allocator)
		{
			std::vector<target::dmPolytopeData*> result;
			const auto stages = mapents::destructibles::get_bone_stages(asset); // these parts fall off as own models
			auto moving_shapes = 0u;
			for (const auto& collmap : std::span(asset->collmaps, asset->collmaps ? asset->numCollmaps : 0))
			{
				if (collmap.boneIndex > 0)
				{
					const auto* bone = collmap.boneIndex < asset->numBones + asset->numCosmeticBones ? SL_ConvertToString(asset->boneNames[collmap.boneIndex]) : nullptr;
					moving_shapes += bone && stages.contains(bone) ? 0 : 1;
					continue;
				}

				for (const auto& geom : std::span(collmap.geomList ? collmap.geomList->geoms : nullptr, collmap.geomList ? collmap.geomList->count : 0))
				{
					target::dmPolytopeData* shape = nullptr;
					if (geom.type == PHYS_GEOM_BRUSH && geom.brush)
					{
						shape = make_brush(asset->name, *geom.brush, allocator);
					}
					else if (geom.type == PHYS_GEOM_CYLINDER && !geom.brush)
					{
						shape = make_cylinder(geom, allocator);
					}

					if (!shape)
					{
						ZONETOOL_WARNING("XModel \"%s\": a physics shape of type %d is left out", asset->name, geom.type);
						continue;
					}

					result.emplace_back(shape);
				}
			}

			if (moving_shapes)
			{
				ZONETOOL_WARNING("XModel \"%s\": %u physics shapes of moving parts are left out", asset->name, moving_shapes);
			}

			return result;
		}

		void convert_preset(const PhysPreset* source, target::XModel* new_asset, utils::memory::allocator& allocator)
		{
			if (const auto* preset = get_loaded(source); preset && preset->name)
			{
				new_asset->physPreset = dump_preset(preset, allocator);
			}
		}

		void dump_shapes(const std::vector<target::dmPolytopeData*>& shapes, target::XModel* new_asset, utils::memory::allocator& allocator)
		{
			auto* collmap = allocator.allocate<target::PhysCollmap>();
			collmap->name = new_asset->name;
			collmap->count = static_cast<unsigned int>(shapes.size());
			collmap->geoms = allocator.allocate_array<target::PhysGeomInfo>(shapes.size());
			for (auto i = 0u; i < collmap->count; i++)
			{
				collmap->geoms[i].data = shapes[i];
			}

			polytope::set_collmap_mass(collmap);
			target::phys_collmap::dump(collmap);
			add_csv_row("phys_collmap", collmap->name);
			new_asset->physCollmap = collmap;
		}
	}

	const PhysPreset* get_loaded(const PhysPreset* preset)
	{
		const auto is_reference = preset && preset->name && preset->name[0] == ',';
		return is_reference ? zonetool::t7::converter::iw7::find_asset<const PhysPreset>(ASSET_TYPE_PHYSPRESET, preset->name + 1) : preset;
	}

	target::PhysPreset* dump_preset(const PhysPreset* asset, utils::memory::allocator& allocator)
	{
		auto* preset = allocator.allocate<target::PhysPreset>();
		preset->name = allocator.duplicate_string(std::format("t7_{}", asset->name));
		preset->mass = asset->flags & PHYSPRESET_DEFAULT ? asset->mass : asset->mass * mass_scale;
		preset->bounce = asset->bounce;
		preset->friction = asset->friction;
		preset->bulletForceScale = asset->bulletForceScale;
		preset->explosiveForceScale = asset->explosiveForceScale;
		preset->contents = 0x280E491;
		preset->sndAliasPrefix = "";
		preset->minMomentum = 250.0f;
		preset->maxMomentum = 250.0f;
		preset->maxVolume = 1.0f;
		preset->minPitch = 1.0f;
		preset->maxPitch = 1.0f;
		if (dumped_presets.emplace(preset->name).second)
		{
			target::phys_preset::dump(preset);
			add_csv_row("physpreset", preset->name);
		}

		return preset;
	}

	void convert_surfaces(const XModel* asset, const std::vector<const zonetool::iw7::XModelSurfs*>& lods, const std::vector<const Material*>& materials,
		target::XModel* new_asset, utils::memory::allocator& allocator)
	{
		new_asset->contents = static_cast<int>(clipmap::convert_contents(asset->contents));
		if (new_asset->collLod < 0)
		{
			return;
		}

		std::vector<target::XModelCollSurf_s> surfaces; // one for each rigid list (0x14052FD60)
		const auto* lod = lods[new_asset->collLod];
		for (auto i = 0; i < lod->numsurfs; i++)
		{
			const auto& surface = lod->surfs[i];
			const auto* material = materials[new_asset->lodInfo[new_asset->collLod].surfIndex + i];
			const auto* vertices = surface.verts0.packedVerts0;
			for (const auto& list : std::span(surface.rigidVertLists, surface.rigidVertListCount))
			{
				auto& new_surface = surfaces.emplace_back();
				new_surface.bounds = get_bounds({vertices, list.vertCount});
				new_surface.boneIdx = list.boneOffsetIndex;
				vertices += list.vertCount;
				if (const auto* source = find_surface(asset, new_surface.bounds, material))
				{
					new_surface.contents = static_cast<int>(clipmap::convert_contents(source->contents));
					new_surface.surfFlags = static_cast<int>(clipmap::convert_surface_flags(source->surfFlags));
				}
			}
		}

		new_asset->numCollSurfs = static_cast<unsigned short>(surfaces.size());
		new_asset->collSurfs = allocator.allocate_array<target::XModelCollSurf_s>(surfaces.size());
		std::ranges::copy(surfaces, new_asset->collSurfs);
	}

	target::Bounds get_bounds(const zonetool::iw7::XModelSurfs& surfs)
	{
		std::vector<zonetool::iw7::GfxPackedVertex> vertices;
		for (const auto& surface : std::span(surfs.surfs, surfs.numsurfs))
		{
			vertices.insert(vertices.end(), surface.verts0.packedVerts0, surface.verts0.packedVerts0 + surface.vertCount);
		}

		return get_bounds(std::span<const zonetool::iw7::GfxPackedVertex>(vertices));
	}

	void make_box(const PhysPreset* preset, target::XModel* new_asset, utils::memory::allocator& allocator)
	{
		std::array<float, 3> mins{};
		std::array<float, 3> maxs{};
		for (auto axis = 0; axis < 3; axis++)
		{
			const auto half_size = std::max(new_asset->bounds.halfSize[axis], 1.0f);
			mins[axis] = new_asset->bounds.midPoint[axis] - half_size;
			maxs[axis] = new_asset->bounds.midPoint[axis] + half_size;
		}

		convert_preset(preset, new_asset, allocator);
		dump_shapes({polytope::make_polytope(polytope::to_vec3(mins.data()), polytope::to_vec3(maxs.data()), {}, true, allocator)}, new_asset, allocator);
	}

	void convert_physics(const XModel* asset, target::XModel* new_asset, utils::memory::allocator& allocator)
	{
		convert_preset(asset->physPreset, new_asset, allocator);
		if (const auto shapes = make_polytopes(asset, allocator); !shapes.empty())
		{
			dump_shapes(shapes, new_asset, allocator);
		}
	}

	void clear()
	{
		dumped_presets.clear();
	}
}
