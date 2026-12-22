#pragma once

namespace zonetool::t7
{
	namespace converter::iw7::map
	{
		constexpr float bo3_light_scale = 6.572e-4f;

		constexpr unsigned short reserved_dynents = 64;

		unsigned int lighting_state();

		unsigned int main_sun_volume(const GfxWorld* world);

		const GfxConfig_FogBank* fog_bank(const GfxWorld* world);

		std::string map_name(const std::string& t7_bsp_name);

		bool zombies_map(const std::string& t7_bsp_name);

		std::string bsp_name(const std::string& t7_bsp_name);

		bool remember(XAssetType type, void* header);
		void convert_pending();
		void convert_pending_fx();
		void add_stock_techset_rows(const std::string& zone_name);

		struct scene_spawn
		{
			const XModel* model = nullptr;
			XAnimParts* anim = nullptr;
		};
		scene_spawn resolve_scriptbundle_scene(const std::string& name);
		std::vector<std::string> supercar_companions(const std::string& model_name);
	}
}
