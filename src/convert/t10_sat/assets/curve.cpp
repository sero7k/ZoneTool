#include <std_include.hpp>
#include "curve.hpp"

namespace zonetool::t10::converter::sat::curve
{
	void dump(Curve* asset)
	{
		target::Curve result{};
		copy_field(result.name, asset->name);
		copy_field(result.unknown0, asset->unknown8);
		copy_field(result.unknown11, asset->unknown19);
		result.channels = same_layout<target::CurveChannel>(asset->channels);
		result.channelCount = asset->channelCount;
		dump_target<target::curve>(target::ASSET_TYPE_CURVE, &result);
	}
}
