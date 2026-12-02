#include <std_include.hpp>

#include "../include.hpp"
#include "rawfile.hpp"

#include <zlib.h>

namespace zonetool::iw8::converter::iw9::rawfile
{
	namespace
	{
		const std::unordered_map<std::string_view, std::string_view> vision_field_names // iw8 sub_C52C00
		{
			{"NONMKTKNNM", "clut0Image"},
			{"NQNPKMQRLT", "r_ssaoStrength"},
			{"MSLPPMPKSM", "r_mdaoCullDistance"},
			{"TQORTRNQ", "r_mdaoFadeoutDistance"},
			{"LOTQRPQLTP", "r_mdaoBoneSizeThreshold"},
			{"LLQOLROKNQ", "r_skyBlendAmount"},
			{"NSMOTTMQOT", "r_skyBlendFeather"},
			{"MSTOLQOTKN", "fogDensity"},
			{"RPNOKKL", "fogStartDist"},
			{"NTPTLNNQQL", "fogColorIntensity"},
			{"NMLMMNQLSQ", "fogColor"},
			{"TRPROKTLS", "fogMaxOpacity"},
			{"MPNPSMMTTT", "fogSunDensity"},
			{"MLORTTKOLN", "fogSunColorIntensity"},
			{"MRTOMMTTQM", "fogSunColor"},
			{"NKLTMMOOLP", "fogSunBeginFadeAngle"},
			{"NONQQTPNLT", "fogSunEndFadeAngle"},
			{"RLNQONPKS", "fogSunDir"},
			{"NORQKLTPTR", "fogSkyIntensity"},
			{"LOROLOTNMP", "fogSkyMinAngle"},
			{"SPQNRNKQR", "fogSkyMaxAngle"},
			{"LNQNRRPNPP", "tonemapGrainStrength"},
			{"LTTOTTRLTS", "tonemapMode"},
			{"NLMSSPLMPK", "tonemapAuto"},
			{"MRKQQMPTKN", "tonemapAutoExposureAdjustCurve"},
			{"LPKQPKSRKQ", "tonemapExposure"},
			{"NOOTTPORTQ", "tonemapAutoExposureAdjust"},
			{"LTNRTLQOKQ", "tonemapMaxExposure"},
			{"NNRKNLLSQN", "tonemapExposureAdjust"},
			{"MMQMQKSTS", "tonemapAdaptSpeed"},
			{"LSLPLPRQNO", "tonemapDarkEv"},
			{"NLPRMSTSMM", "tonemapMidEv"},
			{"MOPORNQOTQ", "tonemapLightEv"},
			{"MTPSRMRRLP", "tonemapDarkExposureAdjust"},
			{"LRPSSPPPPT", "tonemapMidExposureAdjust"},
			{"NMKNKNMKNN", "tonemapLightExposureAdjust"},
			{"MOSRNQNQTN", "tonemapMinExposureAdjust"},
			{"NSROSTQOSN", "tonemapMaxExposureAdjust"},
			{"LRROOOSOMM", "toneWhitePoint"},
			{"MLNTKKPNMM", "sunshadowSoftness"},
			{"LPSPPMRPMO", "sunshadowSampleSizeNear"},
			{"NKSQTPNOOK", "r_volumeLightScatter"},
			{"LTQQSMPMKN", "r_volumeLightScatterLinearAtten"},
			{"LSNRTORRKM", "r_volumeLightScatterQuadraticAtten"},
			{"NLLMLNPMPM", "r_volumeLightScatterAngularAtten"},
			{"MNQPPKSLMR", "r_volumeLightScatterDepthAttenNear"},
			{"MRQKRNTMRK", "r_volumeLightScatterDepthAttenFar"},
			{"LQLPRTOQKP", "r_volumeLightScatterBackgroundDistance"},
			{"SLLNNNQSP", "r_volumeLightScatterColor"},
			{"OMOQSPLSST", "r_primaryLightTweakDiffuseStrength"},
			{"NPNRRNMSK", "r_primaryLightTweakSpecularStrength"},
			{"NMTKPQQRSQ", "r_charLightAmbient"},
			{"NSTKTTQON", "r_viewModelPrimaryLightTweakDiffuseStrength"},
			{"MQMRNPPKOM", "r_viewModelPrimaryLightTweakSpecularStrength"},
			{"PLOORQOOS", "r_viewModelLightAmbient"},
			{"OLSOPNSPLS", "r_lightTweakUVIntensityScale"},
			{"LLPRLLRRRM", "r_rimLightScale"},
			{"MSNNNKMSSR", "r_rimLightStartDistance"},
			{"MMMPPKPOMN", "r_rimLightDistance"},
			{"NKMONTORPL", "r_rimLightFill"},
			{"NTLPOKSSTL", "r_EVCompBounds"},
			{"NMPKSTQSPM", "r_EVCompGrayReference"},
			{"MKKLQTSKSO", "fogAtmosphericScattering"},
			{"SNNNRLTML", "fogHalfPlaneDistance"},
			{"NRTMTRQTRQ", "fogMaxDistance"},
			{"NLQKSSPMKP", "fogSkyDistance"},
			{"MKQSQRPPQR", "fogExtinctionDesaturation"},
			{"LNOQTMMLSP", "fogInscatteringEv"},
			{"LNMRMNLNTT", "fogRayleighAlbedo"},
			{"LRKPNSNORL", "fogMieAlbedo"},
			{"MPRLMQNQO", "fogMieAnisotropy"},
			{"NPMPRRLNPO", "fogMieBlendStrength"},
			{"NOSTLRKPQ", "fogHeightFogBaseHeight"},
			{"POKSTQPPQ", "fogHeightFogHalfPlaneDistance"},
			{"LOLKSRNSMR", "fogHeightFogMaximumOffset"},
			{"NKOQRKQRMT", "fogHeightFogAdditionalFog"},
			{"MLOSSOSRMM", "fogSpline"},
			{"MNMNSSLLOR", "whiteBalanceMethod"},
			{"NLSRLSTPTN", "whiteBalanceIlluminant"},
			{"TRQLLNNLS", "whiteBalanceColorTempK"},
			{"OPSMSQNKQ", "whiteBalanceGreenMagentaShift"},
			{"OMQSRPQPL", "chromaRadius"},
			{"LSOTNTMSNS", "chromaStrength"},
			{"MNPOSMSQOS", "chromaAberration"},
			{"LMRNTSRNNO", "r_dustHeading"},
			{"MQTRMKSNLQ", "r_dustPitch"},
			{"LPPSLNLOLT", "r_dustTiling"},
			{"PRSNONOT", "r_dustIntensity"},
			{"MMPQQTMNRT", "r_dustPowerCurv"},
			{"NMORTMLLLS", "r_dustSmoothMin"},
			{"QPQQTNMS", "r_dustSmoothMax"},
			{"MMQLTMKTPK", "veilStrength"},
			{"NSKNLMKQSR", "volumetricAirDensity"},
			{"NKKRQROOQK", "volumetricAlbedo"},
			{"LKNNNKTPTM", "volumetricSunBrightness"},
			{"MQSQOLLMRM", "volumetricSpotBrightness"},
			{"RRKMLNPKP", "volumetricOmniBrightness"},
			{"MQRSTPRORQ", "volumetricAmbientBrightness"},
			{"NPKPLTKRNS", "volumetricHeightFogBaseHeight"},
			{"MLPOMNQPPK", "volumetricHeightFogHalfPlaneDistance"},
			{"MTNSRNMTKN", "volumetricSunAnisotropy"},
			{"MKLRNTOLRK", "cloudShadowScale"},
			{"MKLOMPOMMT", "cloudShadowScrollRate"},
			{"MMTPPOTOLL", "cloudShadowOpacity"},
			{"PNSKMLSLN", "cloudShadowLowThreshold"},
			{"OLOQMTPPLT", "cloudShadowHighThreshold"},
			{"NMTSQMSQNR", "nightVisionExposureAdjustment"},
			{"NLTPOKQQMQ", "lightIntensityScopeScreen"},
			{"MQQPMTMONT", "sunSceneScreenSpaceShadowTraceDistance"},
			{"MLKSTTKSO", "sunSceneScreenSpaceShadowTraceDelta"},
			{"LTMMQRONON", "sunViewmodelScreenSpaceshadowTraceDistance"},
			{"RPLPNPQLM", "sunViewmodelScreenSpaceshadowTraceDelta"},
			{"NKMMLMPOKK", "vignetteIntensity"},
		};

