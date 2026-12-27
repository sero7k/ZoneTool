#include <std_include.hpp>
#include "destructible_script.hpp"
#include "../effects.hpp"
#include "../sound.hpp"
#include "../xmodel.hpp"
#include "../mapents/destructibles.hpp"

namespace zonetool::t7::converter::h1::scripts::destructible_script
{
	namespace
	{
		using mapents::destructibles::destructible;

		constexpr auto functions = R"(
new_destructible( model, hidden )
{
    level.destructible_defs[model] = spawnstruct();
    level.destructible_defs[model].hidden = strtok( hidden, " " );
    level.destructible_defs[model].damaged = [];
    level.destructible_defs[model].dead = [];
    level.destructible_defs[model].pieces = [];
    return level.destructible_defs[model];
}

make_part( model, tag )
{
    part = spawnstruct();
    part.model = model;
    part.tag = tag;
    return part;
}

add_piece( parent, parent_share, health, bullet_scale, explosive_scale, melee_scale )
{
    piece = spawnstruct();
    piece.parent = parent;
    piece.parent_share = parent_share;
    piece.health = health;
    piece.bullet_scale = bullet_scale;
    piece.explosive_scale = explosive_scale;
    piece.melee_scale = melee_scale;
    piece.stages = [];
    piece.last_bones = [];
    self.pieces[self.pieces.size] = piece;
    return piece;
}

add_stage( bones, end_health, flags, effect, effect_tag, effect_sound, effect_time, sound, loop_sound, event )
{
    stage = spawnstruct();
    stage.bones = strtok( bones, " " );
    stage.end_health = end_health;
    stage.flags = flags;
    stage.effect = effect;
    stage.effect_tag = effect_tag;
    stage.effect_sound = effect_sound;
    stage.effect_time = effect_time;
    stage.sound = sound;
    stage.loop_sound = loop_sound;
    stage.event = event;
    self.stages[self.stages.size] = stage;
}

start()
{
    def = level.destructible_defs[self.model];

    if ( !isdefined( def ) )
        return;

    self.destructible_def = def;
    self.piece_health = [];
    self.piece_stage = [];

    for ( i = 0; i < def.pieces.size; i++ )
    {
        self.piece_health[i] = def.pieces[i].health;
        self.piece_stage[i] = 0;
    }

    foreach ( part in def.damaged )
        self attach( part.model, part.tag, 1 );

    foreach ( bone in def.hidden )
        self hidepart( bone );

    self setcandamage( 1 );
    self thread watch_damage();
}

watch_damage()
{
    self endon( "exploded" );

    for (;;)
    {
        self waittill( "damage", amount, attacker, direction, point, type, model, tag, part );

        if ( !isdefined( amount ) || amount <= 0 )
            continue;

        if ( isdefined( type ) && ( issubstr( type, "SPLASH" ) || issubstr( type, "EXPLOSIVE" ) ) )
        {
            for ( i = 0; i < self.destructible_def.pieces.size; i++ )
            {
                if ( self.destructible_def.pieces[i].parent_share != 1 )
                    self damage_piece( i, amount * self.destructible_def.pieces[i].explosive_scale, attacker, direction, point, -1, 1 );
            }

            continue;
        }

        hit = 0;

        if ( isdefined( part ) && part != "" )
            hit = self find_piece( tolower( part ) );

        if ( isdefined( type ) && issubstr( type, "MELEE" ) )
            self damage_piece( hit, amount * self.destructible_def.pieces[hit].melee_scale, attacker, direction, point, -1, 0 );
        else
            self damage_piece( hit, amount * self.destructible_def.pieces[hit].bullet_scale, attacker, direction, point, -1, 0 );
    }
}

find_piece( tag )
{
    for ( i = 1; i < self.destructible_def.pieces.size; i++ )
    {
        stage = self.destructible_def.pieces[i].stages[self.piece_stage[i]];

        if ( !isdefined( stage ) )
            continue;

        foreach ( bone in stage.bones )
        {
            if ( bone == tag )
                return i;
        }
    }

    return 0;
}

damage_piece( index, amount, attacker, direction, point, from, explosive )
{
    piece = self.destructible_def.pieces[index];
    first = piece.stages[self.piece_stage[index]];

    if ( isdefined( first ) && first.flags & 1 && !explosive )
        return;

    if ( isdefined( first ) && first.flags & 4 && piece.parent >= 0 && self.piece_health[piece.parent] > 0 && self.piece_health[index] - amount <= first.end_health )
        return;

    self.piece_health[index] -= amount;

    while ( isdefined( piece.stages[self.piece_stage[index]] ) )
    {
        stage = piece.stages[self.piece_stage[index]];

        if ( self.piece_health[index] > stage.end_health )
            break;

        self.piece_stage[index]++;
        self end_stage( index, stage, piece.stages[self.piece_stage[index]], attacker, direction, point );
    }

    for ( i = 1; i < self.destructible_def.pieces.size; i++ )
    {
        child = self.destructible_def.pieces[i];

        if ( child.parent == index && i != from && child.parent_share > 0 )
            self damage_piece( i, amount * child.parent_share, attacker, direction, point, index, explosive );
    }

    if ( isdefined( first ) && first.flags & 2 && piece.parent >= 0 && piece.parent != from && !explosive )
        self damage_piece( piece.parent, amount, attacker, direction, point, index, explosive );
}

end_stage( index, stage, next, attacker, direction, point )
{
    if ( stage.effect != "" )
        playfxontag( level._effect[stage.effect], self, stage.effect_tag );

    if ( stage.effect_sound != "" )
        self thread play_effect_sound( stage.effect_sound, stage.effect_time );

    if ( stage.sound != "" )
        playsoundatpos( self.origin, stage.sound );

    if ( isdefined( stage.model ) )
        self launch_piece( stage, direction, point );

    foreach ( bone in stage.bones )
        self hidepart( bone );

    if ( isdefined( next ) )
    {
        foreach ( bone in next.bones )
            self showpart( bone );

        if ( next.loop_sound != "" )
            self playloopsound( next.loop_sound );
    }
    else
    {
        foreach ( bone in self.destructible_def.pieces[index].last_bones )
            self showpart( bone );
    }

    if ( isdefined( stage.model ) )
    {
        for ( i = 1; i < self.destructible_def.pieces.size; i++ )
        {
            if ( self.destructible_def.pieces[i].parent == index )
                self damage_piece( i, self.destructible_def.pieces[i].health, attacker, direction, point, index, 1 );
        }
    }

    if ( stage.event != "" )
        self thread run_event( stage.event, attacker );
}

run_event( event, attacker )
{
    words = strtok( event, "_" );

    if ( event == "destructible_car_fire" )
        self thread burn( attacker );
    else if ( event == "destructible_car_explosion" )
        self thread explode( attacker );
    else if ( event == "explode" )
        self thread blast( attacker, 256, 300, 75 );
    else if ( words[0] == "explode" )
        self thread blast( attacker, blast_radius( words[1] ), 300, 100 );
    else if ( issubstr( event, "destructible_explosive" ) )
        self thread blast( attacker, blast_radius( words[words.size - 1] ), 256, 75 );
    else if ( issubstr( event, "simple_timed_explosion" ) )
    {
        if ( words.size > 4 )
            wait( randomintrange( int( words[3] ), int( words[4] ) ) );
        else
            wait( randomintrange( 5, 10 ) );

        self thread blast( attacker, 256, 300, 75 );
    }

    if ( isdefined( level.destructible_callbacks[event] ) )
        level thread [[ level.destructible_callbacks[event] ]]( attacker );
}

blast_radius( size )
{
    if ( size == "sm" || size == "small" )
        return 150;

    if ( size == "lg" || size == "large" )
        return 450;

    if ( int( size ) > 0 )
        return int( size );

    return 300;
}

blast( attacker, radius, inner, outer )
{
    if ( isdefined( self.exploded ) )
        return;

    self.exploded = 1;
    origin = self.origin + ( 0, 0, 30 );

    if ( isdefined( attacker ) )
        self radiusdamage( origin, radius, inner, outer, attacker, "MOD_EXPLOSIVE" );
    else
        self radiusdamage( origin, radius, inner, outer );

    physicsexplosionsphere( origin, radius, radius / 2, 1 );

    if ( isdefined( level.rattle ) )
        [[ level.rattle ]]( origin, radius );

    self damage_piece( 0, 10000, attacker, undefined, undefined, -1, 1 );
}

play_effect_sound( sound, time )
{
    ent = spawn( "script_origin", self.origin );
    ent playloopsound( sound );

    if ( time > 0 )
        self common_scripts\utility::waittill_notify_or_timeout( "exploded", time );
    else
        self waittill( "exploded" );

    ent stoploopsound();
    wait( 0.05 );
    ent delete();
}

launch_piece( stage, direction, point )
{
    ent = spawn( "script_model", self gettagorigin( stage.bones[0] ) );

    if ( isdefined( stage.is_own_part ) )
        ent.angles = self.angles;
    else
        ent.angles = self gettagangles( stage.bones[0] );

    ent setmodel( stage.model );

    if ( !isdefined( direction ) )
        direction = ( 0, 0, 1 );

    if ( !isdefined( point ) )
        point = ent.origin;

    ent physicslaunchclient( point, direction * 200 );
    ent thread delete_later();
}

delete_later()
{
    wait( 15 );
    self delete();
}

burn( attacker )
{
    self endon( "exploded" );
    wait( randomfloatrange( 7, 10 ) );
    self damage_piece( 0, self.destructible_def.pieces[0].health, attacker, undefined, undefined, -1, 1 );
}

explode( attacker )
{
    if ( isdefined( self.is_dead ) )
        return;

    self.is_dead = 1;
    self notify( "exploded" );
    self setcandamage( 0 );
    self stoploopsound();
    wait( 0.05 );
    self remove_parts();

    if ( self.destructible_def.dead.size > 0 )
    {
        self showallparts();
        self detachall();
        self setmodel( self.destructible_def.dead[0].model );

        for ( i = 1; i < self.destructible_def.dead.size; i++ )
            self attach( self.destructible_def.dead[i].model, "tag_origin", 1 );
    }
    else
        self show_last_stages();

    earthquake( 0.5, 0.5, self.origin, 800 );
    origin = self.origin + ( 0, 0, 80 );

    if ( isdefined( level.rattle ) )
        [[ level.rattle ]]( origin, 256 );

    if ( isdefined( attacker ) )
        self radiusdamage( origin, 256, 300, 75, attacker, "MOD_EXPLOSIVE" );
    else
        self radiusdamage( origin, 256, 300, 75 );
}

show_last_stages()
{
    for ( i = 0; i < self.destructible_def.pieces.size; i++ )
    {
        piece = self.destructible_def.pieces[i];

        if ( !piece.last_bones.size || self.piece_stage[i] >= piece.stages.size )
            continue;

        foreach ( bone in piece.stages[self.piece_stage[i]].bones )
            self hidepart( bone );

        foreach ( bone in piece.last_bones )
            self showpart( bone );

        self.piece_stage[i] = piece.stages.size;
    }
}

remove_parts()
{
    foreach ( part in getentarray( "t7_destructible_part", "targetname" ) )
    {
        if ( distancesquared( part.origin, self.origin ) < self.destructible_def.radius * self.destructible_def.radius )
            part delete();
    }
}
)";

