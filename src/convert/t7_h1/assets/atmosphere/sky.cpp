#include <std_include.hpp>
#include "sky.hpp"
#include "fog.hpp"

#include <formats/image_compress.hpp>
#include <iw7_h1/assets/gfximage.hpp>
#include <iw7_h1/assets/techset.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/parallel.hpp>
#include <t7_iw7/shader_eval.hpp>
#include <t7_iw7/assets/probe_lighting.hpp>
#include <t7_iw7/assets/world_fog.hpp>

namespace zonetool::t7::converter::h1::atmosphere::sky
{
	namespace
	{
		namespace map = zonetool::t7::converter::iw7::map;
		namespace probe_lighting = zonetool::t7::converter::iw7::probe_lighting;
		namespace shader_eval = zonetool::t7::converter::iw7::shader_eval;
		namespace stage = zonetool::iw7::converter::h1;
		namespace world_fog = zonetool::t7::converter::iw7::world_fog;

		using vec3 = std::array<float, 3>;

		constexpr auto sky_techset = "wc_sky_cso_nfwpf";
		constexpr auto color_parameters = 3379990750u; // hdrColorParm: scale, bias
		constexpr auto pi = std::numbers::pi_v<float>;
		constexpr auto to_radians = pi / 180.0f;
		constexpr auto samples_per_side = 2u;
		constexpr auto max_face_size = 2048u;

		std::optional<std::optional<converted_sky>> map_sky; // no value: not converted yet

		struct sky_source
		{
			const GfxSkyBox* box;
			const GfxGlobalLightSettings* sun;
		};

		struct panorama
		{
			std::size_t width;
			std::size_t height;
			std::vector<vec3> texels;

			vec3 sample(const vec3& direction) const
			{
				const auto u = 0.5f - std::atan2(direction[1], direction[0]) / (2.0f * pi);
				const auto v = std::acos(std::clamp(direction[2], -1.0f, 1.0f)) / pi;
				const auto x = u * this->width - 0.5f;
				const auto y = std::clamp(v * this->height - 0.5f, 0.0f, static_cast<float>(this->height - 1));
				const auto left = std::floor(x);
				const auto top = std::floor(y);
				const auto column = static_cast<std::size_t>(left + this->width);
				const auto row = static_cast<std::size_t>(top);
				const auto next_row = std::min(row + 1, this->height - 1);
				const auto get = [&](const std::size_t at_x, const std::size_t at_y, const int channel)
				{
					return this->texels[at_y * this->width + at_x % this->width][channel];
				};

				vec3 result{};
				for (auto i = 0; i < 3; i++)
				{
					const auto upper = std::lerp(get(column, row, i), get(column + 1, row, i), x - left);
					const auto lower = std::lerp(get(column, next_row, i), get(column + 1, next_row, i), x - left);
					result[i] = std::lerp(upper, lower, y - top);
				}

				return result;
			}
		};

		std::optional<sky_source> find_source(const GfxWorld* world)
		{
			const auto get_sky = [](const GfxSunVolume& volume) -> std::optional<sky_source>
			{
				const auto& box = volume.skyboxes[0];
				return volume.planeCount && box.image && box.image->image
					? std::optional(sky_source{&box, &volume.sun.settings[map::lighting_state()]}) : std::nullopt;
			};

			if (!world || !world->sunVolumes || !world->sunVolumeCount)
			{
				return {};
			}

			if (const auto result = get_sky(world->sunVolumes[map::main_sun_volume(world)]))
			{
				return result;
			}

			for (auto i = 0u; i < world->sunVolumeCount; i++)
			{
				if (const auto result = get_sky(world->sunVolumes[i]))
				{
					return result;
				}
			}

			return {};
		}

		std::optional<panorama> decode(const GfxSkyBoxImage& source)
		{
			const auto* image = source.image;
			const auto format = static_cast<DXGI_FORMAT>(image->format);
			DirectX::Image pixels{image->width, image->height, format, 0, 0, nullptr};
			if ((image->mapType != MAPTYPE_2D && image->mapType != MAPTYPE_NONE)
				|| FAILED(DirectX::ComputePitch(format, pixels.width, pixels.height, pixels.rowPitch, pixels.slicePitch)))
			{
				ZONETOOL_WARNING("sky: \"%s\" is not a 2D panorama (map type %d, format %d)", image->name, image->mapType, image->format);
				return {};
			}

			auto data = probe_lighting::read_stream_buffer(&source.pixelData, image->name);
			if (data.size() < pixels.slicePitch)
			{
				ZONETOOL_WARNING("sky: \"%s\" has %zu of %zu bytes", image->name, data.size(), pixels.slicePitch);
				return {};
			}

			pixels.pixels = data.data();
			DirectX::ScratchImage decoded;
			const auto result = DirectX::IsCompressed(format) ? DirectX::Decompress(pixels, DXGI_FORMAT_R32G32B32A32_FLOAT, decoded)
				: DirectX::Convert(pixels, DXGI_FORMAT_R32G32B32A32_FLOAT, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, decoded);
			if (FAILED(result))
			{
				ZONETOOL_WARNING("sky: cannot decode \"%s\"", image->name);
				return {};
			}

			panorama texels{pixels.width, pixels.height, std::vector<vec3>(pixels.width * pixels.height)};
			const auto* source_texels = reinterpret_cast<const float*>(decoded.GetPixels());
			for (std::size_t i = 0; i < texels.texels.size(); i++)
			{
				texels.texels[i] = {source_texels[i * 4], source_texels[i * 4 + 1], source_texels[i * 4 + 2]};
			}

			return texels;
		}

