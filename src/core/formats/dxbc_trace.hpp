#pragma once

namespace dxbc
{
	enum class value_kind : std::uint8_t
	{
		unknown,
		literal,
		input,
		constant,
		sample,
		add,
		multiply,
	};

	struct value // one component of a register, as an expression
	{
		value_kind kind;
		bool negative;
		std::uint8_t component;
		std::uint32_t index; // register of an input, texture of a sample, byte offset of a constant
		float number;
		std::vector<std::uint32_t> operands;
	};

	class pixel_shader // straight line trace of a shader model 5 pixel shader
	{
	public:
		pixel_shader(const std::uint8_t* bytecode, std::size_t size, std::uint32_t constant_buffer);

		std::vector<value> values;
		std::map<std::pair<std::uint32_t, std::uint32_t>, std::uint32_t> outputs; // register and component
		std::uint32_t color_mask = 0; // components of COLOR0 that the shader reads

		std::vector<std::uint32_t> find_all(std::uint32_t root) const;
		std::vector<std::uint32_t> flatten(std::uint32_t root, value_kind kind) const;
		bool reads_texture(std::uint32_t root, std::uint32_t texture) const;
	};
}
