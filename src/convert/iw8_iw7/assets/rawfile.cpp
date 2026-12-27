#include <std_include.hpp>

#include "../include.hpp"
#include "rawfile.hpp"
#include "gfximage.hpp"
#include "material.hpp"

#include <DirectXPackedVector.h>
#include <zlib.h>

namespace zonetool::iw8::converter::iw7::rawfile
{
	namespace
	{
		const std::vector<vision_field> vision_fields // sub_C52C00, defaults of visionDefFields
		{
			{"NQNPKMQRLT", "r_ssaoStrength", "1"},
			{"MSLPPMPKSM", "r_mdaoCullDistance", "1000"},
			{"TQORTRNQ", "r_mdaoFadeoutDistance", "900"},
			{"LOTQRPQLTP", "r_mdaoBoneSizeThreshold", "150"},
			{"LOTKNSTQSP", "r_glare_normalStart", "0.125"},
			{"MNRLLTRRK", "r_glare_normalEnd", "0.75"},
			{"OTTTLQMLK", "r_glare_normalPower", "1"},
			{"NONQMPOOSP", "r_glare_normalAmount", "0"},
			{"MTKLNRROLT", "r_glare_mirrorStart", "0.125"},
			{"MQMTPPNLMO", "r_glare_mirrorEnd", "0.75"},
			{"MNRTMKMOTM", "r_glare_mirrorPower", "1"},
			{"MSLLQRMLNT", "r_glare_mirrorAmount", "0"},
			{"LLPRLLRRRM", "r_rimLightScale", "0"},
			{"MSNNNKMSSR", "r_rimLightStartDistance", "100"},
			{"MMMPPKPOMN", "r_rimLightDistance", "300"},
			{"NKMONTORPL", "r_rimLightFill", "0"},
			{"NTLPOKSSTL", "r_EVCompBounds", "0"},
			{"NMPKSTQSPM", "r_EVCompGrayReference", "0.18"},
			{"LLQOLROKNQ", "r_skyBlendAmount", "0"},
			{"NSMOTTMQOT", "r_skyBlendFeather", "0.001"},
			{"MSTOLQOTKN", "fogDensity", "70000"},
			{"RPNOKKL", "fogStartDist", "0.1"},
			{"NTPTLNNQQL", "fogColorIntensity", "1"},
			{"NMLMMNQLSQ", "fogColor", "1 1 1"},
			{"TRPROKTLS", "fogMaxOpacity", "1"},
			{"MPNPSMMTTT", "fogSunDensity", "70000"},
			{"MLORTTKOLN", "fogSunColorIntensity", "1"},
			{"MRTOMMTTQM", "fogSunColor", "1 1 1"},
			{"NKLTMMOOLP", "fogSunBeginFadeAngle", "0"},
			{"NONQQTPNLT", "fogSunEndFadeAngle", "360"},
			{"RLNQONPKS", "fogSunDir", "1 0 0"},
			{"NORQKLTPTR", "fogSkyIntensity", "0"},
			{"LOROLOTNMP", "fogSkyMinAngle", "0"},
			{"SPQNRNKQR", "fogSkyMaxAngle", "90"},
			{"LNQNRRPNPP", "tonemapGrainStrength", "0"},
			{"LTTOTTRLTS", "tonemapMode", "3"},
			{"NLMSSPLMPK", "tonemapAuto", "0"},
			{"MRKQQMPTKN", "tonemapAutoExposureAdjustCurve", "0"},
			{"LPKQPKSRKQ", "tonemapExposure", "10"},
			{"NOOTTPORTQ", "tonemapAutoExposureAdjust", "0"},
			{"LTNRTLQOKQ", "tonemapMaxExposure", "-10"},
			{"NNRKNLLSQN", "tonemapExposureAdjust", "0"},
			{"MMQMQKSTS", "tonemapAdaptSpeed", "0.02"},
			{"LSLPLPRQNO", "tonemapDarkEv", "2.84"},
			{"NLPRMSTSMM", "tonemapMidEv", "7.823"},
			{"MOPORNQOTQ", "tonemapLightEv", "12.81"},
			{"MTPSRMRRLP", "tonemapDarkExposureAdjust", "-3.17"},
			{"LRPSSPPPPT", "tonemapMidExposureAdjust", "-0.651"},
			{"NMKNKNMKNN", "tonemapLightExposureAdjust", "1.47"},
			{"MOSRNQNQTN", "tonemapMinExposureAdjust", "-3.17"},
			{"NSROSTQOSN", "tonemapMaxExposureAdjust", "2.3"},
			{"LRROOOSOMM", "toneWhitePoint", "1 1 1"},
			{"MMQLTMKTPK", "veilStrength", "0.01"},
			{"NSKNLMKQSR", "volumetricAirDensity", "0"},
			{"MQMPKLKK", "volumetricAbsorption", "0"},
			{"NKKRQROOQK", "volumetricAlbedo", "1 1 1"},
			{"LKNNNKTPTM", "volumetricSunBrightness", "0"},
			{"MQSQOLLMRM", "volumetricSpotBrightness", "0"},
			{"RRKMLNPKP", "volumetricOmniBrightness", "1"},
			{"MQRSTPRORQ", "volumetricAmbientBrightness", "1"},
			{"MTNSRNMTKN", "volumetricSunAnisotropy", "0.15"},
			{"MLNTKKPNMM", "sunshadowSoftness", "0"},
			{"LPSPPMRPMO", "sunshadowSampleSizeNear", "0.75"}, // no sun shadow past the cascades
			{"NMTKPQQRSQ", "r_charLightAmbient", "0 0 0"},
			{"MKLRNTOLRK", "cloudShadowScale", "1"},
			{"MKLOMPOMMT", "cloudShadowScrollRate", "0"},
			{"QMSKSTQKR", "cloudShadowScrollHeading", "0"},
			{"MMTPPOTOLL", "cloudShadowOpacity", "0"},
			{"PNSKMLSLN", "cloudShadowLowThreshold", "0"},
			{"OLOQMTPPLT", "cloudShadowHighThreshold", "1"},
			{"NKSQTPNOOK", "r_volumeLightScatter", "0"},
			{"LTQQSMPMKN", "r_volumeLightScatterLinearAtten", "1"},
			{"LSNRTORRKM", "r_volumeLightScatterQuadraticAtten", "0"},
			{"NLLMLNPMPM", "r_volumeLightScatterAngularAtten", "0.25"},
			{"MNQPPKSLMR", "r_volumeLightScatterDepthAttenNear", "0"},
			{"MRQKRNTMRK", "r_volumeLightScatterDepthAttenFar", "0"},
			{"LQLPRTOQKP", "r_volumeLightScatterBackgroundDistance", "100000"},
			{"SLLNNNQSP", "r_volumeLightScatterColor", "0.2 0.2 0.2"},
			{"OMOQSPLSST", "r_primaryLightTweakDiffuseStrength", "1"},
			{"NPNRRNMSK", "r_primaryLightTweakSpecularStrength", "1"},
		};

