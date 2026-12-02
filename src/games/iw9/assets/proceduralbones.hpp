#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class procedural_bones : public walked_asset<procedural_bones, XAnimProceduralBones, ASSET_TYPE_XANIM_PROCEDURALBONES>
	{
	public:
		static constexpr auto folder = "proceduralbones";
		static constexpr auto extension = ".proceduralbonesb";

		template <typename Walk>
		static void walk(Walk walk, XAnimProceduralBones& asset);
	};

	extern template class walked_asset<procedural_bones, XAnimProceduralBones, ASSET_TYPE_XANIM_PROCEDURALBONES>;
}
