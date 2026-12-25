#include "tome.hpp"
#include "../win_include.hpp"
#include "../cryptography.hpp"
#include "../flags.hpp"

#include <algorithm>
#include <bit>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <nmmintrin.h>
#include <numeric>

namespace utils::umbra
{
	namespace
	{
		// Shared prefix of tome versions 0x12 and 0x14. Every pointer is a byte offset from the tome start, 0 is null.
		struct tome_header
		{
			std::uint32_t m_versionMagic;
			std::uint32_t m_crc32;
			std::uint32_t m_size;
			float m_lodBaseDistance;
			std::uint32_t m_flags;
			float m_treeMin[3];
			float m_treeMax[3];
			std::uint32_t m_tileTree_nodeCount_mapWidth;
			std::uint32_t m_tileTree_treeData;
			std::uint32_t m_tileTree_map;
			std::uint32_t m_tileTree_numSplitValues;
			std::uint32_t m_tileTree_splitValues;
			std::int32_t m_numObjects;
			std::uint32_t m_objBounds;
			std::uint32_t m_objDistances;
			std::uint32_t m_userIDStarts;
			std::uint32_t m_userIDs;
			std::uint32_t m_listWidths;
			std::uint32_t m_objectLists;
			std::int32_t m_objectListSize;
			std::uint32_t m_clusterLists;
			std::int32_t m_clusterListSize;
			std::int32_t m_numGates;
			std::uint32_t m_gateIndexMap;
			std::uint32_t m_gateVertices;
			std::int32_t m_numGateVertices;
			std::uint32_t m_gateIndices;
			std::int32_t m_numClusters;
			std::uint32_t m_clusters;
			std::uint32_t m_clusterPortals;
			std::uint32_t m_cellStarts;
			std::int32_t m_numLeafTiles;
			std::int32_t m_numTiles;
			std::int32_t m_bitsPerSlotPath;
			std::uint32_t m_slotPaths;
			std::uint32_t m_tileLodLevels;
			std::uint32_t m_tiles;
			std::uint32_t m_tileMatchingData;
			std::uint32_t m_matchingTrees;
			std::int32_t m_numMatchingTrees;
			std::int32_t m_numTomes;
			std::uint32_t m_tomeClusterStarts;
			std::uint32_t m_tomeClusterPortalStarts;
			char m_computationString[128];
			std::uint32_t m_objectDepthmaps;
			std::uint32_t m_depthmapFaces;
			std::uint32_t m_depthmapPalettes;
			std::int32_t m_numFaces;
		};
		static_assert(sizeof(tome_header) == 332);

		// Shared prefix of the 0x12 and 0x14 tiles.
		struct tile_header
		{
			float m_treeMin[3];
			float m_treeMax[3];
			std::uint32_t m_viewTree_nodeCount_mapWidth;
			std::uint32_t m_viewTree_treeData;
			std::uint32_t m_viewTree_map;
			std::uint32_t m_viewTree_numSplitValues;
			std::uint32_t m_viewTree_splitValues;
			std::int32_t m_sizeAndFlags;
			float m_portalExpand;
			std::int32_t m_numCellsAndClusters;
			std::uint32_t m_cells;
			std::uint32_t m_portals;
		};
		static_assert(sizeof(tile_header) == 64);

		struct cell_node
		{
			std::uint32_t portalIdx;
			std::uint32_t portalCount;
			std::uint32_t objIdx;
			std::uint32_t objCount;
			std::uint32_t clusterIndex;
			std::uint32_t clusterCount;
			std::uint16_t bounds[6];
		};

		struct object_bounds
		{
			float mins[3];
			float maxs[3];
		};

		constexpr std::uint32_t CELL_NODE_SIZE = sizeof(cell_node);
		static_assert(CELL_NODE_SIZE == 36);
		constexpr std::uint32_t TOME_MAGIC = 0xD6000000;
		constexpr std::uint32_t TOME_VERSION_MIN = 0x12;
		constexpr std::uint32_t TOME_VERSION_MAX = 0x14;

		void write_crc32(std::vector<unsigned char>& data)
		{
			auto crc = 0xFFFFFFFFu;
			for (std::size_t offset = offsetof(tome_header, m_size); offset < data.size(); offset += 4)
			{
				std::uint32_t value;
				std::memcpy(&value, data.data() + offset, 4);
				crc = _mm_crc32_u32(crc, value);
			}
			crc = ~crc;
			std::memcpy(data.data() + offsetof(tome_header, m_crc32), &crc, 4);
		}

