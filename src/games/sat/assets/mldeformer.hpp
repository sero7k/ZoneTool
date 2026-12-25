#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class ml_deformer : public walked_asset<ml_deformer, MLDeformer, ASSET_TYPE_MLDEFORMER>
	{
	public:
		static constexpr auto folder = "mldeformer";
		static constexpr auto extension = ".mldeformerb";

		template <typename Walk>
		static void walk(Walk walk, MLDeformer& asset);
	};

	extern template class walked_asset<ml_deformer, MLDeformer, ASSET_TYPE_MLDEFORMER>;
}
