#include <std_include.hpp>
#include "zone_buffer.hpp"
#include "zone_memory.hpp"

#include "../log.hpp"
#include "../io/filesystem.hpp"
#include "../formats/compression.hpp"

namespace zonetool
{
	zone_buffer::zone_buffer()
	{
		this->init();
		this->reserve_buffer(max_zone_size);
	}

	zone_buffer::~zone_buffer()
	{
		this->clear();
	}

	zone_buffer::zone_buffer(const std::vector<std::uint8_t>& data)
	{
		this->init();
		if (!data.empty())
		{
			this->reserve_buffer(data.size());
			this->ensure_committed(data.size());
			std::memcpy(this->buffer_, data.data(), data.size());
			this->pos_ = data.size();
		}
	}

	zone_buffer::zone_buffer(const std::size_t size)
	{
		this->init();
		this->reserve_buffer(size);
	}

	void zone_buffer::reserve_buffer(const std::size_t size)
	{
		this->release_buffer();
		if (size == 0)
		{
			return;
		}

		this->buffer_ = static_cast<std::uint8_t*>(VirtualAlloc(nullptr, size, MEM_RESERVE, PAGE_READWRITE));
		if (!this->buffer_)
		{
			throw std::runtime_error(std::format("cannot reserve 0x{:X} bytes of zone buffer", size));
		}

		this->length_ = size;
		this->pos_ = 0;
		this->committed_ = 0;
	}

	void zone_buffer::ensure_committed(const std::size_t required)
	{
		if (required <= this->committed_)
		{
			return;
		}

		const auto target = std::min(this->length_,
			(required + commit_chunk_size - 1) & ~(commit_chunk_size - 1));
		const auto delta = target - this->committed_;
		if (!VirtualAlloc(this->buffer_ + this->committed_, delta, MEM_COMMIT, PAGE_READWRITE))
		{
			throw std::runtime_error(std::format("cannot commit 0x{:X} bytes of zone buffer", target));
		}

		this->committed_ = target;
	}

	void zone_buffer::release_buffer()
	{
		if (this->buffer_)
		{
			VirtualFree(this->buffer_, 0, MEM_RELEASE);
			this->buffer_ = nullptr;
		}

		this->committed_ = 0;
		this->length_ = 0;
		this->pos_ = 0;
	}

	void zone_buffer::init()
	{
		this->clear();

		this->set_fields(2,
			0xFDFDFDF000000000,
			static_cast<std::uint32_t>(-1),
			static_cast<std::uint32_t>(-3),
			static_cast<std::uint32_t>(-2));
	}

	void zone_buffer::set_fields(std::uint32_t zone_stream_runtime_, std::uint64_t data_mask_, std::uint32_t data_following_, std::uint32_t data_offset_, std::uint32_t data_ptr_, std::uint32_t data_shared_)
	{
		this->zone_stream_runtime = zone_stream_runtime_;

		this->data_mask = data_mask_;

		this->data_following = this->create_data_ptr(data_following_, 0xF, this->data_mask);
		this->data_offset = this->create_data_ptr(data_offset_, 0xF, this->data_mask);
		this->data_ptr = this->create_data_ptr(data_ptr_, 0xF, this->data_mask);
		this->data_shared = this->create_data_ptr(data_shared_, 0xF, this->data_mask);
	}

	std::size_t zone_buffer::create_data_ptr(const std::uint32_t data, const std::uint8_t stream, std::uint64_t mask)
	{
		return mask | data | (static_cast<std::size_t>(stream) & 0x0F) << 32;
	}

	void zone_buffer::set_unread_stream(const std::uint8_t stream)
	{
		this->unread_stream_ = stream;
	}

	void zone_buffer::track_preload_walk(const std::size_t position)
	{
		this->preload_walk_position_ = position;
	}

	std::size_t zone_buffer::preload_walk_position() const
	{
		return this->preload_walk_position_.value_or(0);
	}

