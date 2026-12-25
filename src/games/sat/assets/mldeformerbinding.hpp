#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class ml_deformer_binding : public walked_asset<ml_deformer_binding, MLDeformerBinding, ASSET_TYPE_MLDEFORMERBINDING>
	{
	public:
		static constexpr auto folder = "mldeformerbinding";
		static constexpr auto extension = ".mldeformerbindingb";

		template <typename Walk>
		static void walk(Walk walk, MLDeformerBinding& asset);
	};

	extern template class walked_asset<ml_deformer_binding, MLDeformerBinding, ASSET_TYPE_MLDEFORMERBINDING>;
}
