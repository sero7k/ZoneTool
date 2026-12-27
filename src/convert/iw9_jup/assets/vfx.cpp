#include <std_include.hpp>

#include "../include.hpp"
#include "vfx.hpp"

namespace zonetool::iw9::converter::jup::vfx
{
	namespace
	{
		namespace target = zonetool::jup;

		std::optional<std::uint16_t> map_module_type(const std::uint16_t type)
		{
			if (type <= 5) return type;
			if (type == 6) return 7;
			if (type == 7) return 9;
			if (type >= 8 && type <= 0xB) return static_cast<std::uint16_t>(type + 3);
			if (type >= 0xC && type <= 0x16) return static_cast<std::uint16_t>(type + 4);
			if (type >= 0x17 && type <= 0x1C) return static_cast<std::uint16_t>(type + 5);
			if (type >= 0x1D && type <= 0x22) return static_cast<std::uint16_t>(type + 6);
			if (type == 0x23) return 8;
			if (type == 0x24) return 0xF;
			if (type >= 0x27 && type <= 0x2B) return static_cast<std::uint16_t>(type + 2);
			if (type == 0x2C) return 0x3A;
			if (type >= 0x2D && type <= 0x31) return static_cast<std::uint16_t>(type + 1);
			if (type == 0x32) return 0x3D;
			if (type >= 0x33 && type <= 0x39) return type;
			if (type == 0x3A || type == 0x3B) return static_cast<std::uint16_t>(type + 1);
			if (type >= 0x3C && type <= 0x47) return static_cast<std::uint16_t>(type + 2);
			return {};
		}

		std::optional<std::uint32_t> map_element_type(const std::uint32_t type)
		{
			switch (type)
			{
			case 0: return 0;
			case 1: return 1;
			case 2: return 2;
			case 3: return 4;
			case 4: return 5;
			case 5: return 7;
			case 6: return 8;
			case 7: return 10;
			case 8: return 11;
			case 9: return 12;
			case 10: return 13;
			case 11: return 14;
			case 12: return 15;
			default: return {};
			}
		}

		std::uint64_t map_state_flags(const std::uint64_t flags, const std::uint32_t element_type)
		{
			const auto low_mask = (1ull << 39) - 1;
			const auto tail_flag = element_type == PARTICLE_ELEMENT_TYPE_TAIL ? 1ull << 50 : 0ull;
			return (flags & low_mask) | ((flags & ~low_mask) << 1) | tail_flag;
		}

		std::uint8_t map_draw_class(const std::uint8_t draw_class)
		{
			switch (draw_class)
			{
			case 2: return 0x12;
			case 6: return 0x10;
			case 7: return 0x1E;
			case 8: return 0x1F;
			case 11: return 3;
			default: return draw_class;
			}
		}

		std::size_t jup_module_size(const std::uint16_t type)
		{
			switch (type)
			{
			case 0: return 0x30;
			case 1: return 0x90;
			case 2: return 0x150;
			case 3: case 4: case 6: case 0x10: case 0x16: case 0x17: case 0x1B: case 0x26: case 0x31: return 0x10;
			case 5: return 0x30;
			case 7: return 0x90;
			case 8: return 0x40;
			case 9: return 0x60;
			case 0xA: return 0x50;
			case 0xB: case 0x12: case 0x15: case 0x2B: case 0x2E: case 0x35: case 0x3C: return 0x30;
			case 0xC: case 0xD: return 0x60;
			case 0xE: return 0x110;
			case 0xF: return 0x40;
			case 0x11: case 0x14: case 0x1C: case 0x34: return 0x20;
			case 0x13: case 0x18: case 0x24: case 0x28: return 0x20;
			case 0x19: return 0x70;
			case 0x1A: return 0x60;
			case 0x1D: return 0x20;
			case 0x1E: return 0xC0;
			case 0x1F: return 0xA0;
			case 0x20: return 0xB0;
			case 0x21: return 0x80;
			case 0x22: return 0xB0;
			case 0x23: return 0x80;
			case 0x25: return 0x30;
			case 0x27: return 0xA0;
			case 0x29: return 0xB0;
			case 0x2A: return 0x90;
			case 0x2C: case 0x30: case 0x32: case 0x37: case 0x39: case 0x3D: case 0x3F: case 0x40: return 0x30;
			case 0x2D: return 0xB0;
			case 0x2F: return 0x90;
			case 0x33: return 0x40;
			case 0x36: case 0x38: return 0x70;
			case 0x3B: case 0x3E: return 0x90;
			case 0x3A: return 0xD0;
			case 0x41: return 0x50;
			case 0x42: case 0x45: case 0x46: case 0x47: case 0x48: case 0x49: return 0x80;
			case 0x43: case 0x44: return 0x70;
			default: return 0;
			}
		}

