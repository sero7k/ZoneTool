#include <std_include.hpp>
#include "clip_source.hpp"

namespace zonetool::t7::converter::h1::clipmap
{
	namespace
	{
		namespace convex = iw7::convex;

		void mark_brushes(const ClipInfo& info, const std::int64_t root, std::vector<bool>& marked)
		{
			std::vector<bool> visited(info.leafbrushNodesCount);
			std::vector<std::int64_t> stack{root};
			while (!stack.empty())
			{
				const auto index = stack.back();
				stack.pop_back();
				if (index < 0 || index >= static_cast<std::int64_t>(info.leafbrushNodesCount) || visited[index])
				{
					continue;
				}

				visited[index] = true;
				const auto& node = info.leafbrushNodes[index];
				if (node.leafBrushCount > 0)
				{
					for (const auto brush : std::span(node.data.leaf.brushes, node.leafBrushCount))
					{
						if (brush < info.numBrushes)
						{
							marked[brush] = true;
						}
					}

					continue;
				}

				if (node.leafBrushCount < 0)
				{
					stack.push_back(index + 1);
				}

				stack.push_back(index + node.data.children.childOffset[0]);
				stack.push_back(index + node.data.children.childOffset[1]);
			}
		}

		void mark_partitions(const clipMap_t* asset, const int root, std::map<int, int>& materials)
		{
			std::vector<int> stack{root};
			while (!stack.empty())
			{
				const auto index = stack.back();
				stack.pop_back();
				if (index < 0 || index >= asset->aabbTreeCount)
				{
					continue;
				}

				const auto& tree = asset->aabbTrees[index];
				if (!tree.childCount)
				{
					materials.emplace(tree.u.partitionIndex, tree.materialIndex);
					continue;
				}

				for (auto child = 0; child < tree.childCount; child++)
				{
					stack.push_back(tree.u.firstChildIndex + child);
				}
			}
		}

		std::vector<bool> find_brushes(const clipMap_t* asset, const unsigned int model)
		{
			std::vector<bool> marked(asset->info.numBrushes);
			mark_brushes(asset->info, asset->cmodels[model].leaf.leafBrushNode, marked);
			return marked;
		}

		std::map<int, int> find_partitions(const clipMap_t* asset, const unsigned int model)
		{
			std::map<int, int> materials;
			const auto& leaf = asset->cmodels[model].leaf;
			for (auto i = 0u; i < leaf.collAabbCount; i++)
			{
				mark_partitions(asset, static_cast<int>(leaf.firstCollAabbIndex + i), materials);
			}

			return materials;
		}

		std::optional<source_solid> read_brush(const cbrush_t& brush)
		{
			std::vector<convex::plane> planes;
			std::vector<std::uint32_t> flags;
			const auto add = [&](const convex::plane& plane, const int side_flags)
			{
				const auto known = std::ranges::any_of(planes, [&](const convex::plane& other)
				{
					return std::abs(other[0] - plane[0]) < 1e-4f && std::abs(other[1] - plane[1]) < 1e-4f
						&& std::abs(other[2] - plane[2]) < 1e-4f && std::abs(other[3] - plane[3]) < 0.01f;
				});
				if (!known)
				{
					planes.push_back(plane);
					flags.push_back(static_cast<std::uint32_t>(side_flags));
				}
			};

			for (auto axis = 0; axis < 3; axis++)
			{
				convex::plane lower{};
				convex::plane upper{};
				lower[axis] = -1.0f;
				lower[3] = -brush.mins[axis];
				upper[axis] = 1.0f;
				upper[3] = brush.maxs[axis];
				add(lower, brush.axial_sflags[0][axis]);
				add(upper, brush.axial_sflags[1][axis]);
			}

			for (auto i = 0u; i < brush.numsides; i++)
			{
				if (const auto* plane = brush.sides[i].plane)
				{
					add({plane->normal[0], plane->normal[1], plane->normal[2], plane->dist}, brush.sides[i].sflags);
				}
			}

			source_solid solid{};
			if (!convex::from_planes(planes, solid.hull))
			{
				return {};
			}

			solid.contents = static_cast<std::uint32_t>(brush.contents);
			for (const auto& face : solid.hull.faces)
			{
				solid.face_flags.push_back(flags[std::ranges::find(planes, face.p) - planes.begin()]);
			}

			return solid;
		}

		void add_brush(source_shape& shape, const clipMap_t* asset, const int index)
		{
			if (auto solid = read_brush(asset->info.brushes[index]))
			{
				shape.solids.push_back(std::move(*solid));
				return;
			}

			const auto& brush = asset->info.brushes[index];
			ZONETOOL_WARNING("clipmap: brush %d has no closed hull, contents 0x%08X, from %g %g %g to %g %g %g", index, static_cast<unsigned int>(brush.contents),
				brush.mins[0], brush.mins[1], brush.mins[2], brush.maxs[0], brush.maxs[1], brush.maxs[2]);
		}

