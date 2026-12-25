#pragma once

#include <formats/dxbc_analysis.hpp>

namespace zonetool::iw7::converter::h1::techset::native
{
	using namespace dxbc;
	using namespace shader;

	enum engine_buffer_slot : std::uint32_t
	{
		SLOT_LIGHTMAP_PRIMARY = 2,
		SLOT_LIGHTMAP_SECONDARY = 3,
		SLOT_LIGHTMAP_NORMAL = 4,
		SLOT_PREVIOUS_POSITIONS = 5,
		SLOT_MODEL_PROBES = 20,
		SLOT_LIGHTS = 24,
		SLOT_SPOT_SHADOWS = 25,
		SLOT_REFLECTION_PROBES = 31,
		SLOT_REFLECTION_PROBE_MASK = 32,
		SLOT_REFLECTION_PROBE_LUMA = 33,
		SLOT_PARTICLES = 34,
		SLOT_LIGHT_TILE_MASK = 35,
		SLOT_LIGHT_CLUSTER_MASK = 36,
		SLOT_LIGHT_Z_BINS = 37,
	};

	enum reactive_motion_buffer : std::uint32_t
	{
		H1_REACTIVE_MOTION_BUFFER = 9,
		IW7_REACTIVE_MOTION_BUFFER = 11,
	};

	struct target_arg
	{
		arg_group group;
		zonetool::h1::MaterialShaderArgument arg;
	};

	using group_rows = std::array<std::uint32_t, ARG_GROUP_COUNT>;

	struct shader_stage
	{
		zonetool::h1::MaterialShaderStage flag;
		std::string name;
		alys::shader::shader_object program;
		std::vector<source_arg> source_args;
		std::vector<target_arg> target_args;
		group_rows* rows;
	};

	std::uint32_t add_temps(shader_stage& stage, std::uint32_t count);
	std::uint32_t find_input(shader_stage& stage, const char* name, std::uint32_t index);
	bool has_input(shader_stage& stage, const char* name, std::uint32_t index);
	alys::shader::operand_proxy::with_components position_input(shader_stage& stage);
	std::uint32_t read_pixel_input(shader_stage& stage, const char* name, std::uint32_t index, std::uint8_t mask);
	std::uint32_t find_free_texture(shader_stage& stage);
	std::uint32_t find_free_sampler(shader_stage& stage);

	std::optional<constant_row> find_code_constant(const shader_stage& stage, std::int32_t source);
	std::optional<std::uint32_t> find_code_texture(const shader_stage& stage, std::int32_t source);
	std::optional<std::uint32_t> find_code_sampler(const shader_stage& stage, std::int32_t source);
	std::optional<std::uint32_t> find_material_texture(const shader_stage& stage, std::uint32_t name_hash);
	void remove_source_arg(shader_stage& stage, std::uint8_t type, std::uint32_t slot);

	void add_code_constant(shader_stage& stage, const constant_row& constant, std::int32_t source, std::uint32_t row_count);
	constant_row bind_code_constant(shader_stage& stage, arg_group group, std::int32_t source, std::uint32_t row_count = 1);
	constant_row bind_material_constant(shader_stage& stage, const char* name);
	void bind_code_texture(shader_stage& stage, std::uint32_t slot, std::int32_t source);
	void bind_code_sampler(shader_stage& stage, std::uint32_t slot, std::int32_t source);
	void bind_material_texture(shader_stage& stage, std::uint32_t slot, const char* name);
	void bind_material_sampler(shader_stage& stage, std::uint32_t slot, const char* name);

	void declare_texture(shader_stage& stage, std::uint32_t slot, std::uint32_t dimension);
	void declare_sampler(shader_stage& stage, std::uint32_t slot, std::uint32_t mode);
	void insert_prologue(shader_stage& stage, const instruction_list& code);
}
