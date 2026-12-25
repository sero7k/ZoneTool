#pragma once

namespace zonetool::h1
{
	struct report_model
	{
		std::string name;
		std::size_t instances;
		std::size_t triangles;
		int lod_count;
		float radius;
	};

	struct report_view
	{
		std::array<float, 3> eye;
		float yaw;
		std::size_t draws;
		std::size_t triangles;
		std::size_t lit_models;
	};


	class zone_report
	{
	public:
		zone_report(zone_base& zone);

		void add_asset(asset_interface& asset, std::size_t size);
		void print(const std::string& zone_name, std::size_t zone_size, std::span<const std::uint64_t> streams);

	private:
		zone_base& zone_;
		std::map<std::string, std::size_t> sizes_;
		std::size_t resident_images_{};
		std::pair<std::size_t, std::string> largest_image_;
		const GfxWorld* world_{};
		const PathData* paths_{};
		std::unordered_map<std::string, const XModel*> models_;

		const XModel* find_model(const GfxStaticModelDrawInst& inst) const;
		bool is_drawn(const GfxSurface& surface) const;
		int find_lod(const GfxStaticModelDrawInst& inst, const std::array<float, 3>& eye) const;
		std::size_t count_triangles(const XModel* model, int lod) const;

		void print_geometry() const;
		void print_models() const;
		void print_materials() const;
		void print_views() const;
		std::size_t get_shadow_list_size(const std::array<float, 3>& eye) const;
		report_view measure_view(const std::vector<std::uint32_t>& ids, const std::array<float, 3>& eye, float yaw) const;
	};
}
