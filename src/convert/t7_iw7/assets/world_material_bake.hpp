#pragma once

#include "world_material.hpp"
#include "material_texture.hpp"

namespace zonetool::t7
{
	namespace converter::iw7::gpu_eval
	{
		class context;
	}

	namespace converter::iw7::world_material::bake
	{
		struct sample_map
		{
			float m[6] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
			std::int32_t offset[2] = { 0, 0 };
		};

		struct plan
		{
			bool supported = false;
			std::string reason;

			std::string techset;
			std::uint32_t uv_period[2] = { 1, 1 };
			float uv_origin[2] = { 0.0f, 0.0f };
			float uv_span[2] = { 1.0f, 1.0f };
			bool uv_clamp[2] = { false, false };
			bool windowed = false;
			std::string size_from;
			std::uint32_t width = 0;
			std::uint32_t height = 0;
			std::uint32_t reduced = 0;

			struct uv_constant
			{
				std::string name;
				std::uint32_t component;
				float value;
			};
			std::vector<uv_constant> uv_constants;

			bool alpha_test = false;
			bool decal = false;
			bool surface = false;
			std::string surface_sources;
			bool opaque_surface = false;
			bool skin = false;
			bool gtao = false;
			bool unlit_emissive = false;
			bool eye = false;
			bool water = false;
			bool multiply = false;
			bool identity = false;
			bool vertex_alpha = false;

			bool surface_coverage() const
			{
				return this->surface && (!this->opaque_surface || this->alpha_test);
			}
			bool premultiplied = false;
			bool reveal_decal = false;
			bool forward_emissive = false;
			std::string base_techset;
			bool reveal = false;
			std::optional<alpha_table> vertex_alpha_map;
			sample_map coverage_map;
			sample_map reveal_map;
			bool coverage_program = false;
			bool detail = false;
			bool flat_detail = false;
			bool occlusion = false;
			bool coloured_specular = false;

			bool writes_normal = true;
			bool writes_gloss = true;
			bool writes_specular = true;
			bool writes_occlusion = true;
		};

		const plan& get_plan(const Material* material, const info& inf);

		struct alpha_mask
		{
			std::shared_ptr<const material_texture::decoded> image;
			std::uint32_t channel = 3;
			material_texture::address_mode u = material_texture::address_mode::wrap;
			material_texture::address_mode v = material_texture::address_mode::wrap;
			sample_map map;
		};
		std::optional<alpha_mask> alpha_mask_of(const Material* material, const std::string& technique = "gbuffer");
		bool shadow_discarded(const Material* material);

		std::string bo3_template(const Material* material);

		MaterialTechniqueSet* sibling_of_missing_techset(const Material* material);

		bool additive_decal(const Material* material);

		bool writes_backlit(const Material* material);

		void set_underlying_gloss(float gloss);

		void set_rel_hdr_exposure(std::unordered_map<const Material*, float> values, float other);

		float get_rel_hdr_exposure(const Material* material = nullptr);

		float estimate_underlying_gloss(const std::vector<const Material*>& materials);

		struct worker
		{
			worker();
			~worker();

			std::unique_ptr<gpu_eval::context> gpu;
			const void* bound = nullptr;
			int pack_checked[2] = { 0, 0 };
		};

		bool write_material(const Material* material, const info& inf, worker& w);

		std::array<float, 3> transmitted_share(const Material* material, worker& w);

		struct atlas_slot // IW7 image pool is 15616 (0x1403B7590): model materials share atlas images
		{
			std::string cs;
			std::string ng;
			std::string a;
			std::uint32_t columns = 1;
			std::uint32_t rows = 1;
			std::uint32_t column = 0;
			std::uint32_t row = 0;
			std::uint32_t tile_width = 0;
			std::uint32_t tile_height = 0;
		};

		bool atlas_tile(const Material* material, const info& inf, std::uint32_t& width, std::uint32_t& height, bool& alpha_tested,
			std::string* why = nullptr);

		void set_atlas(const Material* material, const info& inf, const atlas_slot& slot);

		void flush_atlases();

		void try_reuse_atlases();

		bool is_atlas_cached(const Material* material, bool model);

		void share_atlas_materials();

		void share_identical_images();

		void fit_streamed_images_to_memory();

		void reset_cache_stats();

		std::string cache_report();

		void collect_written_techsets(std::set<std::string>& out);

		void collect_written_material_names(std::set<std::string>& out);

		void load_flipbook_cache(bool populate_map = false);

		void save_flipbook_cache();

		void refresh_material_cache(const std::string& name);

		void write_stock_material(const std::string& name, const std::string& techset,
			const std::vector<std::pair<std::uint32_t, std::string>>& images);

		struct effect_globals
		{
			float hdr_scale = 1.0f;
			bool old_hdr_scale = false;
			float desaturation = 0.0f;
			float gloss = 0.0f;
			std::array<float, 4> levels = { 0.0f, 1.0f, 0.0f, 1.0f };
			std::array<float, 2> distortion_scale = { 0.0f, 0.0f };
		};
		effect_globals read_effect_globals(const Material* material);
		float read_shadow_opacity(const Material* material);

		struct water_globals
		{
			float opacity = 1.0f;
			std::array<std::array<float, 4>, 64> view_colour{};
			std::shared_ptr<const material_texture::texture> depth_ramp;
			std::shared_ptr<const material_texture::texture> flow;
			std::shared_ptr<const material_texture::texture> foam;
			float foam_scale = 0.0f;
			std::array<float, 2> foam_power{};
			float foam_feather = 0.0f;
			std::array<std::array<float, 2>, 4> foam_tiling{};
			std::array<std::array<float, 2>, 4> foam_speed{};
		};
		water_globals read_water_globals(const Material* material);

		enum class effect_texel
		{
			colour,
			emissive_colour,
			emissive_mask,
			distortion,
			flare,
		};

		struct effect_image
		{
			std::uint32_t slot = 0;
			std::string name;
			effect_texel texel = effect_texel::colour;
		};

		struct effect_material_def
		{
			std::string name;
			std::string techset;
			const Material* source = nullptr;
			const GfxImage* source_image = nullptr;
			std::vector<std::pair<std::uint32_t, std::array<float, 4>>> constants;
			std::vector<effect_image> images;
			bool frame_blend = false;
			bool old_hdr_scale = false;
			std::vector<std::uint32_t> frames;
			std::uint32_t source_columns = 1;
			std::uint32_t source_rows = 1;
		};

		void write_effect_material(const effect_material_def& def, worker& w);

		std::size_t image_bytes();

		struct flipbook_screen
		{
			std::string material_name;
			std::string vfx_material;
			std::string sheet_image;
			unsigned int rows = 1;
			unsigned int cols = 1;
			float fps = 10.0f;
			float emissive = 1.0f;
		};

		const std::unordered_map<const Material*, flipbook_screen>& flipbook_screens();

		std::string stage_report();

		void clear();
	}
}
