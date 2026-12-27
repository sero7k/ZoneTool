#include <std_include.hpp>
#include "destructibles.hpp"
#include "entities.hpp"
#include "../xmodel.hpp"

#include <t7_iw7/map_common.hpp>

namespace zonetool::t7::converter::h1::mapents::destructibles
{
	namespace
	{
		using bone_stages = std::map<std::string, std::set<int>>;

		std::map<const DestructibleDef*, destructible> objects;
		std::optional<std::map<std::string, bone_stages>> model_stages;

		std::string to_string(const ScrString_t text)
		{
			const auto* value = SL_ConvertToString(text);
			return value ? value : "";
		}

		const XModel* get_loaded(const XModel* model)
		{
			return model && model->name && model->name[0] == ',' ? iw7::find_asset<const XModel>(ASSET_TYPE_XMODEL, model->name + 1) : model;
		}

		std::set<std::string> get_bones(const XModel* model)
		{
			std::set<std::string> bones;
			for (const auto bone : std::span(model->boneNames, static_cast<std::size_t>(model->numBones) + model->numCosmeticBones))
			{
				bones.insert(to_string(bone));
			}

			return bones;
		}

		piece_bones get_piece_bones(const DestructibleDef* def)
		{
			piece_bones result;
			for (const auto& piece : std::span(def->pieces, def->pieceCount))
			{
				for (auto i = 0u; i < std::size(piece.stages); i++)
				{
					const auto& stage = piece.stages[i];
					auto& bones = !i ? result.first : stage.breakHealth < 0.0f ? result.last : result.damaged;
					for (const auto bone : stage.showBone)
					{
						if (bone)
						{
							bones.insert(to_string(bone));
						}
					}
				}
			}

			std::erase_if(result.damaged, [&](const std::string& bone) { return result.first.contains(bone); });
			std::erase_if(result.last, [&](const std::string& bone) { return result.first.contains(bone) || result.damaged.contains(bone); });
			return result;
		}

		destructible make(const DestructibleDef* def, const XModel* model)
		{
			const auto pieces = get_piece_bones(def);
			const auto model_bones = get_bones(model);
			destructible result{.def = def, .model = model, .bones = model_bones};
			for (const auto& submodel : std::span(model->submodels, model->submodels ? model->numSubmodels : 0))
			{
				const auto* part = get_loaded(submodel.model);
				if (!part)
				{
					ZONETOOL_WARNING("destructible \"%s\": the part \"%s\" is missing, its model is not loaded", def->name, submodel.model ? submodel.model->name : "");
					continue;
				}

				const auto bones = get_bones(part);
				const auto has_any = [&](const std::set<std::string>& names)
				{
					return std::ranges::any_of(bones, [&](const std::string& bone) { return names.contains(bone); });
				};

				if (has_any(pieces.last))
				{
					result.dead.push_back(&submodel);
				}
				else if (has_any(pieces.damaged))
				{
					result.damaged.push_back(&submodel);
					result.bones.insert(bones.begin(), bones.end());
				}
				else
				{
					result.parts.push_back(&submodel);
				}
			}

			std::ranges::copy_if(result.bones, std::inserter(result.hidden, result.hidden.end()), [&](const std::string& bone)
			{
				const auto is_state = pieces.damaged.contains(bone) || pieces.last.contains(bone);
				return is_state || (!model_bones.contains(bone) && !pieces.first.contains(bone));
			});
			return result;
		}

		std::map<std::string, bone_stages> get_model_stages()
		{
			std::map<std::string, bone_stages> result;
			auto stage_index = 0;
			db_enum_assets(ASSET_TYPE_DESTRUCTIBLEDEF, [&](void* header)
			{
				const auto* def = static_cast<const DestructibleDef*>(header);
				const auto* model = get_loaded(def->model);
				if (!def->pieces || !model || !model->name)
				{
					return;
				}

				bone_stages stages;
				for (const auto& piece : std::span(def->pieces, def->pieceCount))
				{
					for (const auto& stage : piece.stages)
					{
						stage_index++;
						for (const auto bone : stage.showBone)
						{
							if (bone)
							{
								stages[to_string(bone)].insert(stage_index);
							}
						}
					}
				}

				std::vector models{model};
				for (const auto* part : make(def, model).damaged)
				{
					models.push_back(get_loaded(part->model));
				}

				for (const auto* part : models)
				{
					for (const auto& bone : get_bones(part))
					{
						if (const auto entry = stages.find(bone); entry != stages.end())
						{
							result[part->name][bone].insert(entry->second.begin(), entry->second.end());
						}
					}
				}
			});
			return result;
		}

