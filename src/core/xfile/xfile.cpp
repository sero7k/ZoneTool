#include <std_include.hpp>
#include "xfile.hpp"

#include "oodle.hpp"

#include "../log.hpp"
#include "../parallel.hpp"

#include <formats/vcdiff.hpp>
#include <io/game_files.hpp>
#include <utils/cryptography.hpp>
#include <utils/compression.hpp>
#include <utils/flags.hpp>
#include <utils/io.hpp>

#include <zlib.h>
#include <lz4.h>
#include <lz4hc.h>

namespace zonetool::xfile
{
	namespace
	{
		constexpr std::size_t auth_block_size = 0x4000;
		constexpr std::size_t auth_blocks_per_group = 512;

		enum class s1_compression : std::uint8_t
		{
			iw6_zlib = 0,
			zlib = 1,
			none = 3,
			block_container = 4,
		};

		constexpr std::size_t header_size_before_stream_files = offsetof(XFileHeader, baseFileLen);

		std::string strip_auth_blocks(const std::string_view data, const format& format)
		{
			std::string result;
			result.reserve(data.size());

			byte_reader reader(data);
			reader.skip(std::min(format.auth_block_size, reader.remaining()));

			while (reader.remaining())
			{
				reader.skip(std::min(format.auth_block_size, reader.remaining()));

				for (std::size_t block = 0; block < format.auth_blocks_per_group && reader.remaining(); block++)
				{
					result.append(reader.read_view(std::min(format.auth_block_size, reader.remaining())));
				}
			}

			return result;
		}

		std::string inflate_zlib(const std::string_view data, const int window_bits, const std::size_t size_hint)
		{
			z_stream stream{};
			if (inflateInit2(&stream, window_bits) != Z_OK)
			{
				throw std::runtime_error("inflateInit2 failed");
			}

			const auto _ = gsl::finally([&]
			{
				inflateEnd(&stream);
			});

			std::string result;
			result.resize(std::max(size_hint, data.size() * 4));

			stream.next_in = reinterpret_cast<const Bytef*>(data.data());
			stream.avail_in = static_cast<uInt>(data.size());

			while (true)
			{
				if (stream.total_out == result.size())
				{
					result.resize(result.size() * 2);
				}

				stream.next_out = reinterpret_cast<Bytef*>(result.data() + stream.total_out);
				stream.avail_out = static_cast<uInt>(std::min<std::size_t>(result.size() - stream.total_out, UINT32_MAX));

				const auto status = inflate(&stream, Z_NO_FLUSH);
				if (status == Z_STREAM_END)
				{
					break;
				}

				if (status != Z_OK && status != Z_BUF_ERROR)
				{
					throw std::runtime_error("zlib inflate failed: "s + (stream.msg ? stream.msg : "unknown error"));
				}

				if (status == Z_BUF_ERROR && stream.avail_in == 0)
				{
					throw std::runtime_error("zlib stream is truncated");
				}
			}

			result.resize(stream.total_out);
			return result;
		}

		enum block_codec : std::uint8_t
		{
			codec_zlib_size = 1,
			codec_zlib_speed = 2,
			codec_lz4hc = 3,
			codec_lz4 = 4,
			codec_none = 5,
			codec_oodle = 6,
		};

		void decompress_block(const std::uint8_t codec, const std::string_view block, char* destination, const std::size_t size)
		{
			switch (codec)
			{
			case codec_zlib_size:
			case codec_zlib_speed:
			{
				const auto inflated = inflate_zlib(block, MAX_WBITS, size);
				if (inflated.size() != size)
				{
					throw std::runtime_error("zlib block has the wrong size");
				}

				std::memcpy(destination, inflated.data(), size);
				return;
			}
			case codec_lz4hc:
			case codec_lz4:
				if (LZ4_decompress_safe(block.data(), destination, static_cast<int>(block.size()), static_cast<int>(size)) != static_cast<int>(size))
				{
					throw std::runtime_error("lz4 block failed");
				}
				return;
			case codec_none:
				if (block.size() != size)
				{
					throw std::runtime_error("uncompressed block has the wrong size");
				}

				std::memcpy(destination, block.data(), size);
				return;
			case codec_oodle:
				oodle::decompress(block, destination, size);
				return;
			}

			throw std::runtime_error(std::format("unknown block codec {}", codec));
		}

		template <typename DecompressedSize>
		std::string decompress_blocks(byte_reader& reader, const std::uint64_t total_size, const std::uint8_t codec)
		{
			struct block_job
			{
				std::string_view input;
				std::size_t out_offset;
				std::size_t out_size;
			};

			std::vector<block_job> jobs;
			std::size_t written = 0;
			while (written < total_size)
			{
				const auto compressed_size = reader.read<std::uint32_t>();
				const auto decompressed_size = static_cast<std::size_t>(reader.read<DecompressedSize>());
				const auto stored_size = codec == codec_none ? decompressed_size : compressed_size;
				const auto block = reader.read_view(stored_size);
				reader.skip(((stored_size + 3) & ~std::size_t(3)) - stored_size);

				if (written + decompressed_size > total_size)
				{
					throw std::runtime_error("block container exceeds its declared size");
				}

				jobs.push_back({block, written, decompressed_size});
				written += decompressed_size;
			}

			std::string result;
			result.resize(total_size);

			const auto run_range = [&](const std::size_t begin, const std::size_t end)
			{
				for (std::size_t i = begin; i < end; i++)
				{
					const auto& job = jobs[i];
					try
					{
						decompress_block(codec, job.input, result.data() + job.out_offset, job.out_size);
					}
					catch (const std::exception& e)
					{
						throw std::runtime_error(std::format("{} at output offset 0x{:X}", e.what(), job.out_offset));
					}
				}
			};

			if (jobs.size() >= 4 && codec != codec_none)
			{
				std::mutex err_mutex;
				std::exception_ptr first_err;
				zonetool::parallel::for_each(jobs.size(), 1, [&](const std::size_t begin, const std::size_t end)
				{
					try
					{
						run_range(begin, end);
					}
					catch (...)
					{
						std::lock_guard lock(err_mutex);
						if (!first_err)
						{
							first_err = std::current_exception();
						}
					}
				});

				if (first_err)
				{
					std::rethrow_exception(first_err);
				}
			}
			else
			{
				run_range(0, jobs.size());
			}

			return result;
		}

		std::string decompress_container(const std::string_view data)
		{
			byte_reader reader(data);

			const auto total_size = reader.read<std::uint64_t>();
			const auto flags = reader.read<std::array<std::uint8_t, 4>>();
			return decompress_blocks<std::uint32_t>(reader, total_size, flags[3]);
		}

		std::string decompress(const XFileHeader& header, const std::string_view data)
		{
			if (!header.compress)
			{
				return std::string(data);
			}

			switch (static_cast<s1_compression>(header.compressType))
			{
			case s1_compression::iw6_zlib:
			case s1_compression::zlib:
				return inflate_zlib(data, MAX_WBITS, 0);
			case s1_compression::none:
				return std::string(data);
			case s1_compression::block_container:
				return decompress_container(data);
			}

			throw std::runtime_error(std::format("unknown compression type {}", header.compressType));
		}

		std::string read_signed_data(byte_reader& reader, const format& format, const bool is_signed)
		{
			return is_signed ? strip_auth_blocks(reader.rest(), format) : std::string(reader.rest());
		}

