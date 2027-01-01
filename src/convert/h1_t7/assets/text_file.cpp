#include <std_include.hpp>
#include "text_file.hpp"

#include <utils/compression.hpp>

namespace zonetool::h1::converter::t7::text_file
{
	std::string read_rawfile(const std::string& name)
	{
		const auto* source = static_cast<const RawFile*>(db_find_asset(ASSET_TYPE_RAWFILE, name.data()));
		if (!source || !source->buffer)
		{
			return {};
		}

		return source->compressedLen > 0 ? utils::compression::zlib::decompress({source->buffer, static_cast<std::size_t>(source->compressedLen)})
			: std::string(source->buffer, source->len);
	}

	std::map<std::string, std::string> read_table(const std::string& name)
	{
		std::map<std::string, std::string> result;
		const auto* source = static_cast<const StringTable*>(db_find_asset(ASSET_TYPE_STRINGTABLE, name.data()));
		if (!source || !source->values || source->columnCount < 2)
		{
			return result;
		}

		for (auto row = 0; row < source->rowCount; row++)
		{
			const auto* cells = source->values + static_cast<std::size_t>(row) * source->columnCount;
			if (cells[0].string && cells[1].string)
			{
				result.emplace(cells[0].string, cells[1].string);
			}
		}

		return result;
	}
}
