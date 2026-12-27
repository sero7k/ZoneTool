#pragma once

#include "program_analysis.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	using alys::shader::detail::instruction_t;
	using alys::shader::detail::operand_t;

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

	enum arg_group : std::uint32_t
	{
		ARG_GROUP_PER_PRIM,
		ARG_GROUP_PER_OBJECT,
		ARG_GROUP_STABLE,
		ARG_GROUP_COUNT,
		MATERIAL_CONSTANT_BUFFER = 3,
	};

	struct source_arg
	{
		arg_group group;
		MaterialShaderArgument arg;
	};

	struct target_arg
	{
		arg_group group;
		zonetool::h1::MaterialShaderArgument arg;
	};

	struct constant_row
	{
		std::uint32_t buffer;
		std::uint32_t row;
	};

	using literal_row = std::array<std::uint32_t, 4>;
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

	literal_row float_row(float x, float y, float z, float w);

	std::uint32_t add_temps(shader_stage& stage, std::uint32_t count);
	std::uint32_t find_input(shader_stage& stage, const char* name, std::uint32_t index);
	bool has_input(shader_stage& stage, const char* name, std::uint32_t index);
	alys::shader::operand_proxy::with_components position_input(shader_stage& stage);
	std::uint32_t read_pixel_input(shader_stage& stage, const char* name, std::uint32_t index, std::uint8_t mask);
	std::vector<source_arg> collect_args(const MaterialPass& pass, std::uint8_t stage);
	std::uint32_t find_free_texture(shader_stage& stage);
	std::uint32_t find_free_sampler(shader_stage& stage);

	std::optional<constant_row> find_code_constant(const shader_stage& stage, std::int32_t source);
	std::optional<std::uint32_t> find_code_texture(const shader_stage& stage, std::int32_t source);
	std::optional<std::uint32_t> find_code_sampler(const shader_stage& stage, std::int32_t source);
	std::optional<std::uint32_t> find_material_texture(const shader_stage& stage, std::uint32_t name_hash);
	void remove_source_arg(shader_stage& stage, std::uint8_t type, std::uint32_t slot);

	std::uint32_t hash_name(const char* name);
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
	void replace_range(instruction_list& instructions, std::size_t begin, std::size_t end, const instruction_list& code);
	void replace_constant(instruction_list& instructions, const constant_row& constant, const literal_row& values);
	void replace_constant(instruction_list& instructions, const constant_row& constant, const constant_row& value);
	void remove_unused_declarations(instruction_list& instructions);

	bool reads_resource(const instruction_t& instruction, std::uint32_t slot);
	bool reads_temp(const instruction_t& instruction, std::uint32_t temp, std::uint8_t mask);
	bool writes_temp(const instruction_t& instruction, std::uint32_t temp, std::uint8_t mask);
	bool reads_constant(const instruction_t& instruction, const constant_row& constant);
	bool is_structured_load(const instruction_t& instruction, std::uint32_t slot);
	std::uint32_t literal_offset(const operand_t& operand);
	std::size_t find_block_end(const instruction_list& instructions, std::size_t begin);
	std::optional<std::size_t> find_block_else(const instruction_list& instructions, std::size_t begin, std::size_t end);
	instruction_list get_else_code(const instruction_list& instructions, std::size_t begin, std::size_t end);

	alys::shader::operand_proxy constant_operand(const constant_row& constant);
	void emit_bytes_to_dword(alys::shader::assembler& a, std::uint32_t temp);
	void emit_halves_to_dwords(alys::shader::assembler& a, std::uint32_t temp);

	template <typename Callback>
	instruction_list assemble(Callback&& emit)
	{
		alys::shader::shader_object scratch;
		auto assembler = scratch.get_assembler();
		emit(assembler);
		return scratch.get_instructions();
	}
}
