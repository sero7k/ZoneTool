#include <std_include.hpp>

#include "../../include.hpp"
#include "../gfximage.hpp"
#include "map_data.hpp"
#include "texture.hpp"

namespace zonetool::iw7::converter::h1::map_data
{
	namespace
	{
		std::string map_name;
		std::unordered_map<std::uint32_t, map_texture> textures;
		std::unordered_map<std::uint32_t, map_constant> constants;

		std::uint32_t hash_name(const std::string_view name)
		{
			auto hash = 0u;
			for (const auto c : name)
			{
				hash = (static_cast<std::uint8_t>(c) | 0x20) ^ (hash * 33);
			}

			return hash;
		}

		DirectX::ScratchImage check_image(DirectX::ScratchImage image, const HRESULT result)
		{
			if (FAILED(result))
			{
				throw std::runtime_error("map data: cannot allocate a map texture");
			}

			std::memset(image.GetPixels(), 0, image.GetPixelsSize());
			return image;
		}
	}

	DirectX::ScratchImage make_texture(const DXGI_FORMAT format, const std::size_t width, const std::size_t height)
	{
		return make_array(format, width, height, 1, 1);
	}

	DirectX::ScratchImage make_volume(const DXGI_FORMAT format, const std::size_t width, const std::size_t height, const std::size_t depth)
	{
		DirectX::ScratchImage image;
		const auto result = image.Initialize3D(format, width, height, depth, 1);
		return check_image(std::move(image), result);
	}

	DirectX::ScratchImage make_array(const DXGI_FORMAT format, const std::size_t width, const std::size_t height, const std::size_t slices, const std::size_t levels)
	{
		DirectX::ScratchImage image;
		const auto result = image.Initialize2D(format, width, height, slices, levels);
		return check_image(std::move(image), result);
	}

	void reset_registry(const GfxWorld* world)
	{
		clear_registry();
		map_name = world->baseName;
	}

	void clear_registry()
	{
		textures.clear();
		constants.clear();
	}

	std::string map_image_name(const std::string_view name)
	{
		return std::format("{}_{}", map_name, name);
	}

	void register_texture(const char* name, const std::string& image_name, const sampler sampler_state)
	{
		textures.insert_or_assign(hash_name(name), map_texture{name, image_name, zonetool::h1::TS_2D, sampler_state});
	}

	void add_map_texture(const char* name, const DirectX::ScratchImage& image, const zonetool::h1::MapType map_type, const sampler sampler_state)
	{
		if (const auto dumped = gfximage::dump_texture(map_image_name(name), image, map_type))
		{
			register_texture(name, *dumped, sampler_state);
		}
	}

	void add_constant(const char* name, const std::array<float, 4>& value)
	{
		constants.insert_or_assign(hash_name(name), map_constant{name, value});
	}

	const map_texture* find_texture(const std::uint32_t name_hash)
	{
		const auto itr = textures.find(name_hash);
		return itr == textures.end() ? nullptr : &itr->second;
	}

	const map_constant* find_constant(const std::uint32_t name_hash)
	{
		const auto itr = constants.find(name_hash);
		return itr == constants.end() ? nullptr : &itr->second;
	}
}