	bool zone_buffer::in_preload_walk_stream() const
	{
		return this->preload_walk_position_ && (this->temp_stream_ == this->stream_ || this->pop_aligned_stream_ == this->stream_);
	}

	bool zone_buffer::writes_file_bytes() const
	{
		return this->stream_ != this->zone_stream_runtime && this->stream_ != this->unread_stream_;
	}

	void zone_buffer::set_temp_stream(const std::uint8_t stream)
	{
		this->temp_stream_ = stream;
	}

	void zone_buffer::set_pop_aligned_stream(const std::uint8_t stream, const std::size_t alignment)
	{
		this->pop_aligned_stream_ = stream;
		this->pop_alignment_ = alignment;
	}

	void zone_buffer::init_streams(const std::size_t streams)
	{
		this->stream_count_ = streams;
		this->zone_streams_.resize(streams);

		this->shift_size_ = 32;

		for (auto i = 31ull; i > 0; i--)
		{
			if (std::bitset<sizeof(std::size_t) * 8>(this->stream_count_).test(i))
			{
				this->shift_size_ -= (static_cast<std::uint32_t>(i) + 1);
				break;
			}
		}
	}

	void zone_buffer::write_data(const void* data, const std::size_t size, const std::size_t count)
	{
		const auto total = size * count;
		if (total + this->pos_ > this->length_)
		{
			ZONETOOL_ERROR("No more space left in zone buffer.");
			return;
		}

		if (total > 0)
		{
			this->ensure_committed(this->pos_ + total);
			std::memcpy(this->buffer_ + this->pos_, data, total);
			this->pos_ += total;
		}
	}

	void zone_buffer::write_data(const void* data, const std::size_t size)
	{
		this->write_data(data, size, 1);
	}

	void zone_buffer::write_stream(const void* data, const std::size_t size, const std::size_t count)
	{
		if (this->in_preload_walk_stream())
		{
			*this->preload_walk_position_ += size * count;
		}

		if (!this->writes_file_bytes())
		{
			this->ensure_committed(std::min(this->pos_ + size * count, this->length_)); // callers write to the returned pointer
			if (this->stream_count_ > 0)
			{
				this->current_position() += size * count;
			}

			return;
		}

		this->write_data(data, size, count);

		if (this->stream_count_ > 0)
		{
			this->current_position() += size * count;
		}
	}

	void zone_buffer::write_stream(const void* data, const std::size_t size)
	{
		return this->write_stream(data, size, 1);
	}

	char* zone_buffer::write_str(const char* str)
	{
		if (this->mode == game::iw8 || this->mode == game::s4 || this->mode == game::iw9 || this->mode == game::jup || this->mode == game::t10 || this->mode == game::sat)
		{
			return this->write_shared_str(str);
		}

		return const_cast<char*>(this->write_s(0, str, 1, strlen(str) + 1));

		//this->write_stream(str, strlen(str) + 1);
		//return reinterpret_cast<char*>(this->data_following);
	}

	char* zone_buffer::write_str(const std::string& str)
	{
		if (this->mode == game::iw8 || this->mode == game::s4 || this->mode == game::iw9 || this->mode == game::jup || this->mode == game::t10 || this->mode == game::sat)
		{
			return this->write_shared_str(str);
		}

		this->write_stream(str.data(), str.size() + 1);
		return reinterpret_cast<char*>(this->data_following);
	}

	char* zone_buffer::write_shared_str(const std::string& str)
	{
		if (const auto found = this->shared_strings_.find(str); found != this->shared_strings_.end())
		{
			return found->second;
		}

		if (this->stream_ != this->zone_stream_runtime && !(this->temp_stream_ && this->stream_ == *this->temp_stream_))
		{
			this->shared_strings_.emplace(str, this->get_zone_pointer<char>(this->stream_, this->current_position()));
		}

		this->write_stream(str.data(), str.size() + 1);
		return reinterpret_cast<char*>(this->data_shared);
	}

	char* zone_buffer::write_str_raw(const std::string& str)
	{
		return write_str(str);
	}