		void patch_module_data(const std::uint16_t source_type, const std::uint8_t draw_class, std::uint8_t* data)
		{
			auto dword_at = [data](const std::size_t offset) -> std::uint32_t&
			{
				return *reinterpret_cast<std::uint32_t*>(data + offset);
			};

			if (source_type == 0x0B)
			{
				dword_at(0x5C) = draw_class;
			}
			else if (source_type == 0x13)
			{
				if (dword_at(0x04) >= 3)
				{
					dword_at(0x04)++;
				}
				dword_at(0x08) = ((dword_at(0x08) & 0xFFu) << 8) | 0x10000u;
			}
			else if (source_type == 0x15 && dword_at(0x04) == 0)
			{
				*reinterpret_cast<float*>(data + 0x04) = 1.0f;
			}
			else if (source_type == 0x1D)
			{
				dword_at(0x04) += 0x01000000u;
			}
			else if (source_type == 0x20)
			{
				dword_at(0x08) = 0;
				dword_at(0x0C) = 0;
			}
			else if (source_type == 0x23 && dword_at(0x38) != 0)
			{
				dword_at(0x38) |= 4u;
			}
			else if (source_type == 0x33)
			{
				std::fill_n(reinterpret_cast<float*>(data + 0x30), 4, 1.0f);
			}
			else if (source_type == 0x3C)
			{
				if (dword_at(0x00) & 0x1000u)
				{
					dword_at(0x00) &= ~0x1000u;
					std::memset(data + 0x70, 0, 0x20);
				}
				dword_at(0x00) |= 0x20u;
			}
		}

		target::ParticleModuleDef* convert_modules(const ParticleModuleDef* modules, const int count, int& out_count,
			const std::uint8_t draw_class, const std::string& owner, utils::memory::allocator& allocator)
		{
			out_count = 0;
			if (!modules || count <= 0)
			{
				return nullptr;
			}

			std::vector<target::ParticleModuleDef> converted;
			converted.reserve(static_cast<std::size_t>(count));

			for (auto i = 0; i < count; i++)
			{
				const auto& source = modules[i];
				const auto mapped = map_module_type(source.moduleType);
				if (!mapped)
				{
					ZONETOOL_WARNING("vfx \"%s\": module type 0x%X has no JUP mapping and is skipped", owner.data(), source.moduleType);
					continue;
				}

				const auto size = jup_module_size(*mapped);
				if (!size)
				{
					ZONETOOL_WARNING("vfx \"%s\": JUP module type 0x%X has no layout and is skipped", owner.data(), *mapped);
					continue;
				}

				const auto data = allocator.allocate_array<std::uint8_t>(size);
				const auto copy_size = std::min<std::size_t>(size, sizeof(source.moduleData));
				std::memcpy(data, &source.moduleData, copy_size);

				if (source.moduleType == 0x1C)
				{
					std::memset(data + 0x40, 0, 0x40);
					std::memcpy(data + 0x40, reinterpret_cast<const std::uint8_t*>(&source.moduleData) + 0x50, 0x30);
				}

				patch_module_data(source.moduleType, draw_class, data);

				target::ParticleModuleDef dst{};
				dst.moduleData = data;
				dst.unknown8 = source.unknown8;
				dst.numUnknown8 = source.numUnknown8;
				dst.moduleType = *mapped;
				converted.push_back(dst);
			}

			if (converted.empty())
			{
				return nullptr;
			}

			out_count = static_cast<int>(converted.size());
			const auto result = allocator.allocate_array<target::ParticleModuleDef>(converted.size());
			std::memcpy(result, converted.data(), converted.size() * sizeof(target::ParticleModuleDef));
			return result;
		}

