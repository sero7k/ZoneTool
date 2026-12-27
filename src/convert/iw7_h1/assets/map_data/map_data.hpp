#pragma once

namespace zonetool::iw7::converter::h1::map_data
{
	struct map_texture
	{
		const char* name;
		std::string image;
		zonetool::h1::IMG_TS semantic;
		unsigned char sampler_state;
	};

	struct map_constant
	{
		const char* name;
		std::array<float, 4> value;
	};

	struct static_model_lighting
	{
		std::uint32_t first_probe;
		std::uint32_t probe_count;
	};

	void build(GfxWorld* world, const ComWorld* com_world);
	void finish();

	const map_texture* find_texture(std::uint32_t name_hash);
	const map_constant* find_constant(std::uint32_t name_hash);

	static_model_lighting get_model_lighting(const GfxWorld* world, std::uint32_t static_model_index);
	std::uint32_t add_probe_tuple(const std::array<std::uint8_t, 4>& indices, const std::array<std::uint8_t, 4>& weights);
	std::array<std::uint16_t, 2> encode_probe_tuple(std::uint32_t tuple);
}
