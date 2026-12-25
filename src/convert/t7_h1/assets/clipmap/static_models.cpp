#include <std_include.hpp>
#include "static_models.hpp"
#include "clip_source.hpp"
#include "dynents.hpp"
#include "../mapents/destructibles.hpp"
#include "../xmodel.hpp"

#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/xmodel_collision.hpp>

namespace zonetool::t7::converter::h1::clipmap
{
	namespace
	{
		namespace model_collision = iw7::xmodel_collision;

		struct model_instance
		{
			XModel* model;
			shared::placement place;
			std::vector<model_collision::bone_frame> pose;
			bool solid; // also stops players
		};

		struct model_group
		{
			std::vector<const model_instance*> instances;
			std::vector<model_collision::triangle> triangles;
			std::size_t vert_count{};

			std::size_t world_verts() const
			{
				return this->vert_count * this->instances.size();
			}
		};

		using matrix = std::array<vec3, 3>;

		float determinant(const matrix& m)
		{
			return shared::dot(m[0], shared::cross(m[1], m[2]));
		}

		std::optional<matrix> invert(const matrix& m)
		{
			const auto det = determinant(m);
			if (std::abs(det) < 1e-12f)
			{
				return {};
			}

			const std::array columns{shared::cross(m[1], m[2]), shared::cross(m[2], m[0]), shared::cross(m[0], m[1])};
			matrix result{};
			for (auto row = 0; row < 3; row++)
			{
				for (auto column = 0; column < 3; column++)
				{
					result[row][column] = columns[column][row] / det;
				}
			}

			return result;
		}

		matrix to_matrix(const float (&axis)[3][3])
		{
			matrix result{};
			for (auto row = 0; row < 3; row++)
			{
				std::ranges::copy(axis[row], result[row].begin());
			}

			return result;
		}

		matrix quat_to_matrix(const float* q)
		{
			return
			{{
				{1.0f - 2.0f * (q[1] * q[1] + q[2] * q[2]), 2.0f * (q[0] * q[1] + q[2] * q[3]), 2.0f * (q[0] * q[2] - q[1] * q[3])},
				{2.0f * (q[0] * q[1] - q[2] * q[3]), 1.0f - 2.0f * (q[0] * q[0] + q[2] * q[2]), 2.0f * (q[1] * q[2] + q[0] * q[3])},
				{2.0f * (q[0] * q[2] + q[1] * q[3]), 2.0f * (q[1] * q[2] - q[0] * q[3]), 1.0f - 2.0f * (q[0] * q[0] + q[1] * q[1])},
			}};
		}

		model_collision::bone_frame get_frame(const DObjAnimMat& mat)
		{
			zonetool::iw7::DObjAnimMat converted{};
			static_assert(sizeof(converted) == sizeof(mat));
			std::memcpy(&converted, &mat, sizeof(converted));
			return model_collision::frame_of(converted);
		}

		XModel* get_loaded(XModel* model)
		{
			if (model && model->name && model->name[0] == ',')
			{
				return iw7::find_asset<XModel>(ASSET_TYPE_XMODEL, model->name + 1);
			}

			return model;
		}

		void add_static_models(const clipMap_t* asset, std::vector<model_instance>& instances)
		{
			for (const auto& source : std::span(asset->staticModelList, asset->numStaticModels))
			{
				auto* model = get_loaded(source.xmodel);
				const auto axis = invert(to_matrix(source.invScaledAxis));
				if (!model || !axis)
				{
					ZONETOOL_WARNING("clipmap: static model \"%s\" has no collision", source.xmodel ? source.xmodel->name : "");
					continue;
				}

				auto& instance = instances.emplace_back();
				instance.model = model;
				instance.place.axis = *axis;
				std::ranges::copy(source.origin, instance.place.origin.begin());
				for (const auto& bone : std::span(source.boneMtxs, source.boneMtxs ? source.numBoneMtxs : 0))
				{
					instance.pose.push_back(get_frame(bone));
				}
			}
		}

		void add_dynents(const clipMap_t* asset, std::vector<model_instance>& instances)
		{
			for (auto list = 0; list < 2; list++)
			{
				for (const auto& def : std::span(asset->dynEntDefList[list], asset->dynEntCount[list]))
				{
					if (auto* model = is_native_dynent(def) ? nullptr : get_loaded(def.xModel))
					{
						auto& instance = instances.emplace_back();
						instance.model = model;
						instance.place.axis = quat_to_matrix(def.pose.quat);
						std::ranges::copy(def.pose.origin, instance.place.origin.begin());
					}
				}
			}
		}