		const std::vector<std::pair<std::string_view, std::string_view>> iw7_vision_defaults // vision text at 0x144324C20
		{
			{"colorizationSetCurveLowMin", "0"},
			{"colorizationSetCurveLowMax", "1"},
			{"colorizationSetCurveHighMin", "1"},
			{"colorizationSetCurveHighMax", "0"},
			{"colorizationSetCurveMidMidpoint", "0.5"},
			{"colorizationSetCurveMidRange", "0"},
			{"colorizationSetCurveMidFalloff", "0.5"},
			{"lmhLowScale", "1 1 1"},
			{"lmhLowBalance", "0 0 0"},
			{"lmhLowSaturation", "0"},
			{"lmhMidScale", "1 1 1"},
			{"lmhMidBalance", "0 0 0"},
			{"lmhMidSaturation", "0"},
			{"lmhHighScale", "1 1 1"},
			{"lmhHighBalance", "0 0 0"},
			{"lmhHighSaturation", "0"},
			{"lmhBalancePreserveLum", "1"},
			{"levelsInMin", "0"},
			{"levelsInGamma", "1"}, // 1.4 in the vision text
			{"levelsInMax", "255"},
			{"levelsOutMin", "0"},
			{"levelsOutMax", "255"},
			{"clut0Image", ""},
			{"r_primaryLightTweakDiffuseStrength", "1"},
			{"r_primaryLightTweakSpecularStrength", "1"},
			{"r_charLightAmbient", "0 0 0"},
			{"r_viewModelPrimaryLightTweakDiffuseStrength", "1"},
			{"r_viewModelPrimaryLightTweakSpecularStrength", "1"},
			{"r_viewModelLightAmbient", "0 0 0"},
			{"r_volumeLightScatter", "0"},
			{"r_volumeLightScatterLinearAtten", "1"},
			{"r_volumeLightScatterQuadraticAtten", "0"},
			{"r_volumeLightScatterAngularAtten", "0.25"},
			{"r_volumeLightScatterDepthAttenNear", "0"},
			{"r_volumeLightScatterDepthAttenFar", "0"},
			{"r_volumeLightScatterBackgroundDistance", "100000"},
			{"r_volumeLightScatterColor", "0.2 0.2 0.2"},
			{"r_ssaoStrength", "1"},
			{"r_mdaoCullDistance", "1000"},
			{"r_mdaoFadeoutDistance", "900"},
			{"r_mdaoBoneSizeThreshold", "150"},
			{"r_glare_normalStart", "0.125"},
			{"r_glare_normalEnd", "0.75"},
			{"r_glare_normalPower", "1"},
			{"r_glare_normalAmount", "0"},
			{"r_glare_mirrorStart", "0.125"},
			{"r_glare_mirrorEnd", "0.75"},
			{"r_glare_mirrorPower", "1"},
			{"r_glare_mirrorAmount", "0"},
			{"r_rimLightScale", "0"},
			{"r_rimLightStartDistance", "100"},
			{"r_rimLightDistance", "300"},
			{"r_rimLightFill", "0"},
			{"r_EVCompBounds", "0"},
			{"r_EVCompGrayReference", "0.18"},
			{"r_hdrSkyIntensity", "4"},
			{"r_hdrSkyColorTint", "1 1 1"},
			{"r_skyBlendAmount", "0"},
			{"r_skyBlendFeather", "0.001"},
			{"fogDensity", "10000"},
			{"fogStartDist", "500"},
			{"fogColorIntensity", "0.553"},
			{"fogColor", "0.254901975 0.196078435 0.196078435"},
			{"fogMaxOpacity", "0.1"},
			{"fogSunDensity", "70000"},
			{"fogSunColorIntensity", "2"},
			{"fogSunColor", "0.345098048 0.298039228 0.3019608"},
			{"fogSunBeginFadeAngle", "0"},
			{"fogSunEndFadeAngle", "150"},
			{"fogSunDir", "-0.339999944 0.03999997 0.05999999"},
			{"fogSkyIntensity", "0.75"},
			{"fogSkyMinAngle", "0"},
			{"fogSkyMaxAngle", "90"},
			{"tonemapMode", "2"},
			{"tonemapAuto", "1"},
			{"tonemapAutoExposureAdjustCurve", "0"},
			{"tonemapExposure", "12.75"},
			{"tonemapAutoExposureAdjust", "0"},
			{"tonemapMaxExposure", "-10"},
			{"tonemapExposureAdjust", "0"},
			{"tonemapAdaptSpeed", "0.02"},
			{"tonemapBlackPoint", "0"},
			{"tonemapWhitePoint", "512"},
			{"tonemapCrossover", "0.25"},
			{"tonemapShoulder", "0.95"},
			{"tonemapToe", "0.2"},
			{"tonemapDarkEv", "2.84"},
			{"tonemapMidEv", "7.823"},
			{"tonemapLightEv", "12.81"},
			{"tonemapDarkExposureAdjust", "-0.1"},
			{"tonemapMidExposureAdjust", "0"},
			{"tonemapLightExposureAdjust", "0.1"},
			{"tonemapMinExposureAdjust", "-3.17"},
			{"tonemapMaxExposureAdjust", "2.3"},
			{"tonemapGrainStrength", "0.07"},
			{"chromaRadius", "0"},
			{"chromaStrength", "0"},
			{"chromaAberration", "0"},
			{"r_dustHeading", "0"},
			{"r_dustPitch", "-90"},
			{"r_dustTiling", "0.1"},
			{"r_dustIntensity", "0"},
			{"r_dustPowerCurv", "1"},
			{"r_dustSmoothMin", "0.5"},
			{"r_dustSmoothMax", "1"},
			{"analogRewindAmount", "0"},
			{"analogInterferenceAmount", "0"},
			{"analogCrtEffectAmount", "0"},
			{"analogRollEffectAmount", "0"},
			{"analogChromaSeparationEffectAmount", "0"},
			{"toneWhitePoint", "1 1 1"},
			{"veilStrength", "0.01"},
			{"volumetricAirDensity", "0"},
			{"volumetricAbsorption", "0"},
			{"volumetricAlbedo", "1 1 1"},
			{"volumetricSunBrightness", "0"},
			{"volumetricSpotBrightness", "0"},
			{"volumetricOmniBrightness", "1"},
			{"volumetricAmbientBrightness", "1"},
			{"volumetricSunAnisotropy", "0.15"},
			{"sunshadowTransmissiveTint", "0 0 0"},
			{"sunshadowSoftness", "0"},
			{"sunshadowSampleSizeNear", "1.085"},
			{"cloudShadowScale", "1"},
			{"cloudShadowScrollRate", "0"},
			{"cloudShadowScrollHeading", "0"},
			{"cloudShadowOpacity", "0"},
			{"cloudShadowLowThreshold", "0"},
			{"cloudShadowHighThreshold", "1"},
		};

