#include <std_include.hpp>
#include "materialsfxtable.hpp"

namespace zonetool::sat
{
	namespace
	{
		enum class node_field_kind
		{
			none,
			asset,
			keyed_string,
			script_string,
			array,
			children,
		};

		struct node_field
		{
			node_field_kind kind;
			std::uint16_t offset;
			std::uint16_t count_offset;
			XAssetType asset_type;
			std::uint8_t stride;
			std::uint8_t alignment;
		};

		struct node_layout
		{
			std::array<node_field, 10> fields;
		};

		using enum node_field_kind;

		constexpr node_field param_at(const std::uint16_t offset)
		{
			return {asset, offset, 0, ASSET_TYPE_XANIMPARAMMODIFIER};
		}

		constexpr node_field asset_at(const std::uint16_t offset, const XAssetType type)
		{
			return {asset, offset, 0, type};
		}

		constexpr node_field string_at(const std::uint16_t offset)
		{
			return {keyed_string, offset};
		}

		constexpr node_field script_string_at(const std::uint16_t offset)
		{
			return {script_string, offset};
		}

		constexpr node_field array_at(const std::uint16_t offset, const std::uint16_t count_offset, const std::uint8_t stride, const std::uint8_t alignment)
		{
			return {array, offset, count_offset, ASSET_TYPE_COUNT, stride, alignment};
		}

		constexpr node_field children_at(const std::uint16_t offset, const std::uint16_t count_offset, const std::uint8_t stride = 0x28)
		{
			return {children, offset, count_offset, ASSET_TYPE_COUNT, stride, 7};
		}

		node_layout get_xanim_node_layout(const unsigned int type)
		{
			switch (type)
			{
			case 1: return {{param_at(0x10), param_at(0x28), param_at(0x50), param_at(0x68), param_at(0x80), param_at(0x98), param_at(0xB0), param_at(0xC8), children_at(0xF0, 0xE8)}};
			case 2: return {{param_at(0x10), param_at(0x28), param_at(0x98), children_at(0xC8, 0xC0)}};
			case 4: case 13: return {{children_at(0x28, 0x20)}};
			case 5: return {{param_at(0x28)}};
			case 6: return {{children_at(0x8, 0x0)}};
			case 7: return {{param_at(0x18), param_at(0x30), param_at(0x48), array_at(0x58, 0x50, 0x4, 3), children_at(0x68, 0x60, 0x30)}};
			case 8: return {{param_at(0x20), param_at(0x38), param_at(0x50), param_at(0x60), array_at(0x70, 0x68, 0x4, 3), array_at(0x80, 0x78, 0x4, 3), children_at(0x90, 0x88, 0x30), array_at(0xA0, 0x98, 0xC, 3)}};
			case 9: case 59: return {{array_at(0x8, 0x0, 0x8, 7)}};
			case 10: return {{array_at(0x10, 0x8, 0x8, 7)}};
			case 11: return {{children_at(0x30, 0x28)}};
			case 12: return {{children_at(0x18, 0x10)}};
			case 17: return {{asset_at(0x0, ASSET_TYPE_XBONESET), array_at(0x18, 0x10, 0x20, 7)}};
			case 27: return {{asset_at(0x0, ASSET_TYPE_IKPARAMETERS)}};
			case 29: return {{children_at(0xA8, 0xA0)}};
			case 37: return {{asset_at(0x0, ASSET_TYPE_MOTIONMATCHINGSET), asset_at(0x38, ASSET_TYPE_XANIMCURVE), string_at(0x40)}};
			case 38: return {{children_at(0x80, 0x7C)}};
			case 39: return {{array_at(0x8, 0x0, 0x8, 7), children_at(0x40, 0x38)}};
			case 41: return {{asset_at(0x0, ASSET_TYPE_SKELETONCONSTRAINTS), array_at(0x48, 0x40, 0x8, 7)}};
			case 44: case 45: return {{asset_at(0x18, ASSET_TYPE_XANIMCURVE), string_at(0x20), children_at(0x40, 0x38)}};
			case 46: return {{param_at(0x8), children_at(0x40, 0x38)}};
			case 47: return {{param_at(0x18), param_at(0x30), param_at(0x48), children_at(0x68, 0x60)}};
			case 49: return {{param_at(0x10), asset_at(0x48, ASSET_TYPE_XANIMCURVE), string_at(0x50), script_string_at(0x58), children_at(0x60, 0x5C)}};
			case 50: return {{param_at(0x10), asset_at(0x20, ASSET_TYPE_XANIMCURVE), string_at(0x28), script_string_at(0x30), children_at(0x38, 0x34)}};
			case 54: return {{asset_at(0x0, ASSET_TYPE_HYPERPOSE)}};
			case 57: return {{asset_at(0x0, ASSET_TYPE_XBONESET)}};
			default: return {};
			}
		}