		std::string vision_key(const std::string_view name)
		{
			auto hash = 0xCBF29CE484222325ull;
			for (const auto c : name)
			{
				hash ^= static_cast<std::uint8_t>(std::tolower(static_cast<unsigned char>(c)));
				hash *= 0x100000001B3ull;
			}

			return std::format("#x0{:x}", hash);
		}

		using chromaticity = std::array<double, 2>;
		using color_matrix = std::array<double, 9>;
		using color_vector = std::array<double, 3>;

		const color_matrix white_balance_cone_matrices[] // iw8 0x23E6950, iw9 0x83934F0
		{
			{3.2404542, -0.969266, 0.0556434, -1.5371385, 1.8760108, -0.2040259, -0.4985314, 0.041556, 1.0572252},
			{0.7328, -0.7036, 0.003, 0.4296, 1.6975, 0.0136, -0.1624, 0.0061, 0.9834},
			{1.2694, -0.8364, 0.0297, -0.0988, 1.8006, -0.0315, -0.1706, 0.0357, 1.0018},
			{0.8951, -0.7502, 0.0389, 0.2664, 1.7135, -0.0685, -0.1614, 0.0367, 1.0296},
			{0.40024, -0.2263, 0.0, 0.7076, 1.16532, 0.0, -0.08081, 0.0457, 0.91822},
			{1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0},
		};

