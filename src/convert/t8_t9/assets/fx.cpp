#include <std_include.hpp>
#include "fx.hpp"
#include "klf.hpp"

namespace zonetool::t8::converter::t9::fx
{
	namespace
	{
		namespace target = zonetool::t9;

		const FxEffectDef* find_effect(const std::uint64_t name)
		{
			if (!(name & INT64_MAX))
			{
				return nullptr;
			}

			XHash hash{};
			hash.value = name;
			return static_cast<const FxEffectDef*>(db_find_asset(ASSET_TYPE_FX, xhash_name(hash)));
		}

		class channel_writer
		{
		public:
			channel_writer(const FxElemDef& elem, target::FxElemDef& converted)
				: elem_(elem), converted_(converted)
			{
			}

			void add(const target::FxCurveChannelIndex channel, const std::function<std::vector<float>(const FxElemVisualState&)>& read)
			{
				auto& curve = this->converted_.channels[channel];
				const auto key_count = this->elem_.recordCount + 1u;
				curve.keyCountA = curve.keyCountB = static_cast<std::uint16_t>(key_count);
				curve.startA = this->add_curve(&FxElemRecord::base, read);
				curve.startB = this->add_curve(&FxElemRecord::amplitude, read);
			}

			void write(utils::memory::allocator& allocator) const
			{
				this->converted_.valueCount = static_cast<std::uint32_t>(this->values_.size());
				this->converted_.values = allocator.allocate_array<std::uint32_t>(this->values_.size());
				std::ranges::copy(this->values_, this->converted_.values);
			}

		private:
			std::uint32_t add_curve(FxElemVisualState FxElemRecord::* side, const std::function<std::vector<float>(const FxElemVisualState&)>& read)
			{
				const auto start = static_cast<std::uint32_t>(this->values_.size());
				for (auto key = 0u; key <= this->elem_.recordCount; key++)
				{
					for (const auto value : read(this->elem_.records[key].*side))
					{
						this->values_.push_back(std::bit_cast<std::uint32_t>(value));
					}
				}

				return start;
			}

			const FxElemDef& elem_;
			target::FxElemDef& converted_;
			std::vector<std::uint32_t> values_;
		};

		void convert_emissive(const FxElemDef& elem, target::FxElemDef& converted) // T8 applies the curve of an absolute glow once, T9 twice
		{
			const auto& curve = converted.channels[target::FX_CHANNEL_EMISSIVE];
			for (auto key = 0u; elem.useOldHDRScale && key <= elem.recordCount; key++)
			{
				const auto& record = elem.records[key];
				const auto start = std::sqrt(std::max(record.base.emissive, 0.0f));
				const auto end = std::sqrt(std::max(record.base.emissive + record.amplitude.emissive, 0.0f));
				converted.values[curve.startA + key] = std::bit_cast<std::uint32_t>(start);
				converted.values[curve.startB + key] = std::bit_cast<std::uint32_t>(end - start);
			}
		}

		void convert_channels(const FxElemDef& elem, target::FxElemDef& converted, utils::memory::allocator& allocator)
		{
			if (!elem.records)
			{
				return;
			}

			channel_writer writer(elem, converted);
			writer.add(target::FX_CHANNEL_COLOR, [](const auto& state) { return std::vector{std::bit_cast<float>(state.color)}; });
			writer.add(target::FX_CHANNEL_ROTATION, [](const auto& state) { return std::vector{state.rotationDelta, state.rotationTotal}; });
			writer.add(target::FX_CHANNEL_SIZE0, [](const auto& state) { return std::vector{state.size[0]}; });
			writer.add(target::FX_CHANNEL_SIZE1, [](const auto& state) { return std::vector{state.size[1]}; });
			writer.add(target::FX_CHANNEL_SCALE, [](const auto& state) { return std::vector{state.scale[0], state.scale[1], state.scale[2]}; });
			writer.add(target::FX_CHANNEL_EMISSIVE, [](const auto& state) { return std::vector{state.emissive}; });
			writer.add(target::FX_CHANNEL_LIGHT_RADIUS, [](const auto& state) { return std::vector{state.lightRadius}; });
			writer.add(target::FX_CHANNEL_LIGHT_ANGLE, [](const auto& state) { return std::vector{state.lightAngle}; });
			writer.write(allocator);
			convert_emissive(elem, converted);
		}

