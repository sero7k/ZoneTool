#pragma once

namespace zonetool::s2::converter::h1::xanim
{
	void dump(XAnimParts* asset);
	bool dump_used(const std::string& name);
	bool dump_view_anim(const std::string& name);
}