		color_vector multiply(const color_vector& vector, const color_matrix& matrix)
		{
			color_vector result{};
			for (auto column = 0; column < 3; ++column)
			{
				for (auto row = 0; row < 3; ++row)
				{
					result[column] += vector[row] * matrix[row * 3 + column];
				}
			}

			return result;
		}

		color_matrix inverse(const color_matrix& m)
		{
			const color_matrix adjugate
			{
				m[4] * m[8] - m[5] * m[7], m[2] * m[7] - m[1] * m[8], m[1] * m[5] - m[2] * m[4],
				m[5] * m[6] - m[3] * m[8], m[0] * m[8] - m[2] * m[6], m[2] * m[3] - m[0] * m[5],
				m[3] * m[7] - m[4] * m[6], m[1] * m[6] - m[0] * m[7], m[0] * m[4] - m[1] * m[3],
			};

			const auto determinant = m[0] * adjugate[0] + m[1] * adjugate[3] + m[2] * adjugate[6];
			color_matrix result{};
			for (std::size_t i = 0; i < result.size(); i++)
			{
				result[i] = adjugate[i] / determinant;
			}

			return result;
		}

		chromaticity daylight_chromaticity(const double temperature)
		{
			const auto r = 1.0 / temperature;
			const auto x = temperature > 7000.0
				? 0.23704 + 247.48 * r + 1901800.0 * r * r - 2006400000.0 * r * r * r
				: 0.244063 + 99.11 * r + 2967800.0 * r * r - 4607000064.0 * r * r * r;
			return {x, -3.0 * x * x + 2.87 * x - 0.275};
		}

		chromaticity blackbody_chromaticity(const double temperature)
		{
			const auto r = 1.0 / temperature;
			const auto x = 0.243185 + 164.352 * r + 2888860.0 * std::pow(r, 2) - 6615549952.0 * std::pow(r, 3)
				+ 5842660229120.0 * std::pow(r, 4) - 1873809942511616.0 * std::pow(r, 5);
			const auto y = 2.87806 * x - 0.291251 - x * (0.70878 + 479.01544 * r + 8419785.0 * std::pow(r, 2)
				- 19281483776.0 * std::pow(r, 3) + 17028842782720.0 * std::pow(r, 4) - 5461350490832896.0 * std::pow(r, 5));
			return {x, y};
		}