		void convert_visual(const FxElemVisual& source, const FxElemType type, target::FxElemVisual& converted, converted_assets& assets)
		{
			switch (type)
			{
			case FX_ELEM_TYPE_MODEL:
				converted.model = xmodel::convert(resolve(ASSET_TYPE_XMODEL, source.model), assets);
				break;
			case FX_ELEM_TYPE_LIGHT:
				converted.lightDef = lighting::convert_description(resolve(ASSET_TYPE_LIGHTDESCRIPTION, source.light), assets);
				break;
			case FX_ELEM_TYPE_RUNNER:
				converted.effectDef = convert(find_effect(source.effectName), assets);
				break;
			case FX_ELEM_TYPE_SPRITE_BILLBOARD:
			case FX_ELEM_TYPE_SPRITE_ORIENTED:
			case FX_ELEM_TYPE_SPRITE_ROTATED:
			case FX_ELEM_TYPE_TAIL:
			case FX_ELEM_TYPE_LINE:
			case FX_ELEM_TYPE_CLOUD:
				converted.material = material::convert(resolve(ASSET_TYPE_MATERIAL, source.material), assets);
				break;
			default:
				break; // TODO: trails, sounds
			}
		}

		const Klf* find_flare(const FxElemDef& elem) // the element holds the guid, a flare of another zone is not in it
		{
			if (const auto* klf = klf::resolve(elem.extended.klf); klf && klf->entryCount)
			{
				return klf;
			}

			GUID guid{};
			std::memcpy(&guid, &elem.visuals, sizeof(guid));
			const auto name = std::format("{:08x}-{:04x}-{:04x}-{:02x}{:02x}-{:02x}{:02x}{:02x}{:02x}{:02x}{:02x}", guid.Data1, guid.Data2, guid.Data3,
				guid.Data4[0], guid.Data4[1], guid.Data4[2], guid.Data4[3], guid.Data4[4], guid.Data4[5], guid.Data4[6], guid.Data4[7]);
			const Klf* result = nullptr;
			db_enum_assets(ASSET_TYPE_KLF, [&](void* header)
			{
				const auto* klf = static_cast<const Klf*>(header);
				result = klf->name && klf->entryCount && klf->name == name ? klf : result;
			});
			return result;
		}

		void convert_flare(const FxElemDef& elem, target::FxElemDef& converted, converted_assets& assets) // guid, direction, radius
		{
			std::memcpy(&converted.visuals, &elem.visuals, offsetof(target::FxElemDef, flareRadius) + sizeof(converted.flareRadius));
			converted.extended.klf = klf::convert(find_flare(elem), assets);
		}

		void convert_visuals(const FxElemDef& elem, target::FxElemDef& converted, converted_assets& assets)
		{
			if (elem.elemType == FX_ELEM_TYPE_KLF)
			{
				convert_flare(elem, converted, assets);
				return;
			}

			if (elem.elemType == FX_ELEM_TYPE_DECAL)
			{
				converted.visuals.decalArray = assets.allocator.allocate_array<target::FxElemDecalVisuals>(elem.visualCount);
				for (auto i = 0u; elem.visuals.decalArray && i < elem.visualCount; i++)
				{
					for (auto j = 0; j < 2; j++)
					{
						converted.visuals.decalArray[i].materials[j] = material::convert(resolve(ASSET_TYPE_MATERIAL, elem.visuals.decalArray[i].materials[j]), assets);
					}
				}
			}
			else if (elem.visualCount <= 1)
			{
				convert_visual(elem.visuals.instance, elem.elemType, converted.visuals.instance, assets);
			}
			else
			{
				converted.visuals.array = assets.allocator.allocate_array<target::FxElemVisualEntry>(elem.visualCount);
				for (auto i = 0u; elem.visuals.array && i < elem.visualCount; i++)
				{
					convert_visual(elem.visuals.array[i].visual, elem.elemType, converted.visuals.array[i].visual, assets);
				}
			}
		}

