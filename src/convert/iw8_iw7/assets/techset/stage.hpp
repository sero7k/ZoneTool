#pragma once

#include <formats/iw7_iw8_shader.hpp>

namespace zonetool::iw8::converter::iw7::techset::native
{
	namespace target = zonetool::iw7;

	using namespace dxbc;
	using namespace iw7_iw8_shader;

	enum class geometry : std::uint8_t
	{
		world,
		model,
		quad, // engine geometry with an input assembler
		effect_quad,
		effect_mesh,
	};

	enum stage_slot : std::uint32_t
	{
		CODE_ROW_BASE = 4096, // rows of the stable buffer before the pass is packed, plus the IW7 code constant
		LOCAL_SLOT_BASE = 1000, // material textures before the slots are packed
		CODE_SLOT_BASE = 2000, // plus the IW7 code texture
		MATERIAL_SAMPLER_BASE = 100, // plus the IW8 sampler
		CODE_SAMPLER_BASE = 200, // plus the IW7 code sampler
	};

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
	};

	struct shader_stage
	{
		target::MaterialShaderStageFlags flag;
		std::string name;
		alys::shader::shader_object program;
		std::vector<MaterialShaderArgument> source_args;
		std::map<std::uint32_t, std::set<std::uint32_t>> texture_samplers; // IW8 samplers by material texture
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

	std::uint32_t code_slot(std::uint32_t source);
	constant_row code_row(std::uint32_t source);
	alys::shader::operand_proxy code_constant(std::uint32_t source);
	std::optional<std::uint32_t> find_stable_row(const shader_stage& stage, std::uint32_t source);
	std::optional<std::uint32_t> find_input(shader_stage& stage, const std::string& name, std::uint32_t index);
	void replace_stable_constant(shader_stage& stage, std::uint32_t source, std::uint32_t code_constant);
	void replace_stable_constant(shader_stage& stage, std::uint32_t source, const literal_row& values);
	void insert_before_return(shader_stage& stage, const instruction_list& code);
	void bind_material_resources(shader_stage& stage);
	void finish_stage(shader_stage& stage);
}
