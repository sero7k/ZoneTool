#include <std_include.hpp>
#include "netconststrings.hpp"

#include "io/json_reflect.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_net_const_strings(Walk walk, NetConstStrings& asset)
		{
			if (asset.listType == 1)
			{
				walk.array(asset.hashList, asset.entryCount, 7);
			}
			else if (!asset.listType)
			{
				if (const auto strings = walk.array(asset.stringList, asset.entryCount, 7))
				{
					for (auto i = 0u; i < asset.entryCount; i++)
					{
						walk.string(strings[i]);
					}
				}
			}
		}

		constexpr auto net_const_strings_fields = glz::tuple
		{
			&NetConstStrings::stringType,
			&NetConstStrings::sourceType,
			&NetConstStrings::listType,
			&NetConstStrings::unknownE,
			&NetConstStrings::flags,
			&NetConstStrings::unknown18,
		};
	}

	NetConstStrings* net_const_strings::parse(const std::string& name, zone_memory* mem)
	{
		filesystem::file file("netconststrings\\"s + name + ".json"s);
		if (!file.exists())
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing netconststrings \"%s\"...", name.data());

		file.open("rb");
		const auto bytes = file.read_bytes(file.size());
		file.close();

		auto data = json::parse(bytes);
		auto* asset = mem->allocate<NetConstStrings>();
		asset->name = xhash_from_name(name);
		json_reflect::read<net_const_strings_fields>(data, *asset, mem);
		if (asset->listType)
		{
			json_reflect::read_array(data["hashList"], asset->hashList, asset->entryCount, mem);
		}
		else
		{
			json_reflect::read_array(data["stringList"], asset->stringList, asset->entryCount, mem);
		}

		return asset;
	}

	void net_const_strings::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<NetConstStrings>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	std::string net_const_strings::name()
	{
		return this->name_;
	}

	std::int32_t net_const_strings::type()
	{
		return ASSET_TYPE_NET_CONST_STRINGS;
	}

	void net_const_strings::read(zone_reader& reader, NetConstStrings* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_net_const_strings(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void net_const_strings::write(zone_base* zone, zone_buffer* buf)
	{
		auto* dest = buf->write(this->asset_);
		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_net_const_strings(content_walk{}, *dest);
		walk_net_const_strings(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void net_const_strings::dump(NetConstStrings* asset)
	{
		auto file = filesystem::file("netconststrings\\"s + xhash_name(asset->name) + ".json"s);
		file.open("wb");

		ordered_json data;
		json_reflect::write<net_const_strings_fields>(data, *asset);
		if (asset->listType)
		{
			json_reflect::write_array(data["hashList"], asset->hashList, asset->entryCount);
		}
		else
		{
			json_reflect::write_array(data["stringList"], asset->stringList, asset->entryCount);
		}

		file.write(data.dump(4));
		file.close();
	}
}