		template <typename Target, typename Source>
		void copy_range(Target& converted, const Source& source)
		{
			static_assert(sizeof(Target) == sizeof(Source));
			std::memcpy(&converted, &source, sizeof(converted));
		}

		void convert_elem(const FxElemDef& elem, target::FxElemDef& converted, converted_assets& assets)
		{
			converted.elemType = static_cast<target::FxElemType>(elem.elemType);
			converted.visualCount = elem.visualCount;
			converted.flags = elem.flags;
			converted.extraFlags = elem.extraFlags;
			converted.spawn.intervalMsec = elem.intervalMsec;
			converted.spawn.count = elem.spawnCount;
			copy_range(converted.spawn.spawnCount, elem.spawnCountOneShot);
			copy_range(converted.spawnDelayMsec, elem.spawnDelayMsec);
			copy_range(converted.lifeSpanMsec, elem.lifeSpanMsec);
			copy_range(converted.spawnRange, elem.spawnRange);
			copy_range(converted.fadeInRange, elem.fadeInRange);
			copy_range(converted.fadeOutRange, elem.fadeOutRange);
			copy_range(converted.spawnOrigin, elem.spawnOrigin);
			copy_range(converted.spawnOffsetRadius, elem.spawnOffsetRadius);
			copy_range(converted.spawnOffsetHeight, elem.spawnOffsetHeight);
			copy_range(converted.spawnAngles, elem.spawnAngles);
			copy_range(converted.angularVelocity, elem.angularVelocity);
			copy_range(converted.initialRotation, elem.initialRotation);
			copy_range(converted.gravity, elem.gravity);
			copy_range(converted.reflectionFactor, elem.reflectionFactor);
			converted.spawnFrustumCullRadius = elem.spawnFrustumCullRadius;
			copy_range(converted.emitDensity, elem.emitDensity);
			copy_range(converted.attachedDensity, elem.attachedDensity);
			converted.emitSizeForDensity = 1.0f;
			converted.attachedSizeForDensity = 1.0f;
			std::ranges::copy(elem.collMins, converted.collMins);
			std::ranges::copy(elem.collMaxs, converted.collMaxs);
			std::ranges::copy(elem.billboardPivot, converted.billboardPivot);
			converted.alphaDissolve = elem.alphaDissolve;
			converted.zFeather = elem.zFeather;
			converted.falloffBeginAngle = elem.falloffBeginAngle;
			converted.falloffEndAngle = elem.falloffEndAngle;
			converted.tintIndex = elem.tintIndex;
			converted.windInfluence = elem.windInfluence;
			converted.hdrScale = elem.hdrScale;
			converted.levelsInputMin = elem.levelsInputMin;
			converted.levelsInputMax = elem.levelsInputMax;
			converted.levelsOutputMin = elem.levelsOutputMin;
			converted.levelsOutputMax = elem.levelsOutputMax;
			converted.desaturationAmount = elem.desaturationAmount;
			converted.spawnIntervalAtMaxWind = elem.spawnIntervalAtMaxWind;
			converted.lifespanAtMaxWind = elem.lifespanAtMaxWind;
			copy_range(converted.atlas, elem.atlas);
			converted.displacement = elem.displacement;
			converted.lightingFrac = elem.lightingFrac;
			converted.depthMultiplier = elem.depthMultiplier;
			converted.useOldHDRScale = elem.useOldHDRScale != 0;

			static_assert(sizeof(target::FxElemVelSample) == sizeof(FxElemVelSample));
			converted.velSampleCount = elem.velSampleCount;
			converted.velSamples = reinterpret_cast<target::FxElemVelSample*>(elem.velSamples);
			converted.sample2Count = elem.sample2Count;
			converted.samples2 = elem.samples2;
			converted.sample3Count = elem.sample3Count;
			converted.samples3 = elem.samples3;
			converted.recordCount = elem.recordCount;
			convert_channels(elem, converted, assets.allocator);
			convert_visuals(elem, converted, assets);
			converted.effects[0] = convert(find_effect(elem.effectOnImpact), assets);
			converted.effects[1] = convert(find_effect(elem.effectOnDeath), assets);
		}
	}