		std::string to_string(const ScrString_t text)
		{
			const auto* value = SL_ConvertToString(text);
			return value ? value : "";
		}

		std::string get_sound(const char* alias)
		{
			return alias && *alias ? sound::use(std::string(alias)) : "";
		}

		std::vector<const XModel*> get_state_models(const destructible& object)
		{
			std::vector<const XModel*> models{object.model};
			std::ranges::transform(object.damaged, std::back_inserter(models), &XSubmodel::model);
			return models;
		}

		std::string get_bones(const destructible& object, const DestructibleStage& stage)
		{
			std::string result;
			for (const auto id : stage.showBone)
			{
				if (const auto bone = to_string(id); object.bones.contains(bone))
				{
					result += (result.empty() ? "" : " ") + bone;
				}
			}

			return result;
		}

		std::set<std::string> split_bones(const std::string& bones)
		{
			std::istringstream stream(bones);
			return {std::istream_iterator<std::string>(stream), {}};
		}

		std::string get_thrown_bones(const destructible& object, const DestructibleStage& stage) // H1 moves models, not bones
		{
			const auto* preset = !stage.spawnModels[0] && stage.breakHealth >= 0.0f ? stage.physPreset : nullptr;
			const auto bones = preset ? get_bones(object, stage) : "";
			if (bones.empty())
			{
				return "";
			}

			const auto origin_bone = bones.substr(0, bones.find(' '));
			for (const auto* model : get_state_models(object))
			{
				if (const auto name = xmodel::use_bones(model, split_bones(bones), origin_bone, preset); !name.empty())
				{
					return name;
				}
			}

			return "";
		}

