#pragma once

namespace zonetool::iw9::converter::jup::material
{
	zonetool::jup::Material* convert(Material* asset, utils::memory::allocator& allocator);
	void dump(Material* asset);
	void dump_control_techsets();
}
