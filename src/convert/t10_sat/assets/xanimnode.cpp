#include <std_include.hpp>
#include "xanimnode.hpp"

namespace zonetool::t10::converter::sat::xanimnode
{
	namespace
	{
		std::size_t get_inserted_offset(const unsigned int type)
		{
			switch (type)
			{
			case 7: return 0x50;
			case 8: return 0x68;
			default: return sizeof(XAnimNode::data);
			}
		}

		std::size_t get_inserted_size(const unsigned int type)
		{
			switch (type)
			{
			case 7: return 0x10;
			case 8: return 0x20;
			default: return 0;
			}
		}
	}

	void dump(XAnimNode* asset)
	{
		target::XAnimNode result{};
		copy_field(result.name, asset->name);
		result.type = asset->type;
		std::copy_n(asset->unknownC, 8, &result.unknownC[4]);

		const auto offset = get_inserted_offset(asset->type);
		const auto size = get_inserted_size(asset->type);
		const auto data = std::span(asset->data);
		std::ranges::copy(data.first(offset), result.data);
		std::ranges::copy(data.subspan(offset, data.size() - offset - size), result.data + offset + size);

		dump_target<target::xanim_node>(target::ASSET_TYPE_XANIMNODE, &result);
	}
}
