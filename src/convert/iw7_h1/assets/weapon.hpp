#pragma once

namespace zonetool::iw7::converter::h1::weapon
{
	struct reticle_layer
	{
		std::array<float, 4> rect; // left, top, right, bottom in _1080p units
		const char* material;
		float alpha;
	};

	void dump(WeaponCompleteDef* asset);
}