		void read_s1(byte_reader& reader, const format& format, fastfile& file)
		{
			XFileHeader header{};
			reader.read(&header, header_size_before_stream_files);

			file.stream_files.resize(header.imageCount);
			reader.read(file.stream_files.data(), file.stream_files.size() * sizeof(XStreamFile));
			reader.read(&header.baseFileLen, sizeof(XFileHeader) - header_size_before_stream_files);

			const auto zone = decompress(header, read_signed_data(reader, format, file.is_signed));

			byte_reader zone_reader(zone);
			const auto size = zone_reader.read<std::uint64_t>();
			zone_reader.skip(sizeof(std::uint64_t));

			file.block_sizes.resize(format.block_count);
			zone_reader.read(file.block_sizes.data(), file.block_sizes.size() * sizeof(std::uint64_t));

			if (size != zone_reader.remaining())
			{
				throw std::runtime_error(std::format("zone size 0x{:X} does not match data size 0x{:X}", size, zone_reader.remaining()));
			}

			file.payload = zone_reader.rest();
		}

		void read_iw3(byte_reader& reader, const format& format, fastfile& file)
		{
			reader.skip(sizeof(std::uint64_t) + sizeof(std::uint32_t));

			const auto zone = inflate_zlib(reader.rest(), MAX_WBITS, 0);

			byte_reader zone_reader(zone);
			zone_reader.skip(sizeof(std::uint32_t) * 2);

			file.block_sizes.resize(format.block_count);
			for (auto& size : file.block_sizes)
			{
				size = zone_reader.read<std::uint32_t>();
			}

			file.payload = zone_reader.rest();
		}

		void read_iw4(byte_reader& reader, const format& format, fastfile& file)
		{
			reader.skip(sizeof(std::uint64_t) + sizeof(std::uint32_t) + sizeof(std::uint8_t) + sizeof(std::uint64_t));

			const auto zone = inflate_zlib(read_signed_data(reader, format, file.is_signed), MAX_WBITS, 0);

			byte_reader zone_reader(zone);
			zone_reader.skip(sizeof(std::uint32_t) * 2);

			file.block_sizes.resize(format.block_count);
			for (auto& size : file.block_sizes)
			{
				size = zone_reader.read<std::uint32_t>();
			}

			file.payload = zone_reader.rest();
		}

		std::vector<XStreamFile> read_iw7_stream_files(byte_reader& reader, const std::size_t count)
		{
			std::vector<XStreamFile> files(count);
			for (auto& file : files)
			{
				const auto stream_file = reader.read<iw7_stream_file>();
				file.isLocalized = stream_file.is_localized;
				file.fileIndex = stream_file.file_index;
				file.offset = stream_file.offset;
				file.offsetEnd = stream_file.offset_end;
			}

			return files;
		}

		std::string decompress_iwc(const std::string_view data)
		{
			enum compressor : std::uint8_t
			{
				compressor_passthrough = 1,
				compressor_block = 2,
			};

			byte_reader reader(data);

			const auto type = reader.read<std::uint8_t>();
			if (reader.read_view(3) != "IWC")
			{
				throw std::runtime_error("compressor header has no IWC magic");
			}

			if (type == compressor_passthrough)
			{
				return std::string(reader.rest());
			}

			if (type != compressor_block)
			{
				throw std::runtime_error(std::format("unknown compressor {}", type));
			}

			const auto total_size = reader.read<std::uint64_t>();
			const auto block_size_and_codec = reader.read<std::uint32_t>();
			return decompress_blocks<std::uint64_t>(reader, total_size, static_cast<std::uint8_t>(block_size_and_codec >> 24));
		}

		void read_iw7(byte_reader& reader, const format& format, fastfile& file)
		{
			if (format.block_count != iw7_block_count)
			{
				throw std::runtime_error(std::format("IW7 zones have {} blocks", iw7_block_count));
			}

			const auto header = reader.read<iw7_file_header>();
			file.block_sizes.assign(std::begin(header.block_sizes), std::end(header.block_sizes));
			file.shared_stream_files = read_iw7_stream_files(reader, header.shared_stream_count);
			file.stream_files = read_iw7_stream_files(reader, header.image_stream_count);
			reader.skip(3 * sizeof(std::uint64_t));

			file.payload = decompress_iwc(read_signed_data(reader, format, file.is_signed));
		}

		constexpr std::size_t s2_header_version = 5;
		constexpr std::size_t s2_aes_key_size = 24;
		constexpr std::size_t s2_aes_iv_size = 16;

		std::string decrypt_s2_block(const std::string_view block, const std::string_view key, const std::string_view hash)
		{
			return utils::cryptography::aes::crypt_ctr_little_endian(block, hash.substr(0, s2_aes_iv_size), key);
		}

		std::string decrypt_s2_auth_blocks(byte_reader& reader, const format& format)
		{
			if (!format.zone_key)
			{
				throw std::runtime_error("signed zones need a zone key");
			}

			const auto rsa_key = format.zone_key();
			if (rsa_key.empty())
			{
				throw std::runtime_error("cannot find the zone key");
			}

			const auto key_data = utils::cryptography::rsa::decrypt(std::string(reader.read_view(256)), "sha256", rsa_key);
			if (key_data.size() != s2_aes_key_size + s2_aes_iv_size)
			{
				throw std::runtime_error("cannot decrypt the zone key");
			}

			const std::string_view key(key_data.data(), s2_aes_key_size);
			const auto master = decrypt_s2_block(reader.read_view(std::min(auth_block_size, reader.remaining())), key, std::string_view(key_data).substr(s2_aes_key_size));
			if (!master.starts_with("S1ffs100"))
			{
				throw std::runtime_error("auth header has the wrong magic");
			}

			std::string result;
			result.reserve(reader.remaining());

			for (std::size_t group = 0; reader.remaining(); group++)
			{
				const auto group_hash_offset = 0x150 + group * sizeof(DB_AuthHash);
				if (group_hash_offset + sizeof(DB_AuthHash) > master.size())
				{
					throw std::runtime_error("zone has too many auth groups");
				}

				const auto hashes = decrypt_s2_block(reader.read_view(std::min(auth_block_size, reader.remaining())), key, std::string_view(master).substr(group_hash_offset));
				for (std::size_t block = 0; block < auth_blocks_per_group && reader.remaining(); block++)
				{
					const auto data = reader.read_view(std::min(auth_block_size, reader.remaining()));
					result.append(decrypt_s2_block(data, key, std::string_view(hashes).substr(block * sizeof(DB_AuthHash))));
				}
			}

			return result;
		}

		std::uint8_t s2_block_codec(const std::uint8_t codec)
		{
			switch (codec)
			{
			case 1:
				return codec_zlib_size;
			case 2:
			case 3:
				return codec_lz4;
			}

			throw std::runtime_error(std::format("block codec {} is Oodle, which is not supported", codec));
		}

		void read_s2(byte_reader& reader, const format& format, fastfile& file)
		{
			const auto header = reader.read<s2_file_header>();
			if (header.header_version != s2_header_version)
			{
				throw std::runtime_error(std::format("header version {} is not {}", header.header_version, s2_header_version));
			}

			file.stream_keys.resize(header.stream_key_count);
			reader.read(file.stream_keys.data(), file.stream_keys.size() * sizeof(XStreamFileKey));
			file.shared_stream_keys.resize(reader.read<std::uint32_t>());
			reader.read(file.shared_stream_keys.data(), file.shared_stream_keys.size() * sizeof(XStreamFileKey));
			reader.skip(2 * sizeof(std::uint64_t));

			const auto size = reader.read<std::uint64_t>();
			reader.skip(sizeof(std::uint64_t));
			const auto block_count = reader.read<std::uint64_t>();
			if (block_count != format.block_count)
			{
				throw std::runtime_error(std::format("zone has {} blocks, not {}", block_count, format.block_count));
			}

			file.block_sizes.resize(block_count);
			reader.read(file.block_sizes.data(), file.block_sizes.size() * sizeof(std::uint64_t));

			const auto data = file.is_signed ? decrypt_s2_auth_blocks(reader, format) : std::string(reader.rest());
			byte_reader container(data);
			const auto total_size = container.read<std::uint64_t>();
			const auto flags = container.read<std::array<std::uint8_t, 4>>();
			file.payload = decompress_blocks<std::uint32_t>(container, total_size, s2_block_codec(flags[3]));

			if (size != file.payload.size())
			{
				throw std::runtime_error(std::format("zone size 0x{:X} does not match data size 0x{:X}", size, file.payload.size()));
			}
		}
	}