		matrix get_axis(const float* angles)
		{
			float axis[3][3]{};
			iw7::map::angles_to_axis(angles, axis);
			matrix result{};
			for (auto row = 0; row < 3; row++)
			{
				std::ranges::copy(axis[row], result[row].begin());
			}

			return result;
		}

		matrix get_quat_axis(const float* q)
		{
			return
			{{
				{1.0f - 2.0f * (q[1] * q[1] + q[2] * q[2]), 2.0f * (q[0] * q[1] + q[2] * q[3]), 2.0f * (q[0] * q[2] - q[1] * q[3])},
				{2.0f * (q[0] * q[1] - q[2] * q[3]), 1.0f - 2.0f * (q[0] * q[0] + q[2] * q[2]), 2.0f * (q[1] * q[2] + q[0] * q[3])},
				{2.0f * (q[0] * q[2] + q[1] * q[3]), 2.0f * (q[1] * q[2] - q[0] * q[3]), 1.0f - 2.0f * (q[0] * q[0] + q[1] * q[1])},
			}};
		}

		vec3 rotate(const vec3& point, const matrix& axis)
		{
			vec3 result{};
			for (auto row = 0; row < 3; row++)
			{
				for (auto column = 0; column < 3; column++)
				{
					result[column] += point[row] * axis[row][column];
				}
			}

			return result;
		}

		placement place(const placement& local, const placement& parent)
		{
			placement result{.origin = rotate(local.origin, parent.axis)};
			for (auto i = 0; i < 3; i++)
			{
				result.origin[i] += parent.origin[i];
				result.axis[i] = rotate(local.axis[i], parent.axis);
			}

			return result;
		}

		placement get_bone_placement(const XModel* model, const ScrString_t name)
		{
			const auto bone = name ? iw7::map::bone_index(model, to_string(name)) : -1;
			if (bone < 0)
			{
				return {};
			}

			const auto& mat = model->baseMat[bone];
			return {{mat.trans[0], mat.trans[1], mat.trans[2]}, get_quat_axis(mat.quat)};
		}
	}

	const DestructibleDef* find_def(const iw7::map_entities::entity& ent)
	{
		if (const auto* name = ent.get("destructibledef"))
		{
			if (const auto* def = iw7::find_asset<DestructibleDef>(ASSET_TYPE_DESTRUCTIBLEDEF, name->data()))
			{
				return def;
			}
		}

		constexpr std::string_view prefix = "destructibledef/";
		const auto* script = ent.get("script");
		return script && script->starts_with(prefix)
			? iw7::find_asset<DestructibleDef>(ASSET_TYPE_DESTRUCTIBLEDEF, script->data() + prefix.size()) : nullptr;
	}

	const destructible* find(const iw7::map_entities::entity& ent)
	{
		const auto* def = ent.is("classname", "script_model") ? find_def(ent) : nullptr;
		const auto* model = def ? get_loaded(def->model) : nullptr;
		if (!model || !model->name)
		{
			return nullptr;
		}

		const auto [entry, added] = objects.try_emplace(def);
		if (added)
		{
			entry->second = make(def, model);
		}

		return &entry->second;
	}

	std::vector<iw7::map_entities::entity> make_parts(const destructible& object, const iw7::map_entities::entity& ent)
	{
		const auto angles = read_vector(ent.get("angles"));
		const placement parent{read_vector(ent.get("origin")), get_axis(angles.data())};
		std::vector<iw7::map_entities::entity> result;
		for (const auto* part : object.parts)
		{
			const auto name = xmodel::use(part->model);
			if (name.empty())
			{
				continue;
			}

			const placement local{{part->trans[0], part->trans[1], part->trans[2]}, get_axis(part->rot)};
			const auto placed = place(place(local, get_bone_placement(object.model, part->boneName)), parent);
			float axis[3][3]{};
			for (auto row = 0; row < 3; row++)
			{
				std::ranges::copy(placed.axis[row], axis[row]);
			}

			float part_angles[3]{};
			AxisToAngles(axis, part_angles);
			auto& entity = result.emplace_back();
			entity.set("classname", "script_model");
			entity.set("targetname", part_name);
			entity.set("model", name);
			entity.set("origin", write_vector(placed.origin.data()));
			entity.set("angles", write_vector(part_angles));
		}

		return result;
	}

	std::vector<const destructible*> used()
	{
		std::vector<const destructible*> result;
		for (const auto& object : objects | std::views::values)
		{
			result.push_back(&object);
		}

		return result;
	}

	std::map<std::string, std::set<int>> get_bone_stages(const XModel* model)
	{
		if (!model_stages)
		{
			model_stages = get_model_stages();
		}

		const auto entry = model_stages->find(model->name);
		return entry == model_stages->end() ? bone_stages{} : entry->second;
	}

	void clear()
	{
		objects.clear();
		model_stages.reset();
	}
}
