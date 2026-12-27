#include <std_include.hpp>

#include "../include.hpp"
#include "fx.hpp"
#include "glasses.hpp"
#include "material.hpp"

namespace zonetool::t9::converter::t7::glasses
{
	namespace
	{
		namespace target = zonetool::t7;

		class arena
		{
		public:
			void allocate(const std::uint32_t size, const std::uint32_t alignment = 16)
			{
				this->size_ = ((this->size_ + alignment - 1) & ~(alignment - 1)) + size;
			}

			std::uint32_t size() const
			{
				return this->size_;
			}

		private:
			std::uint32_t size_{};
		};

		std::uint32_t get_physical_memory_size(const std::uint32_t* limits) // sub_14259FA80, cl 1 allocations
		{
			arena memory;
			for (auto i = 0; i < 3; i++)
			{
				memory.allocate(limits[2] * 48);
			}

			memory.allocate(limits[8] * 2, 0x100);
			memory.allocate(limits[7] * 32, 0x100);
			return memory.size() + 0x200; // TODO: base alignment, stock sizes have no padding
		}

		std::uint32_t get_virtual_memory_size(const std::uint32_t* limits, const std::uint32_t glass_count) // sub_1425984A0, sub_14259FA80, cl 0 allocations
		{
			arena memory;
			memory.allocate(0x20);
			memory.allocate(glass_count * 40);
			memory.allocate(0xB5D0);
			memory.allocate(0x3200);
			memory.allocate(0x18);
			memory.allocate(0x18);
			memory.allocate(0x28);
			memory.allocate(limits[1] * 0x98);
			memory.allocate(0x28);
			memory.allocate(limits[2] * 0xF0);
			memory.allocate(0x28);
			memory.allocate(limits[3] * 0xC0);
			memory.allocate(0x28);
			memory.allocate(0x7D00);
			memory.allocate(limits[4]);
			memory.allocate(0x28);
			memory.allocate(std::min(limits[5] * 2, 1500u) * 0x28);
			memory.allocate(limits[6] * 48);
			memory.allocate(limits[6] * 48);
			return memory.size() + 0x64000; // TODO: allocations after the vertex pool, stock maps use at most 406680 bytes more
		}

		target::Material* make_material_reference(const Material* source, const bool world, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			auto* material = allocator.allocate<target::Material>();
			material->info.name = allocator.duplicate_string(world ? material::dump_world(source) : material::dump(source));
			return material;
		}

		const char* make_sound_name(const XHash hash, utils::memory::allocator& allocator)
		{
			return hash.value ? allocator.duplicate_string(material::find_stock_sound_name(hash)) : nullptr;
		}

		target::FxEffectDef* make_effect_reference(const FxEffectDef* source, utils::memory::allocator& allocator)
		{
			const auto name = fx::dump(source);
			if (name.empty())
			{
				return nullptr;
			}

			auto* effect = allocator.allocate<target::FxEffectDef>();
			effect->name = allocator.duplicate_string(name);
			return effect;
		}

		target::GlassDef* convert_def(const GlassDef* source, utils::memory::allocator& allocator)
		{
			auto* def = allocator.allocate<target::GlassDef>();
			def->name = allocator.duplicate_string(xhash_name(source->name));
			std::memcpy(def->unknown8, source->unknown8, sizeof(def->unknown8));
			def->material28 = make_material_reference(source->materials[0], true, allocator);
			def->material30 = make_material_reference(source->materials[1], true, allocator);
			def->material38 = make_material_reference(source->materials[2], false, allocator);
			def->string40 = make_sound_name(source->sounds[0], allocator);
			def->string48 = make_sound_name(source->sounds[1], allocator);
			def->string50 = make_sound_name(source->sounds[2], allocator);
			def->fx58 = make_effect_reference(source->effects[0], allocator);
			def->fx60 = make_effect_reference(source->effects[1], allocator);
			return def;
		}
	}