	namespace
	{
		std::uint32_t iw8_expected_xfile_version(const std::uint8_t transient_file_type)
		{
			constexpr std::uint32_t versions[] = {0xFF7, 0xFF7, 0xFF3, 0xFF3, 0xFF3, 0xFF3, 0xFF7, 0xFCD, 0xFCD, 0xFCD, 0xFCD, 0xFCD, 0xFCD, 0xFCD};
			if (transient_file_type >= std::size(versions))
			{
				throw std::runtime_error(std::format("unknown transient file type {}", transient_file_type));
			}

			return versions[transient_file_type];
		}

		std::uint32_t iw8_164_expected_xfile_version(const std::uint8_t transient_file_type)
		{
			constexpr std::uint32_t versions[] = {0x10C1, 0x10C1, 0xFF3, 0xFF3, 0xFF3, 0xFF3, 0x10C1, 0xFCD, 0xFCD, 0xFCD, 0xFCD, 0xFCD, 0xFCD, 0xFCD, 0xFCD, 0xFCD, 0xFCD}; // 0x71FC500
			if (transient_file_type >= std::size(versions))
			{
				throw std::runtime_error(std::format("unknown transient file type {}", transient_file_type));
			}

			return versions[transient_file_type];
		}

		std::uint32_t s4_expected_xfile_version(const std::uint8_t transient_file_type)
		{
			constexpr std::uint32_t versions[] = {0x13FE, 0x13FE, 0x13E7, 0x13E7, 0x13E7, 0x13E7, 0x13E7, 0x13FE, 0x13E7, 0x13E7, 0x13E7, 0x13E7, 0x13E7, 0x13E7, 0x13E7}; // 0x147BC9278
			if (transient_file_type >= std::size(versions))
			{
				throw std::runtime_error(std::format("unknown transient file type {}", transient_file_type));
			}

			return versions[transient_file_type];
		}

		std::uint32_t s4_110_expected_xfile_version(const std::uint8_t transient_file_type)
		{
			constexpr std::uint32_t versions[] = {0x13F6, 0x13F6, 0x13E7, 0x13E7, 0x13E7, 0x13E7, 0x13E7, 0x13F6, 0x13E7, 0x13E7, 0x13E7, 0x13E7, 0x13E7, 0x13E7, 0x13E7}; // 0x73A1F38
			if (transient_file_type >= std::size(versions))
			{
				throw std::runtime_error(std::format("unknown transient file type {}", transient_file_type));
			}

			return versions[transient_file_type];
		}

		constexpr std::uint32_t iw9_xfile_version = 0x20E6;

		template <typename Header>
		std::uint32_t expected_xfile_version(const std::uint8_t transient_file_type)
		{
			if constexpr (std::is_same_v<Header, s4_file_header>)
			{
				return s4_expected_xfile_version(transient_file_type);
			}
			else if constexpr (std::is_same_v<Header, iw9_file_header>)
			{
				return iw9_xfile_version;
			}
			else if constexpr (std::is_same_v<Header, jup_file_header>)
			{
				return 1;
			}
			else
			{
				return iw8_expected_xfile_version(transient_file_type);
			}
		}

		template <typename Header>
		bool is_expected_xfile_version(const std::uint8_t transient_file_type, const std::uint32_t version)
		{
			if constexpr (std::is_same_v<Header, iw8_file_header>)
			{
				if (transient_file_type < 14 && version == iw8_expected_xfile_version(transient_file_type))
				{
					return true;
				}

				return version == iw8_164_expected_xfile_version(transient_file_type);
			}
			else
			{
				if (version == expected_xfile_version<Header>(transient_file_type))
				{
					return true;
				}

				if constexpr (std::is_same_v<Header, s4_file_header>)
				{
					return version == s4_110_expected_xfile_version(transient_file_type);
				}
				else
				{
					return false;
				}
			}
		}

		std::uint8_t iw8_block_codec(const std::uint8_t type)
		{
			switch (type)
			{
			case 1:
				return codec_none;
			case 4:
			case 5:
				return codec_lz4;
			case 6:
			case 7:
				return codec_oodle;
			}

			throw std::runtime_error(std::format("unknown block type {}", type));
		}

		std::string decompress_iw8_iwc(const std::string_view data)
		{
			enum compressor : std::uint8_t
			{
				compressor_passthrough = 1,
				compressor_block = 2,
			};

			byte_reader reader(data);

			const auto type = reader.read<std::uint8_t>();
			if (reader.read_view(3) != "IWC")
			{
				throw std::runtime_error("compressor header has no IWC magic");
			}

			if (type == compressor_passthrough)
			{
				return std::string(reader.rest());
			}

			if (type != compressor_block)
			{
				throw std::runtime_error(std::format("unknown compressor {}", type));
			}

			const auto total_size = reader.read<std::uint32_t>();
			const auto codec = iw8_block_codec(static_cast<std::uint8_t>(reader.read<std::uint32_t>() >> 24));

			struct block_job
			{
				std::string_view input;
				std::size_t out_offset;
				std::size_t out_size;
			};

			std::vector<block_job> jobs;
			std::size_t written = 0;
			while (written < total_size)
			{
				const auto compressed_size = reader.read<std::uint32_t>();
				const auto decompressed_size = reader.read<std::uint32_t>();
				reader.skip(sizeof(std::uint32_t));

				const auto block = reader.read_view(compressed_size);
				reader.skip(((compressed_size + 3) & ~std::size_t(3)) - compressed_size);

				if (written + decompressed_size > total_size)
				{
					throw std::runtime_error("block container exceeds its declared size");
				}

				jobs.push_back({block, written, decompressed_size});
				written += decompressed_size;
			}

			std::string result;
			result.resize(total_size);

			const auto run_range = [&](const std::size_t begin, const std::size_t end)
			{
				for (std::size_t i = begin; i < end; i++)
				{
					const auto& job = jobs[i];
					try
					{
						decompress_block(codec, job.input, result.data() + job.out_offset, job.out_size);
					}
					catch (const std::exception& e)
					{
						throw std::runtime_error(std::format("{} at output offset 0x{:X}", e.what(), job.out_offset));
					}
				}
			};

			if (jobs.size() >= 4 && codec != codec_none)
			{
				std::mutex err_mutex;
				std::exception_ptr first_err;
				zonetool::parallel::for_each(jobs.size(), 1, [&](const std::size_t begin, const std::size_t end)
				{
					try
					{
						run_range(begin, end);
					}
					catch (...)
					{
						std::lock_guard lock(err_mutex);
						if (!first_err)
						{
							first_err = std::current_exception();
						}
					}
				});

				if (first_err)
				{
					std::rethrow_exception(first_err);
				}
			}
			else
			{
				run_range(0, jobs.size());
			}

			return result;
		}

		std::string read_iw8_resident_data(const std::string_view data, const format& format, const bool is_signed)
		{
			byte_reader reader(data);
			return decompress_iw8_iwc(read_signed_data(reader, format, is_signed));
		}

