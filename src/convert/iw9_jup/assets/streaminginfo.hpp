#pragma once

namespace zonetool::iw9::converter::jup::streaminginfo
{
	zonetool::jup::XAssetType convert_type(XAssetType type);
	void dump(StreamingInfo* asset);
}
