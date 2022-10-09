#ifndef _ATHENA_CSS1_PARSER_INCLUDE_GUARD_
#define _ATHENA_CSS1_PARSER_INCLUDE_GUARD_

#include "../../core/include/athena_preprocessor.h"
#include "../../core/include/athena_ecs_components_css.h"

#ifdef ATHENA_USE_BOOST_SPIRIT
	#include <boost/spirit/include/classic.hpp>
	#include <string>

/// \~english @brief If a background image is specified, the value of
/// 'background-attachment' determines if it is fixed with regard to the canvas
/// or if it scrolls along with the content. Initial value is kScroll
enum class ePropertyBackgroundAttachment : int
{
	kScroll,
	kFixed
};

/// \~english @brief If a background image is specified, the value of
/// 'background-repeat' determines how/if the image is repeated. Initial value
/// is kRepeat. A value of 'repeat' means that the image is repeated both
/// horizontally and vertically. The 'repeat-x' ('repeat-y') value makes the
/// image repeat horizontally (vertically), to create a single band of images
/// from one side to the other. With a value of 'no-repeat', the image is not
/// repeated.
enum class ePropertyBackgroundRepeat : int
{
	kRepeat,
	kRepeatX,
	kRepeatY,
	kNoRepeat
};

class athena_css1_parser
{
public:
	athena_css1_parser(void);
	~athena_css1_parser(void);

private:
};
#elif defined(ATHENA_USE_ANTLR4)
#endif

#endif