		template <typename T>
		std::vector<T> read_array(const std::vector<unsigned char>& data, const std::size_t offset, const std::size_t count)
		{
			std::vector<T> result;
			if (offset + count * sizeof(T) <= data.size())
			{
				result.resize(count);
				std::memcpy(result.data(), data.data() + offset, count * sizeof(T));
			}
			return result;
		}

		template <typename T>
		std::uint32_t append_array(std::vector<unsigned char>& data, const std::vector<T>& values)
		{
			const auto offset = data.size();
			data.resize((offset + values.size() * sizeof(T) + 15) & ~static_cast<std::size_t>(15));
			std::memcpy(data.data() + offset, values.data(), values.size() * sizeof(T));
			return static_cast<std::uint32_t>(offset);
		}

		using object_range = std::pair<std::uint32_t, std::uint32_t>; // first object, count

		class object_list_builder
		{
		public:
			object_list_builder(const std::vector<unsigned char>& data, const tome_header& header)
				: index_bits_(header.m_listWidths & 31)
				, count_bits_((header.m_listWidths >> 5) & 31)
				, added_object_(static_cast<std::uint32_t>(header.m_numObjects))
			{
				const auto bits = static_cast<std::size_t>(header.m_objectListSize) * (this->index_bits_ + this->count_bits_);
				this->source_ = read_array<std::uint32_t>(data, header.m_objectLists, (bits + 31) / 32);
			}

			bool add(cell_node& cell)
			{
				const auto [entry, is_new] = this->starts_.try_emplace({cell.objIdx, cell.objCount}, static_cast<std::uint32_t>(this->ranges_.size()));
				if (is_new && !this->copy_ranges(cell))
				{
					return false;
				}

				cell.objIdx = entry->second;
				cell.objCount++;
				return true;
			}

			std::uint32_t write(std::vector<unsigned char>& data, tome_header& header) const
			{
				const auto index_bits = std::max(this->index_bits_, static_cast<std::uint32_t>(std::bit_width(this->added_object_)));
				const auto width = index_bits + this->count_bits_;
				std::vector<std::uint32_t> words((this->ranges_.size() * width + 31) / 32);
				for (std::size_t i = 0; i < this->ranges_.size(); i++)
				{
					const auto value = this->ranges_[i].first | (static_cast<std::uint64_t>(this->ranges_[i].second) << index_bits);
					for (std::uint32_t bit = 0; bit < width; bit++)
					{
						const auto position = i * width + bit;
						words[position / 32] |= static_cast<std::uint32_t>((value >> bit) & 1) << (position % 32);
					}
				}

				header.m_listWidths = (header.m_listWidths & ~31u) | index_bits;
				header.m_objectListSize = static_cast<std::int32_t>(this->ranges_.size());
				return append_array(data, words);
			}

		private:
			std::uint32_t index_bits_;
			std::uint32_t count_bits_;
			std::uint32_t added_object_;
			std::vector<std::uint32_t> source_;
			std::vector<object_range> ranges_;
			std::map<object_range, std::uint32_t> starts_;

			std::uint32_t read_bits(const std::size_t position, const std::uint32_t count) const
			{
				std::uint32_t value = 0;
				for (std::uint32_t bit = 0; bit < count; bit++)
				{
					value |= ((this->source_[(position + bit) / 32] >> ((position + bit) % 32)) & 1) << bit;
				}
				return value;
			}

			bool copy_ranges(const cell_node& cell)
			{
				const auto width = this->index_bits_ + this->count_bits_;
				auto position = static_cast<std::size_t>(cell.objIdx) * width;
				for (auto left = cell.objCount; left; position += width)
				{
					if (position + width > this->source_.size() * 32)
					{
						return false;
					}

					const auto first = this->read_bits(position, this->index_bits_);
					const auto count = std::min(this->read_bits(position + this->index_bits_, this->count_bits_), left);
					if (!count || first + count > this->added_object_)
					{
						return false;
					}

					this->ranges_.emplace_back(first, count);
					left -= count;
				}

				this->ranges_.emplace_back(this->added_object_, 1u);
				return true;
			}
		};

