#include <std_include.hpp>
#include "ikparameters.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void ik_parameters::walk(Walk, IKParameters&)
	{
	}

	template class walked_asset<ik_parameters, IKParameters, ASSET_TYPE_IKPARAMETERS>;
}