	void zone_buffer::write_raw(const void* data, const std::size_t size)
	{
		this->write_data(data, size);
	}

	std::uint8_t* zone_buffer::buffer()
	{
		return this->buffer_;
	}

	std::size_t zone_buffer::size()
	{
		return this->pos_;
	}

	void zone_buffer::clear()
	{
		this->stream_ = 0;
		this->shift_size_ = 0;
		this->stream_count_ = 0;

		this->pos_ = 0;
		this->length_ = 0;

		this->sub_zone_buffers_.clear();
		this->shared_strings_.clear();
		this->init_script_strings();
		this->depth_stencil_state_bits_.clear();
		this->blend_state_bits_.clear();
		this->ppas_.clear();
		this->poas_.clear();
		this->vas_.clear();
		this->sas_.clear();
		this->stream_files_.clear();
		this->shared_stream_keys_.clear();
		this->temp_stream_.reset();
		this->pop_aligned_stream_.reset();
		this->pop_alignment_ = 0;
		this->unread_stream_.reset();
		this->temp_peak_ = 0;
		this->temp_saved_positions_.clear();
		this->preload_walk_position_.reset();
		this->heap_streams_.clear();
		this->heaps_.clear();

		this->release_buffer();
	}

	void zone_buffer::align(const std::size_t alignment)
	{
		if (alignment && this->stream_count_ > 0)
		{
			this->current_position() = (~alignment & (alignment + this->current_position()));
			if (this->is_heap_stream())
			{
				this->heaps_.back().alignment = std::max(this->heaps_.back().alignment, alignment);
			}
		}

		if (alignment && this->in_preload_walk_stream())
		{
			*this->preload_walk_position_ = (~alignment & (alignment + *this->preload_walk_position_));
		}
	}

	bool zone_buffer::is_heap_stream() const
	{
		return this->has_heap() && std::ranges::contains(this->heap_streams_, this->stream_);
	}

	std::size_t& zone_buffer::current_position()
	{
		return this->is_heap_stream() ? this->heaps_.back().position : this->zone_streams_[this->stream_];
	}

	void zone_buffer::set_heap_streams(std::vector<std::uint8_t> streams)
	{
		this->heap_streams_ = std::move(streams);
	}

	void zone_buffer::open_heap()
	{
		this->heaps_.emplace_back();
	}

	std::pair<std::uint32_t, std::uint32_t> zone_buffer::close_heap()
	{
		const auto heap = this->heaps_.back();
		this->heaps_.pop_back();
		return {static_cast<std::uint32_t>(heap.position), static_cast<std::uint32_t>(heap.alignment + 1)};
	}

	bool zone_buffer::has_heap() const
	{
		return !this->heaps_.empty();
	}

	void zone_buffer::inc_stream(const std::uint8_t stream, const std::size_t size)
	{
		if (this->preload_walk_position_ && (this->temp_stream_ == stream || this->pop_aligned_stream_ == stream))
		{
			*this->preload_walk_position_ += size;
		}

		this->zone_streams_[stream] += size;
	}

	void zone_buffer::push_stream(const std::uint8_t stream)
	{
		if (this->temp_stream_ && stream == *this->temp_stream_)
		{
			this->temp_saved_positions_.push_back(this->zone_streams_[stream]);
		}

		this->stream_stack_.push(this->stream_);
		this->stream_ = stream;
	}

	void zone_buffer::pop_stream()
	{
		if (this->in_preload_walk_stream())
		{
			*this->preload_walk_position_ = (~this->pop_alignment_ & (this->pop_alignment_ + *this->preload_walk_position_));
		}

		if (this->temp_stream_ && this->stream_ == *this->temp_stream_)
		{
			auto& position = this->current_position();
			this->temp_peak_ = std::max(this->temp_peak_, position);
			position = this->temp_saved_positions_.back();
			this->temp_saved_positions_.pop_back();
		}
		else if (this->pop_aligned_stream_ && this->stream_ == *this->pop_aligned_stream_)
		{
			this->align(this->pop_alignment_);
		}

		this->stream_ = this->stream_stack_.top();
		this->stream_stack_.pop();
	}

