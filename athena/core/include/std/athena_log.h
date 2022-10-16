#ifndef _ATHENA_LOG_INCLUDE_GUARD_
#define _ATHENA_LOG_INCLUDE_GUARD_

#include <format>
#include <iostream>

#ifndef NDEBUG
	#if (_MSVC_LANG > 201703L || __cplusplus > 201703L)
		#ifdef ATHENA_LOG
			#define ATHENA_MESSAGE(format_string, ...)                  \
				std::wcout << std::format(format_string, ##__VA_ARGS__) \
						   << std::endl;

template <>
struct std::formatter<athena_path
			#ifdef ATHENA_ICU
	,
	wchar_t
			#else
	,
	char
			#endif
	>
{
	formatter() {}

			#ifdef ATHENA_ICU
	constexpr auto parse(std::wformat_parse_context& ctx)
	{
		return ctx.begin();
	}
	auto format(const athena_path& path, std::wformat_context& ctx)
	{
		return std::format_to(ctx.out(), L"{}", path.c_str());
	}
			#else
	constexpr auto parse(std::format_parse_context& ctx) { return ctx.begin(); }
	auto format(const athena_path& path, std::format_context& ctx)
	{
		return std::format_to(ctx.out(), "{}", path.string());
	}
			#endif
};

			#ifdef ATHENA_ICU
template <>
struct std::formatter<athena_string, wchar_t>
{
	formatter() {}

				#ifdef ATHENA_ICU
	constexpr auto parse(std::wformat_parse_context& ctx)
	{
		return ctx.begin();
	}
	auto format(const athena_string& path, std::wformat_context& ctx)
	{
		return std::format_to(ctx.out(), L"{}", path);
	}
				#endif
};
			#endif

		#else
			#define ATHENA_MESSAGE(format_string, ...)
		#endif
	#else
		// log is not accessiable
		#define ATHENA_MESSAGE(format_string, ...)
	#endif
#else
	#define ATHENA_MESSAGE(format_string, ...)
#endif

#endif