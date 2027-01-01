#!/usr/bin/env python3
"""Generate stable numbered feature cases and machine-readable conformance registries."""

import argparse
import json
from pathlib import Path
import re
import sys

from behavior_inventory import behavior_records

ROOT = Path(__file__).resolve().parents[1]
BEGIN = "# BEGIN GENERATED FEATURE REGISTRY"
END = "# END GENERATED FEATURE REGISTRY"
VOID_ELEMENTS = {
    "area", "base", "br", "col", "embed", "hr", "img", "input", "link", "meta",
    "param", "source", "track", "wbr", "basefont", "bgsound", "frame", "image", "isindex",
    "keygen", "nextid", "spacer",
}
HEAD_ELEMENTS = {"base", "basefont", "bgsound", "head", "link", "meta", "noscript", "script", "style", "title"}
CSS1_FOCUSED_CASES = (
    (("font", "font-family", "font-size", "font-style", "font-variant", "font-weight", "line-height"),
     "001190_css1_font", "golden/font-v1.json"),
    (("color", "background-color"), "001191_css1_color", "golden/color-v1.json"),
    (("background-image", "background-repeat"), "001192_css1_background", "golden/background-v1.json"),
    (("background-position", "background-attachment"),
     "001193_css1_background_position", "golden/position-v1.json"),
    (("background",), "001194_css1_background_shorthand", "golden/shorthand-v1.json"),
    (("word-spacing", "letter-spacing"), "001195_css1_text_spacing", "golden/spacing-v1.json"),
    (("text-decoration",), "001196_css1_text_decoration", "golden/decoration-v1.json"),
    (("text-transform",), "001197_css1_text_transform", "golden/transform-v1.json"),
    (("text-align",), "001198_css1_text_align", "golden/align-v1.json"),
    (("text-indent",), "001199_css1_text_indent", "golden/indent-v1.json"),
    (("vertical-align",), "001200_css1_vertical_align", "golden/vertical-v1.json"),
    (("margin", "margin-top", "margin-right", "margin-bottom", "margin-left"),
     "001201_css1_margins", "golden/margins-v1.json"),
    (("padding", "padding-top", "padding-right", "padding-bottom", "padding-left"),
     "001202_css1_padding", "golden/padding-v1.json"),
    (("border-width", "border-top-width", "border-right-width", "border-bottom-width", "border-left-width"),
     "001203_css1_border_width", "golden/border-v1.json"),
    (("border-color",), "001204_css1_border_color", "golden/colors-v1.json"),
    (("border-style",), "001205_css1_border_style", "golden/styles-v1.json"),
    (("border", "border-top", "border-right", "border-bottom", "border-left"),
     "001206_css1_border_shorthand", "golden/shorthand-v1.json"),
    (("display",), "001207_css1_display", "golden/display-v1.json"),
    (("float", "clear"), "001208_css1_float_clear", "golden/float-v1.json"),
    (("list-style", "list-style-type", "list-style-image", "list-style-position"),
     "001209_css1_list_style", "golden/list-v1.json"),
    (("width", "height", "white-space"), "001210_css1_box_whitespace", "golden/box-v1.json"),
    ((), "001211_css1_cascade", "golden/cascade-v1.json"),
    ((), "001212_css1_pseudo", "golden/pseudo-v1.json"),
)
CSS1_PROPERTY_EVIDENCE = {
    feature: (case, evidence)
    for features, case, evidence in CSS1_FOCUSED_CASES
    for feature in features
}
CSS1_CASE_EVIDENCE = {case: evidence for _, case, evidence in CSS1_FOCUSED_CASES}
CSS2_BEHAVIOR_EVIDENCE = {
    "attribute-selectors": ("001214_css2_selectors", "golden/selectors-v1.json"),
    "selector-combinators": ("001214_css2_selectors", "golden/selectors-v1.json"),
    "cascade-important": ("001215_css2_cascade_origins", "golden/origins-v1.json"),
    "at-import": ("001215_css2_cascade_origins", "golden/origins-v1.json"),
    "at-media": ("001215_css2_cascade_origins", "golden/origins-v1.json"),
    "counters": ("001220_css2_content", "golden/content-v1.json"),
    "generated-content": ("001220_css2_content", "golden/content-v1.json"),
    "quotes": ("001220_css2_content", "golden/content-v1.json"),
    "aural-media": ("001223_css2_aural", "golden/aural-v1.json"),
    "at-page": ("001222_css2_pages", "golden/pages-v1.json"),
    "float-position": ("001224_css2_acceptance", "golden/float-position-v1.json"),
}
CSS2_PROPERTY_EVIDENCE = {
    feature: ("001216_css2_text", "golden/text-v1.json")
    for feature in ("font-size-adjust", "font-stretch", "text-shadow", "direction", "unicode-bidi")
}
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001217_css2_position", "golden/position-v1.json")
    for feature in ("position", "top", "right", "bottom", "left", "z-index", "clip", "overflow", "visibility")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001218_css2_sizing", "golden/sizing-v1.json")
    for feature in ("min-width", "max-width", "min-height", "max-height")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001219_css2_tables", "golden/tables-v1.json")
    for feature in ("display", "border-collapse", "border-spacing", "caption-side", "empty-cells",
        "table-layout")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001220_css2_content", "golden/content-v1.json")
    for feature in ("content", "counter-increment", "counter-reset", "quotes", "marker-offset")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001221_css2_outline_cursor", "golden/outline-v1.json")
    for feature in ("outline", "outline-width", "outline-style", "outline-color", "cursor")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001222_css2_pages", "golden/pages-v1.json")
    for feature in ("page", "page-break-before", "page-break-after", "page-break-inside",
        "orphans", "widows", "size", "marks")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001223_css2_aural", "golden/aural-v1.json")
    for feature in ("azimuth", "cue", "cue-after", "cue-before", "elevation", "pause",
        "pause-after", "pause-before", "pitch", "pitch-range", "play-during", "richness",
        "speak", "speak-header", "speak-numeral", "speak-punctuation", "speech-rate", "stress",
        "voice-family", "volume")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001194_css1_background_shorthand", "golden/shorthand-v1.json")
    for feature in ("background",)
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001193_css1_background_position", "golden/position-v1.json")
    for feature in ("background-attachment", "background-position")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001191_css1_color", "golden/color-v1.json")
    for feature in ("background-color", "color")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001192_css1_background", "golden/background-v1.json")
    for feature in ("background-image", "background-repeat")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001206_css1_border_shorthand", "golden/shorthand-v1.json")
    for feature in ("border", "border-top")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001204_css1_border_color", "golden/colors-v1.json")
    for feature in ("border-color", "border-top-color")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001205_css1_border_style", "golden/styles-v1.json")
    for feature in ("border-style", "border-top-style")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001203_css1_border_width", "golden/border-v1.json")
    for feature in ("border-width", "border-top-width")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001208_css1_float_clear", "golden/float-v1.json")
    for feature in ("clear", "float")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001190_css1_font", "golden/font-v1.json")
    for feature in ("font", "font-family", "font-size", "font-style", "font-variant", "font-weight",
        "line-height")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001210_css1_box_whitespace", "golden/box-v1.json")
    for feature in ("height", "width", "white-space")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001195_css1_text_spacing", "golden/spacing-v1.json")
    for feature in ("letter-spacing", "word-spacing")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001209_css1_list_style", "golden/list-v1.json")
    for feature in ("list-style", "list-style-image", "list-style-position", "list-style-type")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001201_css1_margins", "golden/margins-v1.json")
    for feature in ("margin", "margin-top")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001202_css1_padding", "golden/padding-v1.json")
    for feature in ("padding", "padding-top")
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001198_css1_text_align", "golden/align-v1.json")
    for feature in ("text-align",)
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001196_css1_text_decoration", "golden/decoration-v1.json")
    for feature in ("text-decoration",)
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001199_css1_text_indent", "golden/indent-v1.json")
    for feature in ("text-indent",)
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001197_css1_text_transform", "golden/transform-v1.json")
    for feature in ("text-transform",)
})
CSS2_PROPERTY_EVIDENCE.update({
    feature: ("001200_css1_vertical_align", "golden/vertical-v1.json")
    for feature in ("vertical-align",)
})
CSS21_BEHAVIOR_EVIDENCE = dict(CSS2_BEHAVIOR_EVIDENCE)
CSS21_BEHAVIOR_EVIDENCE.update({
    "generated-content": ("001227_css21_table_content", "golden/table-content-v1.json"),
    "at-page": ("001225_css21_delta", "golden/delta-v1.json"),
})
CSS21_PROPERTY_EVIDENCE = dict(CSS2_PROPERTY_EVIDENCE)
CSS21_PROPERTY_EVIDENCE.update({
    "display": ("001225_css21_delta", "golden/delta-v1.json"),
    "white-space": ("001225_css21_delta", "golden/delta-v1.json"),
    "font": ("001226_css21_list_font", "golden/ranges-v1.json"),
    "font-family": ("001226_css21_list_font", "golden/ranges-v1.json"),
    "list-style": ("001225_css21_delta", "golden/delta-v1.json"),
    "list-style-type": ("001226_css21_list_font", "golden/ranges-v1.json"),
    "caption-side": ("001227_css21_table_content", "golden/table-content-v1.json"),
    "margin-right": ("001201_css1_margins", "golden/margins-v1.json"),
    "speak": ("001225_css21_delta", "golden/delta-v1.json"),
    "volume": ("001225_css21_delta", "golden/delta-v1.json"),
    "azimuth": ("001225_css21_delta", "golden/delta-v1.json"),
})
CSS21_REMOVED_PROPERTY_REFERENCES = {
    "font-size-adjust": ("C.2.97", "https://www.w3.org/TR/2011/REC-CSS2-20110607/changes.html"),
    "font-stretch": ("C.2.97", "https://www.w3.org/TR/2011/REC-CSS2-20110607/changes.html"),
    "marker-offset": ("C.2.89", "https://www.w3.org/TR/2011/REC-CSS2-20110607/changes.html"),
    "marks": ("C.2.91", "https://www.w3.org/TR/2011/REC-CSS2-20110607/changes.html"),
    "page": ("C.2.91", "https://www.w3.org/TR/2011/REC-CSS2-20110607/changes.html"),
    "size": ("C.2.91", "https://www.w3.org/TR/2011/REC-CSS2-20110607/changes.html"),
    "text-shadow": ("C.2.103", "https://www.w3.org/TR/2011/REC-CSS2-20110607/changes.html"),
}