		// IW9 puts the IWC marker before the signed stream. A hash chunk comes before every 512th item
		// (the total and codec pair, then each block record), not at fixed file offsets.
		std::string read_iw9_resident_data(const std::string_view data, const format& format, const bool is_signed)
		{
			byte_reader reader(data);
			std::string result(reader.read_view(4));
			if (result.substr(1) != "IWC")
			{
				throw std::runtime_error("compressor header has no IWC magic");
			}

			if (!is_signed)
			{
				result.append(reader.rest());
				return decompress_iw8_iwc(result);
			}

			reader.skip(format.auth_block_size);
			std::size_t items = 0;
			const auto next_item = [&](const std::size_t size)
			{
				if (items++ % format.auth_blocks_per_group == 0)
				{
					reader.skip(format.auth_block_size);
				}

				return reader.read_view(size);
			};

			if (result[0] != 2)
			{
				result.append(next_item(reader.remaining() - format.auth_block_size));
				return decompress_iw8_iwc(result);
			}

			const auto head = next_item(sizeof(std::uint32_t) * 2);
			result.append(head);
			const auto total_size = *reinterpret_cast<const std::uint32_t*>(head.data());

			std::size_t written = 0;
			while (written < total_size)
			{
				if (items++ % format.auth_blocks_per_group == 0)
				{
					reader.skip(format.auth_block_size);
				}

				const auto record = reader.read_view(sizeof(std::uint32_t) * 3);
				const auto compressed_size = *reinterpret_cast<const std::uint32_t*>(record.data());
				result.append(record);
				result.append(reader.read_view((compressed_size + 3) & ~std::size_t(3)));
				written += *reinterpret_cast<const std::uint32_t*>(record.data() + 4);
			}

			return decompress_iw8_iwc(result);
		}

		struct jup_sections_view
		{
			std::string_view sections;
			std::string_view asset_table;
			std::string_view resident;
		};

		jup_sections_view read_jup_sections(const std::string_view data, const bool is_patch)
		{
			byte_reader reader(data);
			jup_asset_table_section asset_table{};
			const auto magic = reader.read_view(4);
			if (magic != "TAFF" && magic != "TAFA")
			{
				throw std::runtime_error("zone has no TAFF or TAFA sections");
			}

			const auto count = reader.read<std::uint32_t>();
			for (auto i = 0u; i < count; i++)
			{
				const auto tag = reader.read<std::uint32_t>();
				byte_reader section(reader.read_view(reader.read<std::uint32_t>()));
				if (tag == 0x7337DACF)
				{
					asset_table = section.read<jup_asset_table_section>();
				}
			}

			if (magic == "TAFA")
			{
				reader.skip(0x124); // signature (t10 sub_29D4B20)
			}

			jup_sections_view view{};
			view.sections = data.substr(0, reader.position());
			view.asset_table = reader.read_view(is_patch ? asset_table.diff_size : asset_table.size);
			view.resident = reader.rest();
			return view;
		}

		template <typename Header>
		std::string read_resident_data(const std::string_view data, const format& format, const bool is_signed, const bool is_patch = false)
		{
			if constexpr (std::is_same_v<Header, iw9_file_header>)
			{
				return read_iw9_resident_data(data, format, is_signed);
			}
			else if constexpr (std::is_same_v<Header, jup_file_header>)
			{
				return read_iw9_resident_data(read_jup_sections(data, is_patch).resident, format, is_signed);
			}
			else
			{
				return read_iw8_resident_data(data, format, is_signed);
			}
		}

		template <typename Header>
		std::optional<patch_header<Header>> read_iw8_patch(const std::filesystem::path& path, const format& format,
			const Header& header, std::string& zone, fastfile& file)
		{
			const auto patch_path = std::filesystem::path(path).replace_extension(".fp");

			std::string data;
			if (!game_files::read(patch_path, data) || data.size() < sizeof(patch_header<Header>))
			{
				return {};
			}

			byte_reader reader(data);
			const auto patch = reader.read<patch_header<Header>>();
			if (std::string_view(patch.magic, sizeof(patch.magic)) != "IWffd100")
			{
				throw std::runtime_error("patch file has no IWffd100 magic");
			}

			if (std::memcmp(&patch.base, &header, sizeof(header)))
			{
				ZONETOOL_WARNING("Ignoring patch file %s, it is for another version of the zone %s "
					"(patch base: version 0x%X, size 0x%llX, hash 0x%08X; zone: version 0x%X, size 0x%llX, hash 0x%08X)",
					patch_path.string().data(), path.string().data(),
					static_cast<std::uint32_t>(patch.base.xfile_version), static_cast<unsigned long long>(patch.base.size),
					static_cast<std::uint32_t>(patch.base.resident_hash), static_cast<std::uint32_t>(header.xfile_version),
					static_cast<unsigned long long>(header.size), static_cast<std::uint32_t>(header.resident_hash));
				return {};
			}

			if constexpr (std::is_same_v<Header, jup_file_header>)
			{
				const auto view = read_jup_sections(std::string_view(data).substr(reader.position()), true);
				file.jup_sections = view.sections;
				if (!view.asset_table.empty())
				{
					file.jup_asset_table = vcdiff::apply(view.asset_table, file.jup_asset_table);
				}
			}

			if (!patch.resident_diff_compressed_size)
			{
				return patch;
			}

			const auto is_signed = std::string_view(patch.target.magic, sizeof(patch.target.magic)) == format.signed_magic;
			const auto delta = read_resident_data<Header>(reader.rest(), format, is_signed, true);
			if (delta.size() != patch.resident_diff_size)
			{
				throw std::runtime_error(std::format("patch size 0x{:X} is not 0x{:X}", delta.size(), patch.resident_diff_size));
			}

			zone = vcdiff::apply(delta, zone);
			return patch;
		}

		template <typename Header>
		Header read_iw8(const std::filesystem::path& path, byte_reader& reader, const format& format, fastfile& file)
		{
			if (format.block_count != std::size(Header{}.block_sizes))
			{
				throw std::runtime_error(std::format("{} zones have {} blocks", format.unsigned_magic, std::size(Header{}.block_sizes)));
			}

			auto header = reader.read<Header>();
			const auto resident = reader.rest();
			if constexpr (std::is_same_v<Header, jup_file_header>)
			{
				const auto view = read_jup_sections(resident, false);
				file.jup_sections = view.sections;
				file.jup_asset_table = view.asset_table;
			}

			auto zone = read_resident_data<Header>(resident, format, file.is_signed);
			if (const auto patch = read_iw8_patch(path, format, header, zone, file))
			{
				header = patch->target;
			}

			if constexpr (!std::is_same_v<Header, iw9_file_header> && !std::is_same_v<Header, jup_file_header>) // header_version only (iw9 sub_31F0BB0, jup sub_3BB1760)
			{
				if (!is_expected_xfile_version<Header>(header.transient_file_type, header.xfile_version))
				{
					const auto expected_version = expected_xfile_version<Header>(header.transient_file_type);
					throw std::runtime_error(std::format("xfile version 0x{:X} is not 0x{:X}", header.xfile_version, expected_version));
				}
			}

			if (zone.size() != header.size)
			{
				throw std::runtime_error(std::format("zone size 0x{:X} does not match data size 0x{:X}", header.size, zone.size()));
			}

			file.block_sizes.assign(std::begin(header.block_sizes), std::end(header.block_sizes));
			file.payload = std::move(zone);
			return header;
		}

		template <typename T>
		void read_t9_chunk(const std::string_view data, T& value)
		{
			if (data.size() < sizeof(T))
			{
				throw std::runtime_error(std::format("header chunk has 0x{:X} bytes, not 0x{:X}", data.size(), sizeof(T)));
			}

			std::memcpy(&value, data.data(), sizeof(T));
		}