		std::optional<float> read_sky_scale(const Material* material)
		{
			for (auto i = 0; material->techniqueSet && i < 12; i++)
			{
				const auto* technique = material->techniqueSet->techniques[i];
				const auto* shader = technique ? technique->drawMethods[0].pixelShader : nullptr;
				if (!shader || !shader->prog.loadDef.program)
				{
					continue;
				}

				const auto program = shader_eval::program::parse(shader->prog.loadDef.program, shader->prog.loadDef.programSize);
				const auto* globals = program->find_cbuffer("$Globals");
				const auto* binding = program->find_binding("$Globals", 0);
				if (!globals || !binding)
				{
					continue;
				}

				const auto variable = std::ranges::find(globals->variables, "skyScale", [](const auto& value) { return value.name; });
				for (const auto* buffer : material->constantBufferInfo.constantBuffers[i].psStatic)
				{
					if (variable == globals->variables.end() || !buffer || buffer->deviceSlot != binding->bind_point || !buffer->data.loadDef.initData
						|| variable->offset + sizeof(float) > buffer->data.loadDef.initDataSize)
					{
						continue;
					}

					float scale;
					std::memcpy(&scale, buffer->data.loadDef.initData + variable->offset, sizeof(scale));
					return scale;
				}
			}

			return {};
		}

		std::optional<float> find_sky_scale(const GfxSkyBox* box)
		{
			if (!box->model || !box->model->meshMaterials)
			{
				return {};
			}

			const auto& materials = box->model->meshMaterials[0];
			for (auto i = 0; i < materials.numMaterials; i++)
			{
				if (const auto scale = materials.materials[i] ? read_sky_scale(materials.materials[i]) : std::nullopt)
				{
					return scale;
				}
			}

			return {};
		}

		void apply_color_set(const GfxSkyColorSet& set, const vec3& direction, vec3& color)
		{
			const auto pitch = set.skyMatrix[0][3];
			const auto yaw = set.skyMatrix[1][3];
			const auto to_sun = std::clamp(std::cos(pitch) * (direction[0] * std::cos(yaw) - direction[1] * std::sin(yaw))
				- direction[2] * std::sin(pitch), 0.0f, 1.0f);
			const auto x = std::clamp(to_sun * set.skyMatrix[2][3] + set.sunMatrix[0][3], 0.0f, 1.0f);
			const auto cone = x * x * (3.0f - 2.0f * x);

			vec3 result{};
			for (auto i = 0; i < 3; i++)
			{
				for (auto j = 0; j < 3; j++)
				{
					result[i] += color[j] * std::lerp(set.skyMatrix[i][j], set.sunMatrix[i][j], cone);
				}

				result[i] = std::max(result[i], 0.0f);
			}

			color = result;
		}

		vec3 get_direction(const std::uint32_t face, const float x, const float y)
		{
			vec3 direction{};
			probe_lighting::face_direction(face, x, y, direction.data());
			const auto length = std::hypot(direction[0], direction[1], direction[2]);
			for (auto& component : direction)
			{
				component /= length;
			}

			return direction;
		}

