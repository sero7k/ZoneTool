#pragma once

namespace zonetool::t8
{
	class xanim
	{
	public:
		static void read(zone_reader& reader, XAnim* asset);
	};

	class xcam
	{
	public:
		static void read(zone_reader& reader, XCam* asset);
	};
}