		void add_partition(source_shape& shape, const clipMap_t* asset, const int index, const int material)
		{
			if (index < 0 || index >= asset->partitionCount || static_cast<unsigned int>(material) >= asset->info.numMaterials)
			{
				ZONETOOL_WARNING("clipmap: partition %d with material %d is out of range", index, material);
				return;
			}

			const auto& clip_material = asset->info.materials[material];
			const auto& partition = asset->partitions[index];
			for (auto i = 0; i < partition.triCount; i++)
			{
				const auto* indices = &asset->triIndices[(partition.firstTri + i) * 3];
				source_triangle triangle{{}, static_cast<std::uint32_t>(clip_material.contentFlags), static_cast<std::uint32_t>(clip_material.surfaceFlags)};
				for (auto corner = 0; corner < 3; corner++)
				{
					const auto& vert = asset->verts[indices[(3 - corner) % 3]];
					triangle.verts[corner] = {vert[0], vert[1], vert[2]};
				}

				shape.triangles.push_back(triangle);
			}
		}
	}

	std::vector<iw7::map_entities::entity> read_entities(const map_source& source)
	{
		const auto* ents = source.map_ents ? source.map_ents : source.clip_map ? source.clip_map->mapEnts : nullptr;
		if (!ents || !ents->entityString)
		{
			return {};
		}

		return iw7::map_entities::parse(std::string(ents->entityString, strnlen(ents->entityString, ents->numEntityChars)));
	}

	std::vector<std::string> brush_model_classes(const map_source& source)
	{
		std::vector<std::string> classes(source.clip_map->numSubModels);
		for (const auto& entity : read_entities(source))
		{
			const auto* model = entity.get("model");
			const auto* classname = entity.get("classname");
			if (model && classname && model->starts_with('*'))
			{
				const auto index = std::strtoul(model->data() + 1, nullptr, 10);
				if (index < classes.size())
				{
					classes[index] = *classname;
				}
			}
		}

		return classes;
	}

	std::vector<int> model_brushes(const clipMap_t* asset, const unsigned int model)
	{
		std::vector<int> brushes;
		const auto marked = find_brushes(asset, model);
		for (auto i = 0u; i < marked.size(); i++)
		{
			if (marked[i])
			{
				brushes.push_back(static_cast<int>(i));
			}
		}

		return brushes;
	}

	source_shape read_world_shape(const clipMap_t* asset)
	{
		std::vector<bool> used_brushes(asset->info.numBrushes);
		std::set<int> used_partitions;
		for (auto model = 1u; model < asset->numSubModels; model++)
		{
			for (const auto brush : model_brushes(asset, model))
			{
				used_brushes[brush] = true;
			}

			for (const auto& [partition, material] : find_partitions(asset, model))
			{
				used_partitions.insert(partition);
			}
		}

		source_shape shape;
		for (auto i = 0; i < asset->info.numBrushes; i++)
		{
			if (!used_brushes[i])
			{
				add_brush(shape, asset, i);
			}
		}

		std::map<int, int> materials; // partitions without a tree leaf have no collision in the game
		for (auto i = 0; i < asset->aabbTreeCount; i++)
		{
			const auto& tree = asset->aabbTrees[i];
			if (!tree.childCount && !used_partitions.contains(tree.u.partitionIndex))
			{
				materials[tree.u.partitionIndex] = tree.materialIndex;
			}
		}

		for (const auto& [partition, material] : materials)
		{
			add_partition(shape, asset, partition, material);
		}

		return shape;
	}

	source_shape read_model_shape(const clipMap_t* asset, const unsigned int model)
	{
		source_shape shape;
		for (const auto brush : model_brushes(asset, model))
		{
			add_brush(shape, asset, brush);
		}

		for (const auto& [partition, material] : find_partitions(asset, model))
		{
			add_partition(shape, asset, partition, material);
		}

		return shape;
	}

	void append_moved(source_shape& output, source_shape part, const vec3& offset)
	{
		const auto move = [&](vec3& point)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				point[axis] += offset[axis];
			}
		};

		for (auto& solid : part.solids)
		{
			std::ranges::for_each(solid.hull.vertices, move);
			for (auto& face : solid.hull.faces)
			{
				face.p[3] += face.p[0] * offset[0] + face.p[1] * offset[1] + face.p[2] * offset[2];
			}

			output.solids.push_back(std::move(solid));
		}

		for (auto& triangle : part.triangles)
		{
			std::ranges::for_each(triangle.verts, move);
			output.triangles.push_back(triangle);
		}
	}
}
