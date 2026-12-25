#include <std_include.hpp>

#include "../include.hpp"
#include "gfxworld.hpp"
#include "gfximage.hpp"
#include "gradinglut.hpp"
#include "material.hpp"
#include "xsurface.hpp"
#include "xmodel.hpp"

#include <cmath>
#include <zlib.h>

#include <formats/xpak.hpp>
#include <io/filesystem.hpp>
#include <jup/xpak.hpp>
#include <utils/io.hpp>

namespace zonetool::jup::converter::t10::gfxworld
{
	namespace
	{
		namespace target = zonetool::t10;

		struct packed_surface
		{
			unsigned int offset;
			unsigned int size;
		};

		struct packed_draw_verts
		{
			std::vector<target::XSurfaceTriCluster> clusters;
			std::string stream;
			std::unordered_map<unsigned int, packed_surface> surfaces;
		};

		using packed_zones = std::unordered_map<unsigned int, std::optional<packed_draw_verts>>;

		template <typename T>
		T* copy_array(const T* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<T>(count);
			std::memcpy(result, source, count * sizeof(T));
			return result;
		}

		template <typename T, typename S>
		T* copy_bytes(const S* source, const std::size_t size, utils::memory::allocator& allocator)
		{
			if (!source || !size)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<unsigned char>(size);
			std::memcpy(result, source, size);
			return reinterpret_cast<T*>(result);
		}

		unsigned short float_to_fp16(const float value)
		{
			std::uint32_t bits{};
			std::memcpy(&bits, &value, sizeof(bits));

			const auto sign = static_cast<unsigned short>((bits >> 16) & 0x8000u);
			const auto exp = static_cast<int>((bits >> 23) & 0xFFu) - 127 + 15;
			const auto mant = bits & 0x7FFFFFu;
			if (exp <= 0)
			{
				if (exp < -10)
				{
					return sign;
				}

				const auto shifted = (mant | 0x800000u) >> (14 - exp);
				return static_cast<unsigned short>(sign | ((shifted + 1u) >> 1));
			}

			if (exp >= 31)
			{
				return static_cast<unsigned short>(sign | 0x7C00u);
			}

			const auto rounded = (static_cast<unsigned int>(exp) << 10) + ((mant + 0x1000u) >> 13);
			return static_cast<unsigned short>(sign | std::min(rounded, 0x7C00u));
		}

		struct vision_params
		{
			float min_ev;
			float max_ev;
			float exposure_bias;
			std::optional<float> mid_ev;
			std::optional<float> min_ev_bias;
			std::optional<float> max_ev_bias;
			float min_bias_limit;
			float max_bias_limit;
			std::string clut_name;
		};

		float srgb_to_linear(const float value)
		{
			const auto c = std::clamp(value, 0.0f, 1.0f);
			return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
		}

		std::string read_rawfile_text(const RawFile* raw)
		{
			if (!raw || !raw->buffer || raw->len <= 0)
			{
				return {};
			}

			if (raw->compressedLen > 0)
			{
				std::string out(static_cast<std::size_t>(raw->len), '\0');
				auto size = static_cast<uLongf>(raw->len);
				if (uncompress(reinterpret_cast<Bytef*>(out.data()), &size,
					reinterpret_cast<const Bytef*>(raw->buffer), raw->compressedLen) != Z_OK)
				{
					return {};
				}

				out.resize(size);
				return out;
			}

			return std::string(raw->buffer, static_cast<std::size_t>(raw->len));
		}

		std::optional<std::string> parse_vision_string(const std::string& text, const std::string_view key)
		{
			const auto pos = text.find(key);
			if (pos == std::string::npos)
			{
				return {};
			}

			const auto q1 = text.find('"', pos + key.size());
			if (q1 == std::string::npos)
			{
				return {};
			}

			const auto q2 = text.find('"', q1 + 1);
			if (q2 == std::string::npos || q2 <= q1 + 1)
			{
				return {};
			}

			return text.substr(q1 + 1, q2 - q1 - 1);
		}

		std::optional<float> parse_vision_float(const std::string& text, const std::string_view key)
		{
			const auto raw = parse_vision_string(text, key);
			if (!raw)
			{
				return {};
			}

			try
			{
				return std::stof(*raw);
			}
			catch (...)
			{
				return {};
			}
		}

		std::optional<std::array<float, 3>> parse_vision_vec3(const std::string& text, const std::string_view key)
		{
			const auto raw = parse_vision_string(text, key);
			if (!raw)
			{
				return {};
			}

			std::array<float, 3> out{};
			std::istringstream stream(*raw);
			if (!(stream >> out[0] >> out[1] >> out[2]))
			{
				return {};
			}

			return out;
		}

		float exposure_bias_at(const vision_params& vision, const float ev)
		{
			if (!vision.mid_ev || !vision.min_ev_bias || !vision.max_ev_bias ||
				!(vision.min_ev < *vision.mid_ev && *vision.mid_ev < vision.max_ev) ||
				!(*vision.min_ev_bias < vision.exposure_bias && vision.exposure_bias < *vision.max_ev_bias))
			{
				return vision.exposure_bias;
			}

			constexpr auto gamma = 2.2f;
			const auto encoded_key = [](const float bias) { return std::pow(0.18f * std::exp2(bias), 1.0f / gamma); };
			const auto min_key = encoded_key(*vision.min_ev_bias);
			const auto mid_key = encoded_key(vision.exposure_bias);
			const auto max_key = encoded_key(*vision.max_ev_bias);
			const auto range = vision.max_ev - vision.min_ev;
			const auto exponent = std::log((mid_key - min_key) / (max_key - min_key)) / std::log((*vision.mid_ev - vision.min_ev) / range);
			const auto key = min_key + (max_key - min_key) * std::pow(std::max((ev - vision.min_ev) / range, 0.0f), exponent);
			return std::clamp(std::log2(std::pow(key, gamma) / 0.18f), vision.min_bias_limit, vision.max_bias_limit);
		}

		std::string find_map_vision_text(const GfxWorld* world)
		{
			const auto preferred = world->baseName && *world->baseName
				? xhash_from_name(std::format("vision/{}.vision", world->baseName)).value
				: 0ull;

			std::string fallback;
			std::string exact;
			db_enum_assets(ASSET_TYPE_RAWFILE, [&](void* header)
			{
				const auto* raw = static_cast<const RawFile*>(header);
				auto text = read_rawfile_text(raw);
				if (!parse_vision_float(text, "#x0a8205722fb04624a") || !parse_vision_float(text, "#x02301bd1bbf7bd9b0"))
				{
					return;
				}

				if (preferred && (raw->name.value & 0x7FFFFFFFFFFFFFFFull) == preferred)
				{
					exact = std::move(text);
				}
				else if (fallback.empty())
				{
					fallback = std::move(text);
				}
			});

			return exact.empty() ? fallback : exact;
		}

		std::optional<vision_params> find_map_vision(const GfxWorld* world)
		{
			const auto text = find_map_vision_text(world);
			const auto min_ev = parse_vision_float(text, "#x0a8205722fb04624a");
			const auto max_ev = parse_vision_float(text, "#x02301bd1bbf7bd9b0");
			if (!min_ev || !max_ev)
			{
				return {};
			}

			vision_params found{};
			found.min_ev = *min_ev;
			found.max_ev = *max_ev;
			found.exposure_bias = parse_vision_float(text, "#x075d16961f3342827").value_or(0.0f);
			found.mid_ev = parse_vision_float(text, "#x088a6fb1edae5abaa");
			found.min_ev_bias = parse_vision_float(text, "#x08c03304fd2546cc7");
			found.max_ev_bias = parse_vision_float(text, "#x0e83a78dfd9da3a8d");
			found.clut_name = parse_vision_string(text, "#x0296239ab95968496").value_or("");
			found.min_bias_limit = parse_vision_float(text, "#x066de1d1d8c817a25").value_or(-6.0f);
			found.max_bias_limit = parse_vision_float(text, "#x01b4040b94566e453").value_or(6.0f);
			return found;
		}

		void convert_exposure(const vision_params& vision, target::GfxPbgExposure& entry)
		{
			entry.minEv = float_to_fp16(-18.0f);
			entry.maxEv = float_to_fp16(18.0f);
			for (auto i = 0u; i < std::size(entry.evBias); i++)
			{
				entry.evBias[i] = float_to_fp16(exposure_bias_at(vision, -18.0f + static_cast<float>(i) * 0.125f));
				entry.adjustedEvBias[i] = 0;
			}
		}

		void set_linear_bloom(target::GfxPbgBloomGpuParams& bloom)
		{
			for (auto i = 0u; i < std::size(bloom.curves); i++)
			{
				auto& curve = bloom.curves[i];
				std::ranges::fill(curve.offset, 0.0f);
				std::ranges::fill(curve.gain, 1.0f);
				std::ranges::fill(curve.gamma, 1.0f);
				bloom.exponents[i] = 1.0f;
			}
		}

		void read_vision_float(const std::string& text, const std::string_view key, float& value)
		{
			value = parse_vision_float(text, key).value_or(value);
		}

		void read_vision_color(const std::string& text, const std::string_view key, vec3_t& value)
		{
			if (const auto color = parse_vision_vec3(text, key))
			{
				std::ranges::transform(*color, value, srgb_to_linear);
			}
		}

		void convert_atmospheric_fog(const std::string& vision, target::GfxPbgAtmosphericFog& fog)
		{
			read_vision_float(vision, "#x0fb2293284913da5", fog.ev);
			read_vision_float(vision, "#x0f20b8d6f1754f879", fog.startDistance);
			read_vision_float(vision, "#x0905f173a5ca3fef", fog.halfDistance);
			read_vision_float(vision, "#x02a65b4ca7c41ba30", fog.maxDistance);
			read_vision_float(vision, "#x0c7a0e6bd3ee8ef97", fog.skyDistance);
			read_vision_float(vision, "#x09cb2745a40b818db", fog.absorption);
			read_vision_float(vision, "#x02d725e6a9e05ce42", fog.baseHeight);
			read_vision_float(vision, "#x056e86cc101cec126", fog.halfHeight);
			fog.depthBelowBase = parse_vision_float(vision, "#x07b2c7881b36c84b9").value_or(0.0f);
			fog.constantDensity = parse_vision_float(vision, "#x0df72a5f7f292b5c7").value_or(0.0f);
			read_vision_color(vision, "#x056abb99d944feebb", fog.color);
			read_vision_color(vision, "#x0d4128630ca211ea9", fog.sunColor);
			read_vision_float(vision, "#x089a94552cff79a58", fog.sunAnisotropy);
			read_vision_float(vision, "#x090db71099e9df4a6", fog.sunBlend);
			read_vision_float(vision, "#x062c8f547e67a3753", fog.sunStartAngle);
			read_vision_float(vision, "#x0fea33e4ef0b55969", fog.sunEndAngle);
			fog.unknown2C = 1.0f;

			if (const auto direction = parse_vision_vec3(vision, "#x0909e0343c33f0296"))
			{
				constexpr auto rad_to_deg = 180.0f / 3.14159265358979323846f;
				const auto& d = *direction;
				fog.sunPitch = std::asin(std::clamp(d[2], -1.0f, 1.0f)) * rad_to_deg;
				fog.sunYaw = std::atan2(-d[1], -d[0]) * rad_to_deg;
			}
		}

		void convert_volumetric_fog(const std::string& vision, target::GfxPbgVolumetricFog& fog)
		{
			read_vision_float(vision, "#x04990438cf2a8553d", fog.density);
			read_vision_float(vision, "#x076b0f04ffbf82174", fog.baseHeight);
			read_vision_float(vision, "#x0ce13b28db3e95954", fog.halfHeight);
			read_vision_color(vision, "#x09b31889c6fbe799c", fog.color);
			read_vision_float(vision, "#x0509dc618c2d756d5", fog.anisotropy);
			fog.scale = parse_vision_float(vision, "#x0235f7a0a2d539f42").value_or(1.0f);
			fog.sunScale = parse_vision_float(vision, "#x086bbbf9e810f61a6").value_or(1.0f);
			fog.lightScale = parse_vision_float(vision, "#x0f3b0d5749527c5b7").value_or(1.0f);
			fog.ambientScale = parse_vision_float(vision, "#x0a1d06c162f884cdc").value_or(1.0f);
			std::ranges::fill(fog.unknown30, 1.0f);
		}

