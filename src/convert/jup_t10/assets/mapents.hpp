#pragma once

namespace zonetool::jup::converter::t10::mapents
{
	std::optional<std::array<float, 3>> worldspawn_vector(const MapEnts* asset, std::string_view key);
	void dump(MapEnts* asset);
	void dump(MapEntsTrZone* asset);
	void dump(MapEdgeList* asset);
	void dump(ScriptableDef* asset);
	void dump(SndAsset* asset);
	void dump(SndBank* asset);
	void dump(SndBankTransient* asset);
}
