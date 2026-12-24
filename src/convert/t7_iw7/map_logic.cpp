#include <std_include.hpp>
#include "include.hpp"
#include "map_logic.hpp"

#include "assets/sound.hpp"
#include "assets/xmodel.hpp"
#include "map_common.hpp"
#include "map_effects.hpp"

#include <utils/string.hpp>

namespace zonetool::t7
{
	namespace converter::iw7::map_logic
	{
		namespace
		{
			using map_entities::entity;

			constexpr auto stage_breaks_on_death = 0x10u;
			constexpr auto stage_has_children = 0x20u;

			const DestructibleDef* find_definition(const entity& e)
			{
				if (!e.is("classname", "script_model") || !e.is("targetname", "destructible"))
				{
					return nullptr;
				}

				const auto* name = e.get("destructibledef");
				if (!name)
				{
					constexpr std::string_view prefix = "destructibledef/";
					const auto* script = e.get("script");
					return script && script->starts_with(prefix) ? find_asset<DestructibleDef>(ASSET_TYPE_DESTRUCTIBLEDEF, script->substr(prefix.size()).data()) : nullptr;
				}

				return find_asset<DestructibleDef>(ASSET_TYPE_DESTRUCTIBLEDEF, name->data());
			}

			std::map<std::string, const DestructibleDef*> find_definitions(const std::vector<entity>& ents)
			{
				std::map<std::string, const DestructibleDef*> definitions;
				for (const auto& e : ents)
				{
					if (const auto* definition = find_definition(e))
					{
						definitions.emplace(definition->name, definition);
					}
				}

				return definitions;
			}

			std::span<const DestructiblePiece> get_pieces(const DestructibleDef& definition)
			{
				return {definition.pieces, definition.pieces ? definition.pieceCount : 0u};
			}

			std::span<const DestructibleStage> get_stages(const DestructiblePiece& piece)
			{
				const auto end = std::ranges::find_if(piece.stages, [](const DestructibleStage& stage) { return !stage.showBone; });
				return {piece.stages, static_cast<std::size_t>(end - std::begin(piece.stages))};
			}

			const FxEffectDef* find_effect(const FxEffectDef* effect)
			{
				return effect && effect->name ? find_asset<FxEffectDef>(ASSET_TYPE_FX, effect->name) : nullptr;
			}

			const PhysPreset* find_preset(const PhysPreset* preset)
			{
				if (!preset || !preset->name)
				{
					return nullptr;
				}

				return preset->name[0] == ',' ? find_asset<PhysPreset>(ASSET_TYPE_PHYSPRESET, preset->name + 1) : preset;
			}

			std::string gsc_vector(const std::string& text)
			{
				float value[3]{};
				std::sscanf(text.data(), "%f %f %f", &value[0], &value[1], &value[2]);
				return std::format("( {:.1f}, {:.1f}, {:.1f} )", value[0], value[1], value[2]);
			}

			class definition_script
			{
			public:
				definition_script(const DestructibleDef& definition, const XModel* model, std::set<std::string>& effects)
					: definition_(definition), model_(model), effects_(effects)
				{
				}

				std::string make(const std::string& function)
				{
					std::string body;
					for (const auto& piece : get_pieces(this->definition_))
					{
						this->add_piece(piece, body);
					}

					std::string hidden;
					for (const auto& bone : this->hidden_)
					{
						if (this->visible_.contains(bone))
						{
							continue;
						}

						hidden += std::format("    def.hidden[def.hidden.size] = \"{}\";\n", bone);
					}

					std::string models;
					for (const auto& name : part_names(this->model_))
					{
						models += std::format("    def.models[def.models.size] = \"{}\";\n", name);
					}

					return std::format("\n{}()\n{{\n    def = spawnstruct();\n    def.pieces = [];\n    def.hidden = [];\n    def.models = [];\n{}{}{}    return def;\n}}\n",
						function, models, hidden, body);
				}

			private:
				std::string find_tag(const scr_string_t name) const
				{
					const auto* text = name ? SL_ConvertToString(name) : nullptr;
					return text && map::bone_index(this->model_, text) >= 0 ? text : "";
				}