		void dump_vision_set(const GfxWorld* world)
		{
			auto text = find_map_vision_text(world);
			if (text.empty() || !world->baseName || !*world->baseName)
			{
				return;
			}

			target::VisionSet vision{};
			vision.name = target::xhash_from_name(std::format("vision/{}.vision", world->baseName));
			vision.dataSize = static_cast<unsigned int>(text.size());
			vision.data = text.data();
			target::vision_set::dump(&vision);
			add_csv_row(target::type_to_string(target::ASSET_TYPE_VISIONSET), target::get_asset_name(target::ASSET_TYPE_VISIONSET, &vision));
		}

		void dump_grading_clut(const GfxGradingClut* asset, utils::memory::allocator& allocator)
		{
			gfximage::dump(asset->hdrClutImage);

			target::GfxGradingClut converted{};
			converted.name.value = asset->name.value;
			converted.inputColorimetry = static_cast<target::GfxHdrGradingClutInputColorimetry>(asset->inputColorimetry);
			converted.outputColorimetry = static_cast<target::GfxHdrGradingClutOutputColorimetry>(asset->outputColorimetry);
			converted.clutSize = asset->clutSize;
			converted.hdrClutImage = name_reference<target::GfxImage>(asset->hdrClutImage->name.value, allocator);
			target::grading_clut::dump(&converted);
			add_csv_row(target::type_to_string(target::ASSET_TYPE_GRADING_CLUT), target::get_asset_name(target::ASSET_TYPE_GRADING_CLUT, &converted));
		}

		target::GfxImage* dump_lut_strip(const std::string& name, std::vector<std::uint32_t> pixels, const target::GfxImage* template_lut, utils::memory::allocator& allocator)
		{
			target::GfxImage converted = *template_lut;
			converted.name = target::xhash(name);
			converted.width = 1024;
			converted.height = 32;
			converted.depth = 1;
			converted.numElements = 1;
			converted.totalSize = static_cast<unsigned int>(pixels.size() * sizeof(std::uint32_t));
			converted.streamedPartCount = 0;
			converted.streams = nullptr;
			converted.pixels.residentData = reinterpret_cast<char*>(pixels.data());

			target::gfx_image::dump(&converted);
			add_csv_row(target::type_to_string(target::ASSET_TYPE_IMAGE),
				target::get_asset_name(target::ASSET_TYPE_IMAGE, &converted));
			return name_reference<target::GfxImage>(converted.name.value, allocator);
		}

		target::GfxImage* dump_converted_clut(const std::string& clut_name, const target::GfxImage* template_lut, utils::memory::allocator& allocator)
		{
			target::GfxImage* result = nullptr;
			if (clut_name.empty() || !template_lut)
			{
				return result;
			}

			const auto found = material::find_jup_grading_clut(clut_name, [&](const GfxGradingClut* clut)
			{
				dump_grading_clut(clut, allocator);
				if (clut->hdrClutImage->totalSize == 32u * 32u * 32u * 8u)
				{
					result = dump_lut_strip(clut_name + "_t10_clut", grading_lut::convert(clut->hdrClutImage->pixels.residentData), template_lut, allocator);
				}
			});

			if (!result)
			{
				ZONETOOL_WARNING("grading CLUT \"%s\" %s, the stock T10 LUT stays", clut_name.data(), found ? "is not 32x32x32 RGBA16" : "not found");
			}
			return result;
		}

		std::uint64_t dump_default_water_image()
		{
			static constexpr std::uint64_t k_default_water_image = 0x1b8cfbb9f67f2399ull;
			if (gfximage::is_dumped(k_default_water_image))
			{
				return k_default_water_image;
			}

			std::array<std::uint8_t, 0x40> pixels{};
			for (std::size_t i = 0; i < 4; i++)
			{
				pixels[i * 16 + 0] = 0x80;
				pixels[i * 16 + 1] = 0x80;
			}

			target::GfxImage image{};
			image.name.value = k_default_water_image;
			image.flags = static_cast<target::GfxImageFlags>(0x2003);
			image.totalSize = static_cast<unsigned int>(pixels.size());
			image.width = 1;
			image.height = 1;
			image.depth = 1;
			image.numElements = 4;
			image.format = static_cast<unsigned char>(target::GFX_PF_R8G8B8A8);
			image.unknown2B = 0x11;
			image.levelCount = 1;
			image.pixels.residentData = reinterpret_cast<char*>(pixels.data());

			target::gfx_image::dump(&image);
			add_csv_row(target::type_to_string(target::ASSET_TYPE_IMAGE),
				target::get_asset_name(target::ASSET_TYPE_IMAGE, &image));
			return k_default_water_image;
		}

		target::GfxWorldWeatherVolumeLighting* clone_volume_lighting(const GfxWorld* world, utils::memory::allocator& allocator)
		{
			const auto* src = material::stock_pbg_baseline();
			const auto result = allocator.allocate<target::GfxWorldWeatherVolumeLighting>();
			if (!src)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": stock T10 PBG baseline not loaded, volumeLighting is empty", xhash_name(world->name).data());
				return result;
			}

			*result = *src;
			result->pbgFlags = static_cast<unsigned short>(src->pbgFlags & ~target::PBG_FLAG_VISIBILITY); // glare from the vision set
			result->unknown458 = copy_array(src->unknown458, src->unknown450Count, allocator);
			result->unknown468 = copy_bytes<unsigned char>(src->unknown468, src->unknown460Count * 0x50, allocator);
			result->unknown478 = copy_bytes<unsigned char>(src->unknown478, src->unknown470Count * 0xD8, allocator);
			result->unknown488 = copy_bytes<unsigned char>(src->unknown488, src->unknown480Count * 0x54, allocator);
			result->unknown498 = copy_bytes<unsigned char>(src->unknown498, src->unknown490Count * 0xC, allocator);
			result->unknown4A0 = copy_array(src->unknown4A0, (src->unknown470Count + 0x1F) >> 5, allocator);
			result->exposures = copy_array(src->exposures, src->exposureCount, allocator);
			result->unknown4C0 = copy_bytes<unsigned char>(src->unknown4C0, src->unknown4B8Count * 0x20, allocator);
			result->unknown4D0 = copy_bytes<unsigned char>(src->unknown4D0, src->unknown4C8Count * 0x1525C, allocator);
			result->bloomCpuParams = copy_array(src->bloomCpuParams, src->bloomCount, allocator);
			result->bloomGpuParams = copy_array(src->bloomGpuParams, src->bloomCount, allocator);
			std::for_each_n(result->bloomGpuParams, result->bloomCount, set_linear_bloom);
			result->unknown508 = copy_bytes<unsigned char>(src->unknown508, src->unknown500Count * 0x290, allocator);
			result->unknown518 = copy_bytes<unsigned char>(src->unknown518, src->unknown500Count * 0xB4, allocator);
			result->atmosphericFogs = copy_array(src->atmosphericFogs, src->atmosphericFogCount, allocator);
			result->volumetricFogs = copy_array(src->volumetricFogs, src->volumetricFogCount, allocator);
			result->unknown558 = copy_bytes<unsigned char>(src->unknown558, src->unknown550Count * 0x78, allocator);
			result->unknown560 = src->unknown560 ? allocator.duplicate_string(src->unknown560) : nullptr;
			result->unknown568 = src->unknown568 ? allocator.duplicate_string(src->unknown568) : nullptr;
			result->unknown578 = copy_bytes<unsigned char>(src->unknown578, src->unknown570Count * 0x80, allocator);
			result->unknown580 = copy_array(src->unknown580, src->unknown570Count, allocator);
			result->unknown590 = copy_bytes<unsigned char>(src->unknown590, src->unknown588Count * 0x80, allocator);
			result->unknown598 = copy_array(src->unknown598, src->unknown588Count, allocator);
			result->unknown690 = copy_array(src->unknown690, src->unknown68ECount, allocator);
			result->unknown698 = copy_array(src->unknown698, src->unknown68ECount, allocator);

			const auto copy_lut = [&](target::GfxImage* img) -> target::GfxImage*
			{
				if (!img)
				{
					return nullptr;
				}

				material::register_donor_image(img);
				return name_reference<target::GfxImage>(img->name.value, allocator);
			};

			const auto vision = find_map_vision(world);
			result->bloomCurveImage = copy_lut(src->bloomCurveImage);

			if (const auto converted_lut = vision ? dump_converted_clut(vision->clut_name, src->gradingLut, allocator) : nullptr)
			{
				result->gradingLut = converted_lut;
				result->displayLut = dump_lut_strip(vision->clut_name + "_t10_identity", grading_lut::identity(), src->gradingLut, allocator);
				ZONETOOL_INFO("gfxworld \"%s\": converted grading CLUT \"%s\" -> hash_%016llx",
					xhash_name(world->name).data(), vision->clut_name.data(), converted_lut->name.value);
			}
			else
			{
				result->gradingLut = copy_lut(src->gradingLut);
				result->displayLut = copy_lut(src->displayLut);
			}