		std::string read_text(const RawFile* asset)
		{
			std::string text(asset->len, '\0');
			auto size = static_cast<uLongf>(text.size());
			if (uncompress(reinterpret_cast<Bytef*>(text.data()), &size, reinterpret_cast<const Bytef*>(asset->buffer), asset->compressedLen) != Z_OK)
			{
				return {};
			}

			text.resize(size);
			return text;
		}

		std::vector<std::pair<std::string, std::string>> read_vision_values(const std::string& text)
		{
			std::vector<std::pair<std::string, std::string>> values;
			std::istringstream stream(text);
			std::string line;
			while (std::getline(stream, line))
			{
				if (line.ends_with('\r'))
				{
					line.pop_back();
				}

				const auto separator = line.find(' ');
				if (separator != std::string::npos)
				{
					values.emplace_back(line.substr(0, separator), line.substr(separator + 1));
				}
			}

			return values;
		}

		std::optional<std::string> find_vision_value(const std::vector<std::pair<std::string, std::string>>& values, const std::string_view key)
		{
			const auto value = std::ranges::find(values, key, [](const auto& entry) { return std::string_view(entry.first); });
			return value != values.end() ? std::optional(value->second) : std::nullopt;
		}

		float read_vision_number(const std::vector<std::pair<std::string, std::string>>& values, const std::string_view key, const float fallback)
		{
			const auto value = find_vision_value(values, key);
			return value ? std::strtof(value->data() + value->starts_with('"'), nullptr) : fallback;
		}

