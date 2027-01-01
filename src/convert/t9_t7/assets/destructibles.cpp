#include <std_include.hpp>
#include "../converter.hpp"
#include "destructibles.hpp"
#include "dynents.hpp"
#include "model_physics.hpp"
#include "placed_models.hpp"
#include "xanim.hpp"

namespace zonetool::t9::converter::t7::destructibles
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto max_pieces = 64u;
		constexpr auto dead_bone = "tag_dead";

		enum stage_flags
		{
			flag_break_on_entity_death = 0x10,
		};

		constexpr auto entity_death_health = 9000; // the entity death takes 9999 (sub_142379930)

		struct tagged_effect
		{
			std::string effect;
			scr_string_t tag;
		};

		std::unordered_map<std::string, converted_destructible> converted_definitions;

		template <typename T>
		const T* resolve(const XAssetType type, const T* asset)
		{
			const auto* loaded = asset ? static_cast<const T*>(db_find_asset(type, xhash_name(asset->name))) : nullptr;
			return loaded ? loaded : asset;
		}

		std::span<const DestructibleStageRecord> get_records(const DestructibleStage& stage)
		{
			return {stage.records, stage.records ? stage.recordCount : 0u};
		}

		std::vector<tagged_effect> find_effects(const DestructibleStage& stage)
		{
			std::vector<tagged_effect> effects;
			for (const auto& record : get_records(stage))
			{
				const auto* source = record.name.value ? static_cast<const FxEffectDef*>(db_find_asset(ASSET_TYPE_FX, xhash_name(record.name))) : nullptr;
				if (auto effect = source ? fx::dump(source) : std::string{}; !effect.empty())
				{
					effects.push_back({std::move(effect), record.tag});
				}
			}

			return effects;
		}

		const XModel* find_model(const DestructibleStageRecord& record)
		{
			return record.name.value ? static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, xhash_name(record.name))) : nullptr;
		}

		bool is_sound(const DestructibleStageRecord& record)
		{
			const auto name = xhash_name(record.name);
			return record.name.value && !record.tag && !db_find_asset(ASSET_TYPE_FX, name) && !db_find_asset(ASSET_TYPE_XANIM, name) && !find_model(record);
		}

		bool is_notify(const DestructibleStageRecord& record)
		{
			return !record.name.value && record.unknownC && !record.tag;
		}

		bool is_stock_loop(const XHash name)
		{
			const target::SndAliasList* list{};
			const auto* alias = material::find_stock_sound_alias(material::find_stock_sound_name(name), &list);
			return alias && alias->flags & target::SND_ALIAS_LOOPING;
		}

		std::set<scr_string_t> find_loop_kinds(const DestructibleDef& definition) // the kind names are encrypted, stock aliases of the same name tell the loops
		{
			std::set<scr_string_t> kinds;
			for (const auto& piece : std::span(definition.pieces, definition.pieceCount))
			{
				for (const auto& stage : piece.stages)
				{
					for (const auto& record : get_records(stage))
					{
						if (is_sound(record) && is_stock_loop(record.name))
						{
							kinds.insert(record.kind);
						}
					}
				}
			}

			return kinds;
		}

		std::optional<XHash> find_sound(const DestructibleStage& stage, const std::set<scr_string_t>& loop_kinds, const bool looping)
		{
			const auto records = get_records(stage);
			const auto found = std::ranges::find_if(records, [&](const DestructibleStageRecord& record) { return is_sound(record) && loop_kinds.contains(record.kind) == looping; });
			return found != records.end() ? std::optional(found->name) : std::nullopt;
		}

		class bone_table
		{
		public:
			bone_table(const XModel* model, const DestructibleDef& definition) : skeleton_(xmodel::find_skeleton(model)), parts_(xmodel::find_parts(model)), base_(definition.pieces[0].stages[0].names[0])
			{
				this->add(this->base_, true);
				for (const auto& piece : std::span(definition.pieces, definition.pieceCount))
				{
					for (const auto& stage : piece.stages)
					{
						std::ranges::for_each(stage.names, [&](const scr_string_t name) { this->add(name, true); });
						std::ranges::for_each(get_records(stage), [&](const DestructibleStageRecord& record) { this->add(record.tag, false); });
					}
				}

				this->dead_ = static_cast<std::uint32_t>(this->bones.size() + 1);
				this->bones.push_back({dead_bone, nullptr});
			}

			std::vector<std::uint32_t> make_map() const // geometry without a stage of its own goes with the body
			{
				std::vector<std::uint32_t> map(xmodel::count_bones(this->skeleton_), this->find(this->base_));
				for (auto i = 0u; i < map.size(); i++)
				{
					for (std::optional<std::uint32_t> bone = i; bone; bone = this->get_parent(*bone))
					{
						if (const auto name = static_cast<scr_string_t>(this->skeleton_->boneNames[*bone]); this->shown_.contains(name))
						{
							map[i] = this->find(name);
							break;
						}
					}
				}

				return map;
			}

			std::uint32_t find(const scr_string_t name) const
			{
				const auto found = this->indexes_.find(name);
				return found != this->indexes_.end() ? found->second : 0;
			}

			std::uint32_t get_dead_bone() const
			{
				return this->dead_;
			}

			std::vector<xmodel::kept_bone> bones;
			std::map<std::uint32_t, std::uint32_t> attached_bones;

		private:
			void add_attached(const scr_string_t name) // damaged pieces can be a model of their own
			{
				for (const auto& part : this->parts_ | std::views::drop(1))
				{
					const auto* skeleton = xmodel::find_skeleton(part.model);
					const std::span names(skeleton ? skeleton->boneNames : nullptr, skeleton && skeleton->boneNames && skeleton->baseMat ? xmodel::count_bones(skeleton) : 0u);
					const auto found = std::ranges::find(names, static_cast<std::uint32_t>(name));
					if (found == names.end())
					{
						continue;
					}

					auto& rest = this->rests_.emplace_back(reinterpret_cast<const DObjAnimMat&>(skeleton->baseMat[found - names.begin()]));
					const auto rotation = DirectX::XMLoadFloat4(&part.rotation);
					DirectX::XMFLOAT3 offset{};
					DirectX::XMStoreFloat3(&offset, DirectX::XMVector3Rotate(DirectX::XMVectorSet(rest.trans[0], rest.trans[1], rest.trans[2], 0.0f), rotation));
					rest.trans[0] = part.origin[0] + offset.x;
					rest.trans[1] = part.origin[1] + offset.y;
					rest.trans[2] = part.origin[2] + offset.z;
					auto* quat = reinterpret_cast<DirectX::XMFLOAT4*>(rest.quat);
					DirectX::XMStoreFloat4(quat, DirectX::XMQuaternionMultiply(DirectX::XMLoadFloat4(quat), rotation));

					const auto index = static_cast<std::uint32_t>(this->bones.size() + 1);
					this->indexes_.emplace(name, index);
					this->attached_bones.emplace(static_cast<std::uint32_t>(name), index);
					this->bones.push_back({xanim::get_bone_name(name), &rest});
					return;
				}
			}

			std::optional<std::uint32_t> get_parent(const std::uint32_t bone) const
			{
				return xmodel::get_parent(this->skeleton_, bone);
			}

			void add(const scr_string_t name, const bool shown)
			{
				const std::span names(this->skeleton_->boneNames, xmodel::count_bones(this->skeleton_));
				const auto found = std::ranges::find(names, static_cast<std::uint32_t>(name));
				if (!name || found == names.end())
				{
					if (name && shown && !this->indexes_.contains(name))
					{
						this->add_attached(name);
					}

					return;
				}

				if (shown)
				{
					this->shown_.insert(name);
				}

				if (this->indexes_.try_emplace(name, static_cast<std::uint32_t>(this->bones.size() + 1)).second)
				{
					this->bones.push_back({xanim::get_bone_name(name), reinterpret_cast<const DObjAnimMat*>(&this->skeleton_->baseMat[found - names.begin()])});
				}
			}

			const XSkeleton* skeleton_;
			std::vector<xmodel::model_part> parts_;
			std::deque<DObjAnimMat> rests_;
			scr_string_t base_;
			std::uint32_t dead_;
			std::set<scr_string_t> shown_;
			std::map<scr_string_t, std::uint32_t> indexes_;
		};

		class definition_writer
		{
		public:
			definition_writer(const DestructibleDef& source, const bone_table& bones, const bool explodes) : source_(source), bones_(bones), loop_kinds_(find_loop_kinds(source)), explodes_(explodes)
			{
			}

			void write(const std::string& name, const std::string& model)
			{
				for (auto i = 0; i < this->source_.pieceCount; i++)
				{
					this->add_piece(this->source_.pieces[i], i == 0);
				}

				const auto max_effects = max_pieces - this->pieces_.size() - this->explodes_;
				if (this->extra_.size() > max_effects)
				{
					ZONETOOL_WARNING("destructible \"%s\": %zu effects do not fit", name.data(), this->extra_.size() - max_effects);
					this->extra_.resize(max_effects);
				}

				this->pieces_.insert(this->pieces_.end(), this->extra_.begin(), this->extra_.end());
				if (this->explodes_)
				{
					this->add_death_piece(0);
				}

				auto* converted = this->allocator_.allocate<target::DestructibleDef>();
				converted->name = this->allocator_.duplicate_string(name);
				converted->model = this->make_reference<target::XModel>(model);
				converted->pieceCount = static_cast<std::uint32_t>(this->pieces_.size());
				converted->pieces = this->allocator_.allocate_array<target::DestructiblePiece>(this->pieces_.size());
				std::ranges::copy(this->pieces_, converted->pieces);
				write_asset(target::ASSET_TYPE_DESTRUCTIBLEDEF, converted, name);
			}

		private:
			template <typename T>
			T* make_reference(const std::string& name)
			{
				if (name.empty())
				{
					return nullptr;
				}

				auto* reference = this->allocator_.allocate<T>();
				reference->name = this->allocator_.duplicate_string(name);
				return reference;
			}

			target::scr_string_t get_name(const std::uint32_t bone) const
			{
				return static_cast<target::scr_string_t>(zonetool::SL_GetString(bone ? this->bones_.bones[bone - 1].name.data() : "tag_origin"));
			}

			std::uint32_t find_tag(const DestructiblePiece& source, const scr_string_t tag) const // the tags of cracked glass are not in every model
			{
				const auto bone = this->bones_.find(tag);
				return bone ? bone : this->bones_.find(source.stages[0].names[0]);
			}

			const char* make_sound(const DestructibleStage& stage, const bool looping)
			{
				const auto sound = find_sound(stage, this->loop_kinds_, looping);
				return sound ? this->allocator_.duplicate_string(material::find_stock_sound_name(*sound)) : nullptr;
			}

			void add_spawn_models(target::DestructibleStage& converted, const DestructibleStage& source)
			{
				auto count = 0u;
				for (const auto& record : get_records(source))
				{
					const auto* model = find_model(record);
					if (!model || count >= std::size(converted.spawnModels))
					{
						continue;
					}

					if (const auto name = dynents::dump_thrown_model(model, source.physPreset); !name.empty())
					{
						converted.spawnModels[count++] = this->make_reference<target::XModel>(name);
						continue;
					}

					ZONETOOL_WARNING("destructible: part \"%s\" has no physics preset, it does not fly off", xhash_name(model->name).data());
				}
			}

			void show(target::DestructiblePiece& piece, target::scr_string_t& field, const std::uint32_t bone) const
			{
				field = this->get_name(bone);
				piece.stageBones[bone / 32] |= static_cast<int>(0x80000000u >> bone % 32);
			}

			target::DestructiblePiece make_piece(const DestructiblePiece& source) const
			{
				target::DestructiblePiece piece{};
				piece.parentPiece = source.parentPiece;
				piece.bulletDamageScale = source.damageScales[0];
				piece.explosiveDamageScale = source.damageScales[1];
				piece.meleeDamageScale = source.damageScales[2];
				piece.impactDamageScale = source.damageScales[3];
				piece.entityDamageScale = source.damageScales[4] * (this->explodes_ ? 0.5f : 1.0f); // no wreck if a bullet kills the entity (sub_14235C8B0)
				piece.health = source.health;
				return piece;
			}

			void add_effect_piece(const DestructiblePiece& source, const std::uint32_t parent, const std::uint32_t stage_index, const tagged_effect& effect) // as in the stock cars
			{
				target::DestructiblePiece piece{};
				piece.health = source.health;
				piece.parentPiece = static_cast<std::uint8_t>(parent);
				piece.parentDamage = 1.0f;
				const auto is_final = source.stages[stage_index].breakHealth <= 0.0f; // the next stage change stops the effect (sub_14235A510)
				for (auto s = 0u; s < std::size(source.stages) && source.stages[s].names[0]; s++)
				{
					auto& stage = piece.stages[s];
					this->show(piece, stage.showBone, this->find_tag(source, effect.tag));
					stage.breakHealth = source.stages[s].breakHealth;
					stage.maxTime = source.stages[s].maxTime;
					if (is_final && s > stage_index)
					{
						stage.breakHealth = -0.01f;
						break;
					}
				}

				piece.stages[stage_index].breakEffect = this->make_reference<target::FxEffectDef>(effect.effect);
				piece.stages[stage_index].breakEffectTag = this->get_name(this->find_tag(source, effect.tag));
				this->extra_.push_back(piece);
			}

			void add_death_piece(const std::uint32_t bone) // clients show the wreck only after a piece changes its stage (sub_14235D200)
			{
				auto& piece = this->pieces_.emplace_back();
				piece.parentPiece = 0xFF;
				piece.health = entity_death_health;
				this->show(piece, piece.stages[0].showBone, bone);
				this->show(piece, piece.stages[1].showBone, this->bones_.get_dead_bone());
				piece.stages[0].maxTime = -1.0f;
				piece.stages[1].maxTime = -1.0f;
				piece.stages[1].breakHealth = -0.01f;
				piece.stages[1].flags = flag_break_on_entity_death;
			}

			static std::uint32_t find_effect_stage(const DestructiblePiece& source, const std::uint32_t stage) // stages below zero health are skipped (sub_14235CAB0)
			{
				const auto death = std::ranges::find_if(source.stages, [](const DestructibleStage& candidate) { return candidate.breakHealth <= 0.0f; });
				return std::min(stage, static_cast<std::uint32_t>(death - std::begin(source.stages)));
			}

			void add_piece(const DestructiblePiece& source, const bool is_base)
			{
				if (this->explodes_ && source.stages[0].names[0] && !source.stages[1].names[0]) // breaks only with the car
				{
					this->add_death_piece(this->bones_.find(source.stages[0].names[0]));
					return;
				}

				const auto index = static_cast<std::uint32_t>(this->pieces_.size());
				auto& piece = this->pieces_.emplace_back(this->make_piece(source));
				for (auto s = 0u; s < std::size(source.stages) && source.stages[s].names[0]; s++)
				{
					const auto& from = source.stages[s];
					auto& to = piece.stages[s];
					const auto is_last = s + 1 == std::size(source.stages) || !source.stages[s + 1].names[0];
					to.breakHealth = from.breakHealth;
					to.maxTime = from.maxTime;
					to.flags = is_last && this->explodes_ ? flag_break_on_entity_death : 0;
					if (is_last && this->explodes_) // the wreck replaces every piece
					{
						this->show(piece, to.showBone, this->bones_.get_dead_bone());
						to.loopSound = is_base && s ? piece.stages[s - 1].loopSound : nullptr;
						continue;
					}

					this->show(piece, to.showBone, this->bones_.find(from.names[0]));
					for (auto i = 0u; i < std::size(to.cosmeticBones); i++)
					{
						if (const auto bone = this->bones_.find(from.names[i + 1]))
						{
							this->show(piece, to.cosmeticBones[i], bone);
						}
					}

					const auto effect_stage = is_base && this->explodes_ ? find_effect_stage(source, s) : s;
					auto& effect_target = piece.stages[effect_stage];
					for (const auto& effect : find_effects(from))
					{
						if (effect_target.breakEffect || (is_base && this->explodes_ && from.breakHealth <= 0.0f))
						{
							this->add_effect_piece(source, index, effect_stage, effect);
							continue;
						}

						effect_target.breakEffect = this->make_reference<target::FxEffectDef>(effect.effect);
						effect_target.breakEffectTag = this->get_name(this->find_tag(source, effect.tag));
					}

					to.breakSound = this->make_sound(from, false);
					to.loopSound = this->make_sound(from, true);
					this->add_spawn_models(to, from);
					if (is_base && this->explodes_ && std::ranges::any_of(get_records(from), is_notify))
					{
						to.breakNotify = from.breakHealth > 0.0f ? "destructible_car_fire" : "destructible_car_explosion";
					}
				}
			}

			const DestructibleDef& source_;
			const bone_table& bones_;
			std::set<scr_string_t> loop_kinds_;
			bool explodes_;
			utils::memory::allocator allocator_;
			std::vector<target::DestructiblePiece> pieces_;
			std::vector<target::DestructiblePiece> extra_;
		};

		source_destructible find_source(const mapents::placed_vehicle& vehicle)
		{
			const auto* part = placed_models::find_vehicle_part(vehicle);
			return part ? source_destructible{resolve(ASSET_TYPE_XMODEL, part->model), resolve(ASSET_TYPE_DESTRUCTIBLEDEF, part->destructibleDef), vehicle.scale,
				placed_models::find_vehicle_wreck(vehicle), placed_models::find_vehicle_plates(vehicle)} : source_destructible{};
		}

		source_destructible find_source(const mapents::destructible_prop& prop)
		{
			return {placed_models::find_prop_model(prop), static_cast<const DestructibleDef*>(db_find_asset(ASSET_TYPE_DESTRUCTIBLEDEF, xhash_name(xhash(prop.definition)))), prop.scale, nullptr, {}};
		}

		const converted_destructible* convert(const source_destructible& source)
		{
			const auto& [model, definition, scale, vehicle_wreck, plates] = source;
			if (!definition || !definition->pieceCount || !definition->pieces || !model || scale != 1.0f)
			{
				return nullptr;
			}

			const auto model_name = xhash_name(model->name) + "_dest";
			const auto [found, added] = converted_definitions.try_emplace(model_name);
			if (!added)
			{
				return found->second.model.empty() ? nullptr : &found->second;
			}

			const auto* skeleton = xmodel::find_skeleton(model);
			const auto* default_wreck = resolve(ASSET_TYPE_XMODEL, definition->models[2]);
			const auto explodes = default_wreck != nullptr;
			const auto* painted_wreck = explodes ? vehicle_wreck : nullptr;
			const auto* wreck = painted_wreck ? painted_wreck : default_wreck;
			if (!skeleton)
			{
				return nullptr;
			}

			const bone_table bones(model, *definition);
			if (bones.bones.size() >= 0xFF)
			{
				ZONETOOL_WARNING("destructible \"%s\": %zu bones, the model stays static", model_name.data(), bones.bones.size());
				return nullptr;
			}

			const xmodel::physical_options options{1.0f, bones.bones, bones.make_map(), wreck, bones.get_dead_bone(), plates,
				painted_wreck ? xmodel::find_attachments(default_wreck) : std::vector<xmodel::attached_model>{}, {}, bones.attached_bones}; // a match, the painted van wreck has no wheels of its own
			if (!xmodel::dump_physical(model, model_name, options))
			{
				return nullptr;
			}

			const auto name = (explodes ? "veh_" : "dest_") + xhash_name(model->name); // the stock script gives the car logic to veh_*
			definition_writer(*definition, bones, explodes).write(name, model_name);
			ZONETOOL_INFO("destructible \"%s\": %d pieces, %zu bones, health %d, %s", name.data(), definition->pieceCount, bones.bones.size(), definition->pieces[0].health,
				explodes ? "explodes" : "only its parts break");
			found->second = {model_name, name};
			return &found->second;
		}
	}

	bool dump(const mapents::placed_vehicle& vehicle)
	{
		return convert(find_source(vehicle)) != nullptr;
	}

	const converted_destructible* convert_prop(const mapents::destructible_prop& prop)
	{
		return convert(find_source(prop));
	}

	std::vector<mapents::entity> make_entities(const EntityList* entities)
	{
		std::vector<mapents::entity> result;
		for (const auto& vehicle : mapents::find_destructible_vehicles(entities))
		{
			const auto* converted = convert(find_source(vehicle));
			if (!converted)
			{
				continue;
			}

			result.push_back({
				{"classname", "script_model"},
				{"targetname", "destructible"},
				{"model", converted->model},
				{"destructibledef", converted->definition},
				{"origin", std::format("{} {} {}", vehicle.origin[0], vehicle.origin[1], vehicle.origin[2])},
				{"angles", std::format("{} {} {}", vehicle.angles[0], vehicle.angles[1], vehicle.angles[2])},
			});
		}

		return result;
	}

	std::vector<stage_sound> find_sounds(const EntityList* entities)
	{
		std::vector<const DestructibleDef*> definitions;
		for (const auto& vehicle : mapents::find_destructible_vehicles(entities))
		{
			definitions.push_back(find_source(vehicle).definition);
		}

		for (const auto& prop : mapents::find_destructible_props(entities))
		{
			definitions.push_back(find_source(prop).definition);
		}

		std::vector<stage_sound> sounds;
		for (const auto* definition : definitions)
		{
			if (!definition || !definition->pieces)
			{
				continue;
			}

			const auto loop_kinds = find_loop_kinds(*definition);
			for (const auto& piece : std::span(definition->pieces, definition->pieceCount))
			{
				for (const auto& stage : piece.stages)
				{
					for (const auto looping : {false, true})
					{
						const auto sound = find_sound(stage, loop_kinds, looping);
						if (sound && std::ranges::none_of(sounds, [&](const stage_sound& known) { return known.name.value == sound->value; }))
						{
							sounds.push_back({*sound, looping});
						}
					}
				}
			}
		}

		return sounds;
	}
}
