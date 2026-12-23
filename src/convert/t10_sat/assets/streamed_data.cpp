#include <std_include.hpp>
#include "streamed_data.hpp"

#include <sat/xpak.hpp>
#include <t10/xpak.hpp>

#include <formats/xpak.hpp>
#include <io/game_files.hpp>
#include <utils/io.hpp>

namespace zonetool::t10::converter::sat::streamed_data
{
	namespace
	{
		std::string get_entry_path(const std::uint64_t key)
		{
			return filesystem::get_dump_path() + zonetool::xpak::get_entry_name(key);
		}

		void write_entry(const std::uint64_t key, const std::string_view data)
		{
			const auto path = get_entry_path(key);
			if (!std::filesystem::exists(path) && !utils::io::write_file(path, std::string(data)))
			{
				ZONETOOL_WARNING("Cannot write \"%s\"", path.data());
			}
		}

		std::optional<std::string> read_target(const std::uint64_t key)
		{
			if (sat_folder().empty())
			{
				return {};
			}

			static auto target_files = target::definition().open_files(sat_folder());
			auto source_files = game_files::exchange(std::move(target_files));
			const auto _ = gsl::finally([&source_files] { target_files = game_files::exchange(std::move(source_files)); });
			return target::xpak::read(key);
		}
	}

	std::optional<std::string> read(const std::uint64_t key)
	{
		if (!key)
		{
			return {};
		}

		auto data = xpak::read(key);
		if (!data)
		{
			data = read_target(key);
		}

		if (!data)
		{
			ZONETOOL_WARNING("stream %016llX is not in the xpak files", key);
		}
		return data;
	}

	std::uint64_t dump(const std::string_view data)
	{
		const auto key = zonetool::xpak::make_key(data);
		write_entry(key, data);
		return key;
	}

	bool dump_entry(const std::uint64_t key)
	{
		if (std::filesystem::exists(get_entry_path(key)))
		{
			return true;
		}

		const auto data = read(key);
		if (data)
		{
			write_entry(key, *data);
		}

		return data.has_value();
	}

	bool dump_blob(const DataBlob& blob)
	{
		return blob.flags & DATA_BLOB_RESIDENT || dump_entry(blob.size | static_cast<std::uint64_t>(blob.flags) << 32);
	}
}
