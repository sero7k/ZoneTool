#pragma once

#include "effect_material.hpp"

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace particlesystem
		{
			inline constexpr const char* light_def = "light_fx_default";

			struct path_point
			{
				float in_effect[3] = {};
				float in_world[3] = {};
				float size = 0.0f;
				float weight = 0.0f;
				float alive = 0.0f;
				effect_material::shadow_map opacity{};
			};

			struct references
			{
				std::function<std::string(const std::string&)> effect;
				std::function<effect_material::converted(const Material*, const FxElemDef*)> material;
				std::function<std::array<float, 3>(const FxEffectDef*, const std::vector<path_point>&)> light_scale;
			};

			struct aimed_light
			{
				std::string effect;
				std::string light;
				float origin[3];
				float forward[3];
				float up[3];
			};
			std::vector<aimed_light>& aimed_lights();

			std::vector<path_point> shadow_casters(const FxEffectDef* effect);

			const references& standalone_references();

			zonetool::iw7::ParticleSystemDef* convert(FxEffectDef* asset, utils::memory::allocator& allocator, const references& refs,
				std::vector<zonetool::iw7::ParticleSystemDef*>* children);
			zonetool::iw7::ParticleSystemDef* convert(FxEffectDef* asset, utils::memory::allocator& allocator, const references& refs);
			zonetool::iw7::ParticleSystemDef* convert(FxEffectDef* asset, utils::memory::allocator& allocator);
			void dump(FxEffectDef* asset);
			bool dump(FxEffectDef* asset, const references& refs); // false: nothing of it is drawn
		}
	}
}