		t9_file_header read_t9_header(byte_reader& reader, const format& format)
		{
			if (reader.read_view(format.unsigned_magic.size()) != format.unsigned_magic)
			{
				throw std::runtime_error(std::format("no {} magic", format.unsigned_magic));
			}

			t9_file_header header{};
			const auto chunk_count = reader.read<std::uint32_t>();
			for (auto i = 0u; i < chunk_count; i++)
			{
				const auto type = reader.read<t9_chunk>();
				const auto data = reader.read_view(reader.read<std::uint32_t>());
				header.chunks.emplace_back(type, std::string(data));

				switch (type)
				{
				case t9_chunk::version:
					read_t9_chunk(data, header.version);
					break;
				case t9_chunk::platform_data:
					read_t9_chunk(data, header.platform);
					break;
				case t9_chunk::size_data:
					read_t9_chunk(data, header.size);
					break;
				case t9_chunk::block_sizes:
					if (data.size() != sizeof(header.block_sizes))
					{
						throw std::runtime_error(std::format("zone has {} blocks, not {}", data.size() / sizeof(std::uint64_t), t9_block_count));
					}
					read_t9_chunk(data, header.block_sizes);
					break;
				case t9_chunk::fastfile_info:
					read_t9_chunk(data, header.info);
					break;
				}
			}

			if (header.version != format.version)
			{
				throw std::runtime_error(std::format("version 0x{:X} is not 0x{:X}", header.version, format.version));
			}

			return header;
		}

		std::uint8_t t9_block_codec(const t9_compression compression)
		{
			switch (compression)
			{
			case t9_compression::none:
				return codec_none;
			case t9_compression::zlib:
			case t9_compression::zlib_hc:
				return codec_zlib_size;
			case t9_compression::lz4:
			case t9_compression::lz4_hc:
				return codec_lz4;
			case t9_compression::oodle_kraken:
			case t9_compression::oodle_mermaid:
			case t9_compression::oodle_selkie:
			case t9_compression::oodle_lzna:
				return codec_oodle;
			}

			throw std::runtime_error(std::format("unknown zone compression {}", static_cast<int>(compression)));
		}

		std::string read_t9_blocks(byte_reader& reader, const t9_platform_data& platform, const t9_size_data& size)
		{
			const auto codec = t9_block_codec(platform.compression);

			struct block_job
			{
				std::size_t position;
				std::string_view input;
				std::size_t out_offset;
				std::size_t out_size;
			};

			std::vector<block_job> jobs;
			std::size_t out_total = 0;

			while (true)
			{
				const auto position = reader.position();
				const auto stream = reader.read<t9_stream_header>();
				if (!stream.aligned_size)
				{
					break;
				}

				if (stream.offset != position)
				{
					throw std::runtime_error(std::format("block header at 0x{:X} has offset 0x{:X}", position, stream.offset));
				}

				if (!stream.decompressed_size)
				{
					const auto aligned_position = (reader.position() + 0x7FFFFF) & ~std::size_t(0x7FFFFF);
					reader.skip(aligned_position - reader.position());
					continue;
				}

				const auto block = reader.read_view(stream.aligned_size);
				if (stream.compressed_size > block.size())
				{
					throw std::runtime_error(std::format("block at 0x{:X} is larger than its aligned size", position));
				}

				jobs.push_back({position, block.substr(0, stream.compressed_size), out_total, stream.decompressed_size});
				out_total += stream.decompressed_size;
			}

			std::string result;
			result.resize(std::max<std::size_t>(out_total, size.size));
			result.resize(out_total);

			const auto run_range = [&](const std::size_t begin, const std::size_t end)
			{
				for (std::size_t i = begin; i < end; i++)
				{
					const auto& job = jobs[i];
					try
					{
						decompress_block(codec, job.input, result.data() + job.out_offset, job.out_size);
					}
					catch (const std::exception& e)
					{
						throw std::runtime_error(std::format("{} in block at 0x{:X}", e.what(), job.position));
					}
				}
			};

			if (jobs.size() >= 4 && codec != codec_none)
			{
				std::mutex err_mutex;
				std::exception_ptr first_err;
				zonetool::parallel::for_each(jobs.size(), 1, [&](const std::size_t begin, const std::size_t end)
				{
					try
					{
						run_range(begin, end);
					}
					catch (...)
					{
						std::lock_guard lock(err_mutex);
						if (!first_err)
						{
							first_err = std::current_exception();
						}
					}
				});

				if (first_err)
				{
					std::rethrow_exception(first_err);
				}
			}
			else
			{
				run_range(0, jobs.size());
			}

			return result;
		}

		std::string read_t9_patch_delta(const std::string_view data, const t9_platform_data& platform, const t9_size_data& size)
		{
			switch (platform.compression)
			{
			case t9_compression::bdelta_uncompressed:
				return std::string(data);
			case t9_compression::bdelta_zlib:
				return inflate_zlib(data, MAX_WBITS, size.size);
			}

			throw std::runtime_error(std::format("unsupported patch compression {}", static_cast<int>(platform.compression)));
		}

		void apply_t9_patch(const std::filesystem::path& path, const format& format, t9_file_header& header, std::string& zone)
		{
			const auto patch_path = std::filesystem::path(path).replace_extension(".fd");

			std::string data;
			if (!game_files::read(patch_path, data))
			{
				return;
			}

			byte_reader reader(data);
			reader.read<t9_patch_header>();
			const auto target = read_t9_header(reader, format);
			const auto base = read_t9_header(reader, format);

			if (std::memcmp(base.info.signature, header.info.signature, sizeof(header.info.signature)))
			{
				throw std::runtime_error("patch file is for another version of the zone");
			}

			zone = vcdiff::apply(read_t9_patch_delta(reader.rest(), target.platform, target.size), zone);
			if (zone.size() != target.size.size)
			{
				throw std::runtime_error(std::format("patched zone size 0x{:X} is not 0x{:X}", zone.size(), target.size.size));
			}

			header = target;
		}

		fastfile read_t9(const std::filesystem::path& path, const std::string_view data, const format& format)
		{
			if (format.block_count != t9_block_count)
			{
				throw std::runtime_error(std::format("T9 zones have {} blocks", t9_block_count));
			}

			byte_reader reader(data);
			auto header = read_t9_header(reader, format);
			if (header.platform.encrypted)
			{
				throw std::runtime_error("encrypted zones are not supported");
			}

			auto zone = read_t9_blocks(reader, header.platform, header.size);
			if (zone.size() != header.size.size)
			{
				throw std::runtime_error(std::format("zone size 0x{:X} does not match data size 0x{:X}", header.size.size, zone.size()));
			}

			apply_t9_patch(path, format, header, zone);

			fastfile file{};
			file.magic = std::string(format.unsigned_magic);
			file.version = header.version;
			file.is_signed = false;
			file.block_sizes.assign(std::begin(header.block_sizes), std::end(header.block_sizes));
			file.payload = std::move(zone);
			file.t9_header = header;
			return file;
		}

		void apply_t7_patch(const std::filesystem::path& path, t7_file_header& header, std::string& zone)
		{
			std::string data;
			if (!game_files::read(std::filesystem::path(path).replace_extension(".fd"), data))
			{
				return;
			}

			byte_reader reader(data);
			const auto target = reader.read<t7_file_header>();
			const auto base = reader.read<t7_file_header>();
			const auto header_size = reader.read<std::uint64_t>();
			const auto patch_version = reader.read<float>();
			const auto flags = reader.read<std::uint32_t>();
			reader.read<std::array<std::uint64_t, 3>>(); // largest target, source and delta window
			if (std::memcmp(target.magic, header.magic, sizeof(header.magic)) || target.version != header.version || target.platform.encrypted
				|| header_size != data.size() - reader.remaining() || patch_version != 1.0f || flags)
			{
				throw std::runtime_error(std::format("{}.fd is not a supported patch", path.stem().string()));
			}

			if (std::memcmp(&base, &header, sizeof(header))) // 0x1413F000B
			{
				throw std::runtime_error(std::format("{}.fd was made for another version of the zone", path.stem().string()));
			}

			zone = vcdiff::apply(read_t9_patch_delta(reader.rest(), target.platform, target.size), zone);
			if (zone.size() != target.size.size)
			{
				throw std::runtime_error(std::format("patched zone size 0x{:X} is not 0x{:X}", zone.size(), target.size.size));
			}

			header = target;
		}

