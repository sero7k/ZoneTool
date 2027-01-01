#pragma once

namespace zonetool::t7
{
	namespace converter::iw7::light_cookies
	{
		struct slice
		{
			std::uint32_t width;
			std::uint32_t height;
			std::vector<float> rgba;
		};

		std::optional<slice> decode(const GfxImage* cookies, int index);
		double luminance_at(const slice& cookie, double u, double v);
		double filtered_luminance(const slice& cookie, double u, double v);
		double mean_luminance(const slice& cookie);
		bool is_round(const slice& cookie);

		std::string sun_cloud_keys(const GfxWorld* world);

		class sun_clouds
		{
		public:
			explicit sun_clouds(const GfxWorld* world);

			bool has_image() const;
			float level_at(const float position[3]) const; // sub_141C4FF40
			const slice* get_still_image() const;
			std::array<std::array<float, 4>, 2> get_rows() const; // world position to coordinates
			float get_intensity() const;
			float get_mean_level() const;

		private:
			std::optional<slice> cookie_;
			std::array<float, 3> u_axis_{};
			std::array<float, 3> v_axis_{};
			std::array<float, 2> offset_{};
			float intensity_{};
			float mean_{};
			bool is_moving_{};
		};
	}
}
