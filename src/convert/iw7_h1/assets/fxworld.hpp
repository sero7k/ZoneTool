#pragma once

namespace zonetool::iw7::converter::h1::fxworld
{
	struct glass_piece_bounds
	{
		unsigned short piece_index;
		float mid_point[3];
		float half_size[3];
		std::vector<std::array<float, 3>> points;
	};

	void dump(FxWorld* asset);
	void dump_glass(GlassWorld* asset);
	const std::vector<glass_piece_bounds>& glass_pieces();
}
