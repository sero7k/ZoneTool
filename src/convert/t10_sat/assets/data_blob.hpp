#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::data_blob
{
	void convert(const DataBlob& source, target::DataBlob& result);
	target::DataBlob* merge(std::span<DataBlob* const> blobs, const std::function<void(std::size_t page, std::string& data)>& convert_data, utils::memory::allocator& allocator);
}