		std::string make_stage(const destructible& object, const DestructiblePiece& piece, const DestructibleStage& stage, std::set<std::string>& effects)
		{
			const auto effect = effects::use(stage.breakEffect);
			auto tag = to_string(stage.breakEffectTag);
			tag = object.bones.contains(tag) ? tag : "tag_origin";
			if (!effect.empty())
			{
				effects.insert(effect);
			}

			const auto bones = get_bones(object, stage);
			const auto effect_loop = effects::use_loop(effect.empty() ? nullptr : stage.breakEffect);
			auto script = std::format("    piece add_stage( \"{}\", {:g}, {}, \"{}\", \"{}\", \"{}\", {:g}, \"{}\", \"{}\", \"{}\" );\n", bones,
				stage.breakHealth * static_cast<float>(piece.health), stage.physPreset ? stage.flags : stage.flags & ~DESTRUCTIBLE_STAGE_WAITS_FOR_PARENT, effect, tag, effect_loop.sound, effect_loop.seconds, get_sound(stage.breakSound), get_sound(stage.loopSound),
				stage.breakNotify ? stage.breakNotify : "");
			const auto model = bones.empty() || !stage.spawnModels[0] ? "" : xmodel::use(stage.spawnModels[0]);
			if (!model.empty())
			{
				script += std::format("    piece.stages[piece.stages.size - 1].model = \"{}\";\n", model);
			}
			else if (const auto part = get_thrown_bones(object, stage); !part.empty())
			{
				script += std::format("    piece.stages[piece.stages.size - 1].model = \"{}\";\n    piece.stages[piece.stages.size - 1].is_own_part = 1;\n", part);
			}
			else if (stage.physPreset && !stage.spawnModels[0] && !bones.empty())
			{
				ZONETOOL_WARNING("destructible \"%s\": the part \"%s\" vanishes, it has no mesh to throw off", object.def->name, bones.data());
			}

			return script;
		}

