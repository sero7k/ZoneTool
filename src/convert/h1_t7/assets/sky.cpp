#include <std_include.hpp>
#include "comworld/light_shape.hpp"
#include "hdr_cube.hpp"
#include "image.hpp"
#include "sky.hpp"
#include "stock.hpp"

#include <t7/sun_volume.hpp>

namespace zonetool::h1::converter::t7::sky
{
	namespace
	{
		namespace target = zonetool::t7;
		namespace sun_volume = target::sun_volume;

		using geometry::vec3;

		constexpr auto picture_width = 4096u;
		constexpr auto picture_height = picture_width / 2;
		constexpr auto pi = std::numbers::pi_v<float>;
		constexpr auto color_parameters = 3379990750u; // hdrColorParm: scale, bias
		constexpr auto sky_techset = "mc/sky_latlong_parallax_hdr#e6142445";

		template <typename T>
		const T* find_loaded(const XAssetType type, const T* asset)
		{
			const auto* loaded = asset && asset->name ? static_cast<const T*>(db_find_asset(type, asset->name + (asset->name[0] == ',' ? 1 : 0))) : nullptr;
			return loaded ? loaded : asset;
		}

		std::array<float, 2> read_color_parameters(const GfxWorld* world, const GfxSky& sky)
		{
			for (const auto& surface : std::span(world->dpvs.surfaces, world->surfaceCount))
			{
				const auto* material = surface.material ? find_loaded(ASSET_TYPE_MATERIAL, surface.material) : nullptr;
				const auto shows_sky = material && std::ranges::any_of(std::span(material->textureTable, material->textureCount), [&sky](const MaterialTextureDef& texture)
				{
					return texture.u.image && texture.u.image->name && sky.skyImage && sky.skyImage->name && std::string_view(texture.u.image->name) == sky.skyImage->name;
				});
				for (auto i = 0u; shows_sky && material->constantTable && i < material->constantCount; i++)
				{
					if (material->constantTable[i].nameHash == color_parameters)
					{
						return {material->constantTable[i].literal[0], material->constantTable[i].literal[1]};
					}
				}
			}

			ZONETOOL_WARNING("sky: the material of MWR has no hdrColorParm, the picture is taken as it is");
			return {1.0f, 0.0f};
		}

		std::vector<vec3> make_picture(const picture& source) // middle column: +x
		{
			std::vector<vec3> texels;
			texels.reserve(static_cast<std::size_t>(picture_width) * picture_height);
			for (auto y = 0u; y < picture_height; y++)
			{
				const auto height = (static_cast<float>(y) + 0.5f) / static_cast<float>(picture_height) * pi;
				for (auto x = 0u; x < picture_width; x++)
				{
					const auto azimuth = (0.5f - (static_cast<float>(x) + 0.5f) / static_cast<float>(picture_width)) * 2.0f * pi;
					const vec3 direction{std::sin(height) * std::cos(azimuth), std::sin(height) * std::sin(azimuth), std::cos(height)};
					texels.push_back(source.sample(direction));
				}
			}

			return texels;
		}

		struct resource_definitions // RDEF chunk of a shader model 5 program
		{
			std::span<const std::uint8_t> chunk;

			std::uint32_t read(const std::size_t offset) const
			{
				std::uint32_t value{};
				if (offset + sizeof(value) <= this->chunk.size())
				{
					std::memcpy(&value, this->chunk.data() + offset, sizeof(value));
				}

				return value;
			}

			std::string_view text(const std::size_t offset) const
			{
				const auto* start = reinterpret_cast<const char*>(this->chunk.data()) + offset;
				return offset < this->chunk.size() ? std::string_view(start, strnlen(start, this->chunk.size() - offset)) : std::string_view();
			}
		};

