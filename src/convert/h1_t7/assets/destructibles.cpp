#include <std_include.hpp>
#include "destructibles.hpp"
#include "effects/repeat.hpp"
#include "scriptables.hpp"
#include "sound.hpp"
#include "xmodel.hpp"

namespace zonetool::h1::converter::t7::destructibles
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr auto hidden_bone = "tag_gone"; // without geometry
		constexpr auto dead_bone = "tag_dead";
		constexpr auto never = -1.0f; // below the last health, -1
		constexpr auto spare_health = 100u; // a broken part keeps it, an empty part shows its last stage

		enum stage_flags
		{
			flag_break_on_entity_death = 0x10,
		};

		std::span<const ScriptablePartDef> get_parts(const ScriptableDef* def)
		{
			return {def->parts, def->parts ? def->partCount : 0u};
		}

		std::span<const ScriptableStateDef> get_states(const ScriptablePartDef& part)
		{
			return {part.states, part.states ? part.stateCount : 0u};
		}

		std::span<const ScriptableEventDef> get_events(const ScriptableStateDef& state)
		{
			return {state.onEnterEvents, state.onEnterEvents ? state.onEnterEventCount : 0u};
		}

		const ScriptableEventDef* find_event(const ScriptableStateDef& state, const ScriptableEventType type)
		{
			const auto events = get_events(state);
			const auto found = std::ranges::find(events, type, &ScriptableEventDef::type);
			return found != events.end() ? &*found : nullptr;
		}

		std::string get_text(const scr_string_t text)
		{
			const auto* value = text ? SL_ConvertToString(text) : nullptr;
			return value ? value : "";
		}

		std::string get_sound(const ScriptableEventDef& event)
		{
			const auto* alias = event.type == SCRIPTABLE_EVENT_SOUND ? event.data.playSound.alias : nullptr;
			return !alias || !alias->aliasName ? "" : alias->aliasName + (alias->aliasName[0] == ',' ? 1 : 0);
		}

		bool takes_damage(const ScriptablePartDef& part) // doors and bumpers pass it on to the whole (0x140432100)
		{
			constexpr auto damage_kinds = SCRIPTABLE_DAMAGE_GENERIC | SCRIPTABLE_DAMAGE_SPLASH | SCRIPTABLE_DAMAGE_MELEE;
			const auto states = get_states(part);
			return states.size() > 1 && states.front().maxHealth && states.front().damageFlags & damage_kinds;
		}

		bool is_thrown_by_explosion(const ScriptablePartDef& part) // 0x14042E9F0
		{
			const auto states = get_states(part);
			return states.size() > 1 && find_event(states.back(), SCRIPTABLE_EVENT_PHYSICSLAUNCH);
		}

		bool is_piece(const ScriptableDef* def, const ScriptablePartDef& part)
		{
			return &part == def->parts || takes_damage(part) || is_thrown_by_explosion(part);
		}

		class bone_table
		{
		public:
			bone_table(const XModel* model, const ScriptableDef* def) : model_(model)
			{
				this->drawn_.emplace(0, 0);
				this->hit_.emplace(0, 0);
				for (const auto& part : get_parts(def))
				{
					if (is_piece(def, part))
					{
						this->add_part(part);
					}
				}

				this->bones.push_back({hidden_bone, nullptr});
				this->bones.push_back({dead_bone, nullptr});
			}

			std::uint32_t find(const std::string& name) const
			{
				const auto bone = std::ranges::find(this->bones, name, &xmodel::rig_bone::name);
				return bone != this->bones.end() ? static_cast<std::uint32_t>(bone - this->bones.begin() + 1) : 0;
			}

			target::scr_string_t get_name(const std::uint32_t bone) const
			{
				return static_cast<target::scr_string_t>(zonetool::SL_GetString(bone ? this->bones[bone - 1].name.data() : "tag_origin"));
			}

			std::vector<std::uint32_t> make_drawn_map() const
			{
				return this->make_map(this->drawn_);
			}

			std::vector<std::uint32_t> make_hit_map() const
			{
				return this->make_map(this->hit_);
			}

			std::vector<xmodel::rig_bone> bones;

		private:
			const XModel* model_;
			std::map<std::uint32_t, std::uint32_t> drawn_;
			std::map<std::uint32_t, std::uint32_t> hit_;

			std::optional<std::uint32_t> find_source(const std::string& name) const
			{
				for (auto i = 0u; !name.empty() && this->model_->boneNames && i < this->model_->numBones; i++)
				{
					if (get_text(this->model_->boneNames[i]) == name)
					{
						return i;
					}
				}

				return {};
			}

			std::uint32_t add(const std::string& name, const std::uint32_t source)
			{
				if (const auto known = this->find(name); known || !source)
				{
					return known;
				}

				this->bones.push_back({name, this->model_->baseMat ? &this->model_->baseMat[source] : nullptr});
				return static_cast<std::uint32_t>(this->bones.size());
			}

			void add_part(const ScriptablePartDef& part)
			{
				for (const auto& state : get_states(part))
				{
					if (const auto source = this->find_source(get_text(state.tagName)))
					{
						const auto bone = this->add(get_text(state.tagName), *source);
						this->drawn_.emplace(*source, bone);
						this->hit_.emplace(*source, takes_damage(part) ? bone : 0);
					}

					for (const auto& event : get_events(state))
					{
						const auto tag = event.type == SCRIPTABLE_EVENT_FX ? get_text(event.data.playFx.tagName) : "";
						if (const auto source = this->find_source(tag))
						{
							this->add(tag, *source);
						}
					}
				}
			}

			std::uint32_t find_parent(const std::uint32_t bone) const
			{
				return bone < this->model_->numRootBones || !this->model_->parentList ? 0 : bone - this->model_->parentList[bone - this->model_->numRootBones];
			}

			std::vector<std::uint32_t> make_map(const std::map<std::uint32_t, std::uint32_t>& parts) const // bones without a part of their own go with their parent
			{
				std::vector<std::uint32_t> map(this->model_->numBones);
				for (auto i = 0u; i < map.size(); i++)
				{
					auto bone = i;
					while (bone && !parts.contains(bone))
					{
						bone = this->find_parent(bone);
					}

					map[i] = parts.at(bone);
				}

				return map;
			}
		};

		class definition_writer
		{
		public:
			definition_writer(const ScriptableDef* source, const bone_table& bones) : source_(source), bones_(bones)
			{
			}

			void write(const std::string& name, const std::string& model)
			{
				for (const auto& part : get_parts(this->source_))
				{
					if (is_piece(this->source_, part))
					{
						this->add_piece(part);
					}
				}

				this->add_death_piece();
				auto* converted = this->allocator_.allocate<target::DestructibleDef>();
				converted->name = this->allocator_.duplicate_string(name);
				converted->model = this->make_reference<target::XModel>(model);
				converted->pieceCount = static_cast<std::uint32_t>(this->pieces_.size());
				converted->pieces = geometry::copy_array(this->pieces_, this->allocator_);
				write_asset(target::ASSET_TYPE_DESTRUCTIBLEDEF, converted, name);
			}

		private:
			const ScriptableDef* source_;
			const bone_table& bones_;
			utils::memory::allocator allocator_;
			std::vector<target::DestructiblePiece> pieces_;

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

			void show(target::DestructiblePiece& piece, const std::size_t stage, const std::uint32_t bone) const
			{
				piece.stages[stage].showBone = this->bones_.get_name(bone);
				piece.stageBones[bone / 32] |= static_cast<int>(0x80000000u >> bone % 32);
			}

			void set_effect(target::DestructibleStage& stage, const ScriptableEventFxDef& effect)
			{
				const auto* handle = effect.handle;
				const auto name = handle && handle->name ? effects::dump_repeated(handle->name, effect.loopTime) : "";
				if (name.empty())
				{
					return;
				}

				if (stage.breakEffect)
				{
					ZONETOOL_WARNING("destructible \"%s\": the effect \"%s\" has no place beside another one", this->source_->name, name.data());
					return;
				}

				add_run_time_asset(target::BGCACHE_CLIENT_FX, name);
				stage.breakEffect = this->make_reference<target::FxEffectDef>(name);
				stage.breakEffectTag = this->bones_.get_name(this->bones_.find(get_text(effect.tagName)));
			}

			void throw_model(target::DestructibleStage& stage, const XModel* model)
			{
				const auto name = model ? xmodel::dump_thrown(model) : "";
				const auto free = std::ranges::find(stage.spawnModels, nullptr);
				if (!name.empty() && free != std::end(stage.spawnModels))
				{
					add_run_time_asset(target::BGCACHE_XMODEL, name);
					*free = this->make_reference<target::XModel>(name);
				}
			}

			void enter(target::DestructibleStage& before, target::DestructibleStage& stage, const ScriptableStateDef& state) // BO3 acts when it leaves a stage (0x14235A510)
			{
				for (const auto& event : get_events(state))
				{
					const auto sound = get_sound(event);
					switch (event.type)
					{
					case SCRIPTABLE_EVENT_FX: this->set_effect(before, event.data.playFx); break;
					case SCRIPTABLE_EVENT_PHYSICSLAUNCH: this->throw_model(before, event.data.physicsLaunch.model); break;
					case SCRIPTABLE_EVENT_SOUND:
						if (sound::exists(sound))
						{
							(event.data.playSound.looping ? stage.loopSound : before.breakSound) = this->allocator_.duplicate_string(sound);
						}

						break;
					case SCRIPTABLE_EVENT_HEALTHDRAIN:
						if (const auto& drain = event.data.healthDrain; drain.amount)
						{
							stage.maxTime = static_cast<float>(state.maxHealth) / static_cast<float>(drain.amount) * static_cast<float>(drain.interval) * 0.001f;
						}

						break;
					case SCRIPTABLE_EVENT_ANIMATION: // TODO: the jump of the exploding car
					default: break;
					}
				}
			}

			void add_piece(const ScriptablePartDef& part)
			{
				const auto states = get_states(part);
				const auto is_whole = this->pieces_.empty();
				const auto is_hurt = takes_damage(part);
				const auto shown_count = is_hurt || is_whole ? states.size() : 1;
				auto health = is_whole ? 0u : spare_health;
				for (const auto& state : states.first(states.size() - 1))
				{
					health += is_hurt ? state.maxHealth : 0;
				}

				auto& piece = this->pieces_.emplace_back();
				const auto kinds = is_hurt ? states.front().damageFlags : 0;
				piece.parentPiece = 0xFF;
				piece.health = static_cast<std::int32_t>(health);
				piece.bulletDamageScale = piece.impactDamageScale = kinds & SCRIPTABLE_DAMAGE_GENERIC ? 1.0f : 0.0f;
				piece.explosiveDamageScale = kinds & SCRIPTABLE_DAMAGE_SPLASH ? 1.0f : 0.0f;
				piece.meleeDamageScale = kinds & SCRIPTABLE_DAMAGE_MELEE ? 1.0f : 0.0f;
				piece.entityDamageScale = is_whole ? 0.5f : 0.0f; // the script ends the entity after the last stage

				auto rest = health;
				for (std::size_t i = 0; i < shown_count; i++)
				{
					const auto& state = states[i];
					const auto is_last = i + 1 == states.size();
					rest -= is_hurt && !is_last ? state.maxHealth : 0;
					auto& stage = piece.stages[i];
					stage.breakHealth = is_last || !is_hurt ? 0.0f : (static_cast<float>(rest) + 0.5f) / static_cast<float>(health); // no health left counts as the next state
					const auto tag = get_text(state.tagName);
					this->show(piece, i, this->bones_.find(tag.empty() && !is_whole ? hidden_bone : tag));
					if (i)
					{
						this->enter(piece.stages[i - 1], stage, state);
					}
				}

				if (is_whole)
				{
					this->show(piece, shown_count - 1, this->bones_.find(dead_bone));
					piece.stages[shown_count - 1].breakHealth = never;
					std::ranges::for_each(std::span(piece.stages, shown_count - 1), [](target::DestructibleStage& stage) { stage.breakNotify = damage_event; });
					piece.stages[shown_count - 2].breakNotify = explosion_event;
					return;
				}

				if (shown_count < states.size())
				{
					this->enter(piece.stages[0], piece.stages[1], states.back());
				}

				this->add_dead_stage(piece, shown_count);
			}

			void add_dead_stage(target::DestructiblePiece& piece, const std::size_t stage) const
			{
				this->show(piece, stage, this->bones_.find(dead_bone));
				piece.stages[stage].breakHealth = never;
				piece.stages[stage].flags = flag_break_on_entity_death;
			}

			void add_death_piece() // clients show the wreck only after a piece changes its stage (0x14235D200)
			{
				constexpr auto entity_death_health = 9000; // the death takes 9999 (0x142379930)
				auto& piece = this->pieces_.emplace_back();
				piece.parentPiece = 0xFF;
				piece.health = entity_death_health;
				this->show(piece, 0, this->bones_.find(hidden_bone));
				this->add_dead_stage(piece, 1);
			}
		};

		const XModel* find_wreck(const ScriptableDef* def)
		{
			const auto* event = find_event(get_states(def->parts[0]).back(), SCRIPTABLE_EVENT_MODEL);
			return event && event->data.setModel.model ? xmodel::find_loaded(event->data.setModel.model) : nullptr;
		}

		blast find_blast(const ScriptableDef* def)
		{
			const auto* event = find_event(get_states(def->parts[0]).back(), SCRIPTABLE_EVENT_EXPLODE);
			return event ? blast{event->data.doExplosion.radius, event->data.doExplosion.damageMax, event->data.doExplosion.damageMin} : blast{};
		}

		bool fits(const ScriptableDef* def)
		{
			constexpr auto max_stages = std::extent_v<decltype(target::DestructiblePiece::stages)>;
			const auto parts = get_parts(def);
			return parts.size() < 64 && std::ranges::all_of(parts, [&](const ScriptablePartDef& part)
			{
				return !is_piece(def, part) || part.stateCount + (&part == def->parts ? 0u : 1u) <= max_stages;
			});
		}

		std::optional<converted> convert_definition(const ScriptableDef* def)
		{
			const auto* model = xmodel::find_loaded(def->baseModel);
			if (!fits(def))
			{
				ZONETOOL_WARNING("destructible \"%s\" has more states than BO3 holds, it stays whole", def->name);
				return {};
			}

			const bone_table bones(model, def);
			if (bones.bones.size() >= 0xFF)
			{
				ZONETOOL_WARNING("destructible \"%s\": %zu bones, it stays whole", def->name, bones.bones.size());
				return {};
			}

			const xmodel::rig rig{bones.bones, bones.make_drawn_map(), bones.make_hit_map(), find_wreck(def), bones.find(dead_bone)};
			const auto model_name = xmodel::dump_rigged(model, rig);
			if (model_name.empty())
			{
				return {};
			}

			const auto name = std::format("mwr_{}", def->name);
			definition_writer(def, bones).write(name, model_name);
			add_run_time_asset(target::BGCACHE_XMODEL, model_name);
			add_run_time_asset(target::BGCACHE_DESTRUCTIBLEDEF, name);
			ZONETOOL_INFO("destructible \"%s\": %zu parts, %zu bones, wreck \"%s\"", name.data(), get_parts(def).size(), bones.bones.size(), rig.wreck ? rig.wreck->name : "");
			return converted{name, model_name, find_blast(def)};
		}
	}

	bool can_be_destroyed(const ScriptableDef* def)
	{
		const auto parts = get_parts(def);
		if (!def->baseModel || parts.empty() || !takes_damage(parts.front()))
		{
			return false;
		}

		const auto& last = get_states(parts.front()).back();
		return find_event(last, SCRIPTABLE_EVENT_MODEL) || find_event(last, SCRIPTABLE_EVENT_EXPLODE);
	}

	const converted* convert(const ScriptableDef* def)
	{
		static std::map<std::string, std::optional<converted>> known;
		if (!can_be_destroyed(def))
		{
			return nullptr;
		}

		const auto [entry, added] = known.try_emplace(def->name);
		if (added)
		{
			entry->second = convert_definition(def);
		}

		return entry->second ? &*entry->second : nullptr;
	}

	std::vector<stage_sound> find_sounds(const map_source& map)
	{
		std::vector<stage_sound> sounds;
		for (const auto* def : scriptables::find_definitions(map))
		{
			for (const auto& state : get_parts(def) | std::views::transform(get_states) | std::views::join)
			{
				for (const auto& event : get_events(state))
				{
					if (const auto alias = get_sound(event); !alias.empty())
					{
						sounds.push_back({alias, event.data.playSound.looping});
					}
				}
			}
		}

		return sounds;
	}

	std::string make_script(const map_source& map)
	{
		std::string result;
		for (const auto* def : scriptables::find_definitions(map))
		{
			if (const auto* entry = convert(def))
			{
				const auto& explosion = entry->explosion;
				result += std::format("\n\tadd_blast( \"{}\", {}, {}, {} );", entry->definition, explosion.radius, explosion.most_damage, explosion.least_damage);
			}
		}

		return result;
	}
}