		XModel* find_vehicle_model(const iw7::map_entities::entity& entity)
		{
			if (!entity.is("classname", "script_model") || !entity.is("targetname", "destructible"))
			{
				return nullptr;
			}

			XModel* model{};
			if (const auto* name = entity.get("model"); name && !name->empty())
			{
				model = iw7::find_asset<XModel>(ASSET_TYPE_XMODEL, name->data());
			}

			if (const auto* def = !model ? mapents::destructibles::find_def(entity) : nullptr)
			{
				model = get_loaded(def->model8);
			}

			return model && std::string_view(model->name).starts_with("veh_") ? model : nullptr;
		}

		vec3 parse_vec3(const std::string* text)
		{
			vec3 result{};
			if (text)
			{
				std::istringstream(*text) >> result[0] >> result[1] >> result[2];
			}

			return result;
		}

		void add_vehicles(const map_source& source, std::vector<model_instance>& instances)
		{
			for (const auto& entity : read_entities(source))
			{
				if (auto* model = find_vehicle_model(entity))
				{
					auto& instance = instances.emplace_back();
					instance.model = model;
					instance.solid = true;
					instance.place.origin = parse_vec3(entity.get("origin"));
					float axis[3][3]{};
					iw7::map::angles_to_axis(parse_vec3(entity.get("angles")).data(), axis);
					instance.place.axis = to_matrix(axis);
				}
			}
		}

		std::uint16_t get_material(material_table& materials, const model_collision::triangle& triangle, const bool solid)
		{
			return solid ? materials.get(triangle.contents, triangle.source_flags) : materials.get_shot(triangle.contents, triangle.source_flags);
		}

		std::vector<model_collision::triangle> get_shot_triangles(std::vector<model_collision::triangle> triangles, material_table& materials)
		{
			std::erase_if(triangles, [&](const model_collision::triangle& triangle)
			{
				return !materials.materials()[get_material(materials, triangle, false)].contents;
			});

			return triangles;
		}

		std::string get_mesh_key(const std::vector<model_collision::triangle>& triangles)
		{
			std::string key;
			for (const auto& triangle : triangles)
			{
				key.append(reinterpret_cast<const char*>(triangle.verts), sizeof(triangle.verts));
				key.append(reinterpret_cast<const char*>(&triangle.contents), sizeof(triangle.contents));
				key.append(reinterpret_cast<const char*>(&triangle.source_flags), sizeof(triangle.source_flags));
			}

			return key;
		}

		std::size_t count_verts(const std::vector<model_collision::triangle>& triangles)
		{
			std::set<vec3> verts;
			for (const auto& triangle : triangles)
			{
				verts.insert(std::begin(triangle.verts), std::end(triangle.verts));
			}

			return verts.size();
		}

		std::vector<model_collision::triangle> pose_triangles(const model_instance& instance, std::vector<model_collision::triangle> triangles)
		{
			for (auto& triangle : triangles)
			{
				if (triangle.bone < static_cast<int>(instance.pose.size()))
				{
					const auto base = get_frame(instance.model->baseMat[triangle.bone]);
					for (auto& vert : triangle.verts)
					{
						vert = model_collision::from_bone(instance.pose[triangle.bone], model_collision::to_bone(base, vert));
					}
				}
			}

			return triangles;
		}

		void add_world_triangles(std::vector<shared::collision_triangle>& output, const model_instance& instance,
			const std::vector<model_collision::triangle>& triangles, material_table& materials)
		{
			const auto mirrored = determinant(instance.place.axis) < 0.0f;
			for (const auto& source : triangles)
			{
				const auto material = get_material(materials, source, instance.solid);
				if (!materials.materials()[material].contents)
				{
					continue;
				}

				auto& triangle = output.emplace_back();
				triangle.material = material;
				for (auto i = 0; i < 3; i++)
				{
					triangle.verts[mirrored ? (3 - i) % 3 : i] = instance.place.apply(source.verts[i]);
				}
			}
		}

