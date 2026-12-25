#include <std_include.hpp>
#include "../include.hpp"
#include "world_sky.hpp"
#include "world_fog.hpp"

#include "probe_lighting.hpp"
#include "../map_common.hpp"
#include "world_material_bake.hpp"
#include "world_techset_donors.hpp"
#include "../parallel.hpp"
#include "../shader_eval.hpp"
#include "../gpu.hpp"

#include <iw7/assets/gfximage.hpp>

#include <DirectXTex.h>
#include <utils/string.hpp>

namespace zonetool::t7
{
	namespace converter::iw7::world_sky
	{
		namespace
		{
			constexpr float deg2rad = 0.0174532925f;
			constexpr std::uint32_t supersample = 2;
			constexpr std::uint32_t max_face = 2048;
			constexpr float pi = 3.14159265358979f;

			struct panorama
			{
				std::uint32_t width = 0;
				std::uint32_t height = 0;
				std::vector<float> rgb;

				void sample(const float u, const float v, float out[3]) const
				{
					const auto x = u * static_cast<float>(width) - 0.5f;
					const auto y = std::clamp(v * static_cast<float>(height) - 0.5f, 0.0f, static_cast<float>(height - 1));
					const auto x0 = static_cast<std::int64_t>(std::floor(x));
					const auto y0 = static_cast<std::int64_t>(std::floor(y));
					const auto fx = x - static_cast<float>(x0);
					const auto fy = y - static_cast<float>(y0);
					const auto wrap = [&](const std::int64_t i)
					{
						const auto w = static_cast<std::int64_t>(width);
						return static_cast<std::size_t>(((i % w) + w) % w);
					};
					const auto row = [&](const std::int64_t j)
					{
						return static_cast<std::size_t>(std::clamp<std::int64_t>(j, 0, static_cast<std::int64_t>(height) - 1));
					};
					const std::size_t xs[2] = { wrap(x0), wrap(x0 + 1) };
					const std::size_t ys[2] = { row(y0), row(y0 + 1) };
					for (auto c = 0; c < 3; c++)
					{
						const auto a = rgb[(ys[0] * width + xs[0]) * 3 + c] * (1.0f - fx) + rgb[(ys[0] * width + xs[1]) * 3 + c] * fx;
						const auto b = rgb[(ys[1] * width + xs[0]) * 3 + c] * (1.0f - fx) + rgb[(ys[1] * width + xs[1]) * 3 + c] * fx;
						out[c] = a * (1.0f - fy) + b * fy;
					}
				}
			};

			panorama decode(const GfxSkyBoxImage& source)
			{
				const auto* image = source.image;
				const auto format = static_cast<DXGI_FORMAT>(image->format);
				if (image->mapType != MAPTYPE_2D && image->mapType != MAPTYPE_NONE)
				{
					throw std::runtime_error(utils::string::va("skybox %s is map type %d, not a 2D panorama", image->name, image->mapType));
				}
				std::size_t row_pitch = 0, slice_bytes = 0;
				if (FAILED(DirectX::ComputePitch(format, image->width, image->height, row_pitch, slice_bytes)))
				{
					throw std::runtime_error(utils::string::va("skybox %s has format %d", image->name, image->format));
				}
				const auto data = probe_lighting::read_stream_buffer(&source.pixelData, utils::string::va("skybox %s", image->name));
				if (data.size() < slice_bytes)
				{
					throw std::runtime_error(utils::string::va("skybox %s: %zu bytes, level 0 needs %zu", image->name, data.size(), slice_bytes));
				}

				DirectX::Image src{};
				src.width = image->width;
				src.height = image->height;
				src.format = format;
				src.rowPitch = row_pitch;
				src.slicePitch = slice_bytes;
				src.pixels = const_cast<std::uint8_t*>(data.data());
				DirectX::ScratchImage decoded;
				const auto hr = DirectX::IsCompressed(format)
					? DirectX::Decompress(src, DXGI_FORMAT_R32G32B32A32_FLOAT, decoded)
					: DirectX::Convert(src, DXGI_FORMAT_R32G32B32A32_FLOAT, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, decoded);
				if (FAILED(hr))
				{
					throw std::runtime_error(utils::string::va("could not decode skybox %s (0x%08X)", image->name, static_cast<unsigned int>(hr)));
				}

				panorama out;
				out.width = image->width;
				out.height = image->height;
				out.rgb.resize(static_cast<std::size_t>(out.width) * out.height * 3);
				const auto* img = decoded.GetImage(0, 0, 0);
				parallel_for(out.height, [&](const std::uint32_t y, std::uint32_t)
				{
					const auto* row = reinterpret_cast<const float*>(img->pixels + img->rowPitch * y);
					for (auto x = 0u; x < out.width; x++)
					{
						for (auto c = 0; c < 3; c++)
						{
							out.rgb[(static_cast<std::size_t>(y) * out.width + x) * 3 + c] = row[x * 4 + c];
						}
					}
				});
				return out;
			}