				std::set<std::string> find_bones(const DestructibleStage& stage) const
				{
					std::set<std::string> bones{this->find_tag(stage.showBone)};
					for (const auto bone : stage.cosmeticBones)
					{
						bones.insert(this->find_tag(bone));
					}

					bones.erase("");
					return bones;
				}

				static void add_list(const std::string_view list, const std::set<std::string>& from, const std::set<std::string>& to, std::string& script)
				{
					for (const auto& bone : to)
					{
						if (!from.contains(bone))
						{
							script += std::format("    stage.{}[stage.{}.size] = \"{}\";\n", list, list, bone);
						}
					}
				}

				void add_effect(const std::string_view field, const FxEffectDef* effect, const scr_string_t tag, const DestructibleStage& stage, std::string& script)
				{
					if (!effect)
					{
						return;
					}

					const auto bone = this->find_tag(tag);
					if (!find_effect(effect))
					{
						ZONETOOL_WARNING("destructible \"%s\": effect \"%s\" is not loaded", this->definition_.name, effect->name);
						return;
					}

					const auto shown = bone.empty() ? this->find_tag(stage.showBone) : bone;
					this->effects_.insert(effect->name);
					script += std::format("    stage.{} = \"{}\";\n    stage.{}_tag = \"{}\";\n", field, effect->name, field, shown.empty() ? "tag_origin" : shown);
				}

				void add_sound(const std::string_view field, const char* alias, const bool loop, std::string& script) const
				{
					if (const auto sound = alias && *alias ? sound::use(alias, loop) : std::nullopt)
					{
						script += std::format("    stage.{} = \"{}\";\n", field, sound->name);
					}
				}

				void add_piece(const DestructiblePiece& piece, std::string& script)
				{
					const auto parent = piece.parentPiece < this->definition_.pieceCount ? static_cast<int>(piece.parentPiece) : -1;
					script += std::format("    piece = destructible_piece( def, {}, {}, {:.3f} );\n", piece.health, parent, piece.parentDamage);
					script += std::format("    piece.bullet = {:.3f};\n    piece.explosive = {:.3f};\n    piece.melee = {:.3f};\n    piece.impact = {:.3f};\n", piece.bulletDamageScale,
						piece.explosiveDamageScale, piece.meleeDamageScale, piece.impactDamageScale);

					const auto stages = get_stages(piece);
					std::set<std::string> first;
					std::set<std::string> shown;
					for (const auto& stage : stages)
					{
						if (stage.flags & stage_has_children)
						{
							ZONETOOL_WARNING("destructible \"%s\": the child bones of \"%s\" stay as they are", this->definition_.name, this->find_tag(stage.showBone).data());
						}

						script += std::format("    stage = destructible_stage( piece, {:.3f}, {}, {:.3f} );\n", stage.breakHealth, stage.flags & stage_breaks_on_death ? 1 : 0, stage.maxTime);
						const auto bones = this->find_bones(stage);
						if (&stage == stages.data())
						{
							first = bones;
							this->visible_.insert(bones.begin(), bones.end());
						}
						else
						{
							add_list("hide", bones, shown, script);
							add_list("show", shown, bones, script);
							std::ranges::set_difference(bones, first, std::inserter(this->hidden_, this->hidden_.end()));
						}

						shown = bones;
						this->add_effect("effect", stage.effect, stage.effectTag, stage, script);
						this->add_effect("break_effect", stage.breakEffect, stage.breakEffectTag, stage, script);
						this->add_sound("break_sound", stage.breakSound, false, script);
						this->add_sound("loop_sound", stage.loopSound, true, script);
						if (stage.breakNotify && *stage.breakNotify)
						{
							script += std::format("    stage.event = \"{}\";\n", stage.breakNotify);
						}

						for (const auto* model : stage.spawnModels)
						{
							if (model && find_asset<XModel>(ASSET_TYPE_XMODEL, model->name))
							{
								script += std::format("    stage.parts[stage.parts.size] = \"{}\";\n", xmodel::iw7_name(model->name));
							}
						}
					}

					const auto bone = stages.empty() ? ""s : this->find_tag(stages.front().showBone);
					if (!bone.empty())
					{
						script += std::format("    piece.tag = \"{}\";\n", bone);
					}
				}

