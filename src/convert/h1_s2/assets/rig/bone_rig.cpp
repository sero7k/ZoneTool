#include <std_include.hpp>

#include "../../include.hpp"
#include "../common/stock_zone.hpp"
#include "bone_rig.hpp"

namespace zonetool::h1::converter::s2::bone_rig
{
	std::optional<skeleton> load_h1_skeleton(const char* name)
	{
		const auto* model = db_find_x_asset_header_safe(ASSET_TYPE_XMODEL, name).model;
		return bone_rig::load_skeleton<XModel, DObjAnimMat>(model);
	}

	std::optional<skeleton> load_s2_skeleton(const char* name)
	{
		db_scope _(stock_zone::common_zone().db());

		const auto* model = zonetool::s2::db_find_x_asset_header_safe(zonetool::s2::ASSET_TYPE_XMODEL, name).model;
		if (!model || (model->flags & zonetool::s2::XMODEL_FLAG_VARIANTS))
		{
			return {};
		}

		return bone_rig::load_skeleton<zonetool::s2::XModelBase, zonetool::s2::DObjAnimMat>(model->base);
	}

	std::optional<stock_anim> load_stock_anim(const std::string& name)
	{
		db_scope _(stock_zone::common_zone().db());
		const auto* parts = zonetool::s2::db_find_x_asset_header_safe(zonetool::s2::ASSET_TYPE_XANIM, name.data()).parts;
		if (!parts)
		{
			return {};
		}

		return stock_anim{zonetool::s2::cast_xanim::to_animation(parts), parts->numframes};
	}
}
