#pragma once

namespace zonetool::iw7::converter::h1::sound
{
	void add_bank(SndBank* asset);
	struct voice_limit
	{
		short poly_count;
		short poly_global_count;
		char poly_global_type;
		unsigned char priority;
		unsigned char secondary_priority;
	};

	bool exists(const std::string& name);
	bool dump_used(const std::string& name, const voice_limit* limit = nullptr);
	std::vector<std::string> channel_buses();
	float average_length(const std::string& name);
	void finish();
}