		chromaticity white_balance_white(const int illuminant, const double temperature, const double tint)
		{
			const auto locus = illuminant == 1 ? daylight_chromaticity : blackbody_chromaticity;
			const auto to_uv = [](const chromaticity xy) -> chromaticity
			{
				const auto denominator = 1.5 - xy[0] + 6.0 * xy[1];
				return {2.0 * xy[0] / denominator, 3.0 * xy[1] / denominator};
			};

			const auto uv = to_uv(locus(temperature));
			const auto next_uv = to_uv(locus(temperature + 1.0));
			const auto du = next_uv[0] - uv[0];
			const auto dv = next_uv[1] - uv[1];
			const auto shift = tint / 3000.0 / std::hypot(du, dv);
			const auto u = uv[0] + shift * dv;
			const auto v = uv[1] - shift * du;
			const auto denominator = u - 4.0 * v + 2.0;
			return {1.5 * u / denominator, v / denominator};
		}

		chromaticity white_on_d65_base(const color_matrix& cone, const chromaticity white) // iw8 sub_EF8500 srgb d50, iw9 0x2F330A0 srgb d65
		{
			const auto d50 = multiply({0.96422, 1.0, 0.82521}, cone);
			const auto d65 = multiply({0.95047, 1.0, 1.08883}, cone);
			auto lms = multiply({white[0] / white[1], 1.0, (1.0 - white[0] - white[1]) / white[1]}, cone);
			for (auto i = 0; i < 3; ++i)
			{
				lms[i] *= d65[i] / d50[i];
			}

			const auto xyz = multiply(lms, inverse(cone));
			const auto sum = xyz[0] + xyz[1] + xyz[2];
			return {xyz[0] / sum, xyz[1] / sum};
		}

		std::pair<double, double> fit_white_balance(const int illuminant, const chromaticity target, double temperature, double tint)
		{
			for (auto i = 0; i < 20; ++i)
			{
				const auto white = white_balance_white(illuminant, temperature, tint);
				const auto warmer = white_balance_white(illuminant, temperature + 1.0, tint);
				const auto shifted = white_balance_white(illuminant, temperature, tint + 0.01);
				const auto dx_dt = warmer[0] - white[0];
				const auto dy_dt = warmer[1] - white[1];
				const auto dx_dg = (shifted[0] - white[0]) / 0.01;
				const auto dy_dg = (shifted[1] - white[1]) / 0.01;
				const auto error_x = white[0] - target[0];
				const auto error_y = white[1] - target[1];
				const auto determinant = dx_dt * dy_dg - dx_dg * dy_dt;
				temperature -= (dy_dg * error_x - dx_dg * error_y) / determinant;
				tint -= (dx_dt * error_y - dy_dt * error_x) / determinant;
			}

			return {temperature, tint};
		}

		std::string convert_white_balance(const char* name, std::unordered_map<std::string_view, std::string> values)
		{
			const auto value = [&](const std::string_view field, const double fallback)
			{
				const auto entry = values.find(field);
				return entry == values.end() ? fallback : std::strtod(entry->second.c_str() + (entry->second.starts_with('"') ? 1 : 0), nullptr);
			};

			const auto method = static_cast<int>(value("whiteBalanceMethod", 0.0));
			const auto illuminant = static_cast<int>(value("whiteBalanceIlluminant", 0.0));
			if (method >= 0 && method < 6 && (illuminant == 1 || illuminant == 2))
			{
				const auto temperature = value("whiteBalanceColorTempK", 5000.0);
				const auto tint = value("whiteBalanceGreenMagentaShift", 0.0);
				const auto target = white_on_d65_base(white_balance_cone_matrices[method], white_balance_white(illuminant, temperature, tint));
				const auto [converted_temperature, converted_tint] = fit_white_balance(illuminant, target, temperature, tint);
				values["whiteBalanceColorTempK"] = std::format("\"{:.1f}\"", converted_temperature);
				values["whiteBalanceGreenMagentaShift"] = std::format("\"{:.3f}\"", converted_tint);
			}
			else if (method != 6 && !(illuminant == 0 && (method == 0 || method == 1)))
			{
				ZONETOOL_WARNING("rawfile \"%s\": white balance method %d with illuminant %d is not converted to the iw9 d65 base", name, method, illuminant);
			}

			std::string converted;
			for (const auto& [field, text] : values)
			{
				converted += std::format("{} {}\n", vision_key(field), text);
			}

			return converted;
		}

