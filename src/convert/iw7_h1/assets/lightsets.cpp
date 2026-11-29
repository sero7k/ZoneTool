#include <std_include.hpp>
#include "../include.hpp"
#include "lightsets.hpp"

#include <h1/assets/stringtable.hpp>

#include <utils/compression.hpp>
#include <utils/string.hpp>

namespace zonetool::iw7
{
	namespace converter::h1
	{
		namespace lightsets
		{
			namespace
			{
				const std::pair<const char*, const char*> tone_curve_keys[] =
				{
					{"tonemapAutoExposureAdjust", "tonemapautoexposureadjust"},
					{"tonemapExposureAdjust", "tonemapexposureadjust"},
					{"tonemapWhitePoint", "tonemapwhite"},
					{"tonemapShoulder", "tonemapshoulder"},
					{"tonemapCrossover", "tonemapcrossover"},
					{"tonemapToe", "tonemaptoe"},
					{"tonemapBlackPoint", "tonemapblack"},
				};

				std::string read_rawfile(const RawFile* asset)
				{
					if (!asset->buffer)
					{
						return {};
					}

					if (asset->compressedLen > 0)
					{
						return utils::compression::zlib::decompress(std::string(asset->buffer, static_cast<std::size_t>(asset->compressedLen)));
					}

					return std::string(asset->buffer, static_cast<std::size_t>(std::max(asset->len, 0)));
				}

				std::unordered_map<std::string, std::string> read_vision(const std::string& text)
				{
					static const std::regex line_regex(R"(^\s*(\w+)\s+"?\s*([^"\s]+))");

					std::unordered_map<std::string, std::string> values;
					for (const auto& line : utils::string::split(text, '\n'))
					{
						std::smatch match;
						if (std::regex_search(line, match, line_regex))
						{
							values.emplace(utils::string::to_lower(match[1].str()), match[2].str());
						}
					}

					return values;
				}

				std::optional<float> find_number(const std::unordered_map<std::string, std::string>& values, const char* key)
				{
					const auto iter = values.find(utils::string::to_lower(key));
					if (iter == values.end())
					{
						return {};
					}

					char* end = nullptr;
					const auto value = std::strtof(iter->second.data(), &end);
					if (end == iter->second.data() || !std::isfinite(value))
					{
						return {};
					}

					return value;
				}

				std::string format_number(const float value)
				{
					return utils::string::va("%g", value);
				}
			}

			void dump(const std::string& map)
			{
				const auto vision_name = "vision/" + map + ".vision";
				const auto* vision = zonetool::iw7::db_find_x_asset_header_safe(zonetool::iw7::ASSET_TYPE_RAWFILE, vision_name).rawfile;
				std::unordered_map<std::string, std::string> values;
				try
				{
					if (vision)
					{
						values = read_vision(read_rawfile(vision));
					}
				}
				catch (const std::exception& e)
				{
					ZONETOOL_WARNING("lightsets: %s could not be read: %s", vision_name.data(), e.what());
				}

				if (values.empty())
				{
					ZONETOOL_WARNING("lightsets: \"%s\" has no readable %s, the tone curve keeps the H1 defaults", map.data(), vision_name.data());
				}

				std::vector<std::pair<std::string, std::string>> rows =
				{
					{"tonemap", "2"},
					{"tonemapauto", "1"},
					{"tonemapblend", "1"},
					{"tonemaplockautoexposureadjust", "1"},
				};

				const auto mode = find_number(values, "tonemapMode");
				if (mode.has_value() && mode.value() != 2.0f)
				{
					ZONETOOL_WARNING("lightsets: \"%s\" tonemapMode is %g, written as H1 filmic (2)", map.data(), mode.value());
				}

				const auto auto_exposure = find_number(values, "tonemapAuto");
				if (auto_exposure.has_value() && auto_exposure.value() == 0.0f)
				{
					ZONETOOL_WARNING("lightsets: \"%s\" has a fixed IW7 exposure, written as H1 automatic exposure", map.data());
				}

				const auto max_exposure = find_number(values, "tonemapMaxExposure");
				if (max_exposure.has_value() && max_exposure.value() > -5.0f)
				{
					ZONETOOL_WARNING("lightsets: \"%s\" IW7 tonemapMaxExposure %g is not converted", map.data(), max_exposure.value());
				}

				for (const auto& [source, target] : tone_curve_keys)
				{
					const auto value = find_number(values, source);
					if (!value.has_value())
					{
						continue;
					}

					rows.emplace_back(target, format_number(value.value()));
					rows.emplace_back(std::string(target) + "_time", "0");
				}

				utils::memory::allocator allocator;
				const auto table = allocator.allocate<zonetool::h1::StringTable>();
				table->name = allocator.duplicate_string(utils::string::va("maps/createart/%s_lightsets_hdr.csv", map.data()));
				table->columnCount = 2;
				table->rowCount = static_cast<int>(rows.size()) + 1;
				table->values = allocator.allocate_array<zonetool::h1::StringTableCell>(table->columnCount * table->rowCount);

				const auto set_cell = [&](const int row, const int column, const std::string& value)
				{
					auto& cell = table->values[row * table->columnCount + column];
					cell.string = allocator.duplicate_string(value);
					cell.hash = string_table_hash(cell.string);
				};

				set_cell(0, 0, "name");
				set_cell(0, 1, map);
				for (auto i = 0u; i < rows.size(); i++)
				{
					set_cell(static_cast<int>(i) + 1, 0, rows[i].first);
					set_cell(static_cast<int>(i) + 1, 1, rows[i].second);
				}

				zonetool::h1::string_table::dump(table);

				std::string summary;
				for (const auto& [key, value] : rows)
				{
					if (!key.ends_with("_time"))
					{
						summary += utils::string::va(" %s=%s", key.data(), value.data());
					}
				}
				ZONETOOL_INFO("lightsets: %s written from %s:%s", table->name, vision ? vision_name.data() : "defaults", summary.data());
			}
		}
	}
}