		std::optional<std::uint32_t> find_global(const target::MaterialPixelShader* shader, const std::string_view name)
		{
			const auto& program = shader->prog.loadDef;
			const resource_definitions file{{reinterpret_cast<const std::uint8_t*>(program.program), program.programSize}};
			for (auto i = 0u; i < file.read(28); i++)
			{
				const auto offset = file.read(32 + i * 4);
				if (!file.text(offset).starts_with("RDEF") || offset + 8 > file.chunk.size())
				{
					continue;
				}

				const resource_definitions definitions{file.chunk.subspan(offset + 8)};
				for (auto buffer = 0u; buffer < definitions.read(0); buffer++)
				{
					const auto entry = definitions.read(4) + buffer * 24;
					for (auto variable = 0u; definitions.text(definitions.read(entry)) == "$Globals" && variable < definitions.read(entry + 4); variable++)
					{
						const auto value = definitions.read(entry + 8) + variable * 40;
						if (definitions.text(definitions.read(value)) == name)
						{
							return definitions.read(value + 4);
						}
					}
				}
			}

			return {};
		}

		bool set_sky_scale(const stock::shell& shell, target::Material* material, const float scale, utils::memory::allocator& allocator)
		{
			auto written = false;
			for (auto i = 0u; i < std::size(material->constantBufferInfo.constantBuffers); i++)
			{
				const auto* technique = shell.techset->techniques[i];
				const auto* shader = technique ? technique->drawMethods[0].pixelShader : nullptr;
				const auto offset = shader && shader->prog.loadDef.program ? find_global(shader, "skyScale") : std::nullopt;
				for (auto& buffer : material->constantBufferInfo.constantBuffers[i].psStatic)
				{
					if (!offset || !buffer || !buffer->data.loadDef.initData || *offset + sizeof(scale) > buffer->data.loadDef.initDataSize)
					{
						continue;
					}

					const auto size = buffer->data.loadDef.initDataSize;
					auto* converted = allocator.allocate<target::MaterialStaticConstantBuffer>();
					*converted = *buffer;
					converted->name = material->info.name;
					converted->data.loadDef.initData = allocator.allocate_array<target::byte>(size);
					std::memcpy(converted->data.loadDef.initData, buffer->data.loadDef.initData, size);
					float stock_scale;
					std::memcpy(&stock_scale, converted->data.loadDef.initData + *offset, sizeof(stock_scale));
					std::memcpy(converted->data.loadDef.initData + *offset, &scale, sizeof(scale));
					ZONETOOL_INFO("sky: scale %g in technique %u, stock %g", scale, i, stock_scale);
					buffer = converted;
					written = true;
				}
			}

			return written;
		}

		std::string dump_material(const std::string& map_name, const std::string& image_name) // TODO: stock BO3 sky shader, convert natively
		{
			const auto shell = stock::find_shell(sky_techset);
			if (!shell || shell->material->textureCount != 1)
			{
				ZONETOOL_WARNING("sky \"%s\": BO3 has no material for a latitude picture", map_name.data());
				return {};
			}

			utils::memory::allocator allocator;
			auto* converted = allocator.allocate<target::Material>();
			*converted = *shell->material;
			const auto name = "mc/mtl_skybox_" + map_name;
			converted->info.name = allocator.duplicate_string(name);
			converted->enemyMaterial = nullptr;
			converted->techniqueSet = allocator.allocate<target::MaterialTechniqueSet>();
			converted->techniqueSet->name = allocator.duplicate_string(sky_techset);
			converted->textureTable = allocator.allocate<target::MaterialTextureDef>();
			*converted->textureTable = *shell->material->textureTable;
			converted->textureTable->image = allocator.allocate<target::GfxImage>();
			converted->textureTable->image->name = allocator.duplicate_string(image_name);
			if (!set_sky_scale(*shell, converted, 1.0f / comworld::light_shape::bo3_light_scale, allocator))
			{
				ZONETOOL_WARNING("sky \"%s\": skyScale is not found, the sky keeps the stock brightness", map_name.data());
			}

			if (mark_written(target::ASSET_TYPE_TECHNIQUE_SET, sky_techset))
			{
				write_asset(target::ASSET_TYPE_TECHNIQUE_SET, const_cast<target::MaterialTechniqueSet*>(shell->techset), sky_techset);
			}

			write_asset(target::ASSET_TYPE_MATERIAL, converted, name);
			return name;
		}

