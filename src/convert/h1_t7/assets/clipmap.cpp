#include <std_include.hpp>
#include "clip_source.hpp"
#include "clipmap.hpp"
#include "collision_mesh.hpp"
#include "surface_flags.hpp"
#include "xmodel.hpp"

namespace zonetool::h1::converter::t7::clipmap
{
	namespace
	{
		namespace target = zonetool::t7;

		using geometry::vec3;

		constexpr auto max_static_models = 65534u; // 16 bit sector links
		constexpr auto all_contents = static_cast<target::contents_t>(-1);

		target::cplane_t convert_plane(const cplane_s& source)
		{
			target::cplane_t plane{};
			plane.dist = source.dist;
			plane.type = 3;
			for (auto axis = 0; axis < 3; axis++)
			{
				plane.normal[axis] = source.normal[axis];
				plane.signbits |= static_cast<std::uint8_t>(source.normal[axis] < 0.0f ? 1 << axis : 0);
				if (source.normal[axis] == 1.0f)
				{
					plane.type = static_cast<std::uint8_t>(axis);
				}
			}

			return plane;
		}

		std::uint32_t get_contents(const ClipInfo& info, const int material)
		{
			return surface_flags::convert_contents(static_cast<std::uint32_t>(info.materials[material].contents));
		}

		int get_flags(const ClipInfo& info, const int material)
		{
			return static_cast<int>(surface_flags::convert_flags(static_cast<std::uint32_t>(info.materials[material].surfaceFlags)));
		}

		void convert_materials(const ClipInfo& source, target::ClipInfo& info, utils::memory::allocator& allocator)
		{
			info.numMaterials = source.numMaterials;
			info.materials = allocator.allocate_array<target::ClipMaterial>(source.numMaterials);
			for (auto i = 0u; i < source.numMaterials; i++)
			{
				info.materials[i].name = allocator.duplicate_string(source.materials[i].name);
				info.materials[i].surfaceFlags = get_flags(source, i);
				info.materials[i].contentFlags = get_contents(source, i);
			}
		}

		void convert_planes(const ClipInfo& source, target::ClipInfo& info, utils::memory::allocator& allocator)
		{
			info.planeCount = source.planeCount;
			info.planes = allocator.allocate_array<target::cplane_t>(source.planeCount);
			std::transform(source.planes, source.planes + source.planeCount, info.planes, convert_plane);
		}

		void convert_brush(const ClipInfo& source, const std::uint32_t index, target::ClipInfo& info, std::vector<vec3>& verts)
		{
			const auto& data = source.bCollisionData;
			const auto& source_brush = data.brushes[index];
			const auto bounds = geometry::to_box(data.brushBounds[index]);
			auto& brush = info.brushes[index];
			brush.contents = surface_flags::convert_contents(static_cast<std::uint32_t>(data.brushContents[index]));
			for (auto axis = 0; axis < 3; axis++)
			{
				brush.mins[axis] = bounds.min[axis];
				brush.maxs[axis] = bounds.max[axis];
				for (auto side = 0; side < 2; side++)
				{
					brush.axial_cflags[side][axis] = get_contents(source, source_brush.axialMaterialNum[side][axis]);
					brush.axial_sflags[side][axis] = get_flags(source, source_brush.axialMaterialNum[side][axis]);
				}
			}

			brush.numsides = source_brush.numsides;
			brush.sides = source_brush.numsides ? &info.brushsides[source_brush.sides - data.brushSides] : nullptr;
			const auto corners = clip_source::find_corners(clip_source::read_brush_planes(source, index));
			if (corners.size() < 4)
			{
				ZONETOOL_WARNING("clipmap: brush %u has %zu corners", index, corners.size());
			}

			brush.numverts = static_cast<std::uint32_t>(corners.size());
			verts.insert(verts.end(), corners.begin(), corners.end());
		}

		void convert_brushes(const ClipInfo& source, target::ClipInfo& info, utils::memory::allocator& allocator)
		{
			const auto& data = source.bCollisionData;
			if (data.numBrushes > 0xFFFF)
			{
				throw std::runtime_error(std::format("clipmap: {} brushes, BO3 has 16 bits for their index", data.numBrushes));
			}

			info.numBrushSides = data.numBrushSides;
			info.brushsides = allocator.allocate_array<target::cbrushside_t>(data.numBrushSides);
			for (auto i = 0u; i < data.numBrushSides; i++)
			{
				info.brushsides[i].plane = &info.planes[data.brushSides[i].planeIndex];
				info.brushsides[i].cflags = get_contents(source, data.brushSides[i].materialNum);
				info.brushsides[i].sflags = get_flags(source, data.brushSides[i].materialNum);
			}

			std::vector<vec3> verts;
			info.numBrushes = static_cast<std::uint16_t>(data.numBrushes);
			info.brushes = allocator.allocate_array<target::cbrush_t>(data.numBrushes);
			info.brushBounds = allocator.allocate_array<target::Bounds>(data.numBrushes); // zero in stock maps
			info.brushContents = allocator.allocate_array<target::contents_t>(data.numBrushes);
			for (auto i = 0u; i < data.numBrushes; i++)
			{
				convert_brush(source, i, info, verts);
			}

			info.numBrushVerts = static_cast<std::uint32_t>(verts.size());
			info.brushVerts = reinterpret_cast<target::vec3_t*>(geometry::copy_array(verts, allocator));
			auto first_vert = 0u;
			for (auto& brush : std::span(info.brushes, info.numBrushes))
			{
				brush.verts = brush.numverts ? &info.brushVerts[first_vert] : nullptr;
				first_vert += brush.numverts;
			}
		}

