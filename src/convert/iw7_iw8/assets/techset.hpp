#pragma once

#include <utils/cryptography.hpp>

namespace zonetool::iw7::converter::iw8::techset
{
	struct technique_definition
	{
		zonetool::iw8::MaterialTechniqueType type;
		const char* name;
		const char* vertex_entry;
		const char* pixel_entry;
		std::vector<zonetool::iw8::MaterialRenderTargetFormat> render_target_formats;
		unsigned char color_rt_count;
		std::uint64_t custom_buffer_flags;
		unsigned char precompiled_index;
		zonetool::iw8::GfxStateBits state_bits;
		std::vector<zonetool::iw8::MaterialShaderArgument> args; // object arguments first
		std::vector<unsigned char> vertex_decls;
		unsigned char prim_arg_count;
		unsigned char object_arg_count;
		std::vector<unsigned char> input_elements;
	};

	zonetool::iw8::MaterialPixelShader* make_empty_pixel_shader(utils::memory::allocator& allocator);
	zonetool::iw8::MaterialTechnique* make_technique(const technique_definition& definition, const std::string& suffix,
		zonetool::iw8::MaterialVertexShader* vertex_shader, zonetool::iw8::MaterialPixelShader* pixel_shader, utils::memory::allocator& allocator);

	template <typename Shader>
	Shader* make_shader(const std::string& program, utils::memory::allocator& allocator)
	{
		auto* shader = allocator.allocate<Shader>();
		shader->name = allocator.duplicate_string(utils::cryptography::sha1::compute(program, true).substr(0, 32));
		shader->debugName = shader->name;
		shader->prog.loadDef.program = allocator.allocate_array<char>(program.size());
		std::memcpy(shader->prog.loadDef.program, program.data(), program.size());
		shader->prog.loadDef.programSize = static_cast<unsigned int>(program.size());
		return shader;
	}
}