CSS1_BEHAVIOR_EVIDENCE = {
    "selector-class-id": ("001211_css1_cascade", "golden/cascade-v1.json"),
    "cascade-important": ("001211_css1_cascade", "golden/cascade-v1.json"),
    "at-import": ("001211_css1_cascade", "golden/cascade-v1.json"),
    "at-media": ("001211_css1_cascade", "golden/cascade-v1.json"),
    "anchor-pseudo": ("001212_css1_pseudo", "golden/pseudo-v1.json"),
    "pseudo-line-letter": ("001212_css1_pseudo", "golden/pseudo-v1.json"),
}


def css1_record_evidence(module, record):
    if module["id"] != "CSS_1":
        return None
    feature = record.get("name", record.get("feature", ""))
    return CSS1_PROPERTY_EVIDENCE.get(feature) or CSS1_BEHAVIOR_EVIDENCE.get(feature)


def css1_evidence(group):
    for module, record in group["records"]:
        evidence = css1_record_evidence(module, record)
        if evidence is not None:
            return evidence
    return None


def css2_record_evidence(module, record):
    if module["id"] != "CSS_2_0":
        return None
    feature = record.get("name", record.get("feature", ""))
    return CSS2_PROPERTY_EVIDENCE.get(feature) or CSS2_BEHAVIOR_EVIDENCE.get(record.get("feature", ""))


def css2_evidence(group):
    for module, record in group["records"]:
        evidence = css2_record_evidence(module, record)
        if evidence is not None:
            return evidence
    return None


def css21_record_evidence(module, record):
    if module["id"] != "CSS_2_1":
        return None
    feature = record.get("name", record.get("feature", ""))
    return CSS21_PROPERTY_EVIDENCE.get(feature) or CSS21_BEHAVIOR_EVIDENCE.get(record.get("feature", ""))


def css21_evidence(group):
    for module, record in group["records"]:
        evidence = css21_record_evidence(module, record)
        if evidence is not None:
            return evidence
    return None


