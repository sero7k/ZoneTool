#pragma once

#include "effect_material.hpp"
#include "probe_lighting.hpp"
#include "world_lightmap.hpp"

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace sprite_light
		{
			struct sprite
			{
				float centre[3] = {};
				float size = 0.0f;
				float alive = 0.0f;
				const effect_material::shadow_map* opacity = nullptr;
			};

			struct levels
			{
				double bo3[3] = {};
				double iw7[3] = {};
			};

			class evaluator
			{
			public:
				explicit evaluator(const GfxWorld* world);

				levels at(const sprite& s, const std::vector<sprite>& casters) const;

			private:
				double transmitted(const sprite& s, const float (&p)[3]) const;

				zonetool::iw7::ComPrimaryLight sun_;
				world_lightmap::sun_blockers blockers_;
				probe_lighting::evaluator probes_;
				double sun_right_[3];
				double sun_up_[3];
			};
		}
	}
}
