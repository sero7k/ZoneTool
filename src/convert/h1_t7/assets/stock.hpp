#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::stock
{
	struct shell // engine part of a BO3 material: vertex, depth and shadow shaders, fields without a source in MWR
	{
		const zonetool::t7::MaterialTechniqueSet* techset;
		const zonetool::t7::Material* material;
	};

	std::optional<shell> find_shell(const std::string& techset_name);
	const void* find_first(zonetool::t7::XAssetType type, const std::function<bool(const void* header)>& matches); // in the zones of the shells
	const void* find_asset(zonetool::t7::XAssetType type, const std::string& name); // in the zones that every map has loaded, no references

	template <typename T>
	T* make_shader(const T* stock, const std::string& name, const std::string& program, utils::memory::allocator& allocator)
	{
		auto* shader = allocator.allocate<T>();
		*shader = *stock;
		shader->name = allocator.duplicate_string(name);
		shader->extraDef = nullptr;
		auto& definition = shader->prog.loadDef;
		definition.program = allocator.allocate_array<zonetool::t7::byte>(program.size());
		std::memcpy(definition.program, program.data(), program.size());
		definition.programSize = static_cast<zonetool::t7::uint>(program.size());
		definition.microCodeCrc = 0;
		return shader;
	}

	template <typename T>
	std::string get_program(const T* shader)
	{
		return {reinterpret_cast<const char*>(shader->prog.loadDef.program), shader->prog.loadDef.programSize};
	}
}