		std::string read_text(const RawFile* asset)
		{
			if (!asset->compressedLen)
			{
				return std::string(asset->buffer, asset->len);
			}

			std::string text(asset->len, '\0');
			auto size = static_cast<uLongf>(text.size());
			if (uncompress(reinterpret_cast<Bytef*>(text.data()), &size, reinterpret_cast<const Bytef*>(asset->buffer), asset->compressedLen) != Z_OK)
			{
				return {};
			}

			text.resize(size);
			return text;
		}

		std::string convert_vision(const char* name, const std::string& text)
		{
			std::string converted;
			std::vector<std::string> dropped;
			std::unordered_map<std::string_view, std::string> white_balance;
			auto volumetric_count = 0;
			std::istringstream stream(text);
			std::string line;
			while (std::getline(stream, line))
			{
				if (line.ends_with('\r'))
				{
					line.pop_back();
				}

				const auto separator = line.find(' ');
				if (separator == std::string::npos)
				{
					continue;
				}

				const auto key = line.substr(0, separator);
				const auto field = vision_field_names.find(key);
				if (field != vision_field_names.end() && field->second.starts_with("volumetric"))
				{
					++volumetric_count;
				}
				else if (field != vision_field_names.end() && field->second.starts_with("whiteBalance"))
				{
					white_balance[field->second] = line.substr(separator + 1);
				}
				else if (field != vision_field_names.end())
				{
					converted += std::format("{}{}\n", vision_key(field->second), line.substr(separator));
				}
				else
				{
					dropped.emplace_back(key);
				}
			}

			converted += convert_white_balance(name, std::move(white_balance));

			if (!dropped.empty())
			{
				ZONETOOL_WARNING("rawfile \"%s\": %zu vision keys have no known name and are dropped", name, dropped.size());
			}

			if (volumetric_count)
			{
				ZONETOOL_WARNING("rawfile \"%s\": %d volumetric fog keys are not converted, the IW9 units are not proven", name, volumetric_count);
			}

			return converted;
		}

		bool is_passthrough(const std::string_view name, const RawFile* asset)
		{
			return !asset->len || name.ends_with(".gsc");
		}
	}

	zonetool::iw9::RawFile* convert(RawFile* asset, utils::memory::allocator& allocator)
	{
		const std::string_view name = asset->name;
		const auto converted = allocator.allocate<zonetool::iw9::RawFile>();
		converted->name = zonetool::iw9::xhash_named(name);

		if (is_passthrough(name, asset))
		{
			converted->compressedLen = asset->compressedLen;
			converted->len = asset->len;
			converted->buffer = asset->buffer;
			return converted;
		}

		if (name.starts_with("vision/") && name.ends_with(".vision"))
		{
			const auto text = convert_vision(asset->name, read_text(asset));
			converted->len = static_cast<int>(text.size());
			converted->buffer = allocator.duplicate_string(text);
			return converted;
		}

		return nullptr;
	}

	void dump(RawFile* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		if (!converted)
		{
			ZONETOOL_WARNING("rawfile \"%s\" is not converted, its format is not proven for IW9", asset->name);
			return;
		}

		zonetool::iw9::rawfile::dump(converted);
		add_csv_row("rawfile", asset->name);
	}
}