		std::array<float, 3> read_vision_vector(const std::vector<std::pair<std::string, std::string>>& values, const std::string_view key)
		{
			std::array<float, 3> vector{1.0f, 1.0f, 1.0f};
			if (const auto value = find_vision_value(values, key))
			{
				std::istringstream stream(value->substr(value->starts_with('"')));
				stream >> vector[0] >> vector[1] >> vector[2];
			}

			return vector;
		}

		DirectX::XMVECTOR read_vision_color(const std::vector<std::pair<std::string, std::string>>& values, const std::string_view key)
		{
			const auto color = read_vision_vector(values, key);
			return DirectX::XMColorSRGBToRGB(DirectX::XMVectorSet(color[0], color[1], color[2], 1.0f));
		}

		const MapEnts* find_map_ents()
		{
			const MapEnts* ents{};
			db_enum_assets(ASSET_TYPE_MAP_ENTS, [&](void* header)
			{
				const auto entry = static_cast<const MapEnts*>(header);
				if (!ents && entry->spawnList.spawnsCount)
				{
					ents = entry;
				}
			});

			return ents;
		}

		float get_player_height(const std::string_view vision)
		{
			const auto ents = find_map_ents();
			if (!ents)
			{
				return 0.0f;
			}

			std::vector<float> heights;
			for (auto i = 0u; i < ents->spawnList.spawnsCount; i++)
			{
				heights.emplace_back(ents->spawnList.spawns[i].origin[2]);
			}

			const auto median = heights.begin() + heights.size() / 2;
			std::ranges::nth_element(heights, median);
			const auto eye_height = *median + 60.0f;

			const auto& triggers = ents->clientTrigger;
			for (auto i = 0u; i < triggers.trigger.count; i++)
			{
				const auto name = triggers.visionSetTriggers[i];
				const auto& model = triggers.trigger.models[i];
				if (!(triggers.triggerType[i] & CLIENT_TRIGGER_VISIONSET) || name < 0 || triggers.triggerString + name != vision || !model.hullCount)
				{
					continue;
				}

				auto bottom = FLT_MAX;
				auto top = -FLT_MAX;
				for (auto j = 0u; j < model.hullCount; j++)
				{
					const auto& bounds = triggers.trigger.hulls[model.firstHull + j].triggerSpaceBounds;
					bottom = std::min(bottom, triggers.origins[i][2] + bounds.midPoint[2] - bounds.halfSize[2]);
					top = std::max(top, triggers.origins[i][2] + bounds.midPoint[2] + bounds.halfSize[2]);
				}

				return std::clamp(eye_height, bottom, top);
			}

			return eye_height;
		}