				const DestructibleDef& definition_;
				const XModel* model_;
				std::set<std::string>& effects_;
				std::set<std::string> hidden_;
				std::set<std::string> visible_;
			};

			// mp/_destructible.gsc and .csc of BO3, stages from the asset
			constexpr auto destructible_script = R"(
destructible_piece( def, health, parent, parent_damage )
{
    piece = spawnstruct();
    piece.health = health;
    piece.parent = parent;
    piece.parent_damage = parent_damage;
    piece.stages = [];
    def.pieces[def.pieces.size] = piece;
    return piece;
}

destructible_stage( piece, break_health, on_death, time )
{
    stage = spawnstruct();
    stage.break_health = break_health;
    stage.on_death = on_death;
    stage.time = time;
    stage.hide = [];
    stage.show = [];
    stage.parts = [];
    piece.stages[piece.stages.size] = stage;
    return stage;
}

destructible_think()
{
    def = level.destructible_defs[self.script_noteworthy];

    if ( !isdefined( def ) )
        return;

    self.piece_health = [];
    self.piece_stage = [];
    self.piece_effect = [];
    self.piece_effect_tag = [];
    self.effect_queue = [];
    self.car_dead = 0;
    self.body = [];
    self.body[0] = self;

    for ( i = 0; i < def.models.size; i++ )
    {
        part = spawn( "script_model", self.origin );
        part.angles = self.angles;
        part setmodel( def.models[i] );
        part linkto( self );
        part thread destructible_part( self, def );
        self.body[self.body.size] = part;
    }

    for ( i = 0; i < def.hidden.size; i++ )
        self destructible_hide( def.hidden[i] );

    self thread destructible_effects();

    for ( i = 0; i < def.pieces.size; i++ )
    {
        self.piece_health[i] = def.pieces[i].health;
        self.piece_stage[i] = 0;

        if ( def.pieces[i].stages.size )
            self destructible_enter_stage( i, def.pieces[i].stages[0] );
    }

    self setcandamage( 1 );

    for (;;)
    {
        self.health = 1000000;
        self waittill( "damage", damage, attacker, direction, point, type, model, tag, part );

        if ( isdefined( damage ) && damage > 0 )
            self destructible_hit( def, damage, attacker, type, tag, part );
    }
}

destructible_part( car, def )
{
    self setcandamage( 1 );

    for (;;)
    {
        self.health = 1000000;
        self waittill( "damage", damage, attacker, direction, point, type, model, tag, part );

        if ( isdefined( damage ) && damage > 0 && isdefined( type ) && !destructible_is_explosive( type ) )
            car destructible_hit( def, damage, attacker, type, tag, part );
    }
}

destructible_hide( bone )
{
    for ( i = 0; i < self.body.size; i++ )
        self.body[i] hidepart( bone );
}

destructible_show( bone )
{
    for ( i = 0; i < self.body.size; i++ )
        self.body[i] showpart( bone );
}

destructible_is_explosive( type )
{
    return type == "MOD_EXPLOSIVE" || type == "MOD_GRENADE" || type == "MOD_GRENADE_SPLASH" || type == "MOD_PROJECTILE" || type == "MOD_PROJECTILE_SPLASH";
}

destructible_hit( def, damage, attacker, type, tag, part )
{
    if ( !isdefined( type ) )
        type = "MOD_UNKNOWN";

    if ( destructible_is_explosive( type ) )
    {
        for ( i = 0; i < def.pieces.size; i++ )
        {
            if ( def.pieces[i].explosive > 0 )
                self destructible_damage( def, i, damage * def.pieces[i].explosive, attacker );
        }

        return;
    }

    index = destructible_find_piece( def, part );

    if ( index < 0 )
        index = destructible_find_piece( def, tag );

    if ( index < 0 )
        index = 0;

    piece = def.pieces[index];
    scale = piece.bullet;

    if ( type == "MOD_MELEE" )
        scale = piece.melee;
    else if ( type == "MOD_IMPACT" || type == "MOD_CRUSH" )
        scale = piece.impact;

    if ( scale > 0 )
        self destructible_damage( def, index, damage * scale, attacker );
}

destructible_find_piece( def, bone )
{
    if ( !isdefined( bone ) || bone == "" )
        return -1;

    for ( i = 0; i < def.pieces.size; i++ )
    {
        if ( isdefined( def.pieces[i].tag ) && tolower( def.pieces[i].tag ) == tolower( bone ) )
            return i;
    }

    return -1;
}

destructible_damage( def, index, damage, attacker )
{
    self.piece_health[index] -= damage;
    self destructible_update( def, index, attacker );

    for ( i = 0; i < def.pieces.size; i++ )
    {
        if ( i != index && def.pieces[i].parent == index && def.pieces[i].parent_damage > 0 )
            self destructible_damage( def, i, damage * def.pieces[i].parent_damage, attacker );
    }
}

destructible_update( def, index, attacker )
{
    piece = def.pieces[index];

    while ( self.piece_stage[index] + 1 < piece.stages.size )
    {
        stage = piece.stages[self.piece_stage[index]];
        next = piece.stages[self.piece_stage[index] + 1];

        if ( self.piece_health[index] > piece.health * stage.break_health )
            return;

        if ( next.on_death && !self.car_dead )
            return;

        self.piece_stage[index]++;
        self destructible_break( index, stage, attacker );
        self destructible_enter_stage( index, next );

        if ( next.time > 0 )
            self thread destructible_timeout( def, index, next, attacker );
    }
}

destructible_timeout( def, index, stage, attacker )
{
    number = self.piece_stage[index];
    wait( stage.time );

    if ( self.piece_stage[index] != number )
        return;

    self.piece_health[index] = def.pieces[index].health * stage.break_health;
    self destructible_update( def, index, attacker );
}

destructible_enter_stage( index, stage )
{
    for ( i = 0; i < stage.hide.size; i++ )
        self destructible_hide( stage.hide[i] );

    for ( i = 0; i < stage.show.size; i++ )
        self destructible_show( stage.show[i] );

    if ( isdefined( stage.effect ) )
        self destructible_effect( index, stage.effect, stage.effect_tag );

    if ( isdefined( stage.loop_sound ) )
    {
        self.loop_piece = index;
        self playloopsound( stage.loop_sound );
    }
    else if ( isdefined( self.loop_piece ) && self.loop_piece == index )
    {
        self.loop_piece = undefined;
        self stoploopsound();
    }
}

destructible_break( index, stage, attacker )
{
    if ( isdefined( self.piece_effect[index] ) )
    {
        stopfxontag( level._effect[self.piece_effect[index]], self, self.piece_effect_tag[index] );
        self.piece_effect[index] = undefined;
    }

    if ( isdefined( stage.break_effect ) )
        self destructible_effect( index, stage.break_effect, stage.break_effect_tag );

    if ( isdefined( stage.break_sound ) )
        self playsound( stage.break_sound );

    for ( i = 0; i < stage.parts.size; i++ )
        self thread destructible_throw( stage.parts[i] );

    if ( !isdefined( stage.event ) )
        return;

    if ( stage.event == "destructible_car_fire" )
        self thread destructible_fire( attacker );
    else if ( stage.event == "destructible_car_explosion" || stage.event == "explode" )
        self thread destructible_explosion( attacker );
}

destructible_effect( index, effect, tag )
{
    self.piece_effect[index] = effect;
    self.piece_effect_tag[index] = tag;
    entry = spawnstruct();
    entry.effect = effect;
    entry.tag = tag;
    entry.index = index;
    self.effect_queue[self.effect_queue.size] = entry;
    self notify( "destructible_effect" );
}

destructible_effects()
{
    for (;;)
    {
        while ( self.effect_queue.size == 0 )
            self waittill( "destructible_effect" );

        queue = self.effect_queue;
        self.effect_queue = [];

        for ( i = 0; i < queue.size; i++ )
        {
            if ( i > 0 && i % 3 == 0 )
                wait 0.05;

            if ( isdefined( self.piece_effect[queue[i].index] ) && self.piece_effect[queue[i].index] == queue[i].effect )
                playfxontag( level._effect[queue[i].effect], self, queue[i].tag );
        }

        wait 0.05;
    }
}

destructible_throw( model )
{
    part = spawn( "script_model", self.origin + ( 0, 0, 40 ) );
    part.angles = self.angles;
    part setmodel( model );
    part notsolid();
    part movegravity( ( randomintrange( -150, 150 ), randomintrange( -150, 150 ), 250 ), 3 );
    part rotatevelocity( ( 360, 200, 0 ), 3 );
    wait 3;
    part delete();
}

destructible_fire( attacker )
{
    wait( randomintrange( 7, 10 ) );
    self thread destructible_explosion( attacker );
}

destructible_explosion( attacker )
{
    if ( self.car_dead )
        return;

    self.car_dead = 1;
    center = self.origin + ( 0, 0, 30 );
    waittillframeend;

    if ( isdefined( attacker ) )
        self radiusdamage( center, 256, 300, 75, attacker, "MOD_EXPLOSIVE" );
    else
        self radiusdamage( center, 256, 300, 75 );

    physicsexplosionsphere( center, 255, 254, 0.3 );
    playrumbleonposition( "grenade_rumble", self.origin );
    earthquake( 0.5, 0.5, self.origin, 800 );
    level notify( "map_explosion", self.origin );
    def = level.destructible_defs[self.script_noteworthy];

    for ( i = 0; i < def.pieces.size; i++ )
    {
        self.piece_health[i] = -1000000;
        self destructible_update( def, i, attacker );
    }
}
)";