		bool stays(const DestructiblePiece& piece, const DestructibleStage& stage) // the base piece keeps its last bones (0x14237B470)
		{
			const auto* next = &stage + 1;
			return stage.showBone[0] && (next == std::end(piece.stages) || (!next->showBone[0] && next->breakHealth >= stage.breakHealth));
		}

		std::string make_piece(const destructible& object, const DestructiblePiece& piece, std::set<std::string>& effects)
		{
			constexpr auto no_parent = 255;
			auto script = std::format("    piece = def add_piece( {}, {:g}, {}, {:g}, {:g}, {:g} );\n", piece.parentPiece == no_parent ? -1 : piece.parentPiece,
				piece.parentDamage, piece.health, piece.bulletDamageScale, piece.explosiveDamageScale, piece.meleeDamageScale);
			const auto is_base = &piece == object.def->pieces;
			for (const auto& stage : piece.stages)
			{
				if (stage.breakHealth < 0.0f || (is_base && stays(piece, stage)))
				{
					if (const auto bones = get_bones(object, stage); !bones.empty())
					{
						script += std::format("    piece.last_bones = strtok( \"{}\", \" \" );\n", bones);
					}

					break;
				}

				script += make_stage(object, piece, stage, effects);
			}

			return script;
		}

		std::string join(const std::set<std::string>& names)
		{
			std::string result;
			for (const auto& name : names)
			{
				result += (result.empty() ? "" : " ") + name;
			}

			return result;
		}

		std::string make_parts(const std::string_view list, const std::vector<const XSubmodel*>& parts)
		{
			std::string script;
			for (const auto* part : parts)
			{
				const auto tag = to_string(part->boneName);
				if (const auto name = xmodel::use(part->model); !name.empty())
				{
					script += std::format("    def.{0}[def.{0}.size] = make_part( \"{1}\", \"{2}\" );\n", list, name, tag.empty() ? "tag_origin" : tag);
				}
			}

			return script;
		}
	}

	std::vector<std::string> models()
	{
		std::set<std::string> names;
		for (const auto* object : mapents::destructibles::used())
		{
			for (const auto* list : {&object->damaged, &object->dead})
			{
				for (const auto* part : *list)
				{
					names.insert(xmodel::use(part->model));
				}
			}

			for (const auto& piece : std::span(object->def->pieces, object->def->pieceCount))
			{
				for (const auto& stage : piece.stages)
				{
					names.insert(xmodel::use(stage.spawnModels[0]));
					names.insert(get_thrown_bones(*object, stage));
				}
			}
		}

		names.erase("");
		return {names.begin(), names.end()};
	}

	std::string make()
	{
		const auto objects = mapents::destructibles::used();
		if (objects.empty())
		{
			return "";
		}

		std::string calls;
		std::string definitions;
		std::set<std::string> effects;
		for (std::size_t i = 0; i < objects.size(); i++)
		{
			const auto& object = *objects[i];
			calls += std::format("    define_{}();\n", i);
			definitions += std::format("\ndefine_{}()\n{{\n    def = new_destructible( \"{}\", \"{}\" );\n    def.radius = {:.0f};\n", i, xmodel::use(object.model),
				join(object.hidden), object.model->radius);
			definitions += make_parts("damaged", object.damaged) + make_parts("dead", object.dead);
			for (const auto& piece : std::span(object.def->pieces, object.def->pieceCount))
			{
				definitions += make_piece(object, piece, effects);
			}

			definitions += "}\n";
		}

		std::string script = "main()\n{\n    level.destructible_defs = [];\n    level.destructible_callbacks = [];\n";
		for (const auto& model : models())
		{
			script += std::format("    precachemodel( \"{}\" );\n", model);
		}

		for (const auto& effect : effects)
		{
			script += std::format("    level._effect[\"{0}\"] = loadfx( \"{0}\" );\n", effect);
		}

		return script + calls + "\n    foreach ( ent in getentarray( \"" + std::string(mapents::destructibles::target_name) + "\", \"targetname\" ) )\n        ent thread start();\n}\n"
			+ definitions + functions;
	}
}
