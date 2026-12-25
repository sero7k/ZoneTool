#pragma once

#include "../shader/shader.hpp"

namespace zonetool::h1::converter::s2::techset
{
	struct decl_stream
	{
		zonetool::s2::MaterialStreamRouting routing;
		std::string token;
	};

	zonetool::s2::MaterialVertexDeclaration* convert_decl(const MaterialVertexDeclaration* decl, const bool wind, const bool lightmap,
		const shader::self_visibility visibility);
	bool reads_lightmap_unwrap(const MaterialVertexDeclaration* decl);
	bool has_lightmap_stream(const zonetool::s2::MaterialVertexDeclaration* decl);
	bool has_vertex_lighting_stream(const zonetool::s2::MaterialVertexDeclaration* decl);
	void name_decls(const std::vector<zonetool::s2::MaterialTechniqueSet*>& pending_techsets, std::unordered_set<const void*>& global_shaders);
}
