#pragma once

#include <DirectXTex.h>

namespace zonetool::iw7::converter::h1::map_data
{
	using texel = std::array<float, 4>;

	enum sampler : std::uint8_t
	{
		SAMPLER_POINT = zonetool::h1::SAMPLER_FILTER_NEAREST | zonetool::h1::SAMPLER_CLAMP_MASK,
		SAMPLER_LINEAR = zonetool::h1::SAMPLER_FILTER_LINEAR | zonetool::h1::SAMPLER_CLAMP_MASK,
		SAMPLER_LINEAR_MIPS = zonetool::h1::SAMPLER_FILTER_LINEAR | zonetool::h1::SAMPLER_MIPMAP_LINEAR | zonetool::h1::SAMPLER_CLAMP_MASK,
		SAMPLER_LINEAR_MIPS_WRAP = zonetool::h1::SAMPLER_FILTER_LINEAR | zonetool::h1::SAMPLER_MIPMAP_LINEAR,
	};

	DirectX::ScratchImage make_texture(DXGI_FORMAT format, std::size_t width, std::size_t height);
	DirectX::ScratchImage make_volume(DXGI_FORMAT format, std::size_t width, std::size_t height, std::size_t depth);
	DirectX::ScratchImage make_array(DXGI_FORMAT format, std::size_t width, std::size_t height, std::size_t slices, std::size_t levels);

	template <typename T>
	T* get_texels(const DirectX::ScratchImage& image)
	{
		return reinterpret_cast<T*>(image.GetPixels());
	}

	template <std::size_t RowDwords, typename T>
	DirectX::ScratchImage make_record_texture(const std::vector<T>& records) // texel y starts at dword y * RowDwords
	{
		std::array<float, sizeof(T) / sizeof(float) + 3> dwords{};
		const auto rows = sizeof(T) / sizeof(float) / RowDwords;
		auto image = make_texture(DXGI_FORMAT_R32G32B32A32_FLOAT, records.size(), rows);
		for (auto x = 0u; x < records.size(); x++)
		{
			std::memcpy(dwords.data(), &records[x], sizeof(T));
			for (auto y = 0u; y < rows; y++)
			{
				std::memcpy(get_texels<texel>(image) + y * records.size() + x, &dwords[y * RowDwords], sizeof(texel));
			}
		}

		return image;
	}

	void reset_registry(const GfxWorld* world);
	void clear_registry();
	std::string map_image_name(std::string_view name);
	void register_texture(const char* name, const std::string& image_name, sampler sampler_state);
	void add_map_texture(const char* name, const DirectX::ScratchImage& image, zonetool::h1::MapType map_type, sampler sampler_state);
	void add_constant(const char* name, const std::array<float, 4>& value);
}