		bool dump_model(const std::string& name, const std::string& material_name) // TODO: stock BO3 sky mesh, it is skinned to the eye
		{
			const auto* source = static_cast<const target::XModel*>(stock::find_first(target::ASSET_TYPE_XMODEL, [](const void* header)
			{
				const auto* model = static_cast<const target::XModel*>(header);
				return model->name && std::string_view(model->name).starts_with("skybox_") && model->numLods == 1 && model->meshes[0] && model->meshes[0]->name && model->meshes[0]->name[0] != ','
					&& model->meshMaterials && model->meshMaterials[0].numMaterials == 1;
			}));
			if (!source)
			{
				ZONETOOL_WARNING("sky: no stock BO3 sky mesh for \"%s\"", name.data());
				return false;
			}

			utils::memory::allocator allocator;
			auto* converted = allocator.allocate<target::XModel>();
			*converted = *source;
			converted->name = allocator.duplicate_string(name);
			converted->meshMaterials = allocator.allocate<target::XModelMeshMaterials>();
			*converted->meshMaterials = source->meshMaterials[0];
			converted->meshMaterials->materials = allocator.allocate<target::Material*>();
			converted->meshMaterials->materials[0] = allocator.allocate<target::Material>();
			converted->meshMaterials->materials[0]->info.name = allocator.duplicate_string(material_name);
			write_asset(target::ASSET_TYPE_XMODELMESH, source->meshes[0], source->meshes[0]->name);
			write_asset(target::ASSET_TYPE_XMODEL, converted, name);
			ZONETOOL_INFO("sky: model \"%s\" with the mesh of the stock \"%s\"", name.data(), source->name);
			return true;
		}
	}

	vec3 picture::sample(const vec3& direction) const
	{
		auto color = this->cube.sample(direction, 0.0f);
		std::ranges::transform(color, color.begin(), [&](const float value) { return value * this->parameters[0] + this->parameters[1]; });
		return this->fog ? fog::add_to_sky(*this->fog, direction, color) : color;
	}

	std::optional<picture> read(const map_source& map, const std::optional<fog::fog_model>& fog)
	{
		const auto* world = map.gfx_world;
		const auto* image = world->skyCount ? find_loaded(ASSET_TYPE_IMAGE, world->skies[0].skyImage) : nullptr;
		auto cube = image ? hdr_cube::load(image) : std::nullopt;
		if (!cube)
		{
			ZONETOOL_WARNING("sky \"%s\": MWR's cube is not readable, the sky is black", map.name.data());
			return {};
		}

		return picture{image->name, std::move(*cube), read_color_parameters(world, world->skies[0]), fog};
	}

	bool build(const map_source& map, const picture& source, target::GfxSkyBox& skybox, target::GfxGlobalLightSettings& sun, utils::memory::allocator& allocator)
	{
		const auto name = "skybox_" + map.name;
		const auto data = hdr_cube::compress(make_picture(source), picture_width, picture_height);
		if (data.empty())
		{
			return false;
		}

		skybox.image = allocator.allocate<target::GfxSkyBoxImage>();
		skybox.image->image = sun_volume::make_buffer_image(name, {target::MAPTYPE_2D, target::IMG_CATEGORY_LOAD_FROM_FILE, DXGI_FORMAT_BC6H_UF16, picture_width, picture_height, 1, 1,
			static_cast<std::uint32_t>(data.size()), target::IMG_SEMANTIC_HDR}, {write_asset, image::hash_name}, allocator);
		sun_volume::set_buffer(skybox.image->pixelData, name, target::SWT_SKY_BOX, data, allocator);
		ZONETOOL_INFO("sky \"%s\": cube \"%s\" of %zu texels, scale %g bias %g", map.name.data(), source.name.data(), source.cube.size(), source.parameters[0], source.parameters[1]);

		const auto material_name = dump_material(map.name, name);
		if (material_name.empty() || !dump_model(name, material_name))
		{
			return false;
		}

		const auto azimuth = sun.yaw + 180.0f; // of the direction to the sun, BO3 turns the picture by it
		skybox.model = allocator.allocate<target::XModel>();
		skybox.model->name = allocator.duplicate_string(name);
		skybox.size = 65000.0f; // stock map skies
		skybox.rotation = std::fmod(720.0f - azimuth, 360.0f);
		std::memcpy(sun.skyboxmodel, name.data(), std::min(name.size(), sizeof(sun.skyboxmodel) - 1));
		return true;
	}
}
