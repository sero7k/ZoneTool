#include <std_include.hpp>
#include "../converter.hpp"
#include "destructibles.hpp"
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
		constexpr auto fire_notify = 0x0094B5F3BAD73031ull; // at half health of each car that burns
		constexpr auto explosion_notify = 0x5EB690639CE50EBAull;

		enum stage_flags
		{
			flag_break_on_entity_death = 0x10,
		};

		struct converted_vehicle
		{
			std::string model;
			std::string definition;
		};

		struct tagged_effect
		{
			std::string effect;
			scr_string_t tag;
		};

		std::unordered_map<std::string, converted_vehicle> converted_definitions;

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
					effects.emplace_back(std::move(effect), record.tag);
				}
			}

			return effects;
		}

		std::optional<XHash> find_sound(const DestructibleStage& stage)
		{
			for (const auto& record : get_records(stage))
			{
				if (record.name.value && record.name.value != fire_notify && record.name.value != explosion_notify && !db_find_asset(ASSET_TYPE_FX, xhash_name(record.name)) && !record.tag)
				{
					return record.name;
				}
			}

			return {};
		}

		class bone_table
		{
		public:
			bone_table(const XSkeleton* skeleton, const DestructibleDef& definition) : skeleton_(skeleton), base_(definition.pieces[0].stages[0].names[0])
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

		private:
			std::optional<std::uint32_t> get_parent(const std::uint32_t bone) const
			{
				const auto roots = this->skeleton_->numRootBones;
				return bone >= roots ? std::optional<std::uint32_t>(bone - this->skeleton_->parentList[bone - roots]) : std::nullopt;
			}

			void add(const scr_string_t name, const bool shown)
			{
				const std::span names(this->skeleton_->boneNames, xmodel::count_bones(this->skeleton_));
				const auto found = std::ranges::find(names, static_cast<std::uint32_t>(name));
				if (!name || found == names.end())
				{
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
			scr_string_t base_;
			std::uint32_t dead_;
			std::set<scr_string_t> shown_;
			std::map<scr_string_t, std::uint32_t> indexes_;
		};

		class definition_writer
		{
		public:
			definition_writer(const DestructibleDef& source, const bone_table& bones, const bool explodes) : source_(source), bones_(bones), explodes_(explodes)
			{
			}

			void write(const std::string& name, const std::string& model)
			{
				for (auto i = 0; i < this->source_.pieceCount; i++)
				{
					this->add_piece(this->source_.pieces[i], i == 0);
				}

				if (this->pieces_.size() + this->extra_.size() > max_pieces)
				{
					ZONETOOL_WARNING("destructible \"%s\": %zu effects do not fit", name.data(), this->pieces_.size() + this->extra_.size() - max_pieces);
					this->extra_.resize(max_pieces - this->pieces_.size());
				}

				this->pieces_.insert(this->pieces_.end(), this->extra_.begin(), this->extra_.end());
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
				piece.entityDamageScale = source.damageScales[4];
				piece.health = source.health;
				return piece;
			}

			void add_effect_piece(const DestructiblePiece& source, const std::uint32_t parent, const std::uint32_t stage_index, const tagged_effect& effect) // as in the stock cars
			{
				auto piece = this->make_piece(source);
				piece.parentPiece = static_cast<std::uint8_t>(parent);
				piece.parentDamage = 1.0f;
				piece.entityDamageScale = 1.0f;
				for (auto s = 0u; s < std::size(source.stages) && source.stages[s].names[0]; s++)
				{
					auto& stage = piece.stages[s];
					this->show(piece, stage.showBone, this->bones_.find(effect.tag));
					stage.breakHealth = source.stages[s].breakHealth;
					stage.maxTime = source.stages[s].maxTime;
				}

				piece.stages[stage_index].breakEffect = this->make_reference<target::FxEffectDef>(effect.effect);
				piece.stages[stage_index].breakEffectTag = this->get_name(this->bones_.find(effect.tag));
				this->extra_.push_back(piece);
			}

			void add_piece(const DestructiblePiece& source, const bool is_base)
			{
				const auto index = static_cast<std::uint32_t>(this->pieces_.size());
				auto& piece = this->pieces_.emplace_back(this->make_piece(source));
				for (auto s = 0u; s < std::size(source.stages) && source.stages[s].names[0]; s++)
				{
					const auto& from = source.stages[s];
					auto& to = piece.stages[s];
					const auto is_last = s + 1 == std::size(source.stages) || !source.stages[s + 1].names[0];
					to.breakHealth = from.breakHealth;
					to.maxTime = from.maxTime;
					to.flags = is_last ? flag_break_on_entity_death : 0;
					if (is_base && is_last && this->explodes_)
					{
						this->show(piece, to.showBone, this->bones_.get_dead_bone());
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

					const auto effects = find_effects(from);
					for (auto i = 0u; i < effects.size(); i++)
					{
						if (i)
						{
							this->add_effect_piece(source, index, s, effects[i]);
							continue;
						}

						to.breakEffect = this->make_reference<target::FxEffectDef>(effects[i].effect);
						to.breakEffectTag = this->get_name(this->bones_.find(effects[i].tag));
					}

					if (const auto sound = find_sound(from))
					{
						to.breakSound = this->allocator_.duplicate_string(material::find_stock_sound_name(*sound));
					}

					const auto records = get_records(from);
					if (std::ranges::contains(records, fire_notify, [](const DestructibleStageRecord& record) { return record.name.value; }))
					{
						to.breakNotify = "destructible_car_fire";
					}
					else if (this->explodes_ && std::ranges::contains(records, explosion_notify, [](const DestructibleStageRecord& record) { return record.name.value; }))
					{
						to.breakNotify = "destructible_car_explosion";
					}
				}
			}

			const DestructibleDef& source_;
			const bone_table& bones_;
			bool explodes_;
			utils::memory::allocator allocator_;
			std::vector<target::DestructiblePiece> pieces_;
			std::vector<target::DestructiblePiece> extra_;
		};

		const converted_vehicle* convert(const mapents::placed_vehicle& vehicle)
		{
			const auto* part = placed_models::find_vehicle_part(vehicle);
			const auto* definition = part ? resolve(ASSET_TYPE_DESTRUCTIBLEDEF, part->destructibleDef) : nullptr;
			const auto* model = part ? resolve(ASSET_TYPE_XMODEL, part->model) : nullptr;
			if (!definition || !definition->pieceCount || !model || vehicle.scale != 1.0f)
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
			const auto* wreck = resolve(ASSET_TYPE_XMODEL, definition->models[2]);
			const auto explodes = wreck != nullptr;
			if (!skeleton)
			{
				return nullptr;
			}

			const bone_table bones(skeleton, *definition);
			if (bones.bones.size() >= 0xFF)
			{
				ZONETOOL_WARNING("destructible \"%s\": %zu bones, the vehicle stays static", model_name.data(), bones.bones.size());
				return nullptr;
			}

			const xmodel::physical_options options{1.0f, bones.bones, bones.make_map(), wreck, bones.get_dead_bone()};
			if (!xmodel::dump_physical(model, model_name, options))
			{
				return nullptr;
			}

			const auto name = (explodes ? "veh_" : "dest_") + xhash_name(definition->name); // the stock script gives the car logic to veh_*
			definition_writer(*definition, bones, explodes).write(name, model_name);
			ZONETOOL_INFO("destructible \"%s\": %d pieces, %zu bones, health %d, %s", name.data(), definition->pieceCount, bones.bones.size(), definition->pieces[0].health,
				explodes ? "explodes" : "only its parts break");
			found->second = {model_name, name};
			return &found->second;
		}
	}

	bool dump(const mapents::placed_vehicle& vehicle)
	{
		return convert(vehicle) != nullptr;
	}

	std::vector<mapents::entity> make_entities(const EntityList* entities)
	{
		std::vector<mapents::entity> result;
		for (const auto& vehicle : mapents::find_destructible_vehicles(entities))
		{
			const auto* converted = convert(vehicle);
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

	std::vector<XHash> find_sounds(const EntityList* entities)
	{
		std::vector<XHash> sounds;
		for (const auto& vehicle : mapents::find_destructible_vehicles(entities))
		{
			const auto* part = placed_models::find_vehicle_part(vehicle);
			const auto* definition = part ? resolve(ASSET_TYPE_DESTRUCTIBLEDEF, part->destructibleDef) : nullptr;
			for (auto i = 0; definition && definition->pieces && i < definition->pieceCount; i++)
			{
				for (const auto& stage : definition->pieces[i].stages)
				{
					const auto sound = find_sound(stage);
					if (sound && !std::ranges::contains(sounds, sound->value, &XHash::value))
					{
						sounds.push_back(*sound);
					}
				}
			}
		}

		return sounds;
	}
}