		void convert_brush_tree(const ClipInfo& source, target::ClipInfo& info, utils::memory::allocator& allocator)
		{
			const auto& tree = source.bCollisionTree;
			info.numLeafBrushes = tree.numLeafBrushes;
			info.leafbrushes = allocator.allocate_array<std::uint16_t>(tree.numLeafBrushes);
			std::copy_n(tree.leafbrushes, tree.numLeafBrushes, info.leafbrushes);
			info.leafbrushNodesCount = tree.leafbrushNodesCount;
			info.leafbrushNodes = allocator.allocate_array<target::cLeafBrushNode_t>(tree.leafbrushNodesCount);
			for (auto i = 0u; i < tree.leafbrushNodesCount; i++)
			{
				const auto& source_node = tree.leafbrushNodes[i];
				auto& node = info.leafbrushNodes[i];
				node.axis = source_node.axis;
				node.leafBrushCount = source_node.leafBrushCount;
				node.contents = surface_flags::convert_contents(static_cast<std::uint32_t>(source_node.contents));
				if (source_node.leafBrushCount > 0)
				{
					node.data.leaf.brushes = allocator.allocate_array<std::uint16_t>(source_node.leafBrushCount);
					std::copy_n(source_node.data.leaf.brushes, source_node.leafBrushCount, node.data.leaf.brushes);
					continue;
				}

				node.data.children.dist = source_node.data.children.dist;
				node.data.children.range = source_node.data.children.range;
				std::copy_n(source_node.data.children.childOffset, 2, node.data.children.childOffset);
			}
		}

		target::cLeaf_t convert_leaf(const cLeaf_t& source)
		{
			target::cLeaf_t leaf{};
			leaf.firstCollAabbIndex = source.firstCollAabbIndex;
			leaf.collAabbCount = source.collAabbCount;
			leaf.brushContents = surface_flags::convert_contents(static_cast<std::uint32_t>(source.brushContents));
			leaf.terrainContents = surface_flags::convert_contents(static_cast<std::uint32_t>(source.terrainContents));
			leaf.leafBrushNode = source.leafBrushNode;
			const auto bounds = geometry::to_box(source.bounds);
			std::ranges::copy(bounds.min, leaf.mins);
			std::ranges::copy(bounds.max, leaf.maxs);
			return leaf;
		}

		void convert_world_tree(const clipMap_t* source, target::clipMap_t& converted, utils::memory::allocator& allocator)
		{
			converted.numNodes = source->numNodes;
			converted.nodes = allocator.allocate_array<target::cNode_t>(source->numNodes);
			for (auto i = 0u; i < source->numNodes; i++)
			{
				converted.nodes[i].plane = &converted.info.planes[source->nodes[i].plane - source->info.planes];
				std::copy_n(source->nodes[i].children, 2, converted.nodes[i].children);
			}

			converted.numLeafs = source->numLeafs;
			converted.leafs = allocator.allocate_array<target::cLeaf_t>(source->numLeafs);
			std::transform(source->leafs, source->leafs + source->numLeafs, converted.leafs, convert_leaf);

			converted.numSubModels = source->numSubModels;
			converted.cmodels = allocator.allocate_array<target::cmodel_t>(source->numSubModels);
			for (auto i = 0u; i < source->numSubModels; i++) // the entities name them by their index
			{
				const auto& source_model = source->cmodels[i];
				const auto bounds = geometry::to_box(source_model.bounds);
				auto& model = converted.cmodels[i];
				std::ranges::copy(bounds.min, model.mins);
				std::ranges::copy(bounds.max, model.maxs);
				model.radius = source_model.radius;
				model.leaf = convert_leaf(source_model.leaf);
			}
		}