	zonetool::t9::FxEffectDef* convert(const FxEffectDef* source, converted_assets& assets)
	{
		if (!source)
		{
			return nullptr;
		}

		const auto [converted, is_new] = assets.add<target::FxEffectDef>(source);
		if (!is_new)
		{
			return converted;
		}

		converted->name = convert_name(source->name);
		converted->msecNonLoopingLife = source->msecLife;
		std::ranges::copy(source->elemDefCounts, converted->elemDefCounts);
		const auto count = source->elemDefs ? source->elemDefCounts[0] + source->elemDefCounts[1] + source->elemDefCounts[2] : 0;
		converted->elemDefs = count ? assets.allocator.allocate_array<target::FxElemDef>(count) : nullptr;
		for (auto i = 0; i < count; i++)
		{
			convert_elem(source->elemDefs[i], converted->elemDefs[i], assets);
		}

		return converted;
	}

	zonetool::t9::Glasses* convert_glasses(const Glasses* source, converted_assets& assets)
	{
		if (!source || !source->entries || !source->entryCount)
		{
			return nullptr;
		}

		std::unordered_map<const GlassDef*, target::GlassDef*> defs;
		auto& allocator = assets.allocator;
		auto* converted = allocator.allocate<target::Glasses>();
		converted->name = convert_name(source->name);
		converted->entryCount = source->entryCount;
		converted->entries = allocator.allocate_array<target::GlassEntry>(source->entryCount);
		std::ranges::copy(source->limits, converted->limits);
		for (auto i = 0u; i < source->entryCount; i++)
		{
			const auto& entry = source->entries[i];
			auto& target_entry = converted->entries[i];
			auto& def = defs[entry.def];
			if (!def && entry.def)
			{
				def = allocator.allocate<target::GlassDef>();
				def->name = convert_name(entry.def->name);
				std::ranges::copy(entry.def->unknown8, def->unknown8);
				for (auto k = 0; k < 3; k++)
				{
					def->materials[k] = material::convert(resolve(ASSET_TYPE_MATERIAL, entry.def->materials[k]), assets);
					def->sounds[k] = convert_name(entry.def->sounds[k]);
				}

				for (auto k = 0; k < 2; k++)
				{
					def->effects[k] = convert(resolve(ASSET_TYPE_FX, entry.def->effects[k]), assets);
				}
			}

			target_entry.def = def;
			target_entry.index = entry.index;
			target_entry.clipMesh[0] = static_cast<std::uint16_t>(entry.brushModel);
			std::ranges::copy(entry.origin, target_entry.origin);
			std::ranges::copy(entry.angles, target_entry.angles);
			std::ranges::copy(entry.mins, target_entry.mins);
			std::ranges::copy(entry.maxs, target_entry.maxs);
			target_entry.radius = entry.radius;
			target_entry.unknown44 = entry.isPlanar;
			target_entry.outlineCount = entry.outlineCount;
			target_entry.outline = entry.outline;
			std::ranges::copy(entry.unknown58, target_entry.unknown50);
		}

		return converted;
	}

	zonetool::t9::StaticLevelFxList* convert_placed(const StaticLevelFxList* source, converted_assets& assets)
	{
		if (!source)
		{
			return nullptr;
		}

		static_assert(sizeof(target::StaticLevelFx) == sizeof(StaticLevelFx) && offsetof(target::StaticLevelFx, targetCount) == offsetof(StaticLevelFx, targetCount));
		auto* converted = assets.allocator.allocate<target::StaticLevelFxList>();
		converted->name = convert_name(source->name);
		converted->effectCount = source->effects ? source->effectCount : 0;
		converted->effects = assets.allocator.allocate_array<target::StaticLevelFx>(converted->effectCount);
		for (auto i = 0u; i < converted->effectCount; i++)
		{
			std::memcpy(&converted->effects[i], &source->effects[i], sizeof(StaticLevelFx));
			converted->effects[i].effect = convert(resolve(ASSET_TYPE_FX, source->effects[i].effect), assets);
			converted->effects[i].targets = nullptr;
		}

		return converted;
	}
}