		void add_placed_models(static_collision& output, const std::string& prefix, const model_group& group, material_table& materials)
		{
			const model_instance local{.model = group.instances.front()->model};
			std::vector<shared::collision_triangle> triangles;
			add_world_triangles(triangles, local, group.triangles, materials);
			shared::collision_model own{};
			for (const auto& triangle : triangles)
			{
				own.bounds.include(shared::triangle_bounds(triangle));
			}

			own.bounds.expand(0.5f); // flat meshes

			std::vector<shared::collision_model> separate;
			for (const auto* instance : group.instances)
			{
				own.name = xmodel::find_traced(instance->model);
				if (own.name.empty() && separate.empty())
				{
					separate = shared::dump_collision_models(prefix, triangles, materials.materials());
					for (const auto& model : separate)
					{
						add_csv_row("xmodel", model.name);
					}
				}

				const auto models = own.name.empty() ? separate : std::vector{own};
				add_world_triangles(output.instanced, *instance, group.triangles, materials);
				const auto inverse = invert(instance->place.axis);
				for (const auto& model : models)
				{
					auto& placed = output.models.emplace_back();
					placed.name = model.name;
					placed.origin = instance->place.apply(model.origin);
					for (auto row = 0; row < 3; row++)
					{
						std::ranges::copy((*inverse)[row], placed.inv_scaled_axis[row]);
					}

					for (auto corner = 0; corner < 8; corner++)
					{
						vec3 point{};
						for (auto axis = 0; axis < 3; axis++)
						{
							point[axis] = corner >> axis & 1 ? model.bounds.max[axis] : model.bounds.min[axis];
						}

						placed.bounds.include(instance->place.apply(point));
					}
				}
			}
		}
	}

	static_collision make_static_models(const map_source& source, material_table& materials, const world_check& fits)
	{
		std::vector<model_instance> instances;
		add_static_models(source.clip_map, instances);
		const auto static_count = instances.size();
		add_dynents(source.clip_map, instances);
		const auto dynent_count = instances.size() - static_count;
		add_vehicles(source, instances);
		const auto vehicle_count = instances.size() - static_count - dynent_count;

		static_collision output;
		std::map<XModel*, std::vector<model_collision::triangle>> triangles;
		std::map<std::string, model_group> groups;
		std::unordered_map<const XModel*, model_group*> model_groups;
		for (const auto& instance : instances)
		{
			const auto [entry, added] = triangles.try_emplace(instance.model);
			if (added)
			{
				entry->second = model_collision::triangles(instance.model);
			}

			if (instance.solid || !instance.pose.empty())
			{
				add_world_triangles(output.world, instance, pose_triangles(instance, entry->second), materials);
			}
			else
			{
				const auto [group, is_new] = model_groups.try_emplace(instance.model);
				if (is_new)
				{
					auto shot = get_shot_triangles(entry->second, materials);
					group->second = &groups[get_mesh_key(shot)];
					group->second->triangles = std::move(shot);
				}

				group->second->instances.push_back(&instance);
			}
		}

		std::vector<model_group*> order;
		for (auto& group : groups | std::views::values)
		{
			if (!group.triangles.empty())
			{
				group.vert_count = count_verts(group.triangles);
				order.push_back(&group);
			}
		}

		std::ranges::stable_sort(order, std::greater{}, &model_group::world_verts);
		const auto get_world = [&](const std::size_t placed_count)
		{
			auto world = output.world;
			for (const auto* group : order | std::views::drop(placed_count))
			{
				for (const auto* instance : group->instances)
				{
					add_world_triangles(world, *instance, group->triangles, materials);
				}
			}

			return world;
		};

		std::size_t placed_count = 0;
		for (auto end = order.size(); placed_count < end;)
		{
			const auto middle = placed_count + (end - placed_count) / 2;
			if (fits(get_world(middle)))
			{
				end = middle;
			}
			else
			{
				placed_count = middle + 1;
			}
		}

		output.world = get_world(placed_count);
		for (std::size_t i = 0; i < placed_count; i++)
		{
			add_placed_models(output, std::format("{}_collision_{}", source.map, i), *order[i], materials);
		}

		ZONETOOL_INFO("clipmap: %zu static models, %zu dynents and %zu vehicles: %zu world triangles, %zu placed collision models of %zu meshes, "
			"%zu models have %zu meshes", static_count, dynent_count, vehicle_count, output.world.size(), output.models.size(), placed_count, model_groups.size(), order.size());
		const auto traced = std::ranges::count_if(output.models, [&](const placed_collision_model& model) { return !model.name.starts_with(source.map + "_collision_"); });
		ZONETOOL_INFO("clipmap: %zu of them are drawn models with their own collision level", static_cast<std::size_t>(traced));
		return output;
	}

	placed_collision_model place_collision_model(const shared::collision_model& model)
	{
		return {model.name, model.origin, {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}, model.bounds};
	}
}