		bool holds_most_spawns(const MapEnts* ents, const unsigned int trigger)
		{
			const auto& triggers = ents->clientTrigger;
			const auto& model = triggers.trigger.models[trigger];
			auto inside = 0u;
			for (auto i = 0u; i < ents->spawnList.spawnsCount; i++)
			{
				const auto* origin = ents->spawnList.spawns[i].origin;
				const auto offset = DirectX::XMVectorSet(origin[0] - triggers.origins[trigger][0], origin[1] - triggers.origins[trigger][1],
					origin[2] + 60.0f - triggers.origins[trigger][2], 0.0f);
				for (auto j = 0u; j < model.hullCount; j++)
				{
					const auto& bounds = triggers.trigger.hulls[model.firstHull + j].triggerSpaceBounds;
					const auto mid = DirectX::XMVectorSet(bounds.midPoint[0], bounds.midPoint[1], bounds.midPoint[2], 0.0f);
					const auto half = DirectX::XMVectorSet(bounds.halfSize[0], bounds.halfSize[1], bounds.halfSize[2], 0.0f);
					if (DirectX::XMVector3InBounds(DirectX::XMVectorSubtract(offset, mid), half))
					{
						inside++;
						break;
					}
				}
			}

			return inside * 2 > ents->spawnList.spawnsCount;
		}

		void add_fog_color(std::vector<std::pair<std::string, std::string>>& fog, const std::string& name, const DirectX::XMVECTOR light)
		{
			using namespace DirectX;
			const auto intensity = std::max({XMVectorGetX(light), XMVectorGetY(light), XMVectorGetZ(light), FLT_MIN});
			const auto color = XMColorRGBToSRGB(light / intensity);
			fog.emplace_back(name, std::format("\"{} {} {}\"", XMVectorGetX(color), XMVectorGetY(color), XMVectorGetZ(color)));
			fog.emplace_back(name + "Intensity", std::format("\"{}\"", intensity));
		}