		template <typename Walk>
		void walk_xanim_node_field(Walk& walk, std::uint8_t* data, const node_field& field)
		{
			auto* const address = data + field.offset;
			const auto count = *reinterpret_cast<unsigned int*>(data + field.count_offset);

			switch (field.kind)
			{
			case asset:
				walk.asset(field.asset_type, *reinterpret_cast<void**>(address));
				break;
			case keyed_string:
				walk.string(*reinterpret_cast<const char**>(address));
				break;
			case script_string:
				walk.script_string(*reinterpret_cast<scr_string_t*>(address));
				break;
			case array:
				walk_bytes(walk, *reinterpret_cast<std::uint8_t**>(address), count * field.stride, field.alignment);
				break;
			case children:
				if (const auto entries = walk_bytes(walk, *reinterpret_cast<std::uint8_t**>(address), count * field.stride, 7))
				{
					const auto anim_offset = field.stride == 0x30 ? 0x10 : 0x8;
					for (auto i = 0u; i < count; i++)
					{
						auto* const entry = entries + i * field.stride;
						walk.asset(ASSET_TYPE_XANIMPARTS, *reinterpret_cast<XAnimParts**>(entry + anim_offset));
						walk.asset(ASSET_TYPE_XANIMNODE, *reinterpret_cast<XAnimNode**>(entry + anim_offset + 0x10));
					}
				}
				break;
			default:
				break;
			}
		}
	}

	template <typename Walk>
	void material_sfx_table::walk(Walk walk, MaterialSfxTable& asset)
	{
		walk.array(asset.unknown210, 1, 7);
	}

	template <typename Walk>
	void foliage_sfx_table::walk(Walk, FoliageSfxTable&)
	{
	}

	template <typename Walk>
	void footstep_sfx_table::walk(Walk walk, FootstepSfxTable& asset)
	{
		for (auto& field : asset.entries)
		{
			if (const auto entry = walk.array(field, 1, 7))
			{
				for (auto& set_field : entry->sets)
				{
					if (const auto set = walk.array(set_field, 1, 7))
					{
						for (auto& table : set->tables)
						{
							walk.asset(ASSET_TYPE_MATERIALSFXTABLE, table);
						}
					}
				}
			}
		}
	}

	template <typename Walk>
	void hand_plant_sfx_table::walk(Walk walk, HandPlantSfxTable& asset)
	{
		for (auto& table : asset.tables)
		{
			walk.asset(ASSET_TYPE_MATERIALSFXTABLE, table);
		}
	}

	template <typename Walk>
	void ai_impact_vfx_table::walk(Walk walk, AIImpactVfxTable& asset)
	{
		for (auto& effect : asset.effects)
		{
			walk.asset(ASSET_TYPE_VFX, effect);
		}

		if (const auto entries = walk.array(asset.entries, asset.numEntries, 7))
		{
			for (auto i = 0u; i < asset.numEntries; i++)
			{
				for (auto& effect : entries[i].effects)
				{
					walk.asset(ASSET_TYPE_VFX, effect);
				}
			}
		}
	}

	template <typename Walk>
	void xanim_node::walk(Walk walk, XAnimNode& asset)
	{
		walk.asset(ASSET_TYPE_XBONESET, asset.boneSet);

		const auto& layout = get_xanim_node_layout(asset.type);
		for (const auto& field : layout.fields)
		{
			walk_xanim_node_field(walk, asset.data, field);
		}
	}

	template class walked_asset<material_sfx_table, MaterialSfxTable, ASSET_TYPE_MATERIALSFXTABLE>;
	template class walked_asset<foliage_sfx_table, FoliageSfxTable, ASSET_TYPE_FOLIAGESFXTABLE>;
	template class walked_asset<footstep_sfx_table, FootstepSfxTable, ASSET_TYPE_FOOTSTEPSFXTABLE>;
	template class walked_asset<hand_plant_sfx_table, HandPlantSfxTable, ASSET_TYPE_HANDPLANTSFXTABLE>;
	template class walked_asset<ai_impact_vfx_table, AIImpactVfxTable, ASSET_TYPE_AIIMPACTVFXTABLE>;
	template class walked_asset<xanim_node, XAnimNode, ASSET_TYPE_XANIMNODE>;
}