			// audio_shared.csc of BO3; the volume of a bump follows the speed there, a server sound has no volume
			constexpr auto trigger_script = R"(
bump_sound()
{
    self.inside = [];

    for (;;)
    {
        self waittill( "trigger", player );
        id = player getentitynumber();

        if ( !isdefined( self.inside[id] ) )
            self thread bump_sound_player( player, id );
    }
}

bump_sound_player( player, id )
{
    self.inside[id] = 1;

    if ( length( player getvelocity() ) > 21 )
        playsoundatpos( self.origin, self.script_noteworthy );

    while ( isdefined( player ) && isalive( player ) && player istouching( self ) )
        wait 0.05;

    self.inside[id] = undefined;
}

step_sound()
{
    self.inside = [];

    for (;;)
    {
        self waittill( "trigger", player );
        id = player getentitynumber();

        if ( isplayer( player ) && !isdefined( self.inside[id] ) )
            self thread step_sound_player( player, id );
    }
}

step_sound_player( player, id )
{
    self.inside[id] = 1;
    last = player.origin;

    while ( isdefined( player ) && isalive( player ) && player istouching( self ) )
    {
        if ( player isonground() && distancesquared( player.origin, last ) > 5184 )
        {
            last = player.origin;
            playsoundatpos( last, self.script_noteworthy );
        }

        wait 0.05;
    }

    self.inside[id] = undefined;
}
)";

