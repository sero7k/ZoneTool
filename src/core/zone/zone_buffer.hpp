#pragma once
#include "../game_mode.hpp"
#include "../xfile/structs.hpp"

#include <stack>
#include <bitset>

namespace zonetool
{
	struct sub_zone_buffer
	{
		std::size_t start;
		std::size_t end;
		std::size_t ptr;
		std::uint8_t stream;
	};

	class zone_buffer
	{
	public:
		zone_buffer();
		~zone_buffer();
		
		zone_buffer(const std::vector<std::uint8_t>& data);
		zone_buffer(const std::size_t size);

		zone_buffer(const zone_buffer&) = delete;
		zone_buffer& operator=(const zone_buffer&) = delete;

		game::game_mode mode = game::h1;

		std::uint32_t zone_stream_runtime;

		std::uint64_t data_mask;

		std::uint64_t data_following;
		std::uint64_t data_offset;
		std::uint64_t data_ptr;
		std::uint64_t data_shared; // iw7
		
		void init();
		void set_fields(std::uint32_t zone_stream_runtime_, std::uint64_t data_mask_, std::uint32_t data_following_, std::uint32_t data_offset_, std::uint32_t data_ptr_, std::uint32_t data_shared_ = 0);

		std::size_t get_stream_pos()
		{
			return this->current_position();
		}

		std::size_t create_data_ptr(const std::uint32_t data = 0x0, const std::uint8_t stream = 0xF, std::uint64_t mask = 0);

		template <typename T>
		T* get_zone_pointer(const std::uint8_t stream, const std::size_t ptr)
		{
			if (this->mode == game::iw7 || this->mode == game::s2 || this->mode == game::iw8 || this->mode == game::s4 || this->mode == game::iw9 || this->mode == game::jup || this->mode == game::t10 || this->mode == game::sat)
			{
				return reinterpret_cast<T*>(create_data_ptr(0x0, stream, 0x0) | ((ptr + 1) & 0x0FFFFFFFFFFFFFF));
			}

			return reinterpret_cast<T*>(create_data_ptr(0x0, stream, this->data_mask) | ((ptr + 1) & 0x0FFFFFFFFFFFFFF));
		}

		template <typename T = char>
		T* at()
		{
			return reinterpret_cast<T*>(this->buffer_ + this->pos_);
		}

		template <typename T>
		T* find_sub_buffer(const T* data, const std::size_t size = 0)
		{
			const auto ptr = reinterpret_cast<std::size_t>(data);
			auto buffer = this->sub_zone_buffers_.upper_bound(ptr);
			if (buffer == this->sub_zone_buffers_.begin())
			{
				return nullptr;
			}

			--buffer;
			if (ptr >= buffer->second.end || ptr + size > buffer->second.end)
			{
				return nullptr;
			}

			const auto offset = ptr - buffer->second.start;
			return this->get_zone_pointer<T>(buffer->second.stream, buffer->second.ptr + offset);
		}

		template <typename T>
		void insert_sub_buffer(const T* data, const std::size_t count, const std::size_t size = sizeof(T))
		{
			sub_zone_buffer buffer{};
			buffer.start = reinterpret_cast<std::size_t>(data);
			buffer.end = buffer.start + size * count;
			buffer.ptr = this->current_position();
			buffer.stream = this->stream_;
			if (buffer.start == buffer.end || this->find_sub_buffer(data, size * count))
			{
				return;
			}

			auto contained = this->sub_zone_buffers_.lower_bound(buffer.start);
			while (contained != this->sub_zone_buffers_.end() && contained->second.end <= buffer.end)
			{
				contained = this->sub_zone_buffers_.erase(contained);
			}

			this->sub_zone_buffers_.insert_or_assign(buffer.start, buffer);
		}

		template <typename T>
		T* write_s(const std::size_t alignment, T* data, const std::size_t count = 1, 
			const std::size_t size = sizeof(T), T** out_pointer = nullptr)
		{
			if (this->stream_ != this->zone_stream_runtime)
			{
				if (!data)
				{
					return nullptr;
				}

				const auto found = this->find_sub_buffer(data);
				if (found != nullptr)
				{
					return found;
				}
			}

			if (alignment >= sizeof(long long) - 1)
			{
				if (alignof(T) - 1 > alignment)
				{
					printf(
						"[zonebuffer]: There is an alignment issue somewhere! alignof(T) is higher than the specified amount!\n");
				}

				if (alignment % 2 == 0)
				{
					printf(
						"[zonebuffer]: There is an alignment issue somewhere! alignment is an even number (%llu)!\n",
						alignment);
				}
			}

			this->align(alignment);

			if (out_pointer)
			{
				*out_pointer = this->at<T>();
			}

			if (this->stream_ != this->zone_stream_runtime)
			{
				this->insert_sub_buffer(data, count, size);
				this->write_stream(data, size, count);
			}

			return reinterpret_cast<T*>(this->data_following);
		}

		void init_streams(const std::size_t num_streams);

		void write_stream(const void* data, std::size_t size, std::size_t count);
		void write_stream(const void* data, std::size_t size);

		char* write_str(const char* _str);
		char* write_str(const std::string& _str);
		char* write_str_raw(const std::string& _str);
		void write_raw(const void* data, std::size_t size);

		template <typename T>
		T* write(T* data, const std::size_t count = 1)
		{
			const auto dest = this->at<T>();
			this->write_stream(data, sizeof(T), count);
			return dest;
		}

