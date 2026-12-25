#pragma once

#include "assets/gfximage.hpp"
#include "map_entities.hpp"

namespace zonetool::t7
{
	namespace converter::iw7::map
	{
		constexpr float bo3_light_scale = 6.572e-4f;
		constexpr float sun_diffuse_brdf_balance = 0.72f;

		inline float flare_fade(const float shown) // BO3 adds flares after its tone curve
		{
			return std::pow(shown, 1.85f);
		}

		inline float flare_light(const float shown)
		{
			return 0.63f * flare_fade(shown);
		}

		constexpr unsigned short reserved_dynents = 64;

		void angles_to_axis(const float angles[3], float axis[3][3]);

		unsigned int lighting_state();

		unsigned int main_sun_volume(const GfxWorld* world);

		const GfxConfig_FogBank* fog_bank(const GfxWorld* world);

		std::string t7_map_name(const std::string& t7_bsp_name);

		std::string map_name(const std::string& t7_bsp_name);

		bool zombies_map(const std::string& t7_bsp_name);

		std::string bsp_name(const std::string& t7_bsp_name);

		std::string world_asset_name(const std::string& name, const std::string& t7_bsp_name);

		std::vector<const XModel*> placed_entity_models(const MapEnts* map_ents);
		bool dump_picture_material(const std::string& name, gfximage::image_pixels& pixels);

		bool remember(XAssetType type, void* header);
		bool only_map_assets();
		std::string convert_pending();
		void convert_pending_fx();
		void add_stock_techset_rows(const std::string& zone_name);
		void reference_stock_asset(const std::string& type, const std::string& name);
		bool is_stock_techset(const std::string& name);

		struct scene_spawn
		{
			const XModel* model;
			XAnimParts* anim;
			float delay_min;
			float delay_max;
		};

		struct scene_effect
		{
			std::string name;
			std::string tag;
			float time;
			bool endless;
		};

		struct scene_sound
		{
			std::string name;
			std::string tag;
			float time;
			bool loop;
		};

		std::vector<scene_spawn> resolve_scriptbundle_scene(const std::string& name);
		std::vector<scene_spawn> auto_run_scene(const map_entities::entity& ent);
		std::vector<scene_effect> scene_effects(const scene_spawn& spawn);
		std::vector<scene_sound> scene_sounds(const scene_spawn& spawn);
		int bone_index(const XModel* model, const std::string& name);

		struct model_dynents
		{
			std::vector<const DynEntityDef*> props;
			std::vector<const DynEntityDef*> jointed;
		};
		model_dynents placed_dynents();
		std::vector<std::string> supercar_companions(const std::string& model_name);
	}
}
