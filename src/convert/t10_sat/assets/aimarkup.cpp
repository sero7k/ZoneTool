#include <std_include.hpp>
#include "aimarkup.hpp"

namespace zonetool::t10::converter::sat::aimarkup
{
	void dump(AIMarkup* asset)
	{
		target::AIMarkup converted{};
		copy_field(converted.name, asset->name);
		converted.entries = same_layout<target::AIMarkupEntry>(asset->entries);
		converted.tree = same_layout<target::SpatialPartition_Tree>(asset->tree);
		converted.volumes = same_layout<target::AIMarkupVolume>(asset->volumes);
		converted.unknown20 = asset->unknown20;
		converted.unknown28 = asset->unknown28;
		converted.unknown30 = asset->unknown30;
		converted.points = same_layout<target::AIMarkupPoint>(asset->points);
		converted.groups = same_layout<target::AIMarkupGroup>(asset->groups);
		converted.nodes = same_layout<target::AIMarkupNode>(asset->nodes);
		converted.unknown50 = same_layout<target::AIMarkupNode>(asset->unknown50);
		converted.paths = same_layout<target::AIMarkupPath>(asset->paths);
		converted.unknown60 = asset->unknown60;
		converted.entryCount = asset->entryCount;
		converted.volumeCount = asset->volumeCount;
		converted.unknown20Count = asset->unknown20Count;
		converted.unknown28Count = asset->unknown28Count;
		converted.unknown30Count = asset->unknown30Count;
		converted.pointCount = asset->pointCount;
		converted.groupCount = asset->groupCount;
		converted.nodeCount = asset->nodeCount;
		converted.unknown50Count = asset->unknown50Count;
		converted.pathCount = asset->pathCount;
		converted.unknown60Count = asset->unknown60Count;
		dump_target<target::ai_markup>(target::ASSET_TYPE_AIMARKUP, &converted);
	}
}
