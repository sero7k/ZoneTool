#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat
{
	template <typename T, typename S>
	const T* records(const S* data)
	{
		return reinterpret_cast<const T*>(data);
	}

	template <typename S = unsigned char, typename T>
	S* raw(T* data)
	{
		return reinterpret_cast<S*>(data);
	}

	template <typename T>
	unsigned char* copy_records(const unsigned char* source, const std::size_t count, utils::memory::allocator& allocator)
	{
		return raw(convert_array<T>(records<T>(source), count, allocator, [](const T& from, T& to)
		{
			to = from;
		}));
	}
}