	std::uint8_t zone_buffer::current_stream()
	{
		return this->stream_;
	}

	std::uint32_t zone_buffer::current_stream_offset()
	{
		return static_cast<std::uint32_t>(this->current_position());
	}

	std::uint32_t zone_buffer::stream_offset(const std::uint8_t stream)
	{
		if (this->temp_stream_ && stream == *this->temp_stream_)
		{
			return static_cast<std::uint32_t>(std::max(this->temp_peak_, this->zone_streams_[stream]));
		}

		return static_cast<std::uint32_t>(this->zone_streams_[stream]);
	}

	std::uint32_t zone_buffer::stream_position(const std::uint8_t stream)
	{
		return static_cast<std::uint32_t>(this->zone_streams_[stream]);
	}

	std::uint32_t zone_buffer::write_scriptstring(const char* str)
	{
		if ((this->mode == game::iw8 || this->mode == game::s4 || this->mode == game::iw9 || this->mode == game::jup || this->mode == game::t10 || this->mode == game::sat) && this->script_strings_.empty())
		{
			this->script_strings_.push_back(nullptr);
			this->null_script_string_ = 0;
		}

		if (!str)
		{
			if (this->null_script_string_)
			{
				return *this->null_script_string_;
			}

			const auto idx = static_cast<std::uint32_t>(this->script_strings_.size());
			this->script_strings_.push_back(nullptr);
			this->null_script_string_ = idx;
			return idx;
		}

		const std::string_view key(str);
		if (const auto it = this->script_string_lookup_.find(key); it != this->script_string_lookup_.end())
		{
			return it->second;
		}

		const auto idx = static_cast<std::uint32_t>(this->script_strings_.size());
		this->script_strings_.push_back(str);
		this->script_string_lookup_.emplace(key, idx);
		return idx;
	}

	const char* zone_buffer::get_scriptstring(const std::size_t idx)
	{
		return this->script_strings_[idx];
	}

	std::size_t zone_buffer::scriptstring_count()
	{
		return this->script_strings_.size();
	}

	std::uint8_t zone_buffer::write_depthstencilstatebit(const std::size_t bits)
	{
		for (auto i = 0u; i < this->depth_stencil_state_bits_.size(); i++)
		{
			if (this->depth_stencil_state_bits_[i] == bits)
			{
				return static_cast<std::uint8_t>(i);
			}
		}

		this->depth_stencil_state_bits_.push_back(bits);
		return static_cast<std::uint8_t>(this->depth_stencil_state_bits_.size() - 1);
	}

	std::size_t zone_buffer::get_depthstencilstatebit(const std::size_t idx)
	{
		return this->depth_stencil_state_bits_[idx];
	}

	std::size_t zone_buffer::depthstencilstatebit_count()
	{
		return this->depth_stencil_state_bits_.size();
	}

	std::uint8_t zone_buffer::write_blendstatebits(const std::array<std::uint32_t, 4>& bits)
	{
		for (auto i = 0u; i < this->blend_state_bits_.size(); i++)
		{
			auto match = true;
			for (auto j = 0; j < 4; j++)
			{
				if (this->blend_state_bits_[i][j] != bits[j])
				{
					match = false;
					break;
				}
			}

			if (match)
			{
				return static_cast<std::uint8_t>(i);
			}
		}

		this->blend_state_bits_.push_back(bits);
		return static_cast<std::uint8_t>(this->blend_state_bits_.size() - 1);
	}

	std::array<std::uint32_t, 4> zone_buffer::get_blendstatebits(const std::size_t idx)
	{
		return this->blend_state_bits_[idx];
	}

	std::size_t zone_buffer::blendstatebits_count()
	{
		return this->blend_state_bits_.size();
	}

