#include <std_include.hpp>

#include "../include.hpp"
#include "streamed_data.hpp"

#include <game.hpp>
#include <iw9/xpak.hpp>
#include <jup/xpak.hpp>

#include <formats/xpak.hpp>
#include <io/game_files.hpp>
#include <utils/io.hpp>

namespace zonetool::jup
{
	const game& definition();
}

namespace zonetool::iw9::converter::jup::streamed_data
{
	namespace
	{
		std::optional<std::string> read_jup(const std::uint64_t key)
		{
			if (jup_folder().empty())
			{
				return {};
			}

			static auto jup_files = zonetool::jup::definition().open_files(jup_folder());
			auto source_files = game_files::exchange(std::move(jup_files));
			const auto _ = gsl::finally([&source_files] { jup_files = game_files::exchange(std::move(source_files)); });
			return zonetool::jup::xpak::read(key);
		}
	}

	std::optional<std::string> read(const std::uint64_t key)
	{
		auto data = zonetool::iw9::xpak::read(key);
		return data ? data : read_jup(key);
	}

	void dump(const std::uint64_t key, const std::string_view data)
	{
		const auto path = filesystem::get_dump_path() + zonetool::xpak::get_entry_name(key);
		if (std::filesystem::exists(path) && std::filesystem::file_size(path) == data.size())
		{
			return;
		}

		if (!utils::io::write_file(path, std::string(data)))
		{
			ZONETOOL_WARNING("Cannot write \"%s\"", path.data());
		}
	}

	bool dump_entry(const std::uint64_t key, const std::string& owner)
	{
		const auto data = read(key);
		if (!data)
		{
			ZONETOOL_WARNING("%s: the streamed data %016llX is not found", owner.data(), key);
			return false;
		}

		dump(key, *data);
		return true;
	}
}
