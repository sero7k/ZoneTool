#include <std_include.hpp>
#include "comworld.hpp"
#include "streamed_data.hpp"

namespace zonetool::t10::converter::sat::comworld
{
	namespace
	{
		void convert_light(const ComPrimaryLight& source, target::ComPrimaryLight& result)
		{
			const auto is_spot = source.type == 2;
			const auto is_omni = source.type == 3;
			const auto is_local = is_spot || is_omni;

			result.unknown0 = source.unknown0;
			result.def = reference<target::GfxLightDef>(source.def);
			result.gobo = reference<target::Gobo>(source.gobo);
			result.unknown18 = source.unknown18;
			copy_field(result.unknown28, source.unknown20);
			result.intensity = source.intensity;
			result.unknown3C = is_local ? 1.0f : 0.0f;
			copy_field(result.colorLinearSrgb, source.colorLinearSrgb);
			copy_field(result.dir, source.dir);
			copy_field(result.up, source.up);
			copy_field(result.origin, source.origin);
			result.radius = source.radius;
			result.bulbRadius = source.bulbRadius;
			copy_field(result.bulbLength, source.bulbLength);
			copy_field(result.unknown84, source.unknown78);
			result.cosHalfFovOuter = source.cosHalfFovOuter;
			result.cosHalfFovInner = source.cosHalfFovInner;
			result.unknown94 = is_local ? -1.0f : 0.0f;
			std::memcpy(result.guid, source.unknown88, sizeof(result.guid));
			result.unknownA8 = source.unknown88[0x10];
			result.unknownA9 = static_cast<unsigned char>((source.unknown99 & 0x10 ? 0x8 : 0) | (source.unknown99 & 0x2));
			copy_field(result.unknownAA, source.unknown9A);
			result.shadowNearPlaneBias = source.shadowNearPlaneBias;
			copy_field(result.unknownB4, source.unknownA4);
			result.unknownC0 = source.unknownB0;
			result.distanceFalloff = source.distanceFalloff;
			result.cosHalfFovCollimation = is_omni ? 0.0f : source.cosHalfFovCollimation;
			result.fadeStartDistance = source.fadeStartDistance;
			result.fadeLength = source.fadeLength;
			result.unknownD4 = source.unknownC4;
			result.unknownE0 = source.unknownD0;
			result.unknownE4 = source.type ? 1.0f : 0.0f;
			result.unknownF0 = source.unknownD4;
			result.lightStateIndex = source.lightStateIndex;
			result.unknownF6 = source.unknownDA;
			result.type = source.type;
			result.canUseShadowMap = source.canUseShadowMap;
			result.needsDynamicShadows = source.needsDynamicShadows;
			result.shadowPriority = source.shadowPriority;
			result.isVolumetric = source.isVolumetric;
			copy_field(result.unknownFC, source.unknownE0);
			result.unknownFE = source.unknownE2;
			result.unknownFF = source.unknownE3;
			result.unknown100 = source.unknownE4;
			result.unknown102 = 0xFF;
			result.unknown105 = is_local;
			if (is_local)
			{
				result.unknown110 = is_spot ? 0x8697A4F8C8B19B87 : 0xF5CAE2F8775F57F6; // most used stock names
			}
		}

		std::string convert_light_records(const std::string_view records, const std::size_t count)
		{
			std::string result(count * sizeof(target::ComPrimaryLight), '\0');
			for (std::size_t i = 0; i < count; i++)
			{
				ComPrimaryLight light{};
				std::memcpy(&light, records.data() + i * sizeof(light), sizeof(light));

				target::ComPrimaryLight converted{};
				convert_light(light, converted);
				std::memcpy(result.data() + i * sizeof(converted), &converted, sizeof(converted));
			}
			return result;
		}

		template <typename Set>
		std::string convert_light_set(const std::string& data, const std::string& name)
		{
			Set set{};
			std::memcpy(&set, data.data(), std::min(sizeof(set), data.size()));

			const auto tail_offset = sizeof(set) + set.lightCount * sizeof(ComPrimaryLight);
			if (data.size() < tail_offset)
			{
				throw std::runtime_error(std::format("comworld \"{}\": the light set stream is too small", name));
			}

			auto result = data.substr(0, sizeof(set));
			result += convert_light_records(std::string_view(data).substr(sizeof(set)), set.lightCount);
			result += std::string_view(data).substr(tail_offset);
			result.resize((result.size() + 15) & ~std::size_t{15});
			return result;
		}

