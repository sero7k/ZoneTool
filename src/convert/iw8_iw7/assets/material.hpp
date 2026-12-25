#pragma once

namespace zonetool::iw8::converter::iw7::material
{
	struct vertex_layers
	{
		unsigned int count{1};
		unsigned int normal_mask{};

		auto operator<=>(const vertex_layers&) const = default;
	};

	struct material_flags
	{
		unsigned char game_flags;
		unsigned char sort_key;
		unsigned char state_flags;
		unsigned char material_type;
		unsigned char render_flags;
	};

	struct constant_buffer_data
	{
		std::vector<unsigned char> vertex;
		std::vector<unsigned char> pixel;
		std::vector<unsigned short> vertex_offsets;
		std::vector<unsigned short> pixel_offsets;
	};

	bool uses_lightmap(const Material* asset);
	vertex_layers get_vertex_layers(const Material* asset);
	std::string get_vertex_lit_name(const std::string& name);
	bool dump(Material* asset, bool vertex_lit = false);
	bool dump_decal_volume(const Material* asset);
	std::string dump_effect(Material* asset, const Particle_MaterialData& emitter);
	bool is_lit_effect(const Material* asset, const Particle_MaterialData& emitter);
	bool is_directional_effect(const Material* asset, const Particle_MaterialData& emitter);
	bool is_unlit_effect(const Material* asset, const Particle_MaterialData& emitter);
}