		std::string env_string(const char* name)
		{
			char* value = nullptr;
			std::size_t length = 0;
			if (_dupenv_s(&value, &length, name) != 0 || !value)
			{
				return {};
			}

			std::string result(value);
			std::free(value);
			return result;
		}

		float env_float(const char* name, const float fallback)
		{
			const auto value = env_string(name);
			return !value.empty() ? static_cast<float>(std::atof(value.data())) : fallback;
		}

		std::string module_directory()
		{
			HMODULE module = nullptr;
			if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				reinterpret_cast<LPCSTR>(&module_directory), &module))
			{
				return {};
			}

			char path[MAX_PATH]{};
			if (!GetModuleFileNameA(module, path, sizeof(path)))
			{
				return {};
			}

			std::string result = path;
			const auto slash = result.find_last_of("\\/");
			return slash == std::string::npos ? std::string(".") : result.substr(0, slash);
		}

		bool file_exists(const std::string& path)
		{
			const auto attributes = GetFileAttributesA(path.c_str());
			return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
		}

		std::vector<unsigned char> serialize_scene(const tome_input& input)
		{
			std::size_t total = sizeof(scene_header)
				+ input.objects.size() * sizeof(scene_object)
				+ input.view_volumes.size() * sizeof(scene_view_volume)
				+ input.seed_points.size() * sizeof(scene_seed_point);
			for (const auto& model : input.models)
			{
				total += sizeof(scene_model)
					+ model.vertices.size() * sizeof(float)
					+ model.indices.size() * sizeof(std::uint32_t);
			}

			std::vector<unsigned char> out;
			out.reserve(total);
			const auto put = [&out](const void* data, const std::size_t size)
			{
				const auto* bytes = static_cast<const unsigned char*>(data);
				out.insert(out.end(), bytes, bytes + size);
			};

			scene_header header{};
			std::memcpy(header.magic, SCENE_MAGIC, sizeof(SCENE_MAGIC));
			header.version = SCENE_VERSION;
			header.header_size = sizeof(scene_header);
			header.params = input.params;
			header.model_count = static_cast<std::uint32_t>(input.models.size());
			header.object_count = static_cast<std::uint32_t>(input.objects.size());
			header.view_volume_count = static_cast<std::uint32_t>(input.view_volumes.size());
			header.seed_point_count = static_cast<std::uint32_t>(input.seed_points.size());
			put(&header, sizeof(header));

			for (const auto& model : input.models)
			{
				scene_model entry{};
				entry.vertex_count = static_cast<std::uint32_t>(model.vertices.size() / 3);
				entry.triangle_count = static_cast<std::uint32_t>(model.indices.size() / 3);
				put(&entry, sizeof(entry));
				put(model.vertices.data(), entry.vertex_count * 3 * sizeof(float));
				put(model.indices.data(), entry.triangle_count * 3 * sizeof(std::uint32_t));
			}

			for (const auto& object : input.objects)
			{
				scene_object entry{ object.model, object.user_id, object.flags };
				put(&entry, sizeof(entry));
			}

			for (const auto& volume : input.view_volumes)
			{
				put(&volume, sizeof(volume));
			}

			for (const auto& seed : input.seed_points)
			{
				scene_seed_point entry{ { seed[0], seed[1], seed[2] } };
				put(&entry, sizeof(entry));
			}

			return out;
		}

		bool write_bytes(const std::string& path, const unsigned char* data, const std::size_t size)
		{
			std::ofstream file(path, std::ios::binary);
			if (!file)
			{
				return false;
			}
			file.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(size));
			return static_cast<bool>(file);
		}

		std::string umbra_cache_path(const std::vector<unsigned char>& scene_bytes, const std::string& generator)
		{
			const auto local_app_data = env_string("LOCALAPPDATA");
			if (local_app_data.empty())
			{
				return {};
			}

			WIN32_FILE_ATTRIBUTE_DATA attr{};
			std::uint64_t gen_size = 0;
			std::uint64_t gen_mtime = 0;
			if (GetFileAttributesExA(generator.c_str(), GetFileExInfoStandard, &attr))
			{
				gen_size = (static_cast<std::uint64_t>(attr.nFileSizeHigh) << 32) | attr.nFileSizeLow;
				gen_mtime = (static_cast<std::uint64_t>(attr.ftLastWriteTime.dwHighDateTime) << 32)
					| attr.ftLastWriteTime.dwLowDateTime;
			}

			std::string key_buf;
			key_buf.reserve(64 + scene_bytes.size());
			key_buf.append("zt_umbra_v1:");
			key_buf.append(std::to_string(gen_size));
			key_buf.push_back(':');
			key_buf.append(std::to_string(gen_mtime));
			key_buf.push_back(':');
			key_buf.append(reinterpret_cast<const char*>(scene_bytes.data()), scene_bytes.size());

			const auto hash = utils::cryptography::sha256::compute(key_buf, true);
			const auto root = local_app_data + "\\zonetool";
			CreateDirectoryA(root.c_str(), nullptr);
			const auto dir = root + "\\umbra";
			CreateDirectoryA(dir.c_str(), nullptr);
			return dir + "\\" + hash + ".tome";
		}

		bool read_file(const std::string& path, std::vector<unsigned char>& out)
		{
			std::ifstream file(path, std::ios::binary | std::ios::ate);
			if (!file)
			{
				return false;
			}
			const auto size = file.tellg();
			file.seekg(0);
			out.resize(static_cast<std::size_t>(size));
			file.read(reinterpret_cast<char*>(out.data()), size);
			return static_cast<bool>(file);
		}

		void forward_lines(const std::string& path, const log_callback& log)
		{
			std::ifstream file(path);
			std::string line;
			while (std::getline(file, line))
			{
				while (!line.empty() && (line.back() == '\r' || line.back() == '\n'))
				{
					line.pop_back();
				}
				if (!line.empty())
				{
					log(line);
				}
			}
		}

		int run_generator(const std::string& command_line, const std::string& output_path, std::string& error, const log_callback& log)
		{
			SECURITY_ATTRIBUTES inheritable{};
			inheritable.nLength = sizeof(inheritable);
			inheritable.bInheritHandle = TRUE;

			HANDLE output = CreateFileA(output_path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inheritable,
				CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (output == INVALID_HANDLE_VALUE)
			{
				error = "cannot create \"" + output_path + "\"";
				return -1;
			}

			STARTUPINFOA startup{};
			startup.cb = sizeof(startup);
			startup.dwFlags = STARTF_USESTDHANDLES;
			startup.hStdOutput = output;
			startup.hStdError = output;
			startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

			PROCESS_INFORMATION process{};
			std::vector<char> mutable_command(command_line.begin(), command_line.end());
			mutable_command.push_back(0);

			const auto started = CreateProcessA(nullptr, mutable_command.data(), nullptr, nullptr, TRUE,
				CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process);
			CloseHandle(output);
			if (!started)
			{
				error = "CreateProcess failed with " + std::to_string(GetLastError()) + " for: " + command_line;
				return -1;
			}

			constexpr DWORD heartbeat_ms = 60000;
			auto minutes = 0;
			while (WaitForSingleObject(process.hProcess, heartbeat_ms) == WAIT_TIMEOUT)
			{
				log("still generating, " + std::to_string(++minutes) + " min elapsed");
			}
			DWORD exit_code = static_cast<DWORD>(-1);
			GetExitCodeProcess(process.hProcess, &exit_code);
			CloseHandle(process.hThread);
			CloseHandle(process.hProcess);
			return static_cast<int>(exit_code);
		}
	}

	scene_params tome_input::default_params()
	{
		scene_params params{};
		params.smallest_occluder = env_float("ZT_UMBRA_SMALLEST_OCCLUDER", 128.0f);
		params.smallest_hole = env_float("ZT_UMBRA_SMALLEST_HOLE", 4.0f);
		params.backface_limit = env_float("ZT_UMBRA_BACKFACE_LIMIT", 100.0f);
		params.cluster_size = 0.0f;
		params.object_group_cost = 0.0f;
		params.minimum_accurate_distance = env_float("ZT_UMBRA_ACCURATE_DISTANCE", 0.0f);
		params.output_flags = 0;
		params.thread_count = 0;
		return params;
	}

	std::uint32_t tome_input::add_box_model(const float* mins, const float* maxs)
	{
		tome_model model;
		model.vertices.reserve(8 * 3);
		for (unsigned int corner = 0; corner < 8; corner++)
		{
			model.vertices.push_back((corner & 1) ? maxs[0] : mins[0]);
			model.vertices.push_back((corner & 2) ? maxs[1] : mins[1]);
			model.vertices.push_back((corner & 4) ? maxs[2] : mins[2]);
		}

		static const std::uint32_t faces[6][4] = {
			{ 0, 4, 6, 2 },
			{ 1, 3, 7, 5 },
			{ 0, 1, 5, 4 },
			{ 2, 6, 7, 3 },
			{ 0, 2, 3, 1 },
			{ 4, 5, 7, 6 },
		};
		for (const auto& face : faces)
		{
			model.indices.insert(model.indices.end(), { face[0], face[1], face[2], face[0], face[2], face[3] });
		}

		this->models.emplace_back(std::move(model));
		return static_cast<std::uint32_t>(this->models.size() - 1);
	}

	std::string find_generator()
	{
		if (const auto override = env_string("ZT_UMBRA_TOMEGEN"); !override.empty())
		{
			return file_exists(override) ? override : std::string();
		}

		const auto candidate = module_directory() + "\\umbra-tomegen.exe";
		return file_exists(candidate) ? candidate : std::string();
	}

	bool generate_tome(const tome_input& input, tome_result& result, const log_callback& log)
	{
		result = {};

		const auto generator = find_generator();
		if (generator.empty())
		{
			result.error = "umbra-tomegen.exe not found: set ZT_UMBRA_TOMEGEN or put it next to zonetool.exe";
			return false;
		}

		for (const auto& object : input.objects)
		{
			if (object.model >= input.models.size())
			{
				result.error = "object references model " + std::to_string(object.model) + " of "
					+ std::to_string(input.models.size());
				return false;
			}
		}

		const auto scene_bytes = serialize_scene(input);
		const auto cache_path = umbra_cache_path(scene_bytes, generator);
		if (!cache_path.empty() && !utils::flags::has_flag("no_cache"))
		{
			std::vector<unsigned char> cached;
			if (read_file(cache_path, cached) && !cached.empty())
			{
				tome_stats cached_stats{};
				std::string cached_reason;
				if (inspect_tome(cached.data(), cached.size(), cached_stats)
					&& is_tome_accepted_by_iw7(cached.data(), cached.size(), cached_reason))
				{
					result.data = std::move(cached);
					result.stats = cached_stats;
					log("cache hit (" + std::to_string(result.data.size()) + " bytes)");
					return true;
				}
			}
		}

		auto work_directory = input.work_directory;
		if (work_directory.empty())
		{
			char temp[MAX_PATH]{};
			GetTempPathA(sizeof(temp), temp);
			work_directory = std::string(temp) + "zonetool-umbra";
		}
		CreateDirectoryA(work_directory.c_str(), nullptr);

		const auto base = work_directory + "\\" + (input.name.empty() ? "tome" : input.name);
		const auto scene_path = base + ".umbrascene";
		const auto tome_path = base + ".tome";
		const auto log_path = base + ".umbra.log";
		const auto output_path = base + ".tomegen.log";

		if (!write_bytes(scene_path, scene_bytes.data(), scene_bytes.size()))
		{
			result.error = "cannot write scene \"" + scene_path + "\"";
			return false;
		}

		std::string command = "\"" + generator + "\" generate \"" + scene_path + "\" \"" + tome_path + "\" --log \""
			+ log_path + "\"";
		if (input.params.thread_count)
		{
			command += " --threads " + std::to_string(input.params.thread_count);
		}
		if (input.verify)
		{
			command += " --verify";
		}

		log("running " + command);
		DeleteFileA(tome_path.c_str());

		const auto started = std::chrono::steady_clock::now();
		const auto exit_code = run_generator(command, output_path, result.error, log);
		result.generation_seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();

		forward_lines(output_path, log);

		if (exit_code < 0)
		{
			return false;
		}

		if (exit_code != 0)
		{
			result.error = "umbra-tomegen exited with " + std::to_string(exit_code) + " (see " + output_path + ")";
			return false;
		}

		if (!read_file(tome_path, result.data) || result.data.empty())
		{
			result.error = "umbra-tomegen reported success but wrote no tome to " + tome_path;
			return false;
		}

		if (!inspect_tome(result.data.data(), result.data.size(), result.stats))
		{
			result.error = "umbra-tomegen output is not a tome";
			result.data.clear();
			return false;
		}

		std::string reason;
		if (!is_tome_accepted_by_iw7(result.data.data(), result.data.size(), reason))
		{
			result.error = "generated tome would be rejected by IW7: " + reason;
			result.data.clear();
			return false;
		}

		if (!cache_path.empty())
		{
			const auto tmp_path = cache_path + ".tmp";
			if (write_bytes(tmp_path, result.data.data(), result.data.size()))
			{
				MoveFileExA(tmp_path.c_str(), cache_path.c_str(), MOVEFILE_REPLACE_EXISTING);
			}
		}

		if (!input.keep_files)
		{
			DeleteFileA(scene_path.c_str());
			DeleteFileA(tome_path.c_str());
			DeleteFileA(log_path.c_str());
			DeleteFileA(output_path.c_str());
		}

		return true;
	}

	bool inspect_tome(const unsigned char* data, const std::size_t size, tome_stats& stats)
	{
		stats = {};
		if (!data || size < sizeof(tome_header))
		{
			return false;
		}

		tome_header header{};
		std::memcpy(&header, data, sizeof(header));
		if ((header.m_versionMagic & 0xFFFF0000) != TOME_MAGIC)
		{
			return false;
		}

		stats.version = header.m_versionMagic & 0xFFFF;
		stats.size = header.m_size;
		stats.crc32 = header.m_crc32;
		stats.lod_base_distance = header.m_lodBaseDistance;
		std::memcpy(stats.tree_min, header.m_treeMin, sizeof(stats.tree_min));
		std::memcpy(stats.tree_max, header.m_treeMax, sizeof(stats.tree_max));
		stats.object_count = header.m_numObjects;
		stats.tile_count = header.m_numTiles;
		stats.leaf_tile_count = header.m_numLeafTiles;
		stats.cluster_count = header.m_numClusters;
		stats.gate_count = header.m_numGates;
		stats.object_list_entries = static_cast<std::uint32_t>(std::max(header.m_objectListSize, 0));

		const auto usable = std::min<std::size_t>(size, header.m_size);

		if (header.m_numObjects > 0)
		{
			if (header.m_userIDStarts && header.m_userIDStarts + (header.m_numObjects + 1u) * 4u <= usable)
			{
				std::memcpy(&stats.user_id_count, data + header.m_userIDStarts + header.m_numObjects * 4u, 4);
			}
			else
			{
				stats.user_id_count = static_cast<std::uint32_t>(header.m_numObjects);
			}
		}

		const auto node_count = header.m_tileTree_nodeCount_mapWidth >> 5;
		if (header.m_tiles && header.m_tiles + node_count * 4u <= usable)
		{
			for (std::uint32_t node = 0; node < node_count; node++)
			{
				std::uint32_t tile_offset;
				std::memcpy(&tile_offset, data + header.m_tiles + node * 4u, 4);
				if (!tile_offset || tile_offset + sizeof(tile_header) > usable)
				{
					continue;
				}

				tile_header tile{};
				std::memcpy(&tile, data + tile_offset, sizeof(tile));
				if (!(static_cast<std::uint32_t>(tile.m_sizeAndFlags) & 1))
				{
					continue;
				}

				const auto cell_count = static_cast<std::uint32_t>(tile.m_numCellsAndClusters) & 0xFFFF;
				stats.cell_count += cell_count;
				if (!tile.m_cells || tile_offset + tile.m_cells + cell_count * CELL_NODE_SIZE > usable)
				{
					continue;
				}

				for (std::uint32_t cell = 0; cell < cell_count; cell++)
				{
					std::uint32_t portal_count;
					std::memcpy(&portal_count, data + tile_offset + tile.m_cells + cell * CELL_NODE_SIZE + 4, 4);
					stats.portal_count += portal_count;
					stats.cells_without_portals += portal_count == 0 ? 1 : 0;
				}
			}
		}

		return true;
	}

	std::vector<std::uint32_t> read_user_ids(const unsigned char* data, const std::size_t size)
	{
		std::vector<std::uint32_t> ids;
		if (!data || size < sizeof(tome_header))
		{
			return ids;
		}

		tome_header header{};
		std::memcpy(&header, data, sizeof(header));
		if ((header.m_versionMagic & 0xFFFF0000) != TOME_MAGIC || header.m_numObjects <= 0 || !header.m_userIDs)
		{
			return ids;
		}

		const auto usable = std::min<std::size_t>(size, header.m_size);
		std::uint32_t count = static_cast<std::uint32_t>(header.m_numObjects);
		if (header.m_userIDStarts)
		{
			if (header.m_userIDStarts + (header.m_numObjects + 1u) * 4u > usable)
			{
				return ids;
			}
			std::memcpy(&count, data + header.m_userIDStarts + header.m_numObjects * 4u, 4);
		}

		if (header.m_userIDs + static_cast<std::size_t>(count) * 4u > usable)
		{
			return ids;
		}

		ids.resize(count);
		std::memcpy(ids.data(), data + header.m_userIDs, static_cast<std::size_t>(count) * 4u);
		return ids;
	}

	bool add_user_ids(std::vector<unsigned char>& data, const std::vector<std::uint32_t>& user_ids, const std::uint32_t host_user_id)
	{
		auto ids = read_user_ids(data.data(), data.size());
		const auto host = std::find(ids.begin(), ids.end(), host_user_id);
		if (host == ids.end())
		{
			return false;
		}

		tome_header header{};
		std::memcpy(&header, data.data(), sizeof(header));

		std::vector<std::uint32_t> starts(header.m_numObjects + 1u);
		if (header.m_userIDStarts)
		{
			std::memcpy(starts.data(), data.data() + header.m_userIDStarts, starts.size() * 4);
		}
		else
		{
			std::iota(starts.begin(), starts.end(), 0u);
			header.m_userIDStarts = (header.m_size + 15) & ~15u;
			header.m_size = header.m_userIDStarts + static_cast<std::uint32_t>(starts.size()) * 4;
		}
		const auto host_end = std::upper_bound(starts.begin(), starts.end(), static_cast<std::uint32_t>(host - ids.begin()));
		ids.insert(ids.begin() + *host_end, user_ids.begin(), user_ids.end());
		for (auto start = host_end; start != starts.end(); ++start)
		{
			*start += static_cast<std::uint32_t>(user_ids.size());
		}

		header.m_userIDs = (header.m_size + 15) & ~15u;
		header.m_size = (header.m_userIDs + static_cast<std::uint32_t>(ids.size()) * 4 + 15) & ~15u;

		auto patched = data;
		patched.resize(header.m_size);
		std::memcpy(patched.data(), &header, sizeof(header));
		std::memcpy(patched.data() + header.m_userIDStarts, starts.data(), starts.size() * 4);
		std::memcpy(patched.data() + header.m_userIDs, ids.data(), ids.size() * 4);

		write_crc32(patched);

		std::string reason;
		if (!is_tome_accepted_by_iw7(patched.data(), patched.size(), reason))
		{
			return false;
		}
		data = std::move(patched);
		return true;
	}

	bool replace_user_ids(std::vector<unsigned char>& data, const std::unordered_map<std::uint32_t, std::vector<std::uint32_t>>& user_ids,
		const std::vector<std::uint32_t>& always_visible)
	{
		const auto source_ids = read_user_ids(data.data(), data.size());
		tome_header header{};
		if (source_ids.empty())
		{
			return false;
		}

		std::memcpy(&header, data.data(), sizeof(header));
		const auto object_count = static_cast<std::size_t>(header.m_numObjects);
		auto bounds = read_array<object_bounds>(data, header.m_objBounds, object_count);
		auto source_starts = header.m_userIDStarts ? read_array<std::uint32_t>(data, header.m_userIDStarts, object_count + 1) : std::vector<std::uint32_t>(object_count + 1);
		if (!header.m_userIDStarts)
		{
			std::iota(source_starts.begin(), source_starts.end(), 0u);
		}

		const auto tiles = read_array<std::uint32_t>(data, header.m_tiles, header.m_tileTree_nodeCount_mapWidth >> 5);
		if (bounds.empty() || source_starts.empty() || tiles.empty() || (header.m_size & 15) || header.m_size > data.size())
		{
			return false;
		}

		std::vector<std::uint32_t> starts{0};
		std::vector<std::uint32_t> ids;
		for (std::size_t object = 0; object < object_count; object++)
		{
			for (auto i = source_starts[object]; i < source_starts[object + 1]; i++)
			{
				if (const auto entry = user_ids.find(source_ids[i]); entry != user_ids.end())
				{
					ids.insert(ids.end(), entry->second.begin(), entry->second.end());
				}
			}
			starts.push_back(static_cast<std::uint32_t>(ids.size()));
		}
		ids.insert(ids.end(), always_visible.begin(), always_visible.end());
		starts.push_back(static_cast<std::uint32_t>(ids.size()));

		constexpr auto world_half_size = 262144.0f;
		bounds.push_back({{-world_half_size, -world_half_size, -world_half_size}, {world_half_size, world_half_size, world_half_size}});

		auto patched = data;
		patched.resize(header.m_size);
		object_list_builder lists(patched, header);
		for (const auto tile_offset : tiles)
		{
			const auto tile = tile_offset ? read_array<tile_header>(patched, tile_offset, 1) : std::vector<tile_header>{};
			if (tile.empty() || !tile.front().m_cells)
			{
				continue;
			}

			const auto cells_offset = tile_offset + tile.front().m_cells;
			auto cells = read_array<cell_node>(patched, cells_offset, static_cast<std::uint32_t>(tile.front().m_numCellsAndClusters) & 0xFFFF);
			if (!std::ranges::all_of(cells, [&](cell_node& cell) { return lists.add(cell); }))
			{
				return false;
			}
			std::memcpy(patched.data() + cells_offset, cells.data(), cells.size() * sizeof(cell_node));
		}

		header.m_objectLists = lists.write(patched, header);
		header.m_objBounds = append_array(patched, bounds);
		header.m_objDistances = 0;
		header.m_userIDStarts = append_array(patched, starts);
		header.m_userIDs = append_array(patched, ids);
		header.m_numObjects++;
		header.m_size = static_cast<std::uint32_t>(patched.size());
		std::memcpy(patched.data(), &header, sizeof(header));
		write_crc32(patched);

		std::string reason;
		if (!is_tome_accepted_by_iw7(patched.data(), patched.size(), reason))
		{
			return false;
		}
		data = std::move(patched);
		return true;
	}

	std::uint32_t max_user_ids_per_object(const unsigned char* data, const std::size_t size)
	{
		tome_header header{};
		if (size < sizeof(header))
		{
			return 0;
		}

		std::memcpy(&header, data, sizeof(header));
		if (header.m_numObjects <= 0)
		{
			return 0;
		}
		if (!header.m_userIDStarts)
		{
			return 1;
		}
		if (header.m_userIDStarts + (header.m_numObjects + 1ull) * 4 > size)
		{
			return 0;
		}

		std::vector<std::uint32_t> starts(header.m_numObjects + 1u);
		std::memcpy(starts.data(), data + header.m_userIDStarts, starts.size() * 4);

		std::uint32_t longest = 0;
		for (std::size_t i = 1; i < starts.size(); i++)
		{
			longest = std::max(longest, starts[i] - starts[i - 1]);
		}
		return longest;
	}

	bool is_tome_accepted_by_iw7(const unsigned char* data, const std::size_t size, std::string& reason)
	{
		if (!data || size < 12)
		{
			reason = "buffer smaller than a tome header";
			return false;
		}

		std::uint32_t magic, tome_size;
		std::memcpy(&magic, data, 4);
		std::memcpy(&tome_size, data + 8, 4);

		if ((magic & 0xFFFF0000) != TOME_MAGIC)
		{
			reason = "magic is not 0xD600";
			return false;
		}
		const auto version = magic & 0xFFFF;
		if (version < TOME_VERSION_MIN || version > TOME_VERSION_MAX)
		{
			reason = "version 0x" + std::to_string(version) + " outside 0x12..0x14";
			return false;
		}
		if (tome_size > size)
		{
			reason = "m_size " + std::to_string(tome_size) + " exceeds the buffer (" + std::to_string(size) + ")";
			return false;
		}
		const auto user_ids = max_user_ids_per_object(data, tome_size);
		if (user_ids > 0x1000) // stack buffer (sub_1405FAA30)
		{
			reason = "an object has " + std::to_string(user_ids) + " user IDs, the limit is 4096";
			return false;
		}
		return true;
	}
}
