#include <std_include.hpp>

#include "../include.hpp"
#include "techset.hpp"

#include <iw8/assets/material.hpp>

#include <formats/iw7_iw8_shader.hpp>

namespace zonetool::iw7::converter::iw8::techset
{
	namespace
	{
		namespace target = zonetool::iw8;

		unsigned short get_code_constant_rows(const unsigned short index)
		{
			return index == target::CONST_SRC_CODE_VIEW_PROJECTION_MATRIX ? 4 : 1;
		}

		unsigned short get_stable_size(const std::vector<target::MaterialShaderArgument>& args)
		{
			unsigned short rows = 0;
			for (const auto& arg : args)
			{
				if (arg.type == target::MTL_ARG_CODE_CONST)
				{
					rows = std::max<unsigned short>(rows, arg.dest + get_code_constant_rows(arg.index));
				}
			}

			return rows * 16;
		}

		std::uint16_t get_technique_flags(const technique_definition& definition)
		{
			const auto reads_scene = std::ranges::any_of(definition.args, [](const target::MaterialShaderArgument& arg)
			{
				return arg.type == target::MTL_ARG_CODE_TEXTURE && arg.index == iw7_iw8_shader::CODE_TEXTURE_RESOLVED_SCENE;
			});

			if (!reads_scene)
			{
				return 0;
			}

			return definition.state_bits.blendBits ? target::TECHNIQUE_FLAG_RESOLVED_SCENE : target::TECHNIQUE_FLAG_PREVIOUS_SCENE;
		}

		std::uint64_t get_pipeline_state_hash(const std::string& technique_name, const std::size_t format_index)
		{
			const auto hash = utils::cryptography::sha1::compute(technique_name + "_" + std::to_string(format_index));
			std::uint64_t value{};
			std::memcpy(&value, hash.data(), sizeof(value));
			return value;
		}
	}

	target::MaterialPixelShader* make_empty_pixel_shader(utils::memory::allocator& allocator)
	{
		auto* shader = allocator.allocate<target::MaterialPixelShader>();
		shader->name = "iw7_null_ps";
		shader->debugName = shader->name;
		return shader;
	}

	target::MaterialTechnique* make_technique(const technique_definition& definition, const std::string& suffix,
		target::MaterialVertexShader* vertex_shader, target::MaterialPixelShader* pixel_shader, utils::memory::allocator& allocator)
	{
		const auto name = definition.name + "_"s + suffix;

		auto* technique = allocator.allocate<target::MaterialTechnique>();
		technique->name = allocator.duplicate_string(name);
		technique->type = definition.type;
		technique->flags = get_technique_flags(definition);
		technique->pipelineStateInputLayoutCount = 1;

		std::memset(technique->vertexDeclInputLayout, 0xFF, sizeof(technique->vertexDeclInputLayout));
		for (const auto decl : definition.vertex_decls)
		{
			technique->vertexDeclInputLayout[decl] = 0;
		}

		const auto format_count = definition.render_target_formats.size();
		technique->pipelineStates = allocator.allocate_array<target::Packed128>(format_count);
		for (auto i = 0u; i < format_count; i++)
		{
			technique->pipelineStates[i].p0 = get_pipeline_state_hash(name, i);
		}

		technique->inputLayout = allocator.allocate<target::MaterialInputLayout>();
		std::memset(technique->inputLayout->elements, 0xFF, sizeof(technique->inputLayout->elements));
		technique->inputLayout->elementCount = static_cast<unsigned char>(definition.input_elements.size());
		std::ranges::copy(definition.input_elements, technique->inputLayout->elements);

		technique->vertexShader = vertex_shader;
		technique->pixelShader = pixel_shader;

		const auto never_args = std::ranges::count(definition.args, target::MTL_ARG_MATERIAL_CONST, &target::MaterialShaderArgument::type);
		const auto first_stable = definition.args.begin() + definition.prim_arg_count + definition.object_arg_count;
		technique->perPrimArgCount = definition.prim_arg_count;
		technique->perPrimArgSize = definition.prim_arg_count * sizeof(float[4][4]);
		technique->perObjArgCount = definition.object_arg_count;
		technique->perObjArgSize = definition.object_arg_count * 16;
		technique->stableArgCount = static_cast<unsigned char>(definition.args.end() - first_stable - never_args);
		technique->neverArgCount = static_cast<unsigned char>(never_args);
		technique->stableArgSize = get_stable_size({first_stable, definition.args.end()});
		technique->colorRtCount = definition.color_rt_count;
		technique->renderTargetFormatCount = static_cast<unsigned char>(format_count);
		technique->renderTargetFormats = allocator.allocate_array<target::MaterialRenderTargetFormat>(format_count);
		std::memcpy(technique->renderTargetFormats, definition.render_target_formats.data(), format_count * sizeof(target::MaterialRenderTargetFormat));

		technique->customBufferFlags = definition.custom_buffer_flags;
		technique->precompiledIndex = definition.precompiled_index;
		technique->stateBits = definition.state_bits;

		technique->args = allocator.allocate_array<target::MaterialShaderArgument>(definition.args.size());
		std::memcpy(technique->args, definition.args.data(), definition.args.size() * sizeof(target::MaterialShaderArgument));
		return technique;
	}

}