		std::vector<std::pair<std::string, std::string>> convert_atmospheric_fog(const std::vector<std::pair<std::string, std::string>>& values,
			const std::string_view vision)
		{
			using namespace DirectX;
			if (read_vision_number(values, "MKKLQTSKSO", 0.0f) != 1.0f) // fogAtmosphericScattering
			{
				return {};
			}

			if (find_vision_value(values, "MLOSSOSRMM").value_or("\"\"") != "\"\"") // fogSpline
			{
				ZONETOOL_WARNING("Vision \"%s\" loses its fog spline", std::string(vision).data());
			}

			const auto ln2 = std::numbers::ln2_v<float>;
			const auto half_plane_extinction = ln2 / read_vision_number(values, "SNNNRLTML", 5000.0f); // fogHalfPlaneDistance
			const auto inscattering = 0.001f * std::exp2(read_vision_number(values, "LNOQTMMLSP", 15.0f) - 2.84f); // fogInscatteringEv
			const auto desaturation = read_vision_number(values, "MKQSQRPPQR", 0.0f); // fogExtinctionDesaturation
			const auto anisotropy = read_vision_number(values, "MPRLMQNQO", 0.5f); // fogMieAnisotropy
			const auto mie_strength = read_vision_number(values, "NPMPRRLNPO", 0.5f); // fogMieBlendStrength
			const auto rayleigh = read_vision_color(values, "LNMRMNLNTT") * ((1.0f - mie_strength) * half_plane_extinction); // fogRayleighAlbedo
			const auto mie = read_vision_color(values, "LRKPNSNORL") * (mie_strength * half_plane_extinction); // fogMieAlbedo
			const auto extinction = XMVectorMax(XMVectorLerp(rayleigh + mie, XMVectorReplicate(half_plane_extinction), desaturation), XMVectorReplicate(FLT_MIN));

			const auto get_light = [&](const float angle_cosine)
			{
				const auto rayleigh_phase = (1.0f + angle_cosine * angle_cosine) * 0.059683f;
				const auto mie_phase = (1.0f - anisotropy * anisotropy) * 0.079577f / std::pow(1.0f - anisotropy * angle_cosine, 2.0f);
				return (rayleigh * rayleigh_phase + mie * mie_phase) / extinction * inscattering;
			};

			const auto light = (get_light(0.25f) + get_light(-0.25f) + get_light(-0.75f)) / 3.0f;
			const auto sun_light = light + (get_light(0.9f) - light) / 0.848f; // sun weight at 0.9 for the angles 0 and 70

			const auto height = get_player_height(vision) - read_vision_number(values, "NOSTLRKPQ", 0.0f); // fogHeightFogBaseHeight
			const auto height_scale = ln2 / read_vision_number(values, "POKSTQPPQ", 5000.0f); // fogHeightFogHalfPlaneDistance
			const auto height_fog = std::exp(-std::max(height, -read_vision_number(values, "LOLKSRNSMR", 0.0f)) * height_scale); // fogHeightFogMaximumOffset
			const auto additional_fog = read_vision_number(values, "NKOQRKQRMT", 0.0f); // fogHeightFogAdditionalFog
			const auto mean_extinction = XMVectorGetX(XMVector3Dot(extinction, XMVectorReplicate(1.0f / 3.0f)));
			const auto density = ln2 / (mean_extinction * (height_fog + additional_fog) + 0.00001f);
			const auto horizon_depth = mean_extinction * (height_fog / (height_scale * 0.0523f) + 20000.0f * additional_fog); // view 3 degrees above the horizon
			const auto max_opacity = std::max(1.0f - std::exp(-horizon_depth), FLT_EPSILON);

			std::vector<std::pair<std::string, std::string>> fog
			{
				{"fogDensity", std::format("\"{}\"", density)},
				{"fogSunDensity", std::format("\"{}\"", density)},
				{"fogMaxOpacity", std::format("\"{}\"", max_opacity)},
				{"fogSkyIntensity", std::format("\"{}\"", 1.0f / max_opacity)},
				{"fogSunBeginFadeAngle", "\"0\""},
				{"fogSunEndFadeAngle", "\"70\""},
			};
			add_fog_color(fog, "fogColor", light);
			add_fog_color(fog, "fogSunColor", sun_light);
			return fog;
		}

		std::optional<std::string> find_iw8_value(const std::vector<std::pair<std::string, std::string>>& values, const std::string_view iw7_name)
		{
			if (iw7_name == "r_hdrSkyIntensity")
			{
				return std::format("\"{}\"", material::get_sky_intensity());
			}

			if (iw7_name == "tonemapMode")
			{
				return "\"2\""; // IW7 supports only filmic
			}

			const auto field = std::ranges::find(vision_fields, iw7_name, &vision_field::iw7_name);
			if (field == vision_fields.end())
			{
				return std::nullopt;
			}

			return find_vision_value(values, field->iw8_name).value_or(std::format("\"{}\"", field->iw8_default));
		}