	std::uint8_t zone_buffer::write_ppas(const std::uint32_t sz)
	{
		for (auto i = 0u; i < this->ppas_.size(); i++)
		{
			if (this->ppas_[i] == sz)
			{
				return static_cast<std::uint8_t>(i);
			}
		}

		this->ppas_.push_back(sz);
		return static_cast<std::uint8_t>(this->ppas_.size() - 1);
	}

	std::uint32_t zone_buffer::get_ppas(const std::size_t idx)
	{
		return this->ppas_[idx];
	}

	std::size_t zone_buffer::ppas_count()
	{
		return this->ppas_.size();
	}

	std::uint8_t zone_buffer::write_poas(const std::uint32_t sz)
	{
		for (auto i = 0; i < this->poas_.size(); i++)
		{
			if (this->poas_[i] == sz)
			{
				return static_cast<std::uint8_t>(i);
			}
		}

		this->poas_.push_back(sz);
		return static_cast<std::uint8_t>(this->poas_.size() - 1);
	}

	std::uint32_t zone_buffer::get_poas(const std::size_t idx)
	{
		return this->poas_[idx];
	}

	std::size_t zone_buffer::poas_count()
	{
		return this->poas_.size();
	}

	std::uint8_t zone_buffer::write_vas(const std::uint32_t sz)
	{
		for (auto i = 0; i < this->vas_.size(); i++)
		{
			if (this->vas_[i] == sz)
			{
				return static_cast<std::uint8_t>(i);
			}
		}

		this->vas_.push_back(sz);
		return static_cast<std::uint8_t>(this->vas_.size() - 1);
	}

	std::uint32_t zone_buffer::get_vas(const std::size_t idx)
	{
		return this->vas_[idx];
	}

	std::size_t zone_buffer::vas_count()
	{
		return this->vas_.size();
	}

	std::uint8_t zone_buffer::write_sas(const std::uint32_t sz)
	{
		for (auto i = 0; i < this->sas_.size(); i++)
		{
			if (this->sas_[i] == sz)
			{
				return static_cast<std::uint8_t>(i);
			}
		}

		this->sas_.push_back(sz);
		return static_cast<std::uint8_t>(this->sas_.size() - 1);
	}

	std::uint32_t zone_buffer::get_sas(const std::size_t idx)
	{
		return this->sas_[idx];
	}

	std::size_t zone_buffer::sas_count()
	{
		return this->sas_.size();
	}

	void zone_buffer::write_streamfile(const std::size_t stream)
	{
		this->stream_files_.push_back(stream);
	}

	std::size_t zone_buffer::get_streamfile(const std::size_t idx)
	{
		return this->stream_files_[idx];
	}

	std::size_t zone_buffer::streamfile_count()
	{
		return this->stream_files_.size();
	}

	void zone_buffer::write_shared_stream_key(const XStreamFileKey& key)
	{
		this->shared_stream_keys_.push_back(key);
	}

	const std::vector<XStreamFileKey>& zone_buffer::shared_stream_keys() const
	{
		return this->shared_stream_keys_;
	}

	void zone_buffer::save(const std::string& filename, bool use_zone_path)
	{
		auto file = filesystem::file(filename);
		file.create_path();
		file.open("wb", false, use_zone_path);
		file.write(this->buffer_, this->pos_, 1);
		file.close();
	}

	std::vector<std::uint8_t> zone_buffer::compress_zlib(bool compress_blocks)
	{
		return compression::compress_zlib(this->buffer_, this->pos_, compress_blocks);
	}

	std::vector<std::uint8_t> zone_buffer::compress_zstd()
	{
		return compression::compress_zstd(this->buffer_, this->pos_);
	}

	std::vector<std::uint8_t> zone_buffer::compress_lz4()
	{
		return compression::compress_lz4(this->buffer_, this->pos_);
	}

	void zone_buffer::init_script_strings()
	{
		this->script_strings_.clear();
		this->script_string_lookup_.clear();
		this->null_script_string_.reset();
	}
}
