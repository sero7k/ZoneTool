#pragma once

#include <utils/string.hpp>

namespace zonetool
{
	const char* strip_template(const char* function_name) noexcept;
	bool is_quiet() noexcept;
}

#define ZONETOOL_INFO(__FMT__, ...) \
	do { if (!zonetool::is_quiet()) { printf("[ INFO ][ %s ]: " __FMT__ "\n", zonetool::strip_template(__FUNCTION__), __VA_ARGS__); } } while (0)

#define ZONETOOL_ERROR(__FMT__, ...) \
	do { printf("[ ERROR ][ %s ]: " __FMT__ "\n", zonetool::strip_template(__FUNCTION__), __VA_ARGS__); fflush(stdout); } while (0)

#define ZONETOOL_FATAL(__FMT__, ...) \
	throw std::runtime_error(utils::string::va(__FMT__, __VA_ARGS__))

#define ZONETOOL_WARNING(__FMT__, ...) \
	do { printf("[ WARNING ][ %s ]: " __FMT__ "\n", zonetool::strip_template(__FUNCTION__), __VA_ARGS__); fflush(stdout); } while (0)
