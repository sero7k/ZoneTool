#include <std_include.hpp>

#include <game.hpp>
#include <xfile/oodle.hpp>

namespace zonetool::t8
{
	void dump_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path, const converter* converter);
	void verify_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path);
	std::string list_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path);
	std::string inspect_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path);

	namespace
	{
		std::unique_ptr<game_files::source> open_files(const std::filesystem::path& game_path)
		{
			xfile::oodle::load(game_path);
			if (std::filesystem::is_directory(game_path / "zone") || !std::filesystem::is_directory(game_path / "Data"))
			{
				return game_files::open_folder(game_path / "zone");
			}

			return game_files::open_casc(game_path);
		}
	}

	const game& definition()
	{
		static constexpr std::array<std::string_view, 1> binaries{"BlackOps4.exe"};
		static const game t8
		{
			.name = "t8",
			.display_name = "Call of Duty: Black Ops 4",
			.binaries = binaries,
			.open_files = open_files,
			.format =
			{
				.container = xfile::container::t8,
				.unsigned_magic = "TAff0000",
				.version = 0x27F,
				.block_count = 9,
			},
			.dump_zone = dump_zone,
			.verify_zone = verify_zone,
			.list_zone = list_zone,
			.inspect_zone = inspect_zone,
		};

		return t8;
	}
}