		void convert_static_models(const SModelsCollisionData& source, target::clipMap_t& converted, utils::memory::allocator& allocator) // stops bullets only
		{
			std::vector<target::cStaticModel_t> models;
			for (const auto& source_model : std::span(source.staticModelList, source.numStaticModels))
			{
				const auto* asset = xmodel::find_loaded(source_model.xmodel);
				const auto contents = surface_flags::convert_contents(static_cast<std::uint32_t>(asset->contents));
				const auto name = contents ? xmodel::dump(asset) : std::string{};
				if (name.empty())
				{
					continue;
				}

				auto& model = models.emplace_back();
				model.xmodel = allocator.allocate<target::XModel>();
				model.xmodel->name = allocator.duplicate_string(name);
				model.contents = contents;
				std::copy_n(source_model.origin, 3, model.origin);
				std::copy_n(&source_model.invScaledAxis[0][0], 9, &model.invScaledAxis[0][0]);
				const auto bounds = geometry::to_box(source_model.absBounds);
				std::ranges::copy(bounds.min, model.absmin);
				std::ranges::copy(bounds.max, model.absmax);
			}

			if (models.size() > max_static_models)
			{
				ZONETOOL_WARNING("clipmap: %zu static models do not stop bullets, BO3 has room for %u", models.size() - max_static_models, max_static_models);
				models.resize(max_static_models);
			}

			converted.numStaticModels = static_cast<std::uint32_t>(models.size());
			converted.staticModelList = geometry::copy_array(models, allocator);
			ZONETOOL_INFO("clipmap: %zu of %u static models stop bullets", models.size(), source.numStaticModels);
		}

		void add_dynents(const clipMap_t* source, target::clipMap_t& converted, utils::memory::allocator& allocator) // TODO: the props of MWR
		{
			if (source->dynEntCount[0] || source->dynEntCount[1])
			{
				ZONETOOL_WARNING("clipmap: %u models and %u brushes with physics are not converted", source->dynEntCount[0], source->dynEntCount[1]);
			}

			converted.dynEntCount[0] = free_dynent_count;
			converted.dynEntDefList[0] = allocator.allocate_array<target::DynEntityDef>(free_dynent_count);
			converted.dynEntPoseList[0] = allocator.allocate_array<target::DynEntityPose>(free_dynent_count);
			converted.dynEntClientList[0] = allocator.allocate_array<target::DynEntityClient>(free_dynent_count);
			converted.dynEntCollList[0] = allocator.allocate_array<target::DynEntityColl>(free_dynent_count);
		}

		void set_box_model(target::clipMap_t& converted, utils::memory::allocator& allocator) // stock
		{
			converted.box_brush = allocator.allocate<target::cbrush_t>();
			converted.box_brush->contents = all_contents;
			std::fill_n(&converted.box_brush->axial_cflags[0][0], 6, all_contents);
			std::fill_n(&converted.box_brush->axial_sflags[0][0], 6, -1);
			converted.box_model.leaf.brushContents = all_contents;
			std::fill_n(converted.box_model.leaf.mins, 3, FLT_MAX);
			std::fill_n(converted.box_model.leaf.maxs, 3, -FLT_MAX);
		}

		const clip_source::solid_query& get_query(const clipMap_t* clip_map)
		{
			static std::unordered_map<const clipMap_t*, clip_source::solid_query> queries;
			return queries.try_emplace(clip_map, clip_map).first->second;
		}
	}

	void dump(const map_source& map)
	{
		const auto* source = map.clip_map;
		if (!source)
		{
			ZONETOOL_WARNING("clipmap: \"%s\" has no collision", map.name.data());
			return;
		}

		utils::memory::allocator allocator;
		auto* converted = allocator.allocate<target::clipMap_t>();
		converted->name = allocator.duplicate_string(std::format("maps/mp/{}.d3dbsp", map.name));
		converted->isInUse = 1;
		converted->mapEnts = allocator.allocate<target::MapEnts>();
		converted->mapEnts->name = converted->name;

		convert_materials(source->info, converted->info, allocator);
		convert_planes(source->info, converted->info, allocator);
		convert_brushes(source->info, converted->info, allocator);
		convert_brush_tree(source->info, converted->info, allocator);
		convert_world_tree(source, *converted, allocator);
		collision_mesh::builder(source->info).write(*converted, allocator);
		convert_static_models(source->info.sCollisionData, *converted, allocator);
		add_dynents(source, *converted, allocator);
		set_box_model(*converted, allocator);

		ZONETOOL_INFO("clipmap \"%s\": %u brushes, %u sides, %u brush nodes, %u leafs, %u models, %d triangles in %d partitions (MWR %d in %d), %d tree nodes (MWR %d)", converted->name,
			static_cast<std::uint32_t>(converted->info.numBrushes), converted->info.numBrushSides, converted->info.leafbrushNodesCount, converted->numLeafs, converted->numSubModels,
			converted->triCount, converted->partitionCount, source->info.pCollisionData.triCount, source->info.pCollisionData.partitionCount, converted->aabbTreeCount,
			source->info.pCollisionTree.aabbTreeCount);
		write_asset(target::ASSET_TYPE_CLIPMAP, converted, converted->name);
	}

	std::optional<float> find_floor(const map_source& map, const float x, const float y, const float z_from, const float reach)
	{
		const auto fraction = map.clip_map ? get_query(map.clip_map).trace({x, y, z_from}, {x, y, z_from - reach}) : std::nullopt;
		return fraction ? std::optional(z_from - reach * *fraction) : std::nullopt;
	}

	bool is_blocked(const map_source& map, const vec3& start, const vec3& end)
	{
		return map.clip_map && get_query(map.clip_map).trace(start, end).has_value();
	}
}
