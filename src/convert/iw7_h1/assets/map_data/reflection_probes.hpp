#pragma once

#include "vector3.hpp"

namespace zonetool::iw7::converter::h1::map_data
{
	struct probe_record // sub_140E20580
	{
		vector3 parallax_origin;
		std::uint32_t cube;
		vector3 center;
		std::array<vector3, 3> axes;
		vector3 half_size;
		vector3 inverse_feather;
		std::array<float, 4> rotation;
		std::array<std::array<float, 2>, 3> parallax_box;
	}; static_assert(sizeof(probe_record) == 128);

	struct probe_header // sub_140E20210
	{
		std::array<std::array<float, 4>, 4> world_to_grid;
		std::uint32_t last_word;
		std::array<std::uint32_t, 15> unused;
	}; static_assert(sizeof(probe_header) == sizeof(probe_record));

	struct probe_grid // cells 32, 24, 48, the last axis has square steps
	{
		box bounds;
		std::array<std::uint32_t, 3> axes;
		bool is_flipped;
		std::vector<std::vector<std::uint16_t>> cells;
		std::size_t largest_cell;
		std::size_t total;
	};

	struct probe_window
	{
		std::uint32_t mask;
		std::int32_t base;
	};

	class probe_columns // column 64 is the header
	{
	public:
		explicit probe_columns(std::vector<probe_record> records);

		probe_window add(std::span<const std::uint16_t> members);
		std::vector<probe_record> build(const probe_header& header) const;

	private:
		std::vector<probe_record> records_;
		std::vector<std::uint16_t> columns_;
		std::vector<std::vector<std::uint32_t>> positions_;

		std::uint32_t push(std::uint16_t record);
		std::optional<probe_window> find(std::span<const std::uint16_t> members) const;
	};

	void write_reflection_probes(const GfxWorld* world);
}
