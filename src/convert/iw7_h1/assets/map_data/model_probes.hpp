#pragma once

#include "light_probes.hpp"

namespace zonetool::iw7::converter::h1::map_data
{
	class probe_tuple_table
	{
	public:
		probe_tuple_table();

		std::uint32_t add(std::uint64_t tuple);
		const std::vector<std::uint64_t>& tuples() const;

	private:
		std::vector<std::uint64_t> tuples_;
		std::vector<std::uint32_t> slots_;

		void insert(std::uint32_t index);
	};

	struct light_volume
	{
		vector3 origin;
		float sample_distance;
		std::array<std::uint32_t, 3> samples;
	};

	void begin_model_probes(const GfxWorld* world);
	void write_model_probes();
	void write_light_volume(const GfxWorld* world);
}