		using chromaticity = std::array<double, 2>;

		const DirectX::XMFLOAT3X3 white_balance_cone_matrices[] // 0x23E6950
		{
			{3.2404542f, -0.969266f, 0.0556434f, -1.5371385f, 1.8760108f, -0.2040259f, -0.4985314f, 0.041556f, 1.0572252f},
			{0.7328f, -0.7036f, 0.003f, 0.4296f, 1.6975f, 0.0136f, -0.1624f, 0.0061f, 0.9834f},
			{1.2694f, -0.8364f, 0.0297f, -0.0988f, 1.8006f, -0.0315f, -0.1706f, 0.0357f, 1.0018f},
			{0.8951f, -0.7502f, 0.0389f, 0.2664f, 1.7135f, -0.0685f, -0.1614f, 0.0367f, 1.0296f},
			{0.40024f, -0.2263f, 0.0f, 0.7076f, 1.16532f, 0.0f, -0.08081f, 0.0457f, 0.91822f},
			{1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f},
		};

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

		DirectX::XMMATRIX get_white_balance(const std::vector<std::pair<std::string, std::string>>& values, const std::string_view vision) // sub_EF8500
		{
			using namespace DirectX;
			const auto method = static_cast<int>(read_vision_number(values, "MNMNSSLLOR", 0.0f)); // whiteBalanceMethod
			const auto illuminant = static_cast<int>(read_vision_number(values, "NLSRLSTPTN", 0.0f)); // whiteBalanceIlluminant
			const auto white_point = read_vision_vector(values, "LRROOOSOMM"); // toneWhitePoint
			if (!method && !illuminant)
			{
				const auto luminance = 0.2126f * white_point[0] + 0.7152f * white_point[1] + 0.0722f * white_point[2];
				return XMMatrixScaling(luminance / white_point[0], luminance / white_point[1], luminance / white_point[2]);
			}

			if (method < 0 || method >= static_cast<int>(std::size(white_balance_cone_matrices)) || (illuminant != 1 && illuminant != 2))
			{
				ZONETOOL_WARNING("Vision \"%s\" loses white balance method %d with illuminant %d", std::string(vision).data(), method, illuminant);
				return XMMatrixIdentity();
			}

			const auto [x, y] = white_balance_white(illuminant, read_vision_number(values, "TRQLLNNLS", 5000.0f), // whiteBalanceColorTempK
				read_vision_number(values, "OPSMSQNKQ", 0.0f)); // whiteBalanceGreenMagentaShift
			const XMMATRIX rgb_to_xyz{0.4360747f, 0.2225045f, 0.0139322f, 0.0f, 0.3850649f, 0.7168786f, 0.0971045f, 0.0f,
				0.1430804f, 0.0606169f, 0.7141733f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
			const auto xyz_to_rgb = XMLoadFloat3x3(&white_balance_cone_matrices[0]);
			const auto cone = XMLoadFloat3x3(&white_balance_cone_matrices[method]);
			const auto white = XMVectorSet(static_cast<float>(x / y), 1.0f, static_cast<float>((1.0 - x - y) / y), 0.0f);
			const auto scale = XMVector3TransformNormal(XMVectorSet(0.95047f, 1.0f, 1.0888f, 0.0f), cone) / XMVector3TransformNormal(white, cone);
			return rgb_to_xyz * cone * XMMatrixScalingFromVector(scale) * XMMatrixInverse(nullptr, cone) * xyz_to_rgb;
		}

		std::optional<std::string> dump_grading_clut(const std::vector<std::pair<std::string, std::string>>& values, const std::string_view vision)
		{
			const auto value = find_vision_value(values, "NONMKTKNNM");
			if (!value || value->size() < 2)
			{
				return {};
			}

			const auto name = value->substr(1, value->size() - 2);
			const auto* clut = static_cast<GfxGradingClut*>(db_find_asset(ASSET_TYPE_GRADING_CLUT, name));
			DirectX::XMFLOAT3X3 white_balance;
			DirectX::XMStoreFloat3x3(&white_balance, DirectX::XMMatrixTranspose(get_white_balance(values, vision)));
			const auto image = clut ? gfximage::dump_grading_clut(clut, std::bit_cast<std::array<std::array<float, 3>, 3>>(white_balance)) : std::nullopt;
			if (image)
			{
				add_csv_row("image", *image);
			}

			return image;
		}

		std::string convert_volumetric_absorption(const std::vector<std::pair<std::string, std::string>>& values, const std::string_view vision)
		{
			const auto density = 0.01f * read_vision_number(values, "NSKNLMKQSR", 0.0f); // volumetricAirDensity
			const auto absorption = read_vision_number(values, "MQMPKLKK", 0.0f); // volumetricAbsorption
			if (density <= 0.0f && absorption > 0.0f)
			{
				ZONETOOL_WARNING("Vision \"%s\" loses volumetric absorption %g without air density", std::string(vision).data(), absorption);
			}

			return std::format("\"{}\"", density > 0.0f ? std::clamp(1.0f + absorption / density, 0.0f, 10.0f) : 1.0f);
		}

		std::string convert_vision(const std::string& text, const std::string_view vision)
		{
			const auto values = read_vision_values(text);
			auto fog = convert_atmospheric_fog(values, vision);
			fog.emplace_back("volumetricAbsorption", convert_volumetric_absorption(values, vision));
			const auto clut = dump_grading_clut(values, vision);

			std::string converted;
			for (const auto& [name, value] : iw7_vision_defaults)
			{
				if (name == "clut0Image")
				{
					if (clut)
					{
						converted += std::format("clut0Image \"{}\"\n", *clut);
					}
					continue;
				}

				const auto fog_value = find_vision_value(fog, name);
				converted += std::format("{} {}\n", name, fog_value ? *fog_value : find_iw8_value(values, name).value_or(std::format("\"{}\"", value)));
			}

			return converted;
		}
	}