		fastfile read_t7(const std::filesystem::path& path, const std::string_view data, const format& format)
		{
			if (format.block_count != t7_block_count)
			{
				throw std::runtime_error(std::format("T7 zones have {} blocks", t7_block_count));
			}

			byte_reader reader(data);
			auto header = reader.read<t7_file_header>();
			const auto magic = std::string(header.magic, sizeof(header.magic));
			if (magic != format.unsigned_magic)
			{
				throw std::runtime_error(std::format("unknown magic \"{}\"", magic));
			}

			if (header.version != format.version)
			{
				throw std::runtime_error(std::format("version {} is not {}", header.version, format.version));
			}

			if (header.platform.encrypted)
			{
				throw std::runtime_error("encrypted zones are not supported");
			}

			auto zone = read_t9_blocks(reader, header.platform, header.size);
			if (zone.size() != header.size.size)
			{
				throw std::runtime_error(std::format("zone size 0x{:X} does not match data size 0x{:X}", header.size.size, zone.size()));
			}

			apply_t7_patch(path, header, zone);

			fastfile file{};
			file.magic = magic;
			file.version = header.version;
			file.is_signed = false;
			file.block_sizes.assign(std::begin(header.block_sizes), std::end(header.block_sizes));
			file.payload = std::move(zone);
			file.t7_header = header;
			return file;
		}

		t8_file_header read_t8_header(byte_reader& reader, const format& format)
		{
			const auto header = reader.read<t8_file_header>();
			const auto magic = std::string(header.magic, sizeof(header.magic));
			if (magic != format.unsigned_magic)
			{
				throw std::runtime_error(std::format("unknown magic \"{}\"", magic));
			}

			if (header.version != format.version)
			{
				throw std::runtime_error(std::format("version 0x{:X} is not 0x{:X}", header.version, format.version));
			}

			return header;
		}

		void apply_t8_patch(const std::filesystem::path& path, const format& format, t8_file_header& header, std::string& zone)
		{
			const auto patch_path = std::filesystem::path(path).replace_extension(".fd");

			std::string data;
			if (!game_files::read(patch_path, data))
			{
				return;
			}

			byte_reader reader(data);
			const auto target = read_t8_header(reader, format);
			const auto base = reader.read<t8_file_header>();
			const auto patch = reader.read<t9_patch_header>();

			if (patch.size != 2 * sizeof(t8_file_header) + sizeof(t9_patch_header))
			{
				throw std::runtime_error(std::format("patch header size 0x{:X} is not valid", patch.size));
			}

			if (std::memcmp(&base, &header, sizeof(header)))
			{
				throw std::runtime_error("patch file is for another version of the zone");
			}

			zone = vcdiff::apply(read_t9_patch_delta(reader.rest(), target.platform, target.size), zone);
			if (zone.size() != target.size.size)
			{
				throw std::runtime_error(std::format("patched zone size 0x{:X} is not 0x{:X}", zone.size(), target.size.size));
			}

			header = target;
		}

		fastfile read_t8(const std::filesystem::path& path, const std::string_view data, const format& format)
		{
			if (format.block_count != t8_block_count)
			{
				throw std::runtime_error(std::format("T8 zones have {} blocks", t8_block_count));
			}

			byte_reader reader(data);
			auto header = read_t8_header(reader, format);
			if (header.platform.encrypted)
			{
				throw std::runtime_error("encrypted zones are not supported");
			}

			auto zone = read_t9_blocks(reader, header.platform, header.size);
			if (zone.size() != header.size.size)
			{
				throw std::runtime_error(std::format("zone size 0x{:X} does not match data size 0x{:X}", header.size.size, zone.size()));
			}

			apply_t8_patch(path, format, header, zone);

			fastfile file{};
			file.magic = std::string(format.unsigned_magic);
			file.version = header.version;
			file.is_signed = false;
			file.block_sizes.assign(std::begin(header.block_sizes), std::end(header.block_sizes));
			file.payload = std::move(zone);
			file.t8_header = header;
			return file;
		}
	}

	std::string read_iw7_asset_file(const std::filesystem::path& path, const XStreamFile& stream_file, const format& format)
	{
		std::ifstream stream(path, std::ios::binary);
		if (!stream)
		{
			throw std::runtime_error(std::format("cannot open {}", path.filename().string()));
		}

		std::string data(stream_file.offsetEnd - stream_file.offset, '\0');
		stream.seekg(static_cast<std::streamoff>(stream_file.offset));
		if (!stream.read(data.data(), static_cast<std::streamsize>(data.size())))
		{
			throw std::runtime_error(std::format("cannot read 0x{:X} bytes at 0x{:X} of {}", data.size(), stream_file.offset,
				path.filename().string()));
		}

		return decompress_iwc(strip_auth_blocks(data, format));
	}

	std::string decompress_s2_stream(const std::string_view data)
	{
		byte_reader reader(data);
		const auto total_size = reader.read<std::uint64_t>();
		const auto flags = reader.read<std::array<std::uint8_t, 4>>();
		return decompress_blocks<std::uint32_t>(reader, total_size, s2_block_codec(flags[3]));
	}

	fastfile read(const std::filesystem::path& path, const format& format)
	{
		std::string data;
		if (!game_files::read(path, data))
		{
			throw std::runtime_error("cannot read file");
		}

		if (format.container == container::t9)
		{
			return read_t9(path, data, format);
		}

		if (format.container == container::t7)
		{
			return read_t7(path, data, format);
		}

		if (format.container == container::t8)
		{
			return read_t8(path, data, format);
		}

		struct
		{
			char magic[8];
			std::uint32_t version;
			std::uint32_t s2_version;
		} identity{};
		byte_reader(data).read(&identity, sizeof(identity));

		fastfile file{};
		file.magic = std::string(identity.magic, sizeof(identity.magic));
		file.version = format.container == container::s2 ? identity.s2_version : identity.version;

		if (file.magic == format.signed_magic)
		{
			file.is_signed = true;
		}
		else if (file.magic != format.unsigned_magic)
		{
			throw std::runtime_error(std::format("unknown magic \"{}\"", file.magic));
		}

		if (file.version != format.version)
		{
			throw std::runtime_error(std::format("version {} is not {}", file.version, format.version));
		}

		byte_reader reader(data);
		switch (format.container)
		{
		case container::s1:
			read_s1(reader, format, file);
			break;
		case container::iw7:
			read_iw7(reader, format, file);
			break;
		case container::s2:
			read_s2(reader, format, file);
			break;
		case container::iw8:
			file.iw8_header = read_iw8<iw8_file_header>(path, reader, format, file);
			break;
		case container::s4:
			file.s4_header = read_iw8<s4_file_header>(path, reader, format, file);
			break;
		case container::iw9:
			file.iw9_header = read_iw8<iw9_file_header>(path, reader, format, file);
			break;
		case container::jup:
			file.jup_header = read_iw8<jup_file_header>(path, reader, format, file);
			break;
		case container::iw3:
			read_iw3(reader, format, file);
			break;
		case container::iw4:
			read_iw4(reader, format, file);
			break;
		}

		return file;
	}

	namespace
	{
		constexpr std::size_t s2_block_size = 0x10000;
		constexpr std::uint8_t s2_write_codec = 3;

		template <typename T>
		void append(std::string& output, const T& value)
		{
			output.append(reinterpret_cast<const char*>(&value), sizeof(T));
		}

		template <typename T>
		void write_t9_chunk(std::string& data, const T& value)
		{
			if (data.size() < sizeof(T))
			{
				throw std::runtime_error(std::format("header chunk has 0x{:X} bytes, not 0x{:X}", data.size(), sizeof(T)));
			}

			std::memcpy(data.data(), &value, sizeof(T));
		}

		void append_stream_keys(std::string& output, const std::vector<XStreamFileKey>& keys)
		{
			output.append(reinterpret_cast<const char*>(keys.data()), keys.size() * sizeof(XStreamFileKey));
		}

