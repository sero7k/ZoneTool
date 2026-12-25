#pragma once

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace world_material
		{
			enum class surface_class
			{
				opaque,
				decal,
				trans,
				emissive,
				shadow_only,
			};

			struct uv_bounds
			{
				float min[2] = { std::numeric_limits<float>::max(), std::numeric_limits<float>::max() };
				float max[2] = { std::numeric_limits<float>::lowest(), std::numeric_limits<float>::lowest() };

				bool empty() const
				{
					return this->min[0] > this->max[0] || this->min[1] > this->max[1];
				}

				void add(const float u, const float v)
				{
					this->min[0] = std::min(this->min[0], u);
					this->min[1] = std::min(this->min[1], v);
					this->max[0] = std::max(this->max[0], u);
					this->max[1] = std::max(this->max[1], v);
				}

				void add(const uv_bounds& other)
				{
					if (!other.empty())
					{
						this->add(other.min[0], other.min[1]);
						this->add(other.max[0], other.max[1]);
					}
				}
			};

			struct colour_range
			{
				std::uint8_t min[4] = { 255, 255, 255, 255 };
				std::uint8_t max[4] = { 0, 0, 0, 0 };

				bool empty() const
				{
					return this->min[0] > this->max[0];
				}

				bool uniform() const
				{
					return !this->empty() && std::equal(this->min, this->min + 4, this->max);
				}

				void add(const std::uint8_t* rgba)
				{
					for (auto c = 0; c < 4; c++)
					{
						this->min[c] = std::min(this->min[c], rgba[c]);
						this->max[c] = std::max(this->max[c], rgba[c]);
					}
				}

				void add(const colour_range& other)
				{
					if (!other.empty())
					{
						this->add(other.min);
						this->add(other.max);
					}
				}
			};

			using alpha_table = std::array<std::uint8_t, 256>;

			struct surface_usage
			{
				uv_bounds uv;
				colour_range colour;

				void add(const surface_usage& other)
				{
					this->uv.add(other.uv);
					this->colour.add(other.colour);
				}
			};

			struct info
			{
				std::string name;
				bool model = false;
				bool techset_loaded = true;
				surface_class cls = surface_class::opaque;
				unsigned char sort_key = 2;
				unsigned char camera_region = 0;
				bool casts_shadow = false;
				bool lightmapped = true;
				bool alpha_test = false;
				std::uint32_t uv_period[2] = { 1, 1 };
				float uv_origin[2] = { 0.0f, 0.0f };
				float uv_span[2] = { 1.0f, 1.0f };
				std::optional<std::array<bool, 2>> uv_clamp;
				std::optional<uv_bounds> used_uv;
				std::optional<uv_bounds> world_uv;
				std::optional<colour_range> used_colour;
				bool vertex_alpha = false;
				std::optional<alpha_table> vertex_alpha_map;
			};

			bool readable(const void* ptr, std::size_t size);

			bool keeps_source_vertices(const Material* material);

			void clear();
			void prepare(const GfxWorld* world, const std::vector<const Material*>& world_props = {});

			void set_world_usage(const Material* material, const uv_bounds& uv);

			void set_world_uv(const Material* material, const uv_bounds& uv);

			void plan_world_atlases(const std::vector<const Material*>& materials);

			const info& get(const Material* material);

			const info& get_model(const Material* material);

			std::tuple<unsigned char, unsigned char, std::string, std::string> model_draw_order(const Material* material);

			bool model_blocks_sun(const Material* material);

			bool world_drawable(const Material* material);

			bool receives_light(const Material* material);

			bool receives_decals(const Material* material);

			bool reveal_decal(const Material* material);

			std::unordered_map<const Material*, unsigned int> atlas_groups(const std::vector<const Material*>& materials,
				const std::unordered_map<const Material*, surface_usage>& used);

			std::map<std::string, std::vector<std::string>> atlas_report(const std::vector<const Material*>& materials,
				const std::unordered_map<const Material*, surface_usage>& used);

			void measure_rel_hdr_exposure(const GfxWorld* world);

			void dump_all(const GfxWorld* world);

			void dump_models(const std::vector<const Material*>& materials,
				const std::unordered_map<const Material*, surface_usage>& used);
		}
	}
}
