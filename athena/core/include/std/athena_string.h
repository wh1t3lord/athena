#ifndef _ATHENA_STRING_INCLUDE_GUARD_
#define _ATHENA_STRING_INCLUDE_GUARD_

#ifdef __cplusplus
	#include <string>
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
/// in C++20 environment. Because gumbo doesn't have any kind of unsigned char
/// (types) for writting this solution in pure char8_t type. If you want you can
/// change this on your own, but be careful ATHENA_TEXT doesn't change anything
/// in order to be compatiable with your changed type
/// \~russian @brief данный тип используется чтобы поддерживать старые версии
/// стандарта как и сам С99, а для этого идет преобразование из u8"" строки
/// (C++20 возможность языка) в
typedef char athena_char_t;

// just simple reminder for users you can pass u8"string" and cast as
// reinterpret_cast<const char*>() and all be fine so our project based on const
// char* strings only for better explanation see:
// https://stackoverflow.com/a/57453713
typedef athena_char_t athena_string[256];



#endif