		std::optional<DirectX::ScratchImage> make_cube(const GfxWorld* world, const sky_source& source, const panorama& texels)
		{
			const auto pitch = source.sun->pitch * to_radians;
			const auto yaw = source.sun->yaw * to_radians;
			const auto angle = source.box->rotation * to_radians + std::atan2(-std::cos(pitch) * std::sin(yaw), -std::cos(pitch) * std::cos(yaw));
			const auto turn_sin = std::sin(angle);
			const auto turn_cos = std::cos(angle);
			const auto up = source.box->size < 0.0f ? -1.0f : 1.0f;

			const auto shader_scale = find_sky_scale(source.box);
			const auto* sun = source.sun;
			const auto sun_luminance = sun->intensity * (0.2126f * sun->color[0] + 0.7152f * sun->color[1] + 0.0722f * sun->color[2]);
			if (!shader_scale)
			{
				ZONETOOL_WARNING("sky: \"%s\" has no skyScale, its light comes from the sun", source.box->image->image->name);
			}

			const auto scale = shader_scale.value_or(sun_luminance * map::sun_diffuse_brdf_balance / pi);
			const auto fog = world_fog::read(world);

			const auto size = std::bit_floor(std::min<std::size_t>(max_face_size, texels.width / 4));
			DirectX::ScratchImage cube;
			if (FAILED(cube.InitializeCube(DXGI_FORMAT_R32G32B32A32_FLOAT, size, size, 1, 1)))
			{
				return {};
			}

			const auto get_color = [&](const vec3& direction)
			{
				const vec3 turned{direction[0] * turn_cos - direction[1] * turn_sin, direction[0] * turn_sin + direction[1] * turn_cos, direction[2] * up};
				auto color = texels.sample(turned);
				if (shader_scale)
				{
					apply_color_set(world->skyColorSets[0], turned, color);
				}

				return color;
			};

			iw7::parallel_for(static_cast<std::uint32_t>(6 * size), [&](const std::uint32_t row, std::uint32_t)
			{
				const auto face = static_cast<std::uint32_t>(row / size);
				const auto y = row % size;
				const auto* image = cube.GetImage(0, face, 0);
				auto* texel = reinterpret_cast<float*>(image->pixels + image->rowPitch * y);
				const auto to_side = [&](const std::size_t at, const float offset) { return (at + offset) / size * 2.0f - 1.0f; };
				for (std::size_t x = 0; x < size; x++, texel += 4)
				{
					float color[3]{};
					for (auto i = 0u; i < samples_per_side * samples_per_side; i++)
					{
						const auto offset_x = (i % samples_per_side + 0.5f) / samples_per_side;
						const auto offset_y = (i / samples_per_side + 0.5f) / samples_per_side;
						const auto sample = get_color(get_direction(face, to_side(x, offset_x), to_side(y, offset_y)));
						for (auto channel = 0; channel < 3; channel++)
						{
							color[channel] += sample[channel] * scale / (samples_per_side * samples_per_side);
						}
					}

					if (fog)
					{
						world_fog::apply_to_sky(*fog, get_direction(face, to_side(x, 0.5f), to_side(y, 0.5f)).data(), color);
					}

					for (auto channel = 0; channel < 3; channel++)
					{
						texel[channel] = color[channel] * map::bo3_light_scale;
					}

					texel[3] = 1.0f;
				}
			});

			return cube;
		}

		std::string get_name(const GfxSkyBox* box)
		{
			std::string name = box->model && box->model->name ? box->model->name : box->image->image->name;
			std::ranges::replace_if(name, [](const char c) { return !std::isalnum(static_cast<unsigned char>(c)) && c != '_'; }, '_');
			return "t7_" + name;
		}

		std::optional<unsigned char> dump_material(const std::string& name, const std::string& image)
		{
			stage::techset::stock_zones zones;
			const auto* techset = zones.find_techset(sky_techset);
			const auto* stock = zones.find_material(sky_techset);
			if (!techset || !stock || !stock->textureCount)
			{
				ZONETOOL_WARNING("sky: H1 techset \"%s\" is missing", sky_techset);
				return {};
			}

			utils::memory::allocator allocator;
			auto material = *stock;
			material.info.name = name.data();
			material.textureTable = allocator.allocate_array<target::MaterialTextureDef>(stock->textureCount);
			std::copy_n(stock->textureTable, stock->textureCount, material.textureTable);
			material.textureTable[0].u.image = allocator.allocate<target::GfxImage>();
			material.textureTable[0].u.image->name = image.data();
			material.constantTable = allocator.allocate_array<target::MaterialConstantDef>(stock->constantCount);
			std::copy_n(stock->constantTable, stock->constantCount, material.constantTable);
			for (auto i = 0; i < material.constantCount; i++)
			{
				if (material.constantTable[i].nameHash == color_parameters)
				{
					material.constantTable[i].literal[0] = 1.0f;
					material.constantTable[i].literal[1] = 0.0f;
				}
			}

			target::techset::dump(const_cast<target::MaterialTechniqueSet*>(techset));
			zones.dump_shaders(techset);
			zones.dump_material(&material, sky_techset);
			add_csv_row("techset", sky_techset);
			add_csv_row("material", name);
			return material.textureTable[0].samplerState;
		}

		std::optional<converted_sky> convert(const GfxWorld* world)
		{
			const auto source = find_source(world);
			const auto texels = source ? decode(*source->box->image) : std::nullopt;
			const auto cube = texels ? make_cube(world, *source, *texels) : std::nullopt;
			const auto compressed = cube ? image_compress::compress(*cube, DXGI_FORMAT_BC6H_UF16, DirectX::TEX_COMPRESS_DEFAULT) : std::nullopt;
			if (!compressed)
			{
				ZONETOOL_WARNING("sky: the map has no sky image");
				return {};
			}

			converted_sky result{};
			result.image = get_name(source->box);
			result.material = "w/" + result.image;
			stage::gfximage::write(result.image, *compressed, target::TS_COLOR_MAP);
			add_csv_row("image", result.image);

			const auto sampler_state = dump_material(result.material, result.image);
			if (!sampler_state)
			{
				return {};
			}

			result.sampler_state = *sampler_state;
			ZONETOOL_INFO("sky: \"%s\" (%zux%zu) as a cube of %zu", source->box->image->image->name, texels->width, texels->height,
				compressed->GetMetadata().width);
			return result;
		}
	}

	const std::optional<converted_sky>& get(const map_source& source)
	{
		if (!map_sky)
		{
			map_sky = convert(source.gfx_world);
		}

		return *map_sky;
	}

	void clear()
	{
		map_sky.reset();
	}
}