		target::ParticleStateDef* convert_states(const ParticleStateDef* states, const int count, const std::uint8_t draw_class,
			const std::string& owner, utils::memory::allocator& allocator)
		{
			if (!states || count <= 0)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::ParticleStateDef>(count);
			for (auto i = 0; i < count; i++)
			{
				const auto& source = states[i];
				auto& dst = result[i];
				const auto element_type = map_element_type(source.elementType);
				if (!element_type)
				{
					ZONETOOL_WARNING("vfx \"%s\": element type %u has no JUP mapping", owner.data(), source.elementType);
				}
				dst.elementType = element_type.value_or(source.elementType);
				dst.flags = map_state_flags(source.flags, source.elementType);
				std::memcpy(dst.pad, source.pad, sizeof(dst.pad));

				if (source.moduleGroupDefs)
				{
					const auto groups = allocator.allocate_array<target::ParticleModuleGroupDef>(3);
					for (auto j = 0; j < 3; j++)
					{
						groups[j].moduleDefs = convert_modules(source.moduleGroupDefs[j].moduleDefs,
							source.moduleGroupDefs[j].numModules, groups[j].numModules, draw_class, owner, allocator);
					}
					dst.moduleGroupDefs = groups;
				}
			}

			return result;
		}

		target::ParticleEmitterDef* convert_emitters(const ParticleEmitterDef* emitters, const int count, const std::string& owner,
			utils::memory::allocator& allocator)
		{
			if (!emitters || count <= 0)
			{
				return nullptr;
			}

			static_assert(offsetof(target::ParticleEmitterDef, unknown98) == offsetof(ParticleEmitterDef, unknown98));

			const auto result = allocator.allocate_array<target::ParticleEmitterDef>(count);
			for (auto i = 0; i < count; i++)
			{
				std::memcpy(&result[i], &emitters[i], offsetof(ParticleEmitterDef, unknownA0));
				result[i].drawClass = map_draw_class(emitters[i].drawClass);
				result[i].unknownB0 = -1.0f;
				result[i].stateDefs = convert_states(emitters[i].stateDefs, emitters[i].numStates, result[i].drawClass, owner, allocator);
			}

			return result;
		}

		target::ParticleSystemDef* convert(ParticleSystemDef* asset, utils::memory::allocator& allocator)
		{
			const auto owner = xhash_name(asset->name);
			const auto result = allocator.allocate<target::ParticleSystemDef>();
			result->name.value = asset->name.value;
			result->emitterDefs = convert_emitters(asset->emitterDefs, asset->numEmitters, owner, allocator);
			result->version = asset->version;
			result->numEmitters = asset->numEmitters;
			std::memcpy(result->unknown18, &asset->flags, sizeof(result->unknown18));
			result->sunDistance = asset->sunDistance;
			result->preRollMSec = asset->preRollMSec;
			result->unknown38 = asset->unknown3C;
			result->numScriptStrings = asset->numScriptStrings;
			result->scriptStrings = asset->scriptStrings;
			std::memcpy(result->unknown48, asset->unknown48, sizeof(result->unknown48));
			static_assert(sizeof(target::ParticleSystemGraph) == sizeof(ParticleSystemGraph));
			std::memcpy(&result->graph, &asset->graph, sizeof(result->graph));
			return result;
		}
	}

	void dump(ParticleSystemDef* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::vfx::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_VFX), target::get_asset_name(target::ASSET_TYPE_VFX, converted));
	}
}
