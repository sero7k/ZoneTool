#pragma once

#include <formats/iw7_iw8_shader.hpp>

namespace zonetool::iw7::converter::iw8::techset::native
{
	using namespace dxbc;
	using namespace iw7_iw8_shader;
	using namespace shader;

	enum class geometry : std::uint8_t
	{
		world,
		brush,
		static_model,
		dynamic_model,
		glass_piece,
		effect_quad,
		effect_mesh,
		sun_sprite,
		interface_2d,
	};

	enum class model_motion : std::uint8_t
	{
		none,
		rigid,
		skinned,
	};

	struct prepass_options
	{
		model_motion motion;
		bool object_id;
	};

	enum stable_row : std::uint32_t
	{
		STABLE_ROW_VIEW_PROJECTION = 0,
		STABLE_ROW_GAME_TIME = 4,
		STABLE_ROW_CAMERA_OFFSET = 5,
		STABLE_ROW_RENDER_TARGET_SIZE = 6,
		STABLE_ROW_RESOLUTION_SCALE = 7,
		STABLE_ROW_CAMERA_POSITION = 8,
		STABLE_ROW_PREVIOUS_VIEW_PROJECTION = 9,
		STABLE_ROW_PREVIOUS_CAMERA_OFFSET = 13,
	};

	enum model_data : std::uint32_t // texels of the static model data texture, texel 0 holds the first texel of each table
	{
		MODEL_DATA_INSTANCES = 0, // SH_PROBE_PARAMS
		MODEL_DATA_SURFACES = 1, // first vertex
		MODEL_DATA_PROBES = 2,
		MODEL_DATA_WIDTH = 4096,
	};

	enum world_layer_data : std::uint32_t // GfxWorldSurfData::normalTransformOffset
	{
		WORLD_SECOND_COLOR_INDEX = 6,
	};

	inline constexpr auto model_data_name = "iw7ModelData";
	inline constexpr auto thin_film_name = "iw7ThinFilmLut";
	inline constexpr auto sky_rotation_names = std::to_array<const char*>({"iw7SkyRotation0", "iw7SkyRotation1", "iw7SkyRotation2"});
	inline constexpr auto sky_color_scale_name = "iw7SkyColorScale";
	inline constexpr auto atlas_size_name = "iw7AtlasSize"; // columns, rows, 1 / columns, 1 / rows
	inline constexpr auto atlas_indexing_name = "iw7AtlasIndexing"; // frame count, column mask, column shift

	inline constexpr auto IW7_CONSTANT_BUFFER_BASE = 64u; // before the constants are converted

	enum iw7_texture_slot : std::uint32_t
	{
		IW7_SLOT_LIGHTMAP_PRIMARY = 2,
		IW7_SLOT_LIGHTMAP_SECONDARY = 3,
		IW7_SLOT_LIGHTMAP_NORMAL = 4,
		IW7_SLOT_MODEL_PROBES = 20,
		IW7_SLOT_LIGHTS = 24,
		IW7_SLOT_SPOT_SHADOWS = 25,
		IW7_SLOT_REFLECTION_PROBES = 31,
		IW7_SLOT_REFLECTION_PROBE_MASKS = 32,
		IW7_SLOT_REFLECTION_PROBE_LUMA = 33,
		IW7_SLOT_EFFECT_QUADS = 34,
		IW7_SLOT_LIGHT_TILES = 35,
		IW7_SLOT_LIGHT_CLUSTERS = 36,
		IW7_SLOT_LIGHT_Z_BINS = 37,
		LOCAL_SLOT_BASE = 200, // before the slots are packed
		LOCAL_SLOT_LIGHTMAP_PRIMARY = 230,
		LOCAL_SLOT_LIGHTMAP_SECONDARY,
		LOCAL_SLOT_LIGHTMAP_NORMAL,
		LOCAL_SLOT_SCREEN_TILES,
		LOCAL_SLOT_MODEL_DATA,
		LOCAL_SLOT_QUADS,
		LOCAL_SLOT_SCENE_COLOR,
		LOCAL_SLOT_SCENE_DEPTH,
		LOCAL_SLOT_EFFECT_LIGHTMAP,
		LOCAL_SLOT_THIN_FILM,
		LOCAL_SLOT_LIGHT_GRID_PLANES,
		LOCAL_SLOT_LIGHT_GRID_TRANSFORMS,
		LOCAL_SLOT_GLASS_VERTICES,
		LOCAL_SLOT_OUTPUT_LUT,
	};

	struct resource_binding
	{
		zonetool::iw8::MaterialArgumentType type;
		std::uint32_t source; // code index or name hash
	};

	struct shader_stage
	{
		zonetool::iw8::MaterialShaderStageFlags flag;
		std::string name;
		alys::shader::shader_object program;
		std::vector<source_arg> source_args;
		std::map<std::uint32_t, resource_binding> resources; // by slot
		std::map<std::uint32_t, std::uint32_t> material_constants; // name hash by row
		std::optional<zonetool::iw8::ShaderCodeConstants> prim_constant;
		zonetool::iw8::ShaderCodeConstants object_constant = zonetool::iw8::CONST_SRC_CODE_OBJECT_ID;
		instruction_list prologue;
		instruction_list declarations;

		instruction_list& instructions()
		{
			return this->program.get_instructions();
		}

		template <typename Callback>
		void add_prologue(Callback&& emit)
		{
			std::ranges::move(assemble(emit), std::back_inserter(this->prologue));
		}

		template <typename Callback>
		void declare(Callback&& emit)
		{
			std::ranges::move(assemble(emit), std::back_inserter(this->declarations));
		}
	};

	std::optional<std::uint32_t> find_code_texture(const shader_stage& stage, std::int32_t source);
	std::optional<constant_row> find_code_constant(const shader_stage& stage, std::int32_t source);
	std::uint32_t get_output_count(shader_stage& stage);
	std::uint32_t add_material_constant(shader_stage& stage, std::string_view name);
	void finish_stage(shader_stage& stage);
	void add_stage_args(const shader_stage& stage, const std::vector<std::uint32_t>& textures, const std::vector<std::uint32_t>& constants,
		std::vector<zonetool::iw8::MaterialShaderArgument>& args);
}
