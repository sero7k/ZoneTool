#include <std_include.hpp>

#include <game.hpp>
#include <xfile/oodle.hpp>

namespace zonetool::jup
{
	void dump_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path, const converter* converter);
	void dump_asset(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path, const std::string& type,
		const std::string& name, const converter* converter);
	void verify_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path);
	std::string list_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path);
	void build_zone(const std::filesystem::path& zone_folder, const std::string& name);

	namespace
	{
		class game_folder_source final : public game_files::source
		{
		public:
			explicit game_folder_source(const std::filesystem::path& game_path)
				: game_path_(game_path)
				, root_(game_files::open_folder(game_path))
			{
			}

			std::string description() const override
			{
				return this->root_->description();
			}

			std::vector<std::string> list(const std::string_view extension) const override
			{
				std::vector<std::string> names;
				for (const auto& entry : std::filesystem::directory_iterator(this->game_path_))
				{
					if (entry.is_regular_file() && entry.path().extension() == extension)
					{
						names.emplace_back(entry.path().filename().string());
					}
				}

				for (const auto* folder : {"cod23", "zone", "xpak_cache"})
				{
					for (const auto& name : game_files::open_folder(this->game_path_ / folder)->list(extension))
					{
						names.emplace_back((std::filesystem::path(folder) / name).string());
					}
				}

				if (extension == ".xpak")
				{
					this->list_usermaps(extension, names);
				}

				return names;
			}

			bool exists(const std::string& name) const override
			{
				return this->root_->exists(name);
			}

			std::filesystem::path path(const std::string& name) const override
			{
				return this->root_->path(name);
			}

			bool read(const std::string& name, std::string& data) const override
			{
				return this->root_->read(name, data);
			}

			bool read(const std::string& name, const std::uint64_t offset, const std::size_t size, void* buffer) const override
			{
				return this->root_->read(name, offset, size, buffer);
			}

		private:
			void list_usermaps(const std::string_view extension, std::vector<std::string>& names) const
			{
				std::error_code error;
				for (const auto& entry : std::filesystem::directory_iterator(this->game_path_ / "usermaps", error))
				{
					if (!entry.is_directory())
					{
						continue;
					}

					for (const auto& name : game_files::open_folder(entry.path())->list(extension))
					{
						names.emplace_back((std::filesystem::path("usermaps") / entry.path().filename() / name).string());
					}
				}
			}

			std::filesystem::path game_path_;
			std::unique_ptr<game_files::source> root_;
		};

		std::unique_ptr<game_files::source> open_files(const std::filesystem::path& game_path)
		{
			xfile::oodle::load(game_path);
			return std::make_unique<game_folder_source>(game_path);
		}
	}

	const game& definition()
	{
		static constexpr std::array<std::string_view, 1> binaries{"cod23-cod.exe"};
		static const game jup
		{
			.name = "jup",
			.display_name = "Call of Duty: Modern Warfare III (2023)",
			.binaries = binaries,
			.open_files = open_files,
			.format =
			{
				.container = xfile::container::jup,
				.unsigned_magic = "IWffc100",
				.signed_magic = "IWffa100",
				.version = 0x18,
				.block_count = 16,
			},
			.dump_zone = dump_zone,
			.dump_asset = dump_asset,
			.verify_zone = verify_zone,
			.list_zone = list_zone,
			.build_zone = build_zone,
		};

		return jup;
	}
}
