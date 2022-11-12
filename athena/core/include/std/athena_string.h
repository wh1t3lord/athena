#ifndef _ATHENA_STRING_INCLUDE_GUARD_
#define _ATHENA_STRING_INCLUDE_GUARD_

#ifdef __cplusplus
	#include <string>
	#include <locale>
#endif

/// \~english @brief this preprocessor converts your string for being const
/// char* accessible, but it stores UTF-8 string, so you can pass your native
/// language strings (e.g. Greek/Nordic languages etc)
/// \~russian @brief данный макрос преобразует строку в const char* тип, чтобы
/// иметь API подходящий для С языка (ведь в С99 стандарте нет понятия о
/// char8_t), с другой стороны всегда (если это С++) можно будет получить
/// u8string путем преобразования const char* в const char8_t* ведь мы всегда
/// передаем валидную строку, и далее можете преобразовывать (если оно вам надо)
/// в u16 u32 строки.
/// @code
/// // example of using this preprocessor in code
///
/// #include "athena_text.h"
///
/// const char* my_utf8_string_but_its_hidden_for_end_user =
/// ATHENA_TEXT("μερικοί"); std::string
/// my_simple_char_string_but_its_stores_utf8_strings = ATHENA_TEXT("bøgetræ");
///
/// // BUT this is incorrect because char can contain only ASCII symbols (e.g.
/// english language only)
///
/// const char* p_initialize_this_string_with_incompatiable_chars = "bøgetræ";
/// // <== here you will get b?getr? symbols, because ASCII doesn't contain a
/// such symbol, so if you pass char string it must be ASCII correct string.
/// @endcode
#ifdef __cplusplus
	#define ATHENA_TEXT(text) reinterpret_cast<const char*>(u8##text)
#else
	#define ATHENA_TEXT(text) u8##text
#endif

/// \~english @brief This type is for being char compatiable and UTF-8 strings
/// in C++20 environment.
/// \~russian @brief данный тип используется чтобы поддерживать старые версии
/// стандарта как и сам С99, а для этого идет преобразование из u8"" строки
/// (C++20 возможность языка) в
typedef char athena_char_t;

// just simple reminder for users you can pass u8"string" and cast as
// reinterpret_cast<const char*>() and all be fine so our project based on const
// char* strings only for better explanation see:
// https://stackoverflow.com/a/57453713
typedef athena_char_t athena_string[256];

#ifdef __cplusplus
using athena_string_std = std::basic_string<athena_char_t,
	std::char_traits<athena_char_t>, std::allocator<athena_char_t>>;
using athena_string_xercesc = std::basic_string<char16_t,
	std::char_traits<char16_t>, std::allocator<char16_t>>;
using athena_string_view_xercesc = std::u16string_view;
#endif

#ifdef __cplusplus
	// this is only for athena and those projects who support C++20. But C++
	// example is 14 standard.
	#ifdef __cpp_char8_t
// this is for xerces
inline std::string convert_wide_to_utf8(const char16_t* p_string)
{
	std::wstring_convert<std::codecvt<char16_t, char, std::mbstate_t>, char16_t>
		conv;

	return conv.to_bytes(p_string);
}
	#endif
#endif

#endif