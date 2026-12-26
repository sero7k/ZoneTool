#include <std_include.hpp>
#include "voice.hpp"
#include "material.hpp"
#include "script.hpp"
#include "sound.hpp"

#include <utils/flags.hpp>
#include <utils/string.hpp>

namespace zonetool::t9::converter::t7::voice
{
	namespace
	{
		namespace target = zonetool::t7;

		constexpr character_voice voices[] = // one launch operator for each specialist
		{
			{"assassin", "vox_adlr_"},
			{"grenadier", "vox_park_"},
			{"outrider", "vox_ptnv_"},
			{"prophet", "vox_bakr_"},
			{"pyro", "vox_beck_"},
			{"reaper", "vox_grca_"},
			{"ruin", "vox_wood_"},
			{"seraph", "vox_zyna_"},
			{"trapper", "vox_rvas_"},
		};

		constexpr dialog_text texts[] = // where the texts of the games differ
		{
			{"deployconcussion", "eq_concussion_use"},
			{"deployflash", "eq_flash_use"},
			{"deployfrag", "eq_frag_use"},
			{"deploysemtex", "eq_semtex_use"},
			{"deploysmoke", "eq_smoke_use"},
			{"deploytrophy", "eq_trophy_use"},
			{"exertaxethrow", "exert_throw"},
			{"exertdeathburned", "exert_gas_death"},
			{"exertdeathdrowned", "exert_underwater_drown"},
			{"exertpaindrowning", "exert_underwater_air_low"},
			{"exertpainfalling", "exert_death_fall"},
			{"exertpainunderwater", "exert_underwater_pain"},
			{"incomingfrag", "eq_frag_threat"},
			{"incomingsemtex", "eq_semtex_threat"},
			{"killsniper0", "kill_sniper"},
			{"killgeneric0", "kill_generic_infantry"},
			{"killenforcer0", "kill_generic_infantry"},
			{"killfirebreak0", "kill_generic_infantry"},
			{"killgrenadier0", "kill_generic_infantry"},
			{"killmercenary0", "kill_generic_infantry"},
			{"killoutrider0", "kill_generic_infantry"},
			{"killreaper0", "kill_generic_infantry"},
			{"killspectre0", "kill_generic_infantry"},
			{"killtechnomancer0", "kill_generic_infantry"},
			{"killtrapper0", "kill_generic_infantry"},
			{"requestrcbomb", "ss_rcxd_use"},
			{"requestsupplydrop", "ss_care_use"},
			{"requestturret", "ss_sentry_use"},
			{"requestuav", "ss_uav_use"},
			{"stucksticky", "eq_semtex_stuck"},
			{"threatrcbomb", "ss_rcxd_threat"},
			{"threatsupplydrop", "ss_care_threat"},
			{"threatturret", "ss_sentry_threat"},
			{"threatuav", "ss_uav_threat"},
		};

		const target::ScriptBundle* find_bundle(const std::string_view name)
		{
			for (const auto* header : material::find_stock_assets(target::ASSET_TYPE_SCRIPTBUNDLE))
			{
				const auto* bundle = static_cast<const target::ScriptBundle*>(header);
				if (bundle->name && bundle->name == name && bundle->kvpCount && std::string_view(zonetool::SL_ConvertToString(bundle->type)) == "mpdialog_player")
				{
					return bundle;
				}
			}

			return nullptr;
		}

		bool is_dialog(const std::string_view key, const std::string_view value)
		{
			return value.contains('_') && key != "voiceprefix";
		}

		std::string make_statements(const target::ScriptBundle& bundle, const std::string& prefix)
		{
			auto statements = std::format("\tbundle = struct::get_script_bundle( \"mpdialog_player\", \"{}\" );\n\tbundle.voiceprefix = \"{}\";\n", bundle.name, prefix);
			for (auto i = 0u; i < bundle.kvpCount; i++)
			{
				const auto key = utils::string::to_lower(zonetool::SL_ConvertToString(bundle.kvps[i].key));
				const std::string value = zonetool::SL_ConvertToString(bundle.kvps[i].value);
				if (bundle.kvps[i].type != target::SCRIPTBUNDLE_VALUE_STRING || !is_dialog(key, value))
				{
					continue;
				}

				const auto found = std::ranges::find(texts, key, &dialog_text::key);
				const auto text = found == std::end(texts) ? value : std::string(found->text);
				statements += sound::add_alias(prefix + text) ? std::format("\tbundle.{} = \"{}\";\n", key, text) : std::format("\tbundle.{} = undefined;\n", key);
			}

			return statements;
		}
	}

	std::string dump()
	{
		if (!utils::flags::has_flag("voices"))
		{
			return {};
		}

		std::string statements;
		for (const auto& voice : voices)
		{
			if (const auto* bundle = find_bundle(voice.bundle))
			{
				statements += make_statements(*bundle, voice.prefix);
			}
		}

		const auto source = std::format(R"(#using scripts\codescripts\struct;
#using scripts\shared\system_shared;

#namespace t9_voices;

function autoexec __init__sytem__()
{{
	system::register( "t9_voices", &__init__, undefined, undefined );
}}

function __init__()
{{
{}}}
)", statements);
		return script::write_shared("t9_voices", source);
	}
}
