cmake_minimum_required(VERSION 3.19)

project(athena VERSION 0.0.1 LANGUAGES C CXX)

if(MSVC)
    string(REPLACE "/EHsc" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
    string(REPLACE "/EHsc-" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
endif()

option(ATHENA_BUILD_TESTS "Build Athena smoke and conformance tests" ON)
option(ATHENA_BUILD_APPLICATIONS "Build Athena C++20 applications" ON)
option(ATHENA_BUILD_TOOLS "Build the Athena C++20 offline tools" ON)
option(ATHENA_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

if(ATHENA_ENABLE_SANITIZERS)
    if(MSVC)
        message(FATAL_ERROR "ATHENA_ENABLE_SANITIZERS requires GCC or Clang")
    endif()
    add_compile_options(
        -fsanitize=address,undefined -fno-omit-frame-pointer
        -fno-sanitize-recover=all
    )
    add_link_options(-fsanitize=address,undefined -fno-sanitize-recover=all)
endif()

add_library(athena INTERFACE)
target_include_directories(athena INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

set(ATHENA_CPP20_AVAILABLE ON)
if(MSVC AND MSVC_VERSION LESS 1920)
    set(ATHENA_CPP20_AVAILABLE OFF)
endif()

function(athena_configure_cxx target standard)
    set_target_properties(${target} PROPERTIES
        CXX_STANDARD ${standard}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /EHs-c-)
        if(standard GREATER_EQUAL 20)
            target_compile_options(${target} PRIVATE /utf-8 /Zc:__cplusplus)
        endif()
        target_compile_definitions(${target} PRIVATE _HAS_EXCEPTIONS=0)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Werror -fno-exceptions -fno-rtti
        )
    endif()
endfunction()

function(athena_configure_c target)
    set_target_properties(${target} PROPERTIES
        C_STANDARD 99
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Werror
        )
    endif()
endfunction()

if(ATHENA_BUILD_TESTS OR
   (ATHENA_BUILD_APPLICATIONS AND ATHENA_CPP20_AVAILABLE) OR
   (ATHENA_BUILD_TOOLS AND ATHENA_CPP20_AVAILABLE))
    add_library(athena_implementation_cpp11 STATIC
        tests/support/implementation_cpp11.cpp
    )
    target_link_libraries(athena_implementation_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_cpp11 11)

endif()

if(ATHENA_BUILD_TESTS)
    add_library(athena_implementation_from_memory_fixed_cpp11 STATIC
        tests/support/implementation_from_memory_fixed_cpp11.cpp)
    target_link_libraries(athena_implementation_from_memory_fixed_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_from_memory_fixed_cpp11 11)

    add_library(athena_implementation_minimal_cpp11 STATIC
        tests/support/implementation_minimal_cpp11.cpp)
    target_link_libraries(athena_implementation_minimal_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_minimal_cpp11 11)

    add_library(athena_implementation_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_disabled_cpp11 PRIVATE
        ATHENA_HTML20_ENABLED=0 ATHENA_HTML32_ENABLED=0 ATHENA_HTML401_ENABLED=0
        ATHENA_XHTML_ENABLED=0 ATHENA_HTML50_ENABLED=0 ATHENA_HTML50_CONTROLS_ENABLED=0
        ATHENA_MEDIA_ENABLED=0 ATHENA_STRING_ENABLED=0 ATHENA_JSON_ENABLED=0
        ATHENA_SOURCE_COMPILE_ENABLED=0)
    athena_configure_cxx(athena_implementation_disabled_cpp11 11)

    add_library(athena_implementation_grid_disabled_cpp11 STATIC
        tests/support/implementation_grid_disabled_cpp11.cpp)
    target_link_libraries(athena_implementation_grid_disabled_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_grid_disabled_cpp11 11)

    add_library(athena_implementation_transforms1_disabled_cpp11 STATIC
        tests/support/implementation_transforms1_disabled_cpp11.cpp)
    target_link_libraries(athena_implementation_transforms1_disabled_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_transforms1_disabled_cpp11 11)

    add_library(athena_implementation_animations1_disabled_cpp11 STATIC
        tests/support/implementation_animations1_disabled_cpp11.cpp)
    target_link_libraries(athena_implementation_animations1_disabled_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_animations1_disabled_cpp11 11)

    add_library(athena_implementation_transitions1_disabled_cpp11 STATIC
        tests/support/implementation_transitions1_disabled_cpp11.cpp)
    target_link_libraries(athena_implementation_transitions1_disabled_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_transitions1_disabled_cpp11 11)

    add_library(athena_implementation_dirty_paint_disabled_cpp11 STATIC
        tests/support/implementation_dirty_paint_disabled_cpp11.cpp)
    target_link_libraries(athena_implementation_dirty_paint_disabled_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_dirty_paint_disabled_cpp11 11)

    add_library(athena_implementation_mediaqueries3_disabled_cpp11 STATIC
        tests/support/implementation_mediaqueries3_disabled_cpp11.cpp)
    target_link_libraries(athena_implementation_mediaqueries3_disabled_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_mediaqueries3_disabled_cpp11 11)

    add_library(athena_implementation_variables1_disabled_cpp11 STATIC
        tests/support/implementation_variables1_disabled_cpp11.cpp)
    target_link_libraries(athena_implementation_variables1_disabled_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_variables1_disabled_cpp11 11)

    add_library(athena_implementation_containment_disabled_cpp11 STATIC
        tests/support/implementation_containment_disabled_cpp11.cpp)
    target_link_libraries(athena_implementation_containment_disabled_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_containment_disabled_cpp11 11)

    add_library(athena_implementation_willchange1_disabled_cpp11 STATIC
        tests/support/implementation_willchange1_disabled_cpp11.cpp)
    target_link_libraries(athena_implementation_willchange1_disabled_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_willchange1_disabled_cpp11 11)

    add_library(athena_implementation_multicol1_disabled_cpp11 STATIC
        tests/support/implementation_multicol1_disabled_cpp11.cpp)
    target_link_libraries(athena_implementation_multicol1_disabled_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_multicol1_disabled_cpp11 11)

    add_library(athena_implementation_multicol_rules_disabled_cpp11 STATIC
        tests/support/implementation_multicol_rules_disabled_cpp11.cpp)
    target_link_libraries(athena_implementation_multicol_rules_disabled_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_multicol_rules_disabled_cpp11 11)

    add_library(athena_implementation_regions3_disabled_cpp11 STATIC
        tests/support/implementation_regions3_disabled_cpp11.cpp)
    target_link_libraries(athena_implementation_regions3_disabled_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_regions3_disabled_cpp11 11)

    add_library(athena_implementation_shapes1_disabled_cpp11 STATIC
        tests/support/implementation_shapes1_disabled_cpp11.cpp)
    target_link_libraries(athena_implementation_shapes1_disabled_cpp11 PUBLIC athena)
    athena_configure_cxx(athena_implementation_shapes1_disabled_cpp11 11)

    add_library(athena_implementation_html51_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_html51_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_html51_disabled_cpp11 PRIVATE
        ATHENA_HTML51_ENABLED=0)
    athena_configure_cxx(athena_implementation_html51_disabled_cpp11 11)

    add_library(athena_implementation_html52_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_html52_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_html52_disabled_cpp11 PRIVATE
        ATHENA_HTML52_ENABLED=0)
    athena_configure_cxx(athena_implementation_html52_disabled_cpp11 11)

    add_library(athena_implementation_html53_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_html53_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_html53_disabled_cpp11 PRIVATE
        ATHENA_HTML53_ENABLED=0)
    athena_configure_cxx(athena_implementation_html53_disabled_cpp11 11)

    add_library(athena_implementation_dom_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_dom_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_dom_disabled_cpp11 PRIVATE
        ATHENA_DOM_MUTATIONS_ENABLED=0)
    athena_configure_cxx(athena_implementation_dom_disabled_cpp11 11)

    add_library(athena_implementation_dom_fixed_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_dom_fixed_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_dom_fixed_cpp11 PRIVATE
        ATHENA_REALLOCATION_ENABLED=0)
    athena_configure_cxx(athena_implementation_dom_fixed_cpp11 11)

    add_library(athena_implementation_comments_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_comments_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_comments_disabled_cpp11 PRIVATE
        ATHENA_HTML50_COMMENTS_ENABLED=0)
    athena_configure_cxx(athena_implementation_comments_disabled_cpp11 11)

    add_library(athena_implementation_document_nodes_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_document_nodes_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_document_nodes_disabled_cpp11 PRIVATE
        ATHENA_HTML50_DOCUMENT_NODES_ENABLED=0)
    athena_configure_cxx(athena_implementation_document_nodes_disabled_cpp11 11)

    add_library(athena_implementation_css1_font_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_font_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_font_disabled_cpp11 PRIVATE
        ATHENA_CSS1_FONT_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_font_disabled_cpp11 11)

    add_library(athena_implementation_css1_color_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_color_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_color_disabled_cpp11 PRIVATE
        ATHENA_CSS1_COLOR_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_color_disabled_cpp11 11)

    add_library(athena_implementation_css1_background_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_background_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_background_disabled_cpp11 PRIVATE
        ATHENA_CSS1_BACKGROUND_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_background_disabled_cpp11 11)

    add_library(athena_implementation_css1_spacing_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_spacing_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_spacing_disabled_cpp11 PRIVATE
        ATHENA_CSS1_SPACING_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_spacing_disabled_cpp11 11)

    add_library(athena_implementation_css1_decoration_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_decoration_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_decoration_disabled_cpp11 PRIVATE
        ATHENA_CSS1_DECORATION_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_decoration_disabled_cpp11 11)

    add_library(athena_implementation_css1_transform_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_transform_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_transform_disabled_cpp11 PRIVATE
        ATHENA_CSS1_TRANSFORM_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_transform_disabled_cpp11 11)

    add_library(athena_implementation_css1_align_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_align_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_align_disabled_cpp11 PRIVATE
        ATHENA_CSS1_ALIGN_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_align_disabled_cpp11 11)

    add_library(athena_implementation_css1_indent_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_indent_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_indent_disabled_cpp11 PRIVATE
        ATHENA_CSS1_INDENT_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_indent_disabled_cpp11 11)

    add_library(athena_implementation_css1_vertical_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_vertical_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_vertical_disabled_cpp11 PRIVATE
        ATHENA_CSS1_VERTICAL_ALIGN_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_vertical_disabled_cpp11 11)

    add_library(athena_implementation_css1_margin_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_margin_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_margin_disabled_cpp11 PRIVATE
        ATHENA_CSS1_MARGIN_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_margin_disabled_cpp11 11)

    add_library(athena_implementation_css1_padding_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_padding_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_padding_disabled_cpp11 PRIVATE
        ATHENA_CSS1_PADDING_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_padding_disabled_cpp11 11)

    add_library(athena_implementation_css1_border_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_border_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_border_disabled_cpp11 PRIVATE
        ATHENA_CSS1_BORDER_WIDTH_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_border_disabled_cpp11 11)

    add_library(athena_implementation_css1_border_color_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_border_color_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_border_color_disabled_cpp11 PRIVATE
        ATHENA_CSS1_BORDER_COLOR_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_border_color_disabled_cpp11 11)

    add_library(athena_implementation_css1_border_style_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_border_style_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_border_style_disabled_cpp11 PRIVATE
        ATHENA_CSS1_BORDER_STYLE_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_border_style_disabled_cpp11 11)

    add_library(athena_implementation_css1_border_shorthand_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_border_shorthand_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_border_shorthand_disabled_cpp11 PRIVATE
        ATHENA_CSS1_BORDER_SHORTHAND_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_border_shorthand_disabled_cpp11 11)

    add_library(athena_implementation_css1_display_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_display_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_display_disabled_cpp11 PRIVATE
        ATHENA_CSS1_DISPLAY_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_display_disabled_cpp11 11)

    add_library(athena_implementation_css1_float_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_float_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_float_disabled_cpp11 PRIVATE
        ATHENA_CSS1_FLOAT_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_float_disabled_cpp11 11)

    add_library(athena_implementation_css1_list_style_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_list_style_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_list_style_disabled_cpp11 PRIVATE
        ATHENA_CSS1_LIST_STYLE_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_list_style_disabled_cpp11 11)

    add_library(athena_implementation_css1_box_size_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_box_size_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_box_size_disabled_cpp11 PRIVATE
        ATHENA_CSS1_BOX_SIZE_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_box_size_disabled_cpp11 11)

    add_library(athena_implementation_css1_white_space_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_white_space_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_white_space_disabled_cpp11 PRIVATE
        ATHENA_CSS1_WHITE_SPACE_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_white_space_disabled_cpp11 11)

    add_library(athena_implementation_css1_cascade_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_cascade_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_cascade_disabled_cpp11 PRIVATE
        ATHENA_CSS1_CASCADE_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_cascade_disabled_cpp11 11)

    add_library(athena_implementation_css1_pseudo_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css1_pseudo_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css1_pseudo_disabled_cpp11 PRIVATE
        ATHENA_CSS1_PSEUDO_ENABLED=0)
    athena_configure_cxx(athena_implementation_css1_pseudo_disabled_cpp11 11)

    add_library(athena_implementation_css2_selectors_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css2_selectors_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css2_selectors_disabled_cpp11 PRIVATE
        ATHENA_CSS2_SELECTORS_ENABLED=0)
    athena_configure_cxx(athena_implementation_css2_selectors_disabled_cpp11 11)

    add_library(athena_implementation_css2_origins_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css2_origins_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css2_origins_disabled_cpp11 PRIVATE
        ATHENA_CSS2_CASCADE_ORIGINS_ENABLED=0)
    athena_configure_cxx(athena_implementation_css2_origins_disabled_cpp11 11)

    add_library(athena_implementation_css2_text_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css2_text_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css2_text_disabled_cpp11 PRIVATE
        ATHENA_CSS2_TEXT_ENABLED=0)
    athena_configure_cxx(athena_implementation_css2_text_disabled_cpp11 11)

    add_library(athena_implementation_css2_position_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css2_position_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css2_position_disabled_cpp11 PRIVATE
        ATHENA_CSS2_POSITION_ENABLED=0)
    athena_configure_cxx(athena_implementation_css2_position_disabled_cpp11 11)

    add_library(athena_implementation_css2_sizing_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css2_sizing_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css2_sizing_disabled_cpp11 PRIVATE
        ATHENA_CSS2_SIZING_ENABLED=0)
    athena_configure_cxx(athena_implementation_css2_sizing_disabled_cpp11 11)

    add_library(athena_implementation_css2_table_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css2_table_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css2_table_disabled_cpp11 PRIVATE
        ATHENA_CSS2_TABLE_ENABLED=0)
    athena_configure_cxx(athena_implementation_css2_table_disabled_cpp11 11)

    add_library(athena_implementation_css2_content_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css2_content_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css2_content_disabled_cpp11 PRIVATE
        ATHENA_CSS2_CONTENT_ENABLED=0)
    athena_configure_cxx(athena_implementation_css2_content_disabled_cpp11 11)

    add_library(athena_implementation_css2_outline_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css2_outline_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css2_outline_disabled_cpp11 PRIVATE
        ATHENA_CSS2_OUTLINE_ENABLED=0 ATHENA_CSS2_CURSOR_ENABLED=0)
    athena_configure_cxx(athena_implementation_css2_outline_disabled_cpp11 11)

    add_library(athena_implementation_css2_page_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css2_page_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css2_page_disabled_cpp11 PRIVATE
        ATHENA_CSS2_PAGE_ENABLED=0)
    athena_configure_cxx(athena_implementation_css2_page_disabled_cpp11 11)

    add_library(athena_implementation_css2_aural_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css2_aural_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css2_aural_disabled_cpp11 PRIVATE
        ATHENA_CSS2_AURAL_ENABLED=0)
    athena_configure_cxx(athena_implementation_css2_aural_disabled_cpp11 11)

    add_library(athena_implementation_css21_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css21_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css21_disabled_cpp11 PRIVATE
        ATHENA_CSS21_ENABLED=0)
    athena_configure_cxx(athena_implementation_css21_disabled_cpp11 11)

    add_library(athena_implementation_css_syntax3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css_syntax3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css_syntax3_disabled_cpp11 PRIVATE
        ATHENA_CSS_SYNTAX3_ENABLED=0)
    athena_configure_cxx(athena_implementation_css_syntax3_disabled_cpp11 11)

    add_library(athena_implementation_css_values3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css_values3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css_values3_disabled_cpp11 PRIVATE
        ATHENA_CSS_VALUES3_ENABLED=0)
    athena_configure_cxx(athena_implementation_css_values3_disabled_cpp11 11)

    add_library(athena_implementation_css_namespaces3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css_namespaces3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css_namespaces3_disabled_cpp11 PRIVATE
        ATHENA_CSS_NAMESPACES3_ENABLED=0)
    athena_configure_cxx(athena_implementation_css_namespaces3_disabled_cpp11 11)

    add_library(athena_implementation_css_grammar3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css_grammar3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css_grammar3_disabled_cpp11 PRIVATE
        ATHENA_CSS_GRAMMAR3_ENABLED=0)
    athena_configure_cxx(athena_implementation_css_grammar3_disabled_cpp11 11)

    add_library(athena_implementation_css_cascade3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_css_cascade3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_css_cascade3_disabled_cpp11 PRIVATE
        ATHENA_CSS_CASCADE3_ENABLED=0)
    athena_configure_cxx(athena_implementation_css_cascade3_disabled_cpp11 11)

    add_library(athena_implementation_selectors3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_selectors3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_selectors3_disabled_cpp11 PRIVATE
        ATHENA_SELECTORS3_ENABLED=0)
    athena_configure_cxx(athena_implementation_selectors3_disabled_cpp11 11)

    add_library(athena_implementation_conditional3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_conditional3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_conditional3_disabled_cpp11 PRIVATE
        ATHENA_CONDITIONAL3_ENABLED=0)
    athena_configure_cxx(athena_implementation_conditional3_disabled_cpp11 11)

    add_library(athena_implementation_color3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_color3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_color3_disabled_cpp11 PRIVATE
        ATHENA_CSS_COLOR3_ENABLED=0)
    athena_configure_cxx(athena_implementation_color3_disabled_cpp11 11)

    add_library(athena_implementation_background3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_background3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_background3_disabled_cpp11 PRIVATE
        ATHENA_BACKGROUND3_ENABLED=0)
    athena_configure_cxx(athena_implementation_background3_disabled_cpp11 11)

    add_library(athena_implementation_border3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_border3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_border3_disabled_cpp11 PRIVATE
        ATHENA_BORDER3_ENABLED=0)
    athena_configure_cxx(athena_implementation_border3_disabled_cpp11 11)

    add_library(athena_implementation_font3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_font3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_font3_disabled_cpp11 PRIVATE
        ATHENA_FONT3_ENABLED=0)
    athena_configure_cxx(athena_implementation_font3_disabled_cpp11 11)

    add_library(athena_implementation_text3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_text3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_text3_disabled_cpp11 PRIVATE
        ATHENA_TEXT3_ENABLED=0)
    athena_configure_cxx(athena_implementation_text3_disabled_cpp11 11)

    add_library(athena_implementation_textdecor3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_textdecor3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_textdecor3_disabled_cpp11 PRIVATE
        ATHENA_TEXT_DECOR3_ENABLED=0)
    athena_configure_cxx(athena_implementation_textdecor3_disabled_cpp11 11)

    add_library(athena_implementation_box3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_box3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_box3_disabled_cpp11 PRIVATE
        ATHENA_BOX3_ENABLED=0)
    athena_configure_cxx(athena_implementation_box3_disabled_cpp11 11)

    add_library(athena_implementation_sizing3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_sizing3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_sizing3_disabled_cpp11 PRIVATE
        ATHENA_SIZING3_ENABLED=0)
    athena_configure_cxx(athena_implementation_sizing3_disabled_cpp11 11)

    add_library(athena_implementation_display3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_display3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_display3_disabled_cpp11 PRIVATE
        ATHENA_DISPLAY3_ENABLED=0)
    athena_configure_cxx(athena_implementation_display3_disabled_cpp11 11)

    add_library(athena_implementation_inline3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_inline3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_inline3_disabled_cpp11 PRIVATE
        ATHENA_INLINE3_ENABLED=0)
    athena_configure_cxx(athena_implementation_inline3_disabled_cpp11 11)

    add_library(athena_implementation_position3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_position3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_position3_disabled_cpp11 PRIVATE
        ATHENA_POSITION3_ENABLED=0)
    athena_configure_cxx(athena_implementation_position3_disabled_cpp11 11)

    add_library(athena_implementation_overflow3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_overflow3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_overflow3_disabled_cpp11 PRIVATE
        ATHENA_OVERFLOW3_ENABLED=0)
    athena_configure_cxx(athena_implementation_overflow3_disabled_cpp11 11)

    add_library(athena_implementation_fragmentation3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_fragmentation3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_fragmentation3_disabled_cpp11 PRIVATE
        ATHENA_FRAGMENTATION3_ENABLED=0)
    athena_configure_cxx(athena_implementation_fragmentation3_disabled_cpp11 11)

    add_library(athena_implementation_lists3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_lists3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_lists3_disabled_cpp11 PRIVATE
        ATHENA_LISTS3_ENABLED=0)
    athena_configure_cxx(athena_implementation_lists3_disabled_cpp11 11)

    add_library(athena_implementation_content3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_content3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_content3_disabled_cpp11 PRIVATE
        ATHENA_CONTENT3_ENABLED=0)
    athena_configure_cxx(athena_implementation_content3_disabled_cpp11 11)

    add_library(athena_implementation_writing3_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_writing3_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_writing3_disabled_cpp11 PRIVATE
        ATHENA_WRITING3_ENABLED=0)
    athena_configure_cxx(athena_implementation_writing3_disabled_cpp11 11)

    add_library(athena_implementation_ruby1_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_ruby1_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_ruby1_disabled_cpp11 PRIVATE
        ATHENA_RUBY1_ENABLED=0)
    athena_configure_cxx(athena_implementation_ruby1_disabled_cpp11 11)

    add_library(athena_implementation_logical1_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_logical1_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_logical1_disabled_cpp11 PRIVATE
        ATHENA_LOGICAL1_ENABLED=0)
    athena_configure_cxx(athena_implementation_logical1_disabled_cpp11 11)

    add_library(athena_implementation_flexbox1_disabled_cpp11 STATIC
        tests/support/implementation_cpp11.cpp)
    target_link_libraries(athena_implementation_flexbox1_disabled_cpp11 PUBLIC athena)
    target_compile_definitions(athena_implementation_flexbox1_disabled_cpp11 PRIVATE
        ATHENA_FLEXBOX1_ENABLED=0)
    athena_configure_cxx(athena_implementation_flexbox1_disabled_cpp11 11)

    enable_testing()
    find_package(Threads REQUIRED)

    add_executable(athena_feature_registry_smoke
        tests/cases/001156_feature_registry/feature_registry_smoke.c)
    athena_configure_c(athena_feature_registry_smoke)
    add_test(NAME athena_feature_registry_self_test
        COMMAND athena_feature_registry_smoke --self-test)

    add_executable(athena_c99_smoke tests/cases/000001_c99_cpp11_interop/c99_consumer.c)
    target_link_libraries(athena_c99_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_c99_smoke)
    set_target_properties(athena_c99_smoke PROPERTIES LINKER_LANGUAGE CXX)

    add_executable(athena_cpp11_smoke tests/cases/000002_cpp11_cpp11_interop/cpp11_consumer.cpp)
    target_link_libraries(athena_cpp11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_cpp11_smoke 11)

    add_test(NAME athena_c99_smoke COMMAND athena_c99_smoke)
    add_test(NAME athena_cpp11_smoke COMMAND athena_cpp11_smoke)

    add_executable(athena_fixed_memory_smoke
        tests/cases/000010_fixed_memory_resources/fixed_memory_smoke.cpp
    )
    target_link_libraries(athena_fixed_memory_smoke PRIVATE
        athena_implementation_minimal_cpp11
    )
    athena_configure_cxx(athena_fixed_memory_smoke 11)

    add_executable(athena_monotonic_memory_smoke
        tests/cases/000011_monotonic_memory_growth/monotonic_memory_smoke.cpp
    )
    target_link_libraries(athena_monotonic_memory_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_cxx(athena_monotonic_memory_smoke 11)

    add_test(NAME athena_fixed_memory_smoke COMMAND athena_fixed_memory_smoke)
    add_test(NAME athena_monotonic_memory_smoke
        COMMAND athena_monotonic_memory_smoke
    )

    add_executable(athena_fixed_vector_smoke
        tests/cases/000012_vector_fixed_storage/vector_fixed_smoke.cpp
    )
    target_link_libraries(athena_fixed_vector_smoke PRIVATE
        athena_implementation_minimal_cpp11
    )
    athena_configure_cxx(athena_fixed_vector_smoke 11)

    add_executable(athena_growth_vector_smoke
        tests/cases/000013_vector_growth/vector_growth_smoke.cpp
    )
    target_link_libraries(athena_growth_vector_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_cxx(athena_growth_vector_smoke 11)

    add_test(NAME athena_fixed_vector_smoke COMMAND athena_fixed_vector_smoke)
    add_test(NAME athena_growth_vector_smoke COMMAND athena_growth_vector_smoke)

    add_executable(athena_inplace_span_smoke
        tests/cases/000014_inplace_vector_span/inplace_span_smoke.cpp
    )
    target_link_libraries(athena_inplace_span_smoke PRIVATE
        athena_implementation_minimal_cpp11
    )
    athena_configure_cxx(athena_inplace_span_smoke 11)

    add_executable(athena_chunked_vector_smoke
        tests/cases/000015_chunked_vector_growth/chunked_vector_smoke.cpp
    )
    target_link_libraries(athena_chunked_vector_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_cxx(athena_chunked_vector_smoke 11)

    add_test(NAME athena_inplace_span_smoke COMMAND athena_inplace_span_smoke)
    add_test(NAME athena_chunked_vector_smoke COMMAND athena_chunked_vector_smoke)

    add_executable(athena_container_counters_smoke
        tests/cases/000016_container_counters/container_counters_smoke.cpp
    )
    target_link_libraries(athena_container_counters_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_cxx(athena_container_counters_smoke 11)
    add_test(NAME athena_container_counters_smoke
        COMMAND athena_container_counters_smoke
    )

    add_executable(athena_memory_stress_smoke
        tests/cases/000017_memory_stress/memory_stress_smoke.cpp
    )
    target_link_libraries(athena_memory_stress_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_cxx(athena_memory_stress_smoke 11)
    add_test(NAME athena_memory_stress_smoke COMMAND athena_memory_stress_smoke)

    add_executable(athena_offset_allocator_smoke
        tests/cases/000018_offset_allocator/offset_allocator_smoke.cpp
    )
    target_link_libraries(athena_offset_allocator_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_cxx(athena_offset_allocator_smoke 11)

    add_executable(athena_offset_allocator_model_smoke
        tests/cases/000019_offset_allocator_model/offset_allocator_model_smoke.cpp
    )
    target_link_libraries(athena_offset_allocator_model_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_cxx(athena_offset_allocator_model_smoke 11)

    add_test(NAME athena_offset_allocator_smoke COMMAND athena_offset_allocator_smoke)
    add_test(NAME athena_offset_allocator_model_smoke
        COMMAND athena_offset_allocator_model_smoke
    )

    add_executable(athena_streaming_policy_smoke
        tests/cases/000020_adaptive_streaming_policy/streaming_policy_smoke.c
    )
    target_link_libraries(athena_streaming_policy_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_c(athena_streaming_policy_smoke)
    set_target_properties(athena_streaming_policy_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_streaming_policy_smoke COMMAND athena_streaming_policy_smoke)

    add_executable(athena_cpu_stream_smoke
        tests/cases/000021_cpu_streaming/cpu_stream_smoke.cpp
    )
    target_link_libraries(athena_cpu_stream_smoke PRIVATE
        athena_implementation_cpp11 Threads::Threads
    )
    athena_configure_cxx(athena_cpu_stream_smoke 11)
    add_test(NAME athena_cpu_stream_smoke COMMAND athena_cpu_stream_smoke)

    add_executable(athena_gpu_stream_smoke
        tests/cases/000022_gpu_streaming/gpu_stream_smoke.cpp
    )
    target_link_libraries(athena_gpu_stream_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_cxx(athena_gpu_stream_smoke 11)
    add_test(NAME athena_gpu_stream_smoke COMMAND athena_gpu_stream_smoke)

    add_executable(athena_package_directory_smoke
        tests/cases/000023_package_directory/package_directory_smoke.c
    )
    target_link_libraries(athena_package_directory_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_c(athena_package_directory_smoke)
    set_target_properties(athena_package_directory_smoke PROPERTIES LINKER_LANGUAGE CXX)

    add_executable(athena_package_loader_smoke
        tests/cases/000024_two_read_loader/package_loader_smoke.c
    )
    target_link_libraries(athena_package_loader_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_c(athena_package_loader_smoke)
    set_target_properties(athena_package_loader_smoke PROPERTIES LINKER_LANGUAGE CXX)

    add_test(NAME athena_package_directory_smoke COMMAND athena_package_directory_smoke)
    add_test(NAME athena_package_loader_smoke COMMAND athena_package_loader_smoke)

    add_executable(athena_bake_writer_smoke
        tests/cases/000025_deterministic_bake/bake_writer_smoke.c
    )
    target_link_libraries(athena_bake_writer_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_c(athena_bake_writer_smoke)
    set_target_properties(athena_bake_writer_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_bake_writer_smoke COMMAND athena_bake_writer_smoke)

    add_executable(athena_document_manifest_smoke
        tests/cases/000027_document_manifest/document_manifest_smoke.c
    )
    target_link_libraries(athena_document_manifest_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_c(athena_document_manifest_smoke)
    set_target_properties(athena_document_manifest_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_document_manifest_smoke COMMAND athena_document_manifest_smoke)

    add_executable(athena_resource_graph_smoke
        tests/cases/000029_resource_graph/resource_graph_smoke.c
    )
    target_link_libraries(athena_resource_graph_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_c(athena_resource_graph_smoke)
    set_target_properties(athena_resource_graph_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_resource_graph_smoke COMMAND athena_resource_graph_smoke)

    add_executable(athena_compatibility_smoke
        tests/cases/000031_compatibility/compatibility_smoke.c
    )
    target_link_libraries(athena_compatibility_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_c(athena_compatibility_smoke)
    set_target_properties(athena_compatibility_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_compatibility_smoke
        COMMAND athena_compatibility_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000031_compatibility/golden/single-document-v1.athb"
    )

    add_executable(athena_unknown_sections_cpp11_smoke
        tests/cases/000032_unknown_sections/compat_consumer.cpp
    )
    target_link_libraries(athena_unknown_sections_cpp11_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_cxx(athena_unknown_sections_cpp11_smoke 11)
    add_test(NAME athena_unknown_sections_cpp11_smoke
        COMMAND athena_unknown_sections_cpp11_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000031_compatibility/golden/single-document-v1.athb"
    )

    add_executable(athena_semantic_smoke
        tests/cases/000034_semantic_image/semantic_smoke.c
    )
    target_link_libraries(athena_semantic_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_semantic_smoke)
    set_target_properties(athena_semantic_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_semantic_smoke COMMAND athena_semantic_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000034_semantic_image/golden/semantic-v1.athb"
    )

    add_executable(athena_semantic_cpp11_smoke
        tests/cases/000034_semantic_image/semantic_consumer.cpp
    )
    target_link_libraries(athena_semantic_cpp11_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_cxx(athena_semantic_cpp11_smoke 11)
    add_test(NAME athena_semantic_cpp11_smoke COMMAND athena_semantic_cpp11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000034_semantic_image/golden/semantic-v1.athb"
    )

    add_executable(athena_stream_smoke
        tests/cases/000036_semantic_stream/stream_smoke.c
    )
    target_link_libraries(athena_stream_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_stream_smoke)
    set_target_properties(athena_stream_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_stream_smoke COMMAND athena_stream_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000036_semantic_stream/golden/stream-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000036_semantic_stream/golden/stream-v1.athb.chunks"
    )

    add_executable(athena_stream_cpp11_smoke
        tests/cases/000036_semantic_stream/stream_consumer.cpp
    )
    target_link_libraries(athena_stream_cpp11_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_cxx(athena_stream_cpp11_smoke 11)
    add_test(NAME athena_stream_cpp11_smoke COMMAND athena_stream_cpp11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000036_semantic_stream/golden/stream-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000034_semantic_image/golden/semantic-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000036_semantic_stream/golden/stream-v1.athb.chunks"
    )

    add_executable(athena_layout_smoke
        tests/cases/000038_layout_image/layout_smoke.c
    )
    target_link_libraries(athena_layout_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_layout_smoke)
    set_target_properties(athena_layout_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_layout_smoke COMMAND athena_layout_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000038_layout_image/golden/layout-v1.athb"
    )

    add_executable(athena_layout_cpp11_smoke
        tests/cases/000038_layout_image/layout_consumer.cpp
    )
    target_link_libraries(athena_layout_cpp11_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_cxx(athena_layout_cpp11_smoke 11)
    add_test(NAME athena_layout_cpp11_smoke COMMAND athena_layout_cpp11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000038_layout_image/golden/layout-v1.athb"
    )

    add_executable(athena_paint_smoke
        tests/cases/000040_paint_frame/paint_smoke.c
    )
    target_link_libraries(athena_paint_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_paint_smoke)
    set_target_properties(athena_paint_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_paint_smoke COMMAND athena_paint_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000040_paint_frame/golden/paint-v1.athb"
    )

    add_executable(athena_paint_cpp11_smoke
        tests/cases/000040_paint_frame/paint_consumer.cpp
    )
    target_link_libraries(athena_paint_cpp11_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_cxx(athena_paint_cpp11_smoke 11)
    add_test(NAME athena_paint_cpp11_smoke COMMAND athena_paint_cpp11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000040_paint_frame/golden/paint-v1.athb"
    )

    add_executable(athena_reference_offscreen_smoke
        tests/cases/000042_reference_offscreen/reference_offscreen_smoke.c
    )
    target_link_libraries(athena_reference_offscreen_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_c(athena_reference_offscreen_smoke)
    set_target_properties(athena_reference_offscreen_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_reference_offscreen_smoke
        COMMAND athena_reference_offscreen_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000040_paint_frame/golden/paint-v1.athb"
    )

    add_executable(athena_reference_text_cpp11_smoke
        tests/cases/000043_reference_text/reference_text_consumer.cpp
    )
    target_link_libraries(athena_reference_text_cpp11_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_cxx(athena_reference_text_cpp11_smoke 11)
    add_test(NAME athena_reference_text_cpp11_smoke
        COMMAND athena_reference_text_cpp11_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000043_reference_text/golden/text-v1.athb"
    )

    add_executable(athena_reference_clips_smoke
        tests/cases/000045_reference_clips/reference_clips_smoke.c
    )
    target_link_libraries(athena_reference_clips_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_c(athena_reference_clips_smoke)
    set_target_properties(athena_reference_clips_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_reference_clips_smoke
        COMMAND athena_reference_clips_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000040_paint_frame/golden/paint-v1.athb"
    )

    add_executable(athena_d3d11_offscreen_smoke
        tests/cases/000046_d3d11_offscreen/d3d11_offscreen_smoke.c
    )
    target_link_libraries(athena_d3d11_offscreen_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_c(athena_d3d11_offscreen_smoke)
    set_target_properties(athena_d3d11_offscreen_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_d3d11_offscreen_smoke
        COMMAND athena_d3d11_offscreen_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000040_paint_frame/golden/paint-v1.athb"
    )

    add_executable(athena_source_to_pixel_smoke
        tests/cases/000047_source_to_pixel/source_to_pixel_smoke.c
    )
    target_link_libraries(athena_source_to_pixel_smoke PRIVATE
        athena_implementation_cpp11
    )
    athena_configure_c(athena_source_to_pixel_smoke)
    set_target_properties(athena_source_to_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_source_to_pixel_smoke
        COMMAND athena_source_to_pixel_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb"
    )

    add_executable(athena_zoom_smoke
        tests/cases/000048_zoom_025/zoom_smoke.c
    )
    target_link_libraries(athena_zoom_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_zoom_smoke)
    set_target_properties(athena_zoom_smoke PROPERTIES LINKER_LANGUAGE CXX)
    set(ATHENA_ZOOM_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb")
    add_test(NAME athena_zoom_smoke COMMAND athena_zoom_smoke "${ATHENA_ZOOM_PACKAGE}" 25)
    if(WIN32)
        add_executable(athena_zoom_d3d11_smoke
            tests/cases/000048_zoom_025/zoom_d3d11_smoke.c)
        target_link_libraries(athena_zoom_d3d11_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_c(athena_zoom_d3d11_smoke)
        set_target_properties(athena_zoom_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
        add_test(NAME athena_zoom_d3d11_smoke
            COMMAND athena_zoom_d3d11_smoke "${ATHENA_ZOOM_PACKAGE}")
    endif()
    foreach(step IN ITEMS 050 075 100 125 150 200 250 300 400 500)
        string(REGEX REPLACE "^0+" "" percent "${step}")
        add_test(NAME athena_zoom_${step}_smoke
            COMMAND athena_zoom_smoke "${ATHENA_ZOOM_PACKAGE}" ${percent})
    endforeach()
    add_executable(athena_zoom_session_smoke
        tests/cases/000059_zoom_sessions/zoom_sessions_smoke.c)
    target_link_libraries(athena_zoom_session_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_zoom_session_smoke)
    set_target_properties(athena_zoom_session_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_zoom_session_smoke
        COMMAND athena_zoom_session_smoke "${ATHENA_ZOOM_PACKAGE}")
    add_executable(athena_zoom_wrapping_smoke
        tests/cases/000061_zoom_wrapping/wrapping_smoke.c)
    target_link_libraries(athena_zoom_wrapping_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_zoom_wrapping_smoke)
    set_target_properties(athena_zoom_wrapping_smoke PROPERTIES LINKER_LANGUAGE CXX)
    set(ATHENA_ZOOM_WRAPPING_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000061_zoom_wrapping/golden/wrapping-v1.athb")
    add_test(NAME athena_zoom_wrapping_smoke
        COMMAND athena_zoom_wrapping_smoke "${ATHENA_ZOOM_WRAPPING_PACKAGE}" 100 -)
    add_test(NAME athena_zoom_wrapping_125_smoke
        COMMAND athena_zoom_wrapping_smoke "${ATHENA_ZOOM_WRAPPING_PACKAGE}" 125 -)
    set(ATHENA_HTML10_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001157_html10_draft/golden/html10-v1.athb")
    add_executable(athena_html10_smoke tests/cases/001157_html10_draft/html10_smoke.c)
    target_link_libraries(athena_html10_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html10_smoke)
    set_target_properties(athena_html10_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html10_smoke COMMAND athena_html10_smoke "${ATHENA_HTML10_PACKAGE}")
    set(ATHENA_HTML20_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001160_html20_forms/golden/forms-v1.athb")
    set(ATHENA_HTML20_FALLBACK_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001160_html20_forms/golden/fallback-v1.athb")
    set(ATHENA_HTML20_HTML5_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb")
    add_executable(athena_html20_smoke tests/cases/001160_html20_forms/html20_smoke.c)
    target_link_libraries(athena_html20_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html20_smoke)
    set_target_properties(athena_html20_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html20_smoke COMMAND athena_html20_smoke
        "${ATHENA_HTML20_PACKAGE}" "${ATHENA_HTML20_FALLBACK_PACKAGE}"
        "${ATHENA_HTML20_HTML5_PACKAGE}")
    add_executable(athena_html20_cpp11_smoke
        tests/cases/001160_html20_forms/html20_consumer.cpp)
    target_link_libraries(athena_html20_cpp11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_html20_cpp11_smoke 11)
    add_test(NAME athena_html20_cpp11_smoke COMMAND athena_html20_cpp11_smoke
        "${ATHENA_HTML20_PACKAGE}" "${ATHENA_HTML20_FALLBACK_PACKAGE}"
        "${ATHENA_HTML20_HTML5_PACKAGE}")
    add_executable(athena_html20_disabled_smoke
        tests/cases/001160_html20_forms/html20_disabled_smoke.c)
    target_link_libraries(athena_html20_disabled_smoke PRIVATE athena_implementation_disabled_cpp11)
    target_compile_definitions(athena_html20_disabled_smoke PRIVATE ATHENA_HTML20_ENABLED=0)
    athena_configure_c(athena_html20_disabled_smoke)
    set_target_properties(athena_html20_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html20_disabled_smoke COMMAND athena_html20_disabled_smoke)
    set(ATHENA_HTML32_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001161_html32_tables/golden/tables-v1.athb")
    add_executable(athena_html32_smoke tests/cases/001161_html32_tables/html32_smoke.c)
    target_link_libraries(athena_html32_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html32_smoke)
    set_target_properties(athena_html32_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html32_smoke COMMAND athena_html32_smoke "${ATHENA_HTML32_PACKAGE}")
    add_executable(athena_html32_cpp11_smoke
        tests/cases/001161_html32_tables/html32_consumer.cpp)
    target_link_libraries(athena_html32_cpp11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_html32_cpp11_smoke 11)
    add_test(NAME athena_html32_cpp11_smoke COMMAND athena_html32_cpp11_smoke
        "${ATHENA_HTML32_PACKAGE}")
    add_executable(athena_html32_disabled_smoke
        tests/cases/001161_html32_tables/html32_disabled_smoke.c)
    target_link_libraries(athena_html32_disabled_smoke PRIVATE athena_implementation_disabled_cpp11)
    target_compile_definitions(athena_html32_disabled_smoke PRIVATE ATHENA_HTML32_ENABLED=0)
    athena_configure_c(athena_html32_disabled_smoke)
    set_target_properties(athena_html32_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html32_disabled_smoke COMMAND athena_html32_disabled_smoke)
    set(ATHENA_HTML401_STRICT_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001162_html401_profiles/golden/strict-v1.athb")
    set(ATHENA_HTML401_TRANSITIONAL_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001162_html401_profiles/golden/transitional-v1.athb")
    set(ATHENA_HTML401_FRAMESET_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001162_html401_profiles/golden/frameset-v1.athb")
    add_executable(athena_html401_smoke tests/cases/001162_html401_profiles/html401_smoke.c)
    target_link_libraries(athena_html401_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html401_smoke)
    set_target_properties(athena_html401_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html401_smoke COMMAND athena_html401_smoke
        "${ATHENA_HTML401_STRICT_PACKAGE}" "${ATHENA_HTML401_TRANSITIONAL_PACKAGE}"
        "${ATHENA_HTML401_FRAMESET_PACKAGE}")
    add_executable(athena_html401_cpp11_smoke
        tests/cases/001162_html401_profiles/html401_consumer.cpp)
    target_link_libraries(athena_html401_cpp11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_html401_cpp11_smoke 11)
    add_test(NAME athena_html401_cpp11_smoke COMMAND athena_html401_cpp11_smoke
        "${ATHENA_HTML401_STRICT_PACKAGE}" "${ATHENA_HTML401_TRANSITIONAL_PACKAGE}"
        "${ATHENA_HTML401_FRAMESET_PACKAGE}")
    add_executable(athena_html401_disabled_smoke
        tests/cases/001162_html401_profiles/html401_disabled_smoke.c)
    target_link_libraries(athena_html401_disabled_smoke PRIVATE athena_implementation_disabled_cpp11)
    target_compile_definitions(athena_html401_disabled_smoke PRIVATE ATHENA_HTML401_ENABLED=0)
    athena_configure_c(athena_html401_disabled_smoke)
    set_target_properties(athena_html401_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html401_disabled_smoke COMMAND athena_html401_disabled_smoke)
    set(ATHENA_XHTML_STRICT_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001168_xhtml_profiles/golden/strict-v1.athb")
    set(ATHENA_XHTML_TRANSITIONAL_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001168_xhtml_profiles/golden/transitional-v1.athb")
    set(ATHENA_XHTML_FRAMESET_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001168_xhtml_profiles/golden/frameset-v1.athb")
    set(ATHENA_XHTML11_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001168_xhtml_profiles/golden/xhtml11-v1.athb")
    add_executable(athena_xhtml_smoke tests/cases/001168_xhtml_profiles/xhtml_smoke.c)
    target_link_libraries(athena_xhtml_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_xhtml_smoke)
    set_target_properties(athena_xhtml_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_xhtml_smoke COMMAND athena_xhtml_smoke
        "${ATHENA_XHTML_STRICT_PACKAGE}" "${ATHENA_XHTML_TRANSITIONAL_PACKAGE}"
        "${ATHENA_XHTML_FRAMESET_PACKAGE}" "${ATHENA_XHTML11_PACKAGE}")
    add_executable(athena_xhtml_cpp11_smoke tests/cases/001168_xhtml_profiles/xhtml_consumer.cpp)
    target_link_libraries(athena_xhtml_cpp11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_xhtml_cpp11_smoke 11)
    add_test(NAME athena_xhtml_cpp11_smoke COMMAND athena_xhtml_cpp11_smoke
        "${ATHENA_XHTML_STRICT_PACKAGE}" "${ATHENA_XHTML_TRANSITIONAL_PACKAGE}"
        "${ATHENA_XHTML_FRAMESET_PACKAGE}" "${ATHENA_XHTML11_PACKAGE}")
    add_executable(athena_xhtml_disabled_smoke tests/cases/001168_xhtml_profiles/xhtml_disabled_smoke.c)
    target_link_libraries(athena_xhtml_disabled_smoke PRIVATE athena_implementation_disabled_cpp11)
    target_compile_definitions(athena_xhtml_disabled_smoke PRIVATE ATHENA_XHTML_ENABLED=0)
    athena_configure_c(athena_xhtml_disabled_smoke)
    set_target_properties(athena_xhtml_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_xhtml_disabled_smoke COMMAND athena_xhtml_disabled_smoke
        "${ATHENA_XHTML_STRICT_PACKAGE}")
    set(ATHENA_HTML50_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001169_html50_parser/golden/index-v1.athb")
    set(ATHENA_HTML50_IMPLIED_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001169_html50_parser/golden/implied-v1.athb")
    set(ATHENA_HTML50_RECOVERY_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001169_html50_parser/golden/recovery-v1.athb")
    set(ATHENA_HTML50_TOKENS_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001169_html50_parser/golden/tokens-v1.athb")
    add_executable(athena_html50_smoke tests/cases/001169_html50_parser/html50_smoke.c)
    target_link_libraries(athena_html50_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html50_smoke)
    set_target_properties(athena_html50_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_smoke COMMAND athena_html50_smoke
        "${ATHENA_HTML50_PACKAGE}" "${ATHENA_HTML50_IMPLIED_PACKAGE}"
        "${ATHENA_HTML50_RECOVERY_PACKAGE}" "${ATHENA_HTML50_TOKENS_PACKAGE}")
    add_executable(athena_html50_cpp11_smoke tests/cases/001169_html50_parser/html50_consumer.cpp)
    target_link_libraries(athena_html50_cpp11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_html50_cpp11_smoke 11)
    add_test(NAME athena_html50_cpp11_smoke COMMAND athena_html50_cpp11_smoke
        "${ATHENA_HTML50_PACKAGE}" "${ATHENA_HTML50_IMPLIED_PACKAGE}"
        "${ATHENA_HTML50_RECOVERY_PACKAGE}" "${ATHENA_HTML50_TOKENS_PACKAGE}")
    add_executable(athena_html50_disabled_smoke tests/cases/001169_html50_parser/html50_disabled_smoke.c)
    target_link_libraries(athena_html50_disabled_smoke PRIVATE athena_implementation_disabled_cpp11)
    target_compile_definitions(athena_html50_disabled_smoke PRIVATE ATHENA_HTML50_ENABLED=0)
    athena_configure_c(athena_html50_disabled_smoke)
    set_target_properties(athena_html50_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_disabled_smoke COMMAND athena_html50_disabled_smoke
        "${ATHENA_HTML50_PACKAGE}")
    set(ATHENA_HTML50_FORMS_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001170_html50_forms/golden/forms-v1.athb")
    add_executable(athena_html50_forms_smoke tests/cases/001170_html50_forms/html50_forms_smoke.c)
    target_link_libraries(athena_html50_forms_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html50_forms_smoke)
    set_target_properties(athena_html50_forms_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_forms_smoke COMMAND athena_html50_forms_smoke
        "${ATHENA_HTML50_FORMS_PACKAGE}")
    add_executable(athena_html50_forms_cpp11_smoke tests/cases/001170_html50_forms/html50_forms_consumer.cpp)
    target_link_libraries(athena_html50_forms_cpp11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_html50_forms_cpp11_smoke 11)
    add_test(NAME athena_html50_forms_cpp11_smoke COMMAND athena_html50_forms_cpp11_smoke
        "${ATHENA_HTML50_FORMS_PACKAGE}")
    add_executable(athena_html50_forms_disabled_smoke tests/cases/001170_html50_forms/html50_forms_disabled_smoke.c)
    target_link_libraries(athena_html50_forms_disabled_smoke PRIVATE athena_implementation_disabled_cpp11)
    target_compile_definitions(athena_html50_forms_disabled_smoke PRIVATE ATHENA_HTML50_ENABLED=0)
    athena_configure_c(athena_html50_forms_disabled_smoke)
    set_target_properties(athena_html50_forms_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_forms_disabled_smoke COMMAND athena_html50_forms_disabled_smoke
        "${ATHENA_HTML50_FORMS_PACKAGE}")
    set(ATHENA_HTML50_VALUES_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001171_html50_input_values/golden/values-v1.athb")
    add_executable(athena_html50_values_smoke tests/cases/001171_html50_input_values/html50_values_smoke.c)
    target_link_libraries(athena_html50_values_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html50_values_smoke)
    set_target_properties(athena_html50_values_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_values_smoke COMMAND athena_html50_values_smoke
        "${ATHENA_HTML50_VALUES_PACKAGE}")
    add_executable(athena_html50_values_cpp11_smoke tests/cases/001171_html50_input_values/html50_values_consumer.cpp)
    target_link_libraries(athena_html50_values_cpp11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_html50_values_cpp11_smoke 11)
    add_test(NAME athena_html50_values_cpp11_smoke COMMAND athena_html50_values_cpp11_smoke
        "${ATHENA_HTML50_VALUES_PACKAGE}")
    set(ATHENA_HTML51_TEMPORAL_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001181_html51_temporal/golden/temporal-v1.athb")
    add_executable(athena_html51_temporal_smoke tests/cases/001181_html51_temporal/html51_temporal_smoke.c)
    target_link_libraries(athena_html51_temporal_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html51_temporal_smoke)
    set_target_properties(athena_html51_temporal_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html51_temporal_smoke COMMAND athena_html51_temporal_smoke
        "${ATHENA_HTML51_TEMPORAL_PACKAGE}")
    add_executable(athena_html51_temporal_disabled_smoke
        tests/cases/001181_html51_temporal/html51_temporal_disabled_smoke.c)
    target_link_libraries(athena_html51_temporal_disabled_smoke PRIVATE
        athena_implementation_html51_disabled_cpp11)
    target_compile_definitions(athena_html51_temporal_disabled_smoke PRIVATE ATHENA_HTML51_ENABLED=0)
    athena_configure_c(athena_html51_temporal_disabled_smoke)
    set_target_properties(athena_html51_temporal_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html51_temporal_disabled_smoke COMMAND athena_html51_temporal_disabled_smoke
        "${ATHENA_HTML51_TEMPORAL_PACKAGE}")
    set(ATHENA_HTML52_DELTA_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001182_html52_delta/golden/delta-v1.athb")
    add_executable(athena_html52_delta_smoke tests/cases/001182_html52_delta/html52_delta_smoke.c)
    target_link_libraries(athena_html52_delta_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html52_delta_smoke)
    set_target_properties(athena_html52_delta_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html52_delta_smoke COMMAND athena_html52_delta_smoke
        "${ATHENA_HTML52_DELTA_PACKAGE}")
    add_executable(athena_html52_delta_disabled_smoke
        tests/cases/001182_html52_delta/html52_delta_disabled_smoke.c)
    target_link_libraries(athena_html52_delta_disabled_smoke PRIVATE
        athena_implementation_html52_disabled_cpp11)
    target_compile_definitions(athena_html52_delta_disabled_smoke PRIVATE ATHENA_HTML52_ENABLED=0)
    athena_configure_c(athena_html52_delta_disabled_smoke)
    set_target_properties(athena_html52_delta_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html52_delta_disabled_smoke COMMAND athena_html52_delta_disabled_smoke
        "${ATHENA_HTML52_DELTA_PACKAGE}")
    set(ATHENA_HTML53_DELTA_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001183_html53_delta/golden/delta-v1.athb")
    add_executable(athena_html53_delta_smoke tests/cases/001183_html53_delta/html53_delta_smoke.c)
    target_link_libraries(athena_html53_delta_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html53_delta_smoke)
    set_target_properties(athena_html53_delta_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html53_delta_smoke COMMAND athena_html53_delta_smoke
        "${ATHENA_HTML53_DELTA_PACKAGE}")
    add_executable(athena_html53_delta_disabled_smoke
        tests/cases/001183_html53_delta/html53_delta_disabled_smoke.c)
    target_link_libraries(athena_html53_delta_disabled_smoke PRIVATE
        athena_implementation_html53_disabled_cpp11)
    target_compile_definitions(athena_html53_delta_disabled_smoke PRIVATE ATHENA_HTML53_ENABLED=0)
    athena_configure_c(athena_html53_delta_disabled_smoke)
    set_target_properties(athena_html53_delta_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html53_delta_disabled_smoke COMMAND athena_html53_delta_disabled_smoke
        "${ATHENA_HTML53_DELTA_PACKAGE}")
    set(ATHENA_DOM_MUTATION_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001184_dom_mutations/golden/mutations-v1.athb")
    add_executable(athena_dom_mutation_smoke tests/cases/001184_dom_mutations/dom_mutation_smoke.c)
    target_link_libraries(athena_dom_mutation_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_dom_mutation_smoke)
    set_target_properties(athena_dom_mutation_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_dom_mutation_smoke COMMAND athena_dom_mutation_smoke
        "${ATHENA_DOM_MUTATION_PACKAGE}")
    add_executable(athena_dom_mutation_disabled_smoke
        tests/cases/001184_dom_mutations/dom_mutation_disabled_smoke.c)
    target_link_libraries(athena_dom_mutation_disabled_smoke PRIVATE
        athena_implementation_dom_disabled_cpp11)
    target_compile_definitions(athena_dom_mutation_disabled_smoke PRIVATE
        ATHENA_DOM_MUTATIONS_ENABLED=0)
    athena_configure_c(athena_dom_mutation_disabled_smoke)
    set_target_properties(athena_dom_mutation_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_dom_mutation_disabled_smoke COMMAND athena_dom_mutation_disabled_smoke
        "${ATHENA_DOM_MUTATION_PACKAGE}")
    add_executable(athena_dom_mutation_fixed_smoke
        tests/cases/001184_dom_mutations/dom_mutation_fixed_smoke.c)
    target_link_libraries(athena_dom_mutation_fixed_smoke PRIVATE
        athena_implementation_dom_fixed_cpp11)
    target_compile_definitions(athena_dom_mutation_fixed_smoke PRIVATE
        ATHENA_REALLOCATION_ENABLED=0)
    athena_configure_c(athena_dom_mutation_fixed_smoke)
    set_target_properties(athena_dom_mutation_fixed_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_dom_mutation_fixed_smoke COMMAND athena_dom_mutation_fixed_smoke
        "${ATHENA_DOM_MUTATION_PACKAGE}")
    set(ATHENA_COMMENT_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001185_html50_comments/golden/comment-v1.athb")
    add_executable(athena_comment_smoke tests/cases/001185_html50_comments/comment_smoke.c)
    target_link_libraries(athena_comment_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_comment_smoke)
    set_target_properties(athena_comment_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_comment_smoke COMMAND athena_comment_smoke "${ATHENA_COMMENT_PACKAGE}")
    add_executable(athena_comment_disabled_smoke
        tests/cases/001185_html50_comments/comment_disabled_smoke.c)
    target_link_libraries(athena_comment_disabled_smoke PRIVATE
        athena_implementation_comments_disabled_cpp11)
    target_compile_definitions(athena_comment_disabled_smoke PRIVATE
        ATHENA_HTML50_COMMENTS_ENABLED=0)
    athena_configure_c(athena_comment_disabled_smoke)
    set_target_properties(athena_comment_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_comment_disabled_smoke COMMAND athena_comment_disabled_smoke
        "${ATHENA_COMMENT_PACKAGE}")
    set(ATHENA_DOCUMENT_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001187_html50_document_nodes/golden/document-v1.athb")
    add_executable(athena_document_smoke tests/cases/001187_html50_document_nodes/document_smoke.c)
    target_link_libraries(athena_document_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_document_smoke)
    set_target_properties(athena_document_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_document_smoke COMMAND athena_document_smoke "${ATHENA_DOCUMENT_PACKAGE}")
    add_executable(athena_document_disabled_smoke
        tests/cases/001187_html50_document_nodes/document_disabled_smoke.c)
    target_link_libraries(athena_document_disabled_smoke PRIVATE
        athena_implementation_document_nodes_disabled_cpp11)
    target_compile_definitions(athena_document_disabled_smoke PRIVATE
        ATHENA_HTML50_DOCUMENT_NODES_ENABLED=0)
    athena_configure_c(athena_document_disabled_smoke)
    set_target_properties(athena_document_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_document_disabled_smoke COMMAND athena_document_disabled_smoke
        "${ATHENA_DOCUMENT_PACKAGE}")
    add_executable(athena_doctype_smoke tests/cases/001189_html50_doctype/doctype_smoke.c)
    target_link_libraries(athena_doctype_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_doctype_smoke)
    set_target_properties(athena_doctype_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_doctype_smoke COMMAND athena_doctype_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001189_html50_doctype/golden/public-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001189_html50_doctype/golden/system-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001189_html50_doctype/golden/both-v1.athb"
        "${ATHENA_DOCUMENT_PACKAGE}")
    add_executable(athena_css1_font_smoke tests/cases/001190_css1_font/css1_font_smoke.c)
    target_link_libraries(athena_css1_font_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_font_smoke)
    set_target_properties(athena_css1_font_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_font_smoke COMMAND athena_css1_font_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001190_css1_font/golden/font-v1.athb")
    add_executable(athena_css1_font_disabled_smoke
        tests/cases/001190_css1_font/css1_font_disabled_smoke.c)
    target_link_libraries(athena_css1_font_disabled_smoke PRIVATE
        athena_implementation_css1_font_disabled_cpp11)
    target_compile_definitions(athena_css1_font_disabled_smoke PRIVATE ATHENA_CSS1_FONT_ENABLED=0)
    athena_configure_c(athena_css1_font_disabled_smoke)
    set_target_properties(athena_css1_font_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_font_disabled_smoke COMMAND athena_css1_font_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001190_css1_font/golden/font-v1.athb")
    add_executable(athena_css1_color_smoke tests/cases/001191_css1_color/css1_color_smoke.c)
    target_link_libraries(athena_css1_color_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_color_smoke)
    set_target_properties(athena_css1_color_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_color_smoke COMMAND athena_css1_color_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001191_css1_color/golden/color-v1.athb")
    add_executable(athena_css1_color_disabled_smoke
        tests/cases/001191_css1_color/css1_color_disabled_smoke.c)
    target_link_libraries(athena_css1_color_disabled_smoke PRIVATE
        athena_implementation_css1_color_disabled_cpp11)
    target_compile_definitions(athena_css1_color_disabled_smoke PRIVATE ATHENA_CSS1_COLOR_ENABLED=0)
    athena_configure_c(athena_css1_color_disabled_smoke)
    set_target_properties(athena_css1_color_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_color_disabled_smoke COMMAND athena_css1_color_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001191_css1_color/golden/color-v1.athb")
    add_executable(athena_css1_background_smoke tests/cases/001192_css1_background/css1_background_smoke.c)
    target_link_libraries(athena_css1_background_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_background_smoke)
    set_target_properties(athena_css1_background_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_background_smoke COMMAND athena_css1_background_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001192_css1_background/golden/background-v1.athb")
    add_executable(athena_css1_background_disabled_smoke
        tests/cases/001192_css1_background/css1_background_disabled_smoke.c)
    target_link_libraries(athena_css1_background_disabled_smoke PRIVATE
        athena_implementation_css1_background_disabled_cpp11)
    target_compile_definitions(athena_css1_background_disabled_smoke PRIVATE
        ATHENA_CSS1_BACKGROUND_ENABLED=0)
    athena_configure_c(athena_css1_background_disabled_smoke)
    set_target_properties(athena_css1_background_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_background_disabled_smoke COMMAND athena_css1_background_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001192_css1_background/golden/background-v1.athb")
    add_executable(athena_css1_position_smoke tests/cases/001193_css1_background_position/css1_position_smoke.c)
    target_link_libraries(athena_css1_position_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_position_smoke)
    set_target_properties(athena_css1_position_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_position_smoke COMMAND athena_css1_position_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001193_css1_background_position/golden/position-v1.athb")
    add_executable(athena_css1_position_disabled_smoke
        tests/cases/001193_css1_background_position/css1_position_disabled_smoke.c)
    target_link_libraries(athena_css1_position_disabled_smoke PRIVATE
        athena_implementation_css1_background_disabled_cpp11)
    target_compile_definitions(athena_css1_position_disabled_smoke PRIVATE ATHENA_CSS1_BACKGROUND_ENABLED=0)
    athena_configure_c(athena_css1_position_disabled_smoke)
    set_target_properties(athena_css1_position_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_position_disabled_smoke COMMAND athena_css1_position_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001193_css1_background_position/golden/position-v1.athb")
    add_executable(athena_css1_shorthand_smoke tests/cases/001194_css1_background_shorthand/css1_shorthand_smoke.c)
    target_link_libraries(athena_css1_shorthand_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_shorthand_smoke)
    set_target_properties(athena_css1_shorthand_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_shorthand_smoke COMMAND athena_css1_shorthand_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001194_css1_background_shorthand/golden/shorthand-v1.athb")
    add_executable(athena_css1_shorthand_disabled_smoke
        tests/cases/001194_css1_background_shorthand/css1_shorthand_disabled_smoke.c)
    target_link_libraries(athena_css1_shorthand_disabled_smoke PRIVATE
        athena_implementation_css1_background_disabled_cpp11)
    target_compile_definitions(athena_css1_shorthand_disabled_smoke PRIVATE
        ATHENA_CSS1_BACKGROUND_ENABLED=0)
    athena_configure_c(athena_css1_shorthand_disabled_smoke)
    set_target_properties(athena_css1_shorthand_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_shorthand_disabled_smoke COMMAND athena_css1_shorthand_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001194_css1_background_shorthand/golden/shorthand-v1.athb")
    add_executable(athena_css1_spacing_smoke tests/cases/001195_css1_text_spacing/css1_spacing_smoke.c)
    target_link_libraries(athena_css1_spacing_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_spacing_smoke)
    set_target_properties(athena_css1_spacing_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_spacing_smoke COMMAND athena_css1_spacing_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001195_css1_text_spacing/golden/spacing-v1.athb")
    add_executable(athena_css1_spacing_disabled_smoke
        tests/cases/001195_css1_text_spacing/css1_spacing_disabled_smoke.c)
    target_link_libraries(athena_css1_spacing_disabled_smoke PRIVATE
        athena_implementation_css1_spacing_disabled_cpp11)
    target_compile_definitions(athena_css1_spacing_disabled_smoke PRIVATE ATHENA_CSS1_SPACING_ENABLED=0)
    athena_configure_c(athena_css1_spacing_disabled_smoke)
    set_target_properties(athena_css1_spacing_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_spacing_disabled_smoke COMMAND athena_css1_spacing_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001195_css1_text_spacing/golden/spacing-v1.athb")
    add_executable(athena_css1_decoration_smoke
        tests/cases/001196_css1_text_decoration/css1_decoration_smoke.c)
    target_link_libraries(athena_css1_decoration_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_decoration_smoke)
    set_target_properties(athena_css1_decoration_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_decoration_smoke COMMAND athena_css1_decoration_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001196_css1_text_decoration/golden/decoration-v1.athb")
    add_executable(athena_css1_decoration_disabled_smoke
        tests/cases/001196_css1_text_decoration/css1_decoration_disabled_smoke.c)
    target_link_libraries(athena_css1_decoration_disabled_smoke PRIVATE
        athena_implementation_css1_decoration_disabled_cpp11)
    target_compile_definitions(athena_css1_decoration_disabled_smoke PRIVATE
        ATHENA_CSS1_DECORATION_ENABLED=0)
    athena_configure_c(athena_css1_decoration_disabled_smoke)
    set_target_properties(athena_css1_decoration_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_decoration_disabled_smoke COMMAND athena_css1_decoration_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001196_css1_text_decoration/golden/decoration-v1.athb")
    add_executable(athena_css1_transform_smoke tests/cases/001197_css1_text_transform/css1_transform_smoke.c)
    target_link_libraries(athena_css1_transform_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_transform_smoke)
    set_target_properties(athena_css1_transform_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_transform_smoke COMMAND athena_css1_transform_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001197_css1_text_transform/golden/transform-v1.athb")
    add_executable(athena_css1_transform_disabled_smoke
        tests/cases/001197_css1_text_transform/css1_transform_disabled_smoke.c)
    target_link_libraries(athena_css1_transform_disabled_smoke PRIVATE
        athena_implementation_css1_transform_disabled_cpp11)
    target_compile_definitions(athena_css1_transform_disabled_smoke PRIVATE
        ATHENA_CSS1_TRANSFORM_ENABLED=0)
    athena_configure_c(athena_css1_transform_disabled_smoke)
    set_target_properties(athena_css1_transform_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_transform_disabled_smoke COMMAND athena_css1_transform_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001197_css1_text_transform/golden/transform-v1.athb")
    add_executable(athena_css1_align_smoke tests/cases/001198_css1_text_align/css1_align_smoke.c)
    target_link_libraries(athena_css1_align_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_align_smoke)
    set_target_properties(athena_css1_align_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_align_smoke COMMAND athena_css1_align_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001198_css1_text_align/golden/align-v1.athb")
    add_executable(athena_css1_align_disabled_smoke
        tests/cases/001198_css1_text_align/css1_align_disabled_smoke.c)
    target_link_libraries(athena_css1_align_disabled_smoke PRIVATE
        athena_implementation_css1_align_disabled_cpp11)
    target_compile_definitions(athena_css1_align_disabled_smoke PRIVATE ATHENA_CSS1_ALIGN_ENABLED=0)
    athena_configure_c(athena_css1_align_disabled_smoke)
    set_target_properties(athena_css1_align_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_align_disabled_smoke COMMAND athena_css1_align_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001198_css1_text_align/golden/align-v1.athb")
    add_executable(athena_css1_indent_smoke tests/cases/001199_css1_text_indent/css1_indent_smoke.c)
    target_link_libraries(athena_css1_indent_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_indent_smoke)
    set_target_properties(athena_css1_indent_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_indent_smoke COMMAND athena_css1_indent_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001199_css1_text_indent/golden/indent-v1.athb")
    add_executable(athena_css1_indent_disabled_smoke
        tests/cases/001199_css1_text_indent/css1_indent_disabled_smoke.c)
    target_link_libraries(athena_css1_indent_disabled_smoke PRIVATE
        athena_implementation_css1_indent_disabled_cpp11)
    target_compile_definitions(athena_css1_indent_disabled_smoke PRIVATE ATHENA_CSS1_INDENT_ENABLED=0)
    athena_configure_c(athena_css1_indent_disabled_smoke)
    set_target_properties(athena_css1_indent_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_indent_disabled_smoke COMMAND athena_css1_indent_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001199_css1_text_indent/golden/indent-v1.athb")
    add_executable(athena_css1_vertical_smoke
        tests/cases/001200_css1_vertical_align/css1_vertical_smoke.c)
    target_link_libraries(athena_css1_vertical_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_vertical_smoke)
    set_target_properties(athena_css1_vertical_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_vertical_smoke COMMAND athena_css1_vertical_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001200_css1_vertical_align/golden/vertical-v1.athb")
    add_executable(athena_css1_vertical_disabled_smoke
        tests/cases/001200_css1_vertical_align/css1_vertical_disabled_smoke.c)
    target_link_libraries(athena_css1_vertical_disabled_smoke PRIVATE
        athena_implementation_css1_vertical_disabled_cpp11)
    target_compile_definitions(athena_css1_vertical_disabled_smoke PRIVATE
        ATHENA_CSS1_VERTICAL_ALIGN_ENABLED=0)
    athena_configure_c(athena_css1_vertical_disabled_smoke)
    set_target_properties(athena_css1_vertical_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_vertical_disabled_smoke COMMAND athena_css1_vertical_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001200_css1_vertical_align/golden/vertical-v1.athb")
    add_executable(athena_css1_margin_smoke tests/cases/001201_css1_margins/css1_margin_smoke.c)
    target_link_libraries(athena_css1_margin_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_margin_smoke)
    set_target_properties(athena_css1_margin_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_margin_smoke COMMAND athena_css1_margin_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001201_css1_margins/golden/margins-v1.athb")
    add_executable(athena_css1_margin_disabled_smoke
        tests/cases/001201_css1_margins/css1_margin_disabled_smoke.c)
    target_link_libraries(athena_css1_margin_disabled_smoke PRIVATE
        athena_implementation_css1_margin_disabled_cpp11)
    target_compile_definitions(athena_css1_margin_disabled_smoke PRIVATE ATHENA_CSS1_MARGIN_ENABLED=0)
    athena_configure_c(athena_css1_margin_disabled_smoke)
    set_target_properties(athena_css1_margin_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_margin_disabled_smoke COMMAND athena_css1_margin_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001201_css1_margins/golden/margins-v1.athb")
    add_executable(athena_css1_padding_smoke tests/cases/001202_css1_padding/css1_padding_smoke.c)
    target_link_libraries(athena_css1_padding_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_padding_smoke)
    set_target_properties(athena_css1_padding_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_padding_smoke COMMAND athena_css1_padding_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001202_css1_padding/golden/padding-v1.athb")
    add_executable(athena_css1_padding_disabled_smoke
        tests/cases/001202_css1_padding/css1_padding_disabled_smoke.c)
    target_link_libraries(athena_css1_padding_disabled_smoke PRIVATE
        athena_implementation_css1_padding_disabled_cpp11)
    target_compile_definitions(athena_css1_padding_disabled_smoke PRIVATE ATHENA_CSS1_PADDING_ENABLED=0)
    athena_configure_c(athena_css1_padding_disabled_smoke)
    set_target_properties(athena_css1_padding_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_padding_disabled_smoke COMMAND athena_css1_padding_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001202_css1_padding/golden/padding-v1.athb")
    add_executable(athena_css1_border_smoke tests/cases/001203_css1_border_width/css1_border_smoke.c)
    target_link_libraries(athena_css1_border_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_border_smoke)
    set_target_properties(athena_css1_border_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_border_smoke COMMAND athena_css1_border_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001203_css1_border_width/golden/border-v1.athb")
    add_executable(athena_css1_border_disabled_smoke
        tests/cases/001203_css1_border_width/css1_border_disabled_smoke.c)
    target_link_libraries(athena_css1_border_disabled_smoke PRIVATE
        athena_implementation_css1_border_disabled_cpp11)
    target_compile_definitions(athena_css1_border_disabled_smoke PRIVATE
        ATHENA_CSS1_BORDER_WIDTH_ENABLED=0)
    athena_configure_c(athena_css1_border_disabled_smoke)
    set_target_properties(athena_css1_border_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_border_disabled_smoke COMMAND athena_css1_border_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001203_css1_border_width/golden/border-v1.athb")
    add_executable(athena_css1_border_color_smoke
        tests/cases/001204_css1_border_color/css1_border_color_smoke.c)
    target_link_libraries(athena_css1_border_color_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_border_color_smoke)
    set_target_properties(athena_css1_border_color_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_border_color_smoke COMMAND athena_css1_border_color_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001204_css1_border_color/golden/colors-v1.athb")
    add_executable(athena_css1_border_color_disabled_smoke
        tests/cases/001204_css1_border_color/css1_border_color_disabled_smoke.c)
    target_link_libraries(athena_css1_border_color_disabled_smoke PRIVATE
        athena_implementation_css1_border_color_disabled_cpp11)
    target_compile_definitions(athena_css1_border_color_disabled_smoke PRIVATE
        ATHENA_CSS1_BORDER_COLOR_ENABLED=0)
    athena_configure_c(athena_css1_border_color_disabled_smoke)
    set_target_properties(athena_css1_border_color_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_border_color_disabled_smoke COMMAND athena_css1_border_color_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001204_css1_border_color/golden/colors-v1.athb")
    add_executable(athena_css1_border_style_smoke
        tests/cases/001205_css1_border_style/css1_border_style_smoke.c)
    target_link_libraries(athena_css1_border_style_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_border_style_smoke)
    set_target_properties(athena_css1_border_style_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_border_style_smoke COMMAND athena_css1_border_style_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001205_css1_border_style/golden/styles-v1.athb")
    add_executable(athena_css1_border_style_disabled_smoke
        tests/cases/001205_css1_border_style/css1_border_style_disabled_smoke.c)
    target_link_libraries(athena_css1_border_style_disabled_smoke PRIVATE
        athena_implementation_css1_border_style_disabled_cpp11)
    target_compile_definitions(athena_css1_border_style_disabled_smoke PRIVATE
        ATHENA_CSS1_BORDER_STYLE_ENABLED=0)
    athena_configure_c(athena_css1_border_style_disabled_smoke)
    set_target_properties(athena_css1_border_style_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_border_style_disabled_smoke COMMAND athena_css1_border_style_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001205_css1_border_style/golden/styles-v1.athb")
    add_executable(athena_css1_border_shorthand_smoke
        tests/cases/001206_css1_border_shorthand/css1_border_shorthand_smoke.c)
    target_link_libraries(athena_css1_border_shorthand_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_border_shorthand_smoke)
    set_target_properties(athena_css1_border_shorthand_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_border_shorthand_smoke COMMAND athena_css1_border_shorthand_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001206_css1_border_shorthand/golden/shorthand-v1.athb")
    add_executable(athena_css1_border_shorthand_disabled_smoke
        tests/cases/001206_css1_border_shorthand/css1_border_shorthand_disabled_smoke.c)
    target_link_libraries(athena_css1_border_shorthand_disabled_smoke PRIVATE
        athena_implementation_css1_border_shorthand_disabled_cpp11)
    target_compile_definitions(athena_css1_border_shorthand_disabled_smoke PRIVATE
        ATHENA_CSS1_BORDER_SHORTHAND_ENABLED=0)
    athena_configure_c(athena_css1_border_shorthand_disabled_smoke)
    set_target_properties(athena_css1_border_shorthand_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_border_shorthand_disabled_smoke COMMAND athena_css1_border_shorthand_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001206_css1_border_shorthand/golden/shorthand-v1.athb")
    add_executable(athena_css1_display_smoke
        tests/cases/001207_css1_display/css1_display_smoke.c)
    target_link_libraries(athena_css1_display_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_display_smoke)
    set_target_properties(athena_css1_display_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_display_smoke COMMAND athena_css1_display_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001207_css1_display/golden/display-v1.athb")
    add_executable(athena_css1_display_disabled_smoke
        tests/cases/001207_css1_display/css1_display_disabled_smoke.c)
    target_link_libraries(athena_css1_display_disabled_smoke PRIVATE
        athena_implementation_css1_display_disabled_cpp11)
    target_compile_definitions(athena_css1_display_disabled_smoke PRIVATE
        ATHENA_CSS1_DISPLAY_ENABLED=0)
    athena_configure_c(athena_css1_display_disabled_smoke)
    set_target_properties(athena_css1_display_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_display_disabled_smoke COMMAND athena_css1_display_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001207_css1_display/golden/display-v1.athb")
    add_executable(athena_css1_float_smoke
        tests/cases/001208_css1_float_clear/css1_float_smoke.c)
    target_link_libraries(athena_css1_float_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_float_smoke)
    set_target_properties(athena_css1_float_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_float_smoke COMMAND athena_css1_float_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001208_css1_float_clear/golden/float-v1.athb")
    add_executable(athena_css1_float_disabled_smoke
        tests/cases/001208_css1_float_clear/css1_float_disabled_smoke.c)
    target_link_libraries(athena_css1_float_disabled_smoke PRIVATE
        athena_implementation_css1_float_disabled_cpp11)
    target_compile_definitions(athena_css1_float_disabled_smoke PRIVATE
        ATHENA_CSS1_FLOAT_ENABLED=0)
    athena_configure_c(athena_css1_float_disabled_smoke)
    set_target_properties(athena_css1_float_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_float_disabled_smoke COMMAND athena_css1_float_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001208_css1_float_clear/golden/float-v1.athb")
    add_executable(athena_css1_list_style_smoke
        tests/cases/001209_css1_list_style/css1_list_style_smoke.c)
    target_link_libraries(athena_css1_list_style_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_list_style_smoke)
    set_target_properties(athena_css1_list_style_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_list_style_smoke COMMAND athena_css1_list_style_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001209_css1_list_style/golden/list-v1.athb")
    add_executable(athena_css1_list_style_disabled_smoke
        tests/cases/001209_css1_list_style/css1_list_style_disabled_smoke.c)
    target_link_libraries(athena_css1_list_style_disabled_smoke PRIVATE
        athena_implementation_css1_list_style_disabled_cpp11)
    target_compile_definitions(athena_css1_list_style_disabled_smoke PRIVATE
        ATHENA_CSS1_LIST_STYLE_ENABLED=0)
    athena_configure_c(athena_css1_list_style_disabled_smoke)
    set_target_properties(athena_css1_list_style_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_list_style_disabled_smoke COMMAND athena_css1_list_style_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001209_css1_list_style/golden/list-v1.athb")
    add_executable(athena_css1_box_smoke
        tests/cases/001210_css1_box_whitespace/css1_box_smoke.c)
    target_link_libraries(athena_css1_box_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_box_smoke)
    set_target_properties(athena_css1_box_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_box_smoke COMMAND athena_css1_box_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001210_css1_box_whitespace/golden/box-v1.athb")
    add_executable(athena_css1_box_disabled_smoke
        tests/cases/001210_css1_box_whitespace/css1_box_disabled_smoke.c)
    target_link_libraries(athena_css1_box_disabled_smoke PRIVATE
        athena_implementation_css1_box_size_disabled_cpp11)
    target_compile_definitions(athena_css1_box_disabled_smoke PRIVATE
        ATHENA_CSS1_BOX_SIZE_ENABLED=0)
    athena_configure_c(athena_css1_box_disabled_smoke)
    set_target_properties(athena_css1_box_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_box_disabled_smoke COMMAND athena_css1_box_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001210_css1_box_whitespace/golden/box-v1.athb")
    add_executable(athena_css1_white_space_disabled_smoke
        tests/cases/001210_css1_box_whitespace/css1_white_space_disabled_smoke.c)
    target_link_libraries(athena_css1_white_space_disabled_smoke PRIVATE
        athena_implementation_css1_white_space_disabled_cpp11)
    target_compile_definitions(athena_css1_white_space_disabled_smoke PRIVATE
        ATHENA_CSS1_WHITE_SPACE_ENABLED=0)
    athena_configure_c(athena_css1_white_space_disabled_smoke)
    set_target_properties(athena_css1_white_space_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_white_space_disabled_smoke COMMAND athena_css1_white_space_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001210_css1_box_whitespace/golden/box-v1.athb")
    add_executable(athena_css1_cascade_smoke
        tests/cases/001211_css1_cascade/css1_cascade_smoke.c)
    target_link_libraries(athena_css1_cascade_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_cascade_smoke)
    set_target_properties(athena_css1_cascade_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_cascade_smoke COMMAND athena_css1_cascade_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001211_css1_cascade/golden/cascade-v1.athb")
    add_executable(athena_css1_cascade_disabled_smoke
        tests/cases/001211_css1_cascade/css1_cascade_disabled_smoke.c)
    target_link_libraries(athena_css1_cascade_disabled_smoke PRIVATE
        athena_implementation_css1_cascade_disabled_cpp11)
    target_compile_definitions(athena_css1_cascade_disabled_smoke PRIVATE
        ATHENA_CSS1_CASCADE_ENABLED=0)
    athena_configure_c(athena_css1_cascade_disabled_smoke)
    set_target_properties(athena_css1_cascade_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_cascade_disabled_smoke COMMAND athena_css1_cascade_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001211_css1_cascade/golden/cascade-v1.athb")
    add_executable(athena_css1_pseudo_smoke
        tests/cases/001212_css1_pseudo/css1_pseudo_smoke.c)
    target_link_libraries(athena_css1_pseudo_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css1_pseudo_smoke)
    set_target_properties(athena_css1_pseudo_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_pseudo_smoke COMMAND athena_css1_pseudo_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001212_css1_pseudo/golden/link-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001212_css1_pseudo/golden/visited-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001212_css1_pseudo/golden/active-v1.athb")
    add_executable(athena_css1_pseudo_disabled_smoke
        tests/cases/001212_css1_pseudo/css1_pseudo_disabled_smoke.c)
    target_link_libraries(athena_css1_pseudo_disabled_smoke PRIVATE
        athena_implementation_css1_pseudo_disabled_cpp11)
    target_compile_definitions(athena_css1_pseudo_disabled_smoke PRIVATE
        ATHENA_CSS1_PSEUDO_ENABLED=0)
    athena_configure_c(athena_css1_pseudo_disabled_smoke)
    set_target_properties(athena_css1_pseudo_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css1_pseudo_disabled_smoke COMMAND athena_css1_pseudo_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001212_css1_pseudo/golden/link-v1.athb")
    add_executable(athena_css2_selectors_smoke
        tests/cases/001214_css2_selectors/css2_selectors_smoke.c)
    target_link_libraries(athena_css2_selectors_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css2_selectors_smoke)
    set_target_properties(athena_css2_selectors_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_selectors_smoke COMMAND athena_css2_selectors_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001214_css2_selectors/golden/idle-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001214_css2_selectors/golden/active-v1.athb")
    add_executable(athena_css2_selectors_disabled_smoke
        tests/cases/001214_css2_selectors/css2_selectors_disabled_smoke.c)
    target_link_libraries(athena_css2_selectors_disabled_smoke PRIVATE
        athena_implementation_css2_selectors_disabled_cpp11)
    target_compile_definitions(athena_css2_selectors_disabled_smoke PRIVATE
        ATHENA_CSS2_SELECTORS_ENABLED=0)
    athena_configure_c(athena_css2_selectors_disabled_smoke)
    set_target_properties(athena_css2_selectors_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_selectors_disabled_smoke COMMAND athena_css2_selectors_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001214_css2_selectors/golden/idle-v1.athb")
    add_executable(athena_css2_origins_smoke
        tests/cases/001215_css2_cascade_origins/css2_origins_smoke.c)
    target_link_libraries(athena_css2_origins_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css2_origins_smoke)
    set_target_properties(athena_css2_origins_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_origins_smoke COMMAND athena_css2_origins_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001215_css2_cascade_origins/golden/origins-v1.athb")
    add_executable(athena_css2_origins_disabled_smoke
        tests/cases/001215_css2_cascade_origins/css2_origins_disabled_smoke.c)
    target_link_libraries(athena_css2_origins_disabled_smoke PRIVATE
        athena_implementation_css2_origins_disabled_cpp11)
    target_compile_definitions(athena_css2_origins_disabled_smoke PRIVATE
        ATHENA_CSS2_CASCADE_ORIGINS_ENABLED=0)
    athena_configure_c(athena_css2_origins_disabled_smoke)
    set_target_properties(athena_css2_origins_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_origins_disabled_smoke COMMAND athena_css2_origins_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001215_css2_cascade_origins/golden/origins-v1.athb")
    add_executable(athena_css2_text_smoke
        tests/cases/001216_css2_text/css2_text_smoke.c)
    target_link_libraries(athena_css2_text_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css2_text_smoke)
    set_target_properties(athena_css2_text_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_text_smoke COMMAND athena_css2_text_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001216_css2_text/golden/text-v1.athb")
    add_executable(athena_css2_text_disabled_smoke
        tests/cases/001216_css2_text/css2_text_disabled_smoke.c)
    target_link_libraries(athena_css2_text_disabled_smoke PRIVATE
        athena_implementation_css2_text_disabled_cpp11)
    target_compile_definitions(athena_css2_text_disabled_smoke PRIVATE
        ATHENA_CSS2_TEXT_ENABLED=0)
    athena_configure_c(athena_css2_text_disabled_smoke)
    set_target_properties(athena_css2_text_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_text_disabled_smoke COMMAND athena_css2_text_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001216_css2_text/golden/text-v1.athb")
    add_executable(athena_css2_position_smoke
        tests/cases/001217_css2_position/css2_position_smoke.c)
    target_link_libraries(athena_css2_position_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css2_position_smoke)
    set_target_properties(athena_css2_position_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_position_smoke COMMAND athena_css2_position_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001217_css2_position/golden/position-v1.athb")
    add_executable(athena_css2_position_disabled_smoke
        tests/cases/001217_css2_position/css2_position_disabled_smoke.c)
    target_link_libraries(athena_css2_position_disabled_smoke PRIVATE
        athena_implementation_css2_position_disabled_cpp11)
    target_compile_definitions(athena_css2_position_disabled_smoke PRIVATE
        ATHENA_CSS2_POSITION_ENABLED=0)
    athena_configure_c(athena_css2_position_disabled_smoke)
    set_target_properties(athena_css2_position_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_position_disabled_smoke COMMAND athena_css2_position_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001217_css2_position/golden/position-v1.athb")
    add_executable(athena_css2_sizing_smoke
        tests/cases/001218_css2_sizing/css2_sizing_smoke.c)
    target_link_libraries(athena_css2_sizing_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css2_sizing_smoke)
    set_target_properties(athena_css2_sizing_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_sizing_smoke COMMAND athena_css2_sizing_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001218_css2_sizing/golden/sizing-v1.athb")
    add_executable(athena_css2_sizing_disabled_smoke
        tests/cases/001218_css2_sizing/css2_sizing_disabled_smoke.c)
    target_link_libraries(athena_css2_sizing_disabled_smoke PRIVATE
        athena_implementation_css2_sizing_disabled_cpp11)
    target_compile_definitions(athena_css2_sizing_disabled_smoke PRIVATE
        ATHENA_CSS2_SIZING_ENABLED=0)
    athena_configure_c(athena_css2_sizing_disabled_smoke)
    set_target_properties(athena_css2_sizing_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_sizing_disabled_smoke COMMAND athena_css2_sizing_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001218_css2_sizing/golden/sizing-v1.athb")
    add_executable(athena_css2_tables_smoke
        tests/cases/001219_css2_tables/css2_tables_smoke.c)
    target_link_libraries(athena_css2_tables_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css2_tables_smoke)
    set_target_properties(athena_css2_tables_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_tables_smoke COMMAND athena_css2_tables_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001219_css2_tables/golden/tables-v1.athb")
    add_executable(athena_css2_tables_disabled_smoke
        tests/cases/001219_css2_tables/css2_tables_disabled_smoke.c)
    target_link_libraries(athena_css2_tables_disabled_smoke PRIVATE
        athena_implementation_css2_table_disabled_cpp11)
    target_compile_definitions(athena_css2_tables_disabled_smoke PRIVATE
        ATHENA_CSS2_TABLE_ENABLED=0)
    athena_configure_c(athena_css2_tables_disabled_smoke)
    set_target_properties(athena_css2_tables_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_tables_disabled_smoke COMMAND athena_css2_tables_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001219_css2_tables/golden/tables-v1.athb")
    add_executable(athena_css2_content_smoke
        tests/cases/001220_css2_content/css2_content_smoke.c)
    target_link_libraries(athena_css2_content_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css2_content_smoke)
    set_target_properties(athena_css2_content_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_content_smoke COMMAND athena_css2_content_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001220_css2_content/golden/content-v1.athb")
    add_executable(athena_css2_content_disabled_smoke
        tests/cases/001220_css2_content/css2_content_disabled_smoke.c)
    target_link_libraries(athena_css2_content_disabled_smoke PRIVATE
        athena_implementation_css2_content_disabled_cpp11)
    target_compile_definitions(athena_css2_content_disabled_smoke PRIVATE
        ATHENA_CSS2_CONTENT_ENABLED=0)
    athena_configure_c(athena_css2_content_disabled_smoke)
    set_target_properties(athena_css2_content_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_content_disabled_smoke COMMAND athena_css2_content_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001220_css2_content/golden/content-v1.athb")
    add_executable(athena_css2_outline_smoke
        tests/cases/001221_css2_outline_cursor/css2_outline_smoke.c)
    target_link_libraries(athena_css2_outline_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css2_outline_smoke)
    set_target_properties(athena_css2_outline_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_outline_smoke COMMAND athena_css2_outline_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001221_css2_outline_cursor/golden/outline-v1.athb")
    add_executable(athena_css2_outline_disabled_smoke
        tests/cases/001221_css2_outline_cursor/css2_outline_disabled_smoke.c)
    target_link_libraries(athena_css2_outline_disabled_smoke PRIVATE
        athena_implementation_css2_outline_disabled_cpp11)
    target_compile_definitions(athena_css2_outline_disabled_smoke PRIVATE
        ATHENA_CSS2_OUTLINE_ENABLED=0 ATHENA_CSS2_CURSOR_ENABLED=0)
    athena_configure_c(athena_css2_outline_disabled_smoke)
    set_target_properties(athena_css2_outline_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_outline_disabled_smoke COMMAND athena_css2_outline_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001221_css2_outline_cursor/golden/outline-v1.athb")
    add_executable(athena_css2_pages_smoke
        tests/cases/001222_css2_pages/css2_pages_smoke.c)
    target_link_libraries(athena_css2_pages_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css2_pages_smoke)
    set_target_properties(athena_css2_pages_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_pages_smoke COMMAND athena_css2_pages_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001222_css2_pages/golden/pages-v1.athb")
    add_executable(athena_css2_pages_disabled_smoke
        tests/cases/001222_css2_pages/css2_pages_disabled_smoke.c)
    target_link_libraries(athena_css2_pages_disabled_smoke PRIVATE
        athena_implementation_css2_page_disabled_cpp11)
    target_compile_definitions(athena_css2_pages_disabled_smoke PRIVATE ATHENA_CSS2_PAGE_ENABLED=0)
    athena_configure_c(athena_css2_pages_disabled_smoke)
    set_target_properties(athena_css2_pages_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_pages_disabled_smoke COMMAND athena_css2_pages_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001222_css2_pages/golden/pages-v1.athb")
    add_executable(athena_css2_aural_smoke
        tests/cases/001223_css2_aural/css2_aural_smoke.c)
    target_link_libraries(athena_css2_aural_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css2_aural_smoke)
    set_target_properties(athena_css2_aural_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_aural_smoke COMMAND athena_css2_aural_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001223_css2_aural/golden/aural-v1.athb")
    add_executable(athena_css2_aural_disabled_smoke
        tests/cases/001223_css2_aural/css2_aural_disabled_smoke.c)
    target_link_libraries(athena_css2_aural_disabled_smoke PRIVATE
        athena_implementation_css2_aural_disabled_cpp11)
    target_compile_definitions(athena_css2_aural_disabled_smoke PRIVATE ATHENA_CSS2_AURAL_ENABLED=0)
    athena_configure_c(athena_css2_aural_disabled_smoke)
    set_target_properties(athena_css2_aural_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_aural_disabled_smoke COMMAND athena_css2_aural_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001223_css2_aural/golden/aural-v1.athb")
    add_executable(athena_css2_acceptance_smoke
        tests/cases/001224_css2_acceptance/css2_acceptance_smoke.c)
    target_link_libraries(athena_css2_acceptance_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css2_acceptance_smoke)
    set_target_properties(athena_css2_acceptance_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css2_acceptance_smoke COMMAND athena_css2_acceptance_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001224_css2_acceptance/golden/float-position-v1.athb")
    add_executable(athena_css21_delta_smoke
        tests/cases/001225_css21_delta/css21_delta_smoke.c)
    target_link_libraries(athena_css21_delta_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css21_delta_smoke)
    set_target_properties(athena_css21_delta_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css21_delta_smoke COMMAND athena_css21_delta_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001225_css21_delta/golden/delta-v1.athb")
    add_executable(athena_css21_delta_disabled_smoke
        tests/cases/001225_css21_delta/css21_delta_disabled_smoke.c)
    target_link_libraries(athena_css21_delta_disabled_smoke PRIVATE
        athena_implementation_css21_disabled_cpp11)
    target_compile_definitions(athena_css21_delta_disabled_smoke PRIVATE ATHENA_CSS21_ENABLED=0)
    athena_configure_c(athena_css21_delta_disabled_smoke)
    set_target_properties(athena_css21_delta_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css21_delta_disabled_smoke COMMAND athena_css21_delta_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001225_css21_delta/golden/delta-v1.athb")
    add_executable(athena_css21_list_font_smoke
        tests/cases/001226_css21_list_font/css21_list_font_smoke.c)
    target_link_libraries(athena_css21_list_font_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css21_list_font_smoke)
    set_target_properties(athena_css21_list_font_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css21_list_font_smoke COMMAND athena_css21_list_font_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001226_css21_list_font/golden/ranges-v1.athb")
    add_executable(athena_css21_list_font_disabled_smoke
        tests/cases/001226_css21_list_font/css21_list_font_disabled_smoke.c)
    target_link_libraries(athena_css21_list_font_disabled_smoke PRIVATE
        athena_implementation_css21_disabled_cpp11)
    target_compile_definitions(athena_css21_list_font_disabled_smoke PRIVATE ATHENA_CSS21_ENABLED=0)
    athena_configure_c(athena_css21_list_font_disabled_smoke)
    set_target_properties(athena_css21_list_font_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css21_list_font_disabled_smoke COMMAND athena_css21_list_font_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001226_css21_list_font/golden/ranges-v1.athb")
    add_executable(athena_css21_table_content_smoke
        tests/cases/001227_css21_table_content/css21_table_content_smoke.c)
    target_link_libraries(athena_css21_table_content_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css21_table_content_smoke)
    set_target_properties(athena_css21_table_content_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css21_table_content_smoke COMMAND athena_css21_table_content_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001227_css21_table_content/golden/table-content-v1.athb")
    add_executable(athena_css21_table_content_disabled_smoke
        tests/cases/001227_css21_table_content/css21_table_content_disabled_smoke.c)
    target_link_libraries(athena_css21_table_content_disabled_smoke PRIVATE
        athena_implementation_css21_disabled_cpp11)
    target_compile_definitions(athena_css21_table_content_disabled_smoke PRIVATE ATHENA_CSS21_ENABLED=0)
    athena_configure_c(athena_css21_table_content_disabled_smoke)
    set_target_properties(athena_css21_table_content_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css21_table_content_disabled_smoke COMMAND athena_css21_table_content_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001227_css21_table_content/golden/table-content-v1.athb")
    add_executable(athena_css_syntax3_smoke
        tests/cases/001229_css_syntax3_tokens/css_syntax3_smoke.c)
    target_link_libraries(athena_css_syntax3_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css_syntax3_smoke)
    set_target_properties(athena_css_syntax3_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css_syntax3_smoke COMMAND athena_css_syntax3_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001229_css_syntax3_tokens/golden/tokens-v1.athb")
    add_executable(athena_css_syntax3_disabled_smoke
        tests/cases/001229_css_syntax3_tokens/css_syntax3_disabled_smoke.c)
    target_link_libraries(athena_css_syntax3_disabled_smoke PRIVATE
        athena_implementation_css_syntax3_disabled_cpp11)
    target_compile_definitions(athena_css_syntax3_disabled_smoke PRIVATE ATHENA_CSS_SYNTAX3_ENABLED=0)
    athena_configure_c(athena_css_syntax3_disabled_smoke)
    set_target_properties(athena_css_syntax3_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css_syntax3_disabled_smoke COMMAND athena_css_syntax3_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001229_css_syntax3_tokens/golden/tokens-v1.athb")
    add_executable(athena_css_values3_smoke
        tests/cases/001230_css_values3/css_values3_smoke.c)
    target_link_libraries(athena_css_values3_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css_values3_smoke)
    set_target_properties(athena_css_values3_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css_values3_smoke COMMAND athena_css_values3_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001230_css_values3/golden/values-v1.athb")
    add_executable(athena_css_values3_disabled_smoke
        tests/cases/001230_css_values3/css_values3_disabled_smoke.c)
    target_link_libraries(athena_css_values3_disabled_smoke PRIVATE
        athena_implementation_css_values3_disabled_cpp11)
    target_compile_definitions(athena_css_values3_disabled_smoke PRIVATE ATHENA_CSS_VALUES3_ENABLED=0)
    athena_configure_c(athena_css_values3_disabled_smoke)
    set_target_properties(athena_css_values3_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css_values3_disabled_smoke COMMAND athena_css_values3_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001230_css_values3/golden/values-v1.athb")
    add_executable(athena_css_namespaces3_smoke
        tests/cases/001231_css_namespaces3/css_namespaces3_smoke.c)
    target_link_libraries(athena_css_namespaces3_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css_namespaces3_smoke)
    set_target_properties(athena_css_namespaces3_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css_namespaces3_smoke COMMAND athena_css_namespaces3_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001231_css_namespaces3/golden/namespaces-v1.athb")
    add_executable(athena_css_namespaces3_disabled_smoke
        tests/cases/001231_css_namespaces3/css_namespaces3_disabled_smoke.c)
    target_link_libraries(athena_css_namespaces3_disabled_smoke PRIVATE
        athena_implementation_css_namespaces3_disabled_cpp11)
    target_compile_definitions(athena_css_namespaces3_disabled_smoke PRIVATE ATHENA_CSS_NAMESPACES3_ENABLED=0)
    athena_configure_c(athena_css_namespaces3_disabled_smoke)
    set_target_properties(athena_css_namespaces3_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css_namespaces3_disabled_smoke COMMAND athena_css_namespaces3_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001231_css_namespaces3/golden/namespaces-v1.athb")
    add_executable(athena_css_grammar3_smoke
        tests/cases/001232_css_grammar3/css_grammar3_smoke.c)
    target_link_libraries(athena_css_grammar3_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css_grammar3_smoke)
    set_target_properties(athena_css_grammar3_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css_grammar3_smoke COMMAND athena_css_grammar3_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001232_css_grammar3/golden/grammar-v1.athb")
    add_executable(athena_css_grammar3_disabled_smoke
        tests/cases/001232_css_grammar3/css_grammar3_disabled_smoke.c)
    target_link_libraries(athena_css_grammar3_disabled_smoke PRIVATE
        athena_implementation_css_grammar3_disabled_cpp11)
    target_compile_definitions(athena_css_grammar3_disabled_smoke PRIVATE ATHENA_CSS_GRAMMAR3_ENABLED=0)
    athena_configure_c(athena_css_grammar3_disabled_smoke)
    set_target_properties(athena_css_grammar3_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css_grammar3_disabled_smoke COMMAND athena_css_grammar3_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001232_css_grammar3/golden/grammar-v1.athb")
    add_executable(athena_css3_cascade_smoke
        tests/cases/001233_css3_cascade/css3_cascade_smoke.c)
    target_link_libraries(athena_css3_cascade_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_cascade_smoke)
    set_target_properties(athena_css3_cascade_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_cascade_smoke COMMAND athena_css3_cascade_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001233_css3_cascade/golden/cascade-v1.athb")
    add_executable(athena_css3_cascade_disabled_smoke
        tests/cases/001233_css3_cascade/css3_cascade_disabled_smoke.c)
    target_link_libraries(athena_css3_cascade_disabled_smoke PRIVATE
        athena_implementation_css_cascade3_disabled_cpp11)
    target_compile_definitions(athena_css3_cascade_disabled_smoke PRIVATE ATHENA_CSS_CASCADE3_ENABLED=0)
    athena_configure_c(athena_css3_cascade_disabled_smoke)
    set_target_properties(athena_css3_cascade_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_cascade_disabled_smoke COMMAND athena_css3_cascade_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001233_css3_cascade/golden/cascade-v1.athb")
    add_executable(athena_selectors3_smoke
        tests/cases/001234_selectors3/selectors3_smoke.c)
    target_link_libraries(athena_selectors3_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_selectors3_smoke)
    set_target_properties(athena_selectors3_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_selectors3_smoke COMMAND athena_selectors3_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001234_selectors3/golden/selectors-v1.athb")
    add_executable(athena_selectors3_disabled_smoke
        tests/cases/001234_selectors3/selectors3_disabled_smoke.c)
    target_link_libraries(athena_selectors3_disabled_smoke PRIVATE
        athena_implementation_selectors3_disabled_cpp11)
    target_compile_definitions(athena_selectors3_disabled_smoke PRIVATE ATHENA_SELECTORS3_ENABLED=0)
    athena_configure_c(athena_selectors3_disabled_smoke)
    set_target_properties(athena_selectors3_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_selectors3_disabled_smoke COMMAND athena_selectors3_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001234_selectors3/golden/selectors-v1.athb")
    add_executable(athena_conditional3_smoke
        tests/cases/001235_conditional3/conditional3_smoke.c)
    target_link_libraries(athena_conditional3_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_conditional3_smoke)
    set_target_properties(athena_conditional3_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_conditional3_smoke COMMAND athena_conditional3_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001235_conditional3/golden/conditional-v1.athb")
    add_executable(athena_conditional3_disabled_smoke
        tests/cases/001235_conditional3/conditional3_disabled_smoke.c)
    target_link_libraries(athena_conditional3_disabled_smoke PRIVATE
        athena_implementation_conditional3_disabled_cpp11)
    target_compile_definitions(athena_conditional3_disabled_smoke PRIVATE ATHENA_CONDITIONAL3_ENABLED=0)
    athena_configure_c(athena_conditional3_disabled_smoke)
    set_target_properties(athena_conditional3_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_conditional3_disabled_smoke COMMAND athena_conditional3_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001235_conditional3/golden/conditional-v1.athb")
    add_executable(athena_css3_acceptance_smoke
        tests/cases/001236_css3_cascade_acceptance/acceptance_smoke.c)
    target_link_libraries(athena_css3_acceptance_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_acceptance_smoke)
    set_target_properties(athena_css3_acceptance_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_acceptance_smoke COMMAND athena_css3_acceptance_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001236_css3_cascade_acceptance/golden/acceptance-v1.athb")
    add_executable(athena_css3_color_smoke
        tests/cases/001237_css3_color/css3_color_smoke.c)
    target_link_libraries(athena_css3_color_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_color_smoke)
    set_target_properties(athena_css3_color_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_color_smoke COMMAND athena_css3_color_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001237_css3_color/golden/color-v1.athb")
    add_executable(athena_css3_color_disabled_smoke
        tests/cases/001237_css3_color/css3_color_disabled_smoke.c)
    target_link_libraries(athena_css3_color_disabled_smoke PRIVATE
        athena_implementation_color3_disabled_cpp11)
    target_compile_definitions(athena_css3_color_disabled_smoke PRIVATE ATHENA_CSS_COLOR3_ENABLED=0)
    athena_configure_c(athena_css3_color_disabled_smoke)
    set_target_properties(athena_css3_color_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_color_disabled_smoke COMMAND athena_css3_color_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001237_css3_color/golden/color-v1.athb")
    add_executable(athena_css3_background_smoke
        tests/cases/001238_css3_background/css3_background_smoke.c)
    target_link_libraries(athena_css3_background_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_background_smoke)
    set_target_properties(athena_css3_background_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_background_smoke COMMAND athena_css3_background_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001238_css3_background/golden/background-v1.athb")
    add_executable(athena_css3_background_clip_smoke
        tests/cases/001238_css3_background/background_clip_smoke.c)
    target_link_libraries(athena_css3_background_clip_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_background_clip_smoke)
    set_target_properties(athena_css3_background_clip_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_background_clip_smoke COMMAND athena_css3_background_clip_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001238_css3_background/golden/background-clip-v1.athb")
    add_executable(athena_css3_background_disabled_smoke
        tests/cases/001238_css3_background/css3_background_disabled_smoke.c)
    target_link_libraries(athena_css3_background_disabled_smoke PRIVATE
        athena_implementation_background3_disabled_cpp11)
    target_compile_definitions(athena_css3_background_disabled_smoke PRIVATE ATHENA_BACKGROUND3_ENABLED=0)
    athena_configure_c(athena_css3_background_disabled_smoke)
    set_target_properties(athena_css3_background_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_background_disabled_smoke COMMAND athena_css3_background_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001238_css3_background/golden/background-v1.athb")
    add_executable(athena_css3_borders_smoke
        tests/cases/001239_css3_borders/css3_borders_smoke.c)
    target_link_libraries(athena_css3_borders_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_borders_smoke)
    set_target_properties(athena_css3_borders_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_borders_smoke COMMAND athena_css3_borders_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001239_css3_borders/golden/borders-v1.athb")
    add_executable(athena_css3_borders_disabled_smoke
        tests/cases/001239_css3_borders/css3_borders_disabled_smoke.c)
    target_link_libraries(athena_css3_borders_disabled_smoke PRIVATE
        athena_implementation_border3_disabled_cpp11)
    target_compile_definitions(athena_css3_borders_disabled_smoke PRIVATE ATHENA_BORDER3_ENABLED=0)
    athena_configure_c(athena_css3_borders_disabled_smoke)
    set_target_properties(athena_css3_borders_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_borders_disabled_smoke COMMAND athena_css3_borders_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001239_css3_borders/golden/borders-v1.athb")
    add_executable(athena_css3_borders_upstream_smoke
        tests/cases/001239_css3_borders/css3_borders_upstream_smoke.c)
    target_link_libraries(athena_css3_borders_upstream_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_borders_upstream_smoke)
    set_target_properties(athena_css3_borders_upstream_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_borders_upstream_shadow_smoke COMMAND athena_css3_borders_upstream_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001239_css3_borders/golden/upstream-shadow-v1.athb" shadow)
    add_test(NAME athena_css3_borders_upstream_clip_smoke COMMAND athena_css3_borders_upstream_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001239_css3_borders/golden/upstream-clip-v1.athb" clip)
    add_executable(athena_css3_visual_acceptance_smoke
        tests/cases/001240_css3_visual_acceptance/acceptance_smoke.c)
    target_link_libraries(athena_css3_visual_acceptance_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_visual_acceptance_smoke)
    set_target_properties(athena_css3_visual_acceptance_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_visual_acceptance_smoke COMMAND athena_css3_visual_acceptance_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001240_css3_visual_acceptance/golden/acceptance-v1.athb")
    add_executable(athena_css3_fonts_smoke
        tests/cases/001241_css3_fonts/css3_fonts_smoke.c)
    target_link_libraries(athena_css3_fonts_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_fonts_smoke)
    set_target_properties(athena_css3_fonts_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_fonts_smoke COMMAND athena_css3_fonts_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001241_css3_fonts/golden/fonts-v1.athb")
    add_executable(athena_css3_fonts_disabled_smoke
        tests/cases/001241_css3_fonts/css3_fonts_disabled_smoke.c)
    target_link_libraries(athena_css3_fonts_disabled_smoke PRIVATE
        athena_implementation_font3_disabled_cpp11)
    target_compile_definitions(athena_css3_fonts_disabled_smoke PRIVATE ATHENA_FONT3_ENABLED=0)
    athena_configure_c(athena_css3_fonts_disabled_smoke)
    set_target_properties(athena_css3_fonts_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_fonts_disabled_smoke COMMAND athena_css3_fonts_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001241_css3_fonts/golden/fonts-v1.athb")
    add_executable(athena_css3_fonts_upstream_smoke
        tests/cases/001241_css3_fonts/css3_fonts_upstream_smoke.c)
    target_link_libraries(athena_css3_fonts_upstream_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_fonts_upstream_smoke)
    set_target_properties(athena_css3_fonts_upstream_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_fonts_upstream_smoke COMMAND athena_css3_fonts_upstream_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001241_css3_fonts/golden/upstream-kerning-v1.athb")
    add_executable(athena_css3_text_smoke
        tests/cases/001242_css3_text/css3_text_smoke.c)
    target_link_libraries(athena_css3_text_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_text_smoke)
    set_target_properties(athena_css3_text_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_text_smoke COMMAND athena_css3_text_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001242_css3_text/golden/text-v1.athb")
    add_executable(athena_css3_text_disabled_smoke
        tests/cases/001242_css3_text/css3_text_disabled_smoke.c)
    target_link_libraries(athena_css3_text_disabled_smoke PRIVATE
        athena_implementation_text3_disabled_cpp11)
    target_compile_definitions(athena_css3_text_disabled_smoke PRIVATE ATHENA_TEXT3_ENABLED=0)
    athena_configure_c(athena_css3_text_disabled_smoke)
    set_target_properties(athena_css3_text_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_text_disabled_smoke COMMAND athena_css3_text_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001242_css3_text/golden/text-v1.athb")
    add_executable(athena_css3_text_upstream_smoke
        tests/cases/001242_css3_text/css3_text_upstream_smoke.c)
    target_link_libraries(athena_css3_text_upstream_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_text_upstream_smoke)
    set_target_properties(athena_css3_text_upstream_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_text_upstream_smoke COMMAND athena_css3_text_upstream_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001242_css3_text/golden/upstream-tab-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001242_css3_text/golden/upstream-nowrap-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001242_css3_text/golden/upstream-inline-v1.athb")
    add_executable(athena_css3_text_decor_smoke
        tests/cases/001243_css3_text_decor/css3_text_decor_smoke.c)
    target_link_libraries(athena_css3_text_decor_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_text_decor_smoke)
    set_target_properties(athena_css3_text_decor_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_text_decor_smoke COMMAND athena_css3_text_decor_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001243_css3_text_decor/golden/decor-v1.athb")
    add_executable(athena_css3_text_decor_disabled_smoke
        tests/cases/001243_css3_text_decor/css3_text_decor_disabled_smoke.c)
    target_link_libraries(athena_css3_text_decor_disabled_smoke PRIVATE
        athena_implementation_textdecor3_disabled_cpp11)
    target_compile_definitions(athena_css3_text_decor_disabled_smoke PRIVATE ATHENA_TEXT_DECOR3_ENABLED=0)
    athena_configure_c(athena_css3_text_decor_disabled_smoke)
    set_target_properties(athena_css3_text_decor_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_text_decor_disabled_smoke COMMAND athena_css3_text_decor_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001243_css3_text_decor/golden/decor-v1.athb")
    add_executable(athena_css3_text_decor_upstream_smoke
        tests/cases/001243_css3_text_decor/css3_text_decor_upstream_smoke.c)
    target_link_libraries(athena_css3_text_decor_upstream_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_text_decor_upstream_smoke)
    set_target_properties(athena_css3_text_decor_upstream_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_text_decor_upstream_smoke COMMAND athena_css3_text_decor_upstream_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001243_css3_text_decor/golden/upstream-color-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001243_css3_text_decor/golden/upstream-multiple-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001243_css3_text_decor/golden/upstream-emphasis-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001243_css3_text_decor/golden/upstream-shadow-v1.athb")
    add_executable(athena_css3_box_smoke
        tests/cases/001244_css3_box/css3_box_smoke.c)
    target_link_libraries(athena_css3_box_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_box_smoke)
    set_target_properties(athena_css3_box_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_box_smoke COMMAND athena_css3_box_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001244_css3_box/golden/box-v1.athb")
    add_executable(athena_css3_box_disabled_smoke
        tests/cases/001244_css3_box/css3_box_disabled_smoke.c)
    target_link_libraries(athena_css3_box_disabled_smoke PRIVATE
        athena_implementation_box3_disabled_cpp11)
    target_compile_definitions(athena_css3_box_disabled_smoke PRIVATE ATHENA_BOX3_ENABLED=0)
    athena_configure_c(athena_css3_box_disabled_smoke)
    set_target_properties(athena_css3_box_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_box_disabled_smoke COMMAND athena_css3_box_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001244_css3_box/golden/box-v1.athb")
    add_executable(athena_css3_box_upstream_smoke
        tests/cases/001244_css3_box/css3_box_upstream_smoke.c)
    target_link_libraries(athena_css3_box_upstream_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_box_upstream_smoke)
    set_target_properties(athena_css3_box_upstream_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_box_upstream_smoke COMMAND athena_css3_box_upstream_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001244_css3_box/golden/upstream-margin-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001244_css3_box/golden/upstream-padding-v1.athb")
    add_executable(athena_css3_sizing_smoke
        tests/cases/001245_css3_sizing/css3_sizing_smoke.c)
    target_link_libraries(athena_css3_sizing_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_sizing_smoke)
    set_target_properties(athena_css3_sizing_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_sizing_smoke COMMAND athena_css3_sizing_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001245_css3_sizing/golden/sizing-v1.athb")
    add_executable(athena_css3_sizing_disabled_smoke
        tests/cases/001245_css3_sizing/css3_sizing_disabled_smoke.c)
    target_link_libraries(athena_css3_sizing_disabled_smoke PRIVATE
        athena_implementation_sizing3_disabled_cpp11)
    target_compile_definitions(athena_css3_sizing_disabled_smoke PRIVATE ATHENA_SIZING3_ENABLED=0)
    athena_configure_c(athena_css3_sizing_disabled_smoke)
    set_target_properties(athena_css3_sizing_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_sizing_disabled_smoke COMMAND athena_css3_sizing_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001245_css3_sizing/golden/sizing-v1.athb")
    add_executable(athena_css3_sizing_upstream_smoke
        tests/cases/001245_css3_sizing/css3_sizing_upstream_smoke.c)
    target_link_libraries(athena_css3_sizing_upstream_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_sizing_upstream_smoke)
    set_target_properties(athena_css3_sizing_upstream_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_sizing_upstream_smoke COMMAND athena_css3_sizing_upstream_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001245_css3_sizing/golden/upstream-border-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001245_css3_sizing/golden/upstream-content-v1.athb")

    add_executable(athena_css3_display_smoke
        tests/cases/001246_css3_display/css3_display_smoke.c)
    target_link_libraries(athena_css3_display_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_display_smoke)
    set_target_properties(athena_css3_display_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_display_smoke COMMAND athena_css3_display_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001246_css3_display/golden/display-v1.athb")
    add_executable(athena_css3_display_disabled_smoke
        tests/cases/001246_css3_display/css3_display_disabled_smoke.c)
    target_link_libraries(athena_css3_display_disabled_smoke PRIVATE
        athena_implementation_display3_disabled_cpp11)
    target_compile_definitions(athena_css3_display_disabled_smoke PRIVATE ATHENA_DISPLAY3_ENABLED=0)
    athena_configure_c(athena_css3_display_disabled_smoke)
    set_target_properties(athena_css3_display_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_display_disabled_smoke COMMAND athena_css3_display_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001246_css3_display/golden/display-v1.athb")
    add_executable(athena_css3_display_upstream_smoke
        tests/cases/001246_css3_display/css3_display_upstream_smoke.c)
    target_link_libraries(athena_css3_display_upstream_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_display_upstream_smoke)
    set_target_properties(athena_css3_display_upstream_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_display_upstream_smoke COMMAND athena_css3_display_upstream_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001246_css3_display/golden/upstream-contents-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001246_css3_display/golden/upstream-contents-ref-v1.athb")

    add_executable(athena_css3_inline_smoke
        tests/cases/001247_css3_inline/css3_inline_smoke.c)
    target_link_libraries(athena_css3_inline_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_inline_smoke)
    set_target_properties(athena_css3_inline_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_inline_smoke COMMAND athena_css3_inline_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001247_css3_inline/golden/inline-v1.athb")
    add_executable(athena_css3_inline_disabled_smoke
        tests/cases/001247_css3_inline/css3_inline_disabled_smoke.c)
    target_link_libraries(athena_css3_inline_disabled_smoke PRIVATE
        athena_implementation_inline3_disabled_cpp11)
    target_compile_definitions(athena_css3_inline_disabled_smoke PRIVATE ATHENA_INLINE3_ENABLED=0)
    athena_configure_c(athena_css3_inline_disabled_smoke)
    set_target_properties(athena_css3_inline_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_inline_disabled_smoke COMMAND athena_css3_inline_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001247_css3_inline/golden/inline-v1.athb")

    add_executable(athena_css3_position_smoke
        tests/cases/001248_css3_position/css3_position_smoke.c)
    target_link_libraries(athena_css3_position_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_position_smoke)
    set_target_properties(athena_css3_position_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_position_smoke COMMAND athena_css3_position_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001248_css3_position/golden/position-v1.athb")
    add_executable(athena_css3_position_disabled_smoke
        tests/cases/001248_css3_position/css3_position_disabled_smoke.c)
    target_link_libraries(athena_css3_position_disabled_smoke PRIVATE
        athena_implementation_position3_disabled_cpp11)
    target_compile_definitions(athena_css3_position_disabled_smoke PRIVATE ATHENA_POSITION3_ENABLED=0)
    athena_configure_c(athena_css3_position_disabled_smoke)
    set_target_properties(athena_css3_position_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_position_disabled_smoke COMMAND athena_css3_position_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001248_css3_position/golden/position-v1.athb")
    add_executable(athena_css3_position_pixel_smoke
        tests/cases/001248_css3_position/css3_position_pixel_smoke.c)
    target_link_libraries(athena_css3_position_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_position_pixel_smoke)
    set_target_properties(athena_css3_position_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_position_pixel_smoke COMMAND athena_css3_position_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001248_css3_position/golden/pixel-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/position3-pixel.rgba")

    add_executable(athena_css3_position_upstream_smoke
        tests/cases/001248_css3_position/css3_position_upstream_smoke.c)
    target_link_libraries(athena_css3_position_upstream_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_position_upstream_smoke)
    set_target_properties(athena_css3_position_upstream_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_position_upstream_smoke COMMAND athena_css3_position_upstream_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001248_css3_position/golden/upstream-relative-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001248_css3_position/golden/upstream-relative-ref-v1.athb")

    add_executable(athena_css3_overflow_smoke
        tests/cases/001249_css3_overflow/css3_overflow_smoke.c)
    target_link_libraries(athena_css3_overflow_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_overflow_smoke)
    set_target_properties(athena_css3_overflow_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_overflow_smoke COMMAND athena_css3_overflow_smoke)
    add_executable(athena_css3_overflow_disabled_smoke
        tests/cases/001249_css3_overflow/css3_overflow_disabled_smoke.c)
    target_link_libraries(athena_css3_overflow_disabled_smoke PRIVATE
        athena_implementation_overflow3_disabled_cpp11)
    target_compile_definitions(athena_css3_overflow_disabled_smoke PRIVATE ATHENA_OVERFLOW3_ENABLED=0)
    athena_configure_c(athena_css3_overflow_disabled_smoke)
    set_target_properties(athena_css3_overflow_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_overflow_disabled_smoke COMMAND athena_css3_overflow_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001249_css3_overflow/golden/overflow-v1.athb")

    add_executable(athena_css3_overflow_package_smoke
        tests/cases/001249_css3_overflow/css3_overflow_package_smoke.c)
    target_link_libraries(athena_css3_overflow_package_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_overflow_package_smoke)
    set_target_properties(athena_css3_overflow_package_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_overflow_package_smoke COMMAND athena_css3_overflow_package_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001249_css3_overflow/golden/overflow-v1.athb")
    add_executable(athena_css3_overflow_pixel_smoke
        tests/cases/001249_css3_overflow/css3_overflow_pixel_smoke.c)
    target_link_libraries(athena_css3_overflow_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_overflow_pixel_smoke)
    set_target_properties(athena_css3_overflow_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_overflow_pixel_smoke COMMAND athena_css3_overflow_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001249_css3_overflow/golden/pixel-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/overflow3-pixel.rgba")

    add_executable(athena_css3_overflow_d3d11_smoke
        tests/cases/001249_css3_overflow/css3_overflow_d3d11_smoke.c)
    target_link_libraries(athena_css3_overflow_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_overflow_d3d11_smoke)
    set_target_properties(athena_css3_overflow_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_overflow_d3d11_smoke COMMAND athena_css3_overflow_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001249_css3_overflow/golden/d3d-v1.athb")

    add_executable(athena_css3_overflow_upstream_smoke
        tests/cases/001249_css3_overflow/css3_overflow_upstream_smoke.c)
    target_link_libraries(athena_css3_overflow_upstream_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_overflow_upstream_smoke)
    set_target_properties(athena_css3_overflow_upstream_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_overflow_upstream_smoke COMMAND athena_css3_overflow_upstream_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001249_css3_overflow/golden/upstream-clip-margin-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001249_css3_overflow/golden/upstream-clip-margin-ref-v1.athb")

    add_executable(athena_css3_fragmentation_smoke
        tests/cases/001250_css3_fragmentation/css3_fragmentation_smoke.c)
    target_link_libraries(athena_css3_fragmentation_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_fragmentation_smoke)
    set_target_properties(athena_css3_fragmentation_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_fragmentation_smoke COMMAND athena_css3_fragmentation_smoke)
    add_executable(athena_css3_fragmentation_disabled_smoke
        tests/cases/001250_css3_fragmentation/css3_fragmentation_disabled_smoke.c)
    target_link_libraries(athena_css3_fragmentation_disabled_smoke PRIVATE
        athena_implementation_fragmentation3_disabled_cpp11)
    target_compile_definitions(athena_css3_fragmentation_disabled_smoke PRIVATE
        ATHENA_FRAGMENTATION3_ENABLED=0)
    athena_configure_c(athena_css3_fragmentation_disabled_smoke)
    set_target_properties(athena_css3_fragmentation_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_fragmentation_disabled_smoke COMMAND athena_css3_fragmentation_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001250_css3_fragmentation/golden/fragmentation-v1.athb")

    add_executable(athena_css3_fragmentation_pixel_smoke
        tests/cases/001250_css3_fragmentation/css3_fragmentation_pixel_smoke.c)
    target_link_libraries(athena_css3_fragmentation_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_fragmentation_pixel_smoke)
    set_target_properties(athena_css3_fragmentation_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_fragmentation_pixel_smoke COMMAND athena_css3_fragmentation_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001250_css3_fragmentation/golden/pixel-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/fragmentation3-pixel.rgba")

    add_executable(athena_css3_fragmentation_package_smoke
        tests/cases/001250_css3_fragmentation/css3_fragmentation_package_smoke.c)
    target_link_libraries(athena_css3_fragmentation_package_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_fragmentation_package_smoke)
    set_target_properties(athena_css3_fragmentation_package_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_fragmentation_package_smoke COMMAND athena_css3_fragmentation_package_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001250_css3_fragmentation/golden/fragmentation-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001250_css3_fragmentation/golden/paged-v1.athb")

    add_executable(athena_css3_fragmentation_upstream_smoke
        tests/cases/001250_css3_fragmentation/css3_fragmentation_upstream_smoke.c)
    target_link_libraries(athena_css3_fragmentation_upstream_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_fragmentation_upstream_smoke)
    set_target_properties(athena_css3_fragmentation_upstream_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_fragmentation_upstream_smoke COMMAND athena_css3_fragmentation_upstream_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001250_css3_fragmentation/golden/upstream-inline-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001250_css3_fragmentation/golden/upstream-inline-ref-v1.athb")

    add_executable(athena_css3_fragmentation_d3d11_smoke
        tests/cases/001250_css3_fragmentation/css3_fragmentation_d3d11_smoke.c)
    target_link_libraries(athena_css3_fragmentation_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_fragmentation_d3d11_smoke)
    set_target_properties(athena_css3_fragmentation_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_fragmentation_d3d11_smoke COMMAND athena_css3_fragmentation_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001250_css3_fragmentation/golden/pixel-v1.athb")

    add_executable(athena_css3_lists_smoke
        tests/cases/001251_css3_lists/css3_lists_smoke.c)
    target_link_libraries(athena_css3_lists_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_lists_smoke)
    set_target_properties(athena_css3_lists_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_lists_smoke COMMAND athena_css3_lists_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001251_css3_lists/input/predefined-oracle.txt"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001251_css3_lists/golden/custom-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001251_css3_lists/golden/lists-v1.athb")
    add_executable(athena_css3_lists_pixel_smoke
        tests/cases/001251_css3_lists/css3_lists_pixel_smoke.c)
    target_link_libraries(athena_css3_lists_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_lists_pixel_smoke)
    set_target_properties(athena_css3_lists_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_lists_pixel_smoke COMMAND athena_css3_lists_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001251_css3_lists/golden/pixel-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-lists-pixel.rgba")
    add_executable(athena_css3_lists_d3d11_smoke
        tests/cases/001251_css3_lists/css3_lists_d3d11_smoke.c)
    target_link_libraries(athena_css3_lists_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_lists_d3d11_smoke)
    set_target_properties(athena_css3_lists_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_lists_d3d11_smoke COMMAND athena_css3_lists_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001251_css3_lists/golden/pixel-v1.athb")
    add_executable(athena_css3_lists_disabled_smoke
        tests/cases/001251_css3_lists/css3_lists_disabled_smoke.c)
    target_link_libraries(athena_css3_lists_disabled_smoke PRIVATE
        athena_implementation_lists3_disabled_cpp11)
    target_compile_definitions(athena_css3_lists_disabled_smoke PRIVATE ATHENA_LISTS3_ENABLED=0)
    athena_configure_c(athena_css3_lists_disabled_smoke)
    set_target_properties(athena_css3_lists_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_lists_disabled_smoke COMMAND athena_css3_lists_disabled_smoke)

    add_executable(athena_css3_content_smoke
        tests/cases/001252_css3_content/css3_content_smoke.c)
    target_link_libraries(athena_css3_content_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_content_smoke)
    set_target_properties(athena_css3_content_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_content_smoke COMMAND athena_css3_content_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001252_css3_content/golden/content-v1.athb")
    add_executable(athena_css3_content_disabled_smoke
        tests/cases/001252_css3_content/css3_content_disabled_smoke.c)
    target_link_libraries(athena_css3_content_disabled_smoke PRIVATE
        athena_implementation_content3_disabled_cpp11)
    target_compile_definitions(athena_css3_content_disabled_smoke PRIVATE ATHENA_CONTENT3_ENABLED=0)
    athena_configure_c(athena_css3_content_disabled_smoke)
    set_target_properties(athena_css3_content_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_content_disabled_smoke COMMAND athena_css3_content_disabled_smoke)
    add_executable(athena_css3_content_pixel_smoke
        tests/cases/001252_css3_content/css3_content_pixel_smoke.c)
    target_link_libraries(athena_css3_content_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_content_pixel_smoke)
    set_target_properties(athena_css3_content_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_content_pixel_smoke COMMAND athena_css3_content_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001252_css3_content/golden/content-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-content-pixel.rgba")
    add_executable(athena_css3_content_d3d11_smoke
        tests/cases/001252_css3_content/css3_content_d3d11_smoke.c)
    target_link_libraries(athena_css3_content_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_content_d3d11_smoke)
    set_target_properties(athena_css3_content_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_content_d3d11_smoke COMMAND athena_css3_content_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001252_css3_content/golden/content-v1.athb")

    add_executable(athena_css3_table_display_smoke
        tests/cases/001253_css3_table_display/css3_table_display_smoke.c)
    target_link_libraries(athena_css3_table_display_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_table_display_smoke)
    set_target_properties(athena_css3_table_display_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_table_display_smoke COMMAND athena_css3_table_display_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001253_css3_table_display/golden/shared-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001219_css2_tables/golden/tables-v1.athb")
    add_executable(athena_css3_table_display_pixel_smoke
        tests/cases/001253_css3_table_display/css3_table_display_pixel_smoke.c)
    target_link_libraries(athena_css3_table_display_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_table_display_pixel_smoke)
    set_target_properties(athena_css3_table_display_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_table_display_pixel_smoke COMMAND athena_css3_table_display_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001253_css3_table_display/golden/pixel-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-table-display-pixel.rgba")
    add_executable(athena_css3_table_display_d3d11_smoke
        tests/cases/001253_css3_table_display/css3_table_display_d3d11_smoke.c)
    target_link_libraries(athena_css3_table_display_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_table_display_d3d11_smoke)
    set_target_properties(athena_css3_table_display_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_table_display_d3d11_smoke COMMAND athena_css3_table_display_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001253_css3_table_display/golden/pixel-v1.athb")
    add_test(NAME athena_css3_table_display_disabled_display3 COMMAND athena_css3_display_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001253_css3_table_display/golden/shared-v1.athb")
    add_test(NAME athena_css3_table_display_disabled_table COMMAND athena_css2_tables_disabled_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001253_css3_table_display/golden/shared-v1.athb")

    add_executable(athena_css3_writing_smoke
        tests/cases/001254_css3_writing/css3_writing_smoke.c)
    target_link_libraries(athena_css3_writing_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_writing_smoke)
    set_target_properties(athena_css3_writing_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_writing_smoke COMMAND athena_css3_writing_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001254_css3_writing/golden/writing-v1.athb")
    add_executable(athena_css3_writing_disabled_smoke
        tests/cases/001254_css3_writing/css3_writing_disabled_smoke.c)
    target_link_libraries(athena_css3_writing_disabled_smoke PRIVATE
        athena_implementation_writing3_disabled_cpp11)
    target_compile_definitions(athena_css3_writing_disabled_smoke PRIVATE ATHENA_WRITING3_ENABLED=0)
    athena_configure_c(athena_css3_writing_disabled_smoke)
    set_target_properties(athena_css3_writing_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_writing_disabled_smoke COMMAND athena_css3_writing_disabled_smoke)
    add_executable(athena_css3_writing_pixel_smoke
        tests/cases/001254_css3_writing/css3_writing_pixel_smoke.c)
    target_link_libraries(athena_css3_writing_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_writing_pixel_smoke)
    set_target_properties(athena_css3_writing_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_writing_pixel_smoke COMMAND athena_css3_writing_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001254_css3_writing/golden/writing-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-writing-pixel.rgba")
    add_executable(athena_css3_writing_d3d11_smoke
        tests/cases/001254_css3_writing/css3_writing_d3d11_smoke.c)
    target_link_libraries(athena_css3_writing_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_writing_d3d11_smoke)
    set_target_properties(athena_css3_writing_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_writing_d3d11_smoke COMMAND athena_css3_writing_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001254_css3_writing/golden/writing-v1.athb")

    add_executable(athena_css3_ruby_smoke
        tests/cases/001255_css3_ruby/css3_ruby_smoke.c)
    target_link_libraries(athena_css3_ruby_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_ruby_smoke)
    set_target_properties(athena_css3_ruby_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_ruby_smoke COMMAND athena_css3_ruby_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001255_css3_ruby/golden/ruby-v1.athb")
    add_executable(athena_css3_ruby_disabled_smoke
        tests/cases/001255_css3_ruby/css3_ruby_disabled_smoke.c)
    target_link_libraries(athena_css3_ruby_disabled_smoke PRIVATE
        athena_implementation_ruby1_disabled_cpp11)
    target_compile_definitions(athena_css3_ruby_disabled_smoke PRIVATE ATHENA_RUBY1_ENABLED=0)
    athena_configure_c(athena_css3_ruby_disabled_smoke)
    set_target_properties(athena_css3_ruby_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_ruby_disabled_smoke COMMAND athena_css3_ruby_disabled_smoke)
    add_executable(athena_css3_ruby_pixel_smoke
        tests/cases/001255_css3_ruby/css3_ruby_pixel_smoke.c)
    target_link_libraries(athena_css3_ruby_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_ruby_pixel_smoke)
    set_target_properties(athena_css3_ruby_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_ruby_pixel_smoke COMMAND athena_css3_ruby_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001255_css3_ruby/golden/pixel-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-ruby-pixel.rgba")
    add_executable(athena_css3_ruby_d3d11_smoke
        tests/cases/001255_css3_ruby/css3_ruby_d3d11_smoke.c)
    target_link_libraries(athena_css3_ruby_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_ruby_d3d11_smoke)
    set_target_properties(athena_css3_ruby_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_ruby_d3d11_smoke COMMAND athena_css3_ruby_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001255_css3_ruby/golden/pixel-v1.athb")

    add_executable(athena_css3_logical_smoke
        tests/cases/001261_css3_logical_size/css3_logical_smoke.c)
    target_link_libraries(athena_css3_logical_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_logical_smoke)
    set_target_properties(athena_css3_logical_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_smoke COMMAND athena_css3_logical_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001261_css3_logical_size/golden/logical-v1.athb")
    add_executable(athena_css3_logical_disabled_smoke
        tests/cases/001261_css3_logical_size/css3_logical_disabled_smoke.c)
    target_link_libraries(athena_css3_logical_disabled_smoke PRIVATE
        athena_implementation_logical1_disabled_cpp11)
    target_compile_definitions(athena_css3_logical_disabled_smoke PRIVATE ATHENA_LOGICAL1_ENABLED=0)
    athena_configure_c(athena_css3_logical_disabled_smoke)
    set_target_properties(athena_css3_logical_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_disabled_smoke COMMAND athena_css3_logical_disabled_smoke)
    add_executable(athena_css3_logical_pixel_smoke
        tests/cases/001261_css3_logical_size/css3_logical_pixel_smoke.c)
    target_link_libraries(athena_css3_logical_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_logical_pixel_smoke)
    set_target_properties(athena_css3_logical_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_pixel_smoke COMMAND athena_css3_logical_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001261_css3_logical_size/golden/logical-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-logical-pixel.rgba")
    add_executable(athena_css3_logical_d3d11_smoke
        tests/cases/001261_css3_logical_size/css3_logical_d3d11_smoke.c)
    target_link_libraries(athena_css3_logical_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_logical_d3d11_smoke)
    set_target_properties(athena_css3_logical_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_d3d11_smoke COMMAND athena_css3_logical_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001261_css3_logical_size/golden/logical-v1.athb")

    add_executable(athena_css3_logical_edges_smoke
        tests/cases/001262_css3_logical_edges/css3_logical_edges_smoke.c)
    target_link_libraries(athena_css3_logical_edges_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_logical_edges_smoke)
    set_target_properties(athena_css3_logical_edges_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_edges_smoke COMMAND athena_css3_logical_edges_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001262_css3_logical_edges/golden/edges-v1.athb")
    add_executable(athena_css3_logical_edges_disabled_smoke
        tests/cases/001262_css3_logical_edges/css3_logical_edges_disabled_smoke.c)
    target_link_libraries(athena_css3_logical_edges_disabled_smoke PRIVATE
        athena_implementation_logical1_disabled_cpp11)
    target_compile_definitions(athena_css3_logical_edges_disabled_smoke PRIVATE ATHENA_LOGICAL1_ENABLED=0)
    athena_configure_c(athena_css3_logical_edges_disabled_smoke)
    set_target_properties(athena_css3_logical_edges_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_edges_disabled_smoke COMMAND athena_css3_logical_edges_disabled_smoke)
    add_executable(athena_css3_logical_edges_pixel_smoke
        tests/cases/001262_css3_logical_edges/css3_logical_edges_pixel_smoke.c)
    target_link_libraries(athena_css3_logical_edges_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_logical_edges_pixel_smoke)
    set_target_properties(athena_css3_logical_edges_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_edges_pixel_smoke COMMAND athena_css3_logical_edges_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001262_css3_logical_edges/golden/pixel-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-logical-edges-pixel.rgba")
    add_executable(athena_css3_logical_edges_d3d11_smoke
        tests/cases/001262_css3_logical_edges/css3_logical_edges_d3d11_smoke.c)
    target_link_libraries(athena_css3_logical_edges_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_logical_edges_d3d11_smoke)
    set_target_properties(athena_css3_logical_edges_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_edges_d3d11_smoke COMMAND athena_css3_logical_edges_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001262_css3_logical_edges/golden/pixel-v1.athb")

    add_executable(athena_css3_logical_borders_smoke
        tests/cases/001263_css3_logical_borders/css3_logical_borders_smoke.c)
    target_link_libraries(athena_css3_logical_borders_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_logical_borders_smoke)
    set_target_properties(athena_css3_logical_borders_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_borders_smoke COMMAND athena_css3_logical_borders_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001263_css3_logical_borders/golden/borders-v1.athb")
    add_executable(athena_css3_logical_borders_disabled_smoke
        tests/cases/001263_css3_logical_borders/css3_logical_borders_disabled_smoke.c)
    target_link_libraries(athena_css3_logical_borders_disabled_smoke PRIVATE
        athena_implementation_logical1_disabled_cpp11)
    target_compile_definitions(athena_css3_logical_borders_disabled_smoke PRIVATE ATHENA_LOGICAL1_ENABLED=0)
    athena_configure_c(athena_css3_logical_borders_disabled_smoke)
    set_target_properties(athena_css3_logical_borders_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_borders_disabled_smoke COMMAND athena_css3_logical_borders_disabled_smoke)
    add_executable(athena_css3_logical_borders_pixel_smoke
        tests/cases/001263_css3_logical_borders/css3_logical_borders_pixel_smoke.c)
    target_link_libraries(athena_css3_logical_borders_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_logical_borders_pixel_smoke)
    set_target_properties(athena_css3_logical_borders_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_borders_pixel_smoke COMMAND athena_css3_logical_borders_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001263_css3_logical_borders/golden/pixel-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-logical-borders-pixel.rgba")
    add_executable(athena_css3_logical_borders_d3d11_smoke
        tests/cases/001263_css3_logical_borders/css3_logical_borders_d3d11_smoke.c)
    target_link_libraries(athena_css3_logical_borders_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_logical_borders_d3d11_smoke)
    set_target_properties(athena_css3_logical_borders_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_borders_d3d11_smoke COMMAND athena_css3_logical_borders_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001263_css3_logical_borders/golden/pixel-v1.athb")

    add_executable(athena_css3_logical_radius_smoke
        tests/cases/001264_css3_logical_radius/css3_logical_radius_smoke.c)
    target_link_libraries(athena_css3_logical_radius_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_logical_radius_smoke)
    set_target_properties(athena_css3_logical_radius_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_radius_smoke COMMAND athena_css3_logical_radius_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001264_css3_logical_radius/golden/radius-v1.athb")
    add_executable(athena_css3_logical_radius_disabled_smoke
        tests/cases/001264_css3_logical_radius/css3_logical_radius_disabled_smoke.c)
    target_link_libraries(athena_css3_logical_radius_disabled_smoke PRIVATE
        athena_implementation_logical1_disabled_cpp11)
    target_compile_definitions(athena_css3_logical_radius_disabled_smoke PRIVATE ATHENA_LOGICAL1_ENABLED=0)
    athena_configure_c(athena_css3_logical_radius_disabled_smoke)
    set_target_properties(athena_css3_logical_radius_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_radius_disabled_smoke COMMAND athena_css3_logical_radius_disabled_smoke)
    add_executable(athena_css3_logical_radius_pixel_smoke
        tests/cases/001264_css3_logical_radius/css3_logical_radius_pixel_smoke.c)
    target_link_libraries(athena_css3_logical_radius_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_logical_radius_pixel_smoke)
    set_target_properties(athena_css3_logical_radius_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_radius_pixel_smoke COMMAND athena_css3_logical_radius_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001264_css3_logical_radius/golden/pixel-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-logical-radius-pixel.rgba")
    add_executable(athena_css3_logical_radius_d3d11_smoke
        tests/cases/001264_css3_logical_radius/css3_logical_radius_d3d11_smoke.c)
    target_link_libraries(athena_css3_logical_radius_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_logical_radius_d3d11_smoke)
    set_target_properties(athena_css3_logical_radius_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_radius_d3d11_smoke COMMAND athena_css3_logical_radius_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001264_css3_logical_radius/golden/pixel-v1.athb")

    add_executable(athena_css3_logical_keywords_smoke
        tests/cases/001265_css3_logical_keywords/css3_logical_keywords_smoke.c)
    target_link_libraries(athena_css3_logical_keywords_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_logical_keywords_smoke)
    set_target_properties(athena_css3_logical_keywords_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_keywords_smoke COMMAND athena_css3_logical_keywords_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001265_css3_logical_keywords/golden/keywords-v1.athb")
    add_executable(athena_css3_logical_keywords_disabled_smoke
        tests/cases/001265_css3_logical_keywords/css3_logical_keywords_disabled_smoke.c)
    target_link_libraries(athena_css3_logical_keywords_disabled_smoke PRIVATE
        athena_implementation_logical1_disabled_cpp11)
    target_compile_definitions(athena_css3_logical_keywords_disabled_smoke PRIVATE ATHENA_LOGICAL1_ENABLED=0)
    athena_configure_c(athena_css3_logical_keywords_disabled_smoke)
    set_target_properties(athena_css3_logical_keywords_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_keywords_disabled_smoke COMMAND athena_css3_logical_keywords_disabled_smoke)
    add_executable(athena_css3_logical_keywords_pixel_smoke
        tests/cases/001265_css3_logical_keywords/css3_logical_keywords_pixel_smoke.c)
    target_link_libraries(athena_css3_logical_keywords_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_logical_keywords_pixel_smoke)
    set_target_properties(athena_css3_logical_keywords_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_keywords_pixel_smoke COMMAND athena_css3_logical_keywords_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001265_css3_logical_keywords/golden/pixel-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-logical-keywords-pixel.rgba")
    add_executable(athena_css3_logical_keywords_d3d11_smoke
        tests/cases/001265_css3_logical_keywords/css3_logical_keywords_d3d11_smoke.c)
    target_link_libraries(athena_css3_logical_keywords_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_logical_keywords_d3d11_smoke)
    set_target_properties(athena_css3_logical_keywords_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_logical_keywords_d3d11_smoke COMMAND athena_css3_logical_keywords_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001265_css3_logical_keywords/golden/pixel-v1.athb")

    add_executable(athena_css3_flexbox_smoke
        tests/cases/001266_css3_flexbox/css3_flexbox_smoke.c)
    target_link_libraries(athena_css3_flexbox_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flexbox_smoke)
    set_target_properties(athena_css3_flexbox_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flexbox_smoke COMMAND athena_css3_flexbox_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001266_css3_flexbox/golden/core-v1.athb")
    add_executable(athena_css3_flexbox_disabled_smoke
        tests/cases/001266_css3_flexbox/css3_flexbox_disabled_smoke.c)
    target_link_libraries(athena_css3_flexbox_disabled_smoke PRIVATE
        athena_implementation_flexbox1_disabled_cpp11)
    target_compile_definitions(athena_css3_flexbox_disabled_smoke PRIVATE ATHENA_FLEXBOX1_ENABLED=0)
    athena_configure_c(athena_css3_flexbox_disabled_smoke)
    set_target_properties(athena_css3_flexbox_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flexbox_disabled_smoke COMMAND athena_css3_flexbox_disabled_smoke)
    add_executable(athena_css3_flexbox_pixel_smoke
        tests/cases/001266_css3_flexbox/css3_flexbox_pixel_smoke.c)
    target_link_libraries(athena_css3_flexbox_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flexbox_pixel_smoke)
    set_target_properties(athena_css3_flexbox_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flexbox_pixel_smoke COMMAND athena_css3_flexbox_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001266_css3_flexbox/golden/pixel-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flexbox-pixel.rgba")
    add_executable(athena_css3_flexbox_d3d11_smoke
        tests/cases/001266_css3_flexbox/css3_flexbox_d3d11_smoke.c)
    target_link_libraries(athena_css3_flexbox_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flexbox_d3d11_smoke)
    set_target_properties(athena_css3_flexbox_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flexbox_d3d11_smoke COMMAND athena_css3_flexbox_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001266_css3_flexbox/golden/pixel-v1.athb")

    add_executable(athena_css3_flex_items_smoke
        tests/cases/001267_css3_flex_items/css3_flex_items_smoke.c)
    target_link_libraries(athena_css3_flex_items_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_items_smoke)
    set_target_properties(athena_css3_flex_items_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_items_smoke COMMAND athena_css3_flex_items_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001267_css3_flex_items/golden/core-v1.athb")
    add_executable(athena_css3_flex_items_disabled_smoke
        tests/cases/001267_css3_flex_items/css3_flex_items_disabled_smoke.c)
    target_link_libraries(athena_css3_flex_items_disabled_smoke PRIVATE
        athena_implementation_flexbox1_disabled_cpp11)
    target_compile_definitions(athena_css3_flex_items_disabled_smoke PRIVATE ATHENA_FLEXBOX1_ENABLED=0)
    athena_configure_c(athena_css3_flex_items_disabled_smoke)
    set_target_properties(athena_css3_flex_items_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_items_disabled_smoke COMMAND athena_css3_flex_items_disabled_smoke)
    add_executable(athena_css3_flex_items_pixel_smoke
        tests/cases/001267_css3_flex_items/css3_flex_items_pixel_smoke.c)
    target_link_libraries(athena_css3_flex_items_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_items_pixel_smoke)
    set_target_properties(athena_css3_flex_items_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_items_pixel_smoke COMMAND athena_css3_flex_items_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001267_css3_flex_items/golden/pixel-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-items-pixel.rgba")
    add_executable(athena_css3_flex_items_d3d11_smoke
        tests/cases/001267_css3_flex_items/css3_flex_items_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_items_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_items_d3d11_smoke)
    set_target_properties(athena_css3_flex_items_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_items_d3d11_smoke COMMAND athena_css3_flex_items_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001267_css3_flex_items/golden/pixel-v1.athb")

    add_executable(athena_css3_flex_intrinsic_smoke
        tests/cases/001268_css3_flex_intrinsic/css3_flex_intrinsic_smoke.c)
    target_link_libraries(athena_css3_flex_intrinsic_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_intrinsic_smoke)
    set_target_properties(athena_css3_flex_intrinsic_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_intrinsic_smoke COMMAND athena_css3_flex_intrinsic_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001268_css3_flex_intrinsic/golden/intrinsic-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-intrinsic-pixel.rgba")
    add_executable(athena_css3_flex_intrinsic_d3d11_smoke
        tests/cases/001268_css3_flex_intrinsic/css3_flex_intrinsic_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_intrinsic_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_intrinsic_d3d11_smoke)
    set_target_properties(athena_css3_flex_intrinsic_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_intrinsic_d3d11_smoke COMMAND athena_css3_flex_intrinsic_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001268_css3_flex_intrinsic/golden/intrinsic-v1.athb")

    add_executable(athena_css3_flex_writing_smoke
        tests/cases/001269_css3_flex_writing/css3_flex_writing_smoke.c)
    target_link_libraries(athena_css3_flex_writing_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_writing_smoke)
    set_target_properties(athena_css3_flex_writing_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_writing_smoke COMMAND athena_css3_flex_writing_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001269_css3_flex_writing/golden/writing-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-writing-pixel.rgba")
    add_executable(athena_css3_flex_writing_d3d11_smoke
        tests/cases/001269_css3_flex_writing/css3_flex_writing_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_writing_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_writing_d3d11_smoke)
    set_target_properties(athena_css3_flex_writing_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_writing_d3d11_smoke COMMAND athena_css3_flex_writing_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001269_css3_flex_writing/golden/writing-v1.athb")

    add_executable(athena_css3_flex_min_size_smoke
        tests/cases/001270_css3_flex_min_size/css3_flex_min_size_smoke.c)
    target_link_libraries(athena_css3_flex_min_size_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_min_size_smoke)
    set_target_properties(athena_css3_flex_min_size_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_min_size_smoke COMMAND athena_css3_flex_min_size_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001270_css3_flex_min_size/golden/min-size-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-min-size-pixel.rgba")
    add_executable(athena_css3_flex_min_size_d3d11_smoke
        tests/cases/001270_css3_flex_min_size/css3_flex_min_size_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_min_size_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_min_size_d3d11_smoke)
    set_target_properties(athena_css3_flex_min_size_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_min_size_d3d11_smoke COMMAND athena_css3_flex_min_size_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001270_css3_flex_min_size/golden/min-size-v1.athb")

    add_executable(athena_css3_flex_margins_smoke
        tests/cases/001271_css3_flex_margins/css3_flex_margins_smoke.c)
    target_link_libraries(athena_css3_flex_margins_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_margins_smoke)
    set_target_properties(athena_css3_flex_margins_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_margins_smoke COMMAND athena_css3_flex_margins_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001271_css3_flex_margins/golden/margins-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-margins-pixel.rgba")
    add_executable(athena_css3_flex_margins_d3d11_smoke
        tests/cases/001271_css3_flex_margins/css3_flex_margins_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_margins_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_margins_d3d11_smoke)
    set_target_properties(athena_css3_flex_margins_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_margins_d3d11_smoke COMMAND athena_css3_flex_margins_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001271_css3_flex_margins/golden/margins-v1.athb")

    add_executable(athena_css3_flex_vertical_margins_smoke
        tests/cases/001272_css3_flex_vertical_margins/css3_flex_vertical_margins_smoke.c)
    target_link_libraries(athena_css3_flex_vertical_margins_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_vertical_margins_smoke)
    set_target_properties(athena_css3_flex_vertical_margins_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_vertical_margins_smoke COMMAND athena_css3_flex_vertical_margins_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001272_css3_flex_vertical_margins/golden/vertical-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-vertical-margins-pixel.rgba")
    add_executable(athena_css3_flex_vertical_margins_d3d11_smoke
        tests/cases/001272_css3_flex_vertical_margins/css3_flex_vertical_margins_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_vertical_margins_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_vertical_margins_d3d11_smoke)
    set_target_properties(athena_css3_flex_vertical_margins_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_vertical_margins_d3d11_smoke COMMAND athena_css3_flex_vertical_margins_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001272_css3_flex_vertical_margins/golden/vertical-v1.athb")

    add_executable(athena_css3_flex_anonymous_smoke
        tests/cases/001273_css3_flex_anonymous/css3_flex_anonymous_smoke.c)
    target_link_libraries(athena_css3_flex_anonymous_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_anonymous_smoke)
    set_target_properties(athena_css3_flex_anonymous_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_anonymous_smoke COMMAND athena_css3_flex_anonymous_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001273_css3_flex_anonymous/golden/anonymous-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-anonymous-pixel.rgba")
    add_executable(athena_css3_flex_anonymous_d3d11_smoke
        tests/cases/001273_css3_flex_anonymous/css3_flex_anonymous_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_anonymous_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_anonymous_d3d11_smoke)
    set_target_properties(athena_css3_flex_anonymous_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_anonymous_d3d11_smoke COMMAND athena_css3_flex_anonymous_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001273_css3_flex_anonymous/golden/anonymous-v1.athb")

    add_executable(athena_css3_flex_baselines_smoke
        tests/cases/001274_css3_flex_baselines/css3_flex_baselines_smoke.c)
    target_link_libraries(athena_css3_flex_baselines_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_baselines_smoke)
    set_target_properties(athena_css3_flex_baselines_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_baselines_smoke COMMAND athena_css3_flex_baselines_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001274_css3_flex_baselines/golden/baselines-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-baselines-pixel.rgba")
    add_executable(athena_css3_flex_baselines_d3d11_smoke
        tests/cases/001274_css3_flex_baselines/css3_flex_baselines_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_baselines_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_baselines_d3d11_smoke)
    set_target_properties(athena_css3_flex_baselines_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_baselines_d3d11_smoke COMMAND athena_css3_flex_baselines_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001274_css3_flex_baselines/golden/baselines-v1.athb")

    add_executable(athena_css3_flex_static_position_smoke
        tests/cases/001275_css3_flex_static_position/css3_flex_static_position_smoke.c)
    target_link_libraries(athena_css3_flex_static_position_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_static_position_smoke)
    set_target_properties(athena_css3_flex_static_position_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_static_position_smoke COMMAND athena_css3_flex_static_position_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001275_css3_flex_static_position/golden/static-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-static-position-pixel.rgba")
    add_executable(athena_css3_flex_static_position_d3d11_smoke
        tests/cases/001275_css3_flex_static_position/css3_flex_static_position_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_static_position_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_static_position_d3d11_smoke)
    set_target_properties(athena_css3_flex_static_position_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_static_position_d3d11_smoke COMMAND athena_css3_flex_static_position_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001275_css3_flex_static_position/golden/static-v1.athb")

    add_executable(athena_css3_flex_scroll_smoke
        tests/cases/001276_css3_flex_scroll_min/css3_flex_scroll_smoke.c)
    target_link_libraries(athena_css3_flex_scroll_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_scroll_smoke)
    set_target_properties(athena_css3_flex_scroll_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_scroll_smoke COMMAND athena_css3_flex_scroll_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001276_css3_flex_scroll_min/golden/scroll-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-scroll-pixel.rgba")
    add_executable(athena_css3_flex_scroll_d3d11_smoke
        tests/cases/001276_css3_flex_scroll_min/css3_flex_scroll_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_scroll_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_scroll_d3d11_smoke)
    set_target_properties(athena_css3_flex_scroll_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_scroll_d3d11_smoke COMMAND athena_css3_flex_scroll_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001276_css3_flex_scroll_min/golden/scroll-v1.athb")

    add_executable(athena_css3_flex_content_basis_smoke
        tests/cases/001277_css3_flex_content_basis/css3_flex_content_basis_smoke.c)
    target_link_libraries(athena_css3_flex_content_basis_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_content_basis_smoke)
    set_target_properties(athena_css3_flex_content_basis_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_content_basis_smoke COMMAND athena_css3_flex_content_basis_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001277_css3_flex_content_basis/golden/content-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-content-basis-pixel.rgba")
    add_executable(athena_css3_flex_content_basis_d3d11_smoke
        tests/cases/001277_css3_flex_content_basis/css3_flex_content_basis_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_content_basis_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_content_basis_d3d11_smoke)
    set_target_properties(athena_css3_flex_content_basis_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_content_basis_d3d11_smoke COMMAND athena_css3_flex_content_basis_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001277_css3_flex_content_basis/golden/content-v1.athb")

    add_executable(athena_css3_flex_column_content_smoke
        tests/cases/001278_css3_flex_column_content/css3_flex_column_content_smoke.c)
    target_link_libraries(athena_css3_flex_column_content_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_column_content_smoke)
    set_target_properties(athena_css3_flex_column_content_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_column_content_smoke COMMAND athena_css3_flex_column_content_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001278_css3_flex_column_content/golden/column-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-column-content-pixel.rgba")
    add_executable(athena_css3_flex_column_content_d3d11_smoke
        tests/cases/001278_css3_flex_column_content/css3_flex_column_content_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_column_content_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_column_content_d3d11_smoke)
    set_target_properties(athena_css3_flex_column_content_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_column_content_d3d11_smoke COMMAND athena_css3_flex_column_content_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001278_css3_flex_column_content/golden/column-v1.athb")

    add_executable(athena_css3_flex_nested_content_smoke
        tests/cases/001279_css3_flex_nested_content/css3_flex_nested_content_smoke.c)
    target_link_libraries(athena_css3_flex_nested_content_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_nested_content_smoke)
    set_target_properties(athena_css3_flex_nested_content_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_nested_content_smoke COMMAND athena_css3_flex_nested_content_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001279_css3_flex_nested_content/golden/nested-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-nested-content-pixel.rgba")
    add_executable(athena_css3_flex_nested_content_d3d11_smoke
        tests/cases/001279_css3_flex_nested_content/css3_flex_nested_content_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_nested_content_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_nested_content_d3d11_smoke)
    set_target_properties(athena_css3_flex_nested_content_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_nested_content_d3d11_smoke COMMAND athena_css3_flex_nested_content_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001279_css3_flex_nested_content/golden/nested-v1.athb")

    add_executable(athena_css3_flex_inline_sequence_smoke
        tests/cases/001280_css3_flex_inline_sequence/css3_flex_inline_sequence_smoke.c)
    target_link_libraries(athena_css3_flex_inline_sequence_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_inline_sequence_smoke)
    set_target_properties(athena_css3_flex_inline_sequence_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_inline_sequence_smoke COMMAND athena_css3_flex_inline_sequence_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001280_css3_flex_inline_sequence/golden/inline-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-inline-sequence-pixel.rgba")
    add_executable(athena_css3_flex_inline_sequence_d3d11_smoke
        tests/cases/001280_css3_flex_inline_sequence/css3_flex_inline_sequence_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_inline_sequence_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_inline_sequence_d3d11_smoke)
    set_target_properties(athena_css3_flex_inline_sequence_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_inline_sequence_d3d11_smoke COMMAND athena_css3_flex_inline_sequence_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001280_css3_flex_inline_sequence/golden/inline-v1.athb")

    add_executable(athena_css3_flex_vertical_intrinsic_smoke
        tests/cases/001281_css3_flex_vertical_intrinsic/css3_flex_vertical_intrinsic_smoke.c)
    target_link_libraries(athena_css3_flex_vertical_intrinsic_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_vertical_intrinsic_smoke)
    set_target_properties(athena_css3_flex_vertical_intrinsic_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_vertical_intrinsic_smoke COMMAND athena_css3_flex_vertical_intrinsic_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001281_css3_flex_vertical_intrinsic/golden/vertical-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-vertical-intrinsic-pixel.rgba")
    add_executable(athena_css3_flex_vertical_intrinsic_d3d11_smoke
        tests/cases/001281_css3_flex_vertical_intrinsic/css3_flex_vertical_intrinsic_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_vertical_intrinsic_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_vertical_intrinsic_d3d11_smoke)
    set_target_properties(athena_css3_flex_vertical_intrinsic_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_vertical_intrinsic_d3d11_smoke COMMAND athena_css3_flex_vertical_intrinsic_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001281_css3_flex_vertical_intrinsic/golden/vertical-v1.athb")

    add_executable(athena_css3_flex_vertical_static_smoke
        tests/cases/001282_css3_flex_vertical_static/css3_flex_vertical_static_smoke.c)
    target_link_libraries(athena_css3_flex_vertical_static_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_vertical_static_smoke)
    set_target_properties(athena_css3_flex_vertical_static_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_vertical_static_smoke COMMAND athena_css3_flex_vertical_static_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001282_css3_flex_vertical_static/golden/static-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-vertical-static-pixel.rgba")
    add_executable(athena_css3_flex_vertical_static_d3d11_smoke
        tests/cases/001282_css3_flex_vertical_static/css3_flex_vertical_static_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_vertical_static_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_vertical_static_d3d11_smoke)
    set_target_properties(athena_css3_flex_vertical_static_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_vertical_static_d3d11_smoke COMMAND athena_css3_flex_vertical_static_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001282_css3_flex_vertical_static/golden/static-v1.athb")

    add_executable(athena_css3_flex_deep_inline_smoke
        tests/cases/001283_css3_flex_deep_inline/css3_flex_deep_inline_smoke.c)
    target_link_libraries(athena_css3_flex_deep_inline_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_deep_inline_smoke)
    set_target_properties(athena_css3_flex_deep_inline_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_deep_inline_smoke COMMAND athena_css3_flex_deep_inline_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001283_css3_flex_deep_inline/golden/deep-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-flex-deep-inline-pixel.rgba")
    add_executable(athena_css3_flex_deep_inline_d3d11_smoke
        tests/cases/001283_css3_flex_deep_inline/css3_flex_deep_inline_d3d11_smoke.c)
    target_link_libraries(athena_css3_flex_deep_inline_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_flex_deep_inline_d3d11_smoke)
    set_target_properties(athena_css3_flex_deep_inline_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_flex_deep_inline_d3d11_smoke COMMAND athena_css3_flex_deep_inline_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001283_css3_flex_deep_inline/golden/deep-v1.athb")

    add_executable(athena_css3_grid_explicit_smoke
        tests/cases/001284_css3_grid_explicit/css3_grid_explicit_smoke.c)
    target_link_libraries(athena_css3_grid_explicit_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_explicit_smoke)
    set_target_properties(athena_css3_grid_explicit_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_explicit_smoke COMMAND athena_css3_grid_explicit_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001284_css3_grid_explicit/golden/explicit-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-grid-explicit-pixel.rgba")
    add_executable(athena_css3_grid_disabled_smoke
        tests/cases/001284_css3_grid_explicit/css3_grid_disabled_smoke.c)
    target_link_libraries(athena_css3_grid_disabled_smoke PRIVATE athena_implementation_grid_disabled_cpp11)
    target_compile_definitions(athena_css3_grid_disabled_smoke PRIVATE ATHENA_GRID1_ENABLED=0)
    athena_configure_c(athena_css3_grid_disabled_smoke)
    set_target_properties(athena_css3_grid_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_disabled_smoke COMMAND athena_css3_grid_disabled_smoke)
    add_executable(athena_css3_grid_explicit_d3d11_smoke
        tests/cases/001284_css3_grid_explicit/css3_grid_explicit_d3d11_smoke.c)
    target_link_libraries(athena_css3_grid_explicit_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_explicit_d3d11_smoke)
    set_target_properties(athena_css3_grid_explicit_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_explicit_d3d11_smoke COMMAND athena_css3_grid_explicit_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001284_css3_grid_explicit/golden/explicit-v1.athb")

    add_executable(athena_css3_grid_spanning_smoke
        tests/cases/001285_css3_grid_spanning/css3_grid_spanning_smoke.c)
    target_link_libraries(athena_css3_grid_spanning_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_spanning_smoke)
    set_target_properties(athena_css3_grid_spanning_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_spanning_smoke COMMAND athena_css3_grid_spanning_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001285_css3_grid_spanning/golden/spanning-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-grid-spanning-pixel.rgba")
    add_executable(athena_css3_grid_spanning_d3d11_smoke
        tests/cases/001285_css3_grid_spanning/css3_grid_spanning_d3d11_smoke.c)
    target_link_libraries(athena_css3_grid_spanning_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_spanning_d3d11_smoke)
    set_target_properties(athena_css3_grid_spanning_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_spanning_d3d11_smoke COMMAND athena_css3_grid_spanning_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001285_css3_grid_spanning/golden/spanning-v1.athb")

    add_executable(athena_css3_grid_named_smoke
        tests/cases/001286_css3_grid_named/css3_grid_named_smoke.c)
    target_link_libraries(athena_css3_grid_named_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_named_smoke)
    set_target_properties(athena_css3_grid_named_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_named_smoke COMMAND athena_css3_grid_named_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001286_css3_grid_named/golden/named-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-grid-named-pixel.rgba")
    add_executable(athena_css3_grid_named_d3d11_smoke
        tests/cases/001286_css3_grid_named/css3_grid_named_d3d11_smoke.c)
    target_link_libraries(athena_css3_grid_named_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_named_d3d11_smoke)
    set_target_properties(athena_css3_grid_named_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_named_d3d11_smoke COMMAND athena_css3_grid_named_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001286_css3_grid_named/golden/named-v1.athb")

    add_executable(athena_css3_grid_implicit_smoke
        tests/cases/001287_css3_grid_implicit/css3_grid_implicit_smoke.c)
    target_link_libraries(athena_css3_grid_implicit_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_implicit_smoke)
    set_target_properties(athena_css3_grid_implicit_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_implicit_smoke COMMAND athena_css3_grid_implicit_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001287_css3_grid_implicit/golden/implicit-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-grid-implicit-pixel.rgba")
    add_executable(athena_css3_grid_implicit_d3d11_smoke
        tests/cases/001287_css3_grid_implicit/css3_grid_implicit_d3d11_smoke.c)
    target_link_libraries(athena_css3_grid_implicit_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_implicit_d3d11_smoke)
    set_target_properties(athena_css3_grid_implicit_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_implicit_d3d11_smoke COMMAND athena_css3_grid_implicit_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001287_css3_grid_implicit/golden/implicit-v1.athb")

    add_executable(athena_css3_grid_order_smoke
        tests/cases/001288_css3_grid_order/css3_grid_order_smoke.c)
    target_link_libraries(athena_css3_grid_order_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_order_smoke)
    set_target_properties(athena_css3_grid_order_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_order_smoke COMMAND athena_css3_grid_order_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001288_css3_grid_order/golden/order-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-grid-order-pixel.rgba")
    add_executable(athena_css3_grid_order_d3d11_smoke
        tests/cases/001288_css3_grid_order/css3_grid_order_d3d11_smoke.c)
    target_link_libraries(athena_css3_grid_order_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_order_d3d11_smoke)
    set_target_properties(athena_css3_grid_order_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_order_d3d11_smoke COMMAND athena_css3_grid_order_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001288_css3_grid_order/golden/order-v1.athb")

    add_executable(athena_css3_grid_fraction_smoke
        tests/cases/001289_css3_grid_fraction/css3_grid_fraction_smoke.c)
    target_link_libraries(athena_css3_grid_fraction_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_fraction_smoke)
    set_target_properties(athena_css3_grid_fraction_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_fraction_smoke COMMAND athena_css3_grid_fraction_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001289_css3_grid_fraction/golden/fraction-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-grid-fraction-pixel.rgba")
    add_executable(athena_css3_grid_fraction_d3d11_smoke
        tests/cases/001289_css3_grid_fraction/css3_grid_fraction_d3d11_smoke.c)
    target_link_libraries(athena_css3_grid_fraction_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_fraction_d3d11_smoke)
    set_target_properties(athena_css3_grid_fraction_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_fraction_d3d11_smoke COMMAND athena_css3_grid_fraction_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001289_css3_grid_fraction/golden/fraction-v1.athb")

    add_executable(athena_css3_grid_repeat_smoke
        tests/cases/001290_css3_grid_repeat_minmax/css3_grid_repeat_smoke.c)
    target_link_libraries(athena_css3_grid_repeat_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_repeat_smoke)
    set_target_properties(athena_css3_grid_repeat_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_repeat_smoke COMMAND athena_css3_grid_repeat_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001290_css3_grid_repeat_minmax/golden/repeat-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-grid-repeat-pixel.rgba")
    add_executable(athena_css3_grid_repeat_d3d11_smoke
        tests/cases/001290_css3_grid_repeat_minmax/css3_grid_repeat_d3d11_smoke.c)
    target_link_libraries(athena_css3_grid_repeat_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_repeat_d3d11_smoke)
    set_target_properties(athena_css3_grid_repeat_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_repeat_d3d11_smoke COMMAND athena_css3_grid_repeat_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001290_css3_grid_repeat_minmax/golden/repeat-v1.athb")

    add_executable(athena_css3_grid_intrinsic_smoke
        tests/cases/001291_css3_grid_intrinsic/css3_grid_intrinsic_smoke.c)
    target_link_libraries(athena_css3_grid_intrinsic_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_intrinsic_smoke)
    set_target_properties(athena_css3_grid_intrinsic_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_intrinsic_smoke COMMAND athena_css3_grid_intrinsic_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001291_css3_grid_intrinsic/golden/intrinsic-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-grid-intrinsic-pixel.rgba")
    add_executable(athena_css3_grid_intrinsic_d3d11_smoke
        tests/cases/001291_css3_grid_intrinsic/css3_grid_intrinsic_d3d11_smoke.c)
    target_link_libraries(athena_css3_grid_intrinsic_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_intrinsic_d3d11_smoke)
    set_target_properties(athena_css3_grid_intrinsic_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_intrinsic_d3d11_smoke COMMAND athena_css3_grid_intrinsic_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001291_css3_grid_intrinsic/golden/intrinsic-v1.athb")

    add_executable(athena_css3_grid_alignment_smoke
        tests/cases/001292_css3_grid_alignment/css3_grid_alignment_smoke.c)
    target_link_libraries(athena_css3_grid_alignment_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_alignment_smoke)
    set_target_properties(athena_css3_grid_alignment_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_alignment_smoke COMMAND athena_css3_grid_alignment_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001292_css3_grid_alignment/golden/alignment-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-grid-alignment-pixel.rgba")
    add_executable(athena_css3_grid_alignment_d3d11_smoke
        tests/cases/001292_css3_grid_alignment/css3_grid_alignment_d3d11_smoke.c)
    target_link_libraries(athena_css3_grid_alignment_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_alignment_d3d11_smoke)
    set_target_properties(athena_css3_grid_alignment_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_alignment_d3d11_smoke COMMAND athena_css3_grid_alignment_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001292_css3_grid_alignment/golden/alignment-v1.athb")

    add_executable(athena_css3_grid_auto_margins_smoke
        tests/cases/001293_css3_grid_auto_margins/css3_grid_auto_margins_smoke.c)
    target_link_libraries(athena_css3_grid_auto_margins_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_auto_margins_smoke)
    set_target_properties(athena_css3_grid_auto_margins_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_auto_margins_smoke COMMAND athena_css3_grid_auto_margins_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001293_css3_grid_auto_margins/golden/margins-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-grid-auto-margins-pixel.rgba")
    add_executable(athena_css3_grid_auto_margins_d3d11_smoke
        tests/cases/001293_css3_grid_auto_margins/css3_grid_auto_margins_d3d11_smoke.c)
    target_link_libraries(athena_css3_grid_auto_margins_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_auto_margins_d3d11_smoke)
    set_target_properties(athena_css3_grid_auto_margins_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_auto_margins_d3d11_smoke COMMAND athena_css3_grid_auto_margins_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001293_css3_grid_auto_margins/golden/margins-v1.athb")

    add_executable(athena_css3_grid_baselines_smoke
        tests/cases/001294_css3_grid_baselines/css3_grid_baselines_smoke.c)
    target_link_libraries(athena_css3_grid_baselines_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_baselines_smoke)
    set_target_properties(athena_css3_grid_baselines_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_baselines_smoke COMMAND athena_css3_grid_baselines_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001294_css3_grid_baselines/golden/baselines-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-grid-baselines-pixel.rgba")
    add_executable(athena_css3_grid_baselines_d3d11_smoke
        tests/cases/001294_css3_grid_baselines/css3_grid_baselines_d3d11_smoke.c)
    target_link_libraries(athena_css3_grid_baselines_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_baselines_d3d11_smoke)
    set_target_properties(athena_css3_grid_baselines_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_baselines_d3d11_smoke COMMAND athena_css3_grid_baselines_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001294_css3_grid_baselines/golden/baselines-v1.athb")

    add_executable(athena_css3_grid_writing_smoke
        tests/cases/001295_css3_grid_writing_modes/css3_grid_writing_smoke.c)
    target_link_libraries(athena_css3_grid_writing_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_writing_smoke)
    set_target_properties(athena_css3_grid_writing_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_writing_smoke COMMAND athena_css3_grid_writing_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001295_css3_grid_writing_modes/golden/writing-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-grid-writing-pixel.rgba")
    add_executable(athena_css3_grid_writing_d3d11_smoke
        tests/cases/001295_css3_grid_writing_modes/css3_grid_writing_d3d11_smoke.c)
    target_link_libraries(athena_css3_grid_writing_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_writing_d3d11_smoke)
    set_target_properties(athena_css3_grid_writing_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_writing_d3d11_smoke COMMAND athena_css3_grid_writing_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001295_css3_grid_writing_modes/golden/writing-v1.athb")

    add_executable(athena_css3_grid_acceptance_smoke
        tests/cases/001296_css3_grid_acceptance/css3_grid_acceptance_smoke.c)
    target_link_libraries(athena_css3_grid_acceptance_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_acceptance_smoke)
    set_target_properties(athena_css3_grid_acceptance_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_acceptance_smoke COMMAND athena_css3_grid_acceptance_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001296_css3_grid_acceptance/golden/acceptance-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-grid-acceptance-pixel.rgba")
    add_executable(athena_css3_grid_acceptance_d3d11_smoke
        tests/cases/001296_css3_grid_acceptance/css3_grid_acceptance_d3d11_smoke.c)
    target_link_libraries(athena_css3_grid_acceptance_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_acceptance_d3d11_smoke)
    set_target_properties(athena_css3_grid_acceptance_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_acceptance_d3d11_smoke COMMAND athena_css3_grid_acceptance_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001296_css3_grid_acceptance/golden/acceptance-v1.athb")

    add_executable(athena_css3_grid_upstream_smoke
        tests/cases/001297_css3_grid_upstream/css3_grid_upstream_smoke.c)
    target_link_libraries(athena_css3_grid_upstream_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_upstream_smoke)
    set_target_properties(athena_css3_grid_upstream_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_upstream_smoke COMMAND athena_css3_grid_upstream_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001297_css3_grid_upstream/golden/explicit-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-grid-upstream-pixel.rgba")
    add_executable(athena_css3_grid_upstream_d3d11_smoke
        tests/cases/001297_css3_grid_upstream/css3_grid_upstream_d3d11_smoke.c)
    target_link_libraries(athena_css3_grid_upstream_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_upstream_d3d11_smoke)
    set_target_properties(athena_css3_grid_upstream_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_upstream_d3d11_smoke COMMAND athena_css3_grid_upstream_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001297_css3_grid_upstream/golden/explicit-v1.athb")

    add_executable(athena_css3_grid_vertical_baseline_smoke
        tests/cases/001298_css3_grid_vertical_baseline/css3_grid_vertical_baseline_smoke.c)
    target_link_libraries(athena_css3_grid_vertical_baseline_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_vertical_baseline_smoke)
    set_target_properties(athena_css3_grid_vertical_baseline_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_vertical_baseline_smoke COMMAND athena_css3_grid_vertical_baseline_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001298_css3_grid_vertical_baseline/golden/baseline-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/css3-grid-vertical-baseline-pixel.rgba")
    add_executable(athena_css3_grid_vertical_baseline_d3d11_smoke
        tests/cases/001298_css3_grid_vertical_baseline/css3_grid_vertical_baseline_d3d11_smoke.c)
    target_link_libraries(athena_css3_grid_vertical_baseline_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_grid_vertical_baseline_d3d11_smoke)
    set_target_properties(athena_css3_grid_vertical_baseline_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_grid_vertical_baseline_d3d11_smoke COMMAND athena_css3_grid_vertical_baseline_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001298_css3_grid_vertical_baseline/golden/baseline-v1.athb")

    add_executable(athena_transform_translate_smoke
        tests/cases/001299_css3_transform_translate/transform_translate_smoke.c)
    target_link_libraries(athena_transform_translate_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_transform_translate_smoke)
    set_target_properties(athena_transform_translate_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_transform_translate_smoke COMMAND athena_transform_translate_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001299_css3_transform_translate/golden/translate-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/transform-translate-pixel.rgba")
    add_executable(athena_transform_translate_disabled_smoke
        tests/cases/001299_css3_transform_translate/transform_translate_disabled_smoke.c)
    target_link_libraries(athena_transform_translate_disabled_smoke PRIVATE athena_implementation_transforms1_disabled_cpp11)
    target_compile_definitions(athena_transform_translate_disabled_smoke PRIVATE ATHENA_TRANSFORMS1_ENABLED=0)
    athena_configure_c(athena_transform_translate_disabled_smoke)
    set_target_properties(athena_transform_translate_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_transform_translate_disabled_smoke COMMAND athena_transform_translate_disabled_smoke)
    add_executable(athena_transform_translate_d3d11_smoke
        tests/cases/001299_css3_transform_translate/transform_translate_d3d11_smoke.c)
    target_link_libraries(athena_transform_translate_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_transform_translate_d3d11_smoke)
    set_target_properties(athena_transform_translate_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_transform_translate_d3d11_smoke COMMAND athena_transform_translate_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001299_css3_transform_translate/golden/translate-v1.athb")

    add_executable(athena_transform_scale_smoke
        tests/cases/001300_css3_transform_scale/transform_scale_smoke.c)
    target_link_libraries(athena_transform_scale_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_transform_scale_smoke)
    set_target_properties(athena_transform_scale_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_transform_scale_smoke COMMAND athena_transform_scale_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001300_css3_transform_scale/golden/scale-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/transform-scale-pixel.rgba")
    add_executable(athena_transform_scale_d3d11_smoke
        tests/cases/001300_css3_transform_scale/transform_scale_d3d11_smoke.c)
    target_link_libraries(athena_transform_scale_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_transform_scale_d3d11_smoke)
    set_target_properties(athena_transform_scale_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_transform_scale_d3d11_smoke COMMAND athena_transform_scale_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001300_css3_transform_scale/golden/scale-v1.athb")

    add_executable(athena_transform_matrix_smoke
        tests/cases/001301_css3_transform_matrix/transform_matrix_smoke.c)
    target_link_libraries(athena_transform_matrix_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_transform_matrix_smoke)
    set_target_properties(athena_transform_matrix_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_transform_matrix_smoke COMMAND athena_transform_matrix_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001301_css3_transform_matrix/golden/matrix-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/transform-matrix-pixel.rgba")
    add_executable(athena_transform_matrix_d3d11_smoke
        tests/cases/001301_css3_transform_matrix/transform_matrix_d3d11_smoke.c)
    target_link_libraries(athena_transform_matrix_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_transform_matrix_d3d11_smoke)
    set_target_properties(athena_transform_matrix_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_transform_matrix_d3d11_smoke COMMAND athena_transform_matrix_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001301_css3_transform_matrix/golden/matrix-v1.athb")

    add_executable(athena_animations_smoke
        tests/cases/001302_css3_animations/animations_smoke.c)
    target_link_libraries(athena_animations_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_animations_smoke)
    set_target_properties(athena_animations_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_animations_smoke COMMAND athena_animations_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001302_css3_animations/golden/animations-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/animations-0000.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/animations-0250.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/animations-0500.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/animations-0750.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/animations-1000.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/animations-1250.rgba")
    add_executable(athena_animations_disabled_smoke
        tests/cases/001302_css3_animations/animations_disabled_smoke.c)
    target_link_libraries(athena_animations_disabled_smoke PRIVATE athena_implementation_animations1_disabled_cpp11)
    target_compile_definitions(athena_animations_disabled_smoke PRIVATE ATHENA_ANIMATIONS1_ENABLED=0)
    athena_configure_c(athena_animations_disabled_smoke)
    set_target_properties(athena_animations_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_animations_disabled_smoke COMMAND athena_animations_disabled_smoke)
    add_executable(athena_animations_d3d11_smoke
        tests/cases/001302_css3_animations/animations_d3d11_smoke.c)
    target_link_libraries(athena_animations_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_animations_d3d11_smoke)
    set_target_properties(athena_animations_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_animations_d3d11_smoke COMMAND athena_animations_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001302_css3_animations/golden/animations-v1.athb")

    add_executable(athena_transitions_smoke
        tests/cases/001303_css3_transitions/transitions_smoke.c)
    target_link_libraries(athena_transitions_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_transitions_smoke)
    set_target_properties(athena_transitions_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_transitions_smoke COMMAND athena_transitions_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001303_css3_transitions/golden/transitions-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/transitions-0000.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/transitions-0250.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/transitions-0500.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/transitions-0750.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/transitions-1000.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/transitions-1250.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/transitions-1750.rgba")
    add_executable(athena_transitions_disabled_smoke
        tests/cases/001303_css3_transitions/transitions_disabled_smoke.c)
    target_link_libraries(athena_transitions_disabled_smoke PRIVATE athena_implementation_transitions1_disabled_cpp11)
    target_compile_definitions(athena_transitions_disabled_smoke PRIVATE ATHENA_TRANSITIONS1_ENABLED=0)
    athena_configure_c(athena_transitions_disabled_smoke)
    set_target_properties(athena_transitions_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_transitions_disabled_smoke COMMAND athena_transitions_disabled_smoke)
    add_executable(athena_transitions_no_animations_smoke
        tests/cases/001303_css3_transitions/transitions_no_animations_smoke.c)
    target_link_libraries(athena_transitions_no_animations_smoke PRIVATE athena_implementation_animations1_disabled_cpp11)
    target_compile_definitions(athena_transitions_no_animations_smoke PRIVATE ATHENA_ANIMATIONS1_ENABLED=0)
    athena_configure_c(athena_transitions_no_animations_smoke)
    set_target_properties(athena_transitions_no_animations_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_transitions_no_animations_smoke COMMAND athena_transitions_no_animations_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001303_css3_transitions/golden/transitions-v1.athb")
    add_executable(athena_transitions_d3d11_smoke
        tests/cases/001303_css3_transitions/transitions_d3d11_smoke.c)
    target_link_libraries(athena_transitions_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_transitions_d3d11_smoke)
    set_target_properties(athena_transitions_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_transitions_d3d11_smoke COMMAND athena_transitions_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001303_css3_transitions/golden/transitions-v1.athb")

    add_executable(athena_damage_smoke tests/cases/001304_dirty_paint/damage_smoke.c)
    target_link_libraries(athena_damage_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_damage_smoke)
    set_target_properties(athena_damage_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_damage_smoke COMMAND athena_damage_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001303_css3_transitions/golden/transitions-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/damage-0250.rgba")
    add_executable(athena_damage_disabled_smoke
        tests/cases/001304_dirty_paint/damage_disabled_smoke.c)
    target_link_libraries(athena_damage_disabled_smoke PRIVATE athena_implementation_dirty_paint_disabled_cpp11)
    target_compile_definitions(athena_damage_disabled_smoke PRIVATE ATHENA_DIRTY_PAINT_ENABLED=0)
    athena_configure_c(athena_damage_disabled_smoke)
    set_target_properties(athena_damage_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_damage_disabled_smoke COMMAND athena_damage_disabled_smoke)
    add_executable(athena_damage_d3d11_smoke
        tests/cases/001304_dirty_paint/damage_d3d11_smoke.c)
    target_link_libraries(athena_damage_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_damage_d3d11_smoke)
    set_target_properties(athena_damage_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_damage_d3d11_smoke COMMAND athena_damage_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001303_css3_transitions/golden/transitions-v1.athb")

    add_executable(athena_media_queries_smoke
        tests/cases/001305_media_queries/media_queries_smoke.c)
    target_link_libraries(athena_media_queries_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_media_queries_smoke)
    set_target_properties(athena_media_queries_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_media_queries_smoke COMMAND athena_media_queries_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001305_media_queries/golden/media-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/athena-media.json"
        "${CMAKE_CURRENT_BINARY_DIR}/media-v1.rgba")
    add_executable(athena_media_queries_disabled_smoke
        tests/cases/001305_media_queries/media_queries_disabled_smoke.c)
    target_link_libraries(athena_media_queries_disabled_smoke PRIVATE athena_implementation_mediaqueries3_disabled_cpp11)
    target_compile_definitions(athena_media_queries_disabled_smoke PRIVATE ATHENA_MEDIAQUERIES3_ENABLED=0)
    athena_configure_c(athena_media_queries_disabled_smoke)
    set_target_properties(athena_media_queries_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_media_queries_disabled_smoke COMMAND athena_media_queries_disabled_smoke)
    add_executable(athena_media_queries_d3d11_smoke
        tests/cases/001305_media_queries/media_queries_d3d11_smoke.c)
    target_link_libraries(athena_media_queries_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_media_queries_d3d11_smoke)
    set_target_properties(athena_media_queries_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_media_queries_d3d11_smoke COMMAND athena_media_queries_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001305_media_queries/golden/media-v1.athb")

    add_executable(athena_media_variants_smoke
        tests/cases/001305_media_queries/media_variants_smoke.c)
    target_link_libraries(athena_media_variants_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_media_variants_smoke)
    set_target_properties(athena_media_variants_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_media_variants_smoke COMMAND athena_media_variants_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001305_media_queries/golden/media-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/media-320x568.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/media-360x800.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/media-375x812.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/media-390x844.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/media-414x896.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/media-768x1024.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/media-1024x768.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/media-1280x720.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/media-1366x768.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/media-1440x900.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/media-1920x1080.rgba"
        "${CMAKE_CURRENT_BINARY_DIR}/media-2560x1440.rgba")
    add_executable(athena_media_variants_d3d11_smoke
        tests/cases/001305_media_queries/media_variants_d3d11_smoke.c)
    target_link_libraries(athena_media_variants_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_media_variants_d3d11_smoke)
    set_target_properties(athena_media_variants_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_media_variants_d3d11_smoke COMMAND athena_media_variants_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001305_media_queries/golden/media-v1.athb")

    add_executable(athena_variables_smoke
        tests/cases/001306_css3_variables/variables_smoke.c)
    target_link_libraries(athena_variables_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_variables_smoke)
    set_target_properties(athena_variables_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_variables_smoke COMMAND athena_variables_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001306_css3_variables/golden/variables-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/athena-variables.json"
        "${CMAKE_CURRENT_BINARY_DIR}/variables-v1.rgba")
    add_executable(athena_variables_disabled_smoke
        tests/cases/001306_css3_variables/variables_disabled_smoke.c)
    target_link_libraries(athena_variables_disabled_smoke PRIVATE athena_implementation_variables1_disabled_cpp11)
    target_compile_definitions(athena_variables_disabled_smoke PRIVATE ATHENA_VARIABLES1_ENABLED=0)
    athena_configure_c(athena_variables_disabled_smoke)
    set_target_properties(athena_variables_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_variables_disabled_smoke COMMAND athena_variables_disabled_smoke)
    add_executable(athena_variables_d3d11_smoke
        tests/cases/001306_css3_variables/variables_d3d11_smoke.c)
    target_link_libraries(athena_variables_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_variables_d3d11_smoke)
    set_target_properties(athena_variables_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_variables_d3d11_smoke COMMAND athena_variables_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001306_css3_variables/golden/variables-v1.athb")

    add_executable(athena_containment_smoke
        tests/cases/001307_css3_containment/containment_smoke.c)
    target_link_libraries(athena_containment_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_containment_smoke)
    set_target_properties(athena_containment_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_containment_smoke COMMAND athena_containment_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001307_css3_containment/golden/containment-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/athena-containment.json"
        "${CMAKE_CURRENT_BINARY_DIR}/containment-v1.rgba")
    add_executable(athena_containment_disabled_smoke
        tests/cases/001307_css3_containment/containment_disabled_smoke.c)
    target_link_libraries(athena_containment_disabled_smoke PRIVATE athena_implementation_containment_disabled_cpp11)
    target_compile_definitions(athena_containment_disabled_smoke PRIVATE ATHENA_CONTAINMENT_ENABLED=0)
    athena_configure_c(athena_containment_disabled_smoke)
    set_target_properties(athena_containment_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_containment_disabled_smoke COMMAND athena_containment_disabled_smoke)
    add_executable(athena_containment_d3d11_smoke
        tests/cases/001307_css3_containment/containment_d3d11_smoke.c)
    target_link_libraries(athena_containment_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_containment_d3d11_smoke)
    set_target_properties(athena_containment_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_containment_d3d11_smoke COMMAND athena_containment_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001307_css3_containment/golden/containment-v1.athb")

    add_executable(athena_willchange_smoke
        tests/cases/001308_css3_will_change/willchange_smoke.c)
    target_link_libraries(athena_willchange_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_willchange_smoke)
    set_target_properties(athena_willchange_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_willchange_smoke COMMAND athena_willchange_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001308_css3_will_change/golden/will-change-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/athena-will-change.json"
        "${CMAKE_CURRENT_BINARY_DIR}/will-change-v1.rgba")
    add_executable(athena_willchange_disabled_smoke
        tests/cases/001308_css3_will_change/willchange_disabled_smoke.c)
    target_link_libraries(athena_willchange_disabled_smoke PRIVATE athena_implementation_willchange1_disabled_cpp11)
    target_compile_definitions(athena_willchange_disabled_smoke PRIVATE ATHENA_WILLCHANGE1_ENABLED=0)
    athena_configure_c(athena_willchange_disabled_smoke)
    set_target_properties(athena_willchange_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_willchange_disabled_smoke COMMAND athena_willchange_disabled_smoke)
    add_executable(athena_willchange_d3d11_smoke
        tests/cases/001308_css3_will_change/willchange_d3d11_smoke.c)
    target_link_libraries(athena_willchange_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_willchange_d3d11_smoke)
    set_target_properties(athena_willchange_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_willchange_d3d11_smoke COMMAND athena_willchange_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001308_css3_will_change/golden/will-change-v1.athb")

    add_executable(athena_multicol_smoke
        tests/cases/001309_css3_multicol/multicol_smoke.c)
    target_link_libraries(athena_multicol_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_multicol_smoke)
    set_target_properties(athena_multicol_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_multicol_smoke COMMAND athena_multicol_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001309_css3_multicol/golden/multicol-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/athena-multicol.json"
        "${CMAKE_CURRENT_BINARY_DIR}/multicol-v1.rgba")
    add_executable(athena_multicol_disabled_smoke
        tests/cases/001309_css3_multicol/multicol_disabled_smoke.c)
    target_link_libraries(athena_multicol_disabled_smoke PRIVATE athena_implementation_multicol1_disabled_cpp11)
    target_compile_definitions(athena_multicol_disabled_smoke PRIVATE ATHENA_MULTICOL1_ENABLED=0)
    athena_configure_c(athena_multicol_disabled_smoke)
    set_target_properties(athena_multicol_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_multicol_disabled_smoke COMMAND athena_multicol_disabled_smoke)
    add_executable(athena_multicol_d3d11_smoke
        tests/cases/001309_css3_multicol/multicol_d3d11_smoke.c)
    target_link_libraries(athena_multicol_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_multicol_d3d11_smoke)
    set_target_properties(athena_multicol_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_multicol_d3d11_smoke COMMAND athena_multicol_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001309_css3_multicol/golden/multicol-v1.athb")

    add_executable(athena_multicol_balance_smoke
        tests/cases/001310_css3_multicol_balance/balance_smoke.c)
    target_link_libraries(athena_multicol_balance_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_multicol_balance_smoke)
    set_target_properties(athena_multicol_balance_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_multicol_balance_smoke COMMAND athena_multicol_balance_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001310_css3_multicol_balance/golden/balance-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/athena-multicol-balance.json"
        "${CMAKE_CURRENT_BINARY_DIR}/balance-v1.rgba")
    add_executable(athena_multicol_balance_d3d11_smoke
        tests/cases/001310_css3_multicol_balance/balance_d3d11_smoke.c)
    target_link_libraries(athena_multicol_balance_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_multicol_balance_d3d11_smoke)
    set_target_properties(athena_multicol_balance_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_multicol_balance_d3d11_smoke COMMAND athena_multicol_balance_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001310_css3_multicol_balance/golden/balance-v1.athb")

    add_executable(athena_multicol_rules_smoke
        tests/cases/001311_css3_multicol_rules/rules_smoke.c)
    target_link_libraries(athena_multicol_rules_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_multicol_rules_smoke)
    set_target_properties(athena_multicol_rules_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_multicol_rules_smoke COMMAND athena_multicol_rules_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001311_css3_multicol_rules/golden/rules-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/athena-multicol-rules.json"
        "${CMAKE_CURRENT_BINARY_DIR}/rules-v1.rgba")
    add_executable(athena_multicol_rules_disabled_smoke
        tests/cases/001311_css3_multicol_rules/rules_disabled_smoke.c)
    target_link_libraries(athena_multicol_rules_disabled_smoke PRIVATE athena_implementation_multicol_rules_disabled_cpp11)
    target_compile_definitions(athena_multicol_rules_disabled_smoke PRIVATE ATHENA_MULTICOL_RULES_ENABLED=0)
    athena_configure_c(athena_multicol_rules_disabled_smoke)
    set_target_properties(athena_multicol_rules_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_multicol_rules_disabled_smoke COMMAND athena_multicol_rules_disabled_smoke)
    add_executable(athena_multicol_rules_d3d11_smoke
        tests/cases/001311_css3_multicol_rules/rules_d3d11_smoke.c)
    target_link_libraries(athena_multicol_rules_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_multicol_rules_d3d11_smoke)
    set_target_properties(athena_multicol_rules_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_multicol_rules_d3d11_smoke COMMAND athena_multicol_rules_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001311_css3_multicol_rules/golden/rules-v1.athb")

    add_executable(athena_regions_smoke
        tests/cases/001312_css3_regions/regions_smoke.c)
    target_link_libraries(athena_regions_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_regions_smoke)
    set_target_properties(athena_regions_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_regions_smoke COMMAND athena_regions_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001312_css3_regions/golden/regions-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/athena-regions.json"
        "${CMAKE_CURRENT_BINARY_DIR}/regions-v1.rgba")
    add_executable(athena_regions_disabled_smoke
        tests/cases/001312_css3_regions/regions_disabled_smoke.c)
    target_link_libraries(athena_regions_disabled_smoke PRIVATE athena_implementation_regions3_disabled_cpp11)
    target_compile_definitions(athena_regions_disabled_smoke PRIVATE ATHENA_REGIONS3_ENABLED=0)
    athena_configure_c(athena_regions_disabled_smoke)
    set_target_properties(athena_regions_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_regions_disabled_smoke COMMAND athena_regions_disabled_smoke)
    add_executable(athena_regions_d3d11_smoke
        tests/cases/001312_css3_regions/regions_d3d11_smoke.c)
    target_link_libraries(athena_regions_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_regions_d3d11_smoke)
    set_target_properties(athena_regions_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_regions_d3d11_smoke COMMAND athena_regions_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001312_css3_regions/golden/regions-v1.athb")

    add_executable(athena_shapes_smoke
        tests/cases/001313_css3_shapes/shapes_smoke.c)
    target_link_libraries(athena_shapes_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_shapes_smoke)
    set_target_properties(athena_shapes_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_shapes_smoke COMMAND athena_shapes_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001313_css3_shapes/golden/shapes-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/athena-shapes.json"
        "${CMAKE_CURRENT_BINARY_DIR}/shapes-v1.rgba")
    add_executable(athena_shapes_disabled_smoke
        tests/cases/001313_css3_shapes/shapes_disabled_smoke.c)
    target_link_libraries(athena_shapes_disabled_smoke PRIVATE athena_implementation_shapes1_disabled_cpp11)
    target_compile_definitions(athena_shapes_disabled_smoke PRIVATE ATHENA_SHAPES1_ENABLED=0)
    athena_configure_c(athena_shapes_disabled_smoke)
    set_target_properties(athena_shapes_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_shapes_disabled_smoke COMMAND athena_shapes_disabled_smoke)
    add_executable(athena_shapes_d3d11_smoke
        tests/cases/001313_css3_shapes/shapes_d3d11_smoke.c)
    target_link_libraries(athena_shapes_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_shapes_d3d11_smoke)
    set_target_properties(athena_shapes_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_shapes_d3d11_smoke COMMAND athena_shapes_d3d11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001313_css3_shapes/golden/shapes-v1.athb")

    if (ATHENA_CPP20_AVAILABLE)
        add_executable(athena_damage_threads_smoke
            tests/cases/001304_dirty_paint/damage_threads_smoke.cpp)
        target_link_libraries(athena_damage_threads_smoke PRIVATE athena_implementation_cpp11 Threads::Threads)
        athena_configure_cxx(athena_damage_threads_smoke 20)
        add_test(NAME athena_damage_threads_smoke COMMAND athena_damage_threads_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001303_css3_transitions/golden/transitions-v1.athb")
    endif()

    add_executable(athena_css3_inline_upstream_smoke
        tests/cases/001247_css3_inline/css3_inline_upstream_smoke.c)
    target_link_libraries(athena_css3_inline_upstream_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_inline_upstream_smoke)
    set_target_properties(athena_css3_inline_upstream_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_inline_upstream_smoke COMMAND athena_css3_inline_upstream_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001247_css3_inline/golden/upstream-baseline-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001247_css3_inline/golden/upstream-baseline-ref-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001247_css3_inline/golden/upstream-br-v1.athb"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001247_css3_inline/golden/upstream-br-ref-v1.athb")
    add_executable(athena_css3_inline_pixel_smoke
        tests/cases/001247_css3_inline/css3_inline_pixel_smoke.c)
    target_link_libraries(athena_css3_inline_pixel_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_css3_inline_pixel_smoke)
    set_target_properties(athena_css3_inline_pixel_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_css3_inline_pixel_smoke COMMAND athena_css3_inline_pixel_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001247_css3_inline/golden/pixel-v1.athb"
        "${CMAKE_CURRENT_BINARY_DIR}/inline3-pixel.rgba")
    set(ATHENA_HTML50_CONSTRAINTS_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001172_html50_constraints/golden/constraints-v1.athb")
    add_executable(athena_html50_constraints_smoke tests/cases/001172_html50_constraints/html50_constraints_smoke.c)
    target_link_libraries(athena_html50_constraints_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html50_constraints_smoke)
    set_target_properties(athena_html50_constraints_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_constraints_smoke COMMAND athena_html50_constraints_smoke
        "${ATHENA_HTML50_CONSTRAINTS_PACKAGE}")
    add_executable(athena_html50_constraints_cpp11_smoke tests/cases/001172_html50_constraints/html50_constraints_consumer.cpp)
    target_link_libraries(athena_html50_constraints_cpp11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_html50_constraints_cpp11_smoke 11)
    add_test(NAME athena_html50_constraints_cpp11_smoke COMMAND athena_html50_constraints_cpp11_smoke
        "${ATHENA_HTML50_CONSTRAINTS_PACKAGE}")
    add_executable(athena_html50_constraints_disabled_smoke tests/cases/001172_html50_constraints/html50_constraints_disabled_smoke.c)
    target_link_libraries(athena_html50_constraints_disabled_smoke PRIVATE athena_implementation_disabled_cpp11)
    target_compile_definitions(athena_html50_constraints_disabled_smoke PRIVATE ATHENA_HTML50_ENABLED=0)
    athena_configure_c(athena_html50_constraints_disabled_smoke)
    set_target_properties(athena_html50_constraints_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_constraints_disabled_smoke COMMAND athena_html50_constraints_disabled_smoke
        "${ATHENA_HTML50_CONSTRAINTS_PACKAGE}")
    set(ATHENA_HTML50_PATTERN_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001173_html50_pattern/golden/pattern-v1.athb")
    add_executable(athena_html50_pattern_smoke tests/cases/001173_html50_pattern/html50_pattern_smoke.c)
    target_link_libraries(athena_html50_pattern_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html50_pattern_smoke)
    set_target_properties(athena_html50_pattern_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_pattern_smoke COMMAND athena_html50_pattern_smoke
        "${ATHENA_HTML50_PATTERN_PACKAGE}")
    add_executable(athena_html50_pattern_cpp11_smoke tests/cases/001173_html50_pattern/html50_pattern_consumer.cpp)
    target_link_libraries(athena_html50_pattern_cpp11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_html50_pattern_cpp11_smoke 11)
    add_test(NAME athena_html50_pattern_cpp11_smoke COMMAND athena_html50_pattern_cpp11_smoke
        "${ATHENA_HTML50_PATTERN_PACKAGE}")
    add_executable(athena_html50_pattern_disabled_smoke tests/cases/001173_html50_pattern/html50_pattern_disabled_smoke.c)
    target_link_libraries(athena_html50_pattern_disabled_smoke PRIVATE athena_implementation_disabled_cpp11)
    target_compile_definitions(athena_html50_pattern_disabled_smoke PRIVATE ATHENA_HTML50_ENABLED=0)
    athena_configure_c(athena_html50_pattern_disabled_smoke)
    set_target_properties(athena_html50_pattern_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_pattern_disabled_smoke COMMAND athena_html50_pattern_disabled_smoke
        "${ATHENA_HTML50_PATTERN_PACKAGE}")
    set(ATHENA_HTML50_ACTIVATED_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001174_html50_activated_forms/golden/activated-v1.athb")
    add_executable(athena_html50_activated_smoke tests/cases/001174_html50_activated_forms/html50_activated_smoke.c)
    target_link_libraries(athena_html50_activated_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html50_activated_smoke)
    set_target_properties(athena_html50_activated_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_activated_smoke COMMAND athena_html50_activated_smoke
        "${ATHENA_HTML50_ACTIVATED_PACKAGE}")
    add_executable(athena_html50_activated_cpp11_smoke tests/cases/001174_html50_activated_forms/html50_activated_consumer.cpp)
    target_link_libraries(athena_html50_activated_cpp11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_html50_activated_cpp11_smoke 11)
    add_test(NAME athena_html50_activated_cpp11_smoke COMMAND athena_html50_activated_cpp11_smoke
        "${ATHENA_HTML50_ACTIVATED_PACKAGE}")
    add_executable(athena_html50_activated_disabled_smoke tests/cases/001174_html50_activated_forms/html50_activated_disabled_smoke.c)
    target_link_libraries(athena_html50_activated_disabled_smoke PRIVATE athena_implementation_disabled_cpp11)
    target_compile_definitions(athena_html50_activated_disabled_smoke PRIVATE ATHENA_HTML50_ENABLED=0)
    athena_configure_c(athena_html50_activated_disabled_smoke)
    set_target_properties(athena_html50_activated_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_activated_disabled_smoke COMMAND athena_html50_activated_disabled_smoke
        "${ATHENA_HTML50_ACTIVATED_PACKAGE}")
    set(ATHENA_HTML50_SNAPSHOT_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001175_html50_form_snapshots/golden/snapshots-v1.athb")
    add_executable(athena_html50_snapshot_smoke tests/cases/001175_html50_form_snapshots/html50_snapshot_smoke.c)
    target_link_libraries(athena_html50_snapshot_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html50_snapshot_smoke)
    set_target_properties(athena_html50_snapshot_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_snapshot_smoke COMMAND athena_html50_snapshot_smoke
        "${ATHENA_HTML50_SNAPSHOT_PACKAGE}")
    add_executable(athena_html50_snapshot_cpp11_smoke tests/cases/001175_html50_form_snapshots/html50_snapshot_consumer.cpp)
    target_link_libraries(athena_html50_snapshot_cpp11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_html50_snapshot_cpp11_smoke 11)
    add_test(NAME athena_html50_snapshot_cpp11_smoke COMMAND athena_html50_snapshot_cpp11_smoke
        "${ATHENA_HTML50_SNAPSHOT_PACKAGE}")
    add_executable(athena_html50_snapshot_disabled_smoke tests/cases/001175_html50_form_snapshots/html50_snapshot_disabled_smoke.c)
    target_link_libraries(athena_html50_snapshot_disabled_smoke PRIVATE athena_implementation_disabled_cpp11)
    target_compile_definitions(athena_html50_snapshot_disabled_smoke PRIVATE ATHENA_HTML50_ENABLED=0)
    athena_configure_c(athena_html50_snapshot_disabled_smoke)
    set_target_properties(athena_html50_snapshot_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_snapshot_disabled_smoke COMMAND athena_html50_snapshot_disabled_smoke
        "${ATHENA_HTML50_SNAPSHOT_PACKAGE}")
    set(ATHENA_HTML50_CONTROLS_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001176_html50_controls/golden/controls-v1.athb")
    add_executable(athena_html50_controls_smoke tests/cases/001176_html50_controls/html50_controls_smoke.c)
    target_link_libraries(athena_html50_controls_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html50_controls_smoke)
    set_target_properties(athena_html50_controls_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_controls_smoke COMMAND athena_html50_controls_smoke
        "${ATHENA_HTML50_CONTROLS_PACKAGE}" "${ATHENA_HTML50_ACTIVATED_PACKAGE}")
    add_executable(athena_html50_controls_cpp11_smoke tests/cases/001176_html50_controls/html50_controls_consumer.cpp)
    target_link_libraries(athena_html50_controls_cpp11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_html50_controls_cpp11_smoke 11)
    add_test(NAME athena_html50_controls_cpp11_smoke COMMAND athena_html50_controls_cpp11_smoke
        "${ATHENA_HTML50_CONTROLS_PACKAGE}" "${ATHENA_HTML50_ACTIVATED_PACKAGE}")
    add_executable(athena_html50_controls_disabled_smoke tests/cases/001176_html50_controls/html50_controls_disabled_smoke.c)
    target_link_libraries(athena_html50_controls_disabled_smoke PRIVATE athena_implementation_disabled_cpp11)
    target_compile_definitions(athena_html50_controls_disabled_smoke PRIVATE ATHENA_HTML50_CONTROLS_ENABLED=0)
    athena_configure_c(athena_html50_controls_disabled_smoke)
    set_target_properties(athena_html50_controls_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_controls_disabled_smoke COMMAND athena_html50_controls_disabled_smoke
        "${ATHENA_HTML50_CONTROLS_PACKAGE}")
    add_executable(athena_html50_controls_d3d11_smoke tests/cases/001176_html50_controls/html50_controls_d3d11_smoke.c)
    target_link_libraries(athena_html50_controls_d3d11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html50_controls_d3d11_smoke)
    set_target_properties(athena_html50_controls_d3d11_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_controls_d3d11_smoke COMMAND athena_html50_controls_d3d11_smoke
        "${ATHENA_HTML50_CONTROLS_PACKAGE}")
    set(ATHENA_HTML50_MEDIA_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001177_html50_media/golden/media-v1.athb")
    add_executable(athena_html50_media_smoke tests/cases/001177_html50_media/html50_media_smoke.c)
    target_link_libraries(athena_html50_media_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_html50_media_smoke)
    set_target_properties(athena_html50_media_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_media_smoke COMMAND athena_html50_media_smoke
        "${ATHENA_HTML50_MEDIA_PACKAGE}" "${ATHENA_HTML50_ACTIVATED_PACKAGE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001177_html50_media/input")
    add_executable(athena_html50_media_cpp11_smoke tests/cases/001177_html50_media/html50_media_consumer.cpp)
    target_link_libraries(athena_html50_media_cpp11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_html50_media_cpp11_smoke 11)
    add_test(NAME athena_html50_media_cpp11_smoke COMMAND athena_html50_media_cpp11_smoke
        "${ATHENA_HTML50_MEDIA_PACKAGE}" "${ATHENA_HTML50_ACTIVATED_PACKAGE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001177_html50_media/input")
    add_executable(athena_html50_media_disabled_smoke tests/cases/001177_html50_media/html50_media_disabled_smoke.c)
    target_link_libraries(athena_html50_media_disabled_smoke PRIVATE athena_implementation_disabled_cpp11)
    target_compile_definitions(athena_html50_media_disabled_smoke PRIVATE ATHENA_MEDIA_ENABLED=0)
    athena_configure_c(athena_html50_media_disabled_smoke)
    set_target_properties(athena_html50_media_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_html50_media_disabled_smoke COMMAND athena_html50_media_disabled_smoke
        "${ATHENA_HTML50_MEDIA_PACKAGE}")
    add_executable(athena_pmr_string_smoke tests/cases/001163_pmr_string/pmr_string_smoke.cpp)
    target_link_libraries(athena_pmr_string_smoke PRIVATE athena_implementation_cpp11)
    target_compile_definitions(athena_pmr_string_smoke PRIVATE ATHENA_STRING_ENABLED=1 ATHENA_REALLOCATION_ENABLED=1)
    athena_configure_cxx(athena_pmr_string_smoke 11)
    add_test(NAME athena_pmr_string_smoke COMMAND athena_pmr_string_smoke)
    add_executable(athena_pmr_string_disabled_smoke
        tests/cases/001163_pmr_string/pmr_string_disabled_smoke.c)
    target_link_libraries(athena_pmr_string_disabled_smoke PRIVATE athena_implementation_disabled_cpp11)
    target_compile_definitions(athena_pmr_string_disabled_smoke PRIVATE ATHENA_STRING_ENABLED=0)
    athena_configure_c(athena_pmr_string_disabled_smoke)
    set_target_properties(athena_pmr_string_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_pmr_string_disabled_smoke COMMAND athena_pmr_string_disabled_smoke)
    add_executable(athena_json_sax_smoke tests/cases/001164_stream_json/json_sax_smoke.cpp)
    target_link_libraries(athena_json_sax_smoke PRIVATE athena_implementation_cpp11)
    target_compile_definitions(athena_json_sax_smoke PRIVATE ATHENA_JSON_ENABLED=1)
    athena_configure_cxx(athena_json_sax_smoke 11)
    add_test(NAME athena_json_sax_smoke COMMAND athena_json_sax_smoke)
    add_executable(athena_json_disabled_smoke
        tests/cases/001164_stream_json/json_disabled_smoke.c)
    target_link_libraries(athena_json_disabled_smoke PRIVATE athena_implementation_disabled_cpp11)
    target_compile_definitions(athena_json_disabled_smoke PRIVATE ATHENA_JSON_ENABLED=0)
    athena_configure_c(athena_json_disabled_smoke)
    set_target_properties(athena_json_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_json_disabled_smoke COMMAND athena_json_disabled_smoke)
    add_executable(athena_json_external_default_smoke
        tests/cases/001167_boost_json_adapter/boost_json_default_smoke.c)
    target_link_libraries(athena_json_external_default_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_json_external_default_smoke)
    set_target_properties(athena_json_external_default_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_json_external_default_smoke COMMAND athena_json_external_default_smoke)
    add_executable(athena_json_stream_smoke tests/cases/001165_json_stream/json_stream_smoke.cpp)
    target_link_libraries(athena_json_stream_smoke PRIVATE athena_implementation_cpp11)
    target_compile_definitions(athena_json_stream_smoke PRIVATE ATHENA_JSON_ENABLED=1 ATHENA_REALLOCATION_ENABLED=1)
    athena_configure_cxx(athena_json_stream_smoke 11)
    add_test(NAME athena_json_stream_smoke COMMAND athena_json_stream_smoke)
    add_executable(athena_json_fixed_smoke tests/cases/001165_json_stream/json_fixed_smoke.cpp)
    target_link_libraries(athena_json_fixed_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_json_fixed_smoke 11)
    add_test(NAME athena_json_fixed_smoke COMMAND athena_json_fixed_smoke)
    add_executable(athena_json_serialize_smoke
        tests/cases/001166_json_serialization/json_serialize_smoke.cpp)
    target_link_libraries(athena_json_serialize_smoke PRIVATE athena_implementation_cpp11)
    target_compile_definitions(athena_json_serialize_smoke PRIVATE ATHENA_JSON_ENABLED=1 ATHENA_REALLOCATION_ENABLED=1)
    athena_configure_cxx(athena_json_serialize_smoke 11)
    add_test(NAME athena_json_serialize_smoke COMMAND athena_json_serialize_smoke)
    set(ATHENA_SHARED_STRINGS_PACKAGE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001158_shared_strings/golden/shared-v1.athb")
    add_executable(athena_shared_strings_smoke
        tests/cases/001158_shared_strings/shared_strings_smoke.c)
    target_link_libraries(athena_shared_strings_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_shared_strings_smoke)
    set_target_properties(athena_shared_strings_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_shared_strings_smoke COMMAND athena_shared_strings_smoke
        "${ATHENA_SHARED_STRINGS_PACKAGE}")
    add_executable(athena_from_memory_fixed_smoke
        tests/cases/001159_from_memory/from_memory_smoke.c)
    target_link_libraries(athena_from_memory_fixed_smoke PRIVATE
        athena_implementation_from_memory_fixed_cpp11)
    athena_configure_c(athena_from_memory_fixed_smoke)
    set_target_properties(athena_from_memory_fixed_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_from_memory_fixed_smoke COMMAND athena_from_memory_fixed_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000047_source_to_pixel/input/index.html"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000047_source_to_pixel/input/site.css"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb")
    add_executable(athena_from_memory_disabled_smoke
        tests/cases/001159_from_memory/from_memory_disabled_smoke.c)
    target_link_libraries(athena_from_memory_disabled_smoke PRIVATE athena_implementation_disabled_cpp11)
    target_compile_definitions(athena_from_memory_disabled_smoke PRIVATE ATHENA_SOURCE_COMPILE_ENABLED=0)
    athena_configure_c(athena_from_memory_disabled_smoke)
    set_target_properties(athena_from_memory_disabled_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_from_memory_disabled_smoke COMMAND athena_from_memory_disabled_smoke)
    add_executable(athena_from_memory_smoke
        tests/cases/001159_from_memory/from_memory_smoke.c)
    target_link_libraries(athena_from_memory_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_c(athena_from_memory_smoke)
    set_target_properties(athena_from_memory_smoke PROPERTIES LINKER_LANGUAGE CXX)
    add_test(NAME athena_from_memory_smoke COMMAND athena_from_memory_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000047_source_to_pixel/input/index.html"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000047_source_to_pixel/input/site.css"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb")

    add_executable(athena_from_memory_cpp11_smoke
        tests/cases/001159_from_memory/from_memory_cpp11_consumer.cpp)
    target_link_libraries(athena_from_memory_cpp11_smoke PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_from_memory_cpp11_smoke 11)
    add_test(NAME athena_from_memory_cpp11_smoke COMMAND athena_from_memory_cpp11_smoke
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000047_source_to_pixel/input/index.html"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000047_source_to_pixel/input/site.css"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb")

    if(NOT ATHENA_CPP20_AVAILABLE)
        add_executable(athena_html10_cpp11_smoke
            tests/cases/001157_html10_draft/html10_consumer.cpp)
        target_link_libraries(athena_html10_cpp11_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html10_cpp11_smoke 11)
        add_test(NAME athena_html10_cpp11_smoke COMMAND athena_html10_cpp11_smoke
            "${ATHENA_HTML10_PACKAGE}")
        add_executable(athena_shared_strings_cpp11_smoke
            tests/cases/001158_shared_strings/shared_strings_consumer.cpp)
        target_link_libraries(athena_shared_strings_cpp11_smoke PRIVATE
            athena_implementation_cpp11)
        athena_configure_cxx(athena_shared_strings_cpp11_smoke 11)
        add_test(NAME athena_shared_strings_cpp11_smoke COMMAND
            athena_shared_strings_cpp11_smoke "${ATHENA_SHARED_STRINGS_PACKAGE}")
        add_executable(athena_zoom_cpp11_smoke
            tests/cases/000048_zoom_025/zoom_consumer.cpp)
        target_link_libraries(athena_zoom_cpp11_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_zoom_cpp11_smoke 11)
        add_test(NAME athena_zoom_cpp11_smoke
            COMMAND athena_zoom_cpp11_smoke "${ATHENA_ZOOM_PACKAGE}" 500)
        add_executable(athena_reference_image_cpp11_smoke
            tests/cases/000044_reference_image/reference_image_consumer.cpp
        )
        target_link_libraries(athena_reference_image_cpp11_smoke PRIVATE
            athena_implementation_cpp11
        )
        athena_configure_cxx(athena_reference_image_cpp11_smoke 11)
        add_test(NAME athena_reference_image_cpp11_smoke
            COMMAND athena_reference_image_cpp11_smoke
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000044_reference_image/golden/image-v1.athb"
        )

        add_executable(athena_reference_clips_cpp11_smoke
            tests/cases/000045_reference_clips/reference_clips_consumer.cpp
        )
        target_link_libraries(athena_reference_clips_cpp11_smoke PRIVATE
            athena_implementation_cpp11
        )
        athena_configure_cxx(athena_reference_clips_cpp11_smoke 11)
        add_test(NAME athena_reference_clips_cpp11_smoke
            COMMAND athena_reference_clips_cpp11_smoke
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000040_paint_frame/golden/paint-v1.athb"
        )
    endif()

    if(ATHENA_CPP20_AVAILABLE)
        add_executable(athena_html20_cpp20_smoke
            tests/cases/001160_html20_forms/html20_consumer.cpp)
        target_link_libraries(athena_html20_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html20_cpp20_smoke 20)
        add_test(NAME athena_html20_cpp20_smoke COMMAND athena_html20_cpp20_smoke
            "${ATHENA_HTML20_PACKAGE}" "${ATHENA_HTML20_FALLBACK_PACKAGE}"
            "${ATHENA_HTML20_HTML5_PACKAGE}")
        add_executable(athena_html20_bake_smoke
            tests/cases/001160_html20_forms/html20_bake_smoke.cpp)
        target_link_libraries(athena_html20_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html20_bake_smoke 20)
        add_test(NAME athena_html20_bake_smoke COMMAND athena_html20_bake_smoke
            $<TARGET_FILE:athena_bake>
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001160_html20_forms/input"
            "${ATHENA_HTML20_PACKAGE}" "${ATHENA_HTML20_FALLBACK_PACKAGE}"
            "${CMAKE_CURRENT_BINARY_DIR}/html20-bake-work")
        add_executable(athena_html32_cpp20_smoke
            tests/cases/001161_html32_tables/html32_consumer.cpp)
        target_link_libraries(athena_html32_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html32_cpp20_smoke 20)
        add_test(NAME athena_html32_cpp20_smoke COMMAND athena_html32_cpp20_smoke
            "${ATHENA_HTML32_PACKAGE}")
        add_executable(athena_html32_bake_smoke
            tests/cases/001161_html32_tables/html32_bake_smoke.cpp)
        target_link_libraries(athena_html32_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html32_bake_smoke 20)
        add_test(NAME athena_html32_bake_smoke COMMAND athena_html32_bake_smoke
            $<TARGET_FILE:athena_bake>
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001161_html32_tables/input"
            "${ATHENA_HTML32_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/html32-bake-work")
        add_executable(athena_html401_cpp20_smoke
            tests/cases/001162_html401_profiles/html401_consumer.cpp)
        target_link_libraries(athena_html401_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html401_cpp20_smoke 20)
        add_test(NAME athena_html401_cpp20_smoke COMMAND athena_html401_cpp20_smoke
            "${ATHENA_HTML401_STRICT_PACKAGE}" "${ATHENA_HTML401_TRANSITIONAL_PACKAGE}"
            "${ATHENA_HTML401_FRAMESET_PACKAGE}")
        add_executable(athena_html401_bake_smoke
            tests/cases/001162_html401_profiles/html401_bake_smoke.cpp)
        target_link_libraries(athena_html401_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html401_bake_smoke 20)
        add_test(NAME athena_html401_bake_smoke COMMAND athena_html401_bake_smoke
            $<TARGET_FILE:athena_bake>
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001162_html401_profiles/input"
            "${ATHENA_HTML401_STRICT_PACKAGE}" "${ATHENA_HTML401_TRANSITIONAL_PACKAGE}"
            "${ATHENA_HTML401_FRAMESET_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/html401-bake-work")
        add_executable(athena_xhtml_cpp20_smoke tests/cases/001168_xhtml_profiles/xhtml_consumer.cpp)
        target_link_libraries(athena_xhtml_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_xhtml_cpp20_smoke 20)
        add_test(NAME athena_xhtml_cpp20_smoke COMMAND athena_xhtml_cpp20_smoke
            "${ATHENA_XHTML_STRICT_PACKAGE}" "${ATHENA_XHTML_TRANSITIONAL_PACKAGE}"
            "${ATHENA_XHTML_FRAMESET_PACKAGE}" "${ATHENA_XHTML11_PACKAGE}")
        add_executable(athena_xhtml_bake_smoke tests/cases/001168_xhtml_profiles/xhtml_bake_smoke.cpp)
        target_link_libraries(athena_xhtml_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_xhtml_bake_smoke 20)
        add_test(NAME athena_xhtml_bake_smoke COMMAND athena_xhtml_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001168_xhtml_profiles/input"
            "${ATHENA_XHTML_STRICT_PACKAGE}" "${ATHENA_XHTML_TRANSITIONAL_PACKAGE}"
            "${ATHENA_XHTML_FRAMESET_PACKAGE}" "${ATHENA_XHTML11_PACKAGE}"
            "${CMAKE_CURRENT_BINARY_DIR}/xhtml-bake-work")
        add_executable(athena_html50_cpp20_smoke tests/cases/001169_html50_parser/html50_consumer.cpp)
        target_link_libraries(athena_html50_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_cpp20_smoke 20)
        add_test(NAME athena_html50_cpp20_smoke COMMAND athena_html50_cpp20_smoke
            "${ATHENA_HTML50_PACKAGE}" "${ATHENA_HTML50_IMPLIED_PACKAGE}"
            "${ATHENA_HTML50_RECOVERY_PACKAGE}" "${ATHENA_HTML50_TOKENS_PACKAGE}")
        add_executable(athena_html50_bake_smoke tests/cases/001169_html50_parser/html50_bake_smoke.cpp)
        target_link_libraries(athena_html50_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_bake_smoke 20)
        add_test(NAME athena_html50_bake_smoke COMMAND athena_html50_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001169_html50_parser/input"
            "${ATHENA_HTML50_PACKAGE}" "${ATHENA_HTML50_IMPLIED_PACKAGE}"
            "${ATHENA_HTML50_RECOVERY_PACKAGE}" "${ATHENA_HTML50_TOKENS_PACKAGE}"
            "${CMAKE_CURRENT_BINARY_DIR}/html50-bake-work")
        add_executable(athena_html50_forms_cpp20_smoke tests/cases/001170_html50_forms/html50_forms_consumer.cpp)
        target_link_libraries(athena_html50_forms_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_forms_cpp20_smoke 20)
        add_test(NAME athena_html50_forms_cpp20_smoke COMMAND athena_html50_forms_cpp20_smoke
            "${ATHENA_HTML50_FORMS_PACKAGE}")
        add_executable(athena_html50_forms_bake_smoke tests/cases/001170_html50_forms/html50_forms_bake_smoke.cpp)
        target_link_libraries(athena_html50_forms_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_forms_bake_smoke 20)
        add_test(NAME athena_html50_forms_bake_smoke COMMAND athena_html50_forms_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001170_html50_forms/input"
            "${ATHENA_HTML50_FORMS_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/html50-forms-bake-work")
        add_executable(athena_html50_values_cpp20_smoke tests/cases/001171_html50_input_values/html50_values_consumer.cpp)
        target_link_libraries(athena_html50_values_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_values_cpp20_smoke 20)
        add_test(NAME athena_html50_values_cpp20_smoke COMMAND athena_html50_values_cpp20_smoke
            "${ATHENA_HTML50_VALUES_PACKAGE}")
        add_executable(athena_html50_values_bake_smoke tests/cases/001171_html50_input_values/html50_values_bake_smoke.cpp)
        target_link_libraries(athena_html50_values_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_values_bake_smoke 20)
        add_test(NAME athena_html50_values_bake_smoke COMMAND athena_html50_values_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001171_html50_input_values/input"
            "${ATHENA_HTML50_VALUES_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/html50-values-bake-work")
        add_executable(athena_html51_temporal_bake_smoke
            tests/cases/001181_html51_temporal/html51_temporal_bake_smoke.cpp)
        target_link_libraries(athena_html51_temporal_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html51_temporal_bake_smoke 20)
        add_test(NAME athena_html51_temporal_bake_smoke COMMAND athena_html51_temporal_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001181_html51_temporal/input"
            "${ATHENA_HTML51_TEMPORAL_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/html51-temporal-bake-work")
        add_executable(athena_html52_delta_bake_smoke
            tests/cases/001182_html52_delta/html52_delta_bake_smoke.cpp)
        target_link_libraries(athena_html52_delta_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html52_delta_bake_smoke 20)
        add_test(NAME athena_html52_delta_bake_smoke COMMAND athena_html52_delta_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001182_html52_delta/input"
            "${ATHENA_HTML52_DELTA_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/html52-delta-bake-work")
        add_executable(athena_html53_delta_bake_smoke
            tests/cases/001183_html53_delta/html53_delta_bake_smoke.cpp)
        target_link_libraries(athena_html53_delta_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html53_delta_bake_smoke 20)
        add_test(NAME athena_html53_delta_bake_smoke COMMAND athena_html53_delta_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001183_html53_delta/input"
            "${ATHENA_HTML53_DELTA_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/html53-delta-bake-work")
        add_executable(athena_html50_constraints_cpp20_smoke tests/cases/001172_html50_constraints/html50_constraints_consumer.cpp)
        target_link_libraries(athena_html50_constraints_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_constraints_cpp20_smoke 20)
        add_test(NAME athena_html50_constraints_cpp20_smoke COMMAND athena_html50_constraints_cpp20_smoke
            "${ATHENA_HTML50_CONSTRAINTS_PACKAGE}")
        add_executable(athena_html50_constraints_bake_smoke tests/cases/001172_html50_constraints/html50_constraints_bake_smoke.cpp)
        target_link_libraries(athena_html50_constraints_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_constraints_bake_smoke 20)
        add_test(NAME athena_html50_constraints_bake_smoke COMMAND athena_html50_constraints_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001172_html50_constraints/input"
            "${ATHENA_HTML50_CONSTRAINTS_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/html50-constraints-bake-work")
        add_executable(athena_html50_pattern_cpp20_smoke tests/cases/001173_html50_pattern/html50_pattern_consumer.cpp)
        target_link_libraries(athena_html50_pattern_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_pattern_cpp20_smoke 20)
        add_test(NAME athena_html50_pattern_cpp20_smoke COMMAND athena_html50_pattern_cpp20_smoke
            "${ATHENA_HTML50_PATTERN_PACKAGE}")
        add_executable(athena_html50_pattern_bake_smoke tests/cases/001173_html50_pattern/html50_pattern_bake_smoke.cpp)
        target_link_libraries(athena_html50_pattern_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_pattern_bake_smoke 20)
        add_test(NAME athena_html50_pattern_bake_smoke COMMAND athena_html50_pattern_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001173_html50_pattern/input"
            "${ATHENA_HTML50_PATTERN_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/html50-pattern-bake-work")
        add_executable(athena_html50_activated_cpp20_smoke tests/cases/001174_html50_activated_forms/html50_activated_consumer.cpp)
        target_link_libraries(athena_html50_activated_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_activated_cpp20_smoke 20)
        add_test(NAME athena_html50_activated_cpp20_smoke COMMAND athena_html50_activated_cpp20_smoke
            "${ATHENA_HTML50_ACTIVATED_PACKAGE}")
        add_executable(athena_html50_activated_bake_smoke tests/cases/001174_html50_activated_forms/html50_activated_bake_smoke.cpp)
        target_link_libraries(athena_html50_activated_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_activated_bake_smoke 20)
        add_test(NAME athena_html50_activated_bake_smoke COMMAND athena_html50_activated_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001174_html50_activated_forms/input"
            "${ATHENA_HTML50_ACTIVATED_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/html50-activated-bake-work")
        add_executable(athena_html50_snapshot_cpp20_smoke tests/cases/001175_html50_form_snapshots/html50_snapshot_consumer.cpp)
        target_link_libraries(athena_html50_snapshot_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_snapshot_cpp20_smoke 20)
        add_test(NAME athena_html50_snapshot_cpp20_smoke COMMAND athena_html50_snapshot_cpp20_smoke
            "${ATHENA_HTML50_SNAPSHOT_PACKAGE}")
        add_executable(athena_html50_snapshot_bake_smoke tests/cases/001175_html50_form_snapshots/html50_snapshot_bake_smoke.cpp)
        target_link_libraries(athena_html50_snapshot_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_snapshot_bake_smoke 20)
        add_test(NAME athena_html50_snapshot_bake_smoke COMMAND athena_html50_snapshot_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001175_html50_form_snapshots/input"
            "${ATHENA_HTML50_SNAPSHOT_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/html50-snapshot-bake-work")
        add_executable(athena_html50_controls_cpp20_smoke tests/cases/001176_html50_controls/html50_controls_consumer.cpp)
        target_link_libraries(athena_html50_controls_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_controls_cpp20_smoke 20)
        add_test(NAME athena_html50_controls_cpp20_smoke COMMAND athena_html50_controls_cpp20_smoke
            "${ATHENA_HTML50_CONTROLS_PACKAGE}" "${ATHENA_HTML50_ACTIVATED_PACKAGE}")
        add_executable(athena_html50_controls_bake_smoke tests/cases/001176_html50_controls/html50_controls_bake_smoke.cpp)
        target_link_libraries(athena_html50_controls_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_controls_bake_smoke 20)
        add_test(NAME athena_html50_controls_bake_smoke COMMAND athena_html50_controls_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001176_html50_controls/input"
            "${ATHENA_HTML50_CONTROLS_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/html50-controls-bake-work")
        add_executable(athena_html50_media_cpp20_smoke tests/cases/001177_html50_media/html50_media_consumer.cpp)
        target_link_libraries(athena_html50_media_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_media_cpp20_smoke 20)
        add_test(NAME athena_html50_media_cpp20_smoke COMMAND athena_html50_media_cpp20_smoke
            "${ATHENA_HTML50_MEDIA_PACKAGE}" "${ATHENA_HTML50_ACTIVATED_PACKAGE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001177_html50_media/input")
        add_executable(athena_html50_media_bake_smoke tests/cases/001177_html50_media/html50_media_bake_smoke.cpp)
        target_link_libraries(athena_html50_media_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html50_media_bake_smoke 20)
        add_test(NAME athena_html50_media_bake_smoke COMMAND athena_html50_media_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001177_html50_media/input"
            "${ATHENA_HTML50_MEDIA_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/html50-media-bake-work")
        find_package(Python3 COMPONENTS Interpreter REQUIRED)
        add_test(NAME athena_html50_tokenizer_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/html50_tokenizer_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --check)
        add_test(NAME athena_html50_adoption_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/html50_adoption_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --check)
        add_test(NAME athena_html50_fragment_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/html50_fragment_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --check)
        add_test(NAME athena_html50_tree_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/html50_tree_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --check)
        add_test(NAME athena_html50_entity_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/html50_entity_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --check)
        add_test(NAME athena_doctype_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/html50_doctype_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --check)
        add_test(NAME athena_css1_font_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_font_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --check)
        add_test(NAME athena_css1_color_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_color_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_color_smoke> --check)
        add_test(NAME athena_css1_background_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_background_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_background_smoke> --check)
        add_test(NAME athena_css1_position_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_position_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_position_smoke> --check)
        add_test(NAME athena_css1_shorthand_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_shorthand_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_shorthand_smoke> --check)
        add_test(NAME athena_css1_spacing_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_spacing_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_spacing_smoke> --check)
        add_test(NAME athena_css1_decoration_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_decoration_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_decoration_smoke> --check)
        add_test(NAME athena_css1_transform_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_transform_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_transform_smoke> --check)
        add_test(NAME athena_css1_align_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_align_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_align_smoke> --check)
        add_test(NAME athena_css1_indent_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_indent_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_indent_smoke> --check)
        add_test(NAME athena_css1_vertical_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_vertical_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_vertical_smoke> --check)
        add_test(NAME athena_css1_margin_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_margin_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_margin_smoke> --check)
        add_test(NAME athena_css1_padding_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_padding_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_padding_smoke> --check)
        add_test(NAME athena_css1_border_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_border_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_border_smoke> --check)
        add_test(NAME athena_css1_border_color_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_border_color_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_border_color_smoke> --check)
        add_test(NAME athena_css1_border_style_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_border_style_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_border_style_smoke> --check)
        add_test(NAME athena_css1_border_shorthand_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_border_shorthand_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_border_shorthand_smoke> --check)
        add_test(NAME athena_css1_display_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_display_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_display_smoke> --check)
        add_test(NAME athena_css1_float_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_float_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_float_smoke> --check)
        add_test(NAME athena_css1_list_style_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_list_style_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_list_style_smoke> --check)
        add_test(NAME athena_css1_box_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_box_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_box_smoke> --check)
        add_test(NAME athena_css1_cascade_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_cascade_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_cascade_smoke> --check)
        add_test(NAME athena_css1_pseudo_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_pseudo_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css1_pseudo_smoke> --check)
        add_test(NAME athena_css1_acceptance_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css1_acceptance_evidence.py" --check)
        add_test(NAME athena_css2_selectors_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css2_selectors_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css2_selectors_smoke> --check)
        add_test(NAME athena_css2_origins_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css2_origins_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css2_origins_smoke> --check)
        add_test(NAME athena_css2_text_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css2_text_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css2_text_smoke> --check)
        add_test(NAME athena_css2_position_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css2_position_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css2_position_smoke> --check)
        add_test(NAME athena_css2_sizing_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css2_sizing_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css2_sizing_smoke> --check)
        add_test(NAME athena_css2_tables_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css2_tables_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css2_tables_smoke> --check)
        add_test(NAME athena_css2_content_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css2_content_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css2_content_smoke> --check)
        add_test(NAME athena_css2_outline_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css2_outline_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css2_outline_smoke> --check)
        add_test(NAME athena_css2_pages_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css2_pages_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css2_pages_smoke> --check)
        add_test(NAME athena_css2_aural_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css2_aural_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css2_aural_smoke> --check)
        add_test(NAME athena_css2_acceptance_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css2_acceptance_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css2_acceptance_smoke> --check)
        add_test(NAME athena_css21_delta_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css21_delta_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css21_delta_smoke> --check)
        add_test(NAME athena_css21_list_font_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css21_list_font_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css21_list_font_smoke> --check)
        add_test(NAME athena_css21_table_content_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css21_table_content_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css21_table_content_smoke> --check)
        add_test(NAME athena_css21_acceptance_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css21_acceptance_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --check)
        add_test(NAME athena_css_syntax3_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css_syntax3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css_syntax3_smoke> --check)
        add_test(NAME athena_css_values3_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css_values3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css_values3_smoke> --check)
        add_test(NAME athena_css_namespaces3_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css_namespaces3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css_namespaces3_smoke> --check)
        add_test(NAME athena_css_grammar3_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css_grammar3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css_grammar3_smoke> --check)
        add_test(NAME athena_css3_cascade_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css3_cascade_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_cascade_smoke> --check)
        add_test(NAME athena_selectors3_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/selectors3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_selectors3_smoke> --check)
        add_test(NAME athena_conditional3_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/conditional3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_conditional3_smoke> --check)
        add_test(NAME athena_css3_acceptance_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css3_acceptance_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_acceptance_smoke>
            --cascade-disabled $<TARGET_FILE:athena_css3_cascade_disabled_smoke>
            --selectors-disabled $<TARGET_FILE:athena_selectors3_disabled_smoke>
            --conditional-disabled $<TARGET_FILE:athena_conditional3_disabled_smoke> --check)
        add_test(NAME athena_css3_color_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/css3_color_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_color_smoke> --check)
        add_test(NAME athena_css3_background_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/background3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_background_smoke>
            --clip-smoke $<TARGET_FILE:athena_css3_background_clip_smoke> --check)
        add_test(NAME athena_css3_borders_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/border3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_borders_smoke>
            --upstream-smoke $<TARGET_FILE:athena_css3_borders_upstream_smoke>
            --acceptance-smoke $<TARGET_FILE:athena_css3_visual_acceptance_smoke> --check)
        add_test(NAME athena_css3_fonts_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/font3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_fonts_smoke>
            --upstream-smoke $<TARGET_FILE:athena_css3_fonts_upstream_smoke> --check)
        add_test(NAME athena_css3_text_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/text3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_text_smoke>
            --upstream-smoke $<TARGET_FILE:athena_css3_text_upstream_smoke> --check)
        add_test(NAME athena_css3_text_decor_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/decor3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_text_decor_smoke>
            --upstream-smoke $<TARGET_FILE:athena_css3_text_decor_upstream_smoke> --check)
        add_test(NAME athena_css3_box_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/box3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_box_smoke>
            --upstream-smoke $<TARGET_FILE:athena_css3_box_upstream_smoke> --check)
        add_test(NAME athena_css3_sizing_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/sizing3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_sizing_smoke>
            --upstream-smoke $<TARGET_FILE:athena_css3_sizing_upstream_smoke> --check)
        add_test(NAME athena_css3_display_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/display3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_display_smoke>
            --upstream-smoke $<TARGET_FILE:athena_css3_display_upstream_smoke> --check)
        add_test(NAME athena_css3_inline_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/inline3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_inline_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_inline_pixel_smoke>
            --upstream-smoke $<TARGET_FILE:athena_css3_inline_upstream_smoke> --check)
        add_test(NAME athena_css3_position_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/position3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_position_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_position_pixel_smoke>
            --upstream-smoke $<TARGET_FILE:athena_css3_position_upstream_smoke> --check)
        add_test(NAME athena_css3_overflow_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/overflow3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --package-smoke $<TARGET_FILE:athena_css3_overflow_package_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_overflow_pixel_smoke>
            --upstream-smoke $<TARGET_FILE:athena_css3_overflow_upstream_smoke> --check)
        add_test(NAME athena_css3_fragmentation_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/fragmentation3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --package-smoke $<TARGET_FILE:athena_css3_fragmentation_package_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_fragmentation_pixel_smoke>
            --upstream-smoke $<TARGET_FILE:athena_css3_fragmentation_upstream_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_fragmentation_d3d11_smoke> --check)
        add_test(NAME athena_css3_lists_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/lists3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_lists_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_lists_pixel_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_lists_d3d11_smoke> --check)
        add_test(NAME athena_css3_content_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/content3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_content_smoke>
            --disabled-smoke $<TARGET_FILE:athena_css3_content_disabled_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_content_pixel_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_content_d3d11_smoke> --check)
        add_test(NAME athena_css3_table_display_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/table_display_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_table_display_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_table_display_pixel_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_table_display_d3d11_smoke>
            --display-disabled-smoke $<TARGET_FILE:athena_css3_display_disabled_smoke>
            --table-disabled-smoke $<TARGET_FILE:athena_css2_tables_disabled_smoke> --check)
        add_test(NAME athena_css3_writing_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/writing3_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_writing_smoke>
            --disabled-smoke $<TARGET_FILE:athena_css3_writing_disabled_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_writing_pixel_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_writing_d3d11_smoke> --check)
        add_test(NAME athena_css3_ruby_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/ruby1_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_ruby_smoke>
            --disabled-smoke $<TARGET_FILE:athena_css3_ruby_disabled_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_ruby_pixel_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_ruby_d3d11_smoke> --check)
        add_test(NAME athena_css3_logical_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/logical1_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_logical_smoke>
            --disabled-smoke $<TARGET_FILE:athena_css3_logical_disabled_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_logical_pixel_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_logical_d3d11_smoke> --check)
        add_test(NAME athena_css3_logical_edges_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/logical1_edges_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_logical_edges_smoke>
            --disabled-smoke $<TARGET_FILE:athena_css3_logical_edges_disabled_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_logical_edges_pixel_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_logical_edges_d3d11_smoke> --check)
        add_test(NAME athena_css3_logical_borders_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/logical1_borders_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_logical_borders_smoke>
            --disabled-smoke $<TARGET_FILE:athena_css3_logical_borders_disabled_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_logical_borders_pixel_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_logical_borders_d3d11_smoke> --check)
        add_test(NAME athena_css3_logical_radius_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/logical1_radius_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_logical_radius_smoke>
            --disabled-smoke $<TARGET_FILE:athena_css3_logical_radius_disabled_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_logical_radius_pixel_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_logical_radius_d3d11_smoke> --check)
        add_test(NAME athena_css3_logical_keywords_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/logical1_keywords_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_logical_keywords_smoke>
            --disabled-smoke $<TARGET_FILE:athena_css3_logical_keywords_disabled_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_logical_keywords_pixel_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_logical_keywords_d3d11_smoke> --check)
        add_test(NAME athena_css3_flexbox_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flexbox_smoke>
            --disabled-smoke $<TARGET_FILE:athena_css3_flexbox_disabled_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_flexbox_pixel_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flexbox_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_items_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_items_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_items_smoke>
            --disabled-smoke $<TARGET_FILE:athena_css3_flex_items_disabled_smoke>
            --pixel-smoke $<TARGET_FILE:athena_css3_flex_items_pixel_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_items_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_intrinsic_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_intrinsic_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_intrinsic_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_intrinsic_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_writing_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_writing_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_writing_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_writing_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_min_size_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_min_size_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_min_size_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_min_size_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_margins_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_margins_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_margins_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_margins_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_vertical_margins_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_vertical_margins_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_vertical_margins_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_vertical_margins_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_anonymous_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_anonymous_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_anonymous_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_anonymous_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_baselines_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_baselines_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_baselines_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_baselines_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_static_position_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_static_position_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_static_position_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_static_position_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_scroll_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_scroll_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_scroll_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_scroll_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_content_basis_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_content_basis_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_content_basis_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_content_basis_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_column_content_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_column_content_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_column_content_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_column_content_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_nested_content_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_nested_content_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_nested_content_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_nested_content_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_inline_sequence_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_inline_sequence_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_inline_sequence_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_inline_sequence_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_vertical_intrinsic_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_vertical_intrinsic_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_vertical_intrinsic_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_vertical_intrinsic_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_vertical_static_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_vertical_static_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_vertical_static_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_vertical_static_d3d11_smoke> --check)
        add_test(NAME athena_css3_flex_deep_inline_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/flexbox1_deep_inline_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_flex_deep_inline_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_flex_deep_inline_d3d11_smoke> --check)
        add_test(NAME athena_css3_grid_explicit_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/grid1_explicit_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_grid_explicit_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_grid_explicit_d3d11_smoke> --check)
        add_test(NAME athena_css3_grid_spanning_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/grid1_spanning_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_grid_spanning_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_grid_spanning_d3d11_smoke> --check)
        add_test(NAME athena_css3_grid_named_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/grid1_named_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_grid_named_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_grid_named_d3d11_smoke> --check)
        add_test(NAME athena_css3_grid_implicit_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/grid1_implicit_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_grid_implicit_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_grid_implicit_d3d11_smoke> --check)
        add_test(NAME athena_css3_grid_order_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/grid1_order_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_grid_order_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_grid_order_d3d11_smoke> --check)
        add_test(NAME athena_css3_grid_fraction_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/grid1_fraction_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_grid_fraction_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_grid_fraction_d3d11_smoke> --check)
        add_test(NAME athena_css3_grid_repeat_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/grid1_repeat_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_grid_repeat_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_grid_repeat_d3d11_smoke> --check)
        add_test(NAME athena_css3_grid_intrinsic_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/grid1_intrinsic_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_grid_intrinsic_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_grid_intrinsic_d3d11_smoke> --check)
        add_test(NAME athena_css3_grid_alignment_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/grid1_alignment_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_grid_alignment_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_grid_alignment_d3d11_smoke> --check)
        add_test(NAME athena_css3_grid_auto_margins_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/grid1_auto_margins_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_grid_auto_margins_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_grid_auto_margins_d3d11_smoke> --check)
        add_test(NAME athena_css3_grid_baselines_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/grid1_baselines_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_grid_baselines_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_grid_baselines_d3d11_smoke> --check)
        add_test(NAME athena_css3_grid_writing_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/grid1_writing_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_grid_writing_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_grid_writing_d3d11_smoke> --check)
        add_test(NAME athena_css3_grid_acceptance_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/grid1_acceptance_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_grid_acceptance_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_grid_acceptance_d3d11_smoke> --check)
        add_test(NAME athena_css3_grid_upstream_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/grid1_upstream_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_grid_upstream_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_grid_upstream_d3d11_smoke> --check)
        add_test(NAME athena_css3_grid_vertical_baseline_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/grid1_vertical_baseline_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_css3_grid_vertical_baseline_smoke>
            --d3d-smoke $<TARGET_FILE:athena_css3_grid_vertical_baseline_d3d11_smoke> --check)
        add_test(NAME athena_transform_translate_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/transform2d_translate_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_transform_translate_smoke>
            --disabled-smoke $<TARGET_FILE:athena_transform_translate_disabled_smoke>
            --d3d-smoke $<TARGET_FILE:athena_transform_translate_d3d11_smoke> --check)
        add_test(NAME athena_transform_scale_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/transform2d_scale_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_transform_scale_smoke>
            --d3d-smoke $<TARGET_FILE:athena_transform_scale_d3d11_smoke> --check)
        add_test(NAME athena_transform_matrix_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/transform2d_matrix_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_transform_matrix_smoke>
            --d3d-smoke $<TARGET_FILE:athena_transform_matrix_d3d11_smoke> --check)
        add_test(NAME athena_animations_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/animations1_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_animations_smoke>
            --disabled-smoke $<TARGET_FILE:athena_animations_disabled_smoke>
            --d3d-smoke $<TARGET_FILE:athena_animations_d3d11_smoke> --check)
        add_test(NAME athena_transitions_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/transitions1_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_transitions_smoke>
            --disabled-smoke $<TARGET_FILE:athena_transitions_disabled_smoke>
            --no-animations-smoke $<TARGET_FILE:athena_transitions_no_animations_smoke>
            --d3d-smoke $<TARGET_FILE:athena_transitions_d3d11_smoke> --check)
        add_test(NAME athena_damage_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/damage_evidence.py"
            --smoke $<TARGET_FILE:athena_damage_smoke>
            --disabled-smoke $<TARGET_FILE:athena_damage_disabled_smoke>
            --d3d-smoke $<TARGET_FILE:athena_damage_d3d11_smoke>
            --threads-smoke $<TARGET_FILE:athena_damage_threads_smoke> --check)
        add_test(NAME athena_media_queries_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/media_queries_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_media_queries_smoke>
            --disabled-smoke $<TARGET_FILE:athena_media_queries_disabled_smoke>
            --variants-smoke $<TARGET_FILE:athena_media_variants_smoke>
            --variants-d3d-smoke $<TARGET_FILE:athena_media_variants_d3d11_smoke>
            --d3d-smoke $<TARGET_FILE:athena_media_queries_d3d11_smoke> --check)
        add_test(NAME athena_variables_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/variables1_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_variables_smoke>
            --disabled-smoke $<TARGET_FILE:athena_variables_disabled_smoke>
            --d3d-smoke $<TARGET_FILE:athena_variables_d3d11_smoke> --check)
        add_test(NAME athena_containment_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/containment_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_containment_smoke>
            --disabled-smoke $<TARGET_FILE:athena_containment_disabled_smoke>
            --d3d-smoke $<TARGET_FILE:athena_containment_d3d11_smoke> --check)
        add_test(NAME athena_willchange_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/willchange_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_willchange_smoke>
            --disabled-smoke $<TARGET_FILE:athena_willchange_disabled_smoke>
            --d3d-smoke $<TARGET_FILE:athena_willchange_d3d11_smoke> --check)
        add_test(NAME athena_multicol_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/multicol_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_multicol_smoke>
            --disabled-smoke $<TARGET_FILE:athena_multicol_disabled_smoke>
            --d3d-smoke $<TARGET_FILE:athena_multicol_d3d11_smoke> --check)
        add_test(NAME athena_multicol_balance_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/multicol_balance_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_multicol_balance_smoke>
            --disabled-smoke $<TARGET_FILE:athena_multicol_disabled_smoke>
            --d3d-smoke $<TARGET_FILE:athena_multicol_balance_d3d11_smoke> --check)
        add_test(NAME athena_multicol_rules_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/multicol_rules_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_multicol_rules_smoke>
            --disabled-smoke $<TARGET_FILE:athena_multicol_rules_disabled_smoke>
            --d3d-smoke $<TARGET_FILE:athena_multicol_rules_d3d11_smoke> --check)
        add_test(NAME athena_regions_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/regions_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_regions_smoke>
            --disabled-smoke $<TARGET_FILE:athena_regions_disabled_smoke>
            --d3d-smoke $<TARGET_FILE:athena_regions_d3d11_smoke> --check)
        add_test(NAME athena_shapes_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/shapes_evidence.py"
            --bake $<TARGET_FILE:athena_bake> --smoke $<TARGET_FILE:athena_shapes_smoke>
            --disabled-smoke $<TARGET_FILE:athena_shapes_disabled_smoke>
            --d3d-smoke $<TARGET_FILE:athena_shapes_d3d11_smoke> --check)
        add_test(NAME athena_html51_temporal_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/html51_temporal_evidence.py" --check)
        add_test(NAME athena_html52_delta_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/html52_delta_evidence.py" --check)
        add_test(NAME athena_html53_delta_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/html53_delta_evidence.py" --check)
        add_test(NAME athena_dom_mutation_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/dom_mutation_evidence.py" --check)
        add_test(NAME athena_comment_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/comment_evidence.py" --check)
        add_test(NAME athena_document_corpus COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/document_evidence.py" --check)
        add_executable(athena_document_bake_smoke
            tests/cases/001187_html50_document_nodes/document_bake_smoke.cpp)
        target_link_libraries(athena_document_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_document_bake_smoke 20)
        add_test(NAME athena_document_bake_smoke COMMAND athena_document_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001186_html50_tree/input"
            "${ATHENA_DOCUMENT_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/document-bake-work")
        add_executable(athena_comment_bake_smoke
            tests/cases/001185_html50_comments/comment_bake_smoke.cpp)
        target_link_libraries(athena_comment_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_comment_bake_smoke 20)
        add_test(NAME athena_comment_bake_smoke COMMAND athena_comment_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001185_html50_comments/input"
            "${ATHENA_COMMENT_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/comment-bake-work")
        add_executable(athena_dom_mutation_bake_smoke
            tests/cases/001184_dom_mutations/dom_mutation_bake_smoke.cpp)
        target_link_libraries(athena_dom_mutation_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_dom_mutation_bake_smoke 20)
        add_test(NAME athena_dom_mutation_bake_smoke COMMAND athena_dom_mutation_bake_smoke
            $<TARGET_FILE:athena_bake> "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001184_dom_mutations/input"
            "${ATHENA_DOM_MUTATION_PACKAGE}" "${CMAKE_CURRENT_BINARY_DIR}/dom-mutation-bake-work")
        add_executable(athena_pmr_string_cpp20_smoke
            tests/cases/001163_pmr_string/pmr_string_smoke.cpp)
        target_link_libraries(athena_pmr_string_cpp20_smoke PRIVATE athena_implementation_cpp11)
        target_compile_definitions(athena_pmr_string_cpp20_smoke PRIVATE ATHENA_STRING_ENABLED=1 ATHENA_REALLOCATION_ENABLED=1)
        athena_configure_cxx(athena_pmr_string_cpp20_smoke 20)
        add_test(NAME athena_pmr_string_cpp20_smoke COMMAND athena_pmr_string_cpp20_smoke)
        add_executable(athena_json_sax_cpp20_smoke
            tests/cases/001164_stream_json/json_sax_smoke.cpp)
        target_link_libraries(athena_json_sax_cpp20_smoke PRIVATE athena_implementation_cpp11)
        target_compile_definitions(athena_json_sax_cpp20_smoke PRIVATE ATHENA_JSON_ENABLED=1)
        athena_configure_cxx(athena_json_sax_cpp20_smoke 20)
        add_test(NAME athena_json_sax_cpp20_smoke COMMAND athena_json_sax_cpp20_smoke)
        add_executable(athena_json_stream_cpp20_smoke
            tests/cases/001165_json_stream/json_stream_smoke.cpp)
        target_link_libraries(athena_json_stream_cpp20_smoke PRIVATE athena_implementation_cpp11)
        target_compile_definitions(athena_json_stream_cpp20_smoke PRIVATE ATHENA_JSON_ENABLED=1 ATHENA_REALLOCATION_ENABLED=1)
        athena_configure_cxx(athena_json_stream_cpp20_smoke 20)
        add_test(NAME athena_json_stream_cpp20_smoke COMMAND athena_json_stream_cpp20_smoke)
        add_executable(athena_json_serialize_cpp20_smoke
            tests/cases/001166_json_serialization/json_serialize_smoke.cpp)
        target_link_libraries(athena_json_serialize_cpp20_smoke PRIVATE athena_implementation_cpp11)
        target_compile_definitions(athena_json_serialize_cpp20_smoke PRIVATE ATHENA_JSON_ENABLED=1 ATHENA_REALLOCATION_ENABLED=1)
        athena_configure_cxx(athena_json_serialize_cpp20_smoke 20)
        add_test(NAME athena_json_serialize_cpp20_smoke COMMAND athena_json_serialize_cpp20_smoke)
        add_executable(athena_from_memory_fixed_cpp20_smoke
            tests/cases/001159_from_memory/from_memory_consumer.cpp)
        target_link_libraries(athena_from_memory_fixed_cpp20_smoke PRIVATE
            athena_implementation_from_memory_fixed_cpp11)
        athena_configure_cxx(athena_from_memory_fixed_cpp20_smoke 20)
        add_test(NAME athena_from_memory_fixed_cpp20_smoke COMMAND athena_from_memory_fixed_cpp20_smoke)
        add_executable(athena_from_memory_cpp20_smoke
            tests/cases/001159_from_memory/from_memory_consumer.cpp)
        target_link_libraries(athena_from_memory_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_from_memory_cpp20_smoke 20)
        add_test(NAME athena_from_memory_cpp20_smoke COMMAND athena_from_memory_cpp20_smoke)
        add_executable(athena_html10_cpp20_smoke
            tests/cases/001157_html10_draft/html10_consumer.cpp)
        target_link_libraries(athena_html10_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html10_cpp20_smoke 20)
        add_test(NAME athena_html10_cpp20_smoke COMMAND athena_html10_cpp20_smoke
            "${ATHENA_HTML10_PACKAGE}")
        add_executable(athena_html10_bake_smoke
            tests/cases/001157_html10_draft/html10_bake_smoke.cpp)
        target_link_libraries(athena_html10_bake_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_html10_bake_smoke 20)
        add_test(NAME athena_html10_bake_smoke COMMAND athena_html10_bake_smoke
            $<TARGET_FILE:athena_bake>
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001157_html10_draft/input"
            "${ATHENA_HTML10_PACKAGE}"
            "${CMAKE_CURRENT_BINARY_DIR}/html10-bake-work")
        add_executable(athena_shared_strings_cpp20_smoke
            tests/cases/001158_shared_strings/shared_strings_consumer.cpp)
        target_link_libraries(athena_shared_strings_cpp20_smoke PRIVATE
            athena_implementation_cpp11)
        athena_configure_cxx(athena_shared_strings_cpp20_smoke 20)
        add_test(NAME athena_shared_strings_cpp20_smoke COMMAND
            athena_shared_strings_cpp20_smoke "${ATHENA_SHARED_STRINGS_PACKAGE}")
        add_executable(athena_shared_strings_bake_smoke
            tests/cases/001158_shared_strings/shared_strings_bake_smoke.cpp)
        target_link_libraries(athena_shared_strings_bake_smoke PRIVATE
            athena_implementation_cpp11)
        athena_configure_cxx(athena_shared_strings_bake_smoke 20)
        add_test(NAME athena_shared_strings_bake_smoke COMMAND
            athena_shared_strings_bake_smoke $<TARGET_FILE:athena_bake>
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/001158_shared_strings/input"
            "${ATHENA_SHARED_STRINGS_PACKAGE}"
            "${CMAKE_CURRENT_BINARY_DIR}/shared-strings-bake-work")
        add_library(athena_implementation_cpp20 STATIC
            tests/support/implementation_cpp20.cpp
        )
        target_link_libraries(athena_implementation_cpp20 PUBLIC athena)
        athena_configure_cxx(athena_implementation_cpp20 20)

        add_executable(athena_cpp20_smoke tests/cases/000003_cpp20_cpp11_interop/cpp20_consumer.cpp)
        target_link_libraries(athena_cpp20_smoke PRIVATE
            athena_implementation_cpp11
        )
        athena_configure_cxx(athena_cpp20_smoke 20)

        add_executable(athena_cpp20_single_smoke tests/cases/000003_cpp20_cpp11_interop/cpp20_consumer.cpp)
        target_link_libraries(athena_cpp20_single_smoke PRIVATE
            athena_implementation_cpp20
        )
        athena_configure_cxx(athena_cpp20_single_smoke 20)

        add_test(NAME athena_cpp20_smoke COMMAND athena_cpp20_smoke)
        add_test(NAME athena_cpp20_single_smoke COMMAND athena_cpp20_single_smoke)

        add_executable(athena_reference_offscreen_cpp20_smoke
            tests/cases/000042_reference_offscreen/reference_offscreen_consumer.cpp
        )
        target_link_libraries(athena_reference_offscreen_cpp20_smoke PRIVATE
            athena_implementation_cpp11
        )
        athena_configure_cxx(athena_reference_offscreen_cpp20_smoke 20)
        add_test(NAME athena_reference_offscreen_cpp20_smoke
            COMMAND athena_reference_offscreen_cpp20_smoke
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000040_paint_frame/golden/paint-v1.athb"
        )

        add_executable(athena_reference_text_cpp20_smoke
            tests/cases/000043_reference_text/reference_text_consumer.cpp
        )
        target_link_libraries(athena_reference_text_cpp20_smoke PRIVATE
            athena_implementation_cpp11
        )
        athena_configure_cxx(athena_reference_text_cpp20_smoke 20)
        add_test(NAME athena_reference_text_cpp20_smoke
            COMMAND athena_reference_text_cpp20_smoke
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000043_reference_text/golden/text-v1.athb"
        )

        add_executable(athena_reference_image_cpp20_smoke
            tests/cases/000044_reference_image/reference_image_consumer.cpp
        )
        target_link_libraries(athena_reference_image_cpp20_smoke PRIVATE
            athena_implementation_cpp11
        )
        athena_configure_cxx(athena_reference_image_cpp20_smoke 20)
        add_test(NAME athena_reference_image_cpp20_smoke
            COMMAND athena_reference_image_cpp20_smoke
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000044_reference_image/golden/image-v1.athb"
        )

        add_executable(athena_d3d11_offscreen_cpp20_smoke
            tests/cases/000046_d3d11_offscreen/d3d11_offscreen_consumer.cpp
        )
        target_link_libraries(athena_d3d11_offscreen_cpp20_smoke PRIVATE
            athena_implementation_cpp11
        )
        athena_configure_cxx(athena_d3d11_offscreen_cpp20_smoke 20)
        add_test(NAME athena_d3d11_offscreen_cpp20_smoke
            COMMAND athena_d3d11_offscreen_cpp20_smoke
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000040_paint_frame/golden/paint-v1.athb"
        )

        add_executable(athena_source_to_pixel_cpp20_smoke
            tests/cases/000047_source_to_pixel/source_to_pixel_consumer.cpp
        )
        target_link_libraries(athena_source_to_pixel_cpp20_smoke PRIVATE
            athena_implementation_cpp11
        )
        athena_configure_cxx(athena_source_to_pixel_cpp20_smoke 20)
        add_test(NAME athena_source_to_pixel_cpp20_smoke
            COMMAND athena_source_to_pixel_cpp20_smoke
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb"
        )

        add_executable(athena_zoom_cpp20_smoke
            tests/cases/000048_zoom_025/zoom_consumer.cpp)
        target_link_libraries(athena_zoom_cpp20_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_zoom_cpp20_smoke 20)
        add_test(NAME athena_zoom_cpp20_smoke
            COMMAND athena_zoom_cpp20_smoke "${ATHENA_ZOOM_PACKAGE}" 500)
        add_executable(athena_zoom_controls_smoke
            tests/cases/000060_zoom_controls/zoom_controls_smoke.cpp)
        target_link_libraries(athena_zoom_controls_smoke PRIVATE athena_implementation_cpp11)
        athena_configure_cxx(athena_zoom_controls_smoke 20)
        add_test(NAME athena_zoom_controls_smoke COMMAND athena_zoom_controls_smoke)

        if(ATHENA_BUILD_TOOLS)
            add_executable(athena_source_to_pixel_bake_smoke
                tests/cases/000047_source_to_pixel/source_to_pixel_bake_smoke.cpp
            )
            target_link_libraries(athena_source_to_pixel_bake_smoke PRIVATE
                athena_implementation_cpp11
            )
            athena_configure_cxx(athena_source_to_pixel_bake_smoke 20)
            add_test(NAME athena_source_to_pixel_bake_smoke
                COMMAND athena_source_to_pixel_bake_smoke
                    $<TARGET_FILE:athena_bake>
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000047_source_to_pixel/input"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb"
                    "${CMAKE_CURRENT_BINARY_DIR}/source-to-pixel-bake-work"
            )

            add_executable(athena_reference_image_bake_smoke
                tests/cases/000044_reference_image/reference_image_bake_smoke.cpp
            )
            target_link_libraries(athena_reference_image_bake_smoke PRIVATE
                athena_implementation_cpp11
            )
            athena_configure_cxx(athena_reference_image_bake_smoke 20)
            add_test(NAME athena_reference_image_bake_smoke
                COMMAND athena_reference_image_bake_smoke
                    $<TARGET_FILE:athena_bake>
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000044_reference_image/input"
                    "${CMAKE_CURRENT_BINARY_DIR}/reference-image-bake-work"
            )

            add_executable(athena_zoom_bake_smoke
                tests/cases/000048_zoom_025/zoom_bake_smoke.cpp)
            target_link_libraries(athena_zoom_bake_smoke PRIVATE athena_implementation_cpp11)
            athena_configure_cxx(athena_zoom_bake_smoke 20)
            add_test(NAME athena_zoom_bake_smoke
                COMMAND athena_zoom_bake_smoke $<TARGET_FILE:athena_bake>
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000048_zoom_025/input"
                    "${ATHENA_ZOOM_PACKAGE}"
                    "${CMAKE_CURRENT_BINARY_DIR}/zoom-bake-work")

            add_executable(athena_bake_cli_smoke
                tests/cases/000026_bake_cli/bake_cli_smoke.cpp
            )
            target_link_libraries(athena_bake_cli_smoke PRIVATE
                athena_implementation_cpp11
            )
            athena_configure_cxx(athena_bake_cli_smoke 20)
            add_test(NAME athena_bake_cli_smoke
                COMMAND athena_bake_cli_smoke
                    $<TARGET_FILE:athena_bake>
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000026_bake_cli/input"
                    "${CMAKE_CURRENT_BINARY_DIR}/bake-cli-work"
            )

            add_executable(athena_multi_document_cli_smoke
                tests/cases/000028_multi_document_cli/multi_document_cli_smoke.cpp
            )
            target_link_libraries(athena_multi_document_cli_smoke PRIVATE
                athena_implementation_cpp11
            )
            athena_configure_cxx(athena_multi_document_cli_smoke 20)
            add_test(NAME athena_multi_document_cli_smoke
                COMMAND athena_multi_document_cli_smoke
                    $<TARGET_FILE:athena_bake>
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000028_multi_document_cli/input"
                    "${CMAKE_CURRENT_BINARY_DIR}/multi-document-cli-work"
            )

            add_executable(athena_resource_cli_smoke
                tests/cases/000030_resource_cli/resource_cli_smoke.cpp
            )
            target_link_libraries(athena_resource_cli_smoke PRIVATE
                athena_implementation_cpp11
            )
            athena_configure_cxx(athena_resource_cli_smoke 20)
            add_test(NAME athena_resource_cli_smoke
                COMMAND athena_resource_cli_smoke
                    $<TARGET_FILE:athena_bake>
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000030_resource_cli/input"
                    "${CMAKE_CURRENT_BINARY_DIR}/resource-cli-work"
            )

            add_executable(athena_unknown_sections_cpp20_smoke
                tests/cases/000032_unknown_sections/compat_consumer.cpp
            )
            target_link_libraries(athena_unknown_sections_cpp20_smoke PRIVATE
                athena_implementation_cpp11
            )
            athena_configure_cxx(athena_unknown_sections_cpp20_smoke 20)
            add_test(NAME athena_unknown_sections_cpp20_smoke
                COMMAND athena_unknown_sections_cpp20_smoke
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000031_compatibility/golden/single-document-v1.athb"
            )

            add_executable(athena_golden_rebuild_smoke
                tests/cases/000033_golden_rebuild/golden_rebuild_smoke.cpp
            )
            target_link_libraries(athena_golden_rebuild_smoke PRIVATE
                athena_implementation_cpp11
            )
            athena_configure_cxx(athena_golden_rebuild_smoke 20)
            add_test(NAME athena_golden_rebuild_smoke
                COMMAND athena_golden_rebuild_smoke
                    $<TARGET_FILE:athena_bake>
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000031_compatibility/golden/single-document-v1.athb"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000026_bake_cli/input/release.athbake"
                    "${CMAKE_CURRENT_BINARY_DIR}/golden-rebuild-work"
            )

            add_executable(athena_semantic_cpp20_smoke
                tests/cases/000034_semantic_image/semantic_consumer.cpp
            )
            target_link_libraries(athena_semantic_cpp20_smoke PRIVATE
                athena_implementation_cpp11
            )
            athena_configure_cxx(athena_semantic_cpp20_smoke 20)
            add_test(NAME athena_semantic_cpp20_smoke
                COMMAND athena_semantic_cpp20_smoke
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000034_semantic_image/golden/semantic-v1.athb"
            )

            add_executable(athena_semantic_bake_smoke
                tests/cases/000035_semantic_cli/semantic_bake_smoke.cpp
            )
            target_link_libraries(athena_semantic_bake_smoke PRIVATE
                athena_implementation_cpp11
            )
            athena_configure_cxx(athena_semantic_bake_smoke 20)
            add_test(NAME athena_semantic_bake_smoke
                COMMAND athena_semantic_bake_smoke
                    $<TARGET_FILE:athena_bake>
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000034_semantic_image/input"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000034_semantic_image/golden/semantic-v1.athb"
                    "${CMAKE_CURRENT_BINARY_DIR}/semantic-bake-work"
            )

            add_executable(athena_stream_cpp20_smoke
                tests/cases/000036_semantic_stream/stream_consumer.cpp
            )
            target_link_libraries(athena_stream_cpp20_smoke PRIVATE
                athena_implementation_cpp11
            )
            athena_configure_cxx(athena_stream_cpp20_smoke 20)
            add_test(NAME athena_stream_cpp20_smoke
                COMMAND athena_stream_cpp20_smoke
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000036_semantic_stream/golden/stream-v1.athb"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000034_semantic_image/golden/semantic-v1.athb"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000036_semantic_stream/golden/stream-v1.athb.chunks"
            )

            add_executable(athena_stream_bake_smoke
                tests/cases/000037_semantic_stream_cli/stream_bake_smoke.cpp
            )
            target_link_libraries(athena_stream_bake_smoke PRIVATE
                athena_implementation_cpp11
            )
            athena_configure_cxx(athena_stream_bake_smoke 20)
            add_test(NAME athena_stream_bake_smoke
                COMMAND athena_stream_bake_smoke
                    $<TARGET_FILE:athena_bake>
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000034_semantic_image/input"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000036_semantic_stream/golden/stream-v1.athb"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000034_semantic_image/golden/semantic-v1.athb"
                    "${CMAKE_CURRENT_BINARY_DIR}/stream-bake-work"
            )

            add_executable(athena_layout_cpp20_smoke
                tests/cases/000038_layout_image/layout_consumer.cpp
            )
            target_link_libraries(athena_layout_cpp20_smoke PRIVATE
                athena_implementation_cpp11
            )
            athena_configure_cxx(athena_layout_cpp20_smoke 20)
            add_test(NAME athena_layout_cpp20_smoke COMMAND athena_layout_cpp20_smoke
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000038_layout_image/golden/layout-v1.athb"
            )

            add_executable(athena_layout_bake_smoke
                tests/cases/000039_layout_cli/layout_bake_smoke.cpp
            )
            target_link_libraries(athena_layout_bake_smoke PRIVATE
                athena_implementation_cpp11
            )
            athena_configure_cxx(athena_layout_bake_smoke 20)
            add_test(NAME athena_layout_bake_smoke
                COMMAND athena_layout_bake_smoke
                    $<TARGET_FILE:athena_bake>
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000038_layout_image/input"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000038_layout_image/golden/layout-v1.athb"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000039_layout_cli/input"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000034_semantic_image/input/semantic.athbake"
                    "${CMAKE_CURRENT_BINARY_DIR}/layout-bake-work"
            )

            add_executable(athena_paint_cpp20_smoke
                tests/cases/000040_paint_frame/paint_consumer.cpp
            )
            target_link_libraries(athena_paint_cpp20_smoke PRIVATE
                athena_implementation_cpp11
            )
            athena_configure_cxx(athena_paint_cpp20_smoke 20)
            add_test(NAME athena_paint_cpp20_smoke COMMAND athena_paint_cpp20_smoke
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000040_paint_frame/golden/paint-v1.athb"
            )

            add_executable(athena_paint_bake_smoke
                tests/cases/000041_paint_cli/paint_bake_smoke.cpp
            )
            target_link_libraries(athena_paint_bake_smoke PRIVATE
                athena_implementation_cpp11
            )
            athena_configure_cxx(athena_paint_bake_smoke 20)
            add_test(NAME athena_paint_bake_smoke
                COMMAND athena_paint_bake_smoke
                    $<TARGET_FILE:athena_bake>
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000040_paint_frame/input"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000040_paint_frame/golden/paint-v1.athb"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/000041_paint_cli/input"
                    "${CMAKE_CURRENT_BINARY_DIR}/paint-bake-work"
            )
        endif()
    endif()
    add_test(NAME athena_feature_registry_all_smoke
        COMMAND athena_feature_registry_smoke --all
            "${CMAKE_CURRENT_SOURCE_DIR}/tests" standards/feature-cases.txt)
    include(tests/feature_registry.cmake)
endif()

if(ATHENA_BUILD_TOOLS AND ATHENA_CPP20_AVAILABLE)
    add_executable(athena_bake tools/athena_bake.cpp)
    target_link_libraries(athena_bake PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_bake 20)
endif()

if(ATHENA_BUILD_APPLICATIONS AND ATHENA_CPP20_AVAILABLE)
    find_package(Threads REQUIRED)

    add_executable(athena_conformance apps/conformance/main.cpp)
    target_link_libraries(athena_conformance PRIVATE athena_implementation_cpp11)
    if(WIN32)
        target_link_libraries(athena_conformance PRIVATE user32 gdi32 windowscodecs)
    endif()
    athena_configure_cxx(athena_conformance 20)

    add_executable(athena_stress apps/stress/main.cpp)
    target_link_libraries(athena_stress PRIVATE
        athena_implementation_cpp11 Threads::Threads
    )
    athena_configure_cxx(athena_stress 20)

    add_executable(athena_profiler apps/profiler/main.cpp)
    target_link_libraries(athena_profiler PRIVATE athena_implementation_cpp11)
    athena_configure_cxx(athena_profiler 20)

    if(ATHENA_BUILD_TESTS)
        add_test(NAME athena_conformance_smoke
            COMMAND athena_conformance
                --root "${CMAKE_CURRENT_SOURCE_DIR}" --smoke
        )
        add_test(NAME athena_stress_smoke COMMAND athena_stress --smoke)
        add_test(NAME athena_profiler_smoke COMMAND athena_profiler --smoke)
    endif()
endif()
