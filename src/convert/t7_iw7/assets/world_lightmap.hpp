#pragma once

namespace zonetool::t7
{
	namespace converter::iw7::world_lightmap
	{
		class sun_blockers
		{
		public:
			sun_blockers(const GfxWorld* asset, const zonetool::iw7::GfxWorld* world, const zonetool::iw7::GfxWorldTransientZone* zone,
				const std::vector<std::uint8_t>& occluders);
			explicit sun_blockers(const GfxWorld* asset);
			~sun_blockers();

			bool blocked(const double from[3], const double to[3], const std::uint32_t* ignore_model = nullptr) const;
			bool blocked_by(const double from[3], const double to[3], const std::function<bool(std::uint32_t)>& owner_counts) const;

			std::pair<int, std::uint32_t> blocker(const double from[3], const double to[3], const std::uint32_t* ignore_model = nullptr) const;

		private:
			void build(const GfxWorld* asset, const zonetool::iw7::GfxWorld* world, const zonetool::iw7::GfxWorldTransientZone* zone,
				const std::vector<std::uint8_t>* occluders);

			struct impl;
			std::unique_ptr<impl> impl_;
		};

		float sun_fraction(const sun_blockers& blockers, const float sun_dir[3], const float p[3], const std::uint32_t* ignore_model);

		void bake(const GfxWorld* asset, zonetool::iw7::GfxWorld* world, zonetool::iw7::GfxWorldTransientZone* zone,
			const sun_blockers& blockers, const std::unordered_map<unsigned int, std::vector<unsigned int>>& pieces,
			const std::vector<std::array<float, 3>>& transmitted, utils::memory::allocator& allocator);
	}
}