			std::string strip_prefix(std::string name, const std::string& prefix)
			{
				if (name.rfind(prefix, 0) == 0)
				{
					name = name.substr(prefix.size());
				}
				for (auto& c : name)
				{
					if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_')
					{
						c = '_';
					}
				}
				return name;
			}

			bool baked_fog = false;

			float luminance(const float rgb[3])
			{
				return 0.2126f * rgb[0] + 0.7152f * rgb[1] + 0.0722f * rgb[2];
			}

			float panorama_band(const panorama& source, const bool flip, const float elevation)
			{
				const auto e = flip ? -elevation : elevation;
				const auto row = std::min(static_cast<std::uint32_t>(std::clamp((90.0f - e) / 180.0f, 0.0f, 1.0f) * source.height), source.height - 1);
				double sum = 0.0;
				auto count = 0u;
				for (auto x = 0u; x < source.width; x += 4)
				{
					sum += luminance(&source.rgb[(static_cast<std::size_t>(row) * source.width + x) * 3]);
					count++;
				}
				return count ? static_cast<float>(sum / count) : 0.0f;
			}

			float probe_band(const probe_lighting::probe_cube& cube, const GfxReflectionProbe& probe, const bool rotated, const float elevation)
			{
				constexpr auto azimuths = 64u;
				const auto ce = std::cos(elevation * deg2rad), se = std::sin(elevation * deg2rad);
				double sum = 0.0;
				for (auto a = 0u; a < azimuths; a++)
				{
					const auto az = static_cast<float>(a) / azimuths * 2.0f * pi;
					const float d[3] = { ce * std::cos(az), ce * std::sin(az), se };
					float local[3];
					for (auto c = 0; c < 3; c++)
					{
						local[c] = rotated ? d[0] * probe.config.rotation[c][0] + d[1] * probe.config.rotation[c][1] + d[2] * probe.config.rotation[c][2] : d[c];
					}
					float rgb[3];
					cube.sample(1.0f, local, rgb);
					sum += luminance(rgb);
				}
				return static_cast<float>(sum / azimuths) * probe.exposure;
			}

			std::optional<float> sky_shader_scale(const Material* material)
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
					for (const auto& v : globals->variables)
					{
						for (const auto* buffer : material->constantBufferInfo.constantBuffers[i].psStatic)
						{
							if (v.name == "skyScale" && buffer && buffer->deviceSlot == binding->bind_point && buffer->data.loadDef.initData
								&& v.offset + sizeof(float) <= buffer->data.loadDef.initDataSize)
							{
								float scale;
								std::memcpy(&scale, buffer->data.loadDef.initData + v.offset, sizeof(scale));
								return scale;
							}
						}
					}
				}
				return {};
			}