	RawFile* find_spawn_vision(const std::string& map)
	{
		auto vision = map;
		if (const auto ents = find_map_ents())
		{
			const auto& triggers = ents->clientTrigger;
			for (auto i = 0u; i < triggers.trigger.count; i++)
			{
				const auto name = triggers.visionSetTriggers[i];
				if ((triggers.triggerType[i] & CLIENT_TRIGGER_VISIONSET) && name >= 0 && holds_most_spawns(ents, i))
				{
					vision = triggers.triggerString + name;
				}
			}
		}

		const auto asset = static_cast<RawFile*>(db_find_asset(ASSET_TYPE_RAWFILE, std::format("vision/{}.vision", vision)));
		return asset && asset->compressedLen ? asset : nullptr;
	}

	void dump_shadow_refresh_vision(const std::string& map)
	{
		const auto asset = find_spawn_vision(map);
		if (!asset)
		{
			return;
		}

		const std::string_view source = asset->name;
		const auto values = read_vision_values(convert_vision(read_text(asset), source.substr(7, source.size() - 14)));
		std::string text;
		for (const auto& [key, value] : values)
		{
			const auto refreshed = key == "sunshadowSampleSizeNear";
			text += std::format("{} {}\n", key, refreshed ? std::format("\"{}\"", read_vision_number(values, key, 1.0f) * 0.999f) : value);
		}

		const auto name = std::format("vision/{}_zt.vision", map);
		filesystem::file file(name);
		file.open("wb");
		file.write(text);
		file.close();

		add_csv_row("rawfile", name);
	}

	void dump(RawFile* asset)
	{
		const std::string_view name = asset->name;
		if (!name.starts_with("vision/") || !name.ends_with(".vision") || !asset->compressedLen)
		{
			return;
		}

		if (!mark_dumped(ASSET_TYPE_RAWFILE, name))
		{
			return;
		}

		filesystem::file file(asset->name);
		file.open("wb");
		file.write(convert_vision(read_text(asset), name.substr(7, name.size() - 14)));
		file.close();

		add_csv_row("rawfile", name);
	}
}