			if (!vision)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": no map vision text, the exposure and fog are stock values", xhash_name(world->name).data());
				return result;
			}

			for (auto i = 0u; i < result->exposureCount; i++)
			{
				convert_exposure(*vision, result->exposures[i]);
			}

			const auto text = find_map_vision_text(world);
			for (auto i = 0u; i < result->atmosphericFogCount; i++)
			{
				convert_atmospheric_fog(text, result->atmosphericFogs[i]);
			}

			for (auto i = 0u; i < result->volumetricFogCount; i++)
			{
				convert_volumetric_fog(text, result->volumetricFogs[i]);
			}

			return result;
		}

		void convert_sky_illumination(const GfxWorldImages17D0& source, target::GfxWorldImages& result, utils::memory::allocator& allocator)
		{
			if (!source.unknown0 || !source.unknown8 || !source.unknown10 || !source.unknown18 || source.boundsMax[0] <= source.boundsMin[0])
			{
				return;
			}

			result.unknown0[0] = name_reference<target::GfxImage>(source.unknown0->name.value, allocator);
			result.unknown0[1] = name_reference<target::GfxImage>(source.unknown8->name.value, allocator);
			result.unknown0[2] = name_reference<target::GfxImage>(source.unknown10->name.value, allocator);
			result.unknown0[3] = name_reference<target::GfxImage>(source.unknown18->name.value, allocator);
			std::memcpy(result.boundsMin, source.boundsMin, sizeof(result.boundsMin));
			std::memcpy(result.boundsMax, source.boundsMax, sizeof(result.boundsMax));
			std::memcpy(result.gridBounds, source.gridBounds, sizeof(result.gridBounds));
			std::memcpy(result.uvScaleBias, source.uvScaleBias, sizeof(result.uvScaleBias));
			std::memcpy(result.skyBasis, source.skyBasis, sizeof(result.skyBasis));

			const vec4_t inv_basis[3] = {
				{0.25f, 0.5f, 0.25f, 0.0f},
				{0.5f, 0.0f, -0.5f, 0.0f},
				{-0.25f, 0.5f, -0.25f, 0.0f},
			};
			std::memcpy(result.skyInvBasis, inv_basis, sizeof(result.skyInvBasis));
			std::memcpy(result.gridDims, source.gridDims, sizeof(result.gridDims));

			result.blobCount = 1;
			result.blobs = allocator.allocate_array<target::GfxWorldImageBlob>(1);
			std::memcpy(result.blobs[0].skyScale, source.skyScale, sizeof(result.blobs[0].skyScale));
			std::memcpy(result.blobs[0].skyBias, source.skyBias, sizeof(result.blobs[0].skyBias));
			std::memcpy(result.blobs[0].skySH, source.skySH, sizeof(result.blobs[0].skySH));
			std::memcpy(result.blobs[0].skySH2, source.skySH, sizeof(result.blobs[0].skySH2));
		}

		void convert_light_grid_zones(const GfxWorld* world, target::GfxWorldData& data, utils::memory::allocator& allocator)
		{
			if (!world->transientZoneCount || !world->transientZones[0])
			{
				return;
			}

			const auto* tz = static_cast<const GfxWorldTransientZone*>(db_find_asset(
				ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE, xhash_name(world->transientZones[0]->name)));
			if (!tz || !tz->lightGrid.chunks || !tz->lightGrid.chunks->chunkCount
				|| !tz->lightGrid.chunks->chunks || !tz->lightGrid.chunks->chunks[0])
			{
				return;
			}

			const auto& ch = *tz->lightGrid.chunks->chunks[0];
			data.lightGridType = target::GFX_LIGHT_GRID_TYPE_GPU;
			data.neuralLightGridAvailable = 1;
			data.lightingZoneCount = 1;
			data.lightingZoneBounds = allocator.allocate<target::Bounds>();
			for (auto axis = 0u; axis < 3; axis++)
			{
				data.lightingZoneBounds->midPoint[axis] = (ch.min[axis] + ch.max[axis]) * 0.5f;
				data.lightingZoneBounds->halfSize[axis] = (ch.max[axis] - ch.min[axis]) * 0.5f;
				data.lightGridZones[0].min[axis] = ch.min[axis];
				data.lightGridZones[0].max[axis] = ch.max[axis];
				data.lightGridZones[0].dim[axis] = ch.dim[axis];
			}

			data.lightGridZones[0].cellSize = ch.dim[0]
				? (ch.max[0] - ch.min[0]) / static_cast<float>(ch.dim[0])
				: 2048.0f;
		}

		const GfxWorldSurface* world_surfaces(const GfxWorld* world)
		{
			return reinterpret_cast<const GfxWorldSurface*>(world->surfaces.surfaces);
		}

		const unsigned short* world_surface_zones(const GfxWorld* world)
		{
			return reinterpret_cast<const unsigned short*>(world->surfaces.surfaceTransientZones);
		}

		const GfxWorld* find_world()
		{
			const GfxWorld* world{};
			db_enum_assets(ASSET_TYPE_GFXWORLD, [&](void* header)
			{
				world = static_cast<const GfxWorld*>(header);
			});
			return world;
		}

		std::optional<unsigned int> find_zone_index(const GfxWorld* world, const GfxWorldTransientZone* zone)
		{
			for (auto i = 0u; i < world->transientZoneCount && i < std::size(world->transientZones); i++)
			{
				if (world->transientZones[i] && world->transientZones[i]->name.value == zone->name.value)
				{
					return i;
				}
			}
			return {};
		}

		std::optional<packed_draw_verts> pack_draw_verts(const GfxWorld* world, const unsigned int zone_index, const GfxWorldTransientZone* zone)
		{
			const auto& verts = zone->drawVerts;
			const auto infos = world_surfaces(world);
			const auto zones = world_surface_zones(world);
			const auto clusters = reinterpret_cast<const XSurfaceTriCluster*>(verts.unknown20);
			if (!infos || !zones || !clusters || !verts.unknown28)
			{
				return {};
			}

			const auto name = xhash_name(zone->name);
			const std::string packed(verts.unknown28, verts.unknown28Size);
			packed_draw_verts result;
			result.clusters.resize(verts.unknown20Count);
			for (auto surface = 0u; surface < world->surfaces.count; surface++)
			{
				const auto& info = infos[surface];
				if (zones[surface] != zone_index || !info.clusterCount)
				{
					continue;
				}

				const auto base = static_cast<unsigned int>(result.stream.size());
				for (auto c = info.firstCluster; c < info.firstCluster + info.clusterCount; c++)
				{
					if (c >= verts.unknown20Count)
					{
						ZONETOOL_ERROR("gfxworldtransientzone \"%s\": surface %u has cluster %u of %u", name.data(), surface, c, verts.unknown20Count);
						return {};
					}

					const auto& cluster = clusters[c];
					const auto triangles = xsurface::unpack_cluster(packed, static_cast<std::size_t>(info.packedIndexOffset) + cluster.packedIndexOffset,
						cluster.vertCount, cluster.triCount);
					if (!triangles || !cluster.vertCount || !cluster.triCount)
					{
						ZONETOOL_ERROR("gfxworldtransientzone \"%s\": cluster %u has bad packed indices", name.data(), c);
						return {};
					}

					auto& converted = result.clusters[c];
					converted.mins = cluster.mins;
					converted.maxs = cluster.maxs;
					converted.triOffset = cluster.triOffset;
					converted.lastTri = cluster.triCount - 1u;
					converted.vertListOffset = cluster.vertListOffset;
					converted.lastVert = cluster.vertCount - 1u;
					converted.packedIndexOffset = static_cast<unsigned int>(result.stream.size()) - base;
					result.stream += xsurface::pack_cluster(*triangles, cluster.vertCount, converted.indexDeltaBits);
				}

				result.surfaces[surface] = {base, static_cast<unsigned int>(result.stream.size()) - base};
			}

			return result;
		}

		packed_zones pack_world_zones(const GfxWorld* world)
		{
			packed_zones result;
			const auto zones = world_surface_zones(world);
			for (auto i = 0u; zones && i < world->surfaces.count; i++)
			{
				const auto zone_index = zones[i];
				if (result.contains(zone_index) || zone_index >= std::size(world->transientZones) || !world->transientZones[zone_index])
				{
					continue;
				}

				const auto zone = static_cast<const GfxWorldTransientZone*>(db_find_asset(ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE,
					xhash_name(world->transientZones[zone_index]->name)));
				result.emplace(zone_index, zone ? pack_draw_verts(world, zone_index, zone) : std::nullopt);
			}
			return result;
		}

		const packed_surface* find_packed_surface(const GfxWorld* world, const packed_zones& packed, const unsigned int surface)
		{
			const auto entry = packed.find(world_surface_zones(world)[surface]);
			if (entry == packed.end() || !entry->second)
			{
				return nullptr;
			}

			const auto found = entry->second->surfaces.find(surface);
			return found != entry->second->surfaces.end() ? &found->second : nullptr;
		}

		unsigned short convert_surface_mask(const unsigned short mask)
		{
			auto result = static_cast<unsigned short>(mask | 0x80);
			if (mask & 0x8)
			{
				result |= 0x100;
			}
			return result;
		}

		unsigned char* convert_surface_records(const GfxWorld* world, const packed_zones& packed, utils::memory::allocator& allocator)
		{
			const auto infos = world_surfaces(world);
			const auto count = world->surfaces.count;
			if (!infos || !world->surfaces.surfaceTransientZones || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::GfxWorldSurface>(count);
			for (auto i = 0u; i < count; i++)
			{
				const auto& info = infos[i];
				auto& converted = result[i];
				converted.xyzOffset = info.xyzOffset;
				converted.vertListOffset = info.vertListOffset;
				converted.firstCluster = info.firstCluster;
				converted.ugbIndex = info.ugbIndex;
				converted.materialIndex = info.materialIndex;
				converted.triCount = info.triCount;
				converted.clusterCount = info.clusterCount;
				converted.vertexCount = info.vertexCount;
				converted.transientZone = info.transientZone;
				converted.unknown1C = convert_surface_mask(info.unknown1C);
				converted.flags = static_cast<unsigned short>(info.flags & ~0x40);
				converted.unknown20 = info.unknown20;
				converted.unknown22 = info.unknown22;
				converted.packedIndexOffset = info.packedIndexOffset;

				if (const auto packed_info = find_packed_surface(world, packed, i))
				{
					converted.packedIndexOffset = packed_info->offset;
				}
				else if (info.clusterCount)
				{
					ZONETOOL_WARNING("gfxworld: surface %u has no repacked indices", i);
				}
			}

			return reinterpret_cast<unsigned char*>(result);
		}

		unsigned char* convert_ugb_surf_data(const GfxWorld* world, const packed_zones& packed, utils::memory::allocator& allocator)
		{
			const auto count = world->surfaces.ugbSurfDataCount;
			const auto source = reinterpret_cast<const GfxWorldUgbSurfData*>(world->surfaces.ugbSurfData);
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::GfxWorldUgbSurfData>(count);
			static_assert(sizeof(target::GfxWorldUgbSurfData) == sizeof(GfxWorldUgbSurfData));
			std::memcpy(result, source, count * sizeof(target::GfxWorldUgbSurfData));

			const auto infos = world_surfaces(world);
			for (auto i = 0u; infos && i < world->surfaces.count; i++)
			{
				const auto packed_info = find_packed_surface(world, packed, i);
				if (!packed_info || infos[i].ugbIndex >= count)
				{
					continue;
				}

				auto& ugb = result[infos[i].ugbIndex];
				ugb.packedIndexOffset = packed_info->offset;
				ugb.packedIndexSize = packed_info->size;
			}

			return reinterpret_cast<unsigned char*>(result);
		}

		unsigned char* convert_surface_groups(const GfxWorldSurfaces& surfaces, utils::memory::allocator& allocator)
		{
			if (!surfaces.surfaceGroups || !surfaces.surfaceGroupCount)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::GfxWorldSurfaceGroup>(surfaces.surfaceGroupCount);
			for (auto i = 0u; i < surfaces.surfaceGroupCount; i++)
			{
				const auto& group = surfaces.surfaceGroups[i];
				auto& converted = result[i];
				std::memcpy(converted.unknown0, group.unknown0, sizeof(converted.unknown0));
				std::memcpy(&converted.bounds, &group.bounds, sizeof(converted.bounds));
				converted.startSurfIndex = group.startSurfIndex;
				converted.endSurfIndex = group.endSurfIndex;
			}

			return reinterpret_cast<unsigned char*>(result);
		}

		void convert_surfaces(const GfxWorld* world, target::GfxWorldSurfaces& result, utils::memory::allocator& allocator)
		{
			const auto& surfaces = world->surfaces;
			const auto packed = pack_world_zones(world);
			const auto count = surfaces.count;

			result.count = count;
			std::memcpy(result.unknown4, &surfaces.worldSurfaceCount, sizeof(result.unknown4));
			result.ugbSurfDataCount = surfaces.ugbSurfDataCount;
			result.materialCount = surfaces.materialCount;
			result.unknownB0Size = (surfaces.materialCount + 3) & ~3u;
			result.surfaceGroupCount = surfaces.surfaceGroupCount;
			std::memcpy(result.unknown18, surfaces.unknown14, sizeof(result.unknown18));

			result.surfaceGroups = convert_surface_groups(surfaces, allocator);
			result.surfaceIndices = copy_bytes<unsigned int>(surfaces.surfaceIndices, count * sizeof(unsigned int), allocator);
			result.surfaces = convert_surface_records(world, packed, allocator);
			result.surfaceBounds = copy_bytes<unsigned char>(surfaces.surfaceBounds, count * sizeof(Bounds), allocator);
			result.surfaceTransientZones = copy_bytes<unsigned short>(surfaces.surfaceTransientZones, count * sizeof(unsigned short), allocator);

			if (surfaces.materials && surfaces.materialCount)
			{
				result.materials = allocator.allocate_array<target::Material*>(surfaces.materialCount);
				for (auto i = 0u; i < surfaces.materialCount; i++)
				{
					result.materials[i] = surfaces.materials[i] ? name_reference<target::Material>(surfaces.materials[i]->name.value, allocator) : nullptr;
				}
			}

			result.unknownB0 = allocator.allocate_array<unsigned char>(result.unknownB0Size);
			result.ugbSurfData = convert_ugb_surf_data(world, packed, allocator);
			result.vertexQuantization = copy_bytes<unsigned char>(surfaces.vertexQuantization, surfaces.ugbSurfDataCount * 0x10, allocator);
			std::memcpy(result.unknownD0, surfaces.unknownB8, sizeof(result.unknownD0));

			std::memcpy(result.unknownF0.unknown0, surfaces.unknownD8.unknown0, sizeof(result.unknownF0.unknown0));
			result.unknownF0.unknown8Count = surfaces.unknownD8.unknown8;
			result.unknownF0.unknownCCount = surfaces.unknownD8.unknownC;
			std::memcpy(result.unknownF0.unknown10, surfaces.unknownD8.unknown10, sizeof(result.unknownF0.unknown10));
			result.unknownF0.unknown20 = copy_bytes<unsigned int>(surfaces.unknownD8.unknown20, surfaces.unknownD8.unknown8 * sizeof(unsigned int), allocator);
			result.unknownF0.unknown28 = copy_bytes<unsigned int>(surfaces.unknownD8.unknown28, surfaces.unknownD8.unknownC * sizeof(unsigned int), allocator);

			result.unknown124Count = surfaces.unknown10C;
			result.unknown128 = copy_bytes<unsigned char>(surfaces.unknown110, surfaces.unknown10C * 0x20, allocator);
			result.unknown120Count = surfaces.unknown108;
			result.unknown130 = copy_bytes<unsigned char>(surfaces.unknown118, surfaces.unknown108 * 0x30, allocator);
			result.unknown138 = copy_bytes<unsigned int>(surfaces.unknown120, ((surfaces.unknown108 + 0x1F) >> 5) * sizeof(unsigned int), allocator);
			result.unknown140Count = surfaces.unknown128;
			result.unknown148 = copy_bytes<unsigned char>(surfaces.unknown130, surfaces.unknown128 * 0x28, allocator);
			result.unknown160 = copy_bytes<unsigned int>(surfaces.unknown148, surfaces.unknown128 * sizeof(unsigned int), allocator);
			result.unknown154Count = surfaces.unknown13C;
			result.unknown158 = copy_bytes<unsigned char>(surfaces.unknown140, surfaces.unknown13C * 0x10, allocator);
			result.materialFlags = copy_bytes<unsigned int>(surfaces.materialFlags, surfaces.materialCount * sizeof(unsigned int), allocator);
			result.unknown16CCount = surfaces.unknown150;
			result.unknown178 = copy_bytes<unsigned char>(surfaces.unknown160, surfaces.unknown150 * 0x10, allocator);
		}

		void convert_primary_light_counts(const GfxWorldCells& cells, target::GfxWorldPrimaryLightCounts& result)
		{
			result.lastSunPrimaryLightIndex = cells.lastSunPrimaryLightIndex;
			result.primaryLightCount = cells.primaryLightCount;
			result.firstMutablePrimaryLight = cells.firstMutablePrimaryLight;
			result.mutablePrimaryLightCount = cells.mutablePrimaryLightCount;
			result.firstStaticScriptablesPrimaryLight = cells.firstStaticScriptablesPrimaryLight;
			result.staticScriptablesPrimaryLightCount = cells.staticScriptablesPrimaryLightCount;
			result.firstStaticScriptablePrimaryLight = cells.firstStaticScriptablePrimaryLight;
			result.staticScriptablePrimaryLightCount = cells.staticScriptablePrimaryLightCount;
			result.firstMovingScriptablePrimaryLight = cells.firstMovingScriptablePrimaryLight;
			result.movingScriptablePrimaryLightCount = cells.movingScriptablePrimaryLightCount;
			result.staticSpotOmniPrimaryLightCountAligned = cells.staticSpotOmniPrimaryLightCountAligned;
			result.shadowBitsArrayPitch = cells.shadowBitsArrayPitch;
		}

		unsigned int word_count(const unsigned int bit_count)
		{
			return (bit_count + 31) / 32;
		}

		void convert_dpvs_counts(const GfxWorldDpvsStatic& dpvs, target::GfxWorldData& result)
		{
			result.smodelCollectionWordCount = word_count(result.smodels.collectionCount);
			result.surfaceWordCount = word_count(result.surfaces.count);
			result.unknown6240WordCount = word_count(result.surfaces.unknown140Count);
			result.unknown6244WordCount = word_count(result.surfaces.unknown154Count);
			result.unknown6248 = dpvs.smodelCollectionCount;
			result.unknown624C = dpvs.unknown14;
			result.unknown6250 = dpvs.unknown18;
			result.primaryLightWordCount = dpvs.primaryLightWordCount;
			result.probeInstanceWordCount = word_count(result.reflectionProbes.probeCount);
			result.spotOmniLightBitCount = dpvs.spotOmniLightBitCount;
			result.clientWordCount = 7040; // TODO: stock T10 value (3 of 3 maps), JUP has 5504
			result.lightClientWordCount = result.clientWordCount * result.primaryLightWordCount;
			result.umbraType3WordCount = dpvs.umbraType3WordCount;
			result.decalVolumeWordCount = word_count(result.decalVolumes.unknown8Count);
			result.dynEntWordCount = dpvs.dynEntWordCount;
			result.dynEntCount = dpvs.dynEntCount;
			result.dynEntBitCount = dpvs.dynEntBitCount;
			result.dynEntLightBitCount = dpvs.dynEntLightBitCount;
		}

		void convert_dpvs_planes(const GfxWorldDpvsPlanes& planes, target::GfxWorldDpvsPlanes& result, utils::memory::allocator& allocator)
		{
			const auto nodes = reinterpret_cast<const GfxWorldAabbNode*>(planes.nodes);
			if (!nodes || !planes.nodeCount)
			{
				return;
			}

			const auto converted_nodes = allocator.allocate_array<target::GfxWorldAabbNode>(planes.nodeCount);
			for (auto i = 0u; i < planes.nodeCount; i++)
			{
				const auto& node = nodes[i];
				auto& converted = converted_nodes[i];
				std::memcpy(&converted.bounds, &node.bounds, sizeof(converted.bounds));
				converted.startSurfIndex = node.startSurfIndex;
				converted.endSurfIndex = node.endSurfIndex;
				converted.surfaceCount = 0;
				converted.childCount = node.childCount;
				converted.startSmodelIndex = node.startSmodelIndex;
				converted.endSmodelIndex = node.endSmodelIndex;
				converted.smodelCount = 0;
				converted.childrenOffset = node.childrenOffset / static_cast<int>(sizeof(GfxWorldAabbNode))
					* static_cast<int>(sizeof(target::GfxWorldAabbNode));
			}

			result.nodeCount = planes.nodeCount;
			result.nodes = reinterpret_cast<unsigned char*>(converted_nodes);
			result.surfaceIndexCount = planes.surfaceIndexCount;
			result.surfaceIndices = copy_array(planes.surfaceIndices, planes.surfaceIndexCount, allocator);
			result.smodelIndexCount = planes.smodelIndexCount;
			result.smodelIndices = copy_array(planes.smodelIndices, planes.smodelIndexCount, allocator);
		}

		target::GfxWorldHeightfield* convert_heightfields(const GfxWorldUnknown1A70* source, const unsigned int count, utils::memory::allocator& allocator)
		{
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::GfxWorldHeightfield>(count);
			for (auto i = 0u; i < count; i++)
			{
				static_assert(sizeof(result[i].unknown0) == offsetof(GfxWorldUnknown1A70, unknown58));
				std::memcpy(result[i].unknown0, &source[i], sizeof(result[i].unknown0));
				result[i].image = source[i].unknown58 ? name_reference<target::GfxImage>(source[i].unknown58->name.value, allocator) : nullptr;
			}
			return result;
		}

		template <typename Target, typename Source>
		Target** asset_references(Source* const* assets, const unsigned int count, utils::memory::allocator& allocator)
		{
			if (!assets || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<Target*>(count);
			for (auto i = 0u; i < count; i++)
			{
				result[i] = assets[i] ? name_reference<Target>(assets[i]->name.value, allocator) : nullptr;
			}
			return result;
		}

		target::GfxImage** image_references(GfxImage* const* images, const unsigned int count, utils::memory::allocator& allocator)
		{
			return asset_references<target::GfxImage>(images, count, allocator);
		}

		unsigned int convert_probe_image_indirection(const unsigned int value)
		{
			if ((value >> 20) != 0xFFF)
			{
				ZONETOOL_WARNING("gfxworld: reflection probe image indirection 0x%X has an unknown form", value);
				return value;
			}

			return (0xFFFu << 16) | (value & 0xFFFFF);
		}

		void convert_probe_volumes(const GfxWorldReflectionProbes& source, target::GfxWorldReflectionProbes& result, utils::memory::allocator& allocator)
		{
			if (!source.unknown60 || !source.unknown58)
			{
				return;
			}

			result.volumeCount = source.unknown58;
			result.volumes = allocator.allocate_array<target::GfxWorldProbeVolume>(source.unknown58);
			for (auto i = 0u; i < source.unknown58; i++)
			{
				result.volumes[i].count = 1;
				result.volumes[i].probes = allocator.allocate<target::GfxWorldProbeVolumeProbe>();
				result.volumes[i].probes->probeIndex = static_cast<unsigned short>(i);
			}
		}

		target::GfxTransientReflectionProbes* convert_transient_reflection_probes(const GfxWorldReflectionProbes& source, utils::memory::allocator& allocator)
		{
			if (!source.unknown60 || !source.unknown58)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::GfxTransientReflectionProbes>();
			result->probeCount = static_cast<unsigned short>(source.unknown58);
			result->instances = allocator.allocate_array<unsigned short>(source.unknown58);
			result->probes = allocator.allocate_array<target::GfxTransientReflectionProbe>(source.unknown58);
			for (auto i = 0u; i < source.unknown58; i++)
			{
				result->instances[i] = static_cast<unsigned short>(i);
				std::memcpy(result->probes[i].unknown0, source.unknown60 + i * sizeof(result->probes[i].unknown0), sizeof(result->probes[i].unknown0));
				result->probes[i].unknownF8 = 300.0f; // TODO: stock T10 value (144 of 144 probes)
			}
			return result;
		}

		void convert_reflection_probes(const GfxWorldReflectionProbes& source, target::GfxWorldReflectionProbes& result, utils::memory::allocator& allocator)
		{
			result.imageCount = source.unknown8;
			result.images = image_references(source.unknown10, source.unknown8, allocator);

			result.probeCount = source.unknown4;
			if (source.unknown18 && source.unknown4)
			{
				const auto probes = allocator.allocate_array<target::GfxWorldReflectionProbe>(source.unknown4);
				for (auto i = 0u; i < source.unknown4; i++)
				{
					const auto& probe = source.unknown18[i];
					auto& converted = probes[i];
					std::memcpy(converted.unknown0, probe.unknown0, sizeof(converted.unknown0));
					std::memcpy(converted.origin, probe.origin, sizeof(converted.origin));
					std::memcpy(converted.angles, probe.angles, sizeof(converted.angles));
					converted.startInstance = probe.startInstance;
					converted.endInstance = probe.endInstance;
					converted.probeRelightingIndex = probe.probeRelightingIndex;
					converted.unknown2E = probe.unknown2E;
					converted.probeImageIndirection = convert_probe_image_indirection(probe.probeImageIndirection);
				}
				result.probes = reinterpret_cast<unsigned char*>(probes);
			}

			result.unknown48Count = source.unknown20;
			result.unknown10 = copy_bytes<unsigned char>(source.unknown28, 0x1C * source.unknown20, allocator);
			result.unknown18 = copy_bytes<unsigned char>(source.unknown30, 0x28 * source.unknown20, allocator);
			result.unknown4CCount = source.unknown38;
			result.unknown28 = copy_bytes<unsigned short>(source.unknown40, 2 * source.unknown38, allocator);
			result.unknown50Count = source.unknown48;
			result.unknown20 = image_references(source.unknown50, source.unknown48, allocator);
			result.unknown38 = copy_bytes<unsigned char>(source.unknown78, 0x90 * source.unknown4, allocator);
			convert_probe_volumes(source, result, allocator);

			result.unknown5C = 4000.0f; // TODO: stock T10 value (4 of 4 maps)
			result.unknown60 = 6000.0f;
			result.unknown64 = 31500.0f;
			result.unknown68 = 0x100;

			if (source.unknown68)
			{
				ZONETOOL_WARNING("gfxworld: %u probe volumes are not converted", source.unknown68);
			}
		}

		void convert_umbra(const GfxWorldUmbra& umbra, target::GfxWorldUmbra& result, utils::memory::allocator& allocator)
		{
			if (!umbra.tomes || !umbra.tomeCount)
			{
				return;
			}

			result.tomeCount = umbra.tomeCount;
			result.tomes = allocator.allocate_array<target::GfxUmbraTome*>(umbra.tomeCount);
			for (auto i = 0u; i < umbra.tomeCount; i++)
			{
				result.tomes[i] = umbra.tomes[i] ? name_reference<target::GfxUmbraTome>(umbra.tomes[i]->name.value, allocator) : nullptr;
			}
		}

		void convert_stream_load_def(const GfxWorldGpuBuffer& source, target::GfxShaderLoadDef& result, const std::string& world_name, utils::memory::allocator& allocator)
		{
			if (source.flags & 0x80000000u)
			{
				result.program = copy_bytes<char>(source.data, source.size, allocator);
				result.programSize = source.size;
				result.flags = static_cast<target::GfxShaderLoadDefFlags>(source.flags);
				return;
			}

			const auto key = static_cast<std::uint64_t>(source.size) | (static_cast<std::uint64_t>(source.flags) << 32);
			if (!key)
			{
				return;
			}

			const auto blob = zonetool::jup::xpak::read(key);
			if (!blob)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": stream tree blob %016llX is not on disk", world_name.data(), key);
				return;
			}

			const auto path = filesystem::get_dump_path() + zonetool::xpak::get_entry_name(key);
			if (!utils::io::write_file(path, *blob))
			{
				ZONETOOL_WARNING("gfxworld \"%s\": cannot write stream tree blob \"%s\"", world_name.data(), path.data());
				return;
			}

			result.programSize = source.size;
			result.flags = static_cast<target::GfxShaderLoadDefFlags>(source.flags);
		}

		std::optional<std::string> convert_stream_tree_grid_blob(const std::string& data, const std::string& world_name)
		{
			constexpr std::size_t header_size = 0x70;
			if (data.size() < header_size)
			{
				return {};
			}

			unsigned int counts[5]{};
			std::memcpy(counts, data.data() + 0x58, sizeof(counts));
			const auto prefix_size = header_size + static_cast<std::size_t>(counts[0]) * 0x2C +
				static_cast<std::size_t>(counts[1]) * 4 + static_cast<std::size_t>(counts[2]) * 4;
			const auto src_bounds_size = static_cast<std::size_t>(counts[3]) * 12;
			const auto tail_size = static_cast<std::size_t>(counts[4]) * 2 + static_cast<std::size_t>(counts[3]);
			if (data.size() < prefix_size + src_bounds_size + tail_size)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": stream tree grid blob is too small (%zu bytes)", world_name.data(), data.size());
				return {};
			}

			std::string result;
			result.reserve(((prefix_size + static_cast<std::size_t>(counts[3]) * 24 + tail_size) + 15) & ~std::size_t{15});
			result.append(data.data(), prefix_size);

			const char zero_half_size[12]{};
			for (auto i = 0u; i < counts[3]; i++)
			{
				result.append(data.data() + prefix_size + static_cast<std::size_t>(i) * 12, 12);
				result.append(zero_half_size, sizeof(zero_half_size));
			}

			result.append(data.data() + prefix_size + src_bounds_size, tail_size);
			if (const auto rem = result.size() & 15)
			{
				result.append(16 - rem, '\0');
			}

			return result;
		}

		void convert_stream_tree_grid_load_def(const GfxWorldGpuBuffer& source, target::GfxShaderLoadDef& result, const std::string& world_name, utils::memory::allocator& allocator)
		{
			if (source.flags & 0x80000000u)
			{
				if (!source.data || !source.size)
				{
					return;
				}

				const std::string blob(reinterpret_cast<const char*>(source.data), source.size);
				if (const auto converted = convert_stream_tree_grid_blob(blob, world_name))
				{
					result.program = copy_bytes<char>(converted->data(), converted->size(), allocator);
					result.programSize = static_cast<unsigned int>(converted->size());
					result.flags = static_cast<target::GfxShaderLoadDefFlags>(source.flags);
				}
				return;
			}

			const auto source_key = static_cast<std::uint64_t>(source.size) | (static_cast<std::uint64_t>(source.flags) << 32);
			if (!source_key)
			{
				return;
			}

			const auto blob = zonetool::jup::xpak::read(source_key);
			if (!blob)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": stream tree grid blob %016llX is not on disk", world_name.data(), source_key);
				return;
			}

			const auto converted = convert_stream_tree_grid_blob(*blob, world_name);
			if (!converted)
			{
				return;
			}

			const auto key = zonetool::xpak::make_key(*converted);
			const auto path = filesystem::get_dump_path() + zonetool::xpak::get_entry_name(key);
			if (!utils::io::write_file(path, *converted))
			{
				ZONETOOL_WARNING("gfxworld \"%s\": cannot write stream tree grid blob \"%s\"", world_name.data(), path.data());
				return;
			}

			result.programSize = static_cast<unsigned int>(key);
			result.flags = static_cast<target::GfxShaderLoadDefFlags>(key >> 32);
		}

		void convert_shaders(const GfxWorldUnknown23A0& source, target::GfxWorldShaders& result, const std::string& world_name, utils::memory::allocator& allocator)
		{
			result.loadDefCount = source.unknown18;
			if (source.unknown0 && source.unknown18)
			{
				result.loadDefs = allocator.allocate_array<target::GfxWorldShaderLoadDef>(source.unknown18);
				for (auto i = 0u; i < source.unknown18; i++)
				{
					const auto& src_def = source.unknown0[i];
					auto& dst_def = result.loadDefs[i];
					convert_stream_load_def(src_def.unknown0, dst_def.loadDef, world_name, allocator);
					const auto count10 = static_cast<std::size_t>(src_def.unknown1C) + src_def.unknown1E;
					dst_def.unknown10 = copy_bytes<unsigned char>(src_def.unknown10, count10 * 8, allocator);
					std::memcpy(dst_def.unknown18, src_def.unknown18, sizeof(dst_def.unknown18));
					dst_def.unknown1CCount = src_def.unknown1C;
					dst_def.unknown1ECount = src_def.unknown1E;
					std::memcpy(dst_def.unknown20, src_def.unknown20, sizeof(dst_def.unknown20));
				}
			}

			result.materialCount = source.unknown1C;
			result.materials = asset_references<target::Material>(source.unknown8, source.unknown1C, allocator);
			result.imageCount = source.unknown20;
			result.images = image_references(source.unknown10, source.unknown20, allocator);
			std::memcpy(result.unknown24, source.unknown24, sizeof(result.unknown24));

			convert_stream_load_def(source.unknown28.unknown0, result.loadDef, world_name, allocator);
			const auto count38 = static_cast<std::size_t>(source.unknown28.unknown18) + source.unknown28.unknown1A;
			result.unknown38 = copy_bytes<unsigned char>(source.unknown28.unknown10, count38 * 8, allocator);
			result.unknown40Count = source.unknown28.unknown18;
			result.unknown42Count = source.unknown28.unknown1A;
			std::memcpy(result.unknown44, source.unknown28.unknown1C, sizeof(source.unknown28.unknown1C));
			std::memcpy(result.unknown44 + sizeof(source.unknown28.unknown1C), source.unknown48, sizeof(source.unknown48));
		}

		void convert_model_resources(const GfxWorldUnknown2408& source, target::GfxWorldModelResources& result, const std::string& world_name, utils::memory::allocator& allocator)
		{
			result.loadDefCount = source.unknown44;
			if (source.unknown0 && source.unknown44)
			{
				result.loadDefs = allocator.allocate_array<target::GfxShaderLoadDef>(source.unknown44);
				for (auto i = 0u; i < source.unknown44; i++)
				{
					convert_stream_tree_grid_load_def(source.unknown0[i], result.loadDefs[i], world_name, allocator);
				}
			}

			result.materialCount = source.unknown4C;
			result.materials = asset_references<target::Material>(source.unknown8, source.unknown4C, allocator);
			result.imageCount = source.unknown50;
			result.images = image_references(source.unknown10, source.unknown50, allocator);
			result.modelCount = source.unknown54;
			if (source.unknown18 && source.unknown54)
			{
				result.models = allocator.allocate_array<target::XModel*>(source.unknown54);
				for (auto i = 0u; i < source.unknown54; i++)
				{
					result.models[i] = source.unknown18[i] ? xmodel::reference(source.unknown18[i], allocator) : nullptr;
				}
			}
			result.unknown58Count = source.unknown58;
			result.unknown20 = copy_bytes<unsigned short>(source.unknown20, source.unknown58 * sizeof(unsigned short), allocator);
			std::memcpy(result.unknown28, source.unknown28, sizeof(result.unknown28));
			std::memcpy(result.unknown48, source.unknown48, sizeof(result.unknown48));
			std::memcpy(result.unknown5C, source.unknown5C, sizeof(result.unknown5C));
		}

		unsigned int leading_opaque_material_count(const GfxSModelSurfMatIndirection* surfaces, const unsigned int surface_count, const unsigned int material_count)
		{
			std::vector<bool> opaque(material_count, true);
			for (auto i = 0u; i < surface_count; i++)
			{
				if (surfaces[i].smodelMaterialIndex < material_count && (surfaces[i].cullType | 0x80) != target::SMODEL_SURF_CULL_OPAQUE)
				{
					opaque[surfaces[i].smodelMaterialIndex] = false;
				}
			}

			auto count = 0u;
			while (count < material_count && opaque[count])
			{
				count++;
			}

			return count;
		}

		target::GfxWorldStaticModelCollection* convert_static_model_collections(const GfxWorld* world, utils::memory::allocator& allocator)
		{
			const auto& smodels = world->smodels;
			const auto source = reinterpret_cast<const GfxStaticModelCollection*>(smodels.collections);
			if (!source || !smodels.collectionCount)
			{
				return nullptr;
			}

			auto stripped = 0u;
			const auto result = allocator.allocate_array<target::GfxWorldStaticModelCollection>(smodels.collectionCount);
			for (auto i = 0u; i < smodels.collectionCount; i++)
			{
				result[i].firstInstance = source[i].firstInstance;
				result[i].instanceCount = source[i].instanceCount;
				result[i].smodelIndex = source[i].smodelIndex;
				result[i].transientGfxWorldPlaced = source[i].transientGfxWorldPlaced;
				result[i].clutterIndex = source[i].clutterIndex;
				result[i].flags = source[i].flags & ~target::STATIC_MODEL_COLLECTION_FLAG_UNKNOWN_40;
				result[i].pad = source[i].pad;
				stripped += (source[i].flags & STATIC_MODEL_COLLECTION_FLAG_UNKNOWN_40) != 0;
			}

			if (stripped)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": %u static model collections lose flag 0x40, the runtime queues are not converted", xhash_name(world->name).data(), stripped); // TODO: runtime queues
			}

			return result;
		}

		target::GfxWorldStaticModelIndirection* convert_static_model_indirection(const GfxWorldStaticModels& smodels, utils::memory::allocator& allocator)
		{
			const auto source = reinterpret_cast<const GfxModelStaticIndirection*>(smodels.modelStaticIndirection);
			if (!source || !smodels.instanceCount)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::GfxWorldStaticModelIndirection>(smodels.instanceCount);
			for (auto i = 0u; i < smodels.instanceCount; i++)
			{
				std::memcpy(&result[i].indirection, &source[i], sizeof(result[i].indirection));
				result[i].unknown8 = 0xFFFF0000; // TODO: stock T10 value (99.9% of instances)
			}

			return result;
		}

		target::GfxWorldStaticModelExpansion* convert_static_model_expansion(const GfxWorldStaticModels& smodels, utils::memory::allocator& allocator)
		{
			const auto source = reinterpret_cast<const GfxWorldStaticModelExpansion*>(smodels.smodelExpansionData);
			if (!source || !smodels.modelCount)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::GfxWorldStaticModelExpansion>(smodels.modelCount);
			for (auto i = 0u; i < smodels.modelCount; i++)
			{
				const auto& model = source[i];
				auto& expansion = result[i];
				const auto lod_count = std::min(static_cast<unsigned int>(model.numLods >> 4), static_cast<unsigned int>(std::size(expansion.lodInfo)));

				expansion.firstStaticModelSurfaceIndex = model.firstStaticModelSurfaceIndex;
				expansion.numLods = model.numLods;
				expansion.numSurfs = model.numSurfs;
				std::memcpy(&expansion.modelBounds, &model.modelBounds, sizeof(expansion.modelBounds));

				auto surface = 0u;
				for (auto lod = 0u; lod < lod_count; lod++)
				{
					const auto stored = lod < std::size(model.lodInfo);
					expansion.lodInfo[lod].surfOffset = static_cast<unsigned short>(stored ? model.lodInfo[lod].surfOffset : surface);
					expansion.lodInfo[lod].surfCount = static_cast<unsigned short>(stored ? model.lodInfo[lod].surfCount : model.numSurfs - surface);
					surface = expansion.lodInfo[lod].surfOffset + expansion.lodInfo[lod].surfCount;

					for (auto& distances : expansion.lodDist)
					{
						distances[lod] = model.lodDist[lod + 1]; // TODO: the 3 distance sets of T10 are equal in some stock models
					}
				}
			}

			return result;
		}

		target::GfxWorldStaticModelSurfMaterial* convert_static_model_surface_materials(const GfxWorldStaticModels& smodels, utils::memory::allocator& allocator)
		{
			const auto source = reinterpret_cast<const GfxSModelSurfMatIndirection*>(smodels.smodelSurfMatIndirection);
			if (!source || !smodels.surfaceCount)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::GfxWorldStaticModelSurfMaterial>(smodels.surfaceCount);
			for (auto i = 0u; i < smodels.surfaceCount; i++)
			{
				result[i].smodelMaterialIndex = source[i].smodelMaterialIndex;
				result[i].cullType = source[i].cullType | 0x80; // TODO: set in all stock T10 surfaces
				result[i].unknown3 = (source[i].cullType & target::SMODEL_SURF_CULL_SMALL_TRIANGLE) ? 1 : 0; // TODO: stock T10 rule
				result[i].emitType = source[i].emitType; // TODO: stock T10 has extra bits 0x200, 0x800, 0x2000, 0x4000
			}

			return result;
		}

		void convert_static_models(const GfxWorld* world, target::GfxWorldStaticModels& result, utils::memory::allocator& allocator)
		{
			const auto& smodels = world->smodels;

			result.surfaceCount = smodels.surfaceCount;
			result.modelCount = smodels.modelCount;
			result.collectionCount = smodels.collectionCount;
			result.instanceCount = smodels.instanceCount;
			result.clutterCollectionCount = smodels.clutterCollectionCount;
			result.unknown18Count = smodels.lmapTransformsCount;
			result.materialCount = smodels.materialCount;
			result.unknown20Size = (smodels.materialCount + 3) & ~3u;

			if (smodels.runtimeQueue0Count || smodels.runtimeQueue1Count || smodels.runtimeQueue2Count || smodels.paletteCount)
			{
				ZONETOOL_WARNING("gfxworld \"%s\": the static model runtime queues and palettes are not converted", xhash_name(world->name).data()); // TODO: queues and palettes
			}

			result.surfaces = copy_bytes<unsigned int>(smodels.surfaces, smodels.surfaceCount * sizeof(unsigned int), allocator);

			if (smodels.models && smodels.modelCount)
			{
				result.models = allocator.allocate_array<target::GfxWorldStaticModel>(smodels.modelCount);
				for (auto i = 0u; i < smodels.modelCount; i++)
				{
					if (const auto model = smodels.models[i].unknown0)
					{
						result.models[i].model = xmodel::reference(model, allocator);
					}

					result.models[i].flags = static_cast<unsigned char>(smodels.models[i].unknown8[0]);
					std::memcpy(result.models[i].unknown9, smodels.models[i].unknown8 + 1, sizeof(result.models[i].unknown9));
				}
			}

			result.clutterCollections = copy_bytes<unsigned char>(smodels.clutterCollections, smodels.clutterCollectionCount * sizeof(GfxClutterCollection), allocator);
			result.collections = convert_static_model_collections(world, allocator);
			result.instanceFlags = copy_bytes<unsigned char>(smodels.instanceFlags, smodels.instanceCount, allocator); // TODO: JUP values 11, 13, 15 and 17 are not in stock T10
			result.collectionBounds = copy_bytes<unsigned char>(smodels.collectionBounds, smodels.collectionCount * sizeof(Bounds), allocator);

			if (smodels.materials && smodels.materialCount)
			{
				result.materials = allocator.allocate_array<target::Material*>(smodels.materialCount);
				for (auto i = 0u; i < smodels.materialCount; i++)
				{
					result.materials[i] = smodels.materials[i] ? name_reference<target::Material>(smodels.materials[i]->name.value, allocator) : nullptr;
				}
			}

			result.modelStaticIndirection = convert_static_model_indirection(smodels, allocator);
			result.smodelInstanceData = copy_bytes<unsigned char>(smodels.smodelInstanceData, smodels.instanceCount * sizeof(GfxSModelInstanceData), allocator);
			result.unknownE8 = copy_bytes<unsigned char>(smodels.lmapTransforms, smodels.lmapTransformsCount * 0xA, allocator);
			result.smodelSurfData = copy_bytes<unsigned char>(smodels.smodelSurfData, smodels.surfaceCount * sizeof(GfxBaseSModelSurfData), allocator);
			result.unknown108 = copy_bytes<unsigned char>(smodels.clutterCollectionGPUData, smodels.clutterCollectionCount * sizeof(GfxClutterCollectionGPUData), allocator);
			result.smodelExpansionData = convert_static_model_expansion(smodels, allocator);
			result.smodelSurfMatIndirection = convert_static_model_surface_materials(smodels, allocator);
			result.unknown148 = result.unknown20Size ? allocator.allocate_array<unsigned char>(result.unknown20Size) : nullptr;
			result.smodelSurfUGBIndirection = copy_bytes<unsigned int>(smodels.smodelSurfUGBIndirection, smodels.surfaceCount * sizeof(unsigned int), allocator);

			const auto surface_materials = reinterpret_cast<const GfxSModelSurfMatIndirection*>(smodels.smodelSurfMatIndirection);
			const auto opaque_count = surface_materials ? leading_opaque_material_count(surface_materials, smodels.surfaceCount, smodels.materialCount) : 0u;
			result.unknown48 = opaque_count; // TODO: material group counts, no reader found
			result.unknown4C = opaque_count;
			result.unknown54 = smodels.materialCount;
			result.unknown5C = smodels.materialCount;
			result.unknown64 = smodels.materialCount;
		}

		void convert_decal_volumes(const GfxWorldUnknown2580& source, target::GfxWorldDecalVolumes& result, utils::memory::allocator& allocator)
		{
			result.materialCount = source.unknown0;
			result.maskCount = source.unknown4;
			result.unknown8Count = source.unknown8;

			if (source.unknown10 && source.unknown0)
			{
				result.materials = allocator.allocate_array<target::Material*>(source.unknown0);
				for (auto i = 0u; i < source.unknown0; i++)
				{
					result.materials[i] = source.unknown10[i] ? name_reference<target::Material>(source.unknown10[i]->name.value, allocator) : nullptr;
				}
			}

			if (source.unknown18 && source.unknown4)
			{
				result.masks = allocator.allocate_array<target::GfxDecalVolumeMask*>(source.unknown4);
				for (auto i = 0u; i < source.unknown4; i++)
				{
					result.masks[i] = source.unknown18[i] ? name_reference<target::GfxDecalVolumeMask>(source.unknown18[i]->name.value, allocator) : nullptr;
				}
			}

			result.unknown20 = copy_bytes<std::uint64_t>(source.unknown20, source.unknown8 * sizeof(std::uint64_t), allocator);
			result.unknown28 = source.unknown0 ? allocator.allocate_array<unsigned int>(source.unknown0) : nullptr;
			result.unknown30 = source.unknown4 ? allocator.allocate_array<unsigned int>(source.unknown4) : nullptr;
		}

		void convert_umbra_type3_entries(const GfxWorldUnknown4620& source, target::GfxWorldData& result, utils::memory::allocator& allocator)
		{
			std::memcpy(result.unknownAB28, source.unknown0, sizeof(result.unknownAB28));
			result.unknownAB30Count = source.unknown4;
			if (!source.unknown8 || !source.unknown4)
			{
				return;
			}

			result.unknownAB30 = allocator.allocate_array<target::GfxWorldUnknownAB30>(source.unknown4);
			for (auto i = 0u; i < source.unknown4; i++)
			{
				const auto& entry = source.unknown8[i];
				result.unknownAB30[i].count = entry.unknown0;
				result.unknownAB30[i].data = copy_bytes<unsigned int>(entry.unknown8, entry.unknown0 * sizeof(unsigned int), allocator);
			}
		}

		void convert_static_shadow_casters(const GfxWorldUnknown13A0& source, target::GfxWorldUnknown6480& result, utils::memory::allocator& allocator)
		{
			result.unknown20Count = source.unknown0;
			result.unknown24Count = source.unknown4;
			result.unknown28Count = source.unknown8;
			result.unknown2CCount = source.unknown28;
			result.unknown0 = copy_bytes<unsigned short>(source.unknown10, source.unknown0 * sizeof(unsigned short), allocator);
			result.unknown10 = copy_bytes<unsigned int>(source.unknown18, source.unknown4 * sizeof(unsigned int), allocator);
			result.unknown18 = copy_bytes<unsigned char>(source.unknown20, source.unknown8 * 0x14, allocator);
			result.unknown30 = copy_bytes<unsigned int>(source.unknown30, source.unknown28 * sizeof(unsigned int), allocator);
			if (source.unknown0)
			{
				result.unknown8 = allocator.allocate_array<unsigned char>(source.unknown0);
				std::memset(result.unknown8, 7, source.unknown0); // stock value
			}
		}

		target::GfxWorld* convert(const GfxWorld* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::GfxWorld>();
			result->name.value = asset->name.value;

			const auto data = allocator.allocate<target::GfxWorldData>();
			result->data = data;
			data->name.value = asset->name.value;
			data->baseName = allocator.duplicate_string(asset->baseName ? asset->baseName : "");
			std::memcpy(&data->unknown18, asset->unknown10 + 8, sizeof(data->unknown18));
			data->unknown1C = 0x243;
			data->lastSunPrimaryLightIndex = asset->lastSunPrimaryLightIndex;
			convert_primary_light_counts(asset->cells, data->primaryLightCounts);
			std::memcpy(&data->bounds, &asset->bounds, sizeof(data->bounds));
			std::memcpy(&data->unknown50, &asset->unknown3C, sizeof(data->unknown50));

			convert_dpvs_planes(asset->dpvsPlanes, data->dpvsPlanes, allocator);
			convert_surfaces(asset, data->surfaces, allocator);
			convert_static_models(asset, data->smodels, allocator);
			convert_decal_volumes(asset->unknown15E0, data->decalVolumes, allocator);
			convert_umbra_type3_entries(asset->unknown4620, *data, allocator);

			data->lightmapType = static_cast<target::GfxLightmapType>(asset->unknown438.lightmapType);
			data->lightmapCount = static_cast<int>(asset->unknown438.lightmapCount);
			data->lightmapEvBias = asset->unknown438.lightmapScale > 0.0f
				? static_cast<int>(std::lround(std::log2(asset->unknown438.lightmapScale)))
				: 0;
			data->lightmapTransientIndex = copy_array(asset->unknown438.lightmapTransientIndex, asset->unknown438.lightmapCount, allocator);

			convert_sky_illumination(asset->unknown640, data->images, allocator);

			data->outdoorLookupMatrixCount = static_cast<int>(asset->outdoorLookupMatrixCount);
			data->outdoorLookupMatrices = copy_bytes<unsigned char>(asset->outdoorLookupMatrices, asset->outdoorLookupMatrixCount * 0x40, allocator);
			data->outdoorLookupMatrixCount2 = static_cast<int>(asset->outdoorLookupMatrixCount);
			data->outdoorLookupMatrices2 = copy_bytes<unsigned char>(asset->outdoorLookupMatrices, asset->outdoorLookupMatrixCount * 0x40, allocator);

			convert_light_grid_zones(asset, *data, allocator);

			data->heightfieldCount = static_cast<int>(asset->heightfieldCount);
			data->heightfields = convert_heightfields(asset->heightfields, asset->heightfieldCount, allocator);
			data->unknown5BACCount = static_cast<int>(asset->unknown8B8);
			data->unknown5BB8 = convert_heightfields(asset->unknown8C0, asset->unknown8B8, allocator);

			convert_reflection_probes(asset->reflectionProbes, data->reflectionProbes, allocator);
			convert_dpvs_counts(asset->dpvs, *data);
			convert_umbra(asset->umbra, data->umbra, allocator);
			convert_static_shadow_casters(asset->unknown13A0, data->unknown6480, allocator);

			const auto world_name = xhash_name(asset->name);
			convert_shaders(asset->unknown1400, data->shaders, world_name, allocator);
			convert_model_resources(asset->unknown1468, data->unknown6560, world_name, allocator);
			convert_model_resources(asset->unknown14C8, data->unknown65C0, world_name, allocator);

			if (asset->unknown1528.unknown8)
			{
				data->unknown6628 = name_reference<target::Material>(asset->unknown1528.unknown8->name.value, allocator);
			}
			if (asset->unknown1528.unknown10)
			{
				data->unknown6630 = name_reference<target::GfxImage>(asset->unknown1528.unknown10->name.value, allocator);
			}
			if (asset->unknown1528.unknown18)
			{
				if (!data->unknown6630)
				{
					data->unknown6630 = name_reference<target::GfxImage>(dump_default_water_image(), allocator);
				}
				data->unknown6620[0] = 1;
				data->unknown6620[1] = 1;
				data->unknown6620[2] = 1;
				data->waterSystem = name_reference<target::WaterSystem>(asset->unknown1528.unknown18->name.value, allocator);
			}

			data->weather.volumeCount = 1;
			data->weather.volumes = allocator.allocate_array<target::GfxWorldWeatherVolume>(1);
			data->volumeLighting = allocator.allocate_array<target::GfxWorldWeatherVolumeLighting*>(1);
			data->volumeLighting[0] = clone_volume_lighting(asset, allocator);

			data->transientZoneCount = asset->transientZoneCount;
			for (auto i = 0u; i < asset->transientZoneCount && i < std::size(asset->transientZones); i++)
			{
				if (asset->transientZones[i])
				{
					data->transientZones[i] = name_reference<target::GfxWorldTransientZone>(asset->transientZones[i]->name.value, allocator);
				}
			}

			return result;
		}

		unsigned int convert_decal_rotation(const unsigned int packed)
		{
			const auto third = (packed >> 20) & 0x1FF;
			return (packed & 0xC00FFFFF) | (std::min((third * 511 + 127) / 255, 0x3FFu) << 20);
		}

		target::GfxTransientDecalVolumes* convert_transient_decal_volumes(const GfxTransientDecalVolumes* source, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::GfxTransientDecalVolumes>();
			result->decalVolumeCount = source->decalVolumeCount;
			result->firstCollection = source->firstCollection;
			result->collectionCount = source->collectionCount;
			std::memcpy(result->unknown8, source->unknown8, sizeof(result->unknown8));
			result->unknown28Count = source->unknown28Count;
			result->unknown30Count = source->unknown30Count;
			result->unknown28 = copy_array(source->unknown28, source->unknown28Count, allocator);
			result->unknown30 = copy_array(source->unknown30, source->unknown30Count, allocator);
			std::memcpy(result->unknown48, source->unknown48, sizeof(result->unknown48));

			if (source->decalVolumes && source->decalVolumeCount)
			{
				const auto volumes = reinterpret_cast<const GfxDecalVolume*>(source->decalVolumes);
				const auto converted = allocator.allocate_array<target::GfxDecalVolume>(source->decalVolumeCount);
				for (auto i = 0u; i < source->decalVolumeCount; i++)
				{
					std::memcpy(converted[i].origin, volumes[i].origin, sizeof(converted[i].origin));
					converted[i].packedRotation = convert_decal_rotation(volumes[i].packedRotation);
					converted[i].packedHalfSize = volumes[i].packedHalfSize;
					converted[i].unknown14 = volumes[i].unknown14;
					converted[i].unknown18[0] = 0x3C00; // half 1.0
					converted[i].unknown18[3] = 0x3C00;
					std::memcpy(converted[i].uvTransform, volumes[i].uvTransform, sizeof(converted[i].uvTransform));
					std::memcpy(converted[i].unknown30, volumes[i].unknown24, sizeof(converted[i].unknown30));
				}
				result->decalVolumes = reinterpret_cast<char*>(converted);
			}

			result->unknown40 = copy_array(source->unknown40, source->decalVolumeCount, allocator);
			result->collectionBounds = copy_bytes<target::Bounds>(source->collectionBounds, source->collectionCount * sizeof(Bounds), allocator);
			result->unknown58 = copy_bytes<char>(source->unknown58, source->decalVolumeCount * 0x10, allocator);
			return result;
		}

		target::GfxTransientUnknownC8* convert_transient_unknown_c8(const GfxTransientUnknown98* source, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::GfxTransientUnknownC8>();
			result->count = source->count;
			if (!source->entries || !source->count)
			{
				return result;
			}

			result->entries = allocator.allocate_array<char>(source->count * 0xA0);
			for (auto i = 0u; i < source->count; i++)
			{
				std::memcpy(result->entries + i * 0xA0, source->entries + i * 0x98, 0x98);
			}

			return result;
		}

		target::GfxLightmapAtlasDataTemp* convert_lightmaps(const GfxLightmapAtlasDataTemp* source, const std::string& zone_name, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::GfxLightmapAtlasDataTemp>();
			result->transientZone = source->transientZone;
			result->numLightmaps = source->numLightmaps;
			result->firstLightmapIndex = source->firstLightmapIndex;
			result->lightmapType = static_cast<target::GfxLightmapType>(source->lightmapType);
			for (auto i = 0u; i < std::size(source->lightmaps); i++)
			{
				for (auto j = 0u; j < std::size(source->lightmaps[i].textures); j++)
				{
					const auto& texture = source->lightmaps[i].textures[j];
					auto& converted = result->lightmaps[i].textures[j];
					std::memcpy(&converted.desc, &texture.desc, sizeof(converted.desc));
					std::memcpy(&converted.textureId, &texture.textureId, sizeof(converted.textureId));

					const auto format = gfximage::convert_format(static_cast<unsigned char>(texture.desc.format));
					if (!format)
					{
						ZONETOOL_WARNING("gfxworldtransientzone \"%s\": lightmap %u texture %u pixel format %u has no T10 format", zone_name.data(), i, j, static_cast<unsigned int>(texture.desc.format));
						continue;
					}

					converted.desc.format = *format;
					converted.pixels = copy_array(texture.pixels, texture.desc.totalSize, allocator);
				}
			}

			return result;
		}

		target::GfxLightGridChunk* convert_light_grid_chunk(const GfxLightGridChunk* source, const std::string& zone_name, utils::memory::allocator& allocator)
		{
			if (!source || !source->buffer.blocks || !source->buffer.data || !source->probeData)
			{
				return nullptr;
			}

			const auto source_page_count = source->buffer.blockInfo >> 7;
			if (source_page_count < 9)
			{
				ZONETOOL_WARNING("gfxworldtransientzone \"%s\": neural light grid chunk has %u pages (expected 9)", zone_name.data(), source_page_count);
				return nullptr;
			}

			const auto* src_pages = reinterpret_cast<const target::GfxDataBlobPage*>(source->buffer.blocks);
			if (src_pages[0].stride != 16 || src_pages[0].count != source->topCount
				|| src_pages[7].stride != 4 || src_pages[7].count != source->probeCount)
			{
				ZONETOOL_WARNING("gfxworldtransientzone \"%s\": unexpected neural light grid page layout", zone_name.data());
				return nullptr;
			}

			const auto result = allocator.allocate<target::GfxLightGridChunk>();
			std::memcpy(result->min, source->min, sizeof(result->min));
			std::memcpy(result->max, source->max, sizeof(result->max));
			std::memcpy(result->dim, source->dim, sizeof(result->dim));
			result->cellSize = source->dim[0]
				? (source->max[0] - source->min[0]) / static_cast<float>(source->dim[0])
				: 2048.0f;
			result->topCount = source->topCount;
			result->internalCount = source->internalCount;
			result->leafCount = source->leafCount;
			result->probeCount = source->probeCount;
			result->brickCount = source->brickCount;

			constexpr std::array<unsigned int, 8> page_types = {
				0x1000800u, 0x1000800u, 0x1000800u, 0x1000800u,
				0x1000800u, 0x802u, 0x1400u, 0x1201u,
			};
			const std::array<unsigned int, 8> strides = {
				16u, 4u,
				src_pages[2].stride, src_pages[3].stride, src_pages[4].stride,
				src_pages[5].stride, src_pages[6].stride, src_pages[8].stride,
			};
			const std::array<unsigned int, 8> counts = {
				source->topCount, source->topCount,
				src_pages[2].count, src_pages[3].count, src_pages[4].count,
				src_pages[5].count, src_pages[6].count, src_pages[8].count,
			};

			const auto pages = allocator.allocate_array<target::GfxDataBlobPage>(8);
			auto offset = 0u;
			for (auto i = 0u; i < 8; i++)
			{
				offset = (offset + 15u) & ~15u;
				pages[i].type = page_types[i];
				pages[i].offset = offset;
				pages[i].stride = strides[i];
				pages[i].count = counts[i];
				offset += strides[i] * counts[i];
			}

			const auto total_size = (offset + 31u) & ~31u;
			const auto blob_data = allocator.allocate_array<unsigned char>(total_size);

			auto* dst_top = reinterpret_cast<std::uint32_t*>(blob_data + pages[0].offset);
			auto* dst_col2 = reinterpret_cast<std::uint32_t*>(blob_data + pages[1].offset);
			const auto* src_top = reinterpret_cast<const std::uint32_t*>(source->buffer.data + src_pages[0].offset);
			for (auto k = 0u; k < source->topCount; k++)
			{
				dst_top[k * 4 + 0] = 0;
				dst_top[k * 4 + 1] = 0;
				dst_top[k * 4 + 2] = k;
				dst_top[k * 4 + 3] = 0;
				dst_col2[k] = src_top[k * 4 + 2];
			}

			const std::array<unsigned int, 6> copy_src = {2u, 3u, 4u, 5u, 6u, 8u};
			for (auto idx = 0u; idx < copy_src.size(); idx++)
			{
				const auto dst_idx = idx + 2u;
				const auto src_idx = copy_src[idx];
				const auto byte_count = static_cast<std::size_t>(strides[dst_idx]) * counts[dst_idx];
				if (byte_count)
				{
					std::memcpy(blob_data + pages[dst_idx].offset, source->buffer.data + src_pages[src_idx].offset, byte_count);
				}
			}

			result->blob.size = total_size;
			result->blob.flags = target::DATA_BLOB_RESIDENT;
			result->blob.bufferPages = pages;
			result->blob.data = blob_data;
			result->blob.layout = static_cast<target::DataBlobLayout>((8u << 9) | 9u);

			result->blobCount = 1;
			result->blobs = allocator.allocate_array<target::DataBlob>(1);

			const auto sub_page = allocator.allocate<target::GfxDataBlobPage>();
			sub_page->type = 0x802u;
			sub_page->offset = 0;
			sub_page->stride = 32u;
			sub_page->count = source->probeCount;

			const auto sub_size = (source->probeCount * 32u + 31u) & ~31u;
			const auto sub_data = allocator.allocate_array<unsigned char>(sub_size);
			const auto* src_bricks = reinterpret_cast<const std::uint32_t*>(source->buffer.data + src_pages[7].offset);
			for (auto k = 0u; k < source->probeCount; k++)
			{
				std::memcpy(sub_data + k * 32, source->probeData + k * 32, 28);
				std::memcpy(sub_data + k * 32 + 28, &src_bricks[k], sizeof(std::uint32_t));
			}

			result->blobs[0].size = sub_size;
			result->blobs[0].flags = target::DATA_BLOB_RESIDENT;
			result->blobs[0].bufferPages = sub_page;
			result->blobs[0].data = sub_data;
			result->blobs[0].layout = static_cast<target::DataBlobLayout>((1u << 9) | 9u);

			return result;
		}

		void convert_light_grid(const GfxTransientLightGrid& source, target::GfxTransientLightGrid& result, const std::string& zone_name, utils::memory::allocator& allocator)
		{
			if (source.chunks && source.chunks->chunkCount && source.chunks->chunks)
			{
				const auto list = allocator.allocate<target::GfxLightGridChunkList>();
				std::memcpy(list->unknown0, source.chunks->unknown0, sizeof(list->unknown0));
				list->chunks = allocator.allocate_array<target::GfxLightGridChunk*>(source.chunks->chunkCount);
				for (auto i = 0u; i < source.chunks->chunkCount; i++)
				{
					if (auto* chunk = convert_light_grid_chunk(source.chunks->chunks[i], zone_name, allocator))
					{
						list->chunks[list->chunkCount++] = chunk;
					}
				}

				if (list->chunkCount != source.chunks->chunkCount)
				{
					ZONETOOL_WARNING("gfxworldtransientzone \"%s\": %u of %u light grid chunks have no data", zone_name.data(),
						source.chunks->chunkCount - list->chunkCount, source.chunks->chunkCount);
				}

				result.chunks = list->chunkCount ? list : nullptr;
			}

			if (source.unknown18 && source.unknown18Count)
			{
				result.unknown10Count = source.unknown18Count;
				result.unknown10 = copy_bytes<char>(source.unknown18, source.unknown18Count * sizeof(GfxStaticModelLightGridVolume), allocator);
			}

			if (source.atlas)
			{
				const auto atlas = allocator.allocate<target::GfxLightGridAtlas>();
				atlas->widthAndHeight = source.atlas->widthAndHeight;
				atlas->depth = source.atlas->depth;
				atlas->entryCount = source.atlas->entryCount;
				atlas->worldTransient = source.atlas->worldTransient;
				atlas->unknownE = source.atlas->unknownE;

				for (auto i = 0u; i < std::size(source.atlas->images); i++)
				{
					const auto& src_img = source.atlas->images[i];
					auto& dst_img = atlas->images[i];
					std::memcpy(&dst_img.desc, &src_img.desc, sizeof(dst_img.desc));
					std::memcpy(&dst_img.textureId, &src_img.textureId, sizeof(dst_img.textureId));

					const auto format = gfximage::convert_format(static_cast<unsigned char>(src_img.desc.format));
					if (!format)
					{
						ZONETOOL_WARNING("gfxworldtransientzone \"%s\": light grid atlas image %u pixel format %u has no T10 format",
							zone_name.data(), i, static_cast<unsigned int>(src_img.desc.format));
						continue;
					}

					dst_img.desc.format = *format;
					dst_img.pixels = copy_array(src_img.pixels, src_img.desc.totalSize, allocator);
				}

				if (source.atlas->entryCount && source.atlas->unknown60 && source.unknown18 && source.unknown18Count >= source.atlas->entryCount)
				{
					const auto* entries = reinterpret_cast<const GfxLightGridAtlasEntry*>(source.atlas->unknown60);
					const auto* volumes = reinterpret_cast<const GfxStaticModelLightGridVolume*>(source.unknown18);
					atlas->unknown68 = allocator.allocate_array<std::uint64_t>(source.atlas->entryCount);
					const auto transforms = allocator.allocate_array<target::GfxLightGridAtlasTransform>(source.atlas->entryCount);

					const auto wh = static_cast<float>(atlas->widthAndHeight);
					const auto depth = static_cast<float>(atlas->depth);
					for (auto i = 0u; i < source.atlas->entryCount; i++)
					{
						const auto x = static_cast<unsigned int>(std::max(0l, std::lround(entries[i].uvBias[0] * wh - 0.5f)));
						const auto y = static_cast<unsigned int>(std::max(0l, std::lround(entries[i].uvBias[1] * wh - 0.5f)));
						const auto z = static_cast<unsigned int>(std::max(0l, std::lround(entries[i].uvBias[2] * depth - 0.5f)));
						const auto sx = volumes[i].m_volumeSize[0] ? volumes[i].m_volumeSize[0] - 1u : 0u;
						const auto sy = volumes[i].m_volumeSize[1] ? volumes[i].m_volumeSize[1] - 1u : 0u;
						const auto sz = volumes[i].m_volumeSize[2] ? volumes[i].m_volumeSize[2] - 1u : 0u;
						const auto lo = (x & 0x3Fu) | ((y & 0x3Fu) << 6) | ((z & 0x3Fu) << 12);
						const auto hi = (sx & 0x3Fu) | ((sy & 0x3Fu) << 6) | ((sz & 0x3Fu) << 12);
						atlas->unknown68[i] = static_cast<std::uint64_t>(lo) | (static_cast<std::uint64_t>(hi) << 32);

						transforms[i].translation[0] = volumes[i].volumeTransform[0][3];
						transforms[i].translation[1] = volumes[i].volumeTransform[1][3];
						transforms[i].translation[2] = volumes[i].volumeTransform[2][3];
						for (auto r = 0u; r < 3; r++)
						{
							for (auto c = 0u; c < 3; c++)
							{
								transforms[i].rotation[r * 3 + c] = float_to_fp16(volumes[i].volumeTransform[r][c]);
							}
						}

						std::memcpy(&transforms[i].flags, volumes[i].flags, sizeof(transforms[i].flags));
					}

					atlas->unknown70 = reinterpret_cast<char*>(transforms);
				}

				result.atlas = atlas;
			}
		}

		target::GfxTransientUnknownD0* convert_transient_unknown_d0(const GfxTransientUnknownA0* source, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::GfxTransientUnknownD0>();
			result->unknown0 = 0xFFFF0000u;
			result->entryCount = 1;
			result->entries = allocator.allocate_array<target::GfxTransientUnknownD0Entry>(1);

			auto& dst = result->entries[0];
			std::memcpy(dst.unknown0, source->unknown0, sizeof(dst.unknown0));
			std::memcpy(dst.unknown20Size, source->unknown20Size, sizeof(dst.unknown20Size));
			std::memcpy(dst.unknown28Size, source->unknown28Size, sizeof(dst.unknown28Size));
			std::memcpy(dst.unknown1C, source->unknown1C, sizeof(dst.unknown1C));
			const auto count20 = static_cast<std::size_t>(source->unknown20Size[0]) * source->unknown20Size[1] * source->unknown20Size[2];
			const auto count28 = 3ull * source->unknown28Size[0] * source->unknown28Size[1] * source->unknown28Size[2];
			dst.unknown20 = copy_array(source->unknown20, count20, allocator);
			dst.unknown28 = copy_array(source->unknown28, count28, allocator);
			dst.image = source->image ? name_reference<target::GfxImage>(source->image->name.value, allocator) : nullptr;
			std::memcpy(dst.unknown38, source->unknown38, sizeof(dst.unknown38));
			return result;
		}

		target::GfxWorldTransientZone* convert(const GfxWorldTransientZone* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::GfxWorldTransientZone>();
			result->name.value = asset->name.value;
			result->unknown8 = allocator.allocate_array<char>(0x10);

			const auto world = find_world();
			const auto zone_index = world ? find_zone_index(world, asset) : std::nullopt;
			const auto packed = zone_index ? pack_draw_verts(world, *zone_index, asset) : std::nullopt;
			if (!packed)
			{
				ZONETOOL_ERROR("gfxworldtransientzone \"%s\": cannot repack the draw vertices", xhash_name(asset->name).data());
				return nullptr;
			}

			std::memcpy(&result->worldKey, world->unknown10 + 8, sizeof(result->worldKey));

			const auto& source = asset->drawVerts;
			auto& verts = result->drawVerts;
			verts.posDataSize = source.posDataSize;
			verts.posData = copy_array(source.posData, (source.posDataSize + 3) & ~3u, allocator);
			verts.indexCount = source.indexCount;
			verts.indices = copy_array(source.indices, (source.indexCount + 1) & ~1u, allocator);
			verts.unknown28Count = static_cast<unsigned int>(packed->clusters.size());
			verts.unknown28 = copy_bytes<char>(packed->clusters.data(), packed->clusters.size() * sizeof(target::XSurfaceTriCluster), allocator);
			verts.unknown30Size = static_cast<unsigned int>(packed->stream.size());
			verts.unknown30 = copy_bytes<char>(packed->stream.data(), packed->stream.size(), allocator);

			const auto zone_name = xhash_name(asset->name);
			result->tempLightmapData = convert_lightmaps(asset->tempLightmapData, zone_name, allocator);
			convert_light_grid(asset->lightGrid, result->lightGrid, zone_name, allocator);
			result->decalVolumes = convert_transient_decal_volumes(asset->decalVolumes, allocator);
			result->unknownC8 = convert_transient_unknown_c8(asset->unknown98, allocator);
			result->unknownD0 = convert_transient_unknown_d0(asset->unknownA0, allocator);

			if (asset->umbraTomes && asset->umbraTomeCount)
			{
				result->umbraTomeCount = asset->umbraTomeCount;
				result->umbraTomes = allocator.allocate_array<target::GfxUmbraTome*>(asset->umbraTomeCount);
				for (auto i = 0u; i < asset->umbraTomeCount; i++)
				{
					result->umbraTomes[i] = asset->umbraTomes[i] ? name_reference<target::GfxUmbraTome>(asset->umbraTomes[i]->name.value, allocator) : nullptr;
				}
			}

			const GfxImage* images[] = {asset->image, asset->unknownF0};
			for (auto i = 0u; i < std::size(images); i++)
			{
				result->images[i] = images[i] ? name_reference<target::GfxImage>(images[i]->name.value, allocator) : nullptr;
			}

			if (*zone_index == 0)
			{
				result->reflectionProbes = convert_transient_reflection_probes(world->reflectionProbes, allocator);
			}

			return result;
		}
	}

	void dump(GfxWorld* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::gfx_world::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_GFXWORLD), target::get_asset_name(target::ASSET_TYPE_GFXWORLD, converted));
		dump_vision_set(asset);
	}

	void dump(GfxWorldTransientZone* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		if (!converted)
		{
			return;
		}

		target::gfx_world_transient_zone::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE),
			target::get_asset_name(target::ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE, converted));
	}
}