			constexpr auto rattle_script = R"(
rattle_sounds()
{
    level thread rattle_explosions();

    for (;;)
    {
        level waittill( "connected", player );
        player thread rattle_grenades();
    }
}

rattle_grenades()
{
    self endon( "disconnect" );

    for (;;)
    {
        self waittill( "grenade_fire", grenade );

        if ( isdefined( grenade ) )
            grenade thread rattle_grenade();
    }
}

rattle_grenade()
{
    self waittill( "explode", position );
    level notify( "map_explosion", position );
}

rattle_explosions()
{
    for (;;)
    {
        level waittill( "map_explosion", position );

        for ( i = 0; i < level.rattles.size; i++ )
        {
            if ( distancesquared( level.rattles[i].origin, position ) < 360000 )
                playsoundatpos( level.rattles[i].origin, level.rattles[i].alias );
        }

        played = 0;

        for ( i = 0; i < level.rattle_effects.size && played < 12; i++ )
        {
            point = level.rattle_effects[i];

            if ( distancesquared( point.origin, position ) < 65536 )
            {
                playfx( level._effect[point.effect], point.origin );
                played++;
            }
        }
    }
}

add_rattle_effect( effect, origin )
{
    point = spawnstruct();
    point.effect = effect;
    point.origin = origin;
    level.rattle_effects[level.rattle_effects.size] = point;
}

add_rattle( alias, origin )
{
    rattle = spawnstruct();
    rattle.alias = alias;
    rattle.origin = origin;
    level.rattles[level.rattles.size] = rattle;
}
)";
		}

		std::vector<const XModel*> models(const std::vector<entity>& ents)
		{
			std::vector<const XModel*> result;
			for (const auto* definition : find_definitions(ents) | std::views::values)
			{
				for (const auto& piece : get_pieces(*definition))
				{
					for (const auto& stage : get_stages(piece))
					{
						for (const auto* model : stage.spawnModels)
						{
							if (const auto* found = model ? find_asset<XModel>(ASSET_TYPE_XMODEL, model->name) : nullptr)
							{
								result.push_back(found);
							}
						}
					}
				}
			}

			return result;
		}

		std::vector<const XModel*> destructible_models(const std::vector<entity>& ents)
		{
			std::vector<const XModel*> result;
			for (const auto* definition : find_definitions(ents) | std::views::values)
			{
				const auto* model = definition->model && definition->model->name ? find_asset<XModel>(ASSET_TYPE_XMODEL, definition->model->name) : nullptr;
				if (model && std::ranges::find(result, model) == result.end())
				{
					result.push_back(model);
				}
			}

			return result;
		}

		std::vector<std::string> part_names(const XModel* model)
		{
			std::vector<std::string> result;
			const auto count = xmodel::part_count(model, max_model_surfaces);
			for (auto i = 1u; i < count; i++)
			{
				result.push_back(xmodel::iw7_name(std::format("{}_t7_part_{}_of_{}", model->name, i, count).data()));
			}

			return result;
		}

		std::set<std::string> effects(const std::vector<entity>& ents)
		{
			std::set<std::string> result;
			for (const auto* definition : find_definitions(ents) | std::views::values)
			{
				for (const auto& piece : get_pieces(*definition))
				{
					for (const auto& stage : get_stages(piece))
					{
						for (const auto* effect : {stage.effect, stage.breakEffect})
						{
							if (find_effect(effect))
							{
								result.insert(effect->name);
							}
						}
					}
				}
			}

			for (const auto* point : map::rattle_points())
			{
				if (find_effect(point->rattleFx))
				{
					result.insert(point->rattleFx->name);
				}
			}

			for (const auto* prop : map::placed_dynents().props)
			{
				if (find_effect(prop->destroyFx))
				{
					result.insert(prop->destroyFx->name);
				}
			}

			return result;
		}

		void convert_entities(std::vector<entity>& ents)
		{
			auto destructibles = 0u, bumps = 0u, steps = 0u, silent = 0u;
			std::erase_if(ents, [&](entity& e)
			{
				if (const auto* definition = find_definition(e))
				{
					e.set("targetname", "map_destructible");
					e.set("script_noteworthy", definition->name);
					destructibles++;
					return false;
				}

				const auto bump = e.is("targetname", "audio_bump_trigger");
				if (!bump && !e.is("targetname", "audio_step_trigger"))
				{
					return false;
				}

				const auto* alias = e.get(bump ? "script_sound" : "script_label");
				const auto sound = alias && !alias->empty() ? sound::use(bump ? *alias : *alias + "_npc", false) : std::nullopt;
				if (!sound)
				{
					silent++;
					return true;
				}

				(bump ? bumps : steps)++;
				e.set("script_noteworthy", sound->name);
				e.erase("spawnflags"); // client side in BO3
				return false;
			});
			ZONETOOL_INFO("map logic: %u destructibles, %u bump and %u step sound triggers, %u sound triggers without a sound left out", destructibles, bumps, steps, silent);
		}

		std::vector<std::string> dump_props(const std::string& map)
		{
			constexpr auto preset_mass_scale = 1000.0f;

			const auto props = map::placed_dynents().props;
			std::string table;
			auto physical = 0u, breakable = 0u, wrecks = 0u;
			for (auto i = 0u; i < props.size(); i++)
			{
				const auto& prop = *props[i];
				const auto preset = find_preset(prop.physPreset);
				if (!preset && prop.health <= 0)
				{
					continue;
				}

				const auto effect = find_effect(prop.destroyFx) ? map_effects::iw7_effect_name(prop.destroyFx->name) : std::string{};
				table += std::format("{},{},{},", map::reserved_dynents + i, preset ? 0 : prop.health, effect);
				if (preset)
				{
					table += std::format("{},{},{},{},{},{}\n", preset->name, preset->mass * preset_mass_scale, preset->bounce, preset->friction,
						preset->bulletForceScale, preset->explosiveForceScale);
				}
				else
				{
					table += ",,,,,\n";
				}

				(preset ? physical : breakable)++;
				wrecks += prop.destroyedxModel != nullptr;
			}

			ZONETOOL_INFO("map logic: %u of %zu props have physics, %u only break", physical, props.size(), breakable);
			if (wrecks)
			{
				ZONETOOL_WARNING("map logic: %u props change to a destroyed model in BO3, the prop table has no destroyed model", wrecks);
			}

			if (table.empty())
			{
				return {};
			}

			const auto name = std::format("maps/mp/{}_props.csv", map);
			filesystem::file file(name);
			file.open("wb");
			file.write(table.data(), table.size(), 1);
			file.close();
			return {"stringtable," + name};
		}

		level_script make_script(const std::vector<entity>& ents)
		{
			level_script result;
			auto index = 0;
			for (const auto& [name, definition] : find_definitions(ents))
			{
				const auto* model = definition->model && definition->model->name ? find_asset<XModel>(ASSET_TYPE_XMODEL, definition->model->name) : nullptr;
				if (!model)
				{
					ZONETOOL_WARNING("destructible \"%s\": its model is not loaded", name.data());
					continue;
				}

				const auto function = std::format("destructible_def_{}", index++);
				result.functions += definition_script(*definition, model, result.effects).make(function);
				result.main += std::format("    level.destructible_defs[\"{}\"] = {}();\n", name, function);
			}

			if (!result.main.empty())
			{
				result.main = "    level.destructible_defs = [];\n" + result.main;
				result.main += "    foreach ( ent in getentarray( \"map_destructible\", \"targetname\" ) )\n        ent thread destructible_think();\n";
				result.functions += destructible_script;
			}

			const auto has_target = [&](const std::string& name)
			{
				return std::ranges::any_of(ents, [&](const entity& e) { return e.is("targetname", name); });
			};
			if (has_target("audio_bump_trigger") || has_target("audio_step_trigger"))
			{
				result.main += "    foreach ( ent in getentarray( \"audio_bump_trigger\", \"targetname\" ) )\n        ent thread bump_sound();\n";
				result.main += "    foreach ( ent in getentarray( \"audio_step_trigger\", \"targetname\" ) )\n        ent thread step_sound();\n";
				result.functions += trigger_script;
			}

			std::string rattles;
			for (const auto& e : ents)
			{
				const auto* alias = e.get("script_sound");
				const auto* origin = e.get("origin");
				if (e.is("script_label", "sound_rattle") && alias && origin)
				{
					if (const auto sound = sound::use(*alias, false))
					{
						rattles += std::format("    add_rattle( \"{}\", {} );\n", sound->name, gsc_vector(*origin));
					}
				}
			}
			for (const auto* point : map::rattle_points())
			{
				if (find_effect(point->rattleFx))
				{
					const auto& origin = point->pose.origin;
					result.effects.insert(point->rattleFx->name);
					rattles += std::format("    add_rattle_effect( \"{}\", ( {:.1f}, {:.1f}, {:.1f} ) );\n", point->rattleFx->name, origin[0], origin[1], origin[2]);
				}
			}
			if (!rattles.empty())
			{
				result.main += "    level.rattles = [];\n    level.rattle_effects = [];\n    add_rattles();\n    level thread rattle_sounds();\n";
				result.functions += "\nadd_rattles()\n{\n" + rattles + "}\n";
				result.functions += rattle_script;
			}

			return result;
		}
	}
}
