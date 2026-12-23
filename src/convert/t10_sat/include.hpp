#pragma once

#include <t10/t10.hpp>
#include <t10/zone/loader.hpp>
#include <sat/sat.hpp>
#include <sat/zone/loader.hpp>

#include <game.hpp>

namespace zonetool::sat
{
	const game& definition();
}

namespace zonetool::t10::converter::sat
{
	namespace target = zonetool::sat;

	const std::filesystem::path& sat_folder();
	const std::string& map_name();

	void add_csv_row(target::XAssetType type, std::string_view name);

	template <typename T, typename S>
	T* same_layout(S* source)
	{
		static_assert(sizeof(T) == sizeof(S));
		return reinterpret_cast<T*>(const_cast<std::remove_const_t<S>*>(source));
	}

	template <typename T, typename S>
	T* reference(S* source)
	{
		static_assert(sizeof(T::name) == sizeof(S::name) && offsetof(T, name) == offsetof(S, name));
		return reinterpret_cast<T*>(source);
	}

	template <typename T, typename S>
	T** reference(S** source)
	{
		static_assert(sizeof(T::name) == sizeof(S::name) && offsetof(T, name) == offsetof(S, name));
		return reinterpret_cast<T**>(source);
	}

	template <typename T>
	T* name_reference(const std::uint64_t name, utils::memory::allocator& allocator)
	{
		auto* result = allocator.allocate<T>();
		result->name.value = name;
		return result;
	}

	template <typename T, typename S>
	void copy_field(T& result, const S& source)
	{
		static_assert(sizeof(T) == sizeof(S) && std::is_trivially_copyable_v<T> && std::is_trivially_copyable_v<S>);
		std::memcpy(&result, &source, sizeof(T));
	}

	template <typename T, typename S, typename Convert>
	T* convert_array(const S* source, const std::size_t count, utils::memory::allocator& allocator, Convert convert)
	{
		if (!source || !count)
		{
			return nullptr;
		}

		auto* result = allocator.allocate_array<T>(count);
		for (std::size_t i = 0; i < count; i++)
		{
			convert(source[i], result[i]);
		}
		return result;
	}

	template <typename Asset, typename T>
	void dump_target(const target::XAssetType type, T* asset)
	{
		Asset::dump(asset);
		add_csv_row(type, target::get_asset_name(type, asset));
	}
}