			void apply_color_set(const GfxSkyColorSet& set, const float direction[3], float (&rgb)[3])
			{
				const auto pitch = set.skyMatrix[0][3], yaw = set.skyMatrix[1][3];
				const auto to_sun = std::clamp(std::cos(pitch) * (direction[0] * std::cos(yaw) - direction[1] * std::sin(yaw))
					- direction[2] * std::sin(pitch), 0.0f, 1.0f);
				const auto x = std::clamp(to_sun * set.skyMatrix[2][3] + set.sunMatrix[0][3], 0.0f, 1.0f);
				const auto cone = x * x * (3.0f - 2.0f * x);

				const float in[3] = { rgb[0], rgb[1], rgb[2] };
				for (auto c = 0; c < 3; c++)
				{
					rgb[c] = 0.0f;
					for (auto k = 0; k < 3; k++)
					{
						rgb[c] += in[k] * std::lerp(set.skyMatrix[c][k], set.sunMatrix[c][k], cone);
					}
					rgb[c] = std::max(rgb[c], 0.0f);
				}
			}

			struct probe_sky
			{
				float gain = 0.0f;
				unsigned int probes = 0;
			};

			float median(std::vector<float> values)
			{
				std::ranges::nth_element(values, values.begin() + values.size() / 2);
				return values[values.size() / 2];
			}

