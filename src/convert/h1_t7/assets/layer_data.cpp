#include <std_include.hpp>
#include "image.hpp"
#include "layer_data.hpp"
#include "techset.hpp"

namespace zonetool::h1::converter::t7::layer_data
{
	namespace
	{
		namespace target = zonetool::t7;

		using texel = std::array<std::uint32_t, 4>;
		std::vector<texel> texels;

		const Material* resolve(const Material* asset)
		{
			const auto* loaded = asset && !asset->techniqueSet ? static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, asset->name)) : nullptr;
			return loaded ? loaded : asset;
		}
	}

	std::uint32_t layout::get_texel_count() const
	{
		return (8 + this->uv_count * 8 + this->turn_count * 4 + (this->has_weights ? 4 : 0) + 15) / 16;
	}

	std::optional<layout> get_layout(const Material* material) // MTL_WORLDVERT_TxNyDz, in the order of the enum
	{
		material = resolve(material);
		auto format = material && material->techniqueSet ? static_cast<std::uint32_t>(material->techniqueSet->worldVertFormat) : 0u;
		if (format == MTL_WORLDVERT_T1)
		{
			return {};
		}

		format--;
		for (auto uvs = 2u; uvs <= 7; uvs++)
		{
			const auto depths = uvs + 1;
			const auto count = std::min(uvs, 5u) * depths;
			if (format < count)
			{
				const auto turns = format / depths;
				const auto has_weights = uvs >= 5;
				return layout{uvs - 1, turns, has_weights, (uvs - 1) * 8 + turns * 4 + (has_weights ? 4u : 0u) + format % depths * 4};
			}

			format -= count;
		}

		return {};
	}

	std::string get_image_name()
	{
		return "layers_" + filesystem::get_fastfile();
	}

	std::uint32_t get_stride(const Material* material)
	{
		const auto found = get_layout(material);
		const auto* techset = found ? techset::find(resolve(material), techset::mesh_kind::world) : nullptr;
		return techset && techset->layers ? found->stride : 0;
	}

	std::optional<std::uint32_t> add(const Material* material, const std::span<const std::uint8_t> layer_bytes, const std::span<const std::array<float, 2>> uvs)
	{
		const auto found = get_layout(material);
		if (!found || layer_bytes.size() != uvs.size() * found->stride)
		{
			return {};
		}

		const auto count = found->get_texel_count();
		const auto used = std::min<std::size_t>(count * sizeof(texel) - sizeof(uvs[0]), found->stride);
		const auto first = (texels.size() + count - 1) / count;
		texels.resize((first + uvs.size()) * count);
		for (auto i = std::size_t{0}; i < uvs.size(); i++)
		{
			auto* row = reinterpret_cast<std::uint8_t*>(&texels[(first + i) * count]);
			std::memcpy(row, uvs[i].data(), sizeof(uvs[i]));
			std::memcpy(row + sizeof(uvs[i]), layer_bytes.data() + i * found->stride, used);
		}

		return static_cast<std::uint32_t>(first);
	}

	void dump()
	{
		const auto height = std::max<std::size_t>((texels.size() + picture_width - 1) / picture_width, 1);
		if (height > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION)
		{
			ZONETOOL_ERROR("layers: %zu texels do not fit into one picture", texels.size());
			return;
		}

		texels.resize(height * picture_width);
		DirectX::ScratchImage picture;
		if (FAILED(picture.Initialize2D(DXGI_FORMAT_R32G32B32A32_UINT, picture_width, height, 1, 1)))
		{
			ZONETOOL_ERROR("layers: no picture of %u x %zu", picture_width, height);
			return;
		}

		std::memcpy(picture.GetPixels(), texels.data(), texels.size() * sizeof(texel));
		utils::memory::allocator allocator;
		const auto name = get_image_name();
		write_asset(target::ASSET_TYPE_IMAGE, image::convert(name, picture, target::IMG_SEMANTIC_2D, allocator), name);
		ZONETOOL_INFO("layers: picture \"%s\" of %u x %zu, %.1f MB", name.data(), picture_width, height, static_cast<double>(texels.size() * sizeof(texel)) / (1024 * 1024));
	}
}