		template <typename Work>
		void run_parallel(const std::size_t count, const Work& work)
		{
			const auto worker_count = std::max(1u, std::min<unsigned>(utils::flags::get_thread_count(), static_cast<unsigned>(count)));
			std::atomic_size_t next{};

			const auto run = [&]
			{
				for (auto index = next++; index < count; index = next++)
				{
					work(index);
				}
			};

			std::vector<std::thread> workers;
			for (auto i = 1u; i < worker_count; i++)
			{
				workers.emplace_back(run);
			}

			run();
			for (auto& worker : workers)
			{
				worker.join();
			}
		}

		std::size_t s2_block_count(const std::string_view data)
		{
			return (data.size() + s2_block_size - 1) / s2_block_size;
		}

		std::string compress_s2_block(const std::string_view data, const std::size_t index)
		{
			const auto source = data.substr(index * s2_block_size, s2_block_size);
			std::string block(LZ4_compressBound(static_cast<int>(source.size())), '\0');

			const auto size = LZ4_compress_HC(source.data(), block.data(), static_cast<int>(source.size()),
				static_cast<int>(block.size()), 9);
			if (size <= 0)
			{
				throw std::runtime_error("lz4 compression failed");
			}

			block.resize(size);
			return block;
		}

		std::string make_s2_container(const std::string_view data, const std::vector<std::string>& blocks)
		{
			std::string container;
			append(container, static_cast<std::uint64_t>(data.size()));
			container.append({0, 0, 1, static_cast<char>(s2_write_codec)});
			for (std::size_t i = 0; i < blocks.size(); i++)
			{
				const auto decompressed_size = std::min(s2_block_size, data.size() - i * s2_block_size);
				append(container, static_cast<std::uint32_t>(blocks[i].size()));
				append(container, static_cast<std::uint32_t>(decompressed_size));
				container.append(blocks[i]);
				container.append(((blocks[i].size() + 3) & ~std::size_t(3)) - blocks[i].size(), '\0');
			}

			return container;
		}

		std::string compress_s2_container(const std::string_view data)
		{
			std::vector<std::string> blocks(s2_block_count(data));
			run_parallel(blocks.size(), [&](const std::size_t index)
			{
				blocks[index] = compress_s2_block(data, index);
			});

			return make_s2_container(data, blocks);
		}

		std::string compress_s2_stream(const std::string_view data)
		{
			std::vector<std::string> blocks(s2_block_count(data));
			for (std::size_t i = 0; i < blocks.size(); i++)
			{
				blocks[i] = compress_s2_block(data, i);
			}

			return make_s2_container(data, blocks);
		}

		std::string make_s2_zone(const format& format, const fastfile& file, const std::string_view payload)
		{
			const auto container = compress_s2_container(payload);

			s2_file_header header{};
			std::memcpy(header.magic, format.unsigned_magic.data(), sizeof(header.magic));
			header.header_version = s2_header_version;
			header.version = format.version;
			header.compress = 1;
			header.compress_type = 2;
			header.stream_compress_type = 2;
			header.unknown = 0;
			header.unknown2 = static_cast<std::uint32_t>(s2_block_size);
			header.stream_key_count = static_cast<std::uint32_t>(file.stream_keys.size());

			std::string output;
			append(output, header);
			append_stream_keys(output, file.stream_keys);
			append(output, static_cast<std::uint32_t>(file.shared_stream_keys.size()));
			append_stream_keys(output, file.shared_stream_keys);

			const auto file_size = output.size() + 2 * sizeof(std::uint64_t) + 3 * sizeof(std::uint64_t)
				+ format.block_count * sizeof(std::uint64_t) + container.size();
			append(output, static_cast<std::uint64_t>(file_size));
			append(output, static_cast<std::uint64_t>(file_size));
			append(output, static_cast<std::uint64_t>(payload.size()));
			append(output, std::uint64_t{});
			append(output, static_cast<std::uint64_t>(format.block_count));
			for (std::size_t i = 0; i < format.block_count; i++)
			{
				append(output, i < file.block_sizes.size() ? file.block_sizes[i] : std::uint64_t{});
			}

			output.append(container);
			return output;
		}

		std::size_t next_stream_batch(const std::span<const std::filesystem::path> streams, std::size_t index)
		{
			std::uintmax_t size{};
			while (index < streams.size() && size < 0x10000000)
			{
				size += std::filesystem::file_size(streams[index++]);
			}

			return index;
		}

		std::vector<std::string> read_stream_batch(const std::span<const std::filesystem::path> streams)
		{
			std::vector<std::string> data(streams.size());
			for (std::size_t i = 0; i < streams.size(); i++)
			{
				if (!utils::io::read_file(streams[i].string(), &data[i]))
				{
					throw std::runtime_error(std::format("cannot read \"{}\"", streams[i].string()));
				}
			}

			return data;
		}
	}

	void write_s2(const std::filesystem::path& path, const format& format, const fastfile& file, const std::string_view payload)
	{
		if (format.container != container::s2)
		{
			throw std::runtime_error("write_s2 needs the s2 container");
		}

		if (file.is_signed)
		{
			throw std::runtime_error("signed s2 zones are not supported");
		}

		std::filesystem::create_directories(path.parent_path());
		if (!utils::io::write_file(path.string(), make_s2_zone(format, file, payload)))
		{
			throw std::runtime_error(std::format("cannot write \"{}\"", path.string()));
		}
	}

	namespace
	{
		constexpr std::size_t iw8_block_size = 0x10000;
		constexpr std::uint8_t iw8_oodle_block_type = 6;

		std::string compress_iw8_iwc(const std::string_view data)
		{
			std::vector<std::string> blocks((data.size() + iw8_block_size - 1) / iw8_block_size);
			run_parallel(blocks.size(), [&](const std::size_t index)
			{
				blocks[index] = oodle::compress(data.substr(index * iw8_block_size, iw8_block_size));
			});

			std::string output;
			output.push_back(2);
			output.append("IWC");
			append(output, static_cast<std::uint32_t>(data.size()));
			append(output, static_cast<std::uint32_t>(iw8_block_size | (iw8_oodle_block_type << 24)));
			for (std::size_t i = 0; i < blocks.size(); i++)
			{
				append(output, static_cast<std::uint32_t>(blocks[i].size()));
				append(output, static_cast<std::uint32_t>(std::min(iw8_block_size, data.size() - i * iw8_block_size)));
				append(output, std::uint32_t{});
				output.append(blocks[i]);
				output.append(((blocks[i].size() + 3) & ~std::size_t(3)) - blocks[i].size(), '\0');
			}

			return output;
		}

		std::string store_iw8_iwc(const std::string_view data)
		{
			std::string output;
			output.push_back(1);
			output.append("IWC");
			output.append(data);
			return output;
		}
	}

	namespace
	{
		template <typename Header>
		void write_iw8_header(const std::filesystem::path& path, const format& format, const fastfile& file, Header header,
			const std::string_view payload)
		{
			const auto resident = file.is_compressed ? compress_iw8_iwc(payload) : store_iw8_iwc(payload);

			std::memcpy(header.magic, format.unsigned_magic.data(), sizeof(header.magic));
			header.header_version = format.version;
			header.xfile_version = expected_xfile_version<Header>(header.transient_file_type);
			header.dash_compress_build = 0;
			header.dash_encrypt_build = 0;
			header.resident_part_size = static_cast<std::uint32_t>(resident.size());
			header.resident_hash = 0;
			header.size = payload.size();
			for (std::size_t i = 0; i < std::size(header.block_sizes); i++)
			{
				header.block_sizes[i] = i < file.block_sizes.size() ? file.block_sizes[i] : 0;
			}

			std::string output;
			append(output, header);
			if constexpr (std::is_same_v<Header, jup_file_header>)
			{
				if (file.jup_sections.empty())
				{
					append(output, jup_file_sections{{'T', 'A', 'F', 'F'}, 2, 0xFD3D473D, 0x18, {1, 0x02DD4B0B, 0xDA341555, 0x6A886171, 0xB2C0F15D, 0x018108A4},
						0xC95C6B9C, 0x10, {1, 0, 0x3C29CF2C, 0x32B99E28}}); // stock 14468 of 14964 zones
				}
				else
				{
					output.append(file.jup_sections);
				}

				output.append(file.jup_asset_table);
			}

			output.append(resident);

			std::filesystem::create_directories(path.parent_path());
			if (!utils::io::write_file(path.string(), output))
			{
				throw std::runtime_error(std::format("cannot write \"{}\"", path.string()));
			}
		}
	}