		std::uint8_t* buffer();
		std::size_t size();
		void clear();

		void align(const std::size_t alignment);
		void inc_stream(const std::uint8_t stream, const std::size_t size);
		void push_stream(const std::uint8_t stream);
		void set_heap_streams(std::vector<std::uint8_t> streams);
		void open_heap();
		std::pair<std::uint32_t, std::uint32_t> close_heap(); // size, alignment
		bool has_heap() const;
		void set_temp_stream(const std::uint8_t stream);
		void set_pop_aligned_stream(const std::uint8_t stream, const std::size_t alignment);
		void set_unread_stream(const std::uint8_t stream);
		void track_preload_walk(std::size_t position = 0);
		std::size_t preload_walk_position() const;
		bool writes_file_bytes() const;
		void pop_stream();

		std::uint8_t current_stream();
		std::uint32_t current_stream_offset();
		std::uint32_t stream_offset(const std::uint8_t stream);
		std::uint32_t stream_position(const std::uint8_t stream);

		std::uint32_t write_scriptstring(const char* str);
		const char* get_scriptstring(const std::size_t idx);
		std::size_t scriptstring_count();

		std::uint8_t write_depthstencilstatebit(const std::size_t bits);
		std::size_t get_depthstencilstatebit(const std::size_t idx);
		std::size_t depthstencilstatebit_count();

		std::uint8_t write_blendstatebits(const std::array<std::uint32_t, 4>& bits);
		std::array<std::uint32_t, 4> get_blendstatebits(std::size_t idx);
		std::size_t blendstatebits_count();

		void write_streamfile(const std::size_t stream);
		std::size_t get_streamfile(const std::size_t idx);
		std::size_t streamfile_count();

		void write_shared_stream_key(const XStreamFileKey& key);
		const std::vector<XStreamFileKey>& shared_stream_keys() const;

		std::uint8_t write_ppas(const std::uint32_t sz);
		std::uint32_t get_ppas(const std::size_t idx);
		std::size_t ppas_count();

		std::uint8_t write_poas(const std::uint32_t sz);
		std::uint32_t get_poas(const std::size_t idx);
		std::size_t poas_count();

		std::uint8_t write_vas(const std::uint32_t sz);
		std::uint32_t get_vas(const std::size_t idx);
		std::size_t vas_count();

		std::uint8_t write_sas(const std::uint32_t sz);
		std::uint32_t get_sas(const std::size_t idx);
		std::size_t sas_count();

		template <typename T>
		void insert_pointer(T* ptr)
		{
			*reinterpret_cast<std::size_t*>(ptr) = static_cast<std::size_t>(this->data_ptr);
		}

		template <typename T>
		void clear_pointer(T* ptr)
		{
			*reinterpret_cast<std::size_t*>(ptr) = static_cast<std::size_t>(this->data_following);
		}

		void save(const std::string& filename, bool use_zone_path = true);

		std::vector<std::uint8_t> compress_zlib(bool compress_blocks = false);
		std::vector<std::uint8_t> compress_zstd();
		std::vector<std::uint8_t> compress_lz4();

	private:
		static constexpr std::size_t commit_chunk_size = 16ull * 1024 * 1024;

		std::uint8_t* buffer_ = nullptr;
		std::size_t committed_ = 0;
		std::size_t pos_ = 0;
		std::size_t length_ = 0;

		void reserve_buffer(std::size_t size);
		void ensure_committed(std::size_t required);
		void release_buffer();

		std::uint8_t stream_;
		std::optional<std::uint8_t> temp_stream_;
		std::optional<std::uint8_t> pop_aligned_stream_;
		std::size_t pop_alignment_ = 0;
		std::optional<std::uint8_t> unread_stream_;
		std::size_t temp_peak_ = 0;
		std::vector<std::size_t> temp_saved_positions_;
		std::optional<std::size_t> preload_walk_position_;

		struct heap
		{
			std::size_t position;
			std::size_t alignment;
		};

		bool in_preload_walk_stream() const;
		bool is_heap_stream() const;
		std::size_t& current_position();

		std::int32_t shift_size_;
		std::size_t stream_count_;

		std::vector<std::size_t> zone_streams_;
		std::vector<std::uint8_t> heap_streams_; // an open heap replaces these streams
		std::vector<heap> heaps_;
		std::stack<std::uint8_t> stream_stack_;

		std::vector<const char*> script_strings_;
		std::unordered_map<std::string_view, std::uint32_t> script_string_lookup_;
		std::optional<std::uint32_t> null_script_string_;

		std::vector<std::size_t> depth_stencil_state_bits_;
		std::vector<std::array<std::uint32_t, 4>> blend_state_bits_;

		std::vector<std::uint32_t> ppas_;
		std::vector<std::uint32_t> poas_;
		std::vector<std::uint32_t> vas_;
		std::vector<std::uint32_t> sas_;

		std::vector<std::size_t> stream_files_;
		std::vector<XStreamFileKey> shared_stream_keys_;

		void write_data(const void* data, const std::size_t size, const std::size_t count);
		void write_data(const void* data, const std::size_t size);

		void init_script_strings();

		std::map<std::size_t, sub_zone_buffer> sub_zone_buffers_;
		std::unordered_map<std::string, char*> shared_strings_;

		char* write_shared_str(const std::string& str);

	};
}