	std::string get_def_name(const GlassEntry& entry)
	{
		return entry.def ? xhash_name(entry.def->name) : std::string{};
	}

	std::vector<XHash> find_sounds(const Glasses* asset)
	{
		std::vector<XHash> sounds;
		for (auto i = 0u; asset && asset->entries && i < asset->entryCount; i++)
		{
			const auto* def = asset->entries[i].def;
			for (auto k = 0; def && k < 3; k++)
			{
				if (def->sounds[k].value && std::ranges::find(sounds, def->sounds[k].value, &XHash::value) == sounds.end())
				{
					sounds.push_back(def->sounds[k]);
				}
			}
		}

		return sounds;
	}

	std::vector<pane> find_panes(const Glasses* asset, const ClipMap* clip_map, const std::string& map_name)
	{
		std::vector<pane> panes;
		auto missing = 0u;
		for (auto i = 0u; asset && asset->entries && i < asset->entryCount; i++)
		{
			const auto& entry = asset->entries[i];
			const auto mesh = entry.clipMesh[0];
			if (!entry.def || !clip_map || !clip_map->meshes || !mesh || mesh >= clip_map->meshCount)
			{
				missing++;
				continue;
			}

			panes.push_back({&entry, &clip_map->meshes[mesh], static_cast<std::uint32_t>(panes.size() + 1)});
		}

		if (missing)
		{
			ZONETOOL_WARNING("glasses \"%s\": %u T9 glass panes have no def or clip mesh and are not converted", map_name.data(), missing);
		}

		return panes;
	}

	void dump(const Glasses* asset, const std::vector<pane>& panes, const std::string& map_name)
	{
		if (!asset || panes.empty())
		{
			return;
		}

		utils::memory::allocator allocator;
		const auto world_name = std::format("maps/mp/{}.d3dbsp", map_name);
		auto* converted = allocator.allocate<target::Glasses>();
		converted->name = allocator.duplicate_string(world_name);
		converted->glassCount = static_cast<std::uint32_t>(panes.size());
		converted->glasses = allocator.allocate_array<target::Glass>(panes.size());
		std::memcpy(converted->limits, asset->limits, sizeof(converted->limits));

		std::unordered_map<const GlassDef*, target::GlassDef*> defs;
		for (auto i = 0u; i < panes.size(); i++)
		{
			const auto& source = *panes[i].source;
			auto& glass = converted->glasses[i];
			auto& def = defs[source.def];
			if (!def)
			{
				def = convert_def(source.def, allocator);
			}

			glass.def = def;
			glass.index = i;
			glass.brushModel = panes[i].brush_model;
			std::ranges::copy(source.origin, glass.origin);
			std::ranges::copy(source.angles, glass.angles);
			std::ranges::copy(source.mins, glass.mins);
			std::ranges::copy(source.maxs, glass.maxs);
			glass.unknown40 = source.unknown44;
			glass.outlineCount = source.outlineCount;
			glass.unknown42 = source.unknown46;
			glass.outline = allocator.allocate_array<target::vec2_t>(source.outlineCount);
			std::memcpy(glass.outline, source.outline, sizeof(target::vec2_t) * source.outlineCount);
			std::memcpy(glass.unknown50, source.unknown50, sizeof(glass.unknown50));
		}

		converted->physicalMemorySize = get_physical_memory_size(converted->limits);
		converted->physicalMemory = allocator.allocate_array<std::uint8_t>(converted->physicalMemorySize);
		converted->virtualMemorySize = get_virtual_memory_size(converted->limits, converted->glassCount);
		converted->virtualMemory = allocator.allocate_array<std::uint8_t>(converted->virtualMemorySize);

		ZONETOOL_INFO("glasses \"%s\": %zu panes, %zu defs, memory %u physical %u virtual", map_name.data(), panes.size(), defs.size(),
			converted->physicalMemorySize, converted->virtualMemorySize);
		write_asset(target::ASSET_TYPE_GLASSES, converted, world_name);
	}
}