	void write_iw8(const std::filesystem::path& path, const format& format, const fastfile& file, const std::string_view payload)
	{
		switch (format.container)
		{
		case container::iw8:
			write_iw8_header(path, format, file, file.iw8_header, payload);
			break;
		case container::s4:
			write_iw8_header(path, format, file, file.s4_header, payload);
			break;
		case container::iw9:
			write_iw8_header(path, format, file, file.iw9_header, payload);
			break;
		case container::jup:
			write_iw8_header(path, format, file, file.jup_header, payload);
			break;
		default:
			throw std::runtime_error("write_iw8 needs the iw8, s4, iw9 or jup container");
		}
	}

	void write_t9(const std::filesystem::path& path, const format& format, const fastfile& file, const std::string_view payload)
	{
		if (format.container != container::t9)
		{
			throw std::runtime_error("write_t9 needs the t9 container");
		}

		auto header = file.t9_header;
		if (header.chunks.empty())
		{
			throw std::runtime_error("write_t9 needs the header chunks of a stock zone");
		}

		header.version = format.version;
		header.platform.compression = t9_compression::oodle_kraken;
		header.platform.encrypted = 0;
		header.size.size = payload.size();
		std::memset(header.info.signature, 0, sizeof(header.info.signature));
		for (std::size_t i = 0; i < t9_block_count; i++)
		{
			header.block_sizes[i] = i < file.block_sizes.size() ? file.block_sizes[i] : 0;
		}

		std::string output(format.unsigned_magic);
		append(output, static_cast<std::uint32_t>(header.chunks.size()));
		for (auto& chunk : header.chunks)
		{
			switch (chunk.type)
			{
			case t9_chunk::version:
				write_t9_chunk(chunk.data, header.version);
				break;
			case t9_chunk::platform_data:
				write_t9_chunk(chunk.data, header.platform);
				break;
			case t9_chunk::size_data:
				write_t9_chunk(chunk.data, header.size);
				break;
			case t9_chunk::block_sizes:
				write_t9_chunk(chunk.data, header.block_sizes);
				break;
			case t9_chunk::fastfile_info:
				write_t9_chunk(chunk.data, header.info);
				break;
			}

			append(output, chunk.type);
			append(output, static_cast<std::uint32_t>(chunk.data.size()));
			output.append(chunk.data);
		}

		for (std::size_t offset = 0; offset < payload.size(); offset += t9_block_size)
		{
			const auto block = payload.substr(offset, t9_block_size);
			const auto compressed = oodle::compress(block);

			t9_stream_header stream{};
			stream.compressed_size = static_cast<std::uint32_t>(compressed.size());
			stream.decompressed_size = static_cast<std::uint32_t>(block.size());
			stream.aligned_size = (stream.compressed_size + 3) & ~3u;
			stream.offset = static_cast<std::uint32_t>(output.size());
			append(output, stream);
			output.append(compressed);
			output.append(stream.aligned_size - stream.compressed_size, '\0');
		}

		append(output, t9_stream_header{});
		output.resize((output.size() + 0x3F) & ~std::size_t(0x3F));

		std::filesystem::create_directories(path.parent_path());
		if (!utils::io::write_file(path.string(), output))
		{
			throw std::runtime_error(std::format("cannot write \"{}\"", path.string()));
		}
	}

	void write_t7(const std::filesystem::path& path, const format& format, const fastfile& file, const std::string_view payload)
	{
		if (format.container != container::t7)
		{
			throw std::runtime_error("write_t7 needs the t7 container");
		}

		auto header = file.t7_header;
		std::memcpy(header.magic, format.unsigned_magic.data(), sizeof(header.magic));
		header.version = format.version;
		header.platform.compression = t9_compression::zlib;
		header.platform.encrypted = 0;
		header.size.size = payload.size();
		std::memset(header.info.signature, 0, sizeof(header.info.signature));
		for (std::size_t i = 0; i < t7_block_count; i++)
		{
			header.block_sizes[i] = i < file.block_sizes.size() ? file.block_sizes[i] : 0;
		}

		const std::size_t block_size = 0x381B0; // fits the 0x40000 inflate buffer (0x1413EF018)
		const auto block_count = (payload.size() + block_size - 1) / block_size;
		std::vector<std::string> blocks(block_count);
		run_parallel(block_count, [&](const std::size_t index)
		{
			blocks[index] = utils::compression::zlib::compress(std::string(payload.substr(index * block_size, block_size)));
		});

		if (std::ranges::any_of(blocks, [](const std::string& block) { return block.empty(); }))
		{
			throw std::runtime_error("zlib compression failed");
		}

		std::string output;
		append(output, header);
		for (std::size_t i = 0; i < block_count; i++)
		{
			t9_stream_header stream{};
			stream.compressed_size = static_cast<std::uint32_t>(blocks[i].size());
			stream.decompressed_size = static_cast<std::uint32_t>(std::min(block_size, payload.size() - i * block_size));
			stream.aligned_size = (stream.compressed_size + 3) & ~3u;

			const auto section_end = (output.size() / 0x800000 + 1) * 0x800000;
			if (output.size() + 2 * sizeof(t9_stream_header) + stream.aligned_size > section_end)
			{
				auto skip = stream;
				skip.decompressed_size = 0;
				skip.offset = static_cast<std::uint32_t>(output.size());
				append(output, skip);
				output.resize(section_end);
			}

			stream.offset = static_cast<std::uint32_t>(output.size());
			append(output, stream);
			output.append(blocks[i]);
			output.append(stream.aligned_size - stream.compressed_size, '\0');
		}

		append(output, t9_stream_header{});
		output.resize((output.size() + 0x30 + 0x3F) & ~std::size_t(0x3F));

		std::filesystem::create_directories(path.parent_path());
		if (!utils::io::write_file(path.string(), output))
		{
			throw std::runtime_error(std::format("cannot write \"{}\"", path.string()));
		}
	}

	std::vector<stream_location> write_s2_pak(const std::filesystem::path& path, const std::string_view header,
		const std::span<const std::filesystem::path> streams)
	{
		std::filesystem::create_directories(path.parent_path());
		std::ofstream output(path, std::ios::binary | std::ios::trunc);
		output.write(header.data(), header.size());

		std::vector<stream_location> locations;
		locations.reserve(streams.size());

		std::uint64_t offset = header.size();
		for (std::size_t first = 0; first < streams.size();)
		{
			const auto batch = streams.subspan(first, next_stream_batch(streams, first) - first);
			const auto data = read_stream_batch(batch);

			std::vector<std::string> entries(batch.size());
			run_parallel(entries.size(), [&](const std::size_t index)
			{
				entries[index] = compress_s2_stream(data[index]);
			});

			for (const auto& entry : entries)
			{
				locations.emplace_back(offset, static_cast<std::uint32_t>(entry.size()));
				output.write(entry.data(), entry.size());
				offset += entry.size();
			}

			first += batch.size();
		}

		if (!output)
		{
			throw std::runtime_error(std::format("cannot write \"{}\"", path.string()));
		}

		return locations;
	}
}