		template <typename Set>
		target::GfxShaderLoadDef convert_load_def(const GfxShaderLoadDef& source, const std::string& name, utils::memory::allocator& allocator)
		{
			target::GfxShaderLoadDef result{};
			if (source.flags & SHADER_LOAD_DEF_RESIDENT)
			{
				const auto converted = convert_light_set<Set>({source.program, source.programSize}, name);
				result.program = allocator.allocate_array<char>(converted.size());
				std::memcpy(result.program, converted.data(), converted.size());
				result.programSize = static_cast<unsigned int>(converted.size());
				result.flags = static_cast<target::GfxShaderLoadDefFlags>(source.flags);
				return result;
			}

			const auto source_key = source.programSize | static_cast<std::uint64_t>(source.flags) << 32;
			if (const auto data = streamed_data::read(source_key))
			{
				const auto key = streamed_data::dump(convert_light_set<Set>(*data, name));
				result.programSize = static_cast<unsigned int>(key);
				result.flags = static_cast<target::GfxShaderLoadDefFlags>(key >> 32);
			}
			return result;
		}

		target::ComPrimaryLight* convert_lights(const ComPrimaryLight* lights, const unsigned int count, utils::memory::allocator& allocator)
		{
			return convert_array<target::ComPrimaryLight>(lights, count, allocator, convert_light);
		}

		void add_glass_piece_bits(target::ComWorldData& result, utils::memory::allocator& allocator)
		{
			db_enum_assets(ASSET_TYPE_GLASSWORLD, [&](void* header)
			{
				const auto* glass = static_cast<const GlassWorld*>(header)->g_glassData;
				if (glass && glass->pieceCount)
				{
					result.glassPieceWordCount = (glass->pieceCount + 31) / 32;
					result.glassPieceBits = allocator.allocate_array<unsigned int>(result.glassPieceWordCount);
				}
			});
		}

		void convert_data(const ComWorldData& source, target::ComWorldData& result, const std::string& name, utils::memory::allocator& allocator)
		{
			copy_field(result.unknown0, source.unknown0);
			result.unknown20 = convert_load_def<PrimaryLightSet>(source.unknown20, name, allocator);
			copy_field(result.unknown30, source.unknown30);
			result.unknown30.loadDefs = convert_array<target::GfxShaderLoadDef>(source.unknown30.loadDefs, source.unknown30.loadDefCount, allocator,
				[&](const GfxShaderLoadDef& load_def, target::GfxShaderLoadDef& converted)
			{
				converted = convert_load_def<StreamedPrimaryLightSet>(load_def, name, allocator);
			});

			result.totalPrimaryLightCount = source.totalPrimaryLightCount;
			result.primaryLightCount = source.primaryLightCount;
			result.primaryLights = convert_lights(source.primaryLights, source.primaryLightCount, allocator);
			result.lightViewFrustums = same_layout<target::ComLightViewFrustum>(source.lightViewFrustums);
			copy_field(result.lightMeshes, source.lightMeshes);
			result.unknownE0 = convert_lights(source.unknownE0, source.primaryLightCount, allocator);
			for (auto i = 0u; result.primaryLights && result.unknownE0 && i < result.primaryLightCount; i++)
			{
				result.unknownE0[i].unknownA8 = result.primaryLights[i].unknownA8;
				result.unknownE0[i].unknownA9 = result.primaryLights[i].unknownA9;
			}

			result.primaryLightIndices = source.primaryLightIndices;
			result.scriptablePrimaryLightCount = source.scriptablePrimaryLightCount;
			result.firstScriptablePrimaryLight = source.firstScriptablePrimaryLight;
			result.firstScriptableResidentLight = source.firstScriptableResidentLight;
			result.unknownFC = source.unknownFC;
			result.lightTreeBits = source.lightTreeBits;
			copy_field(result.unknown108, source.unknown108);
			result.transientTableSize = source.transientTableSize;
			result.unknown11C = source.unknown11C;
			result.transientTable = source.transientTable;
			copy_field(result.unknown128, source.unknown128);
			result.unknown130 = source.unknown130;
			copy_field(result.unknown138, source.unknown138);
			copy_field(result.unknown158, source.unknown170);
			copy_field(result.unknown170, source.unknown158);
			result.unknown198 = source.unknown188;
			result.numUmbraGates = source.numUmbraGates;
			result.umbraGateNames = source.umbraGateNames;
			copy_field(result.umbraGateInitialStates, source.umbraGateInitialStates);
			add_glass_piece_bits(result, allocator);
			result.unknown1E8 = 1;
			result.unknown1EC = 1.0f;
		}
	}

	void dump(ComWorld* asset)
	{
		utils::memory::allocator allocator;
		target::ComWorld converted{};
		copy_field(converted.name, asset->name);
		if (asset->data)
		{
			converted.data = allocator.allocate<target::ComWorldData>();
			convert_data(*asset->data, *converted.data, xhash_name(asset->name), allocator);
		}

		dump_target<target::com_world>(target::ASSET_TYPE_COMWORLD, &converted);
	}
}
