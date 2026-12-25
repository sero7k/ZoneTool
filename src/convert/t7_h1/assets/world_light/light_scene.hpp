#pragma once

#include "../../include.hpp"

#include <iw7_h1/assets/map_data/vector3.hpp>
#include <t7_iw7/assets/probe_lighting.hpp>
#include <t7_iw7/assets/world_lightmap.hpp>

namespace zonetool::t7::converter::h1::world_light
{
	using zonetool::iw7::converter::h1::map_data::box;
	using zonetool::iw7::converter::h1::map_data::cross;
	using zonetool::iw7::converter::h1::map_data::dot;
	using zonetool::iw7::converter::h1::map_data::length;
	using zonetool::iw7::converter::h1::map_data::normalize;
	using zonetool::iw7::converter::h1::map_data::to_vector;
	using zonetool::iw7::converter::h1::map_data::vector3;

	class light_scene
	{
	public:
		static constexpr auto world_owner = 0x80000000u;

		explicit light_scene(const map_source& source);

		void diffuse(const vector3& position, std::span<const vector3> normals, std::span<vector3> light) const; // H1 units
		float get_probe_spacing(const vector3& position) const;
		std::vector<box> get_detailed_boxes() const;
		unsigned int find_volume(const vector3& position) const;

		bool has_sun() const;
		const vector3& sun_direction() const;
		bool sees_sun(const vector3& position, const vector3& normal) const;
		bool is_blocked(const vector3& from, const vector3& to) const;
		bool is_shaded(const vector3& position, const std::function<bool(std::uint32_t)>& owner_counts) const; // owner: static model or world_owner | surface

	private:
		iw7::probe_lighting::evaluator lighting_;
		iw7::world_lightmap::sun_blockers blockers_;
		vector3 sun_direction_;
		bool has_sun_{};
	};

	float get_luminance(const vector3& color);
	vector3 unpack_direction(std::uint32_t packed);
}
