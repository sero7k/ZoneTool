#pragma once

namespace zonetool::t7
{
	namespace converter::iw7::static_model_clusters
	{
		struct cluster
		{
			std::string name;
			std::vector<unsigned int> members;
			float origin[3]{};
			float lighting_origin[3]{};
			std::vector<float> visibility;
			float mins[3]{};
			float maxs[3]{};
			std::vector<std::array<float, 6>> member_bounds;
			bool casts_shadow = true;
			bool posed = false;
			std::vector<std::array<float, 12>> skin;
			bool too_many_surfaces = false;
			float sun = -1.0f;
		};

		struct shadow_proxy
		{
			std::string name;
			std::vector<unsigned int> members;
			std::vector<std::array<float, 3>> world_vertices;
			std::vector<std::uint32_t> world_indices;
			float origin[3]{};
			float mins[3]{};
			float maxs[3]{};
			float dist = 0.0f;
			bool alpha = false;
		};

		struct plan
		{
			std::vector<cluster> clusters;
			std::vector<int> cluster_of;
			std::vector<unsigned int> iw7_index;
			unsigned int iw7_count = 0;
			std::vector<shadow_proxy> proxies;
			std::vector<char> proxied;
			unsigned int proxy_begin = 0;
			std::vector<unsigned char> member_lod;
			std::vector<cluster> world_clusters;
			std::vector<int> world_of;
		};

		bool keep_separate();
		constexpr auto proxy_material = "mo/t7_shadow_proxy";

		void make_plan(const GfxWorld* asset, const std::string& map_name);
		void plan_shadow_proxies(const GfxWorld* asset, const std::string& map_name);
		void plan_world_proxies(const zonetool::iw7::GfxWorld* world, const zonetool::iw7::GfxWorldTransientZone* zone,
			const std::vector<std::uint8_t>& casters, const std::string& map_name);
		const plan& current();

		std::vector<unsigned short> remap_indices(const unsigned short* indices, unsigned int count);

		void dump_all();

		bool only_clustered(const XModel* model);

		void umbra_geometry(unsigned int iw7_index, std::vector<std::array<float, 6>>& member_bounds, std::vector<float>& vertices,
			std::vector<std::uint32_t>& indices);

		const std::vector<std::array<float, 6>>& light_probes(unsigned int iw7_index);
		bool write_probe_simplex(const XModelMesh* mesh, const float p[3], const float n[3], unsigned char out[8]);
		bool has_probe_simplex(const XModelMesh* mesh);
		std::string probe_weight_material(const std::string& material);

		std::vector<std::string> model_names();
		void clear();
	}
}