			std::optional<probe_sky> measure_probe_sky(const GfxWorld* asset, const unsigned int volume, const panorama& source, const bool flip,
				const float sun_bo3)
			{
				static constexpr float high[] = { 60.0f, 70.0f, 80.0f, 88.0f };
				constexpr auto outdoor_exposure = 0.6f;

				if (!asset->sunVolumes || volume >= asset->sunVolumeCount || sun_bo3 <= 0.0f)
				{
					return {};
				}
				const auto& array = asset->sunVolumes[volume].reflectionProbes[map::lighting_state()];
				if (!array.pixelData || !array.configs || !array.probeImages)
				{
					return {};
				}
				auto sky_high = 0.0f;
				for (const auto e : high)
				{
					sky_high += panorama_band(source, flip, e) * sun_bo3;
				}
				if (sky_high <= 0.0f)
				{
					return {};
				}

				std::vector<std::uint8_t> data;
				try
				{
					data = probe_lighting::read_stream_buffer(array.pixelData, "sky probes");
				}
				catch (const std::exception& e)
				{
					ZONETOOL_WARNING("sky: could not read the BO3 probe cubes (%s)", e.what());
					return {};
				}

				const auto reference = array.configs[0].exposure;
				auto global_gain = 0.0f;
				std::vector<float> gains;
				for (auto k = 0u; k <= array.localReflectionProbeCount; k++)
				{
					const auto& probe = array.configs[k];
					if (k && (probe.exposure < outdoor_exposure * reference || probe.config.brightnessAdjust != 0.0f))
					{
						continue;
					}
					try
					{
						const auto cube = probe_lighting::decode_probe_cube(array.probeImages, data.data(), data.size(), k);
						auto probe_high = 0.0f;
						for (const auto e : high)
						{
							probe_high += probe_band(cube, probe, k != 0, e);
						}
						if (!std::isfinite(probe_high) || probe_high <= 0.0f)
						{
							continue;
						}
						if (!k)
						{
							global_gain = probe_high / sky_high;
							continue;
						}
						gains.push_back(probe_high / sky_high);
					}
					catch (const std::exception&)
					{
					}
				}
				if (global_gain <= 0.0f && gains.empty())
				{
					return {};
				}

				probe_sky out;
				out.gain = global_gain > 0.0f ? global_gain : median(gains);
				out.probes = static_cast<unsigned int>(gains.size());
				if (!std::isfinite(out.gain) || out.gain < 0.01f || out.gain > 100.0f)
				{
					return {};
				}
				return out;
			}
		}

		bool fog_baked()
		{
			return baked_fog;
		}

		std::optional<sky> convert(const GfxWorld* asset)
		{
			const auto start = std::chrono::steady_clock::now();

			const GfxSkyBox* box = nullptr;
			const GfxGlobalLightSettings* sun = nullptr;
			const auto main = map::main_sun_volume(asset);
			for (auto k = 0u; k < asset->sunVolumeCount; k++)
			{
				const auto v = k == 0 ? main : (k <= main ? k - 1 : k);
				const auto& volume = asset->sunVolumes[v];
				const auto& candidate = volume.skyboxes[0];
				if (!volume.planeCount || !candidate.image || !candidate.image->image)
				{
					continue;
				}
				const auto& settings = volume.sun.settings[map::lighting_state()];
				if (!box)
				{
					box = &candidate;
					sun = &settings;
					continue;
				}
				if (candidate.image != box->image || candidate.rotation != box->rotation || candidate.size != box->size
					|| settings.pitch != sun->pitch || settings.yaw != sun->yaw)
				{
					ZONETOOL_WARNING("sky: sun volume %u has another skybox or sun than the main one (map::main_sun_volume); IW7 draws one sky, the main volume's", v);
				}
			}
			if (!box)
			{
				ZONETOOL_INFO("sky: the map has no skybox");
				return {};
			}

			const auto pitch = sun->pitch * deg2rad, yaw = sun->yaw * deg2rad;
			const float forward[3] = { std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), -std::sin(pitch) };
			const auto angle = box->rotation * deg2rad + std::atan2(-forward[1], -forward[0]);
			const auto sin_a = std::sin(angle), cos_a = std::cos(angle);
			const auto flip = box->size < 0.0f;
			const auto sun_bo3 = sun->intensity * (0.2126f * sun->color[0] + 0.7152f * sun->color[1] + 0.0722f * sun->color[2]);
			baked_fog = false;

			std::optional<float> shader_scale;
			if (box->model && box->model->meshMaterials)
			{
				const auto& mm = box->model->meshMaterials[0];
				for (auto i = 0; i < mm.numMaterials; i++)
				{
					const auto* m = mm.materials[i];
					if (!m)
					{
						continue;
					}
					ZONETOOL_INFO("sky: model %s material %s techset %s, %u constants", box->model->name, m->name,
						m->techniqueSet ? m->techniqueSet->name : "?", static_cast<unsigned int>(m->constantCount));
					for (auto k = 0; k < m->constantCount && m->constantTable; k++)
					{
						const auto& c = m->constantTable[k];
						ZONETOOL_INFO("sky:   constant %.12s (0x%08X) %g %g %g %g", c.name, c.nameHash, c.literal[0], c.literal[1], c.literal[2], c.literal[3]);
					}
					if (!shader_scale)
					{
						shader_scale = sky_shader_scale(m);
					}
				}
			}
			const auto source = decode(*box->image);
			{
				double sum = 0.0, weight = 0.0, zenith = 0.0, zenith_w = 0.0;
				std::vector<float> lum;
				for (auto y = 0u; y < source.height / 2; y++)
				{
					const auto w = std::sin((y + 0.5) / source.height * pi);
					for (auto x = 0u; x < source.width; x += 4)
					{
						const auto* c = &source.rgb[(static_cast<std::size_t>(y) * source.width + x) * 3];
						const auto l = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
						sum += l * w;
						weight += w;
						if (y < source.height / 8)
						{
							zenith += l * w;
							zenith_w += w;
						}
						lum.push_back(l);
					}
				}
				std::ranges::sort(lum);
				ZONETOOL_INFO("sky: panorama luminance (BO3 units): upper half mean %g, top 45 degrees %g, 99th percentile %g, max %g",
					sum / std::max(weight, 1e-9), zenith / std::max(zenith_w, 1e-9), lum.empty() ? 0.0f : lum[lum.size() * 99 / 100],
					lum.empty() ? 0.0f : lum.back());
			}
			const auto measured = shader_scale ? std::nullopt : measure_probe_sky(asset, main, source, flip, sun_bo3);
			const auto gain = measured ? measured->gain : 0.72f / pi;
			const auto scale = shader_scale ? *shader_scale : sun_bo3 * gain;
			const float sky_scale[3] = { scale, scale, scale };
			const auto fog = world_fog::read(asset);
			baked_fog = fog.has_value();
			if (shader_scale)
			{
				ZONETOOL_INFO("sky: the BO3 sky shader draws the panorama at skyScale %g, BO3 fog %s", scale, baked_fog ? "baked" : "not baked");
			}
			else if (measured)
			{
				ZONETOOL_INFO("sky: BO3 probes draw the sky at %.3f x panorama x sun intensity x luminance (%u outdoor probes; was %.3f), BO3 fog %s",
					measured->gain, measured->probes, 0.72f / pi, baked_fog ? "baked" : "not baked");
			}
			else
			{
				ZONETOOL_INFO("sky: no BO3 probe sees the sky, the sky stays at %.3f x panorama x sun intensity x luminance", gain);
			}
			auto face = 1u;
			while (face * 2 <= std::min(max_face, source.width / 4))
			{
				face *= 2;
			}
			auto levels = 1u;
			while ((face >> levels) > 0)
			{
				levels++;
			}

			DirectX::ScratchImage cube;
			if (FAILED(cube.InitializeCube(DXGI_FORMAT_R32G32B32A32_FLOAT, face, face, 1, levels)))
			{
				throw std::runtime_error("could not allocate the sky cube");
			}
			for (auto f = 0u; f < 6; f++)
			{
				const auto* img = cube.GetImage(0, f, 0);
				parallel_for(face, [&](const std::uint32_t y, std::uint32_t)
				{
					auto* row = reinterpret_cast<float*>(img->pixels + img->rowPitch * y);
					for (auto x = 0u; x < face; x++)
					{
						float sum[3] = { 0.0f, 0.0f, 0.0f };
						for (auto sy = 0u; sy < supersample; sy++)
						{
							for (auto sx = 0u; sx < supersample; sx++)
							{
								const auto s = (static_cast<float>(x) + (static_cast<float>(sx) + 0.5f) / supersample) / face * 2.0f - 1.0f;
								const auto t = (static_cast<float>(y) + (static_cast<float>(sy) + 0.5f) / supersample) / face * 2.0f - 1.0f;
								float d[3];
								probe_lighting::face_direction(f, s, t, d);
								const auto len = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
								const float turned[3] = { (d[0] * cos_a - d[1] * sin_a) / len, (d[0] * sin_a + d[1] * cos_a) / len,
									(flip ? -d[2] : d[2]) / len };
								const auto u = 0.5f - std::atan2(turned[1], turned[0]) / (2.0f * pi);
								const auto v = std::acos(std::clamp(turned[2], -1.0f, 1.0f)) / pi;
								float rgb[3];
								source.sample(u, v, rgb);
								if (shader_scale)
								{
									apply_color_set(asset->skyColorSets[0], turned, rgb);
								}
								for (auto c = 0; c < 3; c++)
								{
									sum[c] += rgb[c];
								}
							}
						}
						float rgb[3];
						for (auto c = 0; c < 3; c++)
						{
							rgb[c] = sum[c] * sky_scale[c] / static_cast<float>(supersample * supersample);
						}
						if (fog)
						{
							float d[3];
							probe_lighting::face_direction(f, (x + 0.5f) / face * 2.0f - 1.0f, (y + 0.5f) / face * 2.0f - 1.0f, d);
							const auto len = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
							const float direction[3] = { d[0] / len, d[1] / len, d[2] / len };
							world_fog::apply_to_sky(*fog, direction, rgb);
						}
						for (auto c = 0; c < 3; c++)
						{
							row[x * 4 + c] = rgb[c] * map::bo3_light_scale;
						}
						row[x * 4 + 3] = 1.0f;
					}
				});
				for (auto m = 1u; m < levels; m++)
				{
					const auto* above = cube.GetImage(m - 1, f, 0);
					const auto* level = cube.GetImage(m, f, 0);
					const auto size = std::max(1u, face >> m);
					for (auto y = 0u; y < size; y++)
					{
						auto* row = reinterpret_cast<float*>(level->pixels + level->rowPitch * y);
						for (auto x = 0u; x < size; x++)
						{
							for (auto c = 0; c < 4; c++)
							{
								auto sum = 0.0f;
								for (auto k = 0; k < 4; k++)
								{
									const auto* r = reinterpret_cast<const float*>(above->pixels + above->rowPitch * (y * 2 + (k >> 1)));
									sum += r[(x * 2 + (k & 1)) * 4 + c];
								}
								row[x * 4 + c] = sum * 0.25f;
							}
						}
					}
				}
			}

			DirectX::ScratchImage compressed;
			HRESULT hr;
			if (auto* device = gpu_device())
			{
				std::lock_guard _(gpu_mutex);
				hr = DirectX::Compress(device, cube.GetImages(), cube.GetImageCount(), cube.GetMetadata(), DXGI_FORMAT_BC6H_UF16,
					DirectX::TEX_COMPRESS_DEFAULT, 1.0f, compressed);
			}
			else
			{
				hr = DirectX::Compress(cube.GetImages(), cube.GetImageCount(), cube.GetMetadata(), DXGI_FORMAT_BC6H_UF16,
					DirectX::TEX_COMPRESS_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, compressed);
			}
			if (FAILED(hr))
			{
				throw std::runtime_error(utils::string::va("sky cube block compression failed (0x%08X)", static_cast<unsigned int>(hr)));
			}

			const auto* model_name = box->model && box->model->name ? box->model->name : "skybox";
			sky out;
			out.image = "sky_" + strip_prefix(model_name, "skybox_");
			out.material = "w/" + out.image;
			{
				std::vector<std::uint8_t> pixels(compressed.GetPixels(), compressed.GetPixels() + compressed.GetPixelsSize());
				zonetool::iw7::GfxImage image{};
				image.imageFormat = DXGI_FORMAT_BC6H_UF16;
				image.flags = zonetool::iw7::IMG_DISK_FLAG_MAPTYPE_CUBE | zonetool::iw7::IMG_DISK_FLAG_GAMMA_SRGB
					| zonetool::iw7::IMG_DISK_FLAG_CLAMP_U | zonetool::iw7::IMG_DISK_FLAG_CLAMP_V;
				image.mapType = zonetool::iw7::MAPTYPE_CUBE;
				image.semantic = zonetool::iw7::TS_COLOR_MAP;
				image.category = zonetool::iw7::IMG_CATEGORY_LOAD_FROM_FILE;
				image.dataLen1 = static_cast<unsigned int>(pixels.size());
				image.dataLen2 = image.dataLen1;
				image.width = static_cast<unsigned short>(face);
				image.height = static_cast<unsigned short>(face);
				image.depth = 1;
				image.numElements = 1;
				image.levelCount = static_cast<unsigned char>(levels);
				image.streamed = 0;
				image.pixelData = pixels.data();
				image.name = out.image.data();
				zonetool::iw7::gfx_image::dump(&image);
			}

			const auto* donor = world_techset_donors::find("w_sky");
			if (!donor || donor->texture_count != 1)
			{
				throw std::runtime_error("the w_sky donor material is missing or has more than one texture");
			}
			world_material::bake::write_stock_material(out.material, "w_sky", { { donor->textures[0].type_hash, out.image } });
			out.sort_key = donor->sort_key;
			out.sampler_state = donor->textures[0].sampler_state;

			const auto seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
			ZONETOOL_INFO("sky: %s (%ux%u %s) as %s, a %u^2 x %u level BC6H cube turned %.2f degrees (skybox %.2f + sun yaw), material %s, %.0f s",
				model_name, source.width, source.height, box->image->image->name, out.image.data(), face, levels,
				angle / deg2rad, box->rotation, out.material.data(), seconds);
			return out;
		}

		std::vector<std::uint8_t> surfaces(const zonetool::iw7::GfxWorld* world)
		{
			std::vector<std::uint8_t> out(world->surfaceCount, 0);
			for (auto i = 0; i < world->skyCount; i++)
			{
				const auto& sky = world->skies[i];
				for (auto k = 0; k < sky.skySurfCount; k++)
				{
					out[world->dpvs.sortedSurfIndex[sky.skyStartSurfs[k]]] = 1;
				}
			}
			return out;
		}
	}
}