CSS3_PROPERTY_EVIDENCE = {
    ("CSS_COLOR_3", "color"): ("001237_css3_color", "golden/color-v1.json"),
    ("CSS_BACKGROUNDS_3", "background-color"): ("001238_css3_background", "golden/background-v1.json"),
    ("CSS_BACKGROUNDS_3", "background-image"): ("001238_css3_background", "golden/background-v1.json"),
    ("CSS_BACKGROUNDS_3", "background-origin"): ("001238_css3_background", "golden/background-v1.json"),
    ("CSS_BACKGROUNDS_3", "background-clip"): ("001238_css3_background", "golden/background-v1.json"),
    ("CSS_BACKGROUNDS_3", "background-size"): ("001238_css3_background", "golden/background-v1.json"),
    ("CSS_BACKGROUNDS_3", "border-radius"): ("001239_css3_borders", "golden/borders-v1.json"),
    ("CSS_BACKGROUNDS_3", "border-top-left-radius"): ("001239_css3_borders", "golden/borders-v1.json"),
    ("CSS_BACKGROUNDS_3", "border-top-right-radius"): ("001239_css3_borders", "golden/borders-v1.json"),
    ("CSS_BACKGROUNDS_3", "border-bottom-right-radius"): ("001239_css3_borders", "golden/borders-v1.json"),
    ("CSS_BACKGROUNDS_3", "border-bottom-left-radius"): ("001239_css3_borders", "golden/borders-v1.json"),
    ("CSS_BACKGROUNDS_3", "box-shadow"): ("001239_css3_borders", "golden/borders-v1.json"),
    ("CSS_FONTS_3", "font-kerning"): ("001241_css3_fonts", "golden/fonts-v1.json"),
    ("CSS_FONTS_3", "font-synthesis"): ("001241_css3_fonts", "golden/fonts-v1.json"),
    ("CSS_FONTS_3", "font-feature-settings"): ("001241_css3_fonts", "golden/fonts-v1.json"),
    ("CSS_TEXT_3", "overflow-wrap"): ("001242_css3_text", "golden/text-v1.json"),
    ("CSS_TEXT_3", "word-break"): ("001242_css3_text", "golden/text-v1.json"),
    ("CSS_TEXT_3", "line-break"): ("001242_css3_text", "golden/text-v1.json"),
    ("CSS_TEXT_3", "tab-size"): ("001242_css3_text", "golden/text-v1.json"),
    ("CSS_TEXT_DECOR_3", "text-decoration-line"): ("001243_css3_text_decor", "golden/decor-v1.json"),
    ("CSS_TEXT_DECOR_3", "text-decoration-style"): ("001243_css3_text_decor", "golden/decor-v1.json"),
    ("CSS_TEXT_DECOR_3", "text-decoration-color"): ("001243_css3_text_decor", "golden/decor-v1.json"),
    ("CSS_TEXT_DECOR_3", "text-underline-position"): ("001243_css3_text_decor", "golden/decor-v1.json"),
    ("CSS_TEXT_DECOR_3", "text-emphasis-style"): ("001243_css3_text_decor", "golden/decor-v1.json"),
    ("CSS_TEXT_DECOR_3", "text-emphasis-color"): ("001243_css3_text_decor", "golden/decor-v1.json"),
    ("CSS_TEXT_DECOR_3", "text-emphasis-position"): ("001243_css3_text_decor", "golden/decor-v1.json"),
    ("CSS_TEXT_DECOR_3", "text-shadow"): ("001243_css3_text_decor", "golden/decor-v1.json"),
    ("CSS_BOX_3", "margin"): ("001244_css3_box", "golden/box-v1.json"),
    ("CSS_BOX_3", "margin-top"): ("001244_css3_box", "golden/box-v1.json"),
    ("CSS_BOX_3", "margin-right"): ("001244_css3_box", "golden/box-v1.json"),
    ("CSS_BOX_3", "margin-bottom"): ("001244_css3_box", "golden/box-v1.json"),
    ("CSS_BOX_3", "margin-left"): ("001244_css3_box", "golden/box-v1.json"),
    ("CSS_BOX_3", "padding"): ("001244_css3_box", "golden/box-v1.json"),
    ("CSS_BOX_3", "padding-top"): ("001244_css3_box", "golden/box-v1.json"),
    ("CSS_BOX_3", "padding-right"): ("001244_css3_box", "golden/box-v1.json"),
    ("CSS_BOX_3", "padding-bottom"): ("001244_css3_box", "golden/box-v1.json"),
    ("CSS_BOX_3", "padding-left"): ("001244_css3_box", "golden/box-v1.json"),
    ("CSS_SIZING_3", "box-sizing"): ("001245_css3_sizing", "golden/sizing-v1.json"),
    ("CSS_UI_3", "box-sizing"): ("001245_css3_sizing", "golden/sizing-v1.json"),
    ("CSS_SIZING_3", "width"): ("001245_css3_sizing", "golden/sizing-v1.json"),
    ("CSS_SIZING_3", "height"): ("001245_css3_sizing", "golden/sizing-v1.json"),
    ("CSS_SIZING_3", "min-width"): ("001245_css3_sizing", "golden/sizing-v1.json"),
    ("CSS_SIZING_3", "max-width"): ("001245_css3_sizing", "golden/sizing-v1.json"),
    ("CSS_SIZING_3", "min-height"): ("001245_css3_sizing", "golden/sizing-v1.json"),
    ("CSS_SIZING_3", "max-height"): ("001245_css3_sizing", "golden/sizing-v1.json"),
    ("CSS_DISPLAY_3", "display"): ("001246_css3_display", "golden/display-v1.json"),
    ("CSS_DISPLAY_3", "order"): ("001246_css3_display", "golden/display-v1.json"),
    ("CSS_DISPLAY_3", "visibility"): ("001246_css3_display", "golden/display-v1.json"),
    ("CSS_INLINE_3", "line-height"): ("001247_css3_inline", "golden/inline-v1.json"),
    ("CSS_INLINE_3", "line-fit-edge"): ("001247_css3_inline", "golden/inline-v1.json"),
    ("CSS_INLINE_3", "text-box"): ("001247_css3_inline", "golden/inline-v1.json"),
    ("CSS_INLINE_3", "text-box-trim"): ("001247_css3_inline", "golden/inline-v1.json"),
    ("CSS_INLINE_3", "text-box-edge"): ("001247_css3_inline", "golden/inline-v1.json"),
    ("CSS_INLINE_3", "inline-sizing"): ("001247_css3_inline", "golden/inline-v1.json"),
    ("CSS_INLINE_3", "initial-letter"): ("001247_css3_inline", "golden/inline-v1.json"),
    ("CSS_INLINE_3", "vertical-align"): ("001247_css3_inline", "golden/inline-v1.json"),
    ("CSS_POSITION_3", "position"): ("001248_css3_position", "golden/position-v1.json"),
    ("CSS_POSITION_3", "inset"): ("001248_css3_position", "golden/position-v1.json"),
    ("CSS_POSITION_3", "inset-block"): ("001248_css3_position", "golden/position-v1.json"),
    ("CSS_POSITION_3", "inset-inline"): ("001248_css3_position", "golden/position-v1.json"),
    ("CSS_POSITION_3", "top"): ("001248_css3_position", "golden/position-v1.json"),
    ("CSS_POSITION_3", "right"): ("001248_css3_position", "golden/position-v1.json"),
    ("CSS_POSITION_3", "bottom"): ("001248_css3_position", "golden/position-v1.json"),
    ("CSS_POSITION_3", "left"): ("001248_css3_position", "golden/position-v1.json"),
    ("CSS_POSITION_3", "z-index"): ("001248_css3_position", "golden/position-v1.json"),
    ("CSS_OVERFLOW_3", "overflow"): ("001249_css3_overflow", "golden/overflow-v1.json"),
    ("CSS_OVERFLOW_3", "overflow-x"): ("001249_css3_overflow", "golden/overflow-v1.json"),
    ("CSS_OVERFLOW_3", "overflow-y"): ("001249_css3_overflow", "golden/overflow-v1.json"),
    ("CSS_OVERFLOW_3", "overflow-clip-margin"): ("001249_css3_overflow", "golden/overflow-v1.json"),
    ("CSS_OVERFLOW_3", "text-overflow"): ("001249_css3_overflow", "golden/overflow-v1.json"),
    ("CSS_BREAK_3", "box-decoration-break"): ("001250_css3_fragmentation", "golden/fragmentation-v1.json"),
    ("CSS_BREAK_3", "break-before"): ("001250_css3_fragmentation", "golden/fragmentation-v1.json"),
    ("CSS_BREAK_3", "break-after"): ("001250_css3_fragmentation", "golden/fragmentation-v1.json"),
    ("CSS_BREAK_3", "break-inside"): ("001250_css3_fragmentation", "golden/fragmentation-v1.json"),
    ("CSS_COUNTER_STYLES_3", "at-counter-style"): ("001251_css3_lists", "golden/lists-v1.json"),
    ("CSS_COUNTER_STYLES_3", "counter-representation"): ("001251_css3_lists", "golden/lists-v1.json"),
    ("CSS_COUNTER_STYLES_3", "descriptor-system"): ("001251_css3_lists", "golden/lists-v1.json"),
    ("CSS_COUNTER_STYLES_3", "descriptor-symbols"): ("001251_css3_lists", "golden/lists-v1.json"),
    ("CSS_COUNTER_STYLES_3", "descriptor-additive-symbols"): ("001251_css3_lists", "golden/lists-v1.json"),
    ("CSS_COUNTER_STYLES_3", "descriptor-negative"): ("001251_css3_lists", "golden/lists-v1.json"),
    ("CSS_COUNTER_STYLES_3", "descriptor-prefix"): ("001251_css3_lists", "golden/lists-v1.json"),
    ("CSS_COUNTER_STYLES_3", "descriptor-suffix"): ("001251_css3_lists", "golden/lists-v1.json"),
    ("CSS_COUNTER_STYLES_3", "descriptor-range"): ("001251_css3_lists", "golden/lists-v1.json"),
    ("CSS_COUNTER_STYLES_3", "descriptor-pad"): ("001251_css3_lists", "golden/lists-v1.json"),
    ("CSS_COUNTER_STYLES_3", "descriptor-fallback"): ("001251_css3_lists", "golden/lists-v1.json"),
    ("CSS_LISTS_3", "counter-reset"): ("001251_css3_lists", "golden/lists-v1.json"),
    ("CSS_LISTS_3", "counter-increment"): ("001251_css3_lists", "golden/lists-v1.json"),
    ("CSS_LISTS_3", "counter-set"): ("001251_css3_lists", "golden/lists-v1.json"),
    ("CSS_LISTS_3", "list-style-type"): ("001251_css3_lists", "golden/lists-v1.json"),
    ("CSS_CONTENT_3", "content"): ("001252_css3_content", "golden/content-v1.json"),
    ("CSS_CONTENT_3", "string-set"): ("001252_css3_content", "golden/content-v1.json"),
    ("CSS_WRITING_MODES_3", "direction"): ("001254_css3_writing", "golden/writing-v1.json"),
    ("CSS_WRITING_MODES_3", "glyph-orientation-vertical"): ("001254_css3_writing", "golden/writing-v1.json"),
    ("CSS_WRITING_MODES_3", "text-combine-upright"): ("001254_css3_writing", "golden/writing-v1.json"),
    ("CSS_WRITING_MODES_3", "text-orientation"): ("001254_css3_writing", "golden/writing-v1.json"),
    ("CSS_WRITING_MODES_3", "unicode-bidi"): ("001254_css3_writing", "golden/writing-v1.json"),
    ("CSS_WRITING_MODES_3", "writing-mode"): ("001254_css3_writing", "golden/writing-v1.json"),
    ("CSS_RUBY_1", "display"): ("001255_css3_ruby", "golden/ruby-v1.json"),
    ("CSS_RUBY_1", "ruby-position"): ("001255_css3_ruby", "golden/ruby-v1.json"),
    ("CSS_RUBY_1", "ruby-merge"): ("001255_css3_ruby", "golden/ruby-v1.json"),
    ("CSS_RUBY_1", "ruby-align"): ("001255_css3_ruby", "golden/ruby-v1.json"),
    ("CSS_RUBY_1", "ruby-overhang"): ("001255_css3_ruby", "golden/ruby-v1.json"),
    ("CSS_RUBY_1", "ruby-span"): ("001255_css3_ruby", "golden/ruby-v1.json"),
    ("CSS_LOGICAL_1", "block-size"): ("001261_css3_logical_size", "golden/logical-v1.json"),
    ("CSS_LOGICAL_1", "inline-size"): ("001261_css3_logical_size", "golden/logical-v1.json"),
    ("CSS_LOGICAL_1", "min-block-size"): ("001261_css3_logical_size", "golden/logical-v1.json"),
    ("CSS_LOGICAL_1", "min-inline-size"): ("001261_css3_logical_size", "golden/logical-v1.json"),
    ("CSS_LOGICAL_1", "max-block-size"): ("001261_css3_logical_size", "golden/logical-v1.json"),
    ("CSS_LOGICAL_1", "max-inline-size"): ("001261_css3_logical_size", "golden/logical-v1.json"),
    ("CSS_SIZING_3", "block-size"): ("001261_css3_logical_size", "golden/logical-v1.json"),
    ("CSS_SIZING_3", "inline-size"): ("001261_css3_logical_size", "golden/logical-v1.json"),
    ("CSS_SIZING_3", "min-block-size"): ("001261_css3_logical_size", "golden/logical-v1.json"),
    ("CSS_SIZING_3", "min-inline-size"): ("001261_css3_logical_size", "golden/logical-v1.json"),
    ("CSS_SIZING_3", "max-block-size"): ("001261_css3_logical_size", "golden/logical-v1.json"),
    ("CSS_SIZING_3", "max-inline-size"): ("001261_css3_logical_size", "golden/logical-v1.json"),
    ("CSS_LOGICAL_1", "margin-block-start"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "margin-block-end"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "margin-inline-start"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "margin-inline-end"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "margin-block"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "margin-inline"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "padding-block-start"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "padding-block-end"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "padding-inline-start"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "padding-inline-end"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "padding-block"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "padding-inline"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "inset-block-start"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "inset-block-end"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "inset-inline-start"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "inset-inline-end"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "inset-block"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "inset-inline"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "inset"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_POSITION_3", "inset-block-start"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_POSITION_3", "inset-block-end"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_POSITION_3", "inset-inline-start"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_POSITION_3", "inset-inline-end"): ("001262_css3_logical_edges", "golden/edges-v1.json"),
    ("CSS_LOGICAL_1", "border-block-start-width"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-block-end-width"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-inline-start-width"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-inline-end-width"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-block-width"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-inline-width"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-block-start-style"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-block-end-style"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-inline-start-style"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-inline-end-style"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-block-style"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-inline-style"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-block-start-color"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-block-end-color"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-inline-start-color"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-inline-end-color"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-block-color"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-inline-color"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-block-start"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-block-end"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-inline-start"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-inline-end"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-block"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-inline"): ("001263_css3_logical_borders", "golden/borders-v1.json"),
    ("CSS_LOGICAL_1", "border-start-start-radius"): ("001264_css3_logical_radius", "golden/radius-v1.json"),
    ("CSS_LOGICAL_1", "border-start-end-radius"): ("001264_css3_logical_radius", "golden/radius-v1.json"),
    ("CSS_LOGICAL_1", "border-end-start-radius"): ("001264_css3_logical_radius", "golden/radius-v1.json"),
    ("CSS_LOGICAL_1", "border-end-end-radius"): ("001264_css3_logical_radius", "golden/radius-v1.json"),
    ("CSS_LOGICAL_1", "float"): ("001265_css3_logical_keywords", "golden/keywords-v1.json"),
    ("CSS_LOGICAL_1", "clear"): ("001265_css3_logical_keywords", "golden/keywords-v1.json"),
    ("CSS_LOGICAL_1", "text-align"): ("001265_css3_logical_keywords", "golden/keywords-v1.json"),
    ("CSS_LOGICAL_1", "caption-side"): ("001265_css3_logical_keywords", "golden/keywords-v1.json"),
    ("CSS_FLEXBOX_1", "display"): ("001266_css3_flexbox", "golden/core-v1.json"),
    ("CSS_FLEXBOX_1", "flex-direction"): ("001266_css3_flexbox", "golden/core-v1.json"),
    ("CSS_FLEXBOX_1", "flex-wrap"): ("001266_css3_flexbox", "golden/core-v1.json"),
    ("CSS_FLEXBOX_1", "justify-content"): ("001266_css3_flexbox", "golden/core-v1.json"),
    ("CSS_FLEXBOX_1", "align-items"): ("001266_css3_flexbox", "golden/core-v1.json"),
    ("CSS_FLEXBOX_1", "align-content"): ("001266_css3_flexbox", "golden/core-v1.json"),
    ("CSS_FLEXBOX_1", "flex"): ("001267_css3_flex_items", "golden/core-v1.json"),
    ("CSS_FLEXBOX_1", "flex-flow"): ("001267_css3_flex_items", "golden/core-v1.json"),
    ("CSS_FLEXBOX_1", "flex-grow"): ("001267_css3_flex_items", "golden/core-v1.json"),
    ("CSS_FLEXBOX_1", "flex-shrink"): ("001267_css3_flex_items", "golden/core-v1.json"),
    ("CSS_FLEXBOX_1", "flex-basis"): ("001267_css3_flex_items", "golden/core-v1.json"),
    ("CSS_FLEXBOX_1", "align-self"): ("001267_css3_flex_items", "golden/core-v1.json"),
}


def css3_record_evidence(module, record):
    feature = record.get("name", record.get("feature", ""))
    if module["id"] == "CSS_COUNTER_STYLES_3" and feature.startswith("predefined-"):
        return "001251_css3_lists", "golden/lists-v1.json"
    return CSS3_PROPERTY_EVIDENCE.get((module["id"], feature))


def css3_evidence(group):
    for module, record in group["records"]:
        evidence = css3_record_evidence(module, record)
        if evidence is not None:
            return evidence
    return None


def rows(path, count):
    result = []
    for raw in path.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        parts = [part.strip() for part in line.split("|")]
        if len(parts) != count:
            raise ValueError("invalid record in {}: {}".format(path, line))
        result.append(parts)
    return result


def slug(text):
    text = text.lower().replace("--*", "custom-properties")
    text = re.sub(r"[^a-z0-9]+", "-", text).strip("-")
    return text.replace("-", "_") or "feature"


def fnv1a(data):
    result = 2166136261
    for value in data:
        result = ((result ^ value) * 16777619) & 0xFFFFFFFF
    return "0x{:08X}".format(result)


def module_status(module):
    if module == "CSS_GRID_POSITIONING_3":
        return "N/A:superseded-by-css-grid-1"
    return "IMPLEMENTING"


def group_inventory(inventory):
    groups = {}
    revisions = {module["id"]: module["revision"]
                 for module in inventory["css"] + inventory["html"]}
    for module in inventory["css"]:
        for record in module["properties"]:
            key = "CSS_PROPERTY:" + record["name"]
            group = groups.setdefault(key, {
                "kind": "css", "family": "CSS", "feature": record["name"],
                "records": [], "behavior": "Parse, cascade, compute, lay out and paint the property across the linked profile revisions",
            })
            group["records"].append((module, record))
    for profile in inventory["html"]:
        for record in profile["elements"]:
            key = "HTML_ELEMENT:" + record["name"]
            group = groups.setdefault(key, {
                "kind": "html", "family": "HTML", "feature": record["name"],
                "records": [], "behavior": "Parse and construct the element with profile-specific content models, attributes, defaults and DOM behavior",
            })
            group["records"].append((profile, record))
    for record in inventory["rml"]["properties"]:
        groups["RCSS_PROPERTY:" + record["name"]] = {
            "kind": "rcss", "family": "RCSS", "feature": record["name"],
            "records": [({"id": "RCSS", "revision": inventory["rml"]["revision"]}, record)],
            "behavior": "Parse and render the RCSS property with its documented CSS differences",
        }
    for record in inventory["rml"]["elements"]:
        groups["RML_ELEMENT:" + record["name"]] = {
            "kind": "rml", "family": "RML", "feature": record["name"],
            "records": [({"id": "RML", "revision": inventory["rml"]["revision"]}, record)],
            "behavior": "Instantiate the RML element with its documented attributes, events and content model",
        }
    for record in behavior_records(inventory):
        key = "BEHAVIOR:{}:{}:{}".format(record["family"], record["module"], record["feature"])
        groups[key] = {
            "kind": "behavior", "family": record["family"], "feature": record["feature"],
            "records": [({"id": record["module"],
                          "revision": revisions.get(record["module"], inventory["rml"]["revision"])}, record)],
            "behavior": record["behavior"], "status": record["status"], "probe": record["probe"],
        }
    return groups


def html10_record(module):
    return module["id"] == "HTML_1_0"


def html10_evidence(group):
    if group["kind"] == "behavior":
        return html10_record(group["records"][0][0])
    return group["kind"] == "html" and any(
        html10_record(module) for module, _ in group["records"])


def html20_record(module):
    return module["id"] == "HTML_2_0"


def html20_evidence(group):
    return group["kind"] == "behavior" and html20_record(group["records"][0][0]) and \
        group["feature"] in {"document-parsing", "dom-tree", "encoding"}


def html32_record(module):
    return module["id"] == "HTML_3_2"


def html32_evidence(group):
    return group["kind"] == "behavior" and html32_record(group["records"][0][0]) and \
        group["feature"] in {"document-parsing", "dom-tree", "encoding"}


def html401_record(module):
    return module["id"] == "HTML_4_01"


def html401_evidence(group):
    return group["kind"] == "behavior" and html401_record(group["records"][0][0]) and \
        group["feature"] in {"document-parsing", "dom-tree", "encoding"}


def xhtml_record(module):
    return module["id"] in {"XHTML_1_0", "XHTML_1_1"}


def xhtml_evidence(group):
    return group["kind"] == "behavior" and xhtml_record(group["records"][0][0]) and \
        group["feature"] in {"document-parsing", "dom-tree", "encoding", "xml-error-handling",
                             "xml-namespaces", "xml-well-formedness"}


def html50_record(module):
    return module["id"] == "HTML_5_0"


def html50_evidence(group):
    return group["kind"] == "behavior" and html50_record(group["records"][0][0]) and \
        group["feature"] in {"document-parsing", "dom-tree", "encoding", "html-tokenization",
                             "tree-construction"}


def profile_status(group, module):
    if css1_evidence(group) is not None and module["id"] == "CSS_1":
        return "PASS"
    if css2_evidence(group) is not None and module["id"] == "CSS_2_0":
        return "PASS"
    if css21_evidence(group) is not None and module["id"] == "CSS_2_1":
        return "PASS"
    if css3_evidence(group) is not None and module["id"] in ("CSS_COLOR_3", "CSS_BACKGROUNDS_3", "CSS_FONTS_3"):
        return "PASS"
    if html10_record(module) and group["kind"] in ("html", "behavior"):
        return "PASS"
    if html20_record(module) and group["kind"] == "behavior" and \
            group["feature"] in {"document-parsing", "dom-tree", "encoding"}:
        return "PASS"
    if html32_record(module) and group["kind"] == "behavior" and \
            group["feature"] in {"document-parsing", "dom-tree", "encoding"}:
        return "PASS"
    if html401_record(module) and group["kind"] == "behavior" and \
            group["feature"] in {"document-parsing", "dom-tree", "encoding"}:
        return "PASS"
    if xhtml_record(module) and group["kind"] == "behavior" and \
            group["feature"] in {"document-parsing", "dom-tree", "encoding", "xml-error-handling",
                                 "xml-namespaces", "xml-well-formedness"}:
        return "PASS"
    if html50_record(module) and group["kind"] == "behavior" and \
            group["feature"] in {"document-parsing", "dom-tree", "encoding", "html-tokenization",
                                 "tree-construction"}:
        return "PASS"
    return case_status(group)


def profile_reference(module, record):
    reference = record["reference"] if "reference" in record else record["href"]
    css1 = css1_record_evidence(module, record)
    if css1 is not None:
        return "SPEC_GOLDEN tests/cases/{}/{}; {}".format(css1[0], css1[1], reference)
    css2 = css2_record_evidence(module, record)
    if css2 is not None:
        return "SPEC_GOLDEN tests/cases/{}/{}; {}".format(css2[0], css2[1], reference)
    css21 = css21_record_evidence(module, record)
    if css21 is not None:
        return "SPEC_GOLDEN tests/cases/{}/{}; {}".format(css21[0], css21[1], reference)
    css3 = css3_record_evidence(module, record)
    if css3 is not None:
        return "SPEC_GOLDEN tests/cases/{}/{}; {}".format(css3[0], css3[1], reference)
    if html10_record(module):
        return "SPEC_GOLDEN tests/cases/001157_html10_draft/golden/html10-v1.json; " + reference
    if html20_record(module) and record.get("feature") in {
            "document-parsing", "dom-tree", "encoding"}:
        return "SPEC_GOLDEN tests/cases/001160_html20_forms/golden/forms-v1.json; " + reference
    if html32_record(module) and record.get("feature") in {
            "document-parsing", "dom-tree", "encoding"}:
        return "SPEC_GOLDEN tests/cases/001161_html32_tables/golden/tables-v1.json; " + reference
    if html401_record(module) and record.get("feature") in {
            "document-parsing", "dom-tree", "encoding"}:
        return "SPEC_GOLDEN tests/cases/001162_html401_profiles/golden/html401-v1.json; " + reference
    if xhtml_record(module) and record.get("feature") in {
            "document-parsing", "dom-tree", "encoding", "xml-error-handling",
            "xml-namespaces", "xml-well-formedness"}:
        return "SPEC_GOLDEN tests/cases/001168_xhtml_profiles/golden/xhtml-v1.json; " + reference
    if html50_record(module) and record.get("feature") in {
            "document-parsing", "dom-tree", "encoding", "html-tokenization", "tree-construction"}:
        return "BRAVE_LOCAL_HTML50 tests/cases/001169_html50_parser/golden/html50-v1.json; " + reference
    return reference


def case_status(group):
    if group["kind"] == "behavior":
        if css1_evidence(group) is not None or css2_evidence(group) is not None or \
                css21_evidence(group) is not None or html10_record(group["records"][0][0]) or \
                html20_evidence(group) or html32_evidence(group) or html401_evidence(group) or \
                xhtml_evidence(group) or html50_evidence(group):
            return "PASS"
        return group["status"]
    if group["kind"] == "css":
        statuses = {"PASS" if css1_record_evidence(module, record) is not None or
                    css2_record_evidence(module, record) is not None or
                    css21_record_evidence(module, record) is not None or
                    css3_record_evidence(module, record) is not None else
                    module_status(module["id"]) for module, record in group["records"]}
        if len(statuses) == 1:
            return next(iter(statuses))
    return "IMPLEMENTING"


def case_slug(group):
    if group["kind"] == "css":
        return "css_" + slug(group["feature"])
    if group["kind"] == "html":
        return "html_" + slug(group["feature"])
    if group["kind"] == "rcss":
        return "rcss_" + slug(group["feature"])
    if group["kind"] == "rml":
        return "rml_" + slug(group["feature"])
    module = group["records"][0][0]["id"].lower()
    return "behavior_{}_{}".format(slug(module), slug(group["feature"]))


def primary_record(group):
    module, record = group["records"][0]
    if group["kind"] == "behavior":
        return module, record, record["reference"]
    return module, record, record["href"]


def input_html(group, case_id):
    if group["kind"] == "rml":
        tag = group["feature"]
        if tag == "rml":
            return "<rml id=\"target\"><head><title>{}</title><link rel=\"stylesheet\" href=\"site.css\" /></head><body>Athena</body></rml>\n".format(case_id)
        closing = "" if tag in VOID_ELEMENTS else "Athena</{}>".format(tag)
        return "<rml><head><title>{}</title><link rel=\"stylesheet\" href=\"site.css\" /></head><body><{} id=\"target\">{}</body></rml>\n".format(case_id, tag, closing)
    if group["kind"] == "html":
        tag = group["feature"]
        if tag == "html":
            return "<!doctype html><html id=\"target\"><head><title>{}</title><link rel=\"stylesheet\" href=\"site.css\"></head><body>Athena</body></html>\n".format(case_id)
        if tag == "body":
            return "<!doctype html><html><head><title>{}</title><link rel=\"stylesheet\" href=\"site.css\"></head><body id=\"target\">Athena</body></html>\n".format(case_id)
        if tag in HEAD_ELEMENTS:
            closing = "" if tag in VOID_ELEMENTS else "Athena</{}>".format(tag)
            return "<!doctype html><html><head><{} id=\"target\">{}</head><body></body></html>\n".format(tag, closing)
        closing = "" if tag in VOID_ELEMENTS else "Athena</{}>".format(tag)
        return "<!doctype html><html><head><title>{}</title><link rel=\"stylesheet\" href=\"site.css\"></head><body><{} id=\"target\">{}</body></html>\n".format(case_id, tag, closing)
    return "<!doctype html><html><head><meta charset=\"utf-8\"><title>{}</title><link rel=\"stylesheet\" href=\"site.css\"></head><body><main id=\"target\">Athena</main></body></html>\n".format(case_id)


def input_css(group):
    if group["kind"] == "behavior":
        return group.get("probe", "") + "\n"
    if group["kind"] in ("css", "rcss"):
        name = group["feature"]
        declaration = "--athena-registry: inherit;" if name == "--*" else name + ": inherit;"
        return "#target { " + declaration + " }\n"
    return "#target { display: block; }\n"


def clean(value):
    return " ".join(str(value).split()).replace("|", "\\|")


def case_readme(case_id, directory, group):
    status = case_status(group)
    css1 = css1_evidence(group)
    css2 = css2_evidence(group)
    css21 = css21_evidence(group)
    css3 = css3_evidence(group)
    module, _, reference = primary_record(group)
    lines = [
        "# {} — {}".format(case_id, group["feature"]),
        "",
        "## What is tested",
        "",
        group["behavior"] + ".",
        "",
        "Registry key: `{}`. Profiles: **{}**. Status: **{}**.".format(
            directory, ", ".join(module["id"] for module, _ in group["records"]), status),
        "",
        "The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.",
        "",
        "## Expected behavior",
        "",
    ]
    if group["kind"] == "behavior":
        lines += [
            group["behavior"] + ". Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.",
            "",
            "Reference: [{}]({}).".format(reference, reference),
        ]
    else:
        for module, record in group["records"]:
            lines.append("- **{} ({})** — [normative definition]({}).".format(
                module["id"], module["revision"], record["href"]))
            if group["kind"] in ("css", "rcss"):
                lines += [
                    "  - Value: `{}`.".format(record.get("value", "") or "see linked definition"),
                    "  - Initial: `{}`; inherited: `{}`.".format(
                        record.get("initial", "") or "see linked definition",
                        record.get("inherited", "") or "see linked definition"),
                ]
                if record.get("computed"):
                    lines.append("  - Computed value: `{}`.".format(record["computed"]))
                if record.get("notes"):
                    lines.append("  - RCSS notes: {}.".format(record["notes"]))
            if record.get("plugin"):
                lines.append("  - Enabled by the corresponding RmlUi plugin.")
        lines += [
            "",
            "The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.",
        ]
    if group["kind"] == "behavior" and group.get("probe"):
        lines += ["", "Probe input:", "", "```css", group["probe"], "```"]
    lines += [
        "",
        "## Pass criteria",
        "",
        "A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.",
        "",
    ]
    if status.startswith("N/A:"):
        lines.append("Current exclusion: `{}`. The reason and normative reference must remain machine-readable.".format(status[4:]))
    elif css1 is not None:
        lines.append(
            "CSS1 has profile-specific `PASS` [executable and spec-derived evidence](../{}/{}). "
            "Documented metric/raster deltas remain explicit in the focused evidence.".format(css1[0], css1[1]))
        if status != "PASS":
            lines.append("The overall case remains `IMPLEMENTING` because its other linked CSS profiles still require behavioral evidence.")
        if css2 is not None and css2 != css1:
            lines.append(
                "CSS2.0 has a separate profile-specific `PASS` [executable and spec-derived evidence](../{}/{}). "
                "The primary manifest retains the CSS1 evidence link; coverage.txt stores both profile links.".format(
                    css2[0], css2[1]))
    elif css2 is not None:
        lines.append(
            "CSS2.0 has profile-specific `PASS` [executable and spec-derived evidence](../{}/{}). "
            "Other CSS2.0 properties and behaviors remain independent.".format(css2[0], css2[1]))
    elif html10_evidence(group):
        lines.append(
            "HTML 1.0 has profile-specific `PASS` [executable and spec-derived evidence](../001157_html10_draft/golden/html10-v1.json). "
            "The pinned historical package and RGBA8 output are in `001157_html10_draft/golden`.")
        if status != "PASS":
            lines.append("The overall case remains `IMPLEMENTING` because its other linked HTML profiles still require behavioral evidence.")
    elif html20_evidence(group):
        lines.append(
            "HTML 2.0 has profile-specific `PASS` [executable and spec-derived evidence](../001160_html20_forms/golden/forms-v1.json). "
            "The pinned packages, FORM requests, and RGBA8 outputs are in `001160_html20_forms/golden`.")
    elif html32_evidence(group):
        lines.append(
            "HTML 3.2 has profile-specific `PASS` [executable and spec-derived evidence](../001161_html32_tables/golden/tables-v1.json). "
            "The pinned table package and RGBA8 output are in `001161_html32_tables/golden`.")
    elif html401_evidence(group):
        lines.append(
            "HTML 4.01 has profile-specific `PASS` [executable and spec-derived evidence](../001162_html401_profiles/golden/html401-v1.json). "
            "The three pinned profiles and RGBA8 outputs are in `001162_html401_profiles/golden`.")
    elif xhtml_evidence(group):
        lines.append(
            "XHTML has profile-specific `PASS` [executable and spec-derived evidence](../001168_xhtml_profiles/golden/xhtml-v1.json). "
            "The four pinned profiles and RGBA8 outputs are in `001168_xhtml_profiles/golden`.")
    elif html50_evidence(group):
        lines.append(
            "HTML 5.0 tokenization/tree construction has `PASS` [executable and browser DOM evidence](../001169_html50_parser/golden/html50-v1.json). "
            "The four pinned profiles and RGBA8 outputs are in `001169_html50_parser/golden`.")
    else:
        lines.append("Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.")
    if css21 is not None:
        lines.append(
            "CSS2.1 has profile-specific `PASS` [executable and spec-derived evidence](../{}/{}). "
            "Revision deltas and documented limits remain explicit in the focused evidence.".format(
                css21[0], css21[1]))
        if status != "PASS":
            lines.append("The overall case remains `IMPLEMENTING` because its other linked profiles still require behavioral evidence.")
    if css3 is not None:
        lines.append(
            "CSS3 has profile-specific `PASS` [executable and spec-derived evidence](../{}/{}). "
            "The documented value and raster profile limits remain explicit in the focused evidence.".format(
                css3[0], css3[1]))
        if status != "PASS":
            lines.append("The overall case remains `IMPLEMENTING` because its other linked profiles still require behavioral evidence.")
    lines += [
        "",
        "`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.",
        "",
        "## Run",
        "",
        "```sh",
        "athena_feature_registry_smoke --case tests/cases/" + directory,
        "athena_feature_registry_smoke --all tests standards/feature-cases.txt",
        "python3 tools/check_manifests.py",
        "```",
        "",
        "Primary reference: [{}]({}).".format(reference, reference),
        "",
    ]
    return "\n".join(lines)


def assign_cases(groups):
    registry_path = ROOT / "tests/standards/feature-cases.txt"
    existing = {}
    maximum = 61
    used_directories = set()
    case_root = ROOT / "tests/cases"
    if case_root.is_dir():
        for path in case_root.iterdir():
            if not path.is_dir():
                continue
            used_directories.add(path.name)
            if len(path.name) >= 6 and path.name[:6].isdigit():
                maximum = max(maximum, int(path.name[:6]))
    if registry_path.is_file():
        for key, case_id, directory, _, _, _ in rows(registry_path, 6):
            if key in existing:
                raise ValueError("duplicate registry key: " + key)
            existing[key] = (case_id, directory)
            maximum = max(maximum, int(case_id))
            used_directories.add(directory)
    missing = set(existing) - set(groups)
    if missing:
        raise ValueError("registry features require explicit retirement: " + ", ".join(sorted(missing)))
    result = []
    for key in sorted(groups):
        group = groups[key]
        if key in existing:
            case_id, directory = existing[key]
        else:
            maximum += 1
            case_id = "{:06d}".format(maximum)
            directory = case_id + "_" + case_slug(group)
            if directory in used_directories:
                raise ValueError("duplicate case directory: " + directory)
        used_directories.add(directory)
        result.append((key, case_id, directory, group))
    result.sort(key=lambda item: item[1])
    return result


def manifest_text(case_id, directory, group):
    module, record, reference = primary_record(group)
    html = input_html(group, case_id).encode("utf-8")
    css = input_css(group).encode("utf-8")
    status = case_status(group)
    css1 = css1_evidence(group)
    css2 = css2_evidence(group)
    css21 = css21_evidence(group)
    css3 = css3_evidence(group)
    reason = status[4:] if status.startswith("N/A:") else ""
    fields = {
        "schema": 1,
        "id": case_id,
        "key": directory,
        "family": group["family"],
        "feature": group["feature"],
        "status": status,
        "reason": reason,
        "behavior": group["behavior"],
        "reference": reference,
        "profiles": ",".join(module["id"] for module, _ in group["records"]),
        "html": "input/index.html",
        "css": "input/site.css",
        "html_fnv1a": fnv1a(html),
        "css_fnv1a": fnv1a(css),
        "evidence": css1[1] if css1 is not None else
            css2[1] if css2 is not None else
            css21[1] if css21 is not None else
            css3[1] if css3 is not None else
            "golden/html10-v1.json" if html10_evidence(group) else
            "golden/forms-v1.json" if html20_evidence(group) else
            "golden/tables-v1.json" if html32_evidence(group) else
            "golden/html401-v1.json" if html401_evidence(group) else
            "golden/xhtml-v1.json" if xhtml_evidence(group) else
            "golden/html50-v1.json" if html50_evidence(group) else "",
        "evidence_case": css1[0] if css1 is not None else
            css2[0] if css2 is not None else
            css21[0] if css21 is not None else
            css3[0] if css3 is not None else
            "001157_html10_draft" if html10_evidence(group) else
            "001160_html20_forms" if html20_evidence(group) else
            "001161_html32_tables" if html32_evidence(group) else
            "001162_html401_profiles" if html401_evidence(group) else
            "001168_xhtml_profiles" if xhtml_evidence(group) else
            "001169_html50_parser" if html50_evidence(group) else "",
    }
    return "".join("{}={}\n".format(key, fields[key]) for key in sorted(fields))


def coverage_lines(case_entries):
    result = []
    for _, case_id, _, group in case_entries:
        status = case_status(group)
        for module, record in group["records"]:
            kind = group["kind"]
            if kind == "css":
                row_status = "PASS" if css1_record_evidence(module, record) is not None or \
                    css2_record_evidence(module, record) is not None or \
                    css21_record_evidence(module, record) is not None or \
                    css3_record_evidence(module, record) is not None else module_status(module["id"])
                result.append("|".join((
                    module["id"], module["revision"], group["feature"], group["feature"],
                    "Registry baseline for grammar, cascade, computed value, layout and paint",
                    case_id, row_status, profile_reference(module, record),
                )))
            elif kind == "html":
                result.append("|".join((
                    module["id"], module["revision"], "element-" + group["feature"],
                    "N/A:html-element", "Element content model, attributes, defaults and DOM behavior",
                    case_id, profile_status(group, module), profile_reference(module, record),
                )))
            elif kind == "rcss":
                result.append("|".join((
                    "RCSS", module["revision"], group["feature"], group["feature"],
                    "RCSS parsing, cascade and rendering with documented CSS differences",
                    case_id, "IMPLEMENTING", record["href"],
                )))
            elif kind == "rml":
                result.append("|".join((
                    "RML", module["revision"], "element-" + group["feature"],
                    "N/A:rml-element", "Element attributes, events and content model",
                    case_id, "IMPLEMENTING", record["href"],
                )))
            else:
                result.append("|".join((
                    group["family"], module["revision"], group["feature"], "N/A:behavior-only",
                    group["behavior"], case_id, status, profile_reference(module, record),
                )))
    return result


def build_outputs():
    inventory = json.loads((ROOT / "tests/standards/inventory.json").read_text(encoding="utf-8"))
    inventory["rml_module_records"] = rows(ROOT / "tests/standards/rml.txt", 6)
    groups = group_inventory(inventory)
    entries = assign_cases(groups)
    outputs = {}
    for key, case_id, directory, group in entries:
        base = ROOT / "tests/cases" / directory
        outputs[base / "README.md"] = case_readme(case_id, directory, group)
        outputs[base / "case.txt"] = manifest_text(case_id, directory, group)
        outputs[base / "input/index.html"] = input_html(group, case_id)
        outputs[base / "input/site.css"] = input_css(group)
    registry_lines = [
        "# Athena per-feature case registry v1",
        "# key|case ID|directory|family|feature|status",
    ]
    for key, case_id, directory, group in entries:
        registry_lines.append("|".join((
            key, case_id, directory, group["family"], group["feature"], case_status(group))))
    outputs[ROOT / "tests/standards/feature-cases.txt"] = "\n".join(registry_lines) + "\n"

    manifest_path = ROOT / "tests/manifest.txt"
    manifest = manifest_path.read_text(encoding="utf-8")
    prefix = manifest.split(BEGIN, 1)[0].rstrip()
    generated = [BEGIN, "# Generated by tools/generate_feature_registry.py; IDs are append-only."]
    for _, case_id, directory, group in entries:
        generated.append("|".join((
            case_id, "athena_feature_{}_registry".format(case_id), directory,
            "FEATURE_REGISTRY", group["behavior"] + "; registry status " + case_status(group))))
    generated.append(END)
    outputs[manifest_path] = prefix + "\n" + "\n".join(generated) + "\n"

    coverage_path = ROOT / "tests/standards/coverage.txt"
    coverage = coverage_path.read_text(encoding="utf-8")
    prefix = coverage.split(BEGIN, 1)[0].rstrip()
    generated = [BEGIN] + coverage_lines(entries) + [END]
    outputs[coverage_path] = prefix + "\n" + "\n".join(generated) + "\n"

    cmake_lines = [
        "# Generated per-feature registry test invocations.",
        "set(ATHENA_FEATURE_CASE_DIRECTORIES",
    ]
    cmake_lines += ["    " + directory for _, _, directory, _ in entries]
    cmake_lines += [
        ")",
        "foreach(directory IN LISTS ATHENA_FEATURE_CASE_DIRECTORIES)",
        "    string(SUBSTRING \"${directory}\" 0 6 case_id)",
        "    add_test(NAME athena_feature_${case_id}_registry",
        "        COMMAND athena_feature_registry_smoke --case",
        "            \"${CMAKE_CURRENT_SOURCE_DIR}/tests/cases/${directory}\")",
        "    set_tests_properties(athena_feature_${case_id}_registry PROPERTIES",
        "        LABELS feature_registry)",
        "endforeach()",
        "",
    ]
    outputs[ROOT / "tests/feature_registry.cmake"] = "\n".join(cmake_lines)
    return outputs, entries


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--write", action="store_true")
    mode.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        outputs, entries = build_outputs()
        changed = []
        for path, content in outputs.items():
            previous = path.read_text(encoding="utf-8") if path.is_file() else None
            if previous != content:
                changed.append(path)
                if args.write:
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.write_text(content, encoding="utf-8", newline="\n")
        if args.check and changed:
            for path in changed[:20]:
                print("registry output differs: {}".format(path.relative_to(ROOT)))
            print("feature registry check failed: {} files differ".format(len(changed)))
            return 1
        print("feature registry: {} cases, {} generated files, {} changed".format(
            len(entries), len(outputs), len(changed)))
        print("status counts: {}".format({
            status: sum(case_status(group) == status for _, _, _, group in entries)
            for status in sorted({case_status(group) for _, _, _, group in entries})
        }))
    except (OSError, ValueError) as error:
        print("feature registry generation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
