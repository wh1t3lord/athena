#!/usr/bin/env python3
"""Validate Athena test and standards manifests without external packages."""

from pathlib import Path
import hashlib
import json
import re
import subprocess
import sys
import tempfile
import zlib

from png_rgba import decode_png, encode_png, fnv1a
from generate_feature_registry import (
    group_inventory, case_status, module_status, profile_status, profile_reference,
    css1_evidence, css1_record_evidence, css2_evidence, css2_record_evidence, css21_record_evidence,
    css3_record_evidence, html10_evidence, html20_evidence, html32_evidence, html401_evidence, xhtml_evidence,
    html50_evidence,
)
from html20_evidence import outputs as generate_html20_evidence
from html32_evidence import outputs as generate_html32_evidence
from html401_evidence import EXPECTED as HTML401_EXPECTED
from html401_evidence import outputs as generate_html401_evidence
from xhtml_evidence import EXPECTED as XHTML_EXPECTED
from xhtml_evidence import outputs as generate_xhtml_evidence
from html50_evidence import EXPECTED as HTML50_EXPECTED
from html50_evidence import outputs as generate_html50_evidence
from html50_forms_evidence import EXPECTED_BODY as HTML50_FORMS_BODY
from html50_forms_evidence import PACKAGE_BYTES as HTML50_FORMS_BYTES
from html50_forms_evidence import PACKAGE_ID as HTML50_FORMS_ID
from html50_forms_evidence import outputs as generate_html50_forms_evidence
from html50_values_evidence import EXPECTED_BODY as HTML50_VALUES_BODY
from html50_values_evidence import PACKAGE_BYTES as HTML50_VALUES_BYTES
from html50_values_evidence import PACKAGE_ID as HTML50_VALUES_ID
from html50_values_evidence import outputs as generate_html50_values_evidence
from html50_constraints_evidence import EXPECTED_INVALID as HTML50_CONSTRAINTS_INVALID
from html50_constraints_evidence import PACKAGE_BYTES as HTML50_CONSTRAINTS_BYTES
from html50_constraints_evidence import PACKAGE_ID as HTML50_CONSTRAINTS_ID
from html50_constraints_evidence import outputs as generate_html50_constraints_evidence
from html50_pattern_evidence import EXPECTED_INVALID as HTML50_PATTERN_INVALID
from html50_pattern_evidence import EXPECTED_UNSUPPORTED as HTML50_PATTERN_UNSUPPORTED
from html50_pattern_evidence import PACKAGE_BYTES as HTML50_PATTERN_BYTES
from html50_pattern_evidence import PACKAGE_ID as HTML50_PATTERN_ID
from html50_pattern_evidence import outputs as generate_html50_pattern_evidence
from html50_activated_evidence import PACKAGE_BYTES as HTML50_ACTIVATED_BYTES
from html50_activated_evidence import PACKAGE_ID as HTML50_ACTIVATED_ID
from html50_activated_evidence import outputs as generate_html50_activated_evidence
from html50_snapshot_evidence import PACKAGE_BYTES as HTML50_SNAPSHOT_BYTES
from html50_snapshot_evidence import PACKAGE_ID as HTML50_SNAPSHOT_ID
from html50_snapshot_evidence import outputs as generate_html50_snapshot_evidence
from html50_controls_evidence import PACKAGE_BYTES as HTML50_CONTROLS_BYTES
from html50_controls_evidence import PACKAGE_ID as HTML50_CONTROLS_ID
from html50_controls_evidence import RGBA_BYTES as HTML50_CONTROLS_RGBA_BYTES
from html50_controls_evidence import RGBA_ID as HTML50_CONTROLS_RGBA_ID
from html50_controls_evidence import outputs as generate_html50_controls_evidence
from html50_media_evidence import PACKAGE_BYTES as HTML50_MEDIA_BYTES
from html50_media_evidence import PACKAGE_ID as HTML50_MEDIA_ID
from html50_media_evidence import outputs as generate_html50_media_evidence
from html50_tokenizer_evidence import REVISION as HTML50_TOKENIZER_REVISION
from html50_tokenizer_evidence import outputs as generate_html50_tokenizer_evidence
from html50_adoption_evidence import REVISION as HTML50_ADOPTION_REVISION
from html50_adoption_evidence import outputs as generate_html50_adoption_evidence
from html50_fragment_evidence import REVISION as HTML50_FRAGMENT_REVISION
from html50_fragment_evidence import outputs as generate_html50_fragment_evidence
from html51_temporal_evidence import EXPECTED_BODY as HTML51_TEMPORAL_BODY
from html51_temporal_evidence import support_outputs as generate_html51_temporal_support
from html51_temporal_evidence import outputs as generate_html51_temporal_evidence
from html52_delta_evidence import EXPECTED_BODY as HTML52_DELTA_BODY
from html52_delta_evidence import support_outputs as generate_html52_delta_support
from html52_delta_evidence import outputs as generate_html52_delta_evidence
from html53_delta_evidence import EXPECTED_BODY as HTML53_DELTA_BODY
from html53_delta_evidence import support_outputs as generate_html53_delta_support
from html53_delta_evidence import outputs as generate_html53_delta_evidence
from dom_mutation_evidence import CHANGED as DOM_MUTATION_CHANGED_BODY
from dom_mutation_evidence import outputs as generate_dom_mutation_evidence
from comment_evidence import outputs as generate_comment_evidence
from html50_tree_evidence import REVISION as HTML50_TREE_REVISION
from html50_tree_evidence import outputs as generate_html50_tree_evidence
from html50_tree_evidence import metadata_content_id as html50_metadata_content_id
from html50_entity_evidence import outputs as generate_html50_entity_evidence
from html50_doctype_evidence import outputs as generate_html50_doctype_evidence
from css1_font_evidence import outputs as generate_css1_font_evidence
from css1_color_evidence import outputs as generate_css1_color_evidence
from css1_background_evidence import outputs as generate_css1_background_evidence
from css1_position_evidence import outputs as generate_css1_position_evidence
from css1_shorthand_evidence import outputs as generate_css1_shorthand_evidence
from css1_spacing_evidence import outputs as generate_css1_spacing_evidence
from css1_decoration_evidence import outputs as generate_css1_decoration_evidence
from css1_transform_evidence import outputs as generate_css1_transform_evidence
from css1_align_evidence import outputs as generate_css1_align_evidence
from css1_indent_evidence import outputs as generate_css1_indent_evidence
from css1_vertical_evidence import outputs as generate_css1_vertical_evidence
from css1_margin_evidence import outputs as generate_css1_margin_evidence
from css1_padding_evidence import outputs as generate_css1_padding_evidence
from css1_border_evidence import outputs as generate_css1_border_evidence
from css1_border_color_evidence import outputs as generate_css1_border_color_evidence
from css1_border_style_evidence import outputs as generate_css1_border_style_evidence
from css1_border_shorthand_evidence import outputs as generate_css1_border_shorthand_evidence
from css1_display_evidence import outputs as generate_css1_display_evidence
from css1_float_evidence import outputs as generate_css1_float_evidence
from css1_list_style_evidence import outputs as generate_css1_list_style_evidence
from css1_box_evidence import outputs as generate_css1_box_evidence
from css1_cascade_evidence import outputs as generate_css1_cascade_evidence
from css1_pseudo_evidence import outputs as generate_css1_pseudo_evidence
from css1_acceptance_evidence import outputs as generate_css1_acceptance_evidence
from css2_selectors_evidence import outputs as generate_css2_selectors_evidence
from css2_origins_evidence import outputs as generate_css2_origins_evidence
from css2_text_evidence import outputs as generate_css2_text_evidence
from css2_position_evidence import outputs as generate_css2_position_evidence
from css2_sizing_evidence import outputs as generate_css2_sizing_evidence
from css2_tables_evidence import outputs as generate_css2_tables_evidence
from css2_content_evidence import outputs as generate_css2_content_evidence
from css2_outline_evidence import outputs as generate_css2_outline_evidence
from css2_pages_evidence import outputs as generate_css2_pages_evidence
from css2_aural_evidence import outputs as generate_css2_aural_evidence
from css2_acceptance_evidence import outputs as generate_css2_acceptance_evidence
from css21_delta_evidence import outputs as generate_css21_delta_evidence
from css21_list_font_evidence import outputs as generate_css21_list_font_evidence
from css21_table_content_evidence import outputs as generate_css21_table_content_evidence
from css21_acceptance_evidence import outputs as generate_css21_acceptance_evidence
from css_syntax3_evidence import outputs as generate_css_syntax3_evidence
from css_values3_evidence import outputs as generate_css_values3_evidence
from css_namespaces3_evidence import outputs as generate_css_namespaces3_evidence
from css_grammar3_evidence import outputs as generate_css_grammar3_evidence
from css3_cascade_evidence import outputs as generate_css3_cascade_evidence
from selectors3_evidence import outputs as generate_selectors3_evidence
from conditional3_evidence import outputs as generate_conditional3_evidence
from css3_acceptance_evidence import outputs as generate_css3_acceptance_evidence
from css3_color_evidence import outputs as generate_css3_color_evidence
from background3_evidence import outputs as generate_background3_evidence
from border3_evidence import outputs as generate_border3_evidence
from font3_evidence import outputs as generate_font3_evidence
from text3_evidence import outputs as generate_text3_evidence
from decor3_evidence import outputs as generate_decor3_evidence
from box3_evidence import outputs as generate_box3_evidence
from sizing3_evidence import outputs as generate_sizing3_evidence
from display3_evidence import outputs as generate_display3_evidence
from inline3_evidence import outputs as generate_inline3_evidence
from position3_evidence import outputs as generate_position3_evidence
from overflow3_evidence import outputs as generate_overflow3_evidence
from fragmentation3_evidence import outputs as generate_fragmentation3_evidence
from lists3_evidence import outputs as generate_lists3_evidence
from content3_evidence import outputs as generate_content3_evidence
from table_display_evidence import outputs as generate_table_display_evidence
from writing3_evidence import outputs as generate_writing3_evidence
from ruby1_evidence import outputs as generate_ruby1_evidence
from logical1_evidence import outputs as generate_logical1_evidence
from logical1_edges_evidence import outputs as generate_logical1_edges_evidence
from logical1_borders_evidence import outputs as generate_logical1_borders_evidence
from logical1_radius_evidence import outputs as generate_logical1_radius_evidence
from logical1_keywords_evidence import outputs as generate_logical1_keywords_evidence
from flexbox1_evidence import outputs as generate_flexbox1_evidence
from flexbox1_items_evidence import outputs as generate_flexbox1_items_evidence
from flexbox1_intrinsic_evidence import outputs as generate_flexbox1_intrinsic_evidence
from flexbox1_writing_evidence import outputs as generate_flexbox1_writing_evidence
from flexbox1_min_size_evidence import outputs as generate_flexbox1_min_size_evidence
from flexbox1_margins_evidence import outputs as generate_flexbox1_margins_evidence
from flexbox1_vertical_margins_evidence import outputs as generate_flexbox1_vertical_margins_evidence
from flexbox1_anonymous_evidence import outputs as generate_flexbox1_anonymous_evidence
from flexbox1_baselines_evidence import outputs as generate_flexbox1_baselines_evidence
from flexbox1_static_position_evidence import outputs as generate_flexbox1_static_position_evidence
from flexbox1_scroll_evidence import outputs as generate_flexbox1_scroll_evidence
from flexbox1_content_basis_evidence import outputs as generate_flexbox1_content_basis_evidence
from flexbox1_column_content_evidence import outputs as generate_flexbox1_column_content_evidence
from flexbox1_nested_content_evidence import outputs as generate_flexbox1_nested_content_evidence
from flexbox1_inline_sequence_evidence import outputs as generate_flexbox1_inline_sequence_evidence
from flexbox1_vertical_intrinsic_evidence import outputs as generate_flexbox1_vertical_intrinsic_evidence
from flexbox1_vertical_static_evidence import outputs as generate_flexbox1_vertical_static_evidence
from flexbox1_deep_inline_evidence import outputs as generate_flexbox1_deep_inline_evidence
from grid1_explicit_evidence import outputs as generate_grid1_explicit_evidence
from grid1_spanning_evidence import outputs as generate_grid1_spanning_evidence
from grid1_named_evidence import outputs as generate_grid1_named_evidence
from grid1_implicit_evidence import outputs as generate_grid1_implicit_evidence
from grid1_order_evidence import outputs as generate_grid1_order_evidence
from grid1_fraction_evidence import outputs as generate_grid1_fraction_evidence
from grid1_repeat_evidence import outputs as generate_grid1_repeat_evidence
from grid1_intrinsic_evidence import outputs as generate_grid1_intrinsic_evidence
from grid1_alignment_evidence import outputs as generate_grid1_alignment_evidence
from grid1_auto_margins_evidence import outputs as generate_grid1_auto_margins_evidence
from grid1_baselines_evidence import outputs as generate_grid1_baselines_evidence
from grid1_writing_evidence import outputs as generate_grid1_writing_evidence
from grid1_acceptance_evidence import outputs as generate_grid1_acceptance_evidence
from grid1_upstream_evidence import outputs as generate_grid1_upstream_evidence
from grid1_vertical_baseline_evidence import outputs as generate_grid1_vertical_baseline_evidence
from transform2d_translate_evidence import outputs as generate_transform2d_translate_evidence
from transform2d_scale_evidence import outputs as generate_transform2d_scale_evidence
from transform2d_matrix_evidence import outputs as generate_transform2d_matrix_evidence
from animations1_evidence import outputs as generate_animations1_evidence
from transitions1_evidence import outputs as generate_transitions1_evidence
from damage_evidence import outputs as generate_damage_evidence
from media_queries_evidence import outputs as generate_media_queries_evidence
from variables1_evidence import outputs as generate_variables1_evidence
from containment_evidence import outputs as generate_containment_evidence
from willchange_evidence import outputs as generate_willchange_evidence
from multicol_evidence import outputs as generate_multicol_evidence
from multicol_balance_evidence import outputs as generate_multicol_balance_evidence
from multicol_rules_evidence import outputs as generate_multicol_rules_evidence
from regions_evidence import outputs as generate_regions_evidence
from shapes_evidence import outputs as generate_shapes_evidence
from document_evidence import outputs as generate_document_evidence

ROOT = Path(__file__).resolve().parents[1]
REQUIRED_README_SECTIONS = (
    "What is tested",
    "Expected behavior",
    "Pass criteria",
    "Run",
)
EXPECTED_LEVEL3 = {
    "css-align-3",
    "css-backgrounds-3",
    "css-block-3",
    "css-box-3",
    "css-break-3",
    "css-cascade-3",
    "css-color-3",
    "css-conditional-3",
    "css-contain-3",
    "css-content-3",
    "css-counter-styles-3",
    "css-display-3",
    "css-floats-3",
    "css-font-loading-3",
    "css-fonts-3",
    "css-gcpm-3",
    "css-grid-3",
    "css-images-3",
    "css-inline-3",
    "css-lists-3",
    "css-namespaces-3",
    "css-overflow-3",
    "css-page-3",
    "css-page-floats-3",
    "css-position-3",
    "css-sizing-3",
    "css-syntax-3",
    "css-tables-3",
    "css-text-3",
    "css-text-decor-3",
    "css-ui-3",
    "css-values-3",
    "css-writing-modes-3",
    "fill-stroke-3",
    "mediaqueries-3",
    "selectors-3",
}


def fail(message):
    raise ValueError(message)


def rows(path, field_count):
    result = []
    if not path.is_file():
        fail("missing file: {}".format(path))
    for number, raw in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        parts = [part.strip() for part in line.split("|")]
        if len(parts) != field_count:
            fail("{}:{}: expected {} fields, got {}".format(
                path, number, field_count, len(parts)))
        result.append(parts)
    return result


def validate_cases():
    entries = rows(ROOT / "tests/manifest.txt", 5)
    if not entries:
        fail("test manifest is empty")
    ids = [entry[0] for entry in entries]
    targets = [entry[1] for entry in entries]
    if len(ids) != len(set(ids)):
        fail("duplicate test ID")
    if len(targets) != len(set(targets)):
        fail("duplicate test target")

    registered = set()
    for test_id, target, directory, mode, purpose in entries:
        if not re.fullmatch(r"[0-9]{6}", test_id):
            fail("invalid test ID: " + test_id)
        if not re.fullmatch(r"[A-Za-z0-9_]+", target):
            fail("invalid target name: " + target)
        if not directory.startswith(test_id + "_"):
            fail("case directory does not match ID: " + directory)
        if not mode or not purpose:
            fail("empty mode or purpose: " + test_id)
        case = ROOT / "tests/cases" / directory
        if not case.is_dir():
            fail("missing case directory: " + str(case))
        readme = case / "README.md"
        if not readme.is_file():
            fail("missing README: " + str(readme))
        text = readme.read_text(encoding="utf-8")
        if not text.startswith("# " + test_id):
            fail("README title does not match ID: " + str(readme))
        for section in REQUIRED_README_SECTIONS:
            if section not in text:
                fail("{}: missing section {}".format(readme, section))
        registered.add(directory)

    for case in (ROOT / "tests/cases").iterdir():
        if case.is_dir() and re.match(r"^[0-9]{6}_", case.name):
            if case.name not in registered:
                fail("unregistered case: " + case.name)
    return entries


def validate_coverage(case_entries):
    entries = rows(ROOT / "tests/standards/coverage.txt", 8)
    case_ids = {entry[0] for entry in case_entries}
    unique = set()
    for entry in entries:
        standard, revision, feature, prop, behavior, case_id, status, reference = entry
        if not all((standard, revision, feature, prop, behavior, reference)):
            fail("empty coverage field for case " + case_id)
        if case_id not in case_ids:
            fail("coverage references an unknown test case: " + case_id)
        if status not in ("IMPLEMENTING", "PASS", "FAIL") and not status.startswith("N/A:"):
            fail("unsupported coverage status for case " + case_id + ": " + status)
        if status == "PASS" and "BRAVE_LOCAL" not in reference and "SPEC_GOLDEN" not in reference:
            fail("visual PASS requires pinned BRAVE_LOCAL or SPEC_GOLDEN evidence: " + case_id)
        if status.startswith("N/A:") and not status[4:].strip():
            fail("N/A coverage requires a machine-readable reason: " + case_id)
        if prop.startswith("N/A:") and not prop[4:].strip():
            fail("N/A property requires a machine-readable reason: " + case_id)
        identity = tuple(entry[:6])
        if identity in unique:
            fail("duplicate coverage behavior for case " + case_id)
        unique.add(identity)
    for required in ("000042", "000043", "000044", "000045"):
        if required not in {entry[5] for entry in entries}:
            fail("missing renderer coverage mapping: " + required)
    return entries


def validate_standards():
    result = {}
    for name in ("html", "css", "rml"):
        entries = rows(ROOT / "tests/standards" / (name + ".txt"), 6)
        ids = [entry[0] for entry in entries]
        if len(ids) != len(set(ids)):
            fail("duplicate " + name + " ID")
        for entry in entries:
            if not entry[3].startswith("https://"):
                fail("invalid publication URL: " + entry[3])
            if not entry[5].startswith((
                    "PLANNED", "IMPLEMENTING", "PASS", "FAIL",
                    "N/A:", "BLOCKED:")):
                fail("invalid implementation status: " + entry[5])
        result[name] = entries

    css_sources = {entry[4] for entry in result["css"]}
    missing = EXPECTED_LEVEL3 - css_sources
    if missing:
        fail("missing Level 3 modules: " + ", ".join(sorted(missing)))

    references = rows(ROOT / "tests/standards/references.txt", 4)
    reference_ids = {entry[0] for entry in references}
    for required in ("CSSWG_DRAFTS", "WHATWG_HTML", "WPT", "RMLUI", "RMLUI_DOC"):
        if required not in reference_ids:
            fail("missing reference: " + required)
    for entry in references:
        if entry[0] in ("CSSWG_DRAFTS", "WHATWG_HTML", "WPT", "RMLUI", "RMLUI_DOC"):
            if not re.fullmatch(r"[0-9a-f]{40}", entry[1]):
                fail("invalid source commit: " + entry[0])
    return result


def validate_ide_solutions():
    expected = {
        "vs13": ("v120", 482),
        "vs17": ("v141", 482),
        "vs19": ("v142", 550),
        "vs22": ("v143", 550),
        "vs26": ("v145", 550),
    }
    absolute_posix = ROOT.as_posix()
    absolute_windows = absolute_posix.replace("/", "\\")
    for version, (toolset, project_count) in expected.items():
        directory = ROOT / "ide" / "vs" / version
        solution = directory / "athena.sln"
        if not solution.is_file():
            fail("missing committed solution: " + str(solution))
        projects = list(directory.glob("*.vcxproj"))
        if len(projects) != project_count:
            fail("{}: expected {} projects, got {}".format(
                version, project_count, len(projects)))
        for path in projects + [solution]:
            text = path.read_text(encoding="utf-8")
            if absolute_posix in text or absolute_windows in text:
                fail("absolute repository path in " + str(path))
            if version != path.parent.name:
                fail("solution directory mismatch: " + str(path))
            if path.suffix == ".vcxproj":
                if "<PlatformToolset>" + toolset + "</PlatformToolset>" not in text:
                    fail("wrong toolset in " + str(path))
                if "build\\ide\\" + version not in text:
                    fail("build output is outside expected directory: " + str(path))
    return len(expected)


def golden_fields(directory, manifest_name="manifest.txt"):
    fields = {}
    for number, raw in enumerate((directory / manifest_name).read_text(
            encoding="utf-8").splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if "=" not in line:
            fail("invalid golden manifest line: {}".format(number))
        key, value = line.split("=", 1)
        if key in fields:
            fail("duplicate golden manifest key: " + key)
        fields[key] = value
    return fields


def validate_golden(case_name, binary_name, manifest_name="manifest.txt"):
    directory = ROOT / "tests/cases" / case_name / "golden"
    fields = golden_fields(directory, manifest_name)
    required = ("format_major", "format_minor", "format_patch",
                "serialization_abi", "directory_version", "size", "fnv1a", "source")
    for key in required:
        if key not in fields:
            fail("missing golden manifest key: " + key)
    if not (ROOT / fields["source"]).is_file():
        fail("golden source manifest is missing: " + fields["source"])
    binary_path = ROOT / fields["package"] if "package" in fields else directory / binary_name
    binary = binary_path.read_bytes()
    expected_size = int(fields["size"], 0)
    if len(binary) != expected_size:
        fail("golden size mismatch: expected {}, got {}".format(
            expected_size, len(binary)))
    content_id = 2166136261
    for value in binary:
        content_id = ((content_id ^ value) * 16777619) & 0xFFFFFFFF
    expected_id = int(fields["fnv1a"], 0)
    if content_id != expected_id:
        fail("golden content ID mismatch: expected 0x{:08X}, got 0x{:08X}".format(
            expected_id, content_id))
    if binary[:4] != b"ATHB":
        fail("golden magic mismatch")
    versions = (("format_major", 6), ("format_minor", 8), ("format_patch", 10),
                ("serialization_abi", 12), ("directory_version", 14))
    for key, offset in versions:
        actual = int.from_bytes(binary[offset:offset + 2], "little")
        expected = int(fields[key], 0)
        if actual != expected:
            fail("golden {} mismatch: expected {}, got {}".format(
                key, expected, actual))
    return expected_size, expected_id


def validate_stream_sidecar():
    directory = ROOT / "tests/cases/000036_semantic_stream/golden"
    fields = golden_fields(directory)
    for key in ("sidecar", "sidecar_size", "sidecar_fnv1a",
                "chunk_bytes", "chunk_count"):
        if key not in fields:
            fail("missing streamed golden manifest key: " + key)
    if fields["sidecar"] != "stream-v1.athb.chunks":
        fail("unexpected streamed sidecar name: " + fields["sidecar"])
    binary = (directory / fields["sidecar"]).read_bytes()
    expected_size = int(fields["sidecar_size"], 0)
    if len(binary) != expected_size:
        fail("stream sidecar size mismatch: expected {}, got {}".format(
            expected_size, len(binary)))
    content_id = 2166136261
    for value in binary:
        content_id = ((content_id ^ value) * 16777619) & 0xFFFFFFFF
    expected_id = int(fields["sidecar_fnv1a"], 0)
    if content_id != expected_id:
        fail("stream sidecar content ID mismatch: expected 0x{:08X}, got 0x{:08X}".format(
            expected_id, content_id))
    if binary[:4] != b"ATCH":
        fail("stream sidecar magic mismatch")
    version = int.from_bytes(binary[4:6], "little")
    count = int.from_bytes(binary[6:8], "little")
    payload_size = int.from_bytes(binary[8:12], "little")
    if version != 1 or count != int(fields["chunk_count"], 0):
        fail("stream sidecar version/chunk count mismatch")
    if payload_size != expected_size - 16:
        fail("stream sidecar payload size mismatch")
    if int(fields["chunk_bytes"], 0) != 256:
        fail("unexpected streamed chunk size: " + fields["chunk_bytes"])
    return expected_size, expected_id, count


def validate_layout_profile():
    directory = ROOT / "tests/cases/000038_layout_image/golden"
    fields = golden_fields(directory)
    required = ("layout_version", "layout_profile", "viewport_width",
                "viewport_height", "font_size", "boxes", "texts", "glyphs")
    for key in required:
        if key not in fields:
            fail("missing layout golden manifest key: " + key)
    binary = (directory / "layout-v1.athb").read_bytes()
    directory_size = int.from_bytes(binary[60:62], "little")
    payload = binary[64:]
    sections = {}
    for offset in range(0, directory_size, 24):
        record = payload[offset:offset + 24]
        section_id = int.from_bytes(record[0:2], "little")
        sections[section_id] = {
            "stride": int.from_bytes(record[6:8], "little"),
            "offset": int.from_bytes(record[8:12], "little"),
            "size": int.from_bytes(record[12:16], "little"),
            "count": int.from_bytes(record[16:18], "little"),
        }
    expected = ((5, 72, "boxes"), (24, 28, "texts"),
                (25, 16, "glyphs"), (26, 16, None))
    for section_id, stride, count_key in expected:
        if section_id not in sections:
            fail("missing layout section: {}".format(section_id))
        section = sections[section_id]
        expected_count = int(fields[count_key], 0) if count_key else 1
        if section["stride"] != stride or section["count"] != expected_count:
            fail("layout section {} stride/count mismatch".format(section_id))
        if section["size"] != stride * expected_count:
            fail("layout section {} byte size mismatch".format(section_id))
    profile_section = sections[26]
    start = profile_section["offset"]
    profile = payload[start:start + 16]
    actual = (int.from_bytes(profile[0:2], "little"),
              int.from_bytes(profile[2:4], "little"),
              int.from_bytes(profile[4:6], "little"),
              int.from_bytes(profile[6:8], "little"),
              int.from_bytes(profile[8:10], "little"),
              int.from_bytes(profile[10:12], "little"),
              int.from_bytes(profile[12:16], "little"))
    wanted = tuple(int(fields[key], 0) for key in required[:5]) + (0, 0)
    if actual != wanted:
        fail("layout environment profile mismatch: {} != {}".format(actual, wanted))
    return tuple(int(fields[key], 0) for key in
                 ("boxes", "texts", "glyphs", "viewport_width",
                  "viewport_height", "font_size"))


def validate_paint_frame():
    directory = ROOT / "tests/cases/000040_paint_frame/golden"
    fields = golden_fields(directory)
    required = ("paint_version", "commands", "batches", "clips")
    for key in required:
        if key not in fields:
            fail("missing paint golden manifest key: " + key)
    binary = (directory / "paint-v1.athb").read_bytes()
    directory_size = int.from_bytes(binary[60:62], "little")
    payload = binary[64:]
    sections = {}
    for offset in range(0, directory_size, 24):
        record = payload[offset:offset + 24]
        section_id = int.from_bytes(record[0:2], "little")
        sections[section_id] = {
            "version": int.from_bytes(record[4:6], "little"),
            "stride": int.from_bytes(record[6:8], "little"),
            "offset": int.from_bytes(record[8:12], "little"),
            "size": int.from_bytes(record[12:16], "little"),
            "count": int.from_bytes(record[16:18], "little"),
        }
    expected = ((6, 32, "commands"), (27, 12, "batches"), (28, 24, "clips"))
    for section_id, stride, count_key in expected:
        if section_id not in sections:
            fail("missing paint section: {}".format(section_id))
        section = sections[section_id]
        expected_count = int(fields[count_key], 0)
        if section["version"] != int(fields["paint_version"], 0):
            fail("paint section {} version mismatch".format(section_id))
        if section["stride"] != stride or section["count"] != expected_count:
            fail("paint section {} stride/count mismatch".format(section_id))
        if section["size"] != stride * expected_count:
            fail("paint section {} byte size mismatch".format(section_id))
    clip_section = sections[28]
    nested = payload[clip_section["offset"] + 24:clip_section["offset"] + 48]
    if (int.from_bytes(nested[16:18], "little") != 9 or
            int.from_bytes(nested[18:20], "little") != 0 or
            int.from_bytes(nested[20:22], "little") != 1 or
            nested[12:16] != b"\0\0\0\0"):
        fail("nested paint clip geometry/parent mismatch")
    return tuple(int(fields[key], 0) for key in required[1:])


def validate_reference_png():
    directory = ROOT / "tests/cases/000042_reference_offscreen/golden"
    fields = golden_fields(directory)
    required = ("width", "height", "channels", "stride", "rgba_size",
                "rgba_fnv1a", "png_size", "png_fnv1a", "pixel_tolerance",
                "commands", "batches", "draw_calls", "source", "package")
    for key in required:
        if key not in fields:
            fail("missing reference image manifest key: " + key)
    if not (ROOT / fields["source"]).is_file() or not (ROOT / fields["package"]).is_file():
        fail("reference image source or package is missing")
    binary = (directory / "reference.png").read_bytes()
    if len(binary) != int(fields["png_size"], 0) or fnv1a(binary) != int(fields["png_fnv1a"], 0):
        fail("reference PNG size/content ID mismatch")
    width, height, stride, decoded = decode_png(directory / "reference.png")
    if (width, height, stride) != (int(fields["width"], 0),
            int(fields["height"], 0), int(fields["stride"], 0)):
        fail("reference image dimensions or stride mismatch")
    if len(decoded) != int(fields["rgba_size"], 0):
        fail("decoded reference RGBA byte count mismatch")
    rgba_id = 2166136261
    for value in decoded:
        rgba_id = ((rgba_id ^ value) * 16777619) & 0xFFFFFFFF
    if rgba_id != int(fields["rgba_fnv1a"], 0):
        fail("decoded reference RGBA hash mismatch: 0x{:08X}".format(rgba_id))
    if int(fields["pixel_tolerance"], 0) != 0:
        fail("reference image requires zero pixel tolerance")
    return width, height, rgba_id


def validate_source_to_pixel():
    case = "000047_source_to_pixel"
    directory = ROOT / "tests/cases" / case / "golden"
    validate_golden(case, "source-to-pixel-v1.athb")
    fields = golden_fields(directory)
    required = ("rgba_fnv1a", "athena_png_sha256", "brave_png_sha256",
                "diff_png_sha256", "different_pixels", "max_channel_delta",
                "total_channel_delta", "pixel_tolerance", "browser_version", "capture")
    for key in required:
        if key not in fields:
            fail("missing source-to-pixel manifest key: " + key)
    browser = json.loads((directory / "browser.json").read_text(encoding="utf-8"))
    comparison = json.loads((directory / "comparison.json").read_text(encoding="utf-8"))
    if browser.get("browser_version") != fields["browser_version"]:
        fail("Brave version differs between manifest and capture metadata")
    if browser.get("capture") != fields["capture"] or browser.get("capture") != "Page.captureScreenshot":
        fail("unexpected browser capture method")
    if (browser.get("width"), browser.get("height"), browser.get("device_scale_factor")) != (640, 480, 1.0):
        fail("browser viewport/DPR mismatch")
    if browser.get("html") != "tests/cases/000047_source_to_pixel/input/index.html":
        fail("browser capture must use the relative fixture path")
    athena_file = (directory / "athena.png").read_bytes()
    brave_file = (directory / "brave.png").read_bytes()
    diff_file = (directory / "diff.png").read_bytes()
    if browser.get("png_sha256") != hashlib.sha256(brave_file).hexdigest():
        fail("browser capture SHA-256 mismatch")
    if browser.get("png_bytes") != len(brave_file):
        fail("browser capture byte count mismatch")
    for name, binary in (("athena", athena_file), ("brave", brave_file), ("diff", diff_file)):
        key = name + "_png_sha256"
        if comparison.get(key) != fields[key] or comparison.get(key) != hashlib.sha256(binary).hexdigest():
            fail(name + " PNG SHA-256 mismatch")
    width, height, stride, athena = decode_png(directory / "athena.png")
    brave_width, brave_height, brave_stride, brave = decode_png(directory / "brave.png")
    if (width, height, stride) != (640, 480, 2560) or \
            (brave_width, brave_height, brave_stride) != (width, height, stride):
        fail("source-to-pixel dimensions or stride mismatch")
    if athena != brave:
        fail("Athena and Brave pixels differ for the zero-tolerance fixture")
    rgba_id = fnv1a(athena)
    if rgba_id != int(fields["rgba_fnv1a"], 0) or \
            comparison.get("athena_rgba_fnv1a") != fields["rgba_fnv1a"] or \
            comparison.get("brave_rgba_fnv1a") != fields["rgba_fnv1a"]:
        fail("source-to-pixel RGBA hash mismatch")
    diff_width, diff_height, diff_stride, diff = decode_png(directory / "diff.png")
    if (diff_width, diff_height, diff_stride) != (width, height, stride):
        fail("source-to-pixel diff dimensions mismatch")
    if any(diff[index:index + 4] != b"\0\0\0\xFF" for index in range(0, len(diff), 4)):
        fail("source-to-pixel diff contains a mismatch marker")
    for key in ("different_pixels", "max_channel_delta", "total_channel_delta", "pixel_tolerance"):
        if int(fields[key], 0) != 0 or comparison.get(key) != 0:
            fail("source-to-pixel requires zero difference/tolerance: " + key)
    with tempfile.TemporaryDirectory(prefix="athena-png-check-") as temporary:
        temporary = Path(temporary)
        altered = bytearray(athena)
        altered[0] ^= 1
        altered_path = temporary / "altered.png"
        altered_path.write_bytes(encode_png(width, height, bytes(altered)))
        diff_path = temporary / "diff.png"
        metadata_path = temporary / "comparison.json"
        result = subprocess.run([
            sys.executable, str(ROOT / "tools/compare_png.py"),
            "--athena", str(altered_path), "--brave", str(directory / "brave.png"),
            "--diff", str(diff_path), "--metadata", str(metadata_path),
            "--tolerance", "0", "--require-equal",
        ], cwd=str(ROOT), stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            text=True, check=False)
        if result.returncode != 2:
            fail("comparator did not reject a one-channel mismatch: " + result.stdout)
        mismatch = json.loads(metadata_path.read_text(encoding="utf-8"))
        if (mismatch.get("different_pixels"), mismatch.get("max_channel_delta"),
                mismatch.get("total_channel_delta")) != (1, 1, 1):
            fail("comparator mismatch metrics are incorrect")
        _, _, _, mismatch_pixels = decode_png(diff_path)
        if mismatch_pixels[:4] != b"\xFF\x00\xFF\xFF" or \
                any(mismatch_pixels[index:index + 4] != b"\0\0\0\xFF"
                    for index in range(4, len(mismatch_pixels), 4)):
            fail("comparator mismatch markers are incorrect")
    return width, height, rgba_id


def validate_zoom_visual(case, binary_name, manifest_name, percent, suffix="", lines=None):
    directory = ROOT / "tests/cases" / case / "golden"
    validate_golden(case, binary_name, manifest_name)
    fields = golden_fields(directory, manifest_name)
    browser = json.loads((directory / ("browser" + suffix + ".json")).read_text(
        encoding="utf-8"))
    comparison = json.loads((directory / ("comparison" + suffix + ".json")).read_text(
        encoding="utf-8"))
    if int(fields["zoom_percent"], 0) != percent or browser.get("zoom_percent") != float(percent):
        fail("zoom percent mismatch in " + case)
    expected_factor = {33: 1 / 3, 67: 2 / 3, 133: 4 / 3, 140: 1.4}.get(
        percent, percent / 100)
    if abs(browser.get("actual_zoom_factor", 0.0) - expected_factor) > 0.0001 or \
            not browser.get("from_surface") or browser.get("zoom_driver") not in \
            ("native-win32-command", "native-win32-ctrl"):
        fail("invalid native zoom provenance in " + case)
    if browser.get("browser_version") != fields["browser_version"] or \
            browser.get("capture") != fields["capture"] or \
            browser.get("zoom_driver") != fields["zoom_driver"]:
        fail("browser metadata mismatch in " + case)
    for name in ("athena", "brave", "diff"):
        binary = (directory / (name + suffix + ".png")).read_bytes()
        if hashlib.sha256(binary).hexdigest() != comparison[name + "_png_sha256"] or \
                fields[name + "_png_sha256"] != comparison[name + "_png_sha256"]:
            fail(name + " PNG hash mismatch in " + case)
    width, height, stride, athena = decode_png(directory / ("athena" + suffix + ".png"))
    brave_width, brave_height, brave_stride, brave = decode_png(
        directory / ("brave" + suffix + ".png"))
    if (width, height, stride) != (640, 480, 2560) or \
            (brave_width, brave_height, brave_stride) != (width, height, stride) or \
            athena != brave:
        fail("zoom pixel mismatch in " + case)
    rgba_id = "0x{:08X}".format(fnv1a(athena))
    if rgba_id != fields["rgba_fnv1a"] or comparison["athena_rgba_fnv1a"] != rgba_id or \
            comparison["brave_rgba_fnv1a"] != rgba_id:
        fail("zoom RGBA hash mismatch in " + case)
    for key in ("different_pixels", "max_channel_delta", "total_channel_delta", "pixel_tolerance"):
        if int(fields[key], 0) != 0 or comparison[key] != 0:
            fail("zoom requires zero tolerance in " + case)
    layout = browser["page_metrics"]["cssLayoutViewport"]
    numerator, denominator = {33: (1, 3), 67: (2, 3), 133: (4, 3), 140: (7, 5)}.get(
        percent, (percent, 100))
    expected = (640 * denominator // numerator, 480 * denominator // numerator)
    if (layout["clientWidth"], layout["clientHeight"]) != expected or \
            (int(fields["css_viewport_width"], 0), int(fields["css_viewport_height"], 0)) != expected:
        fail("effective viewport mismatch in " + case)
    if percent == 100 and rgba_id != "0x1840DDC5" and lines is None:
        fail("100 percent identity changed in " + case)
    if lines is not None and (len(browser["text_rects"]) != lines or
            int(fields["browser_text_rects"], 0) != lines or
            int(fields["expected_lines"], 0) != lines):
        fail("wrapping line count mismatch in " + case)


def validate_zoom_cases():
    cases = ((48, 25), (49, 50), (50, 75), (51, 100), (52, 125), (53, 150),
             (54, 200), (55, 250), (56, 300), (57, 400), (58, 500))
    for case_id, percent in cases:
        case = "{:06d}_zoom_{:03d}".format(case_id, percent)
        validate_zoom_visual(case, "zoom-variants-v1.athb", "manifest.txt", percent)
    interactive = json.loads((ROOT / "tests/cases/000048_zoom_025/golden/interactive.json").read_text(
        encoding="utf-8"))
    if len(interactive) != 8:
        fail("eight additional interactive zoom references are required")
    for entry in interactive:
        percent = entry["percent"]
        if percent in {selected[1] for selected in cases}:
            fail("unexpected numbered-case duplication in interactive references")
        comparison = entry["comparison"]
        if comparison["different_pixels"] != 0 or comparison["max_channel_delta"] != 0:
            fail("interactive zoom mismatch at {} percent".format(percent))
        browser = entry["browser"]
        if browser["zoom_driver"] not in ("native-win32-command", "native-win32-ctrl"):
            fail("invalid interactive zoom driver")
    for percent, lines in ((100, 3), (125, 6)):
        validate_zoom_visual("000061_zoom_wrapping", "wrapping-v1.athb",
            "manifest-{}.txt".format(percent), percent,
            suffix="-{}".format(percent), lines=lines)
    return len(cases) + len(interactive) + 2


def validate_html10():
    case = "001157_html10_draft"
    directory = ROOT / "tests/cases" / case / "golden"
    package_size, package_id = validate_golden(case, "html10-v1.athb")
    if (package_size, package_id) != (17024, 0xC8117CFE):
        fail("HTML 1.0 package size/content ID changed without reviewed evidence")
    fields = golden_fields(directory)
    counts = {"nodes": 121, "boxes": 45, "texts": 43, "glyphs": 297,
              "commands": 49, "batches": 12, "clips": 0}
    for key, expected in counts.items():
        if int(fields[key], 0) != expected:
            fail("HTML 1.0 count mismatch: " + key)
    for key, expected in (("html_profile", 1), ("css_profile", 1), ("feature_id", 32),
                          ("sections", 25), ("documents", 1), ("sources", 3),
                          ("sequential_reads", 2), ("width", 640), ("height", 480),
                          ("channels", 4), ("stride", 2560), ("rgba_size", 1228800),
                          ("pixel_tolerance", 0)):
        if int(fields[key], 0) != expected:
            fail("HTML 1.0 manifest field mismatch: " + key)
    if fields["feature_presence"] != "optional" or fields["status"] != "PASS":
        fail("HTML 1.0 feature presence/status mismatch")
    binary = (directory / "html10-v1.athb").read_bytes()
    if int.from_bytes(binary[24:26], "little") != 1 or \
            int.from_bytes(binary[26:28], "little") != 1 or \
            int.from_bytes(binary[40:42], "little") & 1 == 0:
        fail("HTML 1.0 binary profile or optional feature bit mismatch")
    png = (directory / "html10-v1.png").read_bytes()
    if len(png) != int(fields["png_size"], 0) or fnv1a(png) != int(fields["png_fnv1a"], 0):
        fail("HTML 1.0 PNG size/content ID mismatch")
    width, height, stride, rgba = decode_png(directory / "html10-v1.png")
    if (width, height, stride) != (640, 480, 2560) or len(rgba) != 1228800:
        fail("HTML 1.0 reference dimensions mismatch")
    rgba_id = fnv1a(rgba)
    if rgba_id != 0x564B5E3A or rgba_id != int(fields["rgba_fnv1a"], 0):
        fail("HTML 1.0 reference RGBA hash mismatch")
    evidence = json.loads((directory / "html10-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_1_0" or \
            evidence["status"] != "PASS":
        fail("HTML 1.0 evidence identity/status mismatch")
    reference = evidence["reference"]
    if reference["kind"] != "SPEC_GOLDEN" or \
            reference["publication"] != "https://www.w3.org/MarkUp/draft-ietf-iiir-html-01.txt" or \
            reference["revision"] != "draft-ietf-iiir-html-01; June 1993; draft version 1.2" or \
            reference["source_sha256"] != "77e9ffd0d0433da9e4f7c525c6ed7f204ad804d877063e3c8eceaca09d1c8908":
        fail("HTML 1.0 historical source provenance mismatch")
    inventory = json.loads((ROOT / "tests/standards/inventory.json").read_text(encoding="utf-8"))
    html1 = next(item for item in inventory["html"] if item["id"] == "HTML_1_0")
    names = [item["name"] for item in html1["elements"]]
    if len(names) != 44 or evidence["element_coverage"]["names"] != names or \
            evidence["element_coverage"]["count"] != 44:
        fail("HTML 1.0 element inventory/evidence mismatch")
    if set(evidence["element_coverage"]["empty"]) != {
            "isindex", "nextid", "link", "base", "img", "p", "dt", "dd", "li", "plaintext"}:
        fail("HTML 1.0 EMPTY element evidence mismatch")
    if evidence["document_behaviors"] != {"document-parsing": "000322", "dom-tree": "000323",
            "encoding": "000324", "navigation": "000325"}:
        fail("HTML 1.0 document behavior evidence mismatch")
    for key in ("bytes", "fnv1a", "html_profile", "css_profile", "feature_id",
                "feature_presence", "sections", "documents", "sources", "sequential_reads"):
        manifest_key = "size" if key == "bytes" else key
        expected = fields[manifest_key] if key in ("fnv1a", "feature_presence") else \
            int(fields[manifest_key], 0)
        if evidence["package"][key] != expected:
            fail("HTML 1.0 JSON/manifest package mismatch: " + key)
    for key, value in counts.items():
        if evidence["package"][key] != value:
            fail("HTML 1.0 JSON count mismatch: " + key)
    if evidence["render"]["rgba_fnv1a"] != "0x564B5E3A" or \
            evidence["render"]["pixel_tolerance"] != 0 or \
            evidence["render"]["png_bytes"] != len(png) or \
            evidence["render"]["png_fnv1a"] != fields["png_fnv1a"]:
        fail("HTML 1.0 JSON rendering evidence mismatch")
    if evidence["validation"]["rejection_inputs"] != 22 or \
            evidence["validation"]["matrix_rejection_inputs"] != 19 or \
            not evidence["validation"]["nul_rejection"] or \
            not evidence["validation"]["latin1_decode"] or \
            not evidence["validation"]["image_pixel"] or \
            evidence["validation"]["old_style_nodes"] != 14 or \
            evidence["validation"]["old_style_texts"] != 6 or \
            evidence["validation"]["navigation_documents"] != 2:
        fail("HTML 1.0 behavioral validation evidence mismatch")
    if evidence["embedded_image"] != {
            "path": "tests/cases/001157_html10_draft/input/pixel.rgba",
            "rgba": "0x41424344", "intrinsic_width": 1, "intrinsic_height": 1,
            "dependency": "index.html -> pixel.rgba (uses, prefetch)"}:
        fail("HTML 1.0 embedded image evidence mismatch")
    for name, item in evidence["inputs"].items():
        data = (ROOT / item["path"]).read_bytes()
        if item["fnv1a"] != "0x{:08X}".format(fnv1a(data)):
            fail("HTML 1.0 input hash mismatch: " + name)
    return package_size, package_id, rgba_id


def validate_html20():
    case = "001160_html20_forms"
    directory = ROOT / "tests/cases" / case / "golden"
    main = validate_golden(case, "forms-v1.athb")
    fallback = validate_golden(case, "fallback-v1.athb", "fallback-manifest.txt")
    if main != (10240, 0xBE6355F4) or fallback != (3776, 0x11F8EDEC):
        fail("HTML 2.0 package size/content ID changed without reviewed evidence")
    for manifest_name, counts in (
            ("manifest.txt", {"nodes": 65, "boxes": 26, "texts": 33, "glyphs": 132,
                              "commands": 45, "batches": 21, "clips": 0}),
            ("fallback-manifest.txt", {"nodes": 30, "boxes": 8, "texts": 5, "glyphs": 22,
                                       "commands": 10, "batches": 8, "clips": 0})):
        fields = golden_fields(directory, manifest_name)
        for key, expected in counts.items():
            if int(fields[key], 0) != expected:
                fail("HTML 2.0 count mismatch: " + key)
        for key, expected in (("html_profile", 2), ("css_profile", 4), ("feature_id", 34),
                              ("sections", 23), ("documents", 1), ("sources", 2),
                              ("sequential_reads", 2), ("width", 640), ("height", 480),
                              ("channels", 4), ("stride", 2560), ("rgba_size", 1228800),
                              ("pixel_tolerance", 0)):
            if int(fields[key], 0) != expected:
                fail("HTML 2.0 manifest field mismatch: " + key)
        if fields["feature_presence"] != "optional" or fields["status"] != "PASS":
            fail("HTML 2.0 feature presence/status mismatch")
    for filename in ("forms-v1.athb", "fallback-v1.athb"):
        binary = (directory / filename).read_bytes()
        if int.from_bytes(binary[24:26], "little") != 2 or \
                int.from_bytes(binary[26:28], "little") != 4 or \
                int.from_bytes(binary[40:42], "little") & 4 == 0:
            fail("HTML 2.0 binary profile or optional feature bit mismatch")
    decoded = []
    for filename, rgba_id in (("forms-v1.png", 0x34870B45),
                              ("fallback-v1.png", 0xC8D915C5)):
        fields = golden_fields(directory, "manifest.txt" if filename == "forms-v1.png"
                               else "fallback-manifest.txt")
        png = (directory / filename).read_bytes()
        if len(png) != int(fields["png_size"], 0) or \
                fnv1a(png) != int(fields["png_fnv1a"], 0):
            fail("HTML 2.0 PNG size/content ID mismatch")
        width, height, stride, rgba = decode_png(directory / filename)
        if (width, height, stride) != (640, 480, 2560) or len(rgba) != 1228800 or \
                fnv1a(rgba) != rgba_id or fnv1a(rgba) != int(fields["rgba_fnv1a"], 0):
            fail("HTML 2.0 decoded RGBA evidence mismatch")
        decoded.append(rgba)
    generated = generate_html20_evidence(decoded[0], decoded[1])
    for path, content in generated.items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 2.0 reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "forms-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_2_0_FORMS_AND_DOCUMENT_STRUCTURE" or \
            evidence["status"] != "PASS":
        fail("HTML 2.0 evidence identity/status mismatch")
    reference = evidence["reference"]
    if reference["kind"] != "SPEC_GOLDEN" or \
            reference["publication"] != "https://www.rfc-editor.org/rfc/rfc1866.txt" or \
            reference["source_sha256"] != "fb868a2d946c25b621ee8afaa1cbf0e4d609ffc26f88bcd188f9684e9be7152c":
        fail("HTML 2.0 historical source provenance mismatch")
    forms = evidence["form_submission"]
    if forms["main"]["field_count"] != 7 or forms["fallback"]["field_count"] != 6 or \
            not forms["caller_output_bounded"] or forms["allocations"] != 0:
        fail("HTML 2.0 FORM evidence mismatch")
    if evidence["validation"]["rejection_inputs"] != 26 or \
            not evidence["validation"]["malformed_utf8_rejected"] or \
            not evidence["validation"]["deterministic_rebuild"] or \
            not evidence["validation"]["nested_first_radio_selected"] or \
            not evidence["validation"]["hidden_has_no_layout_box"]:
        fail("HTML 2.0 behavioral validation evidence mismatch")
    for name, item in evidence["inputs"].items():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 2.0 input hash mismatch: " + name)
    return main[0], main[1], fallback[0], fallback[1], decoded


def validate_html32():
    case = "001161_html32_tables"
    directory = ROOT / "tests/cases" / case / "golden"
    package_size, package_id = validate_golden(case, "tables-v1.athb")
    if (package_size, package_id) != (26048, 0xE5AB314F):
        fail("HTML 3.2 package size/content ID changed without reviewed evidence")
    fields = golden_fields(directory)
    counts = {"nodes": 192, "boxes": 69, "texts": 81, "glyphs": 398,
              "commands": 96, "batches": 26, "clips": 0}
    for key, expected in counts.items():
        if int(fields[key], 0) != expected:
            fail("HTML 3.2 count mismatch: " + key)
    for key, expected in (("html_profile", 3), ("css_profile", 4), ("feature_id", 35),
                          ("sections", 25), ("documents", 1), ("sources", 3),
                          ("sequential_reads", 2), ("width", 640), ("height", 480),
                          ("channels", 4), ("stride", 2560), ("rgba_size", 1228800),
                          ("pixel_tolerance", 0)):
        if int(fields[key], 0) != expected:
            fail("HTML 3.2 manifest field mismatch: " + key)
    if fields["feature_presence"] != "optional" or fields["status"] != "PASS":
        fail("HTML 3.2 feature presence/status mismatch")
    binary = (directory / "tables-v1.athb").read_bytes()
    if int.from_bytes(binary[24:26], "little") != 3 or \
            int.from_bytes(binary[26:28], "little") != 4 or \
            int.from_bytes(binary[40:42], "little") & 8 == 0:
        fail("HTML 3.2 binary profile or optional feature bit mismatch")
    png = (directory / "tables-v1.png").read_bytes()
    if len(png) != int(fields["png_size"], 0) or fnv1a(png) != int(fields["png_fnv1a"], 0):
        fail("HTML 3.2 PNG size/content ID mismatch")
    width, height, stride, rgba = decode_png(directory / "tables-v1.png")
    if (width, height, stride) != (640, 480, 2560) or len(rgba) != 1228800 or \
            fnv1a(rgba) != 0xCF963BE4 or fnv1a(rgba) != int(fields["rgba_fnv1a"], 0):
        fail("HTML 3.2 decoded RGBA evidence mismatch")
    generated = generate_html32_evidence(rgba)
    for path, content in generated.items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 3.2 reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "tables-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_3_2_TABLES_AND_LEGACY_PRESENTATION" or \
            evidence["status"] != "PASS" or evidence["element_coverage"]["count"] != 70:
        fail("HTML 3.2 evidence identity/status mismatch")
    reference = evidence["reference"]
    if reference["kind"] != "SPEC_GOLDEN" or reference["publication"] != \
            "https://www.w3.org/TR/REC-html32" or reference["source_sha256"] != \
            "61e75644c6351f93fd5f8b0d4e92fbcd93686b8cdf5b3a5fe70a44155b9ff27d":
        fail("HTML 3.2 historical source provenance mismatch")
    geometry = evidence["table_geometry"]
    if geometry["outer"] != {"x": 64, "y": 0, "width": 512, "height": 100,
            "border": 2, "cellspacing": 2, "cellpadding": 2} or \
            geometry["rowspan"]["height"] != 38 or geometry["header"]["first_glyph_x"] != 299 or \
            geometry["nested"]["width"] != 40 or geometry["nested"]["height"] != 20 or \
            not geometry["nested"]["nowrap_overflow"]:
        fail("HTML 3.2 table geometry evidence mismatch")
    if evidence["form"] != {"target": "submit", "body": "field=value&choice=Option&area=Text",
            "field_count": 3, "method": "POST", "inherited_from_rfc1866": True}:
        fail("HTML 3.2 inherited FORM evidence mismatch")
    if evidence["validation"]["rejection_inputs"] != 26 or \
            not evidence["validation"]["malformed_utf8_rejected"] or \
            not evidence["validation"]["deterministic_rebuild"]:
        fail("HTML 3.2 behavioral validation evidence mismatch")
    for name, item in evidence["inputs"].items():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 3.2 input hash mismatch: " + name)
    return package_size, package_id, fnv1a(rgba)


def validate_html401():
    case = "001162_html401_profiles"
    directory = ROOT / "tests/cases" / case / "golden"
    identities = {
        "strict": (24640, 0x05E9714F, 0xF6702265),
        "transitional": (8512, 0x4C391442, 0x32DB6F45),
        "frameset": (2368, 0x8CA04F76, 0x17C860E5),
    }
    decoded = {}
    for name, (expected_size, expected_id, expected_rgba) in identities.items():
        expected = HTML401_EXPECTED[name]
        if (expected["bytes"], int(expected["fnv1a"], 0), int(expected["rgba"], 0)) != \
                (expected_size, expected_id, expected_rgba):
            fail("HTML 4.01 expected identity mismatch: " + name)
        package_size, package_id = validate_golden(
            case, name + "-v1.athb", name + "-manifest.txt")
        if (package_size, package_id) != (expected_size, expected_id):
            fail("HTML 4.01 package size/content ID changed: " + name)
        fields = golden_fields(directory, name + "-manifest.txt")
        for key in ("nodes", "boxes", "texts", "glyphs", "commands", "batches", "clips"):
            if int(fields[key], 0) != expected[key]:
                fail("HTML 4.01 count mismatch: " + name + "/" + key)
        for key, value in (("html_profile", 4), ("css_profile", 4), ("feature_id", 36),
                ("sections", expected["sections"]), ("documents", 1),
                ("sources", expected["sources"]), ("sequential_reads", 2),
                ("width", 640), ("height", 480), ("channels", 4), ("stride", 2560),
                ("rgba_size", 1228800), ("pixel_tolerance", 0)):
            if int(fields[key], 0) != value:
                fail("HTML 4.01 manifest field mismatch: " + name + "/" + key)
        if fields["feature_presence"] != "optional" or fields["status"] != "PASS":
            fail("HTML 4.01 feature presence/status mismatch: " + name)
        binary = (directory / (name + "-v1.athb")).read_bytes()
        if int.from_bytes(binary[24:26], "little") != 4 or \
                int.from_bytes(binary[26:28], "little") != 4 or \
                int.from_bytes(binary[40:42], "little") & 16 == 0:
            fail("HTML 4.01 binary profile or optional feature bit mismatch: " + name)
        png = (directory / (name + "-v1.png")).read_bytes()
        if len(png) != int(fields["png_size"], 0) or fnv1a(png) != int(fields["png_fnv1a"], 0):
            fail("HTML 4.01 PNG size/content ID mismatch: " + name)
        width, height, stride, rgba = decode_png(directory / (name + "-v1.png"))
        if (width, height, stride) != (640, 480, 2560) or len(rgba) != 1228800 or \
                fnv1a(rgba) != expected_rgba or fnv1a(rgba) != int(fields["rgba_fnv1a"], 0):
            fail("HTML 4.01 decoded RGBA evidence mismatch: " + name)
        decoded[name] = rgba
    generated = generate_html401_evidence(decoded)
    for path, content in generated.items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 4.01 reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "html401-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_4_01_PROFILES_AND_TABLE_SECTIONS" or \
            evidence["status"] != "PASS" or evidence["element_coverage"]["strict_count"] != 77 or \
            evidence["validation"]["rejection_inputs"] != 38:
        fail("HTML 4.01 evidence identity/coverage mismatch")
    reference = evidence["reference"]
    if reference["kind"] != "SPEC_GOLDEN" or reference["publication"] != \
            "https://www.w3.org/TR/1999/REC-html401-19991224" or \
            reference["dtd_sha256"]["strict"] != \
            "b286ff1eaa438fd4a8510000e0acb2e6568ecb8d1406157f509e957e6070f9cc" or \
            reference["dtd_sha256"]["transitional"] != \
            "193c294dd5df542297dd8f6109916776f7ef274691a3cb98c9fcc7a4a00cfb49" or \
            reference["dtd_sha256"]["frameset"] != \
            "5be98c2e61b4ebc90244cb8891c28764258406d0edbac56fc705dacaa2f56cef":
        fail("HTML 4.01 historical source provenance mismatch")
    geometry = evidence["table_geometry"]
    if geometry["outer"]["width"] != 512 or geometry["outer"]["height"] != 132 or \
            geometry["rowspan"]["height"] != 42 or not geometry["implied_tbody"] or \
            geometry["visual_group_order"] != ["thead", "tbody[0]", "tbody[1]", "tfoot"]:
        fail("HTML 4.01 table geometry evidence mismatch")
    if evidence["form"]["field_count"] != 4 or evidence["form"]["body"] != \
            "field=value&readonly=read&choice=Option&area=Text":
        fail("HTML 4.01 FORM evidence mismatch")
    for package in evidence["packages"]:
        for name, item in package["inputs"].items():
            if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
                fail("HTML 4.01 input hash mismatch: " + name)
    return identities["strict"]


def validate_xhtml():
    case = "001168_xhtml_profiles"
    directory = ROOT / "tests/cases" / case / "golden"
    decoded = {}
    for name, expected in XHTML_EXPECTED.items():
        package_size, package_id = validate_golden(
            case, name + "-v1.athb", name + "-manifest.txt")
        if (package_size, package_id) != (expected["bytes"], int(expected["fnv1a"], 0)):
            fail("XHTML package size/content ID changed: " + name)
        fields = golden_fields(directory, name + "-manifest.txt")
        for key in ("nodes", "boxes", "texts", "glyphs", "commands", "batches", "clips"):
            if int(fields[key], 0) != expected[key]:
                fail("XHTML count mismatch: " + name + "/" + key)
        for key, value in (("html_profile", expected["profile"]), ("css_profile", 4),
                ("feature_id", 41), ("sections", expected["sections"]), ("documents", 1),
                ("sources", expected["sources"]), ("sequential_reads", 2),
                ("width", 640), ("height", 480), ("channels", 4), ("stride", 2560),
                ("rgba_size", 1228800), ("pixel_tolerance", 0)):
            if int(fields[key], 0) != value:
                fail("XHTML manifest field mismatch: " + name + "/" + key)
        if fields["feature_presence"] != "optional" or fields["status"] != "PASS":
            fail("XHTML feature presence/status mismatch: " + name)
        binary = (directory / (name + "-v1.athb")).read_bytes()
        if int.from_bytes(binary[24:26], "little") != expected["profile"] or \
                int.from_bytes(binary[26:28], "little") != 4 or \
                int.from_bytes(binary[40:42], "little") & (1 << (41 - 32)) == 0:
            fail("XHTML binary profile or optional feature bit mismatch: " + name)
        png = (directory / (name + "-v1.png")).read_bytes()
        if len(png) != int(fields["png_size"], 0) or fnv1a(png) != int(fields["png_fnv1a"], 0):
            fail("XHTML PNG size/content ID mismatch: " + name)
        width, height, stride, rgba = decode_png(directory / (name + "-v1.png"))
        if (width, height, stride) != (640, 480, 2560) or len(rgba) != 1228800 or \
                fnv1a(rgba) != int(expected["rgba"], 0) or \
                fnv1a(rgba) != int(fields["rgba_fnv1a"], 0):
            fail("XHTML decoded RGBA evidence mismatch: " + name)
        decoded[name] = rgba
    generated = generate_xhtml_evidence(decoded)
    for path, content in generated.items():
        if not path.is_file() or path.read_bytes() != content:
            fail("XHTML reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "xhtml-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "XHTML_1_0_AND_1_1_XML_PROFILES" or \
            evidence["status"] != "PASS" or \
            evidence["element_coverage"]["xhtml10_strict_count"] != 77 or \
            evidence["element_coverage"]["xhtml11_count"] != 83 or \
            evidence["validation"]["rejection_inputs"] != 60:
        fail("XHTML evidence identity/coverage mismatch")
    reference = evidence["reference"]
    if reference["kind"] != "SPEC_GOLDEN" or reference["publications"] != [
            "https://www.w3.org/TR/2002/REC-xhtml1-20020801",
            "https://www.w3.org/TR/2010/REC-xhtml11-20101123"] or \
            reference["dtd_sha256"]["strict"] != \
            "c477851fac23a922dcfdbde97d2f8c3cdc6dbf3e5abc298b31b6601369e71d40" or \
            reference["dtd_sha256"]["xhtml11"] != \
            "0665119e6d6ace3dd677f35dc673b2c9f685c3760ff4b5455f0f7b1a1756ba76":
        fail("XHTML historical source provenance mismatch")
    behavior = evidence["xml_behavior"]
    if not behavior["case_sensitive_names_and_enumerated_values"] or \
            not behavior["full_boolean_attributes"] or not behavior["cdata_script_style"] or \
            not behavior["xml_lang_precedes_lang"] or behavior["explicit_tbody_inserted"] or \
            not behavior["ruby_simple_and_complex"]:
        fail("XHTML behavior evidence mismatch")
    for package in evidence["packages"]:
        for name, item in package["inputs"].items():
            if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
                fail("XHTML input hash mismatch: " + name)
    return (XHTML_EXPECTED["strict"]["bytes"], int(XHTML_EXPECTED["strict"]["fnv1a"], 0),
            int(XHTML_EXPECTED["strict"]["rgba"], 0))


def validate_html50():
    case = "001169_html50_parser"
    directory = ROOT / "tests/cases" / case / "golden"
    decoded = {}
    for name, expected in HTML50_EXPECTED.items():
        package_size, package_id = validate_golden(
            case, name + "-v1.athb", name + "-manifest.txt")
        if (package_size, package_id) != (expected["bytes"], int(expected["fnv1a"], 0)):
            fail("HTML 5.0 package size/content ID changed: " + name)
        fields = golden_fields(directory, name + "-manifest.txt")
        for key in ("nodes", "boxes", "texts", "glyphs", "commands", "batches", "clips"):
            if int(fields[key], 0) != expected[key]:
                fail("HTML 5.0 count mismatch: " + name + "/" + key)
        for key, value in (("html_profile", 7), ("css_profile", 4), ("feature_id", 42),
                ("sections", expected["sections"]), ("documents", 1),
                ("sources", expected["sources"]), ("sequential_reads", 2),
                ("width", 640), ("height", 480), ("channels", 4), ("stride", 2560),
                ("rgba_size", 1228800), ("pixel_tolerance", 0)):
            if int(fields[key], 0) != value:
                fail("HTML 5.0 manifest field mismatch: " + name + "/" + key)
        if fields["feature_presence"] != "optional" or fields["status"] != "PASS":
            fail("HTML 5.0 feature presence/status mismatch: " + name)
        binary = (directory / (name + "-v1.athb")).read_bytes()
        if int.from_bytes(binary[24:26], "little") != 7 or \
                int.from_bytes(binary[26:28], "little") != 4 or \
                int.from_bytes(binary[40:42], "little") & (1 << (42 - 32)) == 0:
            fail("HTML 5.0 binary profile or optional feature bit mismatch: " + name)
        png = (directory / (name + "-v1.png")).read_bytes()
        if len(png) != int(fields["png_size"], 0) or fnv1a(png) != int(fields["png_fnv1a"], 0):
            fail("HTML 5.0 PNG size/content ID mismatch: " + name)
        width, height, stride, rgba = decode_png(directory / (name + "-v1.png"))
        if (width, height, stride) != (640, 480, 2560) or len(rgba) != 1228800 or \
                fnv1a(rgba) != int(expected["rgba"], 0) or \
                fnv1a(rgba) != int(fields["rgba_fnv1a"], 0):
            fail("HTML 5.0 decoded RGBA evidence mismatch: " + name)
        decoded[name] = rgba
    generated = generate_html50_evidence(decoded)
    for path, content in generated.items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 5.0 reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "html50-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_0_TOKENIZATION_AND_TREE_CONSTRUCTION" or \
            evidence["status"] != "PASS" or evidence["element_coverage"]["count"] != 101 or \
            evidence["dom_comparison"]["differences"] != 0:
        fail("HTML 5.0 evidence identity/coverage mismatch")
    reference = evidence["reference"]
    if reference["kind"] != "BRAVE_LOCAL_HTML50" or reference["browser_version"] != \
            "Brave Browser 159.1.101.68" or reference["publication"] != \
            "https://www.w3.org/TR/2014/REC-html5-20141028/":
        fail("HTML 5.0 browser/source provenance mismatch")
    if evidence["scope"]["full_html50_conformance_claimed"] or \
            evidence["scope"]["browser_pixel_parity_claimed"]:
        fail("HTML 5.0 scope must not claim full or pixel conformance")
    arguments = [sys.executable, str(ROOT / "tools/html50_dom.py")]
    for name in HTML50_EXPECTED:
        arguments += ["--pair", (directory / ("browser-" + name + ".json")).relative_to(ROOT).as_posix() +
                      ":" + (directory / (name + "-v1.athb")).relative_to(ROOT).as_posix()]
    result = subprocess.run(arguments, cwd=ROOT, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, check=False)
    if result.returncode != 0:
        fail("HTML 5.0 Brave DOM comparison failed: " + result.stdout)
    for package in evidence["packages"]:
        for name, item in package["inputs"].items():
            if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
                fail("HTML 5.0 input hash mismatch: " + name)
    return (HTML50_EXPECTED["index"]["bytes"], int(HTML50_EXPECTED["index"]["fnv1a"], 0),
            int(HTML50_EXPECTED["index"]["rgba"], 0))


def validate_html50_forms():
    case = "001170_html50_forms"
    directory = ROOT / "tests/cases" / case / "golden"
    package_size, package_id = validate_golden(case, "forms-v1.athb", "forms-manifest.txt")
    if (package_size, package_id) != (HTML50_FORMS_BYTES, int(HTML50_FORMS_ID, 0)):
        fail("HTML 5.0 forms package size/content ID changed")
    fields = golden_fields(directory, "forms-manifest.txt")
    for key, value in (("html_profile", 7), ("css_profile", 4), ("feature_id", 42),
            ("sections", 23), ("documents", 1), ("sources", 2), ("sequential_reads", 2),
            ("field_count", 20), ("advanced_field_count", 9), ("browser_field_count", 21), ("dom_documents", 1),
            ("dom_differences", 0), ("real_get_submissions", 5)):
        if int(fields[key], 0) != value:
            fail("HTML 5.0 forms manifest mismatch: " + key)
    if fields["feature_presence"] != "optional" or fields["status"] != "PASS" or \
            int(fields["post_body_fnv1a"], 0) != fnv1a(HTML50_FORMS_BODY.encode("ascii")):
        fail("HTML 5.0 forms request evidence mismatch")
    for path, content in generate_html50_forms_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 5.0 forms reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "forms-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_0_INITIAL_FORM_DATA_SET" or \
            evidence["status"] != "PASS" or evidence["requests"]["body"] != HTML50_FORMS_BODY or \
            evidence["browser_comparison"]["all_other_fields_match"] is not True:
        fail("HTML 5.0 forms identity or request coverage mismatch")
    if evidence["scope"]["full_html50_forms_claimed"] or \
            evidence["scope"]["constraint_validation_claimed"] or \
            evidence["scope"]["advanced_input_sanitization_claimed"] or \
            evidence["scope"]["control_rendering_claimed"]:
        fail("HTML 5.0 forms scope exceeds implemented behavior")
    arguments = [sys.executable, str(ROOT / "tools/html50_dom.py"), "--pair",
        (directory / "browser-forms.json").relative_to(ROOT).as_posix() + ":" +
        (directory / "forms-v1.athb").relative_to(ROOT).as_posix()]
    result = subprocess.run(arguments, cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False)
    if result.returncode != 0:
        fail("HTML 5.0 forms DOM comparison failed: " + result.stdout)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.0 forms input hash mismatch")
    return package_size, package_id, int(fields["post_body_fnv1a"], 0)


def validate_html50_values():
    case = "001171_html50_input_values"
    directory = ROOT / "tests/cases" / case / "golden"
    package_size, package_id = validate_golden(case, "values-v1.athb", "values-manifest.txt")
    if (package_size, package_id) != (HTML50_VALUES_BYTES, int(HTML50_VALUES_ID, 0)):
        fail("HTML 5.0 advanced-values package size/content ID changed")
    fields = golden_fields(directory, "values-manifest.txt")
    for key, value in (("html_profile", 7), ("css_profile", 4), ("feature_id", 42),
            ("sections", 23), ("documents", 1), ("sources", 2), ("sequential_reads", 2),
            ("field_count", 41), ("exact_matches", 33), ("documented_deltas", 8),
            ("unexpected_differences", 0), ("real_get_submissions", 1),
            ("dom_documents", 1), ("dom_differences", 0),
            ("normalization_storage_bytes", 64), ("range_fractional_digits", 9)):
        if int(fields[key], 0) != value:
            fail("HTML 5.0 advanced-values manifest mismatch: " + key)
    if fields["feature_presence"] != "optional" or fields["status"] != "PASS" or \
            int(fields["post_body_fnv1a"], 0) != fnv1a(HTML50_VALUES_BODY.encode("ascii")):
        fail("HTML 5.0 advanced-values request evidence mismatch")
    for path, content in generate_html50_values_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 5.0 advanced-values reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "values-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_0_ADVANCED_INPUT_VALUE_SANITIZATION" or \
            evidence["status"] != "PASS" or evidence["request"]["body"] != HTML50_VALUES_BODY or \
            evidence["browser_comparison"]["unexpected_differences"] != 0 or \
            len(evidence["browser_comparison"]["documented_deltas"]) != 8:
        fail("HTML 5.0 advanced-values identity or delta coverage mismatch")
    if evidence["scope"]["full_html50_forms_claimed"] or \
            evidence["scope"]["constraint_validation_claimed"] or \
            evidence["scope"]["unbounded_decimal_arithmetic_claimed"] or \
            evidence["scope"]["control_rendering_claimed"]:
        fail("HTML 5.0 advanced-values scope exceeds implemented behavior")
    arguments = [sys.executable, str(ROOT / "tools/html50_dom.py"), "--pair",
        (directory / "browser-values.json").relative_to(ROOT).as_posix() + ":" +
        (directory / "values-v1.athb").relative_to(ROOT).as_posix()]
    result = subprocess.run(arguments, cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False)
    if result.returncode != 0:
        fail("HTML 5.0 advanced-values DOM comparison failed: " + result.stdout)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.0 advanced-values input hash mismatch")
    return package_size, package_id, int(fields["post_body_fnv1a"], 0)


def validate_html50_constraints():
    case = "001172_html50_constraints"
    directory = ROOT / "tests/cases" / case / "golden"
    package_size, package_id = validate_golden(case, "constraints-v1.athb", "constraints-manifest.txt")
    if (package_size, package_id) != (HTML50_CONSTRAINTS_BYTES, int(HTML50_CONSTRAINTS_ID, 0)):
        fail("HTML 5.0 constraints package size/content ID changed")
    fields = golden_fields(directory, "constraints-manifest.txt")
    for key, value in (("html_profile", 7), ("css_profile", 4), ("feature_id", 42),
            ("sections", 23), ("documents", 1), ("sources", 2), ("sequential_reads", 2),
            ("control_states", 38), ("invalid_count", 16), ("unexpected_differences", 0),
            ("dom_documents", 1), ("dom_differences", 0)):
        if int(fields[key], 0) != value:
            fail("HTML 5.0 constraints manifest mismatch: " + key)
    if fields["feature_presence"] != "optional" or fields["status"] != "PASS":
        fail("HTML 5.0 constraints feature presence/status mismatch")
    for path, content in generate_html50_constraints_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 5.0 constraints reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "constraints-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_0_BASIC_CONSTRAINT_VALIDATION" or \
            evidence["status"] != "PASS" or \
            evidence["form_validation"]["invalid_controls"] != HTML50_CONSTRAINTS_INVALID or \
            evidence["browser_comparison"]["unexpected_differences"] != 0:
        fail("HTML 5.0 constraints identity or invalid-control coverage mismatch")
    if evidence["scope"]["full_html50_form_validation_claimed"] or \
            evidence["scope"]["control_rendering_claimed"]:
        fail("HTML 5.0 constraints scope exceeds implemented behavior")
    arguments = [sys.executable, str(ROOT / "tools/html50_dom.py"), "--pair",
        (directory / "browser-constraints.json").relative_to(ROOT).as_posix() + ":" +
        (directory / "constraints-v1.athb").relative_to(ROOT).as_posix()]
    result = subprocess.run(arguments, cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False)
    if result.returncode != 0:
        fail("HTML 5.0 constraints DOM comparison failed: " + result.stdout)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.0 constraints input hash mismatch")
    return package_size, package_id


def validate_html50_pattern():
    case = "001173_html50_pattern"
    directory = ROOT / "tests/cases" / case / "golden"
    package_size, package_id = validate_golden(case, "pattern-v1.athb", "pattern-manifest.txt")
    if (package_size, package_id) != (HTML50_PATTERN_BYTES, int(HTML50_PATTERN_ID, 0)):
        fail("HTML 5.0 pattern package size/content ID changed")
    fields = golden_fields(directory, "pattern-manifest.txt")
    for key, value in (("html_profile", 7), ("css_profile", 4), ("feature_id", 42),
            ("sections", 23), ("documents", 1), ("sources", 2), ("sequential_reads", 2),
            ("control_states", 39), ("invalid_count", 15), ("unsupported_constructs", 4),
            ("unexpected_differences", 0), ("dom_documents", 1), ("dom_differences", 0)):
        if int(fields[key], 0) != value:
            fail("HTML 5.0 pattern manifest mismatch: " + key)
    if fields["feature_presence"] != "optional" or fields["status"] != "PASS":
        fail("HTML 5.0 pattern feature presence/status mismatch")
    for path, content in generate_html50_pattern_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 5.0 pattern reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "pattern-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_0_PATTERN_VALIDATION" or \
            evidence["status"] != "PASS" or \
            evidence["form_validation"]["invalid_controls"] != HTML50_PATTERN_INVALID or \
            evidence["browser_comparison"]["unexpected_differences"] != 0 or \
            len(evidence["browser_comparison"]["unsupported_constructs"]) != len(HTML50_PATTERN_UNSUPPORTED):
        fail("HTML 5.0 pattern identity or coverage mismatch")
    if evidence["scope"]["control_rendering_claimed"] or \
            evidence["limits"]["full_javascript_regexp_claimed"]:
        fail("HTML 5.0 pattern scope exceeds implemented behavior")
    arguments = [sys.executable, str(ROOT / "tools/html50_dom.py"), "--pair",
        (directory / "browser-pattern.json").relative_to(ROOT).as_posix() + ":" +
        (directory / "pattern-v1.athb").relative_to(ROOT).as_posix()]
    result = subprocess.run(arguments, cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False)
    if result.returncode != 0:
        fail("HTML 5.0 pattern DOM comparison failed: " + result.stdout)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.0 pattern input hash mismatch")
    return package_size, package_id


def validate_html50_activated():
    case = "001174_html50_activated_forms"
    directory = ROOT / "tests/cases" / case / "golden"
    package_size, package_id = validate_golden(case, "activated-v1.athb", "activated-manifest.txt")
    if (package_size, package_id) != (HTML50_ACTIVATED_BYTES, int(HTML50_ACTIVATED_ID, 0)):
        fail("HTML 5.0 activated package size/content ID changed")
    fields = golden_fields(directory, "activated-manifest.txt")
    for key, value in (("html_profile", 7), ("css_profile", 4), ("feature_id", 42),
            ("sections", 25), ("documents", 1), ("sources", 3), ("sequential_reads", 2),
            ("activated_submissions", 9), ("request_records", 10), ("unexpected_differences", 0),
            ("dom_documents", 1), ("dom_differences", 0)):
        if int(fields[key], 0) != value:
            fail("HTML 5.0 activated manifest mismatch: " + key)
    if fields["feature_presence"] != "optional" or fields["status"] != "PASS":
        fail("HTML 5.0 activated feature presence/status mismatch")
    for path, content in generate_html50_activated_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 5.0 activated reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "activated-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_0_ACTIVATED_FORM_SUBMISSION" or \
            evidence["status"] != "PASS" or len(evidence["requests"]) != 10 or \
            evidence["browser_comparison"]["activated_submissions"] != 9 or \
            evidence["browser_comparison"]["unexpected_differences"] != 0:
        fail("HTML 5.0 activated identity or coverage mismatch")
    if evidence["scope"]["control_rendering_claimed"] or \
            not evidence["scope"]["mutable_control_snapshots_pending"]:
        fail("HTML 5.0 activated scope exceeds implemented behavior")
    arguments = [sys.executable, str(ROOT / "tools/html50_dom.py"), "--pair",
        (directory / "browser-activated.json").relative_to(ROOT).as_posix() + ":" +
        (directory / "activated-v1.athb").relative_to(ROOT).as_posix()]
    result = subprocess.run(arguments, cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False)
    if result.returncode != 0:
        fail("HTML 5.0 activated DOM comparison failed: " + result.stdout)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.0 activated input hash mismatch")
    return package_size, package_id


def validate_html50_snapshots():
    case = "001175_html50_form_snapshots"
    directory = ROOT / "tests/cases" / case / "golden"
    package_size, package_id = validate_golden(case, "snapshots-v1.athb", "snapshots-manifest.txt")
    if (package_size, package_id) != (HTML50_SNAPSHOT_BYTES, int(HTML50_SNAPSHOT_ID, 0)):
        fail("HTML 5.0 snapshot package size/content ID changed")
    fields = golden_fields(directory, "snapshots-manifest.txt")
    for key, value in (("html_profile", 7), ("css_profile", 4), ("feature_id", 42),
            ("sections", 23), ("documents", 1), ("sources", 2), ("sequential_reads", 2),
            ("submissions", 3), ("request_records", 4), ("unexpected_differences", 0),
            ("dom_documents", 1), ("dom_differences", 0)):
        if int(fields[key], 0) != value:
            fail("HTML 5.0 snapshot manifest mismatch: " + key)
    if fields["feature_presence"] != "optional" or fields["status"] != "PASS":
        fail("HTML 5.0 snapshot feature presence/status mismatch")
    for path, content in generate_html50_snapshot_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 5.0 snapshot reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "snapshots-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_0_CALLER_CONTROL_SNAPSHOTS" or \
            evidence["status"] != "PASS" or len(evidence["requests"]) != 4 or \
            evidence["browser_comparison"]["submissions"] != 3 or \
            evidence["browser_comparison"]["unexpected_differences"] != 0:
        fail("HTML 5.0 snapshot identity or coverage mismatch")
    if evidence["scope"]["control_rendering_claimed"] or \
            not evidence["scope"]["dom_mutation_api_pending_in_stage_4_10"]:
        fail("HTML 5.0 snapshot scope exceeds implemented behavior")
    arguments = [sys.executable, str(ROOT / "tools/html50_dom.py"), "--pair",
        (directory / "browser-snapshots.json").relative_to(ROOT).as_posix() + ":" +
        (directory / "snapshots-v1.athb").relative_to(ROOT).as_posix()]
    result = subprocess.run(arguments, cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False)
    if result.returncode != 0:
        fail("HTML 5.0 snapshot DOM comparison failed: " + result.stdout)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.0 snapshot input hash mismatch")
    return package_size, package_id


def validate_html50_controls():
    case = "001176_html50_controls"
    directory = ROOT / "tests/cases" / case / "golden"
    package_size, package_id = validate_golden(case, "controls-v1.athb", "controls-manifest.txt")
    if (package_size, package_id) != (HTML50_CONTROLS_BYTES, int(HTML50_CONTROLS_ID, 0)):
        fail("HTML 5.0 controls package size/content ID changed")
    rgba = (directory / "controls-v1.rgba").read_bytes()
    if len(rgba) != HTML50_CONTROLS_RGBA_BYTES or fnv1a(rgba) != int(HTML50_CONTROLS_RGBA_ID, 0):
        fail("HTML 5.0 controls RGBA size/content ID changed")
    fields = golden_fields(directory, "controls-manifest.txt")
    for key, value in (("html_profile", 7), ("css_profile", 4), ("feature_id", 43),
            ("sections", 25), ("documents", 1), ("sources", 3), ("sequential_reads", 2),
            ("control_boxes", 10), ("browser_controls", 11), ("commands", 19),
            ("batches", 13), ("draw_calls", 13), ("rgba_fnv1a", int(HTML50_CONTROLS_RGBA_ID, 0)),
            ("unexpected_differences", 0), ("dom_documents", 1), ("dom_differences", 0)):
        if int(fields[key], 0) != value:
            fail("HTML 5.0 controls manifest mismatch: " + key)
    if fields["feature_presence"] != "optional" or fields["status"] != "PASS":
        fail("HTML 5.0 controls feature presence/status mismatch")
    for path, content in generate_html50_controls_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 5.0 controls reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "controls-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_0_CONTROL_LAYOUT_PAINT" or \
            evidence["status"] != "PASS" or \
            evidence["browser_comparison"]["controls"] != 11 or \
            evidence["browser_comparison"]["unexpected_differences"] != 0 or \
            not evidence["rendering"]["d3d11_reference_byte_parity"]:
        fail("HTML 5.0 controls identity or coverage mismatch")
    if evidence["scope"]["browser_typography_parity_claimed"] or \
            evidence["scope"]["full_widget_ua_stylesheet_claimed"]:
        fail("HTML 5.0 controls scope exceeds implemented behavior")
    arguments = [sys.executable, str(ROOT / "tools/html50_dom.py"), "--pair",
        (directory / "browser-controls.json").relative_to(ROOT).as_posix() + ":" +
        (directory / "controls-v1.athb").relative_to(ROOT).as_posix()]
    result = subprocess.run(arguments, cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False)
    if result.returncode != 0:
        fail("HTML 5.0 controls DOM comparison failed: " + result.stdout)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.0 controls input hash mismatch")
    return package_size, package_id


def validate_html50_media():
    case = "001177_html50_media"
    directory = ROOT / "tests/cases" / case / "golden"
    package_size, package_id = validate_golden(case, "media-v1.athb", "media-manifest.txt")
    if (package_size, package_id) != (HTML50_MEDIA_BYTES, int(HTML50_MEDIA_ID, 0)):
        fail("HTML 5.0 media package size/content ID changed")
    fields = golden_fields(directory, "media-manifest.txt")
    for key, value in (("html_profile", 7), ("css_profile", 4), ("feature_id", 44),
            ("sections", 25), ("documents", 1), ("sources", 5), ("sequential_reads", 2),
            ("media_elements", 5), ("selected_url_matches", 4),
            ("documented_missing_resource_deltas", 1), ("unexpected_differences", 0),
            ("dom_documents", 1), ("dom_differences", 0), ("sidecar_bytes", 27)):
        if int(fields[key], 0) != value:
            fail("HTML 5.0 media manifest mismatch: " + key)
    if fields["feature_presence"] != "optional" or fields["status"] != "PASS":
        fail("HTML 5.0 media feature presence/status mismatch")
    sidecar = (directory / "media-v1.athb.resources").read_bytes()
    if fnv1a(sidecar) != int(fields["sidecar_fnv1a"], 0):
        fail("HTML 5.0 media sidecar identity mismatch")
    for path, content in generate_html50_media_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 5.0 media reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "media-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_0_MEDIA_RESOURCE_METADATA" or \
            evidence["status"] != "PASS" or \
            evidence["browser_comparison"]["selected_url_matches"] != 4 or \
            evidence["browser_comparison"]["documented_missing_resource_deltas"] != 1 or \
            evidence["browser_comparison"]["unexpected_differences"] != 0:
        fail("HTML 5.0 media identity or source-selection coverage mismatch")
    if evidence["scope"]["decode_or_playback_claimed"] or \
            evidence["scope"]["browser_network_state_mapping_claimed"] or \
            not evidence["behavior"]["failed_read_preserves_position"]:
        fail("HTML 5.0 media scope exceeds implemented behavior")
    arguments = [sys.executable, str(ROOT / "tools/html50_dom.py"), "--pair",
        (directory / "browser-media.json").relative_to(ROOT).as_posix() + ":" +
        (directory / "media-v1.athb").relative_to(ROOT).as_posix()]
    result = subprocess.run(arguments, cwd=ROOT, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, check=False)
    if result.returncode != 0:
        fail("HTML 5.0 media DOM comparison failed: " + result.stdout)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.0 media input hash mismatch")
    return package_size, package_id


def validate_html50_tokenizer():
    case = "001178_html50_tokenizer"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "tokenizer-manifest.txt")
    for key, value in (("schema", 1), ("files", 2), ("comparisons", 114),
            ("differences", 0), ("explicit_unsupported", 1),
            ("legacy_html50_golden_rebuild", 1), ("binary_format_changed", 0)):
        if int(fields[key], 0) != value:
            fail("HTML 5.0 tokenizer manifest mismatch: " + key)
    if fields["profile"] != "HTML_5_0_TOKENIZER_DIFFERENTIAL" or \
            fields["upstream_revision"] != HTML50_TOKENIZER_REVISION or fields["status"] != "PASS":
        fail("HTML 5.0 tokenizer upstream/profile mismatch")
    for path, content in generate_html50_tokenizer_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 5.0 tokenizer reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "tokenizer-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_0_TOKENIZER_DIFFERENTIAL" or \
            evidence["status"] != "PASS" or evidence["comparisons"]["executed"] != 114 or \
            evidence["comparisons"]["test1"] != 75 or evidence["comparisons"]["test2"] != 39 or \
            evidence["comparisons"]["differences"] != 0 or len(evidence["unsupported"]) != 1:
        fail("HTML 5.0 tokenizer comparison inventory mismatch")
    if evidence["scope"]["parse_error_codes_and_locations_checked"] or \
            evidence["scope"]["full_named_entity_inventory_claimed"] or \
            evidence["scope"]["full_html5_tokenizer_claimed"] or \
            evidence["scope"]["tree_construction_claimed_by_this_case"] or \
            evidence["scope"]["fragment_parsing_claimed_by_this_case"]:
        fail("HTML 5.0 tokenizer scope exceeds implemented behavior")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.0 tokenizer input hash mismatch")
    if "athena_html50_tokenizer_corpus" not in (ROOT / "CMakeLists.txt").read_text(encoding="utf-8"):
        fail("HTML 5.0 tokenizer CTest is not registered")


def validate_html50_adoption():
    case = "001179_html50_adoption"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "adoption-manifest.txt")
    for key, value in (("schema", 1), ("supported_comparisons", 20),
            ("differences", 0), ("pending_cases", 0), ("excluded_cases", 2),
            ("binary_format_changed", 0)):
        if int(fields[key], 0) != value:
            fail("HTML 5.0 adoption manifest mismatch: " + key)
    if fields["profile"] != "HTML_5_0_ADOPTION_EXTENDED" or \
            fields["upstream_revision"] != HTML50_ADOPTION_REVISION or \
            fields["full_corpus_status"] != "IMPLEMENTING" or fields["status"] != "PASS":
        fail("HTML 5.0 adoption upstream/profile/status mismatch")
    for path, content in generate_html50_adoption_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 5.0 adoption reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "adoption-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_0_ADOPTION_EXTENDED" or \
            evidence["status"] != "PASS" or evidence["supported"]["comparisons"] != 20 or \
            evidence["supported"]["differences"] != 0 or len(evidence["pending"]) != 0 or \
            len(evidence["excluded"]) != 2 or \
            not evidence["supported"]["linear_preorder_validated"]:
        fail("HTML 5.0 adoption comparison inventory mismatch")
    if evidence["scope"]["full_adoption_agency_claimed"] or \
            evidence["scope"]["foster_parenting_complete"] or \
            evidence["scope"]["advanced_nested_blocks_complete"] or \
            evidence["scope"]["nobr_and_marquee_complete"] or \
            evidence["scope"]["fragment_parsing_claimed"] or \
            evidence["scope"]["status_for_all_22_inputs"] != \
                "20 supported PASS; SVG and fragment IMPLEMENTING":
        fail("HTML 5.0 adoption scope exceeds implemented behavior")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.0 adoption input hash mismatch")
    if "athena_html50_adoption_corpus" not in (ROOT / "CMakeLists.txt").read_text(encoding="utf-8"):
        fail("HTML 5.0 adoption CTest is not registered")


def validate_html50_fragments():
    case = "001180_html50_fragments"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "fragment-manifest.txt")
    for key, value in (("schema", 1), ("supported_comparisons", 105),
            ("differences", 0), ("pending_cases", 0), ("excluded_cases", 1),
            ("browser_documents", 23), ("browser_differences", 0),
            ("binary_format_changed", 0)):
        if int(fields[key], 0) != value:
            fail("HTML 5.0 fragment manifest mismatch: " + key)
    if fields["profile"] != "HTML_5_0_FRAGMENT_CONTEXTS" or \
            fields["upstream_revision"] != HTML50_FRAGMENT_REVISION or \
            fields["full_fragment_status"] != "SUPPORTED" or fields["status"] != "PASS":
        fail("HTML 5.0 fragment upstream/profile/status mismatch")
    for path, content in generate_html50_fragment_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 5.0 fragment reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "fragment-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_0_FRAGMENT_CONTEXTS" or \
            evidence["status"] != "PASS" or evidence["supported"]["comparisons"] != 105 or \
            evidence["supported"]["differences"] != 0 or len(evidence["pending"]) != 0 or \
            len(evidence["excluded"]) != 1 or \
            evidence["supported"]["contexts"] != ["body", "div", "html", "table", "select", "frameset", "caption", "colgroup", "tbody", "tr", "td", "textarea", "style", "plaintext", "head", "title", "script"] or \
            evidence["supported"]["negative_option_checks"] != 3 or \
            not evidence["supported"]["linear_preorder_validated"]:
        fail("HTML 5.0 fragment comparison inventory mismatch")
    if evidence["scope"]["full_fragment_parsing_claimed"] or \
            not evidence["scope"]["raw_text_contexts_claimed"] or \
            not evidence["scope"]["comment_node_serialization_claimed"] or \
            evidence["scope"]["comment_feature_id"] != 49 or \
            evidence["scope"]["comment_dom_section_version"] != 2 or \
            evidence["scope"]["foreign_content_claimed"] or \
            evidence["scope"]["matched_load_parsing_claimed"] or \
            not evidence["validation"]["real_brave_fragment_comparison"] or \
            evidence["scope"]["remaining_insertion_modes"] != "COMPLETE":
        fail("HTML 5.0 fragment scope exceeds implemented behavior")
    browser = evidence["browser_comparisons"]
    if browser["documents"] != 23 or browser["differences"] != 0 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["capture"] != "Element.innerHTML childNodes" or \
            set(browser["fixtures"]) != ({"tests4#" + str(index) for index in range(1, 10)} |
                {"tests6#" + str(index) for index in (7, 18, 21, 25, 27, 30, 32, 34, 35, 37, 39, 44, 45)} |
                {"tests7#28"}):
        fail("HTML 5.0 fragment browser inventory mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.0 fragment input hash mismatch")
    for fixture in browser["fixtures"].values():
        if fixture["fnv1a"] != html50_metadata_content_id(ROOT / fixture["path"]):
            fail("HTML 5.0 fragment browser metadata hash mismatch")
    if "athena_html50_fragment_corpus" not in (ROOT / "CMakeLists.txt").read_text(encoding="utf-8"):
        fail("HTML 5.0 fragment CTest is not registered")


def validate_html50_tree():
    case = "001186_html50_tree"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "tree-manifest.txt")
    for key, value in (("schema", 1), ("total_cases", 933),
            ("supported_comparisons", 765), ("differences", 0),
            ("browser_documents", 150), ("browser_differences", 0),
            ("pending_cases", 0), ("excluded_cases", 168),
            ("upstream_chromium_deltas", 1), ("binary_format_changed", 1)):
        if int(fields[key], 0) != value:
            fail("HTML 5.0 tree manifest mismatch: " + key)
    if fields["profile"] != "HTML_5_0_TREE_CONSTRUCTION" or \
            fields["upstream_revision"] != HTML50_TREE_REVISION or \
            fields["full_corpus_status"] != "SUPPORTED" or fields["status"] != "PASS":
        fail("HTML 5.0 tree upstream/profile/status mismatch")
    for path, content in generate_html50_tree_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 5.0 tree reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "tree-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            evidence["supported"]["comparisons"] != 765 or \
            evidence["supported"]["differences"] != 0 or \
            len(evidence["supported"]["cases"]) != 765 or \
            len(evidence["pending"]) != 0 or len(evidence["excluded"]) != 168 or \
            not evidence["supported"]["linear_preorder_validated"] or \
            not evidence["supported"]["deterministic_repeated_bake"]:
        fail("HTML 5.0 tree comparison inventory mismatch")
    labels = set(evidence["supported"]["cases"])
    labels.update(item["case"] for item in evidence["pending"])
    labels.update(item["case"] for item in evidence["excluded"])
    expected_labels = {"tests1#" + str(index) for index in range(1, 113)}
    expected_labels.update("tests2#" + str(index) for index in range(1, 64))
    expected_labels.update("tests3#" + str(index) for index in range(1, 25))
    expected_labels.update("tests5#" + str(index) for index in range(1, 18))
    expected_labels.update("tests6#" + str(index) for index in range(1, 53))
    expected_labels.update("tests7#" + str(index) for index in range(1, 35))
    expected_labels.update("tests8#" + str(index) for index in range(1, 11))
    expected_labels.update("tests9#" + str(index) for index in range(1, 28))
    expected_labels.update("tests10#" + str(index) for index in range(1, 55))
    expected_labels.update("tests11#" + str(index) for index in range(1, 14))
    expected_labels.update("tests12#" + str(index) for index in range(1, 3))
    expected_labels.update("tests14#" + str(index) for index in range(1, 8))
    expected_labels.update("tests15#" + str(index) for index in range(1, 15))
    expected_labels.update("tests16#" + str(index) for index in range(1, 198))
    expected_labels.update("tests17#" + str(index) for index in range(1, 14))
    expected_labels.update("tests18#" + str(index) for index in range(1, 37))
    expected_labels.update("tests19#" + str(index) for index in range(1, 108))
    expected_labels.update("tests20#" + str(index) for index in range(1, 65))
    expected_labels.update("tests21#" + str(index) for index in range(1, 24))
    expected_labels.update("tests22#" + str(index) for index in range(1, 6))
    expected_labels.update("tests23#" + str(index) for index in range(1, 6))
    expected_labels.update("tests24#" + str(index) for index in range(1, 9))
    expected_labels.update("tests25#" + str(index) for index in range(1, 27))
    expected_labels.update("tests26#" + str(index) for index in range(1, 21))
    if labels != expected_labels:
        fail("HTML 5.0 tree has unaccounted or duplicate input labels")
    if not evidence["scope"]["supported_slice_complete"] or \
            evidence["scope"]["full_tree_construction_claimed"] or \
            evidence["scope"]["full_html5_claimed"] or \
            evidence["scope"]["parse_error_codes_and_locations_checked"] or \
            not evidence["scope"]["document_doctype_serialization_claimed"] or \
            not evidence["scope"]["document_pi_serialization_claimed"] or \
            not evidence["scope"]["document_doctype_public_system_claimed"] or \
            not evidence["scope"]["full_document_comment_serialization_claimed"] or \
            not evidence["scope"]["binary_package_format_changed"] or \
            evidence["scope"]["foreign_content_claimed"] or \
            evidence["scope"].get("upstream_chromium_deltas") != 1 or \
            evidence["scope"]["fragment_parsing_claimed_by_this_case"] or \
            evidence["scope"]["matched_load_parsing_claimed"] or \
            not evidence["validation"]["every_input_accounted"] or \
            evidence["validation"].get("scripting_mode_negative_checks") != 2 or \
            not evidence["validation"]["real_brave_dom_comparison"]:
        fail("HTML 5.0 tree scope exceeds implemented behavior")
    browser = evidence["browser_comparisons"]
    if browser["documents"] != 150 or browser["differences"] != 0 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["fixtures"]["noscript-off"]["scripting"] != "off" or \
            browser["fixtures"]["noscript-off-iframe"]["scripting"] != "off" or \
            browser["fixtures"]["tests18-05"]["scripting"] != "off" or \
            set(browser["fixtures"]) != {"eof", "image", "frameset", "scopes", "tables",
                "recovery", "strays", "select", "markers", "adoption", "scoped", "anchors",
                "trailing", "document", "frameset-content", "list-recovery", "after-body",
                "raw-end", "plaintext", "malformed", "root-attributes", "head-recovery",
                "pre-reference", "quirks-table", "raw-recovery", "xmp-recovery",
                "noscript-on", "noscript-off", "form-recovery", "button-recovery",
                "table-recovery", "colgroup-text", "frameset-void", "empty-doctype",
                "foster-raw", "select-input", "hidden-input", "hidden-space",
                "tests8-01", "tests8-02", "tests8-03", "tests8-04", "tests8-05",
                "tests8-06", "tests8-07", "tests8-08", "tests8-09", "tests8-10",
                "frameset-math-open", "frameset-math-closed", "frameset-svg-open",
                "frameset-svg-closed", "after-body-meta", "root-comment", "script-double",
                "script-bang", "noscript-off-iframe", "form-table", "tests17-01",
                "tests17-02", "tests17-03", "tests17-04", "tests17-05", "tests17-06",
                "tests17-07", "tests17-08", "tests17-09", "tests17-10", "tests17-11",
                "tests17-12", "tests17-13", "tests18-05", "tests18-15", "tests18-16",
                "tests18-29", "tests18-30", "tests19-02", "tests19-18", "tests19-22",
                "tests19-45", "tests19-46", "tests19-52", "tests19-53", "tests19-64",
                "tests19-85", "tests19-95", "tests19-97", "tests19-102", "tests19-106",
                "tests20-40", "tests20-42", "tests20-48", "tests20-51", "tests21-03",
                "tests22-01", "tests22-02", "tests22-03", "tests22-04", "tests22-05",
                "tests23-01", "tests23-02", "tests23-03", "tests23-04", "tests23-05",
                "tests24-01", "tests24-02", "tests24-03", "tests24-04", "tests24-05",
                "tests24-06", "tests24-07", "tests24-08"} | {
                "tests25-%02d" % index for index in range(1, 27)} | {
                "tests26-%02d" % index for index in range(1, 21)
                if index not in {11, 12, 13, 14, 17, 18, 19, 20}}:
        fail("HTML 5.0 tree browser inventory mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.0 tree input hash mismatch")
    for fixture in browser["fixtures"].values():
        path = ROOT / fixture["metadata"]
        if fixture["metadata_fnv1a"] != html50_metadata_content_id(path):
            fail("HTML 5.0 tree browser metadata hash mismatch")
    if "athena_html50_tree_corpus" not in (ROOT / "CMakeLists.txt").read_text(encoding="utf-8"):
        fail("HTML 5.0 tree CTest is not registered")


def validate_html50_entities():
    case = "001188_html50_entities"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "entities-manifest.txt")
    for key, value in (("schema", 1), ("entity_names", 2231), ("merged_records", 2125),
            ("legacy_forms", 106), ("multi_codepoint_forms", 93), ("non_bmp_forms", 133),
            ("record_bytes", 10), ("name_blob_bytes", 14004), ("text_comparisons", 2231),
            ("attribute_comparisons", 2231), ("differences", 0), ("browser_documents", 1),
            ("browser_differences", 0), ("package_bytes", 9536),
            ("complete_named_character_references", 1)):
        if int(fields[key], 0) != value:
            fail("HTML 5.0 entity manifest mismatch: " + key)
    if fields["profile"] != "HTML_5_0_NAMED_CHARACTER_REFERENCES" or \
            fields["upstream_revision"] != "dfb63a41172a0a91253f9165cf6db69cd6a396ca" or \
            fields["status"] != "PASS":
        fail("HTML 5.0 entity upstream/profile/status mismatch")
    for path, content in generate_html50_entity_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 5.0 entity reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "entities-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            evidence["supported"]["entity_names"] != 2231 or \
            evidence["supported"]["text_comparisons"] != 2231 or \
            evidence["supported"]["attribute_comparisons"] != 2231 or \
            evidence["supported"]["differences"] != 0 or \
            not evidence["supported"]["physical_preorder_validated"] or \
            not evidence["supported"]["deterministic_repeated_bake"]:
        fail("HTML 5.0 entity comparison inventory mismatch")
    lookup = evidence["lookup"]
    if lookup["merged_records"] != 2125 or lookup["name_blob_bytes"] != 14004 or \
            lookup["record_bytes"] != 10 or not lookup["binary_search"] or \
            lookup["table_fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / lookup["table"]).read_bytes())):
        fail("HTML 5.0 entity lookup layout/hash mismatch")
    if not evidence["scope"]["complete_named_character_references_claimed"] or \
            not evidence["scope"]["legacy_semicolonless_forms_claimed"] or \
            not evidence["scope"]["multi_codepoint_and_non_bmp_claimed"] or \
            not evidence["scope"]["attribute_boundaries_claimed"] or \
            evidence["scope"]["full_html5_claimed"]:
        fail("HTML 5.0 entity scope exceeds implemented behavior")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.0 entity input hash mismatch")
    browser = evidence["browser_comparisons"]
    if browser["documents"] != 1 or browser["differences"] != 0 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("HTML 5.0 entity browser inventory mismatch")
    if "athena_html50_entity_corpus" not in (ROOT / "CMakeLists.txt").read_text(encoding="utf-8"):
        fail("HTML 5.0 entity CTest is not registered")


def validate_html50_doctype():
    case = "001189_html50_doctype"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "doctype-manifest.txt")
    for key, value in (("schema", 1), ("packages", 3), ("browser_documents", 3),
            ("differences", 0), ("optional_section_id", 38), ("record_bytes", 8),
            ("dom_node_bytes", 24), ("public_bytes", 896), ("system_bytes", 896),
            ("both_bytes", 896), ("public_system_identifiers", 1),
            ("simple_doctype_compatible", 1)):
        if int(fields[key], 0) != value:
            fail("HTML 5.0 DOCTYPE manifest mismatch: " + key)
    if fields["profile"] != "HTML_5_0_DOCTYPE_IDENTIFIERS" or fields["status"] != "PASS":
        fail("HTML 5.0 DOCTYPE profile/status mismatch")
    for path, content in generate_html50_doctype_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("HTML 5.0 DOCTYPE reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "doctype-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            evidence["browser_comparisons"]["documents"] != 3 or \
            evidence["browser_comparisons"]["differences"] != 0:
        fail("HTML 5.0 DOCTYPE comparison inventory mismatch")
    for name in ("public", "system", "both"):
        package = evidence["packages"][name]
        binary = (ROOT / package["path"]).read_bytes()
        if len(binary) != package["size"] or len(binary) != int(fields[name + "_bytes"], 0) or \
                package["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
                fields[name + "_fnv1a"] != package["fnv1a"] or package["doctype_records"] != 1:
            fail("HTML 5.0 DOCTYPE package identity mismatch: " + name)
        metadata = ROOT / evidence["browser_comparisons"]["fixtures"][name]["metadata"]
        if evidence["browser_comparisons"]["fixtures"][name]["metadata_fnv1a"] != \
                html50_metadata_content_id(metadata):
            fail("HTML 5.0 DOCTYPE browser hash mismatch: " + name)
    if not evidence["scope"]["public_and_system_identifiers_claimed"] or \
            evidence["scope"]["existing_c99_abi_changed"] or \
            not evidence["scope"]["simple_doctype_packages_compatible"] or \
            evidence["scope"]["full_html5_claimed"]:
        fail("HTML 5.0 DOCTYPE scope exceeds implemented behavior")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.0 DOCTYPE input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_doctype_smoke" not in cmake or "athena_doctype_corpus" not in cmake:
        fail("HTML 5.0 DOCTYPE CTest registration is incomplete")


def validate_css1_font():
    case = "001190_css1_font"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "font-manifest.txt")
    for key, value in (("schema", 1), ("ids", 70), ("computed_comparisons", 70),
            ("font_records", 72), ("font_size_records", 72), ("line_height_records", 72),
            ("record_bytes", 8), ("section_version", 2), ("font_size_section_version", 1),
            ("line_height_section_version", 1), ("browser_styles", 70),
            ("exact_matches", 63), ("profile_deltas", 7),
            ("differences", 0), ("package_bytes", 40640), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 font manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_FONT_COMPUTED" or fields["status"] != "PASS":
        fail("CSS1 font profile/status mismatch")
    for path, content in generate_css1_font_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 font reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "font-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            evidence["supported"]["ids"] != 70 or evidence["supported"]["differences"] != 0 or \
            evidence["supported"]["font_records"] != 72 or \
            evidence["supported"]["font_size_records"] != 72 or \
            evidence["supported"]["line_height_records"] != 72 or \
            not evidence["supported"]["deterministic_repeated_bake"] or \
            not evidence["supported"]["physical_preorder_validated"]:
        fail("CSS1 font comparison inventory mismatch")
    package = evidence["supported"]
    binary = (ROOT / package["package_path"]).read_bytes()
    if len(binary) != package["package_bytes"] or \
            package["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != package["package_fnv1a"]:
        fail("CSS1 font package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_styles"] != 70 or browser["exact_matches"] != 63 or \
            browser["profile_deltas"] != 7 or browser["differences"] != 0 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 font browser inventory mismatch")
    if not evidence["scope"]["font_family_claimed"] or \
            not evidence["scope"]["font_weight_claimed"] or \
            not evidence["scope"]["numeric_step_relative_model"] or \
            not evidence["scope"]["font_style_claimed"] or \
            not evidence["scope"]["font_variant_claimed"] or \
            not evidence["scope"]["font_size_claimed"] or \
            not evidence["scope"]["font_shorthand_claimed"] or \
            not evidence["scope"]["line_height_claimed"] or \
            evidence["supported"]["section_version"] != 2 or \
            evidence["supported"]["font_size_section_version"] != 1 or \
            evidence["supported"]["line_height_section_version"] != 1 or \
            evidence["scope"]["complete_css1_claimed"] or \
            evidence["scope"]["glyph_rasterization_claimed"] or \
            evidence["scope"]["existing_c99_abi_changed"]:
        fail("CSS1 font scope exceeds implemented behavior")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 font input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_font_smoke" not in cmake or "athena_css1_font_corpus" not in cmake or \
            "athena_css1_font_disabled_smoke" not in cmake:
        fail("CSS1 font CTest registration is incomplete")


def validate_css1_color():
    case = "001191_css1_color"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "color-manifest.txt")
    for key, value in (("schema", 1), ("ids", 36), ("computed_comparisons", 72),
            ("color_records", 38), ("record_bytes", 12), ("section_version", 1),
            ("browser_styles", 36), ("exact_matches", 35), ("profile_deltas", 1),
            ("background_samples", 19), ("differences", 0),
            ("package_bytes", 14400), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 color manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_COLOR_COMPUTED" or fields["status"] != "PASS":
        fail("CSS1 color profile/status mismatch")
    for path, content in generate_css1_color_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 color reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "color-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 36 or supported["computed_comparisons"] != 72 or \
            supported["color_records"] != 38 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 color comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 color package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_styles"] != 36 or browser["exact_matches"] != 35 or \
            browser["profile_deltas"] != 1 or browser["differences"] != 0 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 color browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["background_samples"] != 19 or rendering["pixel_differences"] != 0 or \
            not rendering["from_surface"] or len(rgba) != 640 * 480 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 color rendering evidence mismatch")
    if evidence["scope"]["named_colors"] != 16 or \
            not evidence["scope"]["hex_rgb"] or \
            not evidence["scope"]["rgb_integer_percentage_clamping"] or \
            not evidence["scope"]["transparent_background_claimed"] or \
            not evidence["scope"]["css1_transparent_color_rejected"] or \
            evidence["scope"]["complete_css1_claimed"] or \
            evidence["scope"]["existing_c99_abi_changed"] or \
            not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"]:
        fail("CSS1 color scope exceeds implemented behavior")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 color input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_color_smoke" not in cmake or "athena_css1_color_corpus" not in cmake or \
            "athena_css1_color_disabled_smoke" not in cmake:
        fail("CSS1 color CTest registration is incomplete")


def validate_css1_background():
    case = "001192_css1_background"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "background-manifest.txt")
    for key, value in (("schema", 1), ("ids", 11), ("background_records", 13),
            ("record_bytes", 12), ("section_version", 1), ("image_commands", 3154),
            ("batches", 7), ("draw_calls", 7), ("browser_styles", 11),
            ("exact_matches", 11), ("profile_deltas", 0), ("pixel_samples", 20),
            ("differences", 0), ("package_bytes", 105344), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 background manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_BACKGROUND_IMAGE_REPEAT" or fields["status"] != "PASS":
        fail("CSS1 background profile/status mismatch")
    for path, content in generate_css1_background_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 background reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "background-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 11 or supported["background_records"] != 13 or \
            supported["image_commands"] != 3154 or supported["batches"] != 7 or \
            supported["draw_calls"] != 7 or supported["clips"] != 7 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 background comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 background package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_styles"] != 11 or browser["exact_matches"] != 11 or \
            browser["profile_deltas"] != 0 or browser["differences"] != 0 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 background browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["pixel_samples"] != 20 or rendering["pixel_differences"] != 0 or \
            not rendering["from_surface"] or len(rgba) != 640 * 480 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 background rendering evidence mismatch")
    if not evidence["scope"]["embedded_1x1_bmp_profile"] or \
            not evidence["scope"]["natural_size_no_repeat"] or \
            not evidence["scope"]["repeat_x_y_tiling_and_clipping"] or \
            not evidence["scope"]["invalid_repeat_suppressed"] or \
            not evidence["scope"]["position_attachment_shorthand_pending"] or \
            evidence["scope"]["complete_css1_claimed"] or \
            evidence["scope"]["existing_c99_abi_changed"] or \
            not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"]:
        fail("CSS1 background scope exceeds implemented behavior")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 background input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_background_smoke" not in cmake or \
            "athena_css1_background_corpus" not in cmake or \
            "athena_css1_background_disabled_smoke" not in cmake:
        fail("CSS1 background CTest registration is incomplete")


def validate_css1_position():
    case = "001193_css1_background_position"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "position-manifest.txt")
    for key, value in (("schema", 1), ("ids", 15), ("background_records", 17),
            ("record_bytes", 12), ("section_version", 1), ("image_commands", 2242),
            ("batches", 14), ("draw_calls", 14), ("browser_styles", 15),
            ("exact_matches", 14), ("profile_deltas", 1), ("pixel_samples", 28),
            ("differences", 0), ("package_bytes", 78208), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 position manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_BACKGROUND_POSITION_ATTACHMENT" or fields["status"] != "PASS":
        fail("CSS1 position profile/status mismatch")
    for path, content in generate_css1_position_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 position reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "position-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 15 or supported["background_records"] != 17 or \
            supported["image_commands"] != 2242 or supported["batches"] != 14 or \
            supported["draw_calls"] != 14 or supported["clips"] != 14 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 position comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 position package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_styles"] != 15 or browser["exact_matches"] != 14 or \
            browser["profile_deltas"] != 1 or browser["differences"] != 0 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 position browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["pixel_samples"] != 28 or rendering["pixel_differences"] != 0 or \
            not rendering["from_surface"] or len(rgba) != 640 * 480 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 position rendering evidence mismatch")
    if not evidence["scope"]["percentage_length_keyword_positions"] or \
            not evidence["scope"]["signed_q4_positions"] or \
            not evidence["scope"]["fixed_viewport_attachment"] or \
            not evidence["scope"]["repeat_offset_grid"] or \
            not evidence["scope"]["shorthand_pending"] or \
            evidence["scope"]["complete_css1_claimed"] or \
            evidence["scope"]["existing_c99_abi_changed"] or \
            not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"]:
        fail("CSS1 position scope exceeds implemented behavior")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 position input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_position_smoke" not in cmake or "athena_css1_position_corpus" not in cmake or \
            "athena_css1_position_disabled_smoke" not in cmake:
        fail("CSS1 position CTest registration is incomplete")


def validate_css1_shorthand():
    case = "001194_css1_background_shorthand"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "shorthand-manifest.txt")
    for key, value in (("schema", 1), ("ids", 8), ("background_records", 10),
            ("color_records", 10), ("record_bytes", 12), ("section_version", 1),
            ("image_commands", 72), ("batches", 8), ("draw_calls", 8),
            ("browser_styles", 8), ("exact_matches", 8), ("profile_deltas", 0),
            ("pixel_samples", 14), ("differences", 0), ("package_bytes", 6656),
            ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 shorthand manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_BACKGROUND_SHORTHAND" or fields["status"] != "PASS":
        fail("CSS1 shorthand profile/status mismatch")
    for path, content in generate_css1_shorthand_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 shorthand reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "shorthand-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 8 or supported["background_records"] != 10 or \
            supported["color_records"] != 10 or supported["image_commands"] != 72 or \
            supported["batches"] != 8 or supported["draw_calls"] != 8 or \
            supported["clips"] != 4 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 shorthand comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 shorthand package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_styles"] != 8 or browser["exact_matches"] != 8 or \
            browser["profile_deltas"] != 0 or browser["differences"] != 0 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 shorthand browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["pixel_samples"] != 14 or rendering["pixel_differences"] != 0 or \
            not rendering["from_surface"] or len(rgba) != 640 * 480 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 shorthand rendering evidence mismatch")
    if not evidence["scope"]["shorthand_reset_semantics"] or \
            not evidence["scope"]["per_longhand_priorities"] or \
            not evidence["scope"]["important_and_post_shorthand_overrides"] or \
            not evidence["scope"]["invalid_shorthand_suppressed"] or \
            evidence["scope"]["complete_css1_claimed"] or \
            evidence["scope"]["existing_c99_abi_changed"] or \
            not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"]:
        fail("CSS1 shorthand scope exceeds implemented behavior")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 shorthand input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_shorthand_smoke" not in cmake or "athena_css1_shorthand_corpus" not in cmake or \
            "athena_css1_shorthand_disabled_smoke" not in cmake:
        fail("CSS1 shorthand CTest registration is incomplete")


def validate_css1_spacing():
    case = "001195_css1_text_spacing"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "spacing-manifest.txt")
    for key, value in (("schema", 1), ("ids", 14), ("spacing_records", 16),
            ("record_bytes", 8), ("section_version", 1), ("text_runs", 42),
            ("glyphs", 42), ("commands", 42), ("batches", 1), ("draw_calls", 1),
            ("computed_values", 28), ("computed_exact", 26), ("computed_deltas", 2),
            ("glyph_offsets", 42), ("glyph_offsets_exact", 39),
            ("glyph_offsets_deltas", 3), ("visible_glyph_checks", 28),
            ("differences", 0), ("package_bytes", 8704), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 spacing manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_TEXT_SPACING" or fields["status"] != "PASS":
        fail("CSS1 spacing profile/status mismatch")
    for path, content in generate_css1_spacing_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 spacing reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "spacing-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 14 or supported["spacing_records"] != 16 or \
            supported["text_runs"] != 42 or supported["glyphs"] != 42 or \
            supported["commands"] != 42 or supported["batches"] != 1 or \
            supported["draw_calls"] != 1 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 spacing comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 spacing package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_values"] != 28 or browser["computed_exact"] != 26 or \
            browser["computed_deltas"] != 2 or browser["glyph_offsets"] != 42 or \
            browser["glyph_offsets_exact"] != 39 or browser["glyph_offsets_deltas"] != 3 or \
            browser["metric_cases_exact"] != 12 or browser["metric_cases_deltas"] != 2 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 spacing browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 28 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or len(rgba) != 640 * 480 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 spacing rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["normal_negative_lengths_inheritance"] or not scope["unitless_zero"] or \
            not scope["physical_and_font_relative_units"] or not scope["invalid_declaration_suppressed"] or \
            not scope["glyph_advances_and_paint_widths"] or scope["complete_css1_claimed"] or \
            scope["browser_identical_typography_claimed"] or scope["existing_c99_abi_changed"]:
        fail("CSS1 spacing scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"]:
        fail("CSS1 spacing validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 spacing input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_spacing_smoke" not in cmake or "athena_css1_spacing_corpus" not in cmake or \
            "athena_css1_spacing_disabled_smoke" not in cmake:
        fail("CSS1 spacing CTest registration is incomplete")


def validate_css1_decoration():
    case = "001196_css1_text_decoration"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "decoration-manifest.txt")
    for key, value in (("schema", 1), ("ids", 17), ("decoration_records", 19),
            ("record_bytes", 8), ("section_version", 1), ("text_runs", 17),
            ("glyphs", 68), ("decoration_lines", 16), ("commands", 33),
            ("batches", 26), ("draw_calls", 26), ("browser_styles", 17),
            ("exact_matches", 17), ("pixel_samples", 20), ("visible_glyph_checks", 68),
            ("differences", 0), ("package_bytes", 9536), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 decoration manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_TEXT_DECORATION" or fields["status"] != "PASS":
        fail("CSS1 decoration profile/status mismatch")
    for path, content in generate_css1_decoration_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 decoration reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "decoration-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 17 or supported["decoration_records"] != 19 or \
            supported["text_runs"] != 17 or supported["glyphs"] != 68 or \
            supported["decoration_lines"] != 16 or supported["commands"] != 33 or \
            supported["batches"] != 26 or supported["draw_calls"] != 26 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 decoration comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 decoration package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_styles"] != 17 or browser["exact_matches"] != 17 or \
            browser["differences"] != 0 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 decoration browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["pixel_samples"] != 20 or rendering["browser_pixel_differences"] != 0 or \
            rendering["visible_glyph_checks"] != 68 or rendering["athena_line_pixel_checks"] != 16 or \
            not rendering["from_surface"] or rendering["browser_pixel_identity_claimed"] or \
            len(rgba) != 640 * 480 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 decoration rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["none_and_three_line_flags"] or not scope["combined_values_and_duplicates_rejected"] or \
            not scope["invalid_declaration_suppressed"] or not scope["important_priority"] or \
            not scope["non_inherited_records_with_inline_propagation"] or \
            not scope["owner_color_and_child_overrides"] or not scope["deterministic_blink_phase"] or \
            scope["complete_css1_claimed"] or scope["browser_identical_typography_claimed"] or \
            scope["existing_c99_abi_changed"]:
        fail("CSS1 decoration scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"]:
        fail("CSS1 decoration validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 decoration input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_decoration_smoke" not in cmake or "athena_css1_decoration_corpus" not in cmake or \
            "athena_css1_decoration_disabled_smoke" not in cmake:
        fail("CSS1 decoration CTest registration is incomplete")


def validate_css1_transform():
    case = "001197_css1_text_transform"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "transform-manifest.txt")
    for key, value in (("schema", 1), ("ids", 18), ("transform_records", 20),
            ("record_bytes", 8), ("section_version", 1), ("text_runs", 54),
            ("glyphs", 187), ("commands", 54), ("batches", 1), ("draw_calls", 1),
            ("computed_styles", 18), ("computed_exact", 18), ("rendered_text", 18),
            ("rendered_text_exact", 18), ("visible_glyph_checks", 187),
            ("differences", 0), ("package_bytes", 13120), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 transform manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_TEXT_TRANSFORM" or fields["status"] != "PASS":
        fail("CSS1 transform profile/status mismatch")
    for path, content in generate_css1_transform_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 transform reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "transform-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 18 or supported["transform_records"] != 20 or \
            supported["text_runs"] != 54 or supported["glyphs"] != 187 or \
            supported["commands"] != 54 or supported["batches"] != 1 or \
            supported["draw_calls"] != 1 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 transform comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 transform package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_styles"] != 18 or browser["computed_exact"] != 18 or \
            browser["rendered_text"] != 18 or browser["rendered_text_exact"] != 18 or \
            browser["differences"] != 0 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 transform browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 187 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or len(rgba) != 640 * 480 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 transform rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["none_capitalize_uppercase_lowercase"] or not scope["word_boundaries"] or \
            not scope["inheritance_and_invalid_suppression"] or not scope["case_insensitive_keywords"] or \
            not scope["ascii_latin1_greek_cyrillic_mappings"] or \
            scope["multi_codepoint_and_full_unicode_claimed"] or scope["complete_css1_claimed"] or \
            scope["browser_identical_typography_claimed"] or scope["existing_c99_abi_changed"]:
        fail("CSS1 transform scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"]:
        fail("CSS1 transform validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 transform input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_transform_smoke" not in cmake or "athena_css1_transform_corpus" not in cmake or \
            "athena_css1_transform_disabled_smoke" not in cmake:
        fail("CSS1 transform CTest registration is incomplete")


def validate_css1_align():
    case = "001198_css1_text_align"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "align-manifest.txt")
    for key, value in (("schema", 1), ("ids", 14), ("align_records", 16),
            ("record_bytes", 8), ("section_version", 1), ("text_runs", 52),
            ("glyphs", 87), ("commands", 52), ("batches", 1), ("draw_calls", 1),
            ("computed_styles", 14), ("computed_exact", 14), ("glyph_positions", 87),
            ("glyph_positions_exact", 87), ("visible_glyph_checks", 68),
            ("differences", 0), ("package_bytes", 10560), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 align manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_TEXT_ALIGN" or fields["status"] != "PASS":
        fail("CSS1 align profile/status mismatch")
    for path, content in generate_css1_align_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 align reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "align-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 14 or supported["align_records"] != 16 or \
            supported["text_runs"] != 52 or supported["glyphs"] != 87 or \
            supported["commands"] != 52 or supported["batches"] != 1 or \
            supported["draw_calls"] != 1 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 align comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 align package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_styles"] != 14 or browser["computed_exact"] != 14 or \
            browser["glyph_positions"] != 87 or browser["glyph_positions_exact"] != 87 or \
            browser["differences"] != 0 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 align browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 68 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or len(rgba) != 640 * 480 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 align rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["left_center_right_justify"] or not scope["natural_wrap_and_last_line_left"] or \
            not scope["trailing_whitespace_excluded"] or not scope["justified_run_widths"] or \
            not scope["block_containers_only"] or not scope["inheritance_and_invalid_suppression"] or \
            not scope["case_insensitive_keywords"] or scope["complete_css1_claimed"] or \
            scope["browser_identical_typography_claimed"] or scope["existing_c99_abi_changed"]:
        fail("CSS1 align scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"]:
        fail("CSS1 align validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 align input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_align_smoke" not in cmake or "athena_css1_align_corpus" not in cmake or \
            "athena_css1_align_disabled_smoke" not in cmake:
        fail("CSS1 align CTest registration is incomplete")


def validate_css1_indent():
    case = "001199_css1_text_indent"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "indent-manifest.txt")
    for key, value in (("schema", 1), ("ids", 18), ("indent_records", 20),
            ("record_bytes", 8), ("section_version", 1), ("text_runs", 60),
            ("glyphs", 99), ("commands", 60), ("batches", 1), ("draw_calls", 1),
            ("computed_values", 18), ("computed_exact", 16), ("computed_deltas", 2),
            ("glyph_positions", 99), ("glyph_positions_exact", 97),
            ("glyph_positions_deltas", 2), ("visible_glyph_checks", 78),
            ("differences", 0), ("package_bytes", 12800), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 indent manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_TEXT_INDENT" or fields["status"] != "PASS":
        fail("CSS1 indent profile/status mismatch")
    for path, content in generate_css1_indent_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 indent reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "indent-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 18 or supported["indent_records"] != 20 or \
            supported["text_runs"] != 60 or supported["glyphs"] != 99 or \
            supported["commands"] != 60 or supported["batches"] != 1 or \
            supported["draw_calls"] != 1 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 indent comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 indent package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_values"] != 18 or browser["computed_exact"] != 16 or \
            browser["computed_deltas"] != 2 or browser["glyph_positions"] != 99 or \
            browser["glyph_positions_exact"] != 97 or browser["glyph_positions_deltas"] != 2 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 indent browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 78 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or len(rgba) != 640 * 480 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 indent rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["signed_lengths_and_percentages"] or not scope["first_line_only"] or \
            not scope["negative_indent_and_clipping"] or not scope["inheritance_and_invalid_suppression"] or \
            not scope["center_alignment_composition"] or not scope["trailing_space_wrap_fixed"] or \
            scope["complete_css1_claimed"] or scope["browser_identical_typography_claimed"] or \
            scope["existing_c99_abi_changed"]:
        fail("CSS1 indent scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"]:
        fail("CSS1 indent validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 indent input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_indent_smoke" not in cmake or "athena_css1_indent_corpus" not in cmake or \
            "athena_css1_indent_disabled_smoke" not in cmake:
        fail("CSS1 indent CTest registration is incomplete")


def validate_css1_vertical():
    case = "001200_css1_vertical_align"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "vertical-manifest.txt")
    for key, value in (("schema", 1), ("ids", 43), ("targets", 24),
            ("vertical_records", 45), ("record_bytes", 8), ("section_version", 1),
            ("text_runs", 60), ("glyphs", 60), ("commands", 60), ("batches", 1),
            ("draw_calls", 1), ("computed_values", 24), ("computed_exact", 22),
            ("computed_deltas", 2), ("line_heights", 18), ("line_heights_exact", 16),
            ("line_heights_deltas", 2), ("relative_positions", 24), ("relative_exact", 22),
            ("relative_deltas", 2), ("absolute_glyph_y", 60), ("absolute_exact", 36),
            ("absolute_deltas", 24), ("visible_glyph_checks", 60), ("differences", 0),
            ("package_bytes", 17216), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 vertical manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_VERTICAL_ALIGN" or fields["status"] != "PASS":
        fail("CSS1 vertical profile/status mismatch")
    for path, content in generate_css1_vertical_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 vertical reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "vertical-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 43 or supported["targets"] != 24 or \
            supported["vertical_records"] != 45 or supported["text_runs"] != 60 or \
            supported["glyphs"] != 60 or supported["commands"] != 60 or \
            supported["batches"] != 1 or supported["draw_calls"] != 1 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 vertical comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 vertical package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_values"] != 24 or browser["computed_exact"] != 22 or \
            browser["computed_deltas"] != 2 or browser["line_heights"] != 18 or \
            browser["line_heights_exact"] != 16 or browser["line_heights_deltas"] != 2 or \
            browser["relative_positions"] != 24 or browser["relative_positions_exact"] != 22 or \
            browser["relative_positions_deltas"] != 2 or browser["absolute_glyph_y"] != 60 or \
            browser["absolute_glyph_y_exact"] != 36 or browser["absolute_glyph_y_deltas"] != 24 or \
            browser["horizontal_dom_checks"] != 60 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 vertical browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 60 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or len(rgba) != 640 * 480 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 vertical rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["all_css1_keywords"] or not scope["signed_lengths_and_percentages"] or \
            not scope["percentages_use_own_line_height"] or \
            not scope["real_top_bottom_with_tall_sibling"] or not scope["line_box_growth"] or \
            not scope["nested_physical_offsets_and_explicit_inherit"] or \
            not scope["invalid_suppression"] or not scope["fixed_reference_keyword_metrics"] or \
            scope["replaced_inline_and_table_cell_coverage"] or scope["complete_css1_claimed"] or \
            scope["browser_identical_typography_claimed"] or scope["existing_c99_abi_changed"]:
        fail("CSS1 vertical scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"] or \
            not evidence["validation"]["compile_and_runtime_switches"]:
        fail("CSS1 vertical validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 vertical input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_vertical_smoke" not in cmake or "athena_css1_vertical_corpus" not in cmake or \
            "athena_css1_vertical_disabled_smoke" not in cmake:
        fail("CSS1 vertical CTest registration is incomplete")


def validate_css1_margin():
    case = "001201_css1_margins"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "margins-manifest.txt")
    for key, value in (("schema", 1), ("ids", 50), ("targets", 27),
            ("margin_records", 52), ("record_bytes", 12), ("section_version", 1),
            ("text_runs", 29), ("glyphs", 29), ("commands", 29), ("batches", 1),
            ("draw_calls", 1), ("computed_values", 108), ("computed_exact", 100),
            ("computed_deltas", 8), ("local_geometry", 108), ("geometry_exact", 101),
            ("geometry_deltas", 7), ("glyph_y", 29), ("glyph_exact", 27),
            ("glyph_deltas", 2), ("visible_glyph_checks", 28), ("fully_clipped_glyphs", 1),
            ("differences", 0), ("package_bytes", 16640), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 margin manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_MARGINS" or fields["status"] != "PASS":
        fail("CSS1 margin profile/status mismatch")
    for path, content in generate_css1_margin_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 margin reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "margins-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 50 or supported["targets"] != 27 or \
            supported["margin_records"] != 52 or supported["text_runs"] != 29 or \
            supported["glyphs"] != 29 or supported["commands"] != 29 or \
            supported["batches"] != 1 or supported["draw_calls"] != 1 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 margin comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 margin package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_values"] != 108 or browser["computed_exact"] != 100 or \
            browser["computed_deltas"] != 8 or browser["local_geometry"] != 108 or \
            browser["local_geometry_exact"] != 101 or browser["local_geometry_deltas"] != 7 or \
            browser["glyph_y"] != 29 or browser["glyph_y_exact"] != 27 or \
            browser["glyph_y_deltas"] != 2 or browser["horizontal_dom_checks"] != 29 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 margin browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 28 or rendering["fully_clipped_glyphs"] != 1 or \
            not rendering["from_surface"] or rendering["browser_pixel_identity_claimed"] or \
            len(rgba) != 640 * 900 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 margin rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["four_longhands_and_shorthand"] or not scope["signed_lengths_percentages_auto"] or \
            not scope["content_box_padding_and_containing_width"] or \
            not scope["explicit_inherit_no_implicit"] or \
            not scope["positive_negative_mixed_sibling_collapsing"] or \
            scope["parent_child_margin_collapsing"] or not scope["inline_vertical_margins_ignored"] or \
            scope["complete_css1_claimed"] or scope["browser_identical_typography_claimed"] or \
            scope["existing_c99_abi_changed"]:
        fail("CSS1 margin scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"] or \
            not evidence["validation"]["compile_and_runtime_switches"]:
        fail("CSS1 margin validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 margin input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_margin_smoke" not in cmake or "athena_css1_margin_corpus" not in cmake or \
            "athena_css1_margin_disabled_smoke" not in cmake:
        fail("CSS1 margin CTest registration is incomplete")


def validate_css1_padding():
    case = "001202_css1_padding"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "padding-manifest.txt")
    for key, value in (("schema", 1), ("ids", 39), ("targets", 20),
            ("padding_records", 41), ("record_bytes", 12), ("section_version", 1),
            ("text_runs", 22), ("glyphs", 22), ("commands", 22), ("batches", 1),
            ("draw_calls", 1), ("computed_values", 80), ("computed_exact", 72),
            ("computed_deltas", 8), ("local_geometry", 80), ("geometry_exact", 73),
            ("geometry_deltas", 7), ("glyph_y", 22), ("glyph_exact", 20),
            ("glyph_deltas", 2), ("visible_glyph_checks", 22), ("differences", 0),
            ("package_bytes", 13248), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 padding manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_PADDING" or fields["status"] != "PASS":
        fail("CSS1 padding profile/status mismatch")
    for path, content in generate_css1_padding_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 padding reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "padding-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 39 or supported["targets"] != 20 or \
            supported["padding_records"] != 41 or supported["text_runs"] != 22 or \
            supported["glyphs"] != 22 or supported["commands"] != 22 or \
            supported["batches"] != 1 or supported["draw_calls"] != 1 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 padding comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 padding package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_values"] != 80 or browser["computed_exact"] != 72 or \
            browser["computed_deltas"] != 8 or browser["local_geometry"] != 80 or \
            browser["local_geometry_exact"] != 73 or browser["local_geometry_deltas"] != 7 or \
            browser["glyph_y"] != 22 or browser["glyph_y_exact"] != 20 or \
            browser["glyph_y_deltas"] != 2 or browser["horizontal_dom_checks"] != 22 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 padding browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 22 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or len(rgba) != 640 * 900 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 padding rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["four_longhands_and_shorthand"] or not scope["nonnegative_lengths_percentages"] or \
            not scope["negative_and_auto_rejected"] or not scope["content_box_and_containing_width"] or \
            not scope["explicit_inherit_no_implicit"] or not scope["auto_width_and_nested_boxes"] or \
            not scope["inline_vertical_padding_preserves_baseline"] or \
            scope["complete_css1_claimed"] or scope["browser_identical_typography_claimed"] or \
            scope["existing_c99_abi_changed"]:
        fail("CSS1 padding scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"] or \
            not evidence["validation"]["compile_and_runtime_switches"]:
        fail("CSS1 padding validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 padding input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_padding_smoke" not in cmake or "athena_css1_padding_corpus" not in cmake or \
            "athena_css1_padding_disabled_smoke" not in cmake:
        fail("CSS1 padding CTest registration is incomplete")


def validate_css1_border():
    case = "001203_css1_border_width"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "border-manifest.txt")
    for key, value in (("schema", 1), ("ids", 47), ("targets", 24),
            ("border_records", 49), ("record_bytes", 12), ("section_version", 1),
            ("text_runs", 4), ("glyphs", 4), ("commands", 96), ("batches", 4),
            ("draw_calls", 4), ("computed_values", 96), ("computed_exact", 92),
            ("computed_deltas", 4), ("local_geometry", 96), ("geometry_exact", 91),
            ("geometry_deltas", 5), ("glyph_y", 4), ("glyph_exact", 4),
            ("glyph_deltas", 0), ("border_pixel_samples", 96), ("pixel_exact", 96),
            ("visible_glyph_checks", 4), ("differences", 0), ("package_bytes", 16448),
            ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 border manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_BORDER_WIDTH" or fields["status"] != "PASS":
        fail("CSS1 border profile/status mismatch")
    for path, content in generate_css1_border_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 border reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "border-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 47 or supported["targets"] != 24 or \
            supported["border_records"] != 49 or supported["text_runs"] != 4 or \
            supported["glyphs"] != 4 or supported["commands"] != 96 or \
            supported["batches"] != 4 or supported["draw_calls"] != 4 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 border comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 border package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_values"] != 96 or browser["computed_exact"] != 92 or \
            browser["computed_deltas"] != 4 or browser["local_geometry"] != 96 or \
            browser["local_geometry_exact"] != 91 or browser["local_geometry_deltas"] != 5 or \
            browser["glyph_y"] != 4 or browser["glyph_y_exact"] != 4 or \
            browser["glyph_y_deltas"] != 0 or browser["horizontal_dom_checks"] != 4 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 border browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 4 or rendering["border_pixel_samples"] != 96 or \
            rendering["border_pixel_samples_exact"] != 96 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or len(rgba) != 640 * 900 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 border rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["four_longhands_and_shorthand"] or not scope["thin_medium_thick"] or \
            not scope["nonnegative_lengths_and_whole_pixel_used_values"] or \
            not scope["negative_percent_auto_rejected"] or not scope["explicit_inherit_no_implicit"] or \
            not scope["auto_width_and_content_box"] or not scope["inline_borders_preserve_baseline"] or \
            not scope["solid_style_composition_only"] or scope["other_border_styles"] or \
            scope["complete_css1_claimed"] or scope["browser_identical_typography_claimed"] or \
            scope["existing_c99_abi_changed"]:
        fail("CSS1 border scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"] or \
            not evidence["validation"]["compile_and_runtime_switches"]:
        fail("CSS1 border validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 border input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_border_smoke" not in cmake or "athena_css1_border_corpus" not in cmake or \
            "athena_css1_border_disabled_smoke" not in cmake:
        fail("CSS1 border CTest registration is incomplete")


def validate_css1_border_color():
    case = "001204_css1_border_color"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "colors-manifest.txt")
    for key, value in (("schema", 1), ("ids", 39), ("targets", 20),
            ("border_color_records", 41), ("record_bytes", 20), ("section_version", 1),
            ("text_runs", 3), ("glyphs", 3), ("commands", 83), ("batches", 4),
            ("draw_calls", 4), ("computed_values", 80), ("computed_exact", 80),
            ("computed_deltas", 0), ("local_geometry", 80), ("geometry_exact", 77),
            ("geometry_deltas", 3), ("glyph_y", 3), ("glyph_exact", 3),
            ("glyph_deltas", 0), ("border_pixel_samples", 80), ("pixel_exact", 80),
            ("visible_glyph_checks", 3), ("differences", 0), ("package_bytes", 15232),
            ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 border-color manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_BORDER_COLOR" or fields["status"] != "PASS":
        fail("CSS1 border-color profile/status mismatch")
    for path, content in generate_css1_border_color_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 border-color reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "colors-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 39 or supported["targets"] != 20 or \
            supported["border_color_records"] != 41 or supported["text_runs"] != 3 or \
            supported["glyphs"] != 3 or supported["commands"] != 83 or \
            supported["batches"] != 4 or supported["draw_calls"] != 4 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 border-color comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 border-color package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_values"] != 80 or browser["computed_exact"] != 80 or \
            browser["computed_deltas"] != 0 or browser["local_geometry"] != 80 or \
            browser["local_geometry_exact"] != 77 or browser["local_geometry_deltas"] != 3 or \
            browser["glyph_y"] != 3 or browser["glyph_y_exact"] != 3 or \
            browser["glyph_y_deltas"] != 0 or browser["horizontal_dom_checks"] != 3 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 border-color browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 3 or rendering["border_pixel_samples"] != 80 or \
            rendering["border_pixel_samples_exact"] != 80 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or len(rgba) != 640 * 900 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 border-color rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["four_longhands_and_shorthand"] or not scope["currentcolor_and_custom_rgba"] or \
            not scope["hex_rgb_percent_clamping"] or not scope["transparent_border"] or \
            not scope["explicit_inherit_no_implicit"] or \
            not scope["raw_byte_components_without_interning"] or \
            not scope["inline_borders_preserve_baseline"] or scope["other_border_styles"] or \
            scope["complete_css1_claimed"] or scope["browser_identical_typography_claimed"] or \
            scope["existing_c99_abi_changed"]:
        fail("CSS1 border-color scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"] or \
            not evidence["validation"]["compile_and_runtime_switches"]:
        fail("CSS1 border-color validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 border-color input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_border_color_smoke" not in cmake or "athena_css1_border_color_corpus" not in cmake or \
            "athena_css1_border_color_disabled_smoke" not in cmake:
        fail("CSS1 border-color CTest registration is incomplete")


def validate_css1_border_style():
    case = "001205_css1_border_style"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "styles-manifest.txt")
    for key, value in (("schema", 1), ("ids", 51), ("targets", 26),
            ("border_style_records", 53), ("record_bytes", 8), ("section_version", 1),
            ("feature_extension_section", 54), ("border_style_section", 55), ("feature_id", 64),
            ("text_runs", 3), ("glyphs", 3), ("commands", 356), ("batches", 4),
            ("draw_calls", 4), ("computed_values", 204), ("computed_exact", 204),
            ("computed_deltas", 0), ("local_geometry", 104), ("geometry_exact", 101),
            ("geometry_deltas", 3), ("glyph_y", 3), ("glyph_exact", 3),
            ("glyph_deltas", 0), ("fragment_pixel_samples", 353), ("pixel_exact", 345),
            ("pixel_deltas", 8), ("empty_side_pixel_samples", 20), ("empty_side_exact", 20),
            ("visible_glyph_checks", 3), ("differences", 0), ("package_bytes", 27264),
            ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 border-style manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_BORDER_STYLE" or fields["status"] != "PASS":
        fail("CSS1 border-style profile/status mismatch")
    for path, content in generate_css1_border_style_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 border-style reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "styles-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 51 or supported["targets"] != 26 or \
            supported["border_style_records"] != 53 or supported["text_runs"] != 3 or \
            supported["glyphs"] != 3 or supported["commands"] != 356 or \
            supported["batches"] != 4 or supported["draw_calls"] != 4 or \
            supported["feature_extension_section"] != 54 or supported["border_style_section"] != 55 or \
            supported["feature_id"] != 64 or supported["sections"] != 30 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 border-style comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 border-style package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_values"] != 204 or browser["computed_exact"] != 204 or \
            browser["computed_deltas"] != 0 or browser["local_geometry"] != 104 or \
            browser["local_geometry_exact"] != 101 or browser["local_geometry_deltas"] != 3 or \
            browser["glyph_y"] != 3 or browser["glyph_y_exact"] != 3 or \
            browser["glyph_y_deltas"] != 0 or browser["horizontal_dom_checks"] != 3 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 border-style browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 3 or rendering["fragment_pixel_samples"] != 353 or \
            rendering["fragment_pixel_samples_exact"] != 345 or \
            rendering["fragment_pixel_samples_deltas"] != 8 or \
            rendering["empty_side_pixel_samples"] != 20 or \
            rendering["empty_side_pixel_samples_exact"] != 20 or \
            rendering["raster_deltas_by_id"] != {"style-inline": 4, "style-parent-inherit": 4} or \
            not rendering["from_surface"] or rendering["browser_pixel_identity_claimed"] or \
            len(rgba) != 640 * 900 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 border-style rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["four_longhands_and_shorthand"] or not scope["all_css1_keywords_and_hidden"] or \
            not scope["explicit_inherit_no_implicit"] or not scope["initial_medium_and_zero_width"] or \
            not scope["dotted_square_core"] or not scope["dashed_2w_1w_pattern"] or \
            not scope["double_and_3d_fragments"] or not scope["inline_borders_preserve_baseline"] or \
            scope["complete_css1_claimed"] or scope["browser_identical_typography_claimed"] or \
            scope["existing_config_and_header_abi_changed"]:
        fail("CSS1 border-style scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"] or \
            not evidence["validation"]["compile_and_runtime_switches"]:
        fail("CSS1 border-style validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 border-style input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_border_style_smoke" not in cmake or "athena_css1_border_style_corpus" not in cmake or \
            "athena_css1_border_style_disabled_smoke" not in cmake:
        fail("CSS1 border-style CTest registration is incomplete")


def validate_css1_border_shorthand():
    case = "001206_css1_border_shorthand"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "shorthand-manifest.txt")
    for key, value in (("schema", 1), ("ids", 57), ("targets", 29),
            ("border_shorthand_records", 59), ("section_version", 1), ("feature_id", 65),
            ("text_runs", 3), ("glyphs", 3), ("commands", 607), ("batches", 4),
            ("draw_calls", 4), ("computed_styles", 228), ("style_exact", 228),
            ("computed_colors", 228), ("color_exact", 228), ("used_widths_nonzero", 85),
            ("used_width_exact", 85), ("local_geometry", 116), ("geometry_exact", 113),
            ("geometry_deltas", 3), ("glyph_y", 3), ("glyph_exact", 3),
            ("glyph_deltas", 0), ("fragment_pixel_samples", 604), ("pixel_exact", 388),
            ("pixel_deltas", 216), ("empty_side_pixel_samples", 31), ("empty_side_exact", 31),
            ("visible_glyph_checks", 3), ("differences", 0), ("package_bytes", 37376),
            ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 border-shorthand manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_BORDER_SHORTHAND" or fields["status"] != "PASS":
        fail("CSS1 border-shorthand profile/status mismatch")
    for path, content in generate_css1_border_shorthand_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 border-shorthand reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "shorthand-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 57 or supported["targets"] != 29 or \
            supported["border_shorthand_records"] != 59 or supported["text_runs"] != 3 or \
            supported["glyphs"] != 3 or supported["commands"] != 607 or \
            supported["batches"] != 4 or supported["draw_calls"] != 4 or \
            supported["feature_extension_section"] != 54 or supported["feature_id"] != 65 or \
            supported["sections"] != 30 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 border-shorthand comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 border-shorthand package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_styles"] != 228 or browser["computed_style_exact"] != 228 or \
            browser["computed_colors"] != 228 or browser["computed_color_exact"] != 228 or \
            browser["used_widths_nonzero"] != 85 or browser["used_width_exact"] != 85 or \
            browser["local_geometry"] != 116 or browser["local_geometry_exact"] != 113 or \
            browser["local_geometry_deltas"] != 3 or browser["glyph_y"] != 3 or \
            browser["glyph_y_exact"] != 3 or browser["glyph_y_deltas"] != 0 or \
            browser["horizontal_dom_checks"] != 3 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 border-shorthand browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 3 or rendering["fragment_pixel_samples"] != 604 or \
            rendering["fragment_pixel_samples_exact"] != 388 or \
            rendering["fragment_pixel_samples_deltas"] != 216 or \
            rendering["empty_side_pixel_samples"] != 31 or \
            rendering["empty_side_pixel_samples_exact"] != 31 or \
            not rendering["from_surface"] or rendering["browser_pixel_identity_claimed"] or \
            len(rgba) != 640 * 900 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 border-shorthand rendering evidence mismatch")
    expected_deltas = {
        "shorthand-cascade": 11, "shorthand-child-inherit": 20, "shorthand-full-side": 38,
        "shorthand-inline": 9, "shorthand-parent-inherit": 22, "shorthand-side-full": 68,
        "shorthand-side-reorder": 9, "shorthand-style-missing": 30, "shorthand-top": 9,
    }
    if rendering["raster_deltas_by_id"] != expected_deltas:
        fail("CSS1 border-shorthand raster delta inventory mismatch")
    scope = evidence["scope"]
    if not scope["full_and_four_side_shorthands"] or not scope["reset_width_style_color"] or \
            not scope["arbitrary_component_order"] or not scope["important_and_longhand_priorities"] or \
            not scope["explicit_inherit_no_implicit"] or not scope["currentcolor_12_byte_lookup"] or \
            not scope["longhand_document_detector_lengths"] or \
            not scope["inline_borders_preserve_baseline"] or scope["complete_css1_claimed"] or \
            scope["browser_identical_typography_claimed"] or \
            scope["existing_config_and_header_abi_changed"] or scope["new_binary_record_section_required"]:
        fail("CSS1 border-shorthand scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["disabled_baked_records_compatible"] or \
            not evidence["validation"]["compile_and_runtime_switches"]:
        fail("CSS1 border-shorthand validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 border-shorthand input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_border_shorthand_smoke" not in cmake or \
            "athena_css1_border_shorthand_corpus" not in cmake or \
            "athena_css1_border_shorthand_disabled_smoke" not in cmake:
        fail("CSS1 border-shorthand CTest registration is incomplete")


def validate_css1_display():
    case = "001207_css1_display"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "display-manifest.txt")
    for key, value in (("schema", 1), ("ids", 25), ("display_records", 28),
            ("record_bytes", 4), ("section_version", 1), ("feature_extension_section", 54),
            ("display_section", 56), ("feature_id", 66), ("text_runs", 19), ("glyphs", 54),
            ("commands", 19), ("batches", 1), ("draw_calls", 1), ("list_markers", 8),
            ("marker_glyphs", 11), ("computed_display", 25), ("display_exact", 25),
            ("display_deltas", 0), ("local_geometry", 88), ("geometry_exact", 85),
            ("geometry_deltas", 3), ("normal_glyphs", 43), ("glyph_exact", 43),
            ("glyph_deltas", 0), ("visible_glyph_checks", 54), ("differences", 0),
            ("package_bytes", 8896), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 display manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_DISPLAY" or fields["status"] != "PASS":
        fail("CSS1 display profile/status mismatch")
    for path, content in generate_css1_display_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 display reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "display-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 25 or supported["display_records"] != 28 or \
            supported["text_runs"] != 19 or supported["glyphs"] != 54 or \
            supported["commands"] != 19 or supported["batches"] != 1 or \
            supported["draw_calls"] != 1 or supported["list_markers"] != 8 or \
            supported["marker_glyphs"] != 11 or supported["feature_extension_section"] != 54 or \
            supported["display_section"] != 56 or supported["feature_id"] != 66 or \
            supported["sections"] != 28 or supported["dom_nodes"] != 52 or \
            supported["boxes"] != 23 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 display comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 display package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_display"] != 25 or browser["computed_display_exact"] != 25 or \
            browser["computed_display_deltas"] != 0 or browser["local_geometry"] != 88 or \
            browser["local_geometry_exact"] != 85 or browser["local_geometry_deltas"] != 3 or \
            browser["normal_glyphs"] != 43 or browser["glyph_y_exact"] != 43 or \
            browser["glyph_y_deltas"] != 0 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 display browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 54 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or len(rgba) != 640 * 900 * 4 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 display rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["block_inline_list_item_none"] or not scope["explicit_inherit_no_implicit"] or \
            not scope["hidden_descendants_records_without_boxes"] or \
            not scope["ul_bullet_and_ol_decimal"] or not scope["outside_markers_without_dom_nodes"] or \
            scope["complete_css1_claimed"] or scope["browser_identical_typography_claimed"] or \
            scope["existing_config_and_header_abi_changed"]:
        fail("CSS1 display scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"] or \
            not evidence["validation"]["compile_and_runtime_switches"]:
        fail("CSS1 display validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 display input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_display_smoke" not in cmake or "athena_css1_display_corpus" not in cmake or \
            "athena_css1_display_disabled_smoke" not in cmake:
        fail("CSS1 display CTest registration is incomplete")


def validate_css1_float():
    case = "001208_css1_float_clear"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "float-manifest.txt")
    for key, value in (("schema", 1), ("ids", 38), ("float_records", 40),
            ("record_bytes", 4), ("section_version", 1), ("feature_extension_section", 54),
            ("float_section", 57), ("feature_id", 67), ("text_runs", 41), ("glyphs", 80),
            ("commands", 41), ("batches", 1), ("draw_calls", 1), ("wrapped_line_breaks", 2),
            ("computed_float", 38), ("float_exact", 38), ("float_deltas", 0),
            ("computed_clear", 38), ("clear_exact", 38), ("clear_deltas", 0),
            ("local_geometry", 152), ("geometry_exact", 148), ("geometry_deltas", 4),
            ("normal_glyphs", 80), ("glyph_exact", 80), ("glyph_deltas", 0),
            ("visible_glyph_checks", 80), ("raster_pixel_deltas", 5459),
            ("athena_nonwhite_pixels", 3696), ("browser_nonwhite_pixels", 3158),
            ("differences", 0), ("package_bytes", 14272), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 float manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_FLOAT" or fields["status"] != "PASS":
        fail("CSS1 float profile/status mismatch")
    for path, content in generate_css1_float_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 float reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "float-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 38 or supported["float_records"] != 40 or \
            supported["text_runs"] != 41 or supported["glyphs"] != 80 or \
            supported["commands"] != 41 or supported["batches"] != 1 or \
            supported["draw_calls"] != 1 or supported["wrapped_line_breaks"] != 2 or \
            supported["feature_extension_section"] != 54 or supported["float_section"] != 57 or \
            supported["feature_id"] != 67 or supported["sections"] != 28 or \
            supported["dom_nodes"] != 80 or supported["boxes"] != 39 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 float comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 float package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_float"] != 38 or browser["computed_float_exact"] != 38 or \
            browser["computed_float_deltas"] != 0 or browser["computed_clear"] != 38 or \
            browser["computed_clear_exact"] != 38 or browser["computed_clear_deltas"] != 0 or \
            browser["local_geometry"] != 152 or browser["local_geometry_exact"] != 148 or \
            browser["local_geometry_deltas"] != 4 or browser["normal_glyphs"] != 80 or \
            browser["glyph_y_exact"] != 80 or browser["glyph_y_deltas"] != 0 or \
            browser["wrapped_line_breaks"] != 2 or browser["wrapped_line_breaks_exact"] != 2 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 float browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 80 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or len(rgba) != 640 * 900 * 4 or \
            rendering["raster_pixel_deltas"] != 5459 or \
            rendering["athena_nonwhite_pixels"] != 3696 or \
            rendering["browser_nonwhite_pixels"] != 3158 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 float rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["left_right_none"] or not scope["clear_left_right_both_none"] or \
            not scope["explicit_clear_inherit_no_implicit_float"] or \
            not scope["normal_block_full_width_line_shortening"] or \
            not scope["independent_cases_clear_isolation"] or \
            not scope["basic_sibling_float_profile_only"] or scope["complete_css_float_claimed"] or \
            scope["browser_identical_typography_claimed"] or scope["existing_config_and_header_abi_changed"]:
        fail("CSS1 float scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"] or \
            not evidence["validation"]["compile_and_runtime_switches"]:
        fail("CSS1 float validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 float input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_float_smoke" not in cmake or "athena_css1_float_corpus" not in cmake or \
            "athena_css1_float_disabled_smoke" not in cmake:
        fail("CSS1 float CTest registration is incomplete")


def validate_css1_list_style():
    case = "001209_css1_list_style"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "list-manifest.txt")
    for key, value in (("schema", 1), ("ids", 58), ("list_style_records", 61),
            ("record_bytes", 8), ("section_version", 1), ("feature_extension_section", 54),
            ("list_style_section", 58), ("feature_id", 68), ("text_runs", 58), ("glyphs", 87),
            ("commands", 62), ("batches", 9), ("draw_calls", 9), ("text_markers", 25),
            ("image_markers", 4), ("marker_glyphs", 54), ("computed_type", 58),
            ("type_exact", 58), ("type_deltas", 0), ("computed_position", 58),
            ("position_exact", 58), ("position_deltas", 0), ("computed_image", 58),
            ("image_exact", 58), ("image_deltas", 0), ("local_geometry", 232),
            ("geometry_exact", 232), ("geometry_deltas", 0), ("normal_glyphs", 33),
            ("glyph_y_exact", 33), ("glyph_y_deltas", 0), ("glyph_x_exact", 28),
            ("glyph_x_deltas", 5), ("image_pixel_exact", 4), ("visible_glyph_checks", 87),
            ("raster_pixel_deltas", 5510), ("athena_nonwhite_pixels", 3320),
            ("browser_nonwhite_pixels", 2656), ("differences", 0),
            ("package_bytes", 19904), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 list-style manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_LIST_STYLE" or fields["status"] != "PASS":
        fail("CSS1 list-style profile/status mismatch")
    for path, content in generate_css1_list_style_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 list-style reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "list-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 58 or supported["list_style_records"] != 61 or \
            supported["text_runs"] != 58 or supported["glyphs"] != 87 or \
            supported["commands"] != 62 or supported["batches"] != 9 or \
            supported["draw_calls"] != 9 or supported["text_markers"] != 25 or \
            supported["image_markers"] != 4 or supported["marker_glyphs"] != 54 or \
            supported["feature_extension_section"] != 54 or supported["list_style_section"] != 58 or \
            supported["feature_id"] != 68 or supported["sections"] != 31 or \
            supported["dom_nodes"] != 96 or supported["boxes"] != 59 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 list-style comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 list-style package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_type"] != 58 or browser["computed_type_exact"] != 58 or \
            browser["computed_type_deltas"] != 0 or browser["computed_position"] != 58 or \
            browser["computed_position_exact"] != 58 or browser["computed_position_deltas"] != 0 or \
            browser["computed_image"] != 58 or browser["computed_image_exact"] != 58 or \
            browser["computed_image_deltas"] != 0 or browser["local_geometry"] != 232 or \
            browser["local_geometry_exact"] != 232 or browser["local_geometry_deltas"] != 0 or \
            browser["normal_glyphs"] != 33 or browser["glyph_y_exact"] != 33 or \
            browser["glyph_y_deltas"] != 0 or browser["glyph_x_exact"] != 28 or \
            browser["glyph_x_deltas"] != 5 or browser["image_pixel_exact"] != 4 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 list-style browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 87 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or len(rgba) != 640 * 900 * 4 or \
            rendering["raster_pixel_deltas"] != 5510 or \
            rendering["athena_nonwhite_pixels"] != 3320 or \
            rendering["browser_nonwhite_pixels"] != 2656 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 list-style rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["all_nine_css1_types"] or not scope["roman_alpha_and_decimal_sequences"] or \
            not scope["embedded_and_missing_image_fallback"] or not scope["inside_outside"] or \
            not scope["shorthand_reset_invalid_and_inherit"] or not scope["none_suppresses_marker"] or \
            scope["complete_css1_claimed"] or scope["browser_identical_typography_claimed"] or \
            scope["existing_config_and_header_abi_changed"]:
        fail("CSS1 list-style scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"] or \
            not evidence["validation"]["compile_and_runtime_switches"]:
        fail("CSS1 list-style validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 list-style input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_list_style_smoke" not in cmake or "athena_css1_list_style_corpus" not in cmake or \
            "athena_css1_list_style_disabled_smoke" not in cmake:
        fail("CSS1 list-style CTest registration is incomplete")


def validate_css1_box():
    case = "001210_css1_box_whitespace"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "box-manifest.txt")
    for key, value in (("schema", 1), ("ids", 23), ("box_records", 25),
            ("white_space_records", 25), ("box_record_bytes", 16), ("white_space_record_bytes", 4),
            ("section_version", 1), ("feature_extension_section", 54), ("box_section", 59),
            ("white_space_section", 60), ("box_feature_id", 69), ("white_space_feature_id", 70),
            ("text_runs", 32), ("glyphs", 44), ("commands", 32), ("batches", 1),
            ("draw_calls", 1), ("computed_white_space", 23), ("white_space_exact", 23),
            ("white_space_deltas", 0), ("local_geometry", 92), ("geometry_exact", 89),
            ("geometry_deltas", 3), ("normal_glyphs", 44), ("glyph_exact", 44),
            ("glyph_deltas", 0), ("visible_glyph_checks", 44), ("raster_pixel_deltas", 2283),
            ("athena_nonwhite_pixels", 1428), ("browser_nonwhite_pixels", 1246),
            ("differences", 0), ("package_bytes", 10432), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 box manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_BOX_WHITESPACE" or fields["status"] != "PASS":
        fail("CSS1 box profile/status mismatch")
    for path, content in generate_css1_box_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 box reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "box-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 23 or supported["box_records"] != 25 or \
            supported["white_space_records"] != 25 or supported["text_runs"] != 32 or \
            supported["glyphs"] != 44 or supported["commands"] != 32 or \
            supported["batches"] != 1 or supported["draw_calls"] != 1 or \
            supported["feature_extension_section"] != 54 or supported["box_section"] != 59 or \
            supported["white_space_section"] != 60 or supported["box_feature_id"] != 69 or \
            supported["white_space_feature_id"] != 70 or supported["sections"] != 29 or \
            supported["dom_nodes"] != 48 or supported["boxes"] != 24 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS1 box comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 box package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_white_space"] != 23 or browser["computed_white_space_exact"] != 23 or \
            browser["computed_white_space_deltas"] != 0 or browser["local_geometry"] != 92 or \
            browser["local_geometry_exact"] != 89 or browser["local_geometry_deltas"] != 3 or \
            browser["normal_glyphs"] != 44 or browser["glyph_y_exact"] != 44 or \
            browser["glyph_y_deltas"] != 0 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 box browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 44 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or len(rgba) != 640 * 900 * 4 or \
            rendering["raster_pixel_deltas"] != 2283 or \
            rendering["athena_nonwhite_pixels"] != 1428 or \
            rendering["browser_nonwhite_pixels"] != 1246 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 box rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["physical_and_relative_units"] or not scope["auto_percent_and_inherit"] or \
            not scope["normal_pre_nowrap"] or not scope["preserved_newline_and_double_space"] or \
            not scope["collapsed_whitespace_and_no_wrap"] or not scope["invalid_suppression"] or \
            scope["complete_css1_claimed"] or scope["browser_identical_typography_claimed"] or \
            scope["existing_config_and_header_abi_changed"]:
        fail("CSS1 box scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"] or \
            not evidence["validation"]["compile_and_runtime_switches"]:
        fail("CSS1 box validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 box input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_box_smoke" not in cmake or "athena_css1_box_corpus" not in cmake or \
            "athena_css1_box_disabled_smoke" not in cmake or \
            "athena_css1_white_space_disabled_smoke" not in cmake:
        fail("CSS1 box CTest registration is incomplete")


def validate_css1_cascade():
    case = "001211_css1_cascade"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "cascade-manifest.txt")
    for key, value in (("schema", 1), ("ids", 18), ("cascade_records", 21),
            ("record_bytes", 16), ("section_version", 1), ("feature_extension_section", 54),
            ("cascade_section", 61), ("feature_id", 71), ("selector_rules", 26),
            ("suppressed_rules", 3), ("text_runs", 16), ("glyphs", 16), ("commands", 16),
            ("batches", 1), ("draw_calls", 1), ("computed_colors", 18), ("color_exact", 18),
            ("color_deltas", 0), ("local_geometry", 72), ("geometry_exact", 70),
            ("geometry_deltas", 2), ("normal_glyphs", 16), ("glyph_exact", 16),
            ("glyph_deltas", 0), ("visible_glyph_checks", 16), ("negative_manifests", 3),
            ("raster_pixel_deltas", 1104), ("athena_nonwhite_pixels", 576),
            ("browser_nonwhite_pixels", 640), ("differences", 0),
            ("package_bytes", 8896), ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 cascade manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_CASCADE" or fields["status"] != "PASS":
        fail("CSS1 cascade profile/status mismatch")
    for path, content in generate_css1_cascade_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 cascade reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "cascade-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 18 or supported["cascade_records"] != 21 or \
            supported["selector_rules"] != 26 or supported["suppressed_rules"] != 3 or \
            supported["text_runs"] != 16 or supported["glyphs"] != 16 or \
            supported["commands"] != 16 or supported["batches"] != 1 or \
            supported["draw_calls"] != 1 or supported["feature_extension_section"] != 54 or \
            supported["cascade_section"] != 61 or supported["feature_id"] != 71 or \
            supported["sections"] != 29 or supported["dom_nodes"] != 40 or \
            supported["boxes"] != 20 or supported["negative_manifests"] != 3 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"] or \
            not supported["duplicate_imports_executed_once"]:
        fail("CSS1 cascade comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            fields["package_fnv1a"] != supported["package_fnv1a"]:
        fail("CSS1 cascade package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_colors"] != 18 or browser["computed_colors_exact"] != 18 or \
            browser["computed_color_deltas"] != 0 or browser["local_geometry"] != 72 or \
            browser["local_geometry_exact"] != 70 or browser["local_geometry_deltas"] != 2 or \
            browser["normal_glyphs"] != 16 or browser["glyph_y_exact"] != 16 or \
            browser["glyph_y_deltas"] != 0 or browser["glyph_x_exact"] != 16 or \
            browser["glyph_x_deltas"] != 0 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["metadata_fnv1a"] != html50_metadata_content_id(ROOT / browser["metadata"]):
        fail("CSS1 cascade browser inventory mismatch")
    rendering = evidence["rendering"]
    rgba = (ROOT / rendering["reference_rgba_path"]).read_bytes()
    browser_png = (ROOT / rendering["browser_png_path"]).read_bytes()
    if rendering["visible_glyph_checks"] != 16 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or len(rgba) != 640 * 480 * 4 or \
            rendering["raster_pixel_deltas"] != 1104 or \
            rendering["athena_nonwhite_pixels"] != 576 or \
            rendering["browser_nonwhite_pixels"] != 640 or \
            rendering["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            fields["rgba_fnv1a"] != rendering["reference_rgba_fnv1a"] or \
            rendering["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS1 cascade rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["universal_descendant_class_id"] or not scope["specificity_important_order"] or \
            not scope["iterative_import_graph_and_cycles"] or \
            not scope["screen_all_print_nested_media"] or \
            not scope["invalid_selector_declaration_recovery"] or scope["complete_css1_claimed"] or \
            scope["browser_identical_typography_claimed"] or scope["existing_config_and_header_abi_changed"]:
        fail("CSS1 cascade scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"] or \
            not evidence["validation"]["cycle_missing_and_suffix_rejected"] or \
            not evidence["validation"]["compile_and_runtime_switches"]:
        fail("CSS1 cascade validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 cascade input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_cascade_smoke" not in cmake or "athena_css1_cascade_corpus" not in cmake or \
            "athena_css1_cascade_disabled_smoke" not in cmake:
        fail("CSS1 cascade CTest registration is incomplete")


def validate_css1_pseudo():
    case = "001212_css1_pseudo"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "pseudo-manifest.txt")
    for key, value in (("schema", 1), ("ids", 7), ("pseudo_records", 9),
            ("cascade_records", 9), ("record_bytes", 16), ("section_version", 1),
            ("feature_extension_section", 54), ("cascade_section", 61), ("pseudo_section", 62),
            ("feature_id", 72), ("variants", 3), ("text_runs", 11), ("glyphs", 43),
            ("commands", 11), ("batches", 1), ("draw_calls", 1), ("anchor_pixel_states_exact", 3),
            ("root_geometry_exact", 8), ("root_geometry_deltas", 0), ("normal_glyphs", 43),
            ("glyph_exact", 43), ("glyph_deltas", 0), ("negative_manifests", 1),
            ("raster_pixel_deltas", 9094), ("differences", 0), ("package_bytes", 5568),
            ("complete_css1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS1 pseudo manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_PSEUDO" or fields["status"] != "PASS":
        fail("CSS1 pseudo profile/status mismatch")
    for path, content in generate_css1_pseudo_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 pseudo reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "pseudo-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["ids"] != 7 or supported["pseudo_records"] != 9 or \
            supported["cascade_records"] != 9 or supported["text_runs"] != 11 or \
            supported["glyphs"] != 43 or supported["commands"] != 11 or \
            supported["batches"] != 1 or supported["draw_calls"] != 1 or \
            supported["feature_extension_section"] != 54 or supported["cascade_section"] != 61 or \
            supported["pseudo_section"] != 62 or supported["feature_id"] != 72 or \
            supported["variants"] != 3 or supported["sections"] != 29 or \
            supported["dom_nodes"] != 18 or supported["boxes"] != 8 or \
            supported["negative_manifests"] != 1 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS1 pseudo comparison inventory mismatch")
    for name in ("link", "visited", "active"):
        binary = (ROOT / supported["package_path"][name]).read_bytes()
        if len(binary) != supported["package_bytes"][name] or \
                supported["package_fnv1a"][name] != "0x{:08X}".format(fnv1a(binary)):
            fail("CSS1 pseudo package identity mismatch: " + name)
        rgba_path = directory / (name + "-v1.rgba")
        rgba = rgba_path.read_bytes()
        if evidence["rendering"]["reference_rgba_fnv1a"][name] != "0x{:08X}".format(fnv1a(rgba)):
            fail("CSS1 pseudo RGBA identity mismatch: " + name)
        browser_path = directory / ("browser-" + name + ".json")
        if evidence["browser_comparisons"]["metadata_fnv1a"][name] != \
                html50_metadata_content_id(browser_path):
            fail("CSS1 pseudo browser metadata identity mismatch: " + name)
        browser_png = (directory / ("browser-" + name + ".png")).read_bytes()
        if evidence["rendering"]["browser_png_sha256"][name] != hashlib.sha256(browser_png).hexdigest():
            fail("CSS1 pseudo browser PNG identity mismatch: " + name)
    browser = evidence["browser_comparisons"]
    if browser["anchor_pixel_states_exact"] != 3 or browser["root_geometry_exact"] != 8 or \
            browser["root_geometry_deltas"] != 0 or browser["normal_glyphs"] != 43 or \
            browser["glyph_y_exact"] != 43 or browser["glyph_y_deltas"] != 0 or \
            not browser["visited_computed_styles_privacy_sanitized"]:
        fail("CSS1 pseudo browser inventory mismatch")
    rendering = evidence["rendering"]
    if rendering["visible_glyph_checks"] != 43 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or rendering["raster_pixel_deltas"] != 9094:
        fail("CSS1 pseudo rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["color_subset_only"] or not scope["first_line_block_only"] or \
            not scope["first_letter_separate_run"] or not scope["named_anchor_excluded"] or \
            not scope["link_visited_active"] or not scope["single_active_anchor"] or \
            scope["complete_css1_claimed"] or scope["browser_identical_typography_claimed"] or \
            scope["existing_config_and_header_abi_changed"]:
        fail("CSS1 pseudo scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"] or \
            not evidence["validation"]["invalid_anchor_state_rejected"] or \
            not evidence["validation"]["compile_and_runtime_switches"]:
        fail("CSS1 pseudo validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS1 pseudo input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_pseudo_smoke" not in cmake or "athena_css1_pseudo_corpus" not in cmake or \
            "athena_css1_pseudo_disabled_smoke" not in cmake:
        fail("CSS1 pseudo CTest registration is incomplete")


def validate_css1_acceptance():
    directory = ROOT / "tests/cases/001213_css1_acceptance/golden"
    module = next(entry for entry in rows(ROOT / "tests/standards/css.txt", 6)
                  if entry[0] == "CSS_1")
    if module[5] != "PASS":
        fail("CSS1 top-level standards profile is not PASS")
    fields = golden_fields(directory, "acceptance-manifest.txt")
    for key, value in (("schema", 1), ("properties", 53), ("behavior_records", 6),
            ("focused_cases", 23), ("focused_coverage_mappings", 55),
            ("registry_profile_mappings", 59), ("later_profile_border_longhands", 8),
            ("differences", 0), ("profile_acceptance", 1), ("complete_css1", 0),
            ("evidence_fnv1a", 0x1B3A724E)):
        if int(fields[key], 0) != value:
            fail("CSS1 acceptance manifest mismatch: " + key)
    if fields["profile"] != "CSS_1_ACCEPTANCE" or fields["status"] != "PASS" or \
            fields["evidence"] != "golden/acceptance-v1.json":
        fail("CSS1 acceptance profile/status mismatch")
    for path, content in generate_css1_acceptance_evidence(check_generator=False).items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS1 acceptance reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "acceptance-v1.json").read_text(encoding="utf-8"))
    inventory = evidence["inventory"]
    validation = evidence["validation"]
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_1_ACCEPTANCE" or \
            evidence["status"] != "PASS" or inventory["properties"] != 53 or \
            inventory["behavior_records"] != 6 or inventory["focused_cases"] != 23 or \
            inventory["focused_coverage_mappings"] != 55 or \
            inventory["registry_profile_mappings"] != 59 or \
            inventory["later_profile_border_longhands"] != 8 or \
            len(inventory["property_names"]) != 53 or len(inventory["behavior_names"]) != 6 or \
            len(evidence["focused_cases"]) != 23 or len(evidence["registry_links"]) != 59:
        fail("CSS1 acceptance inventory mismatch")
    if validation["supported_differences"] != 0 or validation["browser_differences"] != 0 or \
            validation["unexpected_differences"] != 0 or not validation["all_focused_status_pass"] or \
            not validation["deterministic_repeated_bake"] or not validation["physical_preorder_validated"] or \
            not validation["registry_links_valid"] or not validation["registry_generator_reproducible"] or \
            not validation["later_profile_attribution_valid"]:
        fail("CSS1 acceptance validation contract mismatch")
    for item in evidence["focused_cases"]:
        data = (ROOT / item["evidence"]).read_bytes()
        if item["fnv1a"] != "0x{:08X}".format(fnv1a(data)) or \
                item["supported_differences"] != 0 or item["browser_differences"] != 0 or \
                not item["deterministic_repeated_bake"] or not item["physical_preorder_validated"]:
            fail("CSS1 acceptance focused identity mismatch: " + item["case"])
    scope = evidence["scope"]
    if not scope["css1_profile_inventory_complete"] or scope["other_css_profiles_claimed"] or \
            scope["browser_identical_rasterization_claimed"] or \
            scope["full_browser_conformance_claimed"] or not scope["documented_deltas_preserved"]:
        fail("CSS1 acceptance scope exceeds implemented behavior")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css1_acceptance_corpus" not in cmake:
        fail("CSS1 acceptance CTest registration is incomplete")


def validate_css2_selectors():
    case = "001214_css2_selectors"
    directory = ROOT / "tests/cases" / case / "golden"
    module = next(entry for entry in rows(ROOT / "tests/standards/css.txt", 6)
                  if entry[0] == "CSS_2_0")
    if module[5] != "IMPLEMENTING":
        fail("CSS2 top-level profile exceeds the implemented selector slice")
    fields = golden_fields(directory, "selectors-manifest.txt")
    for key, value in (("schema", 1), ("ids", 22), ("selector_attribute_records", 9),
            ("record_bytes", 12), ("section_version", 1), ("feature_extension_section", 54),
            ("selector_attribute_section", 63), ("feature_id", 73), ("variants", 2),
            ("text_runs", 22), ("glyphs", 22), ("commands", 22), ("batches", 1),
            ("draw_calls", 1), ("computed_colors_exact", 44), ("geometry_exact", 192),
            ("geometry_deltas", 0), ("glyph_exact", 44), ("glyph_deltas", 0),
            ("negative_manifests", 1), ("raster_pixel_deltas", 16079),
            ("differences", 0), ("package_bytes", 10432), ("complete_css2", 0)):
        if int(fields[key], 0) != value:
            fail("CSS2 selector manifest mismatch: " + key)
    if fields["profile"] != "CSS_2_SELECTORS" or fields["status"] != "PASS":
        fail("CSS2 selector profile/status mismatch")
    for path, content in generate_css2_selectors_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS2 selector reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "selectors-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["ids"] != 22 or \
            supported["selector_attribute_records"] != 9 or supported["dom_nodes"] != 80 or \
            supported["rules"] != 23 or supported["boxes"] != 26 or supported["text_runs"] != 22 or \
            supported["glyphs"] != 22 or supported["commands"] != 22 or supported["batches"] != 1 or \
            supported["draw_calls"] != 1 or supported["feature_extension_section"] != 54 or \
            supported["selector_attribute_section"] != 63 or supported["feature_id"] != 73 or \
            supported["variants"] != 2 or supported["sections"] != 25 or \
            supported["negative_manifests"] != 1 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS2 selector comparison inventory mismatch")
    for name in ("idle", "active"):
        binary = (ROOT / supported["package_path"][name]).read_bytes()
        if len(binary) != supported["package_bytes"][name] or \
                supported["package_fnv1a"][name] != "0x{:08X}".format(fnv1a(binary)):
            fail("CSS2 selector package identity mismatch: " + name)
        rgba = (directory / (name + "-v1.rgba")).read_bytes()
        if evidence["rendering"]["reference_rgba_fnv1a"][name] != "0x{:08X}".format(fnv1a(rgba)):
            fail("CSS2 selector RGBA identity mismatch: " + name)
        browser_path = directory / ("browser-" + name + ".json")
        if evidence["browser_comparisons"]["metadata_fnv1a"][name] != \
                html50_metadata_content_id(browser_path):
            fail("CSS2 selector browser metadata identity mismatch: " + name)
        browser_png = (directory / ("browser-" + name + ".png")).read_bytes()
        if evidence["rendering"]["browser_png_sha256"][name] != hashlib.sha256(browser_png).hexdigest():
            fail("CSS2 selector browser PNG identity mismatch: " + name)
    browser = evidence["browser_comparisons"]
    if browser["computed_colors_exact"] != 44 or browser["computed_color_deltas"] != 0 or \
            browser["geometry_exact"] != 192 or browser["geometry_deltas"] != 0 or \
            browser["glyph_y_exact"] != 44 or browser["glyph_y_deltas"] != 0 or \
            browser["range_y_offsets"] != 44:
        fail("CSS2 selector browser inventory mismatch")
    rendering = evidence["rendering"]
    if rendering["visible_glyph_checks"] != 44 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or rendering["raster_pixel_deltas"] != 16079:
        fail("CSS2 selector rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["attribute_forms"] or not scope["empty_quoted_value"] or not scope["child_adjacent"] or \
            not scope["first_child"] or not scope["language_inheritance"] or not scope["hover_focus"] or \
            not scope["negative_and_recovery_rules"] or scope["complete_css2_claimed"] or \
            scope["browser_identical_typography_claimed"] or scope["existing_config_and_header_abi_changed"]:
        fail("CSS2 selector scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"] or \
            not evidence["validation"]["invalid_directive_rejected"] or \
            not evidence["validation"]["compile_and_runtime_switches"]:
        fail("CSS2 selector validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS2 selector input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css2_selectors_smoke" not in cmake or "athena_css2_selectors_corpus" not in cmake or \
            "athena_css2_selectors_disabled_smoke" not in cmake:
        fail("CSS2 selector CTest registration is incomplete")


def validate_css2_origins():
    case = "001215_css2_cascade_origins"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "origins-manifest.txt")
    for key, value in (("schema", 1), ("ids", 9), ("origin_records", 13),
            ("record_bytes", 16), ("section_version", 1), ("feature_extension_section", 54),
            ("origin_section", 64), ("feature_id", 74), ("text_runs", 9), ("glyphs", 9),
            ("commands", 9), ("batches", 1), ("draw_calls", 1), ("author_exact", 5),
            ("origin_spec_deltas", 4), ("geometry_exact", 40), ("geometry_deltas", 0),
            ("glyph_exact", 9), ("glyph_deltas", 0), ("range_y_offsets", 9),
            ("negative_manifests", 1), ("raster_pixel_deltas", 1884),
            ("differences", 0), ("package_bytes", 6336), ("complete_css2", 0)):
        if int(fields[key], 0) != value:
            fail("CSS2 origin manifest mismatch: " + key)
    if fields["profile"] != "CSS_2_CASCADE_ORIGINS" or fields["status"] != "PASS":
        fail("CSS2 origin profile/status mismatch")
    for path, content in generate_css2_origins_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS2 origin reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "origins-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["ids"] != 9 or \
            supported["origin_records"] != 13 or supported["dom_nodes"] != 38 or \
            supported["rules"] != 21 or supported["boxes"] != 12 or supported["text_runs"] != 9 or \
            supported["glyphs"] != 9 or supported["commands"] != 9 or supported["batches"] != 1 or \
            supported["draw_calls"] != 1 or supported["feature_extension_section"] != 54 or \
            supported["origin_section"] != 64 or supported["feature_id"] != 74 or \
            supported["sections"] != 26 or supported["negative_manifests"] != 1 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS2 origin comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS2 origin package identity mismatch")
    rgba = (directory / "origins-v1.rgba").read_bytes()
    if evidence["rendering"]["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS2 origin RGBA identity mismatch")
    browser_path = directory / "browser-origins.json"
    if evidence["browser_comparisons"]["metadata_fnv1a"] != html50_metadata_content_id(browser_path):
        fail("CSS2 origin browser metadata identity mismatch")
    browser_png = (directory / "browser-origins.png").read_bytes()
    if evidence["rendering"]["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS2 origin browser PNG identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["author_exact"] != 5 or len(browser["origin_spec_deltas"]) != 4 or \
            browser["geometry_exact"] != 40 or len(browser["geometry_deltas"]) != 0 or \
            browser["glyph_y_exact"] != 9 or len(browser["glyph_y_deltas"]) != 0 or \
            browser["range_y_offsets"] != 9:
        fail("CSS2 origin browser inventory mismatch")
    rendering = evidence["rendering"]
    if rendering["visible_glyph_checks"] != 9 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or rendering["raster_pixel_deltas"] != 1884:
        fail("CSS2 origin rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["ua_user_author_order"] or not scope["important_origins"] or \
            not scope["specificity"] or not scope["iterative_imports"] or not scope["nested_media"] or \
            not scope["invalid_recovery"] or scope["complete_css2_claimed"] or \
            scope["browser_identical_typography_claimed"] or scope["existing_config_and_header_abi_changed"]:
        fail("CSS2 origin scope exceeds implemented behavior")
    if not evidence["validation"]["reference_rgba_reproduced"] or \
            not evidence["validation"]["legacy_profile_without_directive"] or \
            not evidence["validation"]["malformed_records_rejected"] or \
            not evidence["validation"]["invalid_directive_rejected"] or \
            not evidence["validation"]["compile_and_runtime_switches"]:
        fail("CSS2 origin validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS2 origin input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css2_origins_smoke" not in cmake or "athena_css2_origins_corpus" not in cmake or \
            "athena_css2_origins_disabled_smoke" not in cmake:
        fail("CSS2 origin CTest registration is incomplete")


def validate_css2_text():
    case = "001216_css2_text"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "text-manifest.txt")
    for key, value in (("schema", 1), ("ids", 17), ("style_records", 21),
            ("shadow_records", 6), ("style_record_bytes", 8), ("shadow_record_bytes", 16),
            ("section_version", 1), ("feature_extension_section", 54), ("style_section", 65),
            ("shadow_section", 66), ("feature_id", 75), ("text_runs", 17), ("glyphs", 21),
            ("commands", 31), ("shadow_commands", 14), ("batches", 1), ("draw_calls", 1),
            ("computed_style_exact", 65), ("computed_style_deltas", 20), ("geometry_exact", 72),
            ("geometry_deltas", 0), ("glyph_exact", 19), ("glyph_deltas", 2),
            ("range_y_offsets", 17), ("negative_manifests", 1), ("raster_pixel_deltas", 4032),
            ("differences", 0), ("package_bytes", 8576), ("complete_css2", 0),
            ("full_unicode_bidi", 0)):
        if int(fields[key], 0) != value:
            fail("CSS2 text manifest mismatch: " + key)
    if fields["profile"] != "CSS_2_TEXT" or fields["status"] != "PASS":
        fail("CSS2 text profile/status mismatch")
    for path, content in generate_css2_text_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS2 text reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "text-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["ids"] != 17 or \
            supported["style_records"] != 21 or supported["shadow_records"] != 6 or \
            supported["dom_nodes"] != 54 or supported["rules"] != 18 or supported["boxes"] != 20 or \
            supported["text_runs"] != 17 or supported["glyphs"] != 21 or supported["commands"] != 31 or \
            supported["shadow_commands"] != 14 or supported["batches"] != 1 or \
            supported["draw_calls"] != 1 or supported["feature_extension_section"] != 54 or \
            supported["style_section"] != 65 or supported["shadow_section"] != 66 or \
            supported["feature_id"] != 75 or supported["sections"] != 26 or \
            supported["negative_manifests"] != 1 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS2 text comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS2 text package identity mismatch")
    rgba = (directory / "text-v1.rgba").read_bytes()
    if evidence["rendering"]["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS2 text RGBA identity mismatch")
    browser_path = directory / "browser-text.json"
    if evidence["browser_comparisons"]["metadata_fnv1a"] != html50_metadata_content_id(browser_path):
        fail("CSS2 text browser metadata identity mismatch")
    browser_png = (directory / "browser-text.png").read_bytes()
    if evidence["rendering"]["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS2 text browser PNG identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_style_exact"] != 65 or len(browser["computed_style_deltas"]) != 20 or \
            browser["geometry_exact"] != 72 or len(browser["geometry_deltas"]) != 0 or \
            browser["glyph_y_exact"] != 19 or len(browser["glyph_y_deltas"]) != 2 or \
            browser["range_y_offsets"] != 17:
        fail("CSS2 text browser inventory mismatch")
    rendering = evidence["rendering"]
    if rendering["visible_glyph_checks"] != 21 or rendering["shadow_commands"] != 14 or \
            not rendering["from_surface"] or rendering["browser_pixel_identity_claimed"] or \
            rendering["raster_pixel_deltas"] != 4032:
        fail("CSS2 text rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["font_size_adjust_values"] or not scope["font_stretch_relative"] or \
            not scope["text_shadow_syntax"] or not scope["direction_rtl"] or \
            not scope["bounded_bidi_override"] or not scope["unicode_bidi_non_inherited"] or \
            scope["max_shadows_per_element"] != 2 or scope["blur_approximation"] != "3x3" or \
            scope["complete_css2_claimed"] or scope["full_unicode_bidi_algorithm_claimed"] or \
            scope["browser_identical_typography_claimed"] or scope["existing_config_and_header_abi_changed"]:
        fail("CSS2 text scope exceeds implemented behavior")
    validation = evidence["validation"]
    if not validation["reference_rgba_reproduced"] or not validation["legacy_profile_without_directive"] or \
            not validation["malformed_records_rejected"] or not validation["invalid_directive_rejected"] or \
            not validation["negative_blur_rejected"] or not validation["compile_and_runtime_switches"]:
        fail("CSS2 text validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS2 text input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css2_text_smoke" not in cmake or "athena_css2_text_corpus" not in cmake or \
            "athena_css2_text_disabled_smoke" not in cmake:
        fail("CSS2 text CTest registration is incomplete")


def validate_css2_position():
    case = "001217_css2_position"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "position-manifest.txt")
    for key, value in (("schema", 1), ("ids", 20), ("position_records", 24),
            ("stacking_records", 12), ("position_record_bytes", 28), ("stacking_record_bytes", 8),
            ("section_version", 1), ("feature_extension_section", 54), ("position_section", 67),
            ("stacking_section", 68), ("feature_id", 76), ("text_runs", 19), ("glyphs", 19),
            ("commands", 28), ("batches", 26), ("draw_calls", 26), ("clip_records", 6),
            ("computed_style_exact", 179), ("computed_style_deltas", 1), ("geometry_exact", 84),
            ("geometry_deltas", 0), ("glyph_exact", 19), ("glyph_deltas", 0),
            ("range_y_offsets", 19), ("negative_manifests", 1), ("raster_pixel_deltas", 8244),
            ("differences", 0), ("package_bytes", 11136), ("complete_css2", 0),
            ("nested_stacking_conformance", 0)):
        if int(fields[key], 0) != value:
            fail("CSS2 position manifest mismatch: " + key)
    if fields["profile"] != "CSS_2_POSITION" or fields["status"] != "PASS":
        fail("CSS2 position profile/status mismatch")
    for path, content in generate_css2_position_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS2 position reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "position-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["ids"] != 20 or \
            supported["position_records"] != 24 or supported["stacking_records"] != 12 or \
            supported["dom_nodes"] != 59 or supported["rules"] != 22 or supported["boxes"] != 23 or \
            supported["text_runs"] != 19 or supported["glyphs"] != 19 or supported["commands"] != 28 or \
            supported["batches"] != 26 or supported["draw_calls"] != 26 or \
            supported["clip_records"] != 6 or supported["feature_extension_section"] != 54 or \
            supported["position_section"] != 67 or supported["stacking_section"] != 68 or \
            supported["feature_id"] != 76 or supported["sections"] != 26 or \
            supported["negative_manifests"] != 1 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS2 position comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS2 position package identity mismatch")
    rgba = (directory / "position-v1.rgba").read_bytes()
    if evidence["rendering"]["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS2 position RGBA identity mismatch")
    browser_path = directory / "browser-position.json"
    if evidence["browser_comparisons"]["metadata_fnv1a"] != html50_metadata_content_id(browser_path):
        fail("CSS2 position browser metadata identity mismatch")
    browser_png = (directory / "browser-position.png").read_bytes()
    if evidence["rendering"]["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS2 position browser PNG identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_style_exact"] != 179 or len(browser["computed_style_deltas"]) != 1 or \
            browser["geometry_exact"] != 84 or len(browser["geometry_deltas"]) != 0 or \
            browser["glyph_y_exact"] != 19 or len(browser["glyph_y_deltas"]) != 0 or \
            browser["range_y_offsets"] != 19:
        fail("CSS2 position browser inventory mismatch")
    rendering = evidence["rendering"]
    if rendering["visible_glyph_checks"] != 19 or rendering["z_ordered_records"] != 12 or \
            rendering["clip_records"] != 6 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or rendering["raster_pixel_deltas"] != 8244:
        fail("CSS2 position rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["containing_blocks"] or not scope["right_bottom_offsets"] or \
            not scope["percent_offsets"] or not scope["flat_stable_stacking"] or \
            not scope["clip_intersections"] or not scope["scroll_auto_clipping"] or \
            not scope["visibility_non_inherited_css20"] or scope["scrollbar_ui_claimed"] or \
            scope["nested_stacking_conformance_claimed"] or scope["complete_css2_claimed"] or \
            scope["browser_identical_typography_claimed"] or scope["existing_config_and_header_abi_changed"]:
        fail("CSS2 position scope exceeds implemented behavior")
    validation = evidence["validation"]
    if not validation["reference_rgba_reproduced"] or not validation["legacy_profile_without_directive"] or \
            not validation["malformed_records_rejected"] or not validation["invalid_directive_rejected"] or \
            not validation["compile_and_runtime_switches"]:
        fail("CSS2 position validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS2 position input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css2_position_smoke" not in cmake or "athena_css2_position_corpus" not in cmake or \
            "athena_css2_position_disabled_smoke" not in cmake:
        fail("CSS2 position CTest registration is incomplete")


def validate_css2_sizing():
    case = "001218_css2_sizing"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "sizing-manifest.txt")
    for key, value in (("schema", 1), ("ids", 20), ("sizing_records", 27),
            ("record_bytes", 18), ("section_version", 1), ("feature_extension_section", 54),
            ("sizing_section", 69), ("feature_id", 77), ("text_runs", 22), ("glyphs", 22),
            ("commands", 40), ("batches", 36), ("draw_calls", 36),
            ("computed_style_exact", 80), ("computed_style_deltas", 0), ("geometry_exact", 96),
            ("geometry_deltas", 0), ("glyph_exact", 22), ("glyph_deltas", 0),
            ("range_y_offsets", 22), ("negative_manifests", 1), ("raster_pixel_deltas", 2329),
            ("differences", 0), ("package_bytes", 12736), ("complete_css2", 0)):
        if int(fields[key], 0) != value:
            fail("CSS2 sizing manifest mismatch: " + key)
    if fields["profile"] != "CSS_2_SIZING" or fields["status"] != "PASS":
        fail("CSS2 sizing profile/status mismatch")
    for path, content in generate_css2_sizing_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS2 sizing reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "sizing-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["ids"] != 20 or \
            supported["sizing_records"] != 27 or supported["dom_nodes"] != 73 or \
            supported["rules"] != 23 or supported["boxes"] != 26 or supported["text_runs"] != 22 or \
            supported["glyphs"] != 22 or supported["commands"] != 40 or supported["batches"] != 36 or \
            supported["draw_calls"] != 36 or supported["feature_extension_section"] != 54 or \
            supported["sizing_section"] != 69 or supported["feature_id"] != 77 or \
            supported["sections"] != 27 or supported["negative_manifests"] != 1 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS2 sizing comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS2 sizing package identity mismatch")
    rgba = (directory / "sizing-v1.rgba").read_bytes()
    if evidence["rendering"]["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS2 sizing RGBA identity mismatch")
    browser_path = directory / "browser-sizing.json"
    if evidence["browser_comparisons"]["metadata_fnv1a"] != html50_metadata_content_id(browser_path):
        fail("CSS2 sizing browser metadata identity mismatch")
    browser_png = (directory / "browser-sizing.png").read_bytes()
    if evidence["rendering"]["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS2 sizing browser PNG identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_style_exact"] != 80 or len(browser["computed_style_deltas"]) != 0 or \
            browser["geometry_exact"] != 96 or len(browser["geometry_deltas"]) != 0 or \
            browser["glyph_y_exact"] != 22 or len(browser["glyph_y_deltas"]) != 0 or \
            browser["range_y_offsets"] != 22:
        fail("CSS2 sizing browser inventory mismatch")
    rendering = evidence["rendering"]
    if rendering["visible_glyph_checks"] != 22 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or rendering["raster_pixel_deltas"] != 2329:
        fail("CSS2 sizing rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["min_wins_conflicts"] or not scope["percent_dimensions"] or \
            not scope["auto_dimensions"] or not scope["undefined_percent_height"] or \
            not scope["invalid_suppression"] or not scope["float_and_positioned_geometry"] or \
            scope["complete_css2_claimed"] or scope["browser_identical_typography_claimed"] or \
            scope["existing_config_and_header_abi_changed"]:
        fail("CSS2 sizing scope exceeds implemented behavior")
    validation = evidence["validation"]
    if not validation["reference_rgba_reproduced"] or not validation["legacy_profile_without_directive"] or \
            not validation["malformed_records_rejected"] or not validation["invalid_directive_rejected"] or \
            not validation["compile_and_runtime_switches"]:
        fail("CSS2 sizing validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS2 sizing input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css2_sizing_smoke" not in cmake or "athena_css2_sizing_corpus" not in cmake or \
            "athena_css2_sizing_disabled_smoke" not in cmake:
        fail("CSS2 sizing CTest registration is incomplete")


def validate_css2_tables():
    case = "001219_css2_tables"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "tables-manifest.txt")
    for key, value in (("schema", 1), ("ids", 42), ("table_records", 42),
            ("record_bytes", 32), ("section_version", 1), ("feature_extension_section", 54),
            ("table_section", 70), ("feature_id", 78), ("text_runs", 20), ("glyphs", 20),
            ("commands", 132), ("batches", 40), ("draw_calls", 40),
            ("computed_style_exact", 229), ("computed_style_deltas", 23), ("geometry_exact", 58),
            ("geometry_deltas", 106), ("glyph_exact", 0), ("glyph_deltas", 20),
            ("range_y_offsets", 20), ("negative_manifests", 1), ("raster_pixel_deltas", 25716),
            ("differences", 0), ("package_bytes", 17024), ("complete_css2", 0)):
        if int(fields[key], 0) != value:
            fail("CSS2 tables manifest mismatch: " + key)
    if fields["profile"] != "CSS_2_TABLES" or fields["status"] != "PASS":
        fail("CSS2 tables profile/status mismatch")
    for path, content in generate_css2_tables_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS2 tables reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "tables-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["ids"] != 42 or \
            supported["table_records"] != 42 or supported["dom_nodes"] != 77 or \
            supported["rules"] != 24 or supported["boxes"] != 43 or supported["text_runs"] != 20 or \
            supported["glyphs"] != 20 or supported["commands"] != 132 or supported["batches"] != 40 or \
            supported["draw_calls"] != 40 or supported["feature_extension_section"] != 54 or \
            supported["table_section"] != 70 or supported["feature_id"] != 78 or \
            supported["sections"] != 25 or supported["negative_manifests"] != 1 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS2 tables comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS2 tables package identity mismatch")
    rgba = (directory / "tables-v1.rgba").read_bytes()
    if evidence["rendering"]["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS2 tables RGBA identity mismatch")
    browser_path = directory / "browser-tables.json"
    if evidence["browser_comparisons"]["metadata_fnv1a"] != html50_metadata_content_id(browser_path):
        fail("CSS2 tables browser metadata identity mismatch")
    browser_png = (directory / "browser-tables.png").read_bytes()
    if evidence["rendering"]["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS2 tables browser PNG identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_style_exact"] != 229 or len(browser["computed_style_deltas"]) != 23 or \
            browser["geometry_exact"] != 58 or len(browser["geometry_deltas"]) != 106 or \
            browser["glyph_y_exact"] != 0 or len(browser["glyph_y_deltas"]) != 20 or \
            browser["range_y_offsets"] != 20:
        fail("CSS2 tables browser inventory mismatch")
    rendering = evidence["rendering"]
    if rendering["visible_glyph_checks"] != 20 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or rendering["raster_pixel_deltas"] != 25716:
        fail("CSS2 tables rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["table_display_modes"] or not scope["source_order_spans"] or \
            not scope["ordered_row_groups"] or not scope["separate_and_collapsed_borders"] or \
            not scope["fixed_and_auto_layout"] or not scope["css2_caption_sides"] or \
            not scope["empty_cell_paint_suppression"] or scope["chromium_caption_side_deltas"] != 18 or \
            scope["chromium_default_border_spacing_deltas"] != 5 or scope["complete_css2_claimed"] or \
            scope["browser_identical_layout_claimed"] or scope["browser_identical_typography_claimed"] or \
            scope["existing_config_and_header_abi_changed"]:
        fail("CSS2 tables scope exceeds implemented behavior")
    validation = evidence["validation"]
    if not validation["reference_rgba_reproduced"] or not validation["legacy_profile_without_directive"] or \
            not validation["malformed_records_rejected"] or not validation["invalid_directive_rejected"] or \
            not validation["compile_and_runtime_switches"]:
        fail("CSS2 tables validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS2 tables input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css2_tables_smoke" not in cmake or "athena_css2_tables_corpus" not in cmake or \
            "athena_css2_tables_disabled_smoke" not in cmake:
        fail("CSS2 tables CTest registration is incomplete")


def validate_css2_content():
    case = "001220_css2_content"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "content-manifest.txt")
    for key, value in (("schema", 1), ("ids", 11), ("content_records", 13),
            ("counter_records", 9), ("content_record_bytes", 20), ("counter_record_bytes", 16),
            ("section_version", 1), ("feature_extension_section", 54), ("content_section", 71),
            ("counter_section", 72), ("feature_id", 79), ("text_runs", 43), ("glyphs", 63),
            ("commands", 43), ("batches", 1), ("draw_calls", 1), ("computed_content_exact", 13),
            ("computed_content_deltas", 0), ("counter_style_exact", 10), ("counter_style_deltas", 0),
            ("quotes_exact", 1), ("marker_offset_deltas", 1), ("geometry_exact", 44),
            ("geometry_deltas", 0), ("glyph_sequence_exact", 63), ("glyph_sequence_deltas", 0),
            ("direct_glyph_y_exact", 0), ("direct_glyph_y_deltas", 7), ("direct_glyph_x_exact", 2),
            ("direct_glyph_x_deltas", 5), ("negative_manifests", 1), ("raster_pixel_deltas", 4679),
            ("differences", 0), ("package_bytes", 9408), ("complete_css2", 0)):
        if int(fields[key], 0) != value:
            fail("CSS2 content manifest mismatch: " + key)
    if fields["profile"] != "CSS_2_GENERATED_CONTENT" or fields["status"] != "PASS":
        fail("CSS2 content profile/status mismatch")
    for path, content in generate_css2_content_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS2 content reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "content-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["ids"] != 11 or \
            supported["content_records"] != 13 or supported["counter_records"] != 9 or \
            supported["dom_nodes"] != 33 or supported["rules"] != 17 or supported["boxes"] != 13 or \
            supported["text_runs"] != 43 or supported["glyphs"] != 63 or supported["commands"] != 43 or \
            supported["batches"] != 1 or supported["draw_calls"] != 1 or \
            supported["feature_extension_section"] != 54 or supported["content_section"] != 71 or \
            supported["counter_section"] != 72 or supported["feature_id"] != 79 or \
            supported["sections"] != 26 or supported["negative_manifests"] != 1 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS2 content comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS2 content package identity mismatch")
    rgba = (directory / "content-v1.rgba").read_bytes()
    if evidence["rendering"]["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS2 content RGBA identity mismatch")
    browser_path = directory / "browser-content.json"
    if evidence["browser_comparisons"]["metadata_fnv1a"] != html50_metadata_content_id(browser_path):
        fail("CSS2 content browser metadata identity mismatch")
    browser_png = (directory / "browser-content.png").read_bytes()
    if evidence["rendering"]["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS2 content browser PNG identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_content_exact"] != 13 or len(browser["computed_content_deltas"]) != 0 or \
            browser["counter_style_exact"] != 10 or len(browser["counter_style_deltas"]) != 0 or \
            browser["quotes_exact"] != 1 or browser["marker_offset_deltas"] != 1 or \
            browser["geometry_exact"] != 44 or len(browser["geometry_deltas"]) != 0 or \
            browser["glyph_sequence_exact"] != 63 or browser["glyph_sequence_deltas"] != 0 or \
            browser["direct_glyph_y_exact"] != 0 or len(browser["direct_glyph_y_deltas"]) != 7 or \
            browser["direct_glyph_x_exact"] != 2 or len(browser["direct_glyph_x_deltas"]) != 5:
        fail("CSS2 content browser inventory mismatch")
    rendering = evidence["rendering"]
    if rendering["visible_glyph_checks"] != 63 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or rendering["raster_pixel_deltas"] != 4679:
        fail("CSS2 content rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["before_after"] or not scope["strings_and_escapes"] or \
            not scope["attr_counter_counters"] or not scope["iterative_counter_scopes"] or \
            not scope["quote_keywords"] or not scope["none_normal_inherit"] or \
            not scope["display_marker_and_offset"] or not scope["decimal_counter_style_only"] or \
            scope["pseudo_style_cascade_claimed"] or scope["complete_css2_claimed"] or \
            scope["browser_identical_typography_claimed"] or scope["existing_config_and_header_abi_changed"]:
        fail("CSS2 content scope exceeds implemented behavior")
    validation = evidence["validation"]
    if not validation["reference_rgba_reproduced"] or not validation["legacy_profile_without_directive"] or \
            not validation["malformed_records_rejected"] or not validation["invalid_directive_rejected"] or \
            not validation["compile_and_runtime_switches"]:
        fail("CSS2 content validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS2 content input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css2_content_smoke" not in cmake or "athena_css2_content_corpus" not in cmake or \
            "athena_css2_content_disabled_smoke" not in cmake:
        fail("CSS2 content CTest registration is incomplete")


def validate_css2_outline():
    case = "001221_css2_outline_cursor"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "outline-manifest.txt")
    for key, value in (("schema", 1), ("ids", 17), ("outline_records", 21),
            ("cursor_records", 21), ("outline_record_bytes", 12), ("cursor_record_bytes", 4),
            ("section_version", 1), ("feature_extension_section", 54), ("outline_section", 73),
            ("cursor_section", 74), ("outline_feature_id", 80), ("cursor_feature_id", 81),
            ("text_runs", 16), ("glyphs", 16), ("commands", 1306), ("batches", 21),
            ("draw_calls", 21), ("computed_outline_exact", 43), ("computed_outline_deltas", 8),
            ("cursor_exact", 17), ("cursor_deltas", 0), ("uri_fallback_exact", 17),
            ("geometry_exact", 72), ("geometry_deltas", 0), ("glyph_sequence_exact", 16),
            ("glyph_sequence_deltas", 0), ("direct_glyph_x_exact", 16), ("direct_glyph_x_deltas", 0),
            ("direct_glyph_y_exact", 0), ("direct_glyph_y_deltas", 16), ("negative_manifests", 1),
            ("raster_pixel_deltas", 22883), ("differences", 0), ("package_bytes", 49728),
            ("complete_css2", 0)):
        if int(fields[key], 0) != value:
            fail("CSS2 outline manifest mismatch: " + key)
    if fields["profile"] != "CSS_2_OUTLINE_CURSOR" or fields["status"] != "PASS":
        fail("CSS2 outline profile/status mismatch")
    for path, content in generate_css2_outline_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS2 outline reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "outline-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["ids"] != 17 or \
            supported["outline_records"] != 21 or supported["cursor_records"] != 21 or \
            supported["dom_nodes"] != 49 or supported["rules"] != 19 or supported["boxes"] != 20 or \
            supported["text_runs"] != 16 or supported["glyphs"] != 16 or \
            supported["commands"] != 1306 or supported["batches"] != 21 or \
            supported["draw_calls"] != 21 or supported["feature_extension_section"] != 54 or \
            supported["outline_section"] != 73 or supported["cursor_section"] != 74 or \
            supported["outline_feature_id"] != 80 or supported["cursor_feature_id"] != 81 or \
            supported["sections"] != 26 or supported["negative_manifests"] != 1 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS2 outline comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS2 outline package identity mismatch")
    rgba = (directory / "outline-v1.rgba").read_bytes()
    if evidence["rendering"]["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS2 outline RGBA identity mismatch")
    browser_path = directory / "browser-outline.json"
    if evidence["browser_comparisons"]["metadata_fnv1a"] != html50_metadata_content_id(browser_path):
        fail("CSS2 outline browser metadata identity mismatch")
    browser_png = (directory / "browser-outline.png").read_bytes()
    if evidence["rendering"]["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS2 outline browser PNG identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_outline_exact"] != 43 or len(browser["computed_outline_deltas"]) != 8 or \
            browser["cursor_exact"] != 17 or len(browser["cursor_deltas"]) != 0 or \
            browser["uri_fallback_exact"] != 17 or browser["geometry_exact"] != 72 or \
            len(browser["geometry_deltas"]) != 0 or browser["glyph_sequence_exact"] != 16 or \
            browser["glyph_sequence_deltas"] != 0 or browser["direct_glyph_x_exact"] != 16 or \
            len(browser["direct_glyph_x_deltas"]) != 0 or browser["direct_glyph_y_exact"] != 0 or \
            len(browser["direct_glyph_y_deltas"]) != 16:
        fail("CSS2 outline browser inventory mismatch")
    rendering = evidence["rendering"]
    if rendering["visible_glyph_checks"] != 16 or not rendering["from_surface"] or \
            rendering["browser_pixel_identity_claimed"] or rendering["raster_pixel_deltas"] != 22883:
        fail("CSS2 outline rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["all_outline_styles"] or not scope["invert_and_current_color"] or \
            not scope["shorthand_and_inherit"] or not scope["zero_and_hidden_suppression"] or \
            not scope["all_css2_cursor_keywords"] or not scope["uri_fallback"] or \
            scope["chromium_invert_deltas"] != 8 or scope["complete_css2_claimed"] or \
            scope["browser_identical_typography_claimed"] or scope["existing_config_and_header_abi_changed"]:
        fail("CSS2 outline scope exceeds implemented behavior")
    validation = evidence["validation"]
    if not validation["reference_rgba_reproduced"] or not validation["legacy_profile_without_directive"] or \
            not validation["malformed_records_rejected"] or not validation["invalid_directive_rejected"] or \
            not validation["compile_and_runtime_switches"]:
        fail("CSS2 outline validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS2 outline input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css2_outline_smoke" not in cmake or "athena_css2_outline_corpus" not in cmake or \
            "athena_css2_outline_disabled_smoke" not in cmake:
        fail("CSS2 outline CTest registration is incomplete")


def validate_css2_pages():
    case = "001222_css2_pages"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "pages-manifest.txt")
    for key, value in (("schema", 1), ("ids", 14), ("page_style_records", 17),
            ("pages", 11), ("blank_pages", 1), ("page_style_record_bytes", 12),
            ("page_record_bytes", 28), ("section_version", 1), ("feature_extension_section", 54),
            ("style_section", 75), ("page_section", 76), ("feature_id", 82),
            ("text_runs", 13), ("glyphs", 13), ("commands", 26), ("batches", 26),
            ("computed_properties_exact", 84), ("computed_property_deltas", 0),
            ("size_variants", 4), ("fragmentation_pages", 3), ("page_margin_packages", 1),
            ("page_margin_contexts", 3), ("page_margin_geometry_checks", 9),
            ("negative_manifests", 1), ("invalid_page_declarations", 2),
            ("differences", 0), ("package_bytes", 7808),
            ("complete_css2", 0), ("browser_print_identical", 0)):
        if int(fields[key], 0) != value:
            fail("CSS2 page manifest mismatch: " + key)
    if fields["profile"] != "CSS_2_PAGED_MEDIA_BOUNDED" or fields["status"] != "PASS":
        fail("CSS2 page profile/status mismatch")
    for path, content in generate_css2_pages_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS2 page reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "pages-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["ids"] != 14 or \
            supported["page_style_records"] != 17 or supported["pages"] != 11 or \
            supported["blank_pages"] != 1 or supported["dom_nodes"] != 41 or \
            supported["rules"] != 15 or supported["boxes"] != 16 or supported["text_runs"] != 13 or \
            supported["glyphs"] != 13 or supported["commands"] != 26 or supported["batches"] != 26 or \
            supported["draw_calls_all_pages"] != 26 or supported["feature_extension_section"] != 54 or \
            supported["style_section"] != 75 or supported["page_section"] != 76 or \
            supported["feature_id"] != 82 or supported["sections"] != 26 or \
            supported["negative_manifests"] != 1 or supported["invalid_page_declarations"] != 2 or \
            supported["size_variants"] != 4 or supported["fragmentation_pages"] != 3 or \
            supported["page_margin_packages"] != 1 or supported["page_margin_contexts"] != 3 or \
            supported["page_margin_geometry_checks"] != 9 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS2 page comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS2 page package identity mismatch")
    rgba = (directory / "pages-v1.rgba").read_bytes()
    if evidence["rendering"]["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS2 page RGBA identity mismatch")
    browser_path = directory / "browser-pages.json"
    browser = evidence["browser_comparisons"]
    if browser["metadata_fnv1a"] != html50_metadata_content_id(browser_path):
        fail("CSS2 page browser metadata identity mismatch")
    browser_png = (directory / "browser-pages.png").read_bytes()
    if browser["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS2 page browser PNG identity mismatch")
    if browser["computed_properties_exact"] != 84 or len(browser["computed_property_deltas"]) != 0 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x640" or \
            browser["dpr"] != 1 or browser["screen_rectangles_compared"] != 0:
        fail("CSS2 page browser inventory mismatch")
    rendering = evidence["rendering"]
    if not rendering["page_zero_rgba"] or rendering["page_zero_commands"] != 4 or \
            rendering["page_zero_draw_calls"] != 4 or rendering["browser_pixel_identity_claimed"]:
        fail("CSS2 page rendering evidence mismatch")
    scope = evidence["scope"]
    if not scope["forced_before_after"] or not scope["named_pages"] or \
            not scope["left_right_blank_page"] or not scope["size_and_marks"] or \
            not scope["page_margins"] or not scope["orphans_widows_thresholds"] or scope["maximum_pages"] != 16 or \
            scope["maximum_page_contexts"] != 16 or not scope["whole_block_fallback"] or \
            not scope["tall_block_overflow_when_lines_sufficient"] or \
            scope["inline_or_line_fragmentation"] or scope["browser_print_identical_claimed"] or \
            scope["complete_css2_claimed"] or scope["existing_config_and_header_abi_changed"]:
        fail("CSS2 page scope exceeds implemented behavior")
    validation = evidence["validation"]
    if not validation["c99_two_sequential_reads"] or not validation["reference_rgba_reproduced"] or \
            not validation["legacy_profile_without_directive"] or not validation["malformed_records_rejected"] or \
            not validation["invalid_directive_rejected"] or not validation["compile_and_runtime_switches"] or \
            not validation["canonical_page_name_remap"]:
        fail("CSS2 page validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS2 page input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css2_pages_smoke" not in cmake or "athena_css2_pages_corpus" not in cmake or \
            "athena_css2_pages_disabled_smoke" not in cmake:
        fail("CSS2 page CTest registration is incomplete")


def validate_css2_aural():
    case = "001223_css2_aural"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "aural-manifest.txt")
    for key, value in (("schema", 1), ("ids", 29), ("aural_records", 32),
            ("properties_per_element", 20), ("computed_property_checks", 580),
            ("aural_record_bytes", 40), ("section_version", 1), ("feature_extension_section", 54),
            ("aural_section", 77), ("feature_id", 83), ("text_runs", 28), ("glyphs", 28),
            ("commands", 28), ("batches", 1), ("speak_exact", 28), ("speak_deltas", 1),
            ("unsupported_empty_comparisons", 551), ("negative_manifests", 1),
            ("differences", 0), ("package_bytes", 14016), ("complete_css2", 0),
            ("audio_playback", 0)):
        if int(fields[key], 0) != value:
            fail("CSS2 aural manifest mismatch: " + key)
    if fields["profile"] != "CSS_2_AURAL_COMPUTED" or fields["status"] != "PASS":
        fail("CSS2 aural profile/status mismatch")
    for path, content in generate_css2_aural_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS2 aural reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "aural-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["ids"] != 29 or \
            supported["aural_records"] != 32 or supported["properties_per_element"] != 20 or \
            supported["computed_property_checks"] != 580 or supported["dom_nodes"] != 76 or \
            supported["rules"] != 33 or supported["boxes"] != 31 or supported["text_runs"] != 28 or \
            supported["glyphs"] != 28 or supported["commands"] != 28 or supported["batches"] != 1 or \
            supported["feature_extension_section"] != 54 or supported["aural_section"] != 77 or \
            supported["feature_id"] != 83 or supported["sections"] != 25 or \
            supported["negative_manifests"] != 1 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS2 aural comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS2 aural package identity mismatch")
    browser_path = directory / "browser-aural.json"
    browser = evidence["browser_comparisons"]
    if browser["metadata_fnv1a"] != html50_metadata_content_id(browser_path):
        fail("CSS2 aural browser metadata identity mismatch")
    browser_png = (directory / "browser-aural.png").read_bytes()
    if browser["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS2 aural browser PNG identity mismatch")
    if browser["speak_exact"] != 28 or len(browser["speak_deltas"]) != 1 or \
            browser["unsupported_empty_comparisons"] != 551 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x640" or browser["dpr"] != 1 or \
            browser["browser_identical_aural_claimed"]:
        fail("CSS2 aural browser inventory mismatch")
    scope = evidence["scope"]
    if not scope["all_twenty_properties"] or not scope["keywords_and_angles"] or \
            not scope["time_and_percent"] or not scope["uri_shorthand"] or not scope["inherit"] or \
            not scope["aural_speech_media"] or not scope["invalid_suppression"] or \
            not scope["css2_spec_computed_oracle"] or scope["audio_playback_claimed"] or \
            scope["speech_engine_compared"] or scope["complete_css2_claimed"] or \
            scope["existing_config_and_header_abi_changed"]:
        fail("CSS2 aural scope exceeds implemented behavior")
    validation = evidence["validation"]
    if not validation["c99_two_sequential_reads"] or not validation["legacy_profile_without_directive"] or \
            not validation["malformed_records_rejected"] or not validation["invalid_directive_rejected"] or \
            not validation["compile_and_runtime_switches"] or not validation["canonical_preorder"]:
        fail("CSS2 aural validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS2 aural input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css2_aural_smoke" not in cmake or "athena_css2_aural_corpus" not in cmake or \
            "athena_css2_aural_disabled_smoke" not in cmake:
        fail("CSS2 aural CTest registration is incomplete")


def validate_css2_acceptance():
    case = "001224_css2_acceptance"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "float-position-manifest.txt")
    for key, value in (("schema", 1), ("properties", 104), ("behaviors", 11),
            ("float_stacking_records", 5), ("text_runs", 5), ("glyphs", 5),
            ("commands", 10), ("batches", 10), ("draw_calls", 10),
            ("geometry_exact", 24), ("geometry_deltas", 0), ("computed_exact", 24),
            ("computed_deltas", 0), ("page_margin_geometry_checks", 9),
            ("raster_pixel_deltas", 395), ("differences", 0), ("package_bytes", 4928),
            ("complete_css2", 0)):
        if int(fields[key], 0) != value:
            fail("CSS2 acceptance manifest mismatch: " + key)
    if fields["profile"] != "CSS_2_0_ACCEPTANCE" or fields["status"] != "PASS":
        fail("CSS2 acceptance profile/status mismatch")
    for path, content in generate_css2_acceptance_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS2 acceptance reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "float-position-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["properties"] != 104 or \
            supported["behaviors"] != 11 or len(supported["property_links"]) != 104 or \
            len(supported["behavior_links"]) != 11 or supported["float_stacking_records"] != 5 or \
            supported["dom_nodes"] != 20 or supported["rules"] != 8 or supported["boxes"] != 8 or \
            supported["text_runs"] != 5 or supported["glyphs"] != 5 or supported["commands"] != 10 or \
            supported["batches"] != 10 or supported["draw_calls"] != 10 or \
            supported["page_margin_geometry_checks"] != 9 or supported["sections"] != 28 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS2 acceptance comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS2 acceptance package identity mismatch")
    rgba = (directory / "float-position-v1.rgba").read_bytes()
    if evidence["rendering"]["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            evidence["rendering"]["raster_pixel_deltas"] != 395 or \
            evidence["rendering"]["browser_pixel_identity_claimed"]:
        fail("CSS2 acceptance rendering identity mismatch")
    browser_path = directory / "browser-float-position.json"
    browser = evidence["browser_comparisons"]
    if browser["metadata_fnv1a"] != html50_metadata_content_id(browser_path):
        fail("CSS2 acceptance browser metadata identity mismatch")
    browser_png = (directory / "browser-float-position.png").read_bytes()
    if browser["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS2 acceptance browser PNG identity mismatch")
    if browser["geometry_exact"] != 24 or len(browser["geometry_deltas"]) != 0 or \
            browser["computed_exact"] != 24 or len(browser["computed_deltas"]) != 0 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1:
        fail("CSS2 acceptance browser inventory mismatch")
    scope = evidence["scope"]
    if not scope["all_104_properties_linked"] or not scope["all_11_behaviors_linked"] or \
            not scope["float_clearance_and_positioned_stacking"] or not scope["four_side_page_margins"] or \
            scope["nested_stacking_conformance_claimed"] or scope["complete_css2_1_claimed"] or \
            scope["browser_identical_typography_claimed"] or scope["complete_css2_claimed"]:
        fail("CSS2 acceptance scope exceeds implemented behavior")
    validation = evidence["validation"]
    if not validation["c99_two_sequential_reads"] or not validation["runtime_feature_switch"] or \
            not validation["deterministic_repeated_bake"] or not validation["canonical_preorder"] or \
            not validation["aggregate_link_coverage"]:
        fail("CSS2 acceptance validation contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS2 acceptance input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css2_acceptance_smoke" not in cmake or "athena_css2_acceptance_corpus" not in cmake:
        fail("CSS2 acceptance CTest registration is incomplete")


def validate_css21_delta():
    case = "001225_css21_delta"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "delta-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 84), ("section", 78),
            ("delta_records", 46), ("record_bytes", 12), ("list_markers", 6),
            ("system_fonts", 6), ("aural_revision_keywords", 7), ("pages", 2),
            ("negative_manifests", 3), ("computed_properties_exact", 11),
            ("computed_property_deltas", 13), ("geometry_exact", 19),
            ("geometry_deltas", 1), ("normalized_glyph_y_exact", 9),
            ("raster_pixel_deltas", 10099), ("differences", 0),
            ("package_bytes", 20160), ("complete_css2_1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS2.1 delta manifest mismatch: " + key)
    if fields["profile"] != "CSS_2_1_REVISION_DELTA" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x3271D142" or fields["rgba_fnv1a"] != "0xD62881D5":
        fail("CSS2.1 delta profile/status/identity mismatch")
    for path, content in generate_css21_delta_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS2.1 delta reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "delta-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["delta_records"] != 46 or supported["record_bytes"] != 12 or \
            supported["feature_id"] != 84 or supported["section"] != 78 or \
            supported["dom_nodes"] != 102 or supported["rules"] != 37 or \
            supported["boxes"] != 45 or supported["text_runs"] != 51 or \
            supported["glyphs"] != 71 or supported["commands"] != 53 or \
            supported["batches"] != 3 or supported["pages"] != 2 or \
            supported["negative_manifests"] != 3 or supported["list_markers"] != 6 or \
            supported["system_fonts"] != 6 or supported["aural_revision_keywords"] != 7 or \
            supported["removed_speak_values"] != 3 or supported["sections"] != 30 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS2.1 delta comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS2.1 delta package identity mismatch")
    rgba = (directory / "delta-v1.rgba").read_bytes()
    if evidence["rendering"]["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            evidence["rendering"]["raster_pixel_deltas"] != 10099 or \
            evidence["rendering"]["browser_pixel_identity_claimed"]:
        fail("CSS2.1 delta rendering identity mismatch")
    browser = evidence["browser_comparisons"]
    browser_path = directory / "browser-delta.json"
    if browser["metadata_fnv1a"] != html50_metadata_content_id(browser_path):
        fail("CSS2.1 delta browser metadata identity mismatch")
    browser_png = (directory / "browser-delta.png").read_bytes()
    if browser["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest() or \
            browser["computed_properties_exact"] != 11 or browser["computed_property_deltas"] != 13 or \
            browser["geometry_exact"] != 19 or len(browser["geometry_deltas"]) != 1 or \
            browser["normalized_glyph_y_exact"] != 9 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1:
        fail("CSS2.1 delta browser inventory mismatch")
    scope = evidence["scope"]
    if scope["complete_css2_1_claimed"] or scope["browser_identical_claimed"] or \
            scope["system_font_metric_identity_claimed"] or scope["full_counter_range_claimed"] or \
            not scope["chromium_removed_speak_extensions_kept_as_deltas"]:
        fail("CSS2.1 delta scope exceeds implemented behavior")
    validation = evidence["validation"]
    for key in ("c99_two_sequential_reads", "two_sequential_opens",
                "compile_and_runtime_switches", "malformed_records_rejected",
                "deterministic_repeated_bake", "reference_rgba_reproduced"):
        if not validation[key]:
            fail("CSS2.1 delta validation contract mismatch: " + key)
    revision = evidence["revision_comparison"]
    if not revision["css20_delta_section_absent"] or not revision["css20_size_marks_preserved"] or \
            not revision["css20_speak_digits_preserved"] or not revision["css20_font_adjust_stretch_preserved"]:
        fail("CSS2.1 delta CSS2.0 compatibility contract mismatch")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS2.1 delta input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css21_delta_smoke" not in cmake or "athena_css21_delta_corpus" not in cmake or \
            "athena_implementation_css21_disabled_cpp11" not in cmake:
        fail("CSS2.1 delta CTest registration is incomplete")


def validate_css21_list_font():
    case = "001226_css21_list_font"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "ranges-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 84), ("section", 78),
            ("marker_ranges", 54), ("system_font_cases", 12), ("ids", 85),
            ("dom_nodes", 127), ("rules", 28), ("boxes", 87), ("text_runs", 65),
            ("glyphs", 195), ("commands", 65), ("batches", 1), ("delta_records", 88),
            ("record_bytes", 12), ("list_style_exact", 54), ("geometry_exact", 216),
            ("geometry_deltas", 0), ("system_cascade_exact", 12),
            ("system_metric_deltas", 1), ("raster_pixel_deltas", 12322),
            ("negative_manifests", 1), ("differences", 0), ("package_bytes", 28160),
            ("complete_css2_1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS2.1 list/font manifest mismatch: " + key)
    if fields["profile"] != "CSS_2_1_LIST_FONT" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xEB343336" or fields["rgba_fnv1a"] != "0xE2B81785":
        fail("CSS2.1 list/font profile/status/identity mismatch")
    for path, content in generate_css21_list_font_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS2.1 list/font reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "ranges-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["marker_ranges"] != 54 or supported["system_font_cases"] != 12 or \
            supported["ids"] != 85 or supported["dom_nodes"] != 127 or supported["rules"] != 28 or \
            supported["boxes"] != 87 or supported["text_runs"] != 65 or supported["glyphs"] != 195 or \
            supported["commands"] != 65 or supported["batches"] != 1 or \
            supported["delta_records"] != 88 or supported["record_bytes"] != 12 or \
            supported["feature_id"] != 84 or supported["section"] != 78 or \
            supported["negative_manifests"] != 1 or supported["sections"] != 26 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS2.1 list/font comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS2.1 list/font package identity mismatch")
    rgba = (directory / "ranges-v1.rgba").read_bytes()
    if evidence["rendering"]["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            evidence["rendering"]["raster_pixel_deltas"] != 12322 or \
            evidence["rendering"]["browser_pixel_identity_claimed"]:
        fail("CSS2.1 list/font rendering identity mismatch")
    browser = evidence["browser_comparisons"]
    browser_path = directory / "browser-ranges.json"
    if browser["metadata_fnv1a"] != html50_metadata_content_id(browser_path):
        fail("CSS2.1 list/font browser metadata identity mismatch")
    browser_png = (directory / "browser-ranges.png").read_bytes()
    if browser["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest() or \
            browser["list_style_exact"] != 54 or browser["geometry_exact"] != 216 or \
            len(browser["geometry_deltas"]) != 0 or browser["system_cascade_exact"] != 12 or \
            browser["system_metric_deltas"] != 1 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x900" or browser["dpr"] != 1:
        fail("CSS2.1 list/font browser inventory mismatch")
    scope = evidence["scope"]
    if scope["complete_css2_1_claimed"] or scope["browser_pixel_identity_claimed"] or \
            scope["full_counter_range_claimed"] or scope["system_font_metric_identity_claimed"] or \
            scope["negative_or_reversed_start_claimed"] or not scope["roman_fallback_above_3999"] or \
            not scope["armenian_georgian_fallback_above_9999"]:
        fail("CSS2.1 list/font scope exceeds implemented behavior")
    validation = evidence["validation"]
    for key in ("c99_two_sequential_reads", "compile_disabled_smoke",
                "deterministic_repeated_bake", "reference_rgba_reproduced"):
        if not validation[key]:
            fail("CSS2.1 list/font validation contract mismatch: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS2.1 list/font input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css21_list_font_smoke" not in cmake or "athena_css21_list_font_corpus" not in cmake or \
            "athena_css21_list_font_disabled_smoke" not in cmake:
        fail("CSS2.1 list/font CTest registration is incomplete")


def validate_css21_table_content():
    case = "001227_css21_table_content"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "table-content-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 84), ("section", 78), ("ids", 8),
            ("dom_nodes", 37), ("rules", 8), ("boxes", 19), ("text_runs", 8),
            ("glyphs", 8), ("commands", 44), ("batches", 12), ("table_records", 15),
            ("content_records", 1), ("delta_records", 20), ("caption_side_exact", 3),
            ("geometry_exact", 17), ("geometry_deltas", 15),
            ("generated_marker_codepoint_exact", 1), ("css20_marker_offset_q4", 128),
            ("css21_marker_offset_q4", 0), ("raster_pixel_deltas", 729),
            ("negative_manifests", 1), ("differences", 0), ("package_bytes", 8448),
            ("css20_package_bytes", 7360), ("complete_css2_1", 0)):
        if int(fields[key], 0) != value:
            fail("CSS2.1 table/content manifest mismatch: " + key)
    if fields["profile"] != "CSS_2_1_TABLE_CONTENT" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xF93578DF" or \
            fields["css20_package_fnv1a"] != "0x2756A3BF" or fields["rgba_fnv1a"] != "0x8C3CF9B5":
        fail("CSS2.1 table/content profile/status/identity mismatch")
    for path, content in generate_css21_table_content_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS2.1 table/content reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "table-content-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["ids"] != 8 or \
            supported["dom_nodes"] != 37 or supported["rules"] != 8 or supported["boxes"] != 19 or \
            supported["text_runs"] != 8 or supported["glyphs"] != 8 or supported["commands"] != 44 or \
            supported["batches"] != 12 or supported["table_records"] != 15 or \
            supported["content_records"] != 1 or supported["delta_records"] != 20 or \
            supported["feature_id"] != 84 or supported["section"] != 78 or \
            supported["table_section"] != 70 or supported["content_section"] != 71 or \
            supported["negative_manifests"] != 1 or supported["sections"] != 28 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS2.1 table/content comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS2.1 table/content package identity mismatch")
    legacy = evidence["css20_comparison"]
    if legacy["package_bytes"] != 7360 or legacy["package_fnv1a"] != "0x2756A3BF" or \
            legacy["caption_left"] != "left" or legacy["caption_right"] != "right" or \
            legacy["marker_offset_q4"] != 128 or legacy["marker_x"] != -16.0 or \
            legacy["marker_y"] != 88.0 or legacy["sections"] != 26:
        fail("CSS2.1 table/content CSS2.0 comparison mismatch")
    rgba = (directory / "table-content-v1.rgba").read_bytes()
    if evidence["rendering"]["reference_rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            evidence["rendering"]["raster_pixel_deltas"] != 729 or \
            evidence["rendering"]["browser_pixel_identity_claimed"]:
        fail("CSS2.1 table/content rendering identity mismatch")
    browser = evidence["browser_comparisons"]
    browser_path = directory / "browser-table-content.json"
    if browser["metadata_fnv1a"] != html50_metadata_content_id(browser_path):
        fail("CSS2.1 table/content browser metadata identity mismatch")
    browser_png = (directory / "browser-table-content.png").read_bytes()
    if browser["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest() or \
            browser["caption_side_exact"] != 3 or browser["geometry_exact"] != 17 or \
            len(browser["geometry_deltas"]) != 15 or browser["generated_marker_codepoint_exact"] != 1 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1:
        fail("CSS2.1 table/content browser inventory mismatch")
    scope = evidence["scope"]
    if scope["complete_css2_1_claimed"] or scope["browser_pixel_identity_claimed"] or \
            scope["full_table_layout_claimed"] or scope["complete_generated_content_claimed"] or \
            not scope["css20_left_right_preserved"] or \
            not scope["css21_removed_caption_values_suppressed"] or not scope["css21_marker_offset_removed"]:
        fail("CSS2.1 table/content scope exceeds implemented behavior")
    validation = evidence["validation"]
    for key in ("c99_two_sequential_reads", "compile_disabled_smoke", "deterministic_repeated_bake",
                "reference_rgba_reproduced", "css20_behavior_compared"):
        if not validation[key]:
            fail("CSS2.1 table/content validation contract mismatch: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS2.1 table/content input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css21_table_content_smoke" not in cmake or \
            "athena_css21_table_content_corpus" not in cmake or \
            "athena_css21_table_content_disabled_smoke" not in cmake:
        fail("CSS2.1 table/content CTest registration is incomplete")


def validate_css21_acceptance():
    case = "001228_css21_acceptance"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "acceptance-manifest.txt")
    for key, value in (("schema", 1), ("properties", 98), ("behaviors", 11),
            ("removed_properties", 7), ("wpt_total", 13005), ("wpt_supported", 3),
            ("wpt_pending", 9302), ("wpt_excluded", 3700), ("wpt_executed", 3),
            ("differences", 0), ("complete_css2_1", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS2.1 acceptance manifest mismatch: " + key)
    if fields["profile"] != "CSS_2_1_ACCEPTANCE" or fields["status"] != "PASS" or \
            fields["wpt_tree"] != "b390983ed6d7a6cf9064feee4116670169961f77" or \
            fields["wpt_inventory_fnv1a"] != "0xA1C7B233":
        fail("CSS2.1 acceptance profile/status/WPT identity mismatch")
    for path, content in generate_css21_acceptance_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS2.1 acceptance reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "acceptance-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["properties"] != 98 or supported["behaviors"] != 11 or \
            len(supported["property_links"]) != 98 or len(supported["behavior_links"]) != 11 or \
            supported["removed_properties"] != 7 or len(supported["removed_links"]) != 7 or \
            supported["differences"] != 0:
        fail("CSS2.1 acceptance aggregate inventory mismatch")
    if supported["property_links"]["margin-right"] != {
            "case": "001201_css1_margins", "evidence": "golden/margins-v1.json"}:
        fail("CSS2.1 acceptance margin-right evidence mismatch")
    removed_names = {"font-size-adjust", "font-stretch", "marker-offset", "marks", "page", "size", "text-shadow"}
    if set(supported["removed_links"]) != removed_names:
        fail("CSS2.1 acceptance removed-property set mismatch")
    for name, item in supported["removed_links"].items():
        if item["status"] != "N/A:removed-from-css2.1" or not item["section"] or \
                not item["reference"].startswith("https://www.w3.org/TR/2011/REC-CSS2-20110607/changes.html") or \
                item["case"] != "001225_css21_delta" or item["evidence"] != "golden/delta-v1.json":
            fail("CSS2.1 acceptance removed-property N/A mismatch: " + name)
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "b390983ed6d7a6cf9064feee4116670169961f77" or \
            wpt["total_files"] != 13005 or wpt["supported"] != 3 or wpt["pending"] != 9302 or \
            wpt["excluded"] != 3700 or wpt["inventory_fnv1a"] != "0xA1C7B233" or \
            wpt["full_suite_pass_claimed"] or len(wpt["executed"]) != 3:
        fail("CSS2.1 acceptance WPT inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"]:
        fail("CSS2.1 acceptance WPT inventory content identity mismatch")
    expected = (("tables/caption-side-001.xht", "top", 80.0, 128.0, 13760, "0xBC2657E6"),
                ("tables/caption-side-002.xht", "bottom", 104.0, 96.0, 13760, "0x7305F2C8"),
                ("tables/caption-side-003.xht", "bottom", 104.0, 96.0, 13824, "0xE8900213"))
    for item, expected_item in zip(wpt["executed"], expected):
        path, side, caption_y, cell_y, size, identity = expected_item
        if item["path"] != path or item["caption_side"] != side or item["caption_y"] != caption_y or \
                item["cell_y"] != cell_y or item["package_bytes"] != size or \
                item["package_fnv1a"] != identity or item["sections"] != 27 or \
                item["delta_records"] != 8 or item["status"] != "PASS":
            fail("CSS2.1 acceptance executed WPT result mismatch: " + path)
    scope = evidence["scope"]
    for key in ("all_98_properties_linked", "all_11_behaviors_linked", "seven_removed_properties_na",
                "margin_right_uses_css1_evidence", "evidence_complete_profile", "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS2.1 acceptance scope contract missing: " + key)
    for key in ("complete_css2_1_claimed", "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS2.1 acceptance scope exceeds implemented behavior: " + key)
    validation = evidence["validation"]
    for key in ("aggregate_link_coverage", "removed_declarations_covered_by_001225",
                "three_upstream_xhtml_bakes", "caption_side_and_cell_order_checked", "physical_preorder_validated"):
        if not validation[key]:
            fail("CSS2.1 acceptance validation contract mismatch: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS2.1 acceptance input hash mismatch")
    if "athena_css21_acceptance_corpus" not in (ROOT / "CMakeLists.txt").read_text(encoding="utf-8"):
        fail("CSS2.1 acceptance CTest registration is incomplete")


def validate_css_syntax3():
    case = "001229_css_syntax3_tokens"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "tokens-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 85), ("section", 79),
            ("record_bytes", 24), ("token_kinds", 27), ("records", 97), ("css_sources", 2),
            ("unicode_ranges", 3), ("dimensions", 2), ("sections", 25),
            ("negative_manifests", 1), ("differences", 0), ("package_bytes", 4160),
            ("complete_css_syntax", 0)):
        if int(fields[key], 0) != value:
            fail("CSS Syntax manifest mismatch: " + key)
    if fields["profile"] != "CSS_SYNTAX_3_TOKENS" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xB800E9A3":
        fail("CSS Syntax profile/status/package identity mismatch")
    for path, content in generate_css_syntax3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS Syntax reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "tokens-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["token_kinds"] != 27 or len(supported["kind_names"]) != 27 or \
            supported["records"] != 97 or supported["css_sources"] != 2 or \
            supported["source_record_counts"] != {"0": 84, "1": 13} or \
            supported["unicode_ranges"] != 3 or supported["dimensions"] != 2 or \
            supported["feature_id"] != 85 or supported["section"] != 79 or \
            supported["record_bytes"] != 24 or supported["sections"] != 25 or \
            supported["negative_manifests"] != 1 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS Syntax comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS Syntax package identity mismatch")
    reference = evidence["reference"]
    if reference["kind"] != "SPEC_GOLDEN" or reference["revision"] != \
            "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a" or reference["browser_comparison_applicable"]:
        fail("CSS Syntax spec reference mismatch")
    scope = evidence["scope"]
    if not scope["all_27_token_kinds"] or not scope["numeric_and_unicode_payloads"] or \
            not scope["compile_and_runtime_switches"] or scope["complete_css_syntax_tokenization_claimed"] or \
            scope["full_css_grammar_claimed"] or scope["complete_css3_claimed"] or scope["browser_rendering_claimed"]:
        fail("CSS Syntax scope exceeds implemented behavior")
    validation = evidence["validation"]
    for key in ("c99_two_sequential_reads", "standalone_cursor_all_27", "baked_lookup_all_27",
                "compile_disabled_smoke", "runtime_disabled_smoke", "deterministic_repeated_bake"):
        if not validation[key]:
            fail("CSS Syntax validation contract mismatch: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS Syntax input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css_syntax3_smoke" not in cmake or "athena_css_syntax3_corpus" not in cmake or \
            "athena_css_syntax3_disabled_smoke" not in cmake or \
            "athena_implementation_css_syntax3_disabled_cpp11" not in cmake:
        fail("CSS Syntax CTest registration is incomplete")


def validate_css_values3():
    case = "001230_css_values3"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "values-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 86), ("section", 80),
            ("record_bytes", 12), ("units", 26), ("keywords", 3), ("calc_expressions", 9),
            ("owners", 38), ("records", 58), ("sections", 25), ("negative_manifests", 1),
            ("differences", 0), ("package_bytes", 3904), ("complete_css_values", 0)):
        if int(fields[key], 0) != value:
            fail("CSS Values manifest mismatch: " + key)
    if fields["profile"] != "CSS_VALUES_3_UNITS_CALC" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x7C36CF4E":
        fail("CSS Values profile/status/package identity mismatch")
    for path, content in generate_css_values3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS Values reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "values-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["units"] != 26 or \
            supported["keywords"] != 3 or supported["calc_expressions"] != 9 or \
            supported["owners"] != 38 or supported["records"] != 58 or supported["record_bytes"] != 12 or \
            supported["feature_id"] != 86 or supported["section"] != 80 or supported["sections"] != 25 or \
            supported["negative_manifests"] != 1 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS Values comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS Values package identity mismatch")
    reference = evidence["reference"]
    if reference["kind"] != "SPEC_GOLDEN" or reference["revision"] != \
            "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a" or reference["browser_comparison_applicable"]:
        fail("CSS Values spec reference mismatch")
    scope = evidence["scope"]
    if not scope["all_26_units"] or not scope["initial_inherit_unset"] or \
            not scope["calc_rpn_and_type_checks"] or scope["complete_css_values_grammar_claimed"] or \
            scope["complete_css3_claimed"] or scope["browser_rendering_claimed"] or \
            scope["min_max_clamp_round_mod_claimed"]:
        fail("CSS Values scope exceeds implemented behavior")
    validation = evidence["validation"]
    for key in ("c99_two_sequential_reads", "standalone_unit_and_calc_checks", "all_38_owners_evaluated",
                "compile_disabled_smoke", "runtime_disabled_smoke", "deterministic_repeated_bake"):
        if not validation[key]:
            fail("CSS Values validation contract mismatch: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS Values input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css_values3_smoke" not in cmake or "athena_css_values3_corpus" not in cmake or \
            "athena_css_values3_disabled_smoke" not in cmake or \
            "athena_implementation_css_values3_disabled_cpp11" not in cmake:
        fail("CSS Values CTest registration is incomplete")


def validate_css_namespaces3():
    case = "001231_css_namespaces3"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "namespaces-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 87), ("namespace_section", 81),
            ("selector_section", 82), ("record_bytes", 12), ("declarations", 5),
            ("selectors", 7), ("named_prefixes", 4), ("attribute_selectors", 1),
            ("escaped_prefixes", 1), ("escaped_local_names", 1), ("custom_identifiers", 1),
            ("duplicate_uri_updates", 1), ("sections", 26), ("negative_manifests", 2),
            ("differences", 0), ("package_bytes", 4032), ("complete_namespaces", 0)):
        if int(fields[key], 0) != value:
            fail("CSS Namespaces manifest mismatch: " + key)
    if fields["profile"] != "CSS_NAMESPACES_3" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x0CF65D88":
        fail("CSS Namespaces profile/status/package identity mismatch")
    for path, content in generate_css_namespaces3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS Namespaces reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "namespaces-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["declarations"] != 5 or supported["selectors"] != 7 or \
            supported["named_prefixes"] != 4 or supported["default_namespaces"] != 1 or \
            supported["any_namespace_selectors"] != 1 or supported["empty_namespace_selectors"] != 1 or \
            supported["local_wildcards"] != 1 or supported["attribute_selectors"] != 1 or \
            supported["escaped_prefixes"] != 1 or supported["escaped_local_names"] != 1 or \
            supported["custom_identifiers"] != 1 or supported["duplicate_uri_updates"] != 1 or \
            supported["feature_id"] != 87 or supported["namespace_section"] != 81 or \
            supported["selector_section"] != 82 or supported["record_bytes"] != 12 or \
            supported["sections"] != 26 or supported["negative_manifests"] != 2 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS Namespaces comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS Namespaces package identity mismatch")
    reference = evidence["reference"]
    if reference["kind"] != "SPEC_GOLDEN" or reference["revision"] != \
            "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a" or reference["browser_comparison_applicable"]:
        fail("CSS Namespaces spec reference mismatch")
    scope = evidence["scope"]
    if not scope["at_namespace"] or not scope["namespace_prefixes"] or \
            not scope["namespace_attributes"] or not scope["namespace_cssom_lookup"] or \
            not scope["escaped_and_custom_identifiers"] or scope["complete_namespace_grammar_claimed"] or \
            scope["complete_css3_claimed"] or scope["browser_rendering_claimed"]:
        fail("CSS Namespaces scope exceeds implemented behavior")
    validation = evidence["validation"]
    for key in ("c99_two_sequential_reads", "all_namespace_uris_checked", "all_selector_records_checked",
                "compile_disabled_smoke", "runtime_disabled_smoke", "deterministic_repeated_bake"):
        if not validation[key]:
            fail("CSS Namespaces validation contract mismatch: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS Namespaces input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css_namespaces3_smoke" not in cmake or "athena_css_namespaces3_corpus" not in cmake or \
            "athena_css_namespaces3_disabled_smoke" not in cmake or \
            "athena_implementation_css_namespaces3_disabled_cpp11" not in cmake:
        fail("CSS Namespaces CTest registration is incomplete")


def validate_css_grammar3():
    case = "001232_css_grammar3"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "grammar-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 88), ("section", 83),
            ("record_bytes", 24), ("parse_modes", 4), ("grammar_nodes", 22), ("css_sources", 4),
            ("qualified_rules", 6), ("declarations", 5), ("component_values", 5), ("errors", 2),
            ("recovery_rules", 1), ("important_declarations", 1), ("sections", 26),
            ("negative_manifests", 1), ("wpt_total", 483), ("wpt_markup", 319),
            ("wpt_supported", 4), ("wpt_pending", 276), ("wpt_excluded", 203),
            ("wpt_executed", 4), ("differences", 0), ("package_bytes", 4352),
            ("complete_css_grammar", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS Grammar manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRAMMAR_3" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x0515A180" or \
            fields["wpt_inventory_fnv1a"] != "0x326BEC84" or \
            fields["wpt_tree"] != "b390983ed6d7a6cf9064feee4116670169961f77":
        fail("CSS Grammar profile/status/package/WPT identity mismatch")
    for path, content in generate_css_grammar3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS Grammar reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "grammar-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["feature_id"] != 88 or supported["section"] != 83 or \
            supported["record_bytes"] != 24 or supported["parse_modes"] != 4 or \
            supported["grammar_nodes"] != 22 or supported["css_sources"] != 4 or \
            supported["qualified_rules"] != 6 or supported["declarations"] != 5 or \
            supported["component_values"] != 5 or supported["errors"] != 2 or \
            supported["recovery_rules"] != 1 or supported["important_declarations"] != 1 or \
            supported["nested_component_blocks"] != 1 or supported["sections"] != 26 or \
            supported["negative_manifests"] != 1 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS Grammar comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS Grammar package identity mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "b390983ed6d7a6cf9064feee4116670169961f77" or \
            wpt["total_files"] != 483 or wpt["markup_tests"] != 319 or wpt["supported"] != 4 or \
            wpt["pending"] != 276 or wpt["excluded"] != 203 or \
            wpt["inventory_fnv1a"] != "0x326BEC84" or wpt["full_suite_pass_claimed"] or \
            wpt["executed"] != [
                {"path": "syntax/declaration-001.xht", "nodes": 5, "rules": 1, "declarations": 1,
                 "errors": 1, "empty_rules": 0, "recovery_rules": 0, "status": "PASS"},
                {"path": "syntax/blocks-002.xht", "nodes": 5, "rules": 2, "declarations": 1,
                 "errors": 0, "empty_rules": 1, "recovery_rules": 0, "status": "PASS"},
                {"path": "syntax/eof-001.xht", "nodes": 4, "rules": 1, "declarations": 1,
                 "errors": 0, "empty_rules": 0, "recovery_rules": 1, "status": "PASS"},
                {"path": "syntax/at-rule-001.xht", "nodes": 11, "rules": 3, "declarations": 3,
                 "errors": 1, "empty_rules": 0, "recovery_rules": 0, "status": "PASS"}]:
        fail("CSS Grammar WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or len(inventory.splitlines()) != 488:
        fail("CSS Grammar WPT inventory identity mismatch")
    reference = evidence["reference"]
    if reference["kind"] != "SPEC_GOLDEN" or reference["revision"] != \
            "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a" or reference["browser_comparison_applicable"]:
        fail("CSS Grammar spec reference mismatch")
    scope = evidence["scope"]
    for key in ("stylesheet_rule_declaration_component_modes", "bounded_iterative_trees",
                "error_recovery_flags", "cross_source_binary_links", "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS Grammar implemented-scope mismatch: " + key)
    for key in ("complete_css_grammar_claimed", "full_w3c_suite_claimed", "complete_css3_claimed",
                "browser_rendering_claimed"):
        if scope[key]:
            fail("CSS Grammar scope exceeds implemented behavior: " + key)
    validation = evidence["validation"]
    for key in ("c99_two_sequential_reads", "four_parse_modes", "physical_preorder_and_siblings",
                "cross_source_indices", "upstream_style_extraction", "wpt_inventory_complete",
                "compile_disabled_smoke", "runtime_disabled_smoke", "deterministic_repeated_bake"):
        if not validation[key]:
            fail("CSS Grammar validation contract mismatch: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS Grammar input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css_grammar3_smoke" not in cmake or "athena_css_grammar3_corpus" not in cmake or \
            "athena_css_grammar3_disabled_smoke" not in cmake or \
            "athena_implementation_css_grammar3_disabled_cpp11" not in cmake:
        fail("CSS Grammar CTest registration is incomplete")


def validate_css3_cascade():
    case = "001233_css3_cascade"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "cascade-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 89), ("section", 84),
            ("record_bytes", 24), ("cascade_records", 16), ("targets", 12), ("text_runs", 12),
            ("glyphs", 13), ("commands", 14), ("draw_calls", 4), ("inline_rules", 4),
            ("all_keywords", 3), ("origin_ranks", 8), ("sections", 26), ("negative_manifests", 1),
            ("wpt_total", 162), ("wpt_supported", 3), ("wpt_pending", 98), ("wpt_excluded", 61),
            ("wpt_executed", 3), ("author_all_exact", 8), ("origin_spec_deltas", 4),
            ("chromium_unicode_bidi_deltas", 1), ("raster_pixel_deltas", 28985),
            ("differences", 0), ("package_bytes", 8256), ("complete_cascade3", 0),
            ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 cascade manifest mismatch: " + key)
    if fields["profile"] != "CSS_CASCADE_3" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x5F5812FC" or fields["rgba_fnv1a"] != "0x07B1ED15" or \
            fields["wpt_inventory_fnv1a"] != "0x6D7CE7B3" or \
            fields["wpt_tree"] != "b390983ed6d7a6cf9064feee4116670169961f77":
        fail("CSS3 cascade profile/status/package/WPT identity mismatch")
    for path, content in generate_css3_cascade_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 cascade reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "cascade-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["feature_id"] != 89 or supported["section"] != 84 or \
            supported["record_bytes"] != 24 or supported["cascade_records"] != 16 or \
            supported["targets"] != 12 or supported["text_runs"] != 12 or supported["glyphs"] != 13 or \
            supported["commands"] != 14 or supported["draw_calls"] != 4 or \
            supported["inline_rules"] != 4 or supported["all_keywords"] != 3 or \
            supported["origin_ranks"] != 8 or supported["custom_properties_preserved"] != 1 or \
            supported["sections"] != 26 or supported["negative_manifests"] != 1 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS3 cascade comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS3 cascade package identity mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "b390983ed6d7a6cf9064feee4116670169961f77" or \
            wpt["total_files"] != 162 or wpt["supported"] != 3 or wpt["pending"] != 98 or \
            wpt["excluded"] != 61 or wpt["inventory_fnv1a"] != "0x6D7CE7B3" or \
            wpt["full_suite_pass_claimed"] or wpt["executed"] != [
                {"path": "cascade/specificity-002.xht", "color": 0x008000FF, "origin": 3,
                 "inline": 1, "ids": 0, "tags": 0, "declaration": "color", "status": "PASS"},
                {"path": "cascade/specificity-003.xht", "color": 0x008000FF, "origin": 3,
                 "inline": 0, "ids": 1, "tags": 0, "declaration": "color", "status": "PASS"},
                {"path": "cascade/inherit-001.xht", "color": 0x008000FF, "origin": 3,
                 "inline": 0, "ids": 0, "tags": 2, "declaration": "inherit", "status": "PASS"}]:
        fail("CSS3 cascade WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or len(inventory.splitlines()) != 167:
        fail("CSS3 cascade WPT inventory identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["documents"] != 1 or browser["author_all_exact"] != 8 or \
            len(browser["origin_spec_deltas"]) != 4 or browser["chromium_unicode_bidi_deltas"] != 1 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["raster_pixel_deltas"] != 28985 or not browser["from_surface"] or \
            browser["browser_pixel_identity_claimed"]:
        fail("CSS3 cascade Brave comparison mismatch")
    reference = evidence["reference"]
    if reference["kind"] != "SPEC_GOLDEN" or reference["revision"] != \
            "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a" or not reference["browser_comparison_applicable"]:
        fail("CSS3 cascade spec reference mismatch")
    scope = evidence["scope"]
    for key in ("origin_importance_specificity_order", "inline_style_rules", "all_initial_inherit_unset",
                "direction_unicode_bidi_exclusions", "custom_properties_preserved",
                "animation_transition_manifest_origins", "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS3 cascade implemented-scope mismatch: " + key)
    for key in ("animation_engine_claimed", "complete_cascade3_claimed", "complete_selectors_claimed",
                "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 cascade scope exceeds implemented behavior: " + key)
    validation = evidence["validation"]
    for key in ("c99_two_sequential_reads", "layout_text_colors_checked", "all_box_inheritance_checked",
                "rtl_glyph_order_checked", "custom_property_checked", "upstream_wpt_executed",
                "wpt_inventory_complete", "compile_disabled_smoke", "runtime_disabled_smoke",
                "deterministic_repeated_bake"):
        if not validation[key]:
            fail("CSS3 cascade validation contract mismatch: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS3 cascade input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css3_cascade_smoke" not in cmake or "athena_css3_cascade_corpus" not in cmake or \
            "athena_css3_cascade_disabled_smoke" not in cmake or \
            "athena_implementation_css_cascade3_disabled_cpp11" not in cmake:
        fail("CSS3 cascade CTest registration is incomplete")


def validate_selectors3():
    case = "001234_selectors3"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "selectors-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 90), ("section", 85),
            ("record_bytes", 16), ("selector_records", 36), ("kind_values", 28),
            ("text_runs", 9), ("glyphs", 9), ("commands", 9), ("draw_calls", 1),
            ("not_argument_kinds", 5), ("nth_formulas", 4), ("empty_substring_groups", 3),
            ("rebased_selector_list_records", 3), ("sections", 26),
            ("negative_manifests", 1), ("wpt_total", 987), ("wpt_supported", 3),
            ("wpt_pending", 553), ("wpt_excluded", 431), ("wpt_executed", 3),
            ("author_exact", 9), ("box_exact", 5), ("raster_pixel_deltas", 16867),
            ("differences", 0), ("package_bytes", 9088), ("complete_selectors3", 0),
            ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("Selectors3 manifest mismatch: " + key)
    if fields["profile"] != "SELECTORS_3" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xD3A6B1A4" or fields["rgba_fnv1a"] != "0xBBF9BCBD" or \
            fields["wpt_inventory_fnv1a"] != "0xBE2A1434" or \
            fields["wpt_tree"] != "b390983ed6d7a6cf9064feee4116670169961f77":
        fail("Selectors3 profile/status/package/WPT identity mismatch")
    for path, content in generate_selectors3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Selectors3 reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "selectors-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["feature_id"] != 90 or supported["section"] != 85 or \
            supported["record_bytes"] != 16 or supported["selector_records"] != 36 or \
            supported["kind_values"] != 28 or supported["text_runs"] != 9 or \
            supported["glyphs"] != 9 or supported["commands"] != 9 or \
            supported["draw_calls"] != 1 or supported["not_argument_kinds"] != 5 or \
            supported["nth_formulas"] != 4 or supported["empty_substring_groups"] != 3 or \
            supported["rebased_selector_list_records"] != 3 or supported["sections"] != 26 or \
            supported["negative_manifests"] != 1 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("Selectors3 comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("Selectors3 package identity mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "b390983ed6d7a6cf9064feee4116670169961f77" or \
            wpt["total_files"] != 987 or wpt["supported"] != 3 or wpt["pending"] != 553 or \
            wpt["excluded"] != 431 or wpt["inventory_fnv1a"] != "0xBE2A1434" or \
            wpt["full_suite_pass_claimed"] or wpt["executed"] != [
                {"path": "selectors/attribute-value-selector-001.xht", "color": 0x008000FF,
                 "other_color": 0x000000FF, "kind": 26, "status": "PASS"},
                {"path": "selectors/attribute-selector-002.xht", "color": 0x008000FF,
                 "other_color": -1, "kind": 25, "status": "PASS"},
                {"path": "selectors/first-child-selector-001.xht", "color": 0x008000FF,
                 "other_color": 0x000000FF, "kind": 3, "status": "PASS"}]:
        fail("Selectors3 WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or \
            len(inventory.splitlines()) != 992:
        fail("Selectors3 WPT inventory identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["documents"] != 1 or browser["author_exact"] != 9 or browser["box_exact"] != 5 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["raster_pixel_deltas"] != 16867 or not browser["from_surface"] or \
            browser["browser_pixel_identity_claimed"]:
        fail("Selectors3 Brave comparison mismatch")
    reference = evidence["reference"]
    if reference["kind"] != "SPEC_GOLDEN" or reference["revision"] != \
            "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a" or not reference["browser_comparison_applicable"]:
        fail("Selectors3 spec reference mismatch")
    scope = evidence["scope"]
    for key in ("structural_pseudo_classes", "substring_attributes",
                "not_universal_type_class_id_attribute_arguments", "nth_an_plus_b",
                "target_and_ui_states", "not_specificity_by_argument",
                "empty_substring_never_matches", "selector_list_part_rebase",
                "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("Selectors3 implemented-scope mismatch: " + key)
    for key in ("complete_selectors3_claimed", "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("Selectors3 scope exceeds implemented behavior: " + key)
    validation = evidence["validation"]
    for key in ("c99_two_sequential_reads", "all_28_kinds_checked",
                "layout_text_and_box_colors_checked", "not_links_checked",
                "malformed_not_self_link_checked", "empty_substring_groups_checked", "upstream_wpt_executed",
                "wpt_inventory_complete", "compile_disabled_smoke", "runtime_disabled_smoke",
                "deterministic_repeated_bake"):
        if not validation[key]:
            fail("Selectors3 validation contract mismatch: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("Selectors3 input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_selectors3_smoke" not in cmake or "athena_selectors3_corpus" not in cmake or \
            "athena_selectors3_disabled_smoke" not in cmake or \
            "athena_implementation_selectors3_disabled_cpp11" not in cmake:
        fail("Selectors3 CTest registration is incomplete")


def validate_conditional3():
    case = "001235_conditional3"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "conditional-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 91), ("section", 86),
            ("record_bytes", 18), ("condition_records", 36), ("groups", 13), ("operations", 23),
            ("kind_values", 7), ("media_groups", 5), ("supports_groups", 8), ("nested_depth", 3),
            ("text_runs", 11), ("glyphs", 11), ("commands", 11), ("draw_calls", 1),
            ("negative_manifests", 2), ("sections", 25), ("wpt_total", 530), ("wpt_supported", 3),
            ("wpt_pending", 134), ("wpt_excluded", 393), ("wpt_executed", 3),
            ("author_exact", 11), ("raster_pixel_deltas", 2146), ("differences", 0),
            ("package_bytes", 6528), ("complete_conditional3", 0), ("dynamic_relayout", 0),
            ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("Conditional3 manifest mismatch: " + key)
    if fields["profile"] != "CONDITIONAL_3" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xE09D783F" or fields["rgba_fnv1a"] != "0xDD15C3FD" or \
            fields["wpt_inventory_fnv1a"] != "0x7898CBC4" or \
            fields["wpt_tree"] != "a0ee8310b225c171baa0c795c10128784c2bafdf":
        fail("Conditional3 profile/status/package/WPT identity mismatch")
    for path, content in generate_conditional3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Conditional3 reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "conditional-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["feature_id"] != 91 or supported["section"] != 86 or \
            supported["record_bytes"] != 18 or supported["condition_records"] != 36 or \
            supported["groups"] != 13 or supported["operations"] != 23 or \
            supported["kind_values"] != 7 or supported["media_groups"] != 5 or \
            supported["supports_groups"] != 8 or supported["nested_depth"] != 3 or \
            supported["text_runs"] != 11 or supported["glyphs"] != 11 or \
            supported["commands"] != 11 or supported["draw_calls"] != 1 or \
            supported["negative_manifests"] != 2 or supported["sections"] != 25 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("Conditional3 comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("Conditional3 package identity mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "a0ee8310b225c171baa0c795c10128784c2bafdf" or \
            wpt["total_files"] != 530 or wpt["supported"] != 3 or wpt["pending"] != 134 or \
            wpt["excluded"] != 393 or wpt["inventory_fnv1a"] != "0x7898CBC4" or \
            wpt["full_suite_pass_claimed"] or wpt["executed"] != [
                {"path": "at-supports-001.html", "backgrounds": [0x008000FF, 0x008000FF],
                 "condition_records": 2, "status": "PASS"},
                {"path": "at-supports-002.html", "backgrounds": [0x008000FF],
                 "condition_records": 4, "status": "PASS"},
                {"path": "at-supports-003.html", "backgrounds": [0x008000FF],
                 "condition_records": 4, "status": "PASS"}]:
        fail("Conditional3 WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or \
            len(inventory.splitlines()) != 535:
        fail("Conditional3 WPT inventory identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["documents"] != 1 or browser["author_exact"] != 11 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["raster_pixel_deltas"] != 2146 or not browser["from_surface"] or \
            browser["browser_pixel_identity_claimed"]:
        fail("Conditional3 Brave comparison mismatch")
    reference = evidence["reference"]
    if reference["kind"] != "SPEC_GOLDEN" or reference["revision"] != \
            "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a" or not reference["browser_comparison_applicable"]:
        fail("Conditional3 spec reference mismatch")
    scope = evidence["scope"]
    for key in ("nested_media_and_supports", "postfix_not_and_or_precedence",
                "declaration_support_lookup", "dynamic_condition_and_rule_invalidation",
                "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("Conditional3 implemented-scope mismatch: " + key)
    for key in ("dynamic_relayout_claimed", "complete_conditional3_claimed",
                "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("Conditional3 scope exceeds implemented behavior: " + key)
    validation = evidence["validation"]
    for key in ("c99_two_sequential_reads", "all_7_kinds_checked",
                "layout_text_colors_checked", "group_rule_links_checked",
                "dynamic_screen_and_print_checked", "invalid_condition_rejected",
                "upstream_wpt_executed", "wpt_inventory_complete", "compile_disabled_smoke",
                "runtime_disabled_smoke", "deterministic_repeated_bake"):
        if not validation[key]:
            fail("Conditional3 validation contract mismatch: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("Conditional3 input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_conditional3_smoke" not in cmake or "athena_conditional3_corpus" not in cmake or \
            "athena_conditional3_disabled_smoke" not in cmake or \
            "athena_implementation_conditional3_disabled_cpp11" not in cmake:
        fail("Conditional3 CTest registration is incomplete")


def validate_css3_acceptance():
    case = "001236_css3_cascade_acceptance"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "acceptance-manifest.txt")
    for key, value in (("schema", 1), ("sections", 28), ("cascade_records", 9),
            ("selector_records", 5), ("condition_records", 9), ("condition_groups", 4),
            ("text_runs", 5), ("glyphs", 5), ("commands", 5), ("draw_calls", 1),
            ("negative_manifests", 1), ("linked_inventory_count", 3), ("wpt_executed", 3),
            ("author_exact", 5), ("raster_pixel_deltas", 1049), ("differences", 0),
            ("package_bytes", 4608), ("complete_css3", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 acceptance manifest mismatch: " + key)
    if fields["profile"] != "CSS3_CASCADE_ACCEPTANCE" or fields["status"] != "PASS" or \
            fields["feature_ids"] != "89,90,91" or fields["section_ids"] != "84,85,86" or \
            fields["package_fnv1a"] != "0x8C7BE281" or fields["rgba_fnv1a"] != "0x0B827F85":
        fail("CSS3 acceptance profile/status/package identity mismatch")
    for path, content in generate_css3_acceptance_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 acceptance reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "acceptance-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["feature_ids"] != [89, 90, 91] or supported["sections"] != [84, 85, 86] or \
            supported["section_count"] != 28 or supported["cascade_records"] != 9 or \
            supported["selector_records"] != 5 or supported["condition_records"] != 9 or \
            supported["condition_groups"] != 4 or supported["text_runs"] != 5 or \
            supported["glyphs"] != 5 or supported["commands"] != 5 or supported["draw_calls"] != 1 or \
            supported["negative_manifests"] != 1 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS3 acceptance comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS3 acceptance package identity mismatch")
    expected_inventories = [
        ("cascade", 162, 3, 98, 61, "0x6D7CE7B3"),
        ("selectors", 987, 3, 553, 431, "0xBE2A1434"),
        ("conditional", 530, 3, 134, 393, "0x7898CBC4")]
    if len(supported["linked_inventories"]) != 3:
        fail("CSS3 acceptance linked inventory count mismatch")
    for record, expected in zip(supported["linked_inventories"], expected_inventories):
        module, total, supported_count, pending, excluded, identity = expected
        if (record["module"], record["total_files"], record["supported"], record["pending"],
                record["excluded"], record["inventory_fnv1a"]) != \
                (module, total, supported_count, pending, excluded, identity) or \
                record["full_suite_pass_claimed"] or \
                "0x{:08X}".format(fnv1a((ROOT / record["path"]).read_bytes())) != identity:
            fail("CSS3 acceptance linked inventory mismatch: " + module)
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["full_suite_pass_claimed"] or wpt["executed"] != [
                {"path": "cascade/specificity-003.xht", "color": 0x008000FF, "inline": 0,
                 "ids": 1, "tags": 0, "condition_records": 0, "status": "PASS"},
                {"path": "selectors/attribute-value-selector-001.xht", "color": 0x008000FF,
                 "other_color": 0x000000FF, "kind": 26, "condition_records": 0, "status": "PASS"},
                {"path": "conditional/at-supports-002.html", "backgrounds": [0x008000FF],
                 "condition_records": 4, "status": "PASS"}]:
        fail("CSS3 acceptance WPT execution mismatch")
    browser = evidence["browser_comparisons"]
    if browser["documents"] != 1 or browser["author_exact"] != 5 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["raster_pixel_deltas"] != 1049 or not browser["from_surface"] or \
            browser["browser_pixel_identity_claimed"]:
        fail("CSS3 acceptance Brave comparison mismatch")
    scope = evidence["scope"]
    for key in ("conditional_specificity", "negation_argument_specificity",
                "all_defaulting_inside_conditions", "dynamic_rule_queries",
                "three_compile_disabled_rejections", "three_runtime_disabled_switches",
                "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS3 acceptance implemented-scope mismatch: " + key)
    for key in ("complete_css3_claimed", "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 acceptance scope exceeds implemented behavior: " + key)
    validation = evidence["validation"]
    for key in ("c99_two_sequential_reads", "all_three_sections_checked",
                "layout_text_colors_checked", "linked_wpt_executed", "linked_inventories_complete",
                "compile_disabled_smoke", "runtime_disabled_smoke", "deterministic_repeated_bake"):
        if not validation[key]:
            fail("CSS3 acceptance validation contract mismatch: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS3 acceptance input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css3_acceptance_smoke" not in cmake or "athena_css3_acceptance_corpus" not in cmake or \
            "--cascade-disabled" not in cmake or "--selectors-disabled" not in cmake or \
            "--conditional-disabled" not in cmake:
        fail("CSS3 acceptance CTest registration is incomplete")


def validate_css3_color():
    case = "001237_css3_color"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "color-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 92), ("section", 87),
            ("record_bytes", 16), ("color_records", 32), ("targets", 13), ("format_values", 7),
            ("text_runs", 12), ("glyphs", 12), ("commands", 22), ("batches", 18),
            ("draw_calls", 18), ("negative_manifests", 2), ("sections", 25),
            ("wpt_total", 568), ("wpt_supported", 4), ("wpt_pending", 344),
            ("wpt_excluded", 220), ("wpt_executed", 4), ("author_exact", 26),
            ("raster_pixel_deltas", 11682), ("differences", 0), ("package_bytes", 7424),
            ("complete_css_color3", 0), ("wide_gamut_color4", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 color manifest mismatch: " + key)
    if fields["profile"] != "CSS_COLOR_3" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x95BA9302" or fields["rgba_fnv1a"] != "0xB0C1F775" or \
            fields["wpt_inventory_fnv1a"] != "0x42B8062C" or \
            fields["wpt_tree"] != "54afdc6e0a8bd3bbb5f4e4089c79f5107cc3758b":
        fail("CSS3 color profile/status/package/WPT identity mismatch")
    for path, content in generate_css3_color_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 color reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "color-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["feature_id"] != 92 or supported["section"] != 87 or \
            supported["record_bytes"] != 16 or supported["color_records"] != 32 or \
            supported["targets"] != 13 or supported["format_values"] != 7 or \
            supported["text_runs"] != 12 or supported["glyphs"] != 12 or \
            supported["commands"] != 22 or supported["batches"] != 18 or \
            supported["draw_calls"] != 18 or supported["negative_manifests"] != 2 or \
            supported["sections"] != 25 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS3 color comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS3 color package identity mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "54afdc6e0a8bd3bbb5f4e4089c79f5107cc3758b" or \
            wpt["total_files"] != 568 or wpt["supported"] != 4 or wpt["pending"] != 344 or \
            wpt["excluded"] != 220 or wpt["inventory_fnv1a"] != "0x42B8062C" or \
            wpt["full_suite_pass_claimed"] or wpt["executed"] != [
                {"path": "t421-rgb-func-int-a.xht", "colors": [0x000000FF, 0xFFFFFFFF, 0xFF0000FF, 0x00FF00FF, 0x0000FFFF],
                 "backgrounds": [0xFFFFFFFF, 0x000000FF], "format": 2, "status": "PASS"},
                {"path": "t422-rgba-func-int-a.xht", "colors": [0x000000FF, 0xFFFFFFFF, 0xFF0000FF, 0x00FF00FF, 0x0000FFFF],
                 "backgrounds": [0xFFFFFFFF, 0x000000FF], "format": 2, "status": "PASS"},
                {"path": "t424-hsl-basic-a.xht", "color": 0x008000FF, "format": 3, "status": "PASS"},
                {"path": "t44-currentcolor-inherited-c.xht", "background": 0x008000FF,
                 "format": 5, "status": "PASS"}] or wpt["pending_inputs"] != ["t425-hsla-basic-a.xht"]:
        fail("CSS3 color WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or \
            len(inventory.splitlines()) != 573:
        fail("CSS3 color WPT inventory identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["documents"] != 1 or browser["author_exact"] != 26 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["raster_pixel_deltas"] != 11682 or not browser["from_surface"] or \
            browser["browser_pixel_identity_claimed"]:
        fail("CSS3 color Brave comparison mismatch")
    reference = evidence["reference"]
    if reference["kind"] != "SPEC_GOLDEN" or reference["revision"] != \
            "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a" or not reference["browser_comparison_applicable"]:
        fail("CSS3 color spec reference mismatch")
    scope = evidence["scope"]
    for key in ("rgb_rgba_integer_and_percent", "hsl_hsla", "hex_named_transparent",
                "currentcolor_and_inheritance", "initial_and_unset", "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS3 color implemented-scope mismatch: " + key)
    for key in ("complete_css_color3_claimed", "wide_gamut_and_color4_claimed",
                "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 color scope exceeds implemented behavior: " + key)
    validation = evidence["validation"]
    for key in ("c99_two_sequential_reads", "all_formats_checked",
                "layout_text_and_background_colors_checked", "currentcolor_inheritance_checked",
                "malformed_record_rejected", "invalid_color_rejected", "upstream_wpt_executed",
                "wpt_inventory_complete", "compile_disabled_smoke", "runtime_disabled_smoke",
                "deterministic_repeated_bake"):
        if not validation[key]:
            fail("CSS3 color validation contract mismatch: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS3 color input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css3_color_smoke" not in cmake or "athena_css3_color_corpus" not in cmake or \
            "athena_css3_color_disabled_smoke" not in cmake or \
            "athena_implementation_color3_disabled_cpp11" not in cmake:
        fail("CSS3 color CTest registration is incomplete")


def validate_background3():
    case = "001238_css3_background"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "background-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 93), ("section", 88),
            ("record_bytes", 32), ("background_records", 8), ("gradient_layers", 6),
            ("solid_layers", 2), ("targets", 5), ("sections", 25), ("text_runs", 5),
            ("glyphs", 5), ("commands", 13), ("batches", 12), ("draw_calls", 12),
            ("negative_manifests", 2), ("wpt_total", 1161), ("wpt_supported", 1),
            ("wpt_pending", 705), ("wpt_excluded", 455), ("wpt_executed", 1),
            ("author_exact", 6), ("raster_pixel_deltas", 71898), ("differences", 0),
            ("package_bytes", 5184), ("clip_package_bytes", 5952), ("clip_sections", 27),
            ("complete_css_background3", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 background manifest mismatch: " + key)
    if fields["profile"] != "CSS_BACKGROUND_3" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xA7B4D956" or fields["rgba_fnv1a"] != "0x4159829D" or \
            fields["clip_package_fnv1a"] != "0x7010A1B4" or fields["clip_rgba_fnv1a"] != "0xF31E9245" or \
            fields["wpt_inventory_fnv1a"] != "0xB97AA17F" or \
            fields["wpt_tree"] != "3aa5ec6e3fa55acf5eb743ef321aa67284bd6ee4":
        fail("CSS3 background profile/status/package/WPT identity mismatch")
    for path, content in generate_background3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 background reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "background-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or \
            supported["feature_id"] != 93 or supported["section"] != 88 or \
            supported["record_bytes"] != 32 or supported["background_records"] != 8 or \
            supported["gradient_layers"] != 6 or supported["solid_layers"] != 2 or \
            supported["targets"] != 5 or supported["sections"] != 25 or \
            supported["text_runs"] != 5 or supported["glyphs"] != 5 or \
            supported["commands"] != 13 or supported["batches"] != 12 or \
            supported["draw_calls"] != 12 or supported["negative_manifests"] != 2 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS3 background comparison inventory mismatch")
    binary = (ROOT / supported["package_path"]).read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS3 background package identity mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "3aa5ec6e3fa55acf5eb743ef321aa67284bd6ee4" or \
            wpt["total_files"] != 1161 or wpt["supported"] != 1 or wpt["pending"] != 705 or \
            wpt["excluded"] != 455 or wpt["inventory_fnv1a"] != "0xB97AA17F" or \
            wpt["full_suite_pass_claimed"] or wpt["executed"] != [
                {"path": "background-clip-content-box-001.html", "sections": 27,
                 "layers": 2, "commands": 25, "batches": 3, "status": "PASS"}] or \
            wpt["package_fnv1a"] != "0x7010A1B4" or wpt["rgba_fnv1a"] != "0xF31E9245":
        fail("CSS3 background WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or \
            len(inventory.splitlines()) != 1166:
        fail("CSS3 background WPT inventory identity mismatch")
    clip_binary = (ROOT / wpt["package_path"]).read_bytes()
    if len(clip_binary) != 5952 or "0x{:08X}".format(fnv1a(clip_binary)) != wpt["package_fnv1a"]:
        fail("CSS3 background clip package identity mismatch")
    browser = evidence["browser_comparisons"]
    if browser["documents"] != 1 or browser["author_exact"] != 6 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["raster_pixel_deltas"] != 71898 or not browser["from_surface"] or \
            browser["browser_pixel_identity_claimed"]:
        fail("CSS3 background Brave comparison mismatch")
    reference = evidence["reference"]
    if reference["kind"] != "SPEC_GOLDEN" or reference["revision"] != \
            "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a" or not reference["browser_comparison_applicable"]:
        fail("CSS3 background spec reference mismatch")
    scope = evidence["scope"]
    for key in ("linear_gradients", "multiple_layers", "solid_underlay",
                "origin_clip_explicit_size", "procedural_reference_raster",
                "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS3 background implemented-scope mismatch: " + key)
    for key in ("d3d11_gradient_supported", "complete_css_background3_claimed",
                "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 background scope exceeds implemented behavior: " + key)
    validation = evidence["validation"]
    for key in ("c99_two_sequential_reads", "layer_order_checked",
                "gradient_pixels_checked", "solid_clip_pixels_checked", "origin_clip_size_checked",
                "malformed_record_rejected", "invalid_gradient_rejected", "upstream_wpt_executed",
                "wpt_inventory_complete", "compile_disabled_smoke", "runtime_disabled_smoke",
                "deterministic_repeated_bake"):
        if not validation[key]:
            fail("CSS3 background validation contract mismatch: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS3 background input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "athena_css3_background_smoke" not in cmake or "athena_css3_background_corpus" not in cmake or \
            "athena_css3_background_clip_smoke" not in cmake or \
            "athena_css3_background_disabled_smoke" not in cmake or \
            "athena_implementation_background3_disabled_cpp11" not in cmake:
        fail("CSS3 background CTest registration is incomplete")


def validate_border3():
    case = "001239_css3_borders"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "borders-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 94), ("radius_section", 89),
            ("shadow_section", 90), ("radius_record_bytes", 64), ("shadow_record_bytes", 28),
            ("radius_records", 6), ("shadow_records", 6), ("sections", 27), ("commands", 12),
            ("batches", 10), ("draw_calls", 10), ("negative_manifests", 2),
            ("wpt_total", 1161), ("wpt_supported", 3), ("wpt_pending", 703),
            ("wpt_excluded", 455), ("wpt_executed", 2), ("author_exact", 8),
            ("geometry_exact", 8), ("raster_pixel_deltas", 5409), ("differences", 0),
            ("package_bytes", 5952), ("upstream_shadow_package_bytes", 3456),
            ("upstream_clip_package_bytes", 9408), ("acceptance_package_bytes", 3200),
            ("complete_css_backgrounds_borders3", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 borders manifest mismatch: " + key)
    identities = {
        "package_fnv1a": "0xA7528B02", "rgba_fnv1a": "0xB876ABFF",
        "upstream_shadow_package_fnv1a": "0x1819C830", "upstream_shadow_rgba_fnv1a": "0x47A54F45",
        "upstream_clip_package_fnv1a": "0xA2F36DFD", "upstream_clip_rgba_fnv1a": "0xD05E6AE5",
        "acceptance_package_fnv1a": "0x0A6CAC92", "acceptance_rgba_fnv1a": "0x016FB9C5",
        "wpt_inventory_fnv1a": "0x2506EDD8"}
    if fields["profile"] != "CSS_BORDERS_3" or fields["status"] != "PASS" or \
            fields["wpt_tree"] != "3aa5ec6e3fa55acf5eb743ef321aa67284bd6ee4":
        fail("CSS3 borders profile/status/WPT identity mismatch")
    for key, expected in identities.items():
        if fields[key] != expected:
            fail("CSS3 borders identity mismatch: " + key)
    for path, content in generate_border3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 borders reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "borders-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["feature_id"] != 94 or \
            supported["radius_section"] != 89 or supported["shadow_section"] != 90 or \
            supported["radius_records"] != 6 or supported["shadow_records"] != 6 or \
            supported["commands"] != 12 or supported["batches"] != 10 or \
            supported["draw_calls"] != 10 or supported["negative_manifests"] != 2 or \
            supported["differences"] != 0 or not supported["deterministic_repeated_bake"] or \
            not supported["physical_preorder_validated"]:
        fail("CSS3 borders comparison inventory mismatch")
    binary = (directory / "borders-v1.athb").read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS3 borders package identity mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "3aa5ec6e3fa55acf5eb743ef321aa67284bd6ee4" or \
            wpt["total_files"] != 1161 or wpt["supported"] != 3 or wpt["pending"] != 703 or \
            wpt["excluded"] != 455 or wpt["inventory_fnv1a"] != "0x2506EDD8" or \
            wpt["full_suite_pass_claimed"] or len(wpt["executed"]) != 2:
        fail("CSS3 borders WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or \
            len(inventory.splitlines()) != 1166:
        fail("CSS3 borders WPT inventory identity mismatch")
    acceptance = evidence["acceptance"]
    if acceptance["case"] != "001240_css3_visual_acceptance" or acceptance["sections"] != 28 or \
            acceptance["package_bytes"] != 3200 or acceptance["package_fnv1a"] != "0x0A6CAC92" or \
            acceptance["rgba_fnv1a"] != "0x016FB9C5" or acceptance["color_records"] != 10 or \
            acceptance["background_records"] != 2 or acceptance["radius_records"] != 1 or \
            acceptance["shadow_records"] != 1 or acceptance["commands"] != 5 or \
            acceptance["batches"] != 5 or acceptance["draw_calls"] != 5 or \
            acceptance["feature_bits"] != 28672 or acceptance["status"] != "PASS":
        fail("CSS3 visual acceptance evidence mismatch")
    browser = evidence["browser_comparisons"]
    if browser["documents"] != 1 or browser["author_exact"] != 8 or browser["geometry_exact"] != 8 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["raster_pixel_deltas"] != 5409 or not browser["from_surface"] or \
            browser["browser_pixel_identity_claimed"]:
        fail("CSS3 borders Brave comparison mismatch")
    scope = evidence["scope"]
    for key in ("elliptical_percentage_radii", "radius_scaling", "solid_rounded_borders",
                "outer_inner_multiple_shadows", "signed_offsets_currentcolor",
                "linear_blur_coverage_profile", "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS3 borders implemented-scope mismatch: " + key)
    for key in ("d3d11_procedural_effects_supported", "complete_css_backgrounds_borders3_claimed",
                "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 borders scope exceeds implemented behavior: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS3 borders input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_borders_smoke", "athena_css3_borders_disabled_smoke",
                   "athena_css3_borders_upstream_smoke", "athena_css3_visual_acceptance_smoke",
                   "athena_css3_borders_corpus", "athena_implementation_border3_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 borders CTest registration is incomplete: " + target)


def validate_font3():
    case = "001241_css3_fonts"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "fonts-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 95), ("font_section", 91),
            ("feature_section", 92), ("font_record_bytes", 16), ("feature_record_bytes", 12),
            ("font_records", 9), ("feature_records", 10), ("pair_runs", 27), ("sections", 26),
            ("commands", 45), ("batches", 1), ("draw_calls", 1), ("negative_manifests", 2),
            ("wpt_total", 2539), ("wpt_supported", 1), ("wpt_pending", 637),
            ("wpt_excluded", 1901), ("wpt_executed", 1), ("author_exact", 9),
            ("geometry_exact", 9), ("documented_deltas", 1), ("raster_pixel_deltas", 13185),
            ("differences", 0), ("package_bytes", 8640), ("upstream_package_bytes", 5248),
            ("complete_css_fonts3", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 fonts manifest mismatch: " + key)
    identities = {
        "package_fnv1a": "0xF66DB2B3", "rgba_fnv1a": "0xCEB9E8C5",
        "upstream_package_fnv1a": "0x2E06F6D9", "upstream_rgba_fnv1a": "0x82729985",
        "wpt_inventory_fnv1a": "0x76C84B3C"}
    if fields["profile"] != "CSS_FONTS_3" or fields["status"] != "PASS" or \
            fields["wpt_tree"] != "e2af7218fa8d475c9aad6dcc7f7f95175eff7a06":
        fail("CSS3 fonts profile/status/WPT identity mismatch")
    for key, expected in identities.items():
        if fields[key] != expected:
            fail("CSS3 fonts identity mismatch: " + key)
    for path, content in generate_font3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 fonts reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "fonts-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["feature_id"] != 95 or \
            supported["font_section"] != 91 or supported["feature_section"] != 92 or \
            supported["font_records"] != 9 or supported["feature_records"] != 10 or \
            supported["pair_runs"] != 27 or supported["commands"] != 45 or \
            supported["batches"] != 1 or supported["draw_calls"] != 1 or \
            supported["negative_manifests"] != 2 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS3 fonts comparison inventory mismatch")
    binary = (directory / "fonts-v1.athb").read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS3 fonts package identity mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "e2af7218fa8d475c9aad6dcc7f7f95175eff7a06" or \
            wpt["total_files"] != 2539 or wpt["supported"] != 1 or wpt["pending"] != 637 or \
            wpt["excluded"] != 1901 or wpt["inventory_fnv1a"] != "0x76C84B3C" or \
            wpt["full_suite_pass_claimed"] or len(wpt["executed"]) != 1:
        fail("CSS3 fonts WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or len(inventory.splitlines()) != 2544:
        fail("CSS3 fonts WPT inventory identity mismatch")
    upstream = wpt["executed"][0]
    if upstream["path"] != "font-kerning-01.html" or upstream["sections"] != 27 or \
            upstream["commands"] != 22 or upstream["batches"] != 2 or \
            upstream["package_fnv1a"] != "0x2E06F6D9" or upstream["rgba_fnv1a"] != "0x82729985":
        fail("CSS3 fonts upstream evidence mismatch")
    browser = evidence["browser_comparisons"]
    if browser["documents"] != 1 or browser["author_exact"] != 9 or browser["geometry_exact"] != 9 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["raster_pixel_deltas"] != 13185 or not browser["from_surface"] or \
            browser["browser_pixel_identity_claimed"] or browser["documented_deltas"] != [
                "initial-synthesis-small-caps"]:
        fail("CSS3 fonts Brave comparison mismatch")
    scope = evidence["scope"]
    for key in ("packed_feature_map", "last_duplicate_wins", "deterministic_pair_kerning",
                "synthetic_bold_oblique", "conditional_supports", "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS3 fonts implemented-scope mismatch: " + key)
    for key in ("arbitrary_font_formats", "complete_css_fonts3_claimed",
                "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 fonts scope exceeds implemented behavior: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS3 fonts input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_fonts_smoke", "athena_css3_fonts_disabled_smoke",
                   "athena_css3_fonts_upstream_smoke", "athena_css3_fonts_corpus",
                   "athena_implementation_font3_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 fonts CTest registration is incomplete: " + target)


def validate_text3():
    case = "001242_css3_text"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "text-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 96), ("text_section", 93),
            ("break_section", 94), ("text_record_bytes", 16), ("break_record_bytes", 8),
            ("text_records", 17), ("break_records", 9), ("sections", 26),
            ("commands", 46), ("batches", 1), ("draw_calls", 1), ("negative_manifests", 2),
            ("wpt_total", 3236), ("wpt_supported", 3), ("wpt_pending", 2039),
            ("wpt_excluded", 1194), ("wpt_executed", 3), ("computed_exact", 17),
            ("geometry_exact", 3), ("geometry_deltas", 14), ("tab_stop_exact", 2),
            ("tab_stop_deltas", 4), ("raster_pixel_deltas", 32973), ("differences", 0),
            ("package_bytes", 12160), ("complete_css_text3", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 text manifest mismatch: " + key)
    identities = {
        "package_fnv1a": "0x909ABA78", "rgba_fnv1a": "0xD025DBE5",
        "upstream_tab_package_fnv1a": "0x9ACAC6FC",
        "upstream_nowrap_package_fnv1a": "0xB77E5256",
        "upstream_inline_package_fnv1a": "0x6BE681CB",
        "wpt_inventory_fnv1a": "0xEA56EBF0"}
    if fields["profile"] != "CSS_TEXT_3" or fields["status"] != "PASS" or \
            fields["wpt_tree"] != "098812c1928522272ee644e30dbcb3a2684c8544":
        fail("CSS3 text profile/status/WPT identity mismatch")
    for key, expected in identities.items():
        if fields[key] != expected:
            fail("CSS3 text identity mismatch: " + key)
    for path, content in generate_text3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 text reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "text-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["feature_id"] != 96 or \
            supported["text_section"] != 93 or supported["break_section"] != 94 or \
            supported["text_records"] != 17 or supported["break_records"] != 9 or \
            supported["commands"] != 46 or supported["batches"] != 1 or supported["draw_calls"] != 1 or \
            supported["negative_manifests"] != 2 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS3 text comparison inventory mismatch")
    binary = (directory / "text-v1.athb").read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS3 text package identity mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "098812c1928522272ee644e30dbcb3a2684c8544" or \
            wpt["total_files"] != 3236 or wpt["supported"] != 3 or wpt["pending"] != 2039 or \
            wpt["excluded"] != 1194 or wpt["inventory_fnv1a"] != "0xEA56EBF0" or \
            wpt["full_suite_pass_claimed"] or len(wpt["executed"]) != 3:
        fail("CSS3 text WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or \
            len(inventory.splitlines()) != 3241:
        fail("CSS3 text WPT inventory identity mismatch")
    expected_upstream = (
        ("tab-size/tab-size-integer-001.html", 28, 76, 5, "0x9ACAC6FC"),
        ("overflow-wrap/overflow-wrap-002.html", 26, 37, 1, "0xB77E5256"),
        ("word-break/word-break-break-all-inline-001.html", 26, 20, 1, "0x6BE681CB"))
    for actual, expected in zip(wpt["executed"], expected_upstream):
        if (actual["path"], actual["sections"], actual["commands"], actual["batches"],
                actual["package_fnv1a"], actual["status"]) != expected + ("PASS",):
            fail("CSS3 text upstream evidence mismatch")
    browser = evidence["browser_comparisons"]
    if browser["documents"] != 1 or browser["computed_exact"] != 17 or browser["geometry_exact"] != 3 or \
            browser["geometry_deltas"] != 14 or browser["tab_stop_exact"] != 2 or \
            browser["tab_stop_deltas"] != 4 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["raster_pixel_deltas"] != 32973 or not browser["from_surface"] or \
            browser["browser_pixel_identity_claimed"]:
        fail("CSS3 text Brave comparison mismatch")
    scope = evidence["scope"]
    for key in ("word_wrap_alias", "css_wide_inheritance", "bounded_latin_words",
                "emergency_glyph_wrap", "nearest_block_inline_wrap", "numeric_absolute_zero_tabs",
                "forced_and_soft_breaks_distinct", "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS3 text implemented-scope mismatch: " + key)
    for key in ("complete_uax14", "full_grapheme_cluster_shaping", "min_content_intrinsic_sizing",
                "complete_css_text3_claimed", "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 text scope exceeds implemented behavior: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS3 text input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_text_smoke", "athena_css3_text_disabled_smoke",
                   "athena_css3_text_upstream_smoke", "athena_css3_text_corpus",
                   "athena_implementation_text3_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 text CTest registration is incomplete: " + target)


def validate_decor3():
    case = "001243_css3_text_decor"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "decor-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 97), ("decoration_section", 95),
            ("emphasis_section", 96), ("shadow_section", 66), ("record_bytes", 16),
            ("decoration_records", 20), ("emphasis_records", 20), ("shadow_records", 18),
            ("sections", 28), ("commands", 261), ("batches", 76), ("draw_calls", 76),
            ("negative_manifests", 2), ("wpt_total", 747), ("wpt_supported", 4),
            ("wpt_pending", 481), ("wpt_excluded", 262), ("wpt_executed", 4),
            ("computed_exact", 20), ("geometry_exact", 0), ("geometry_deltas", 20),
            ("raster_pixel_deltas", 14506), ("differences", 0), ("package_bytes", 19520),
            ("complete_css_text_decor3", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 text decoration manifest mismatch: " + key)
    identities = {
        "package_fnv1a": "0x23C2DE9D", "rgba_fnv1a": "0x8F27A3B3",
        "upstream_color_package_fnv1a": "0x3FEE850F",
        "upstream_multiple_package_fnv1a": "0x0F886301",
        "upstream_emphasis_package_fnv1a": "0x6E9B1D87",
        "upstream_shadow_package_fnv1a": "0xCD9B8605",
        "wpt_inventory_fnv1a": "0x32198BB3"}
    if fields["profile"] != "CSS_TEXT_DECOR_3" or fields["status"] != "PASS" or \
            fields["wpt_tree"] != "0f12b2aaf19e3bb9bf265f697b5991c31c858259":
        fail("CSS3 text decoration profile/status/WPT identity mismatch")
    for key, expected in identities.items():
        if fields[key] != expected:
            fail("CSS3 text decoration identity mismatch: " + key)
    for path, content in generate_decor3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 text decoration reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "decor-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["feature_id"] != 97 or \
            supported["decoration_section"] != 95 or supported["emphasis_section"] != 96 or \
            supported["shadow_section"] != 66 or supported["decoration_records"] != 20 or \
            supported["emphasis_records"] != 20 or supported["shadow_records"] != 18 or \
            supported["commands"] != 261 or supported["batches"] != 76 or supported["draw_calls"] != 76 or \
            supported["negative_manifests"] != 2 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS3 text decoration comparison inventory mismatch")
    binary = (directory / "decor-v1.athb").read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS3 text decoration package identity mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "0f12b2aaf19e3bb9bf265f697b5991c31c858259" or \
            wpt["total_files"] != 747 or wpt["supported"] != 4 or wpt["pending"] != 481 or \
            wpt["excluded"] != 262 or wpt["inventory_fnv1a"] != "0x32198BB3" or \
            wpt["full_suite_pass_claimed"] or len(wpt["executed"]) != 4:
        fail("CSS3 text decoration WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or \
            len(inventory.splitlines()) != 752:
        fail("CSS3 text decoration WPT inventory identity mismatch")
    expected_upstream = (
        ("text-decoration-color.html", 26, 231, 163, "0x3FEE850F"),
        ("text-decoration-style-multiple.html", 30, 71, 4, "0x0F886301"),
        ("text-emphasis-style-001.html", 28, 27, 1, "0x6E9B1D87"),
        ("text-shadow/basic.html", 32, 2, 1, "0xCD9B8605"))
    for actual, expected in zip(wpt["executed"], expected_upstream):
        if (actual["path"], actual["sections"], actual["commands"], actual["batches"],
                actual["package_fnv1a"], actual["status"]) != expected + ("PASS",):
            fail("CSS3 text decoration upstream evidence mismatch")
    browser = evidence["browser_comparisons"]
    if browser["documents"] != 1 or browser["computed_exact"] != 20 or browser["geometry_exact"] != 0 or \
            browser["geometry_deltas"] != 20 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or \
            browser["raster_pixel_deltas"] != 14506 or not browser["from_surface"] or \
            browser["browser_pixel_identity_claimed"]:
        fail("CSS3 text decoration Brave comparison mismatch")
    scope = evidence["scope"]
    for key in ("line_style_color", "underline_position", "standard_emphasis_shapes",
                "emphasis_position_color", "shared_css2_shadow_records", "unset_noninherited_initial",
                "ascii_string_computed_only", "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS3 text decoration implemented-scope mismatch: " + key)
    for key in ("full_vertical_writing_modes", "arbitrary_font_decoration_metrics",
                "full_grapheme_emphasis_strings", "complete_css_text_decor3_claimed",
                "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 text decoration scope exceeds implemented behavior: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS3 text decoration input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_text_decor_smoke", "athena_css3_text_decor_disabled_smoke",
                   "athena_css3_text_decor_upstream_smoke", "athena_css3_text_decor_corpus",
                   "athena_implementation_textdecor3_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 text decoration CTest registration is incomplete: " + target)


def validate_box3():
    case = "001244_css3_box"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "box-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 98), ("section", 97), ("record_bytes", 20),
            ("records", 41), ("sections", 25), ("commands", 62), ("batches", 42), ("draw_calls", 42),
            ("negative_manifests", 2), ("wpt_total", 106), ("wpt_supported", 2),
            ("wpt_pending", 30), ("wpt_excluded", 74), ("wpt_executed", 2),
            ("computed_exact", 156), ("computed_deltas", 18), ("auto_side_comparisons", 2),
            ("geometry_exact", 1), ("geometry_deltas", 21), ("raster_pixel_deltas", 287971),
            ("differences", 0), ("package_bytes", 14976), ("complete_css_box3", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 box manifest mismatch: " + key)
    identities = {
        "package_fnv1a": "0x1341D44F", "rgba_fnv1a": "0x932FA245",
        "upstream_margin_package_fnv1a": "0x045E9337",
        "upstream_padding_package_fnv1a": "0x7F8C13D6",
        "wpt_inventory_fnv1a": "0x147F3B7D"}
    if fields["profile"] != "CSS_BOX_3" or fields["status"] != "PASS" or \
            fields["wpt_tree"] != "3bffb11377cb204c5ffc5cdd7c071459bbb09422":
        fail("CSS3 box profile/status/WPT identity mismatch")
    for key, expected in identities.items():
        if fields[key] != expected:
            fail("CSS3 box identity mismatch: " + key)
    for path, content in generate_box3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 box reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "box-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["feature_id"] != 98 or \
            supported["section"] != 97 or supported["record_bytes"] != 20 or supported["records"] != 41 or \
            supported["commands"] != 62 or supported["batches"] != 42 or supported["draw_calls"] != 42 or \
            supported["negative_manifests"] != 2 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS3 box comparison inventory mismatch")
    binary = (directory / "box-v1.athb").read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS3 box package identity mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "3bffb11377cb204c5ffc5cdd7c071459bbb09422" or \
            wpt["total_files"] != 106 or wpt["supported"] != 2 or wpt["pending"] != 30 or \
            wpt["excluded"] != 74 or wpt["inventory_fnv1a"] != "0x147F3B7D" or \
            wpt["full_suite_pass_claimed"] or len(wpt["executed"]) != 2:
        fail("CSS3 box WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or \
            len(inventory.splitlines()) != 111:
        fail("CSS3 box WPT inventory identity mismatch")
    for actual, vectors, expected_hash in zip(wpt["executed"], (8, 13),
            ("0x045E9337", "0x7F8C13D6")):
        if actual["vectors"] != vectors or actual["package_fnv1a"] != expected_hash or \
                actual["declaration_expansion"] != "static-html-css-no-js-execution":
            fail("CSS3 box upstream evidence mismatch")
    browser = evidence["browser_comparisons"]
    if browser["computed_exact"] != 156 or browser["computed_deltas"] != 18 or \
            browser["auto_side_comparisons"] != 2 or browser["geometry_exact"] != 1 or \
            browser["geometry_deltas"] != 21 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x1000" or browser["dpr"] != 1 or \
            browser["raster_pixel_deltas"] != 287971 or not browser["from_surface"] or \
            browser["browser_pixel_identity_claimed"]:
        fail("CSS3 box Brave comparison mismatch")
    scope = evidence["scope"]
    for key in ("physical_margin_padding", "mixed_length_percentage_calc",
                "containing_width_percentages", "nonnegative_used_padding", "css_wide_keywords",
                "transactional_shorthands", "single_component_longhands", "q4_fixed_point_components",
                "auto_distribution_lookup_is_unresolved", "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS3 box implemented-scope mismatch: " + key)
    for key in ("full_margin_collapsing", "font_specific_ex_metrics", "complete_fragmentation",
                "complete_css_box3_claimed", "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 box scope exceeds implemented behavior: " + key)
    if evidence["validation"]["wpt_javascript_harness_executed"]:
        fail("CSS3 box JavaScript harness was not executed and must remain explicit")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS3 box input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_box_smoke", "athena_css3_box_disabled_smoke",
                   "athena_css3_box_upstream_smoke", "athena_css3_box_corpus",
                   "athena_implementation_box3_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 box CTest registration is incomplete: " + target)


def validate_sizing3():
    case = "001245_css3_sizing"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "sizing-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 99), ("section", 98), ("record_bytes", 30),
            ("records", 32), ("sections", 26), ("commands", 53), ("batches", 44), ("draw_calls", 44),
            ("negative_manifests", 2), ("wpt_total", 1044), ("wpt_supported", 2),
            ("wpt_pending", 831), ("wpt_excluded", 211), ("wpt_executed", 2),
            ("box_sizing_exact", 17), ("geometry_exact", 17), ("geometry_deltas", 0),
            ("raster_pixel_deltas", 9136), ("differences", 0), ("package_bytes", 13376),
            ("reference_rgba_deltas", 0), ("complete_css_sizing3", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 sizing manifest mismatch: " + key)
    identities = {
        "package_fnv1a": "0x19921134", "rgba_fnv1a": "0x71F011A5",
        "upstream_border_package_fnv1a": "0xD6F564F2",
        "upstream_content_package_fnv1a": "0x8D996370",
        "reference_border_package_fnv1a": "0x9786F288",
        "reference_content_package_fnv1a": "0x8B0ADF99",
        "wpt_inventory_fnv1a": "0xC5469F6E"}
    if fields["profile"] != "CSS_SIZING_3" or fields["status"] != "PASS" or \
            fields["wpt_tree"] != "08c07806c0c8d25afb741e4a9bc9a24670e9a86d":
        fail("CSS3 sizing profile/status/WPT identity mismatch")
    for key, expected in identities.items():
        if fields[key] != expected:
            fail("CSS3 sizing identity mismatch: " + key)
    for path, content in generate_sizing3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 sizing reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "sizing-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["feature_id"] != 99 or \
            supported["section"] != 98 or supported["record_bytes"] != 30 or supported["records"] != 32 or \
            supported["commands"] != 53 or supported["batches"] != 44 or supported["draw_calls"] != 44 or \
            supported["negative_manifests"] != 2 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS3 sizing comparison inventory mismatch")
    binary = (directory / "sizing-v1.athb").read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS3 sizing package identity mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "08c07806c0c8d25afb741e4a9bc9a24670e9a86d" or \
            wpt["total_files"] != 1044 or wpt["supported"] != 2 or wpt["pending"] != 831 or \
            wpt["excluded"] != 211 or wpt["inventory_fnv1a"] != "0xC5469F6E" or \
            wpt["full_suite_pass_claimed"] or len(wpt["executed"]) != 2:
        fail("CSS3 sizing WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or \
            len(inventory.splitlines()) != 1049:
        fail("CSS3 sizing WPT inventory identity mismatch")
    expected_upstream = ((28, 45, 9, "0xD6F564F2"), (28, 43, 7, "0x8D996370"))
    for actual, expected in zip(wpt["executed"], expected_upstream):
        if (actual["sections"], actual["commands"], actual["batches"], actual["package_fnv1a"],
                actual["status"]) != expected + ("PASS",):
            fail("CSS3 sizing upstream evidence mismatch")
    for actual, expected in zip(supported["reference_packages"], ("0x9786F288", "0x8B0ADF99")):
        if actual["package_fnv1a"] != expected or actual["rgba_deltas"] != 0:
            fail("CSS3 sizing reference package/raster mismatch")
    browser = evidence["browser_comparisons"]
    if browser["box_sizing_exact"] != 17 or browser["geometry_exact"] != 17 or \
            browser["geometry_deltas"] != 0 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x1000" or browser["dpr"] != 1 or \
            browser["raster_pixel_deltas"] != 9136 or not browser["from_surface"] or \
            browser["browser_pixel_identity_claimed"]:
        fail("CSS3 sizing Brave comparison mismatch")
    scope = evidence["scope"]
    for key in ("physical_width_height_min_max", "box_sizing_content_border",
                "mixed_length_percentage_calc", "min_over_max_clamp", "content_floor_at_zero",
                "auto_fallback_bounded", "css_wide_keywords", "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS3 sizing implemented-scope mismatch: " + key)
    for key in ("complete_intrinsic_sizing", "logical_sizing", "aspect_ratio", "complete_fragmentation",
                "complete_css_sizing3_claimed", "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 sizing scope exceeds implemented behavior: " + key)
    if not evidence["validation"]["upstream_reference_rgba_zero_diff"]:
        fail("CSS3 sizing upstream reference raster is not zero-diff")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS3 sizing input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_sizing_smoke", "athena_css3_sizing_disabled_smoke",
                   "athena_css3_sizing_upstream_smoke", "athena_css3_sizing_corpus",
                   "athena_implementation_sizing3_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 sizing CTest registration is incomplete: " + target)


def validate_display3():
    directory = ROOT / "tests/cases/001246_css3_display/golden"
    fields = golden_fields(directory, "display-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 100), ("section", 99), ("record_bytes", 12),
            ("records", 61), ("sections", 27), ("commands", 82), ("batches", 80), ("draw_calls", 80),
            ("negative_manifests", 2), ("wpt_total", 444), ("wpt_supported", 1),
            ("wpt_pending", 144), ("wpt_excluded", 299), ("wpt_executed", 1),
            ("display_exact", 50), ("display_context_deltas", 4), ("visibility_exact", 54),
            ("order_exact", 52), ("order_range_deltas", 2), ("raster_pixel_deltas", 133251),
            ("differences", 0), ("package_bytes", 23744), ("reference_rgba_deltas", 0),
            ("complete_css_display3", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 display manifest mismatch: " + key)
    identities = {"package_fnv1a": "0x6FB2B23F", "rgba_fnv1a": "0xC72996A5",
        "upstream_package_fnv1a": "0xECAD2386", "reference_package_fnv1a": "0xE3152391",
        "wpt_inventory_fnv1a": "0xEE20F81A"}
    if fields["profile"] != "CSS_DISPLAY_3" or fields["status"] != "PASS" or \
            fields["wpt_tree"] != "b3cab4e234da2228154a3c8ae3b0c124f4547d11":
        fail("CSS3 display profile/status/WPT identity mismatch")
    for key, expected in identities.items():
        if fields[key] != expected:
            fail("CSS3 display identity mismatch: " + key)
    for path, content in generate_display3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 display reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "display-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["feature_id"] != 100 or \
            supported["section"] != 99 or supported["record_bytes"] != 12 or supported["records"] != 61 or \
            supported["commands"] != 82 or supported["batches"] != 80 or supported["draw_calls"] != 80 or \
            supported["negative_manifests"] != 2 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS3 display comparison inventory mismatch")
    binary = (directory / "display-v1.athb").read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS3 display package identity mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "b3cab4e234da2228154a3c8ae3b0c124f4547d11" or \
            wpt["total_files"] != 444 or wpt["supported"] != 1 or wpt["pending"] != 144 or \
            wpt["excluded"] != 299 or wpt["inventory_fnv1a"] != "0xEE20F81A" or \
            wpt["full_suite_pass_claimed"] or len(wpt["executed"]) != 1:
        fail("CSS3 display WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or \
            len(inventory.splitlines()) != 449:
        fail("CSS3 display WPT inventory identity mismatch")
    actual = wpt["executed"][0]
    if actual["sections"] != 27 or actual["commands"] != 23 or actual["batches"] != 1 or \
            actual["records"] != 15 or actual["package_fnv1a"] != "0xECAD2386" or \
            actual["reference_package_fnv1a"] != "0xE3152391" or actual["rgba_deltas"] != 0 or \
            actual["status"] != "PASS":
        fail("CSS3 display upstream/reference evidence mismatch")
    browser = evidence["browser_comparisons"]
    if browser["display_exact"] != 50 or browser["display_context_deltas"] != 4 or \
            browser["visibility_exact"] != 54 or browser["order_exact"] != 52 or \
            browser["order_range_deltas"] != 2 or browser["zero_box_geometry_exact"] != 2 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x1600" or browser["dpr"] != 1 or \
            browser["raster_pixel_deltas"] != 133251 or not browser["from_surface"] or \
            browser["browser_pixel_identity_claimed"]:
        fail("CSS3 display Brave comparison mismatch")
    scope = evidence["scope"]
    for key in ("outer_inner_list_item", "legacy_keywords", "internal_display_records",
                "none_subtree_suppression", "contents_principal_box_suppression",
                "inherited_visibility", "signed_order_computed", "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS3 display implemented-scope mismatch: " + key)
    for key in ("order_layout", "flex_grid_layout", "run_in_layout", "ruby_layout",
                "contextual_internal_blockification", "complete_css_display3_claimed",
                "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 display scope exceeds implemented behavior: " + key)
    if not evidence["validation"]["upstream_reference_rgba_zero_diff"]:
        fail("CSS3 display upstream reference raster is not zero-diff")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS3 display input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_display_smoke", "athena_css3_display_disabled_smoke",
                   "athena_css3_display_upstream_smoke", "athena_css3_display_corpus",
                   "athena_implementation_display3_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 display CTest registration is incomplete: " + target)


def validate_inline3():
    directory = ROOT / "tests/cases/001247_css3_inline/golden"
    fields = golden_fields(directory, "inline-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 101), ("section", 100), ("record_bytes", 16),
            ("records", 36), ("sections", 26), ("commands", 37), ("batches", 1), ("draw_calls", 1),
            ("negative_manifests", 2), ("pixel_package_bytes", 6656), ("pixel_sections", 27),
            ("pixel_records", 15), ("pixel_commands", 17), ("pixel_batches", 14),
            ("wpt_total", 487), ("wpt_supported", 2), ("wpt_pending", 210), ("wpt_excluded", 275),
            ("wpt_executed", 2), ("line_height_exact", 12), ("baseline_source_exact", 4),
            ("initial_letter_exact", 10), ("trim_exact", 4), ("raster_differing_pixels", 90),
            ("raster_total_pixels", 307200), ("raster_threshold_per_mille", 1),
            ("raster_threshold_pass", 1), ("package_bytes", 14592), ("reference_rgba_deltas", 0),
            ("complete_css_inline3", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 inline manifest mismatch: " + key)
    if abs(float(fields["raster_ratio_per_mille"]) - 0.292969) > 0.000001:
        fail("CSS3 inline pixel ratio mismatch")
    identities = {"package_fnv1a": "0xE1F5BF8F", "rgba_fnv1a": "0x6AD2C3C5",
        "pixel_package_fnv1a": "0xBFC7A4F9", "pixel_rgba_fnv1a": "0xA726AEC5",
        "upstream_baseline_package_fnv1a": "0x192FF511",
        "reference_baseline_package_fnv1a": "0xF3520D86",
        "upstream_br_package_fnv1a": "0xB098A4C8", "reference_br_package_fnv1a": "0x0F3645D4",
        "wpt_inventory_fnv1a": "0x676C1995"}
    if fields["profile"] != "CSS_INLINE_3" or fields["status"] != "PASS" or \
            fields["wpt_tree"] != "1fa7be9a63c5565dedda68e99c9c93db63b2ef02":
        fail("CSS3 inline profile/status/WPT identity mismatch")
    for key, expected in identities.items():
        if fields[key] != expected:
            fail("CSS3 inline identity mismatch: " + key)
    for path, content in generate_inline3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 inline reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "inline-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["feature_id"] != 101 or \
            supported["section"] != 100 or supported["record_bytes"] != 16 or supported["records"] != 36 or \
            supported["commands"] != 37 or supported["batches"] != 1 or supported["draw_calls"] != 1 or \
            supported["negative_manifests"] != 2 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS3 inline comparison inventory mismatch")
    binary = (directory / "inline-v1.athb").read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS3 inline package identity mismatch")
    pixel = supported["pixel"]
    if pixel["package_bytes"] != 6656 or pixel["sections"] != 27 or pixel["commands"] != 17 or \
            pixel["batches"] != 14 or pixel["package_fnv1a"] != "0xBFC7A4F9" or \
            pixel["rgba_fnv1a"] != "0xA726AEC5":
        fail("CSS3 inline pixel package mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "1fa7be9a63c5565dedda68e99c9c93db63b2ef02" or \
            wpt["total_files"] != 487 or wpt["supported"] != 2 or wpt["pending"] != 210 or \
            wpt["excluded"] != 275 or wpt["inventory_fnv1a"] != "0x676C1995" or \
            wpt["full_suite_pass_claimed"] or len(wpt["executed"]) != 2:
        fail("CSS3 inline WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or \
            len(inventory.splitlines()) != 492:
        fail("CSS3 inline WPT inventory identity mismatch")
    expected_upstream = ((27, 2, 2, 5, "0x192FF511", "0xF3520D86"),
                         (26, 4, 1, 7, "0xB098A4C8", "0x0F3645D4"))
    for actual, expected in zip(wpt["executed"], expected_upstream):
        if (actual["sections"], actual["commands"], actual["batches"], actual["records"],
                actual["package_fnv1a"], actual["reference_package_fnv1a"]) != expected or \
                actual["rgba_deltas"] != 0 or actual["status"] != "PASS":
            fail("CSS3 inline upstream/reference evidence mismatch")
    computed = evidence["browser_comparisons"]["computed"]
    if computed["line_height_exact"] != 12 or computed["baseline_source_exact"] != 4 or \
            computed["initial_letter_exact"] != 10 or computed["trim_exact"] != 4 or \
            computed["inherited_text_edge_exact"] != 3 or computed["vertical_shorthand_deltas"] != 4 or \
            computed["text_box_shorthand_deltas"] != 2 or not computed["unsupported_line_fit_edge"] or \
            not computed["unsupported_inline_sizing"] or not computed["unsupported_initial_letter_align"] or \
            computed["browser_version"] != "Brave Browser 159.1.101.68" or computed["viewport"] != "640x1000":
        fail("CSS3 inline computed Brave comparison mismatch")
    browser = evidence["browser_comparisons"]["pixel"]
    if browser["differing_pixels"] != 90 or browser["total_pixels"] != 307200 or \
            browser["threshold"] != 0.001 or not browser["threshold_pass"] or \
            browser["differing_pixels"] * 1000 > browser["total_pixels"] or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x480" or browser["dpr"] != 1 or not browser["from_surface"]:
        fail("CSS3 inline per-pixel gate mismatch")
    scope = evidence["scope"]
    for key in ("line_height_forms", "line_fit_text_box_records", "text_trim_inline_edges",
                "baseline_shift", "bounded_initial_letter_runs", "inline_sizing_stretch_record",
                "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS3 inline implemented-scope mismatch: " + key)
    for key in ("initial_letter_full_float", "multi_line_baseline_selection",
                "inline_sizing_browser_support", "cap_ex_browser_support",
                "complete_css_inline3_claimed", "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 inline scope exceeds implemented behavior: " + key)
    if not evidence["validation"]["upstream_reference_rgba_zero_diff"] or \
            not evidence["validation"]["browser_pixel_threshold_pass"]:
        fail("CSS3 inline upstream or browser pixel acceptance is not satisfied")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS3 inline input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_inline_smoke", "athena_css3_inline_disabled_smoke",
                   "athena_css3_inline_upstream_smoke", "athena_css3_inline_pixel_smoke",
                   "athena_css3_inline_corpus", "athena_implementation_inline3_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 inline CTest registration is incomplete: " + target)


def validate_position3():
    directory = ROOT / "tests/cases/001248_css3_position/golden"
    fields = golden_fields(directory, "position-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 102), ("section", 101), ("record_bytes", 28),
            ("records", 17), ("sections", 27), ("commands", 26), ("batches", 26), ("draw_calls", 26),
            ("negative_manifests", 2), ("pixel_package_bytes", 8768), ("pixel_sections", 27),
            ("pixel_records", 17), ("pixel_commands", 26), ("pixel_batches", 26),
            ("wpt_total", 548), ("wpt_supported", 1), ("wpt_pending", 305), ("wpt_excluded", 242),
            ("wpt_executed", 1), ("position_exact", 10), ("z_index_exact", 6), ("inset_exact", 11),
            ("geometry_exact", 14), ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_per_mille", 1),
            ("raster_threshold_pass", 1), ("package_bytes", 8704), ("reference_rgba_deltas", 0),
            ("complete_css_position3", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 position manifest mismatch: " + key)
    if float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("CSS3 position pixel ratio mismatch")
    identities = {"package_fnv1a": "0xEC4C8825", "rgba_fnv1a": "0x9A04F29D",
        "pixel_package_fnv1a": "0x7F3CEA7A", "pixel_rgba_fnv1a": "0x752F1D9D",
        "upstream_package_fnv1a": "0x89C4F7DA", "reference_package_fnv1a": "0x5EBD1C1D",
        "wpt_inventory_fnv1a": "0x3FB36351"}
    if fields["profile"] != "CSS_POSITION_3" or fields["status"] != "PASS" or \
            fields["wpt_tree"] != "ff2aa42ba44743473ecbb991fc353ccb0f34aadd":
        fail("CSS3 position profile/status/WPT identity mismatch")
    for key, expected in identities.items():
        if fields[key] != expected:
            fail("CSS3 position identity mismatch: " + key)
    for path, content in generate_position3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 position reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "position-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["feature_id"] != 102 or \
            supported["section"] != 101 or supported["record_bytes"] != 28 or supported["records"] != 17 or \
            supported["commands"] != 26 or supported["batches"] != 26 or supported["draw_calls"] != 26 or \
            supported["negative_manifests"] != 2 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS3 position comparison inventory mismatch")
    binary = (directory / "position-v1.athb").read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS3 position package identity mismatch")
    pixel = supported["pixel"]
    if pixel["package_bytes"] != 8768 or pixel["sections"] != 27 or pixel["commands"] != 26 or \
            pixel["batches"] != 26 or pixel["package_fnv1a"] != "0x7F3CEA7A" or \
            pixel["rgba_fnv1a"] != "0x752F1D9D":
        fail("CSS3 position pixel package mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "ff2aa42ba44743473ecbb991fc353ccb0f34aadd" or \
            wpt["total_files"] != 548 or wpt["supported"] != 1 or wpt["pending"] != 305 or \
            wpt["excluded"] != 242 or wpt["inventory_fnv1a"] != "0x3FB36351" or \
            wpt["full_suite_pass_claimed"] or len(wpt["executed"]) != 1:
        fail("CSS3 position WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or len(inventory.splitlines()) != 553:
        fail("CSS3 position WPT inventory identity mismatch")
    actual = wpt["executed"][0]
    if actual["path"] != "position-relative-inline-multiple-lines-001.html" or \
            (actual["sections"], actual["commands"], actual["batches"], actual["records"]) != (31, 31, 7, 13) or \
            actual["package_fnv1a"] != "0x89C4F7DA" or actual["reference_package_fnv1a"] != "0x5EBD1C1D" or \
            actual["rgba_deltas"] != 0 or actual["status"] != "PASS":
        fail("CSS3 position upstream/reference evidence mismatch")
    computed = evidence["browser_comparisons"]["computed"]
    if computed["position_exact"] != 10 or computed["z_index_exact"] != 6 or \
            computed["bounded_z_index_suppressions"] != 1 or computed["inset_exact"] != 11 or \
            computed["geometry_exact"] != 14 or computed["browser_version"] != "Brave Browser 159.1.101.68" or \
            computed["viewport"] != "640x480" or computed["dpr"] != 1:
        fail("CSS3 position computed Brave comparison mismatch")
    browser = evidence["browser_comparisons"]["pixel"]
    if browser["differing_pixels"] != 0 or browser["total_pixels"] != 307200 or \
            browser["max_channel_delta"] != 0 or browser["channel_deltas"] != 0 or \
            browser["threshold"] != 0.001 or not browser["threshold_pass"] or \
            browser["differing_pixels"] * 1000 > browser["total_pixels"] or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x480" or \
            browser["dpr"] != 1 or not browser["from_surface"]:
        fail("CSS3 position per-pixel gate mismatch")
    browser_png = (directory / "browser-position-pixel.png").read_bytes()
    if browser["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS3 position Brave PNG identity mismatch")
    scope = evidence["scope"]
    for key in ("position_modes", "physical_inset_shorthands", "mixed_length_percentage",
                "containing_nodes", "sticky_static_and_scroll_clamps", "z_index_stacking",
                "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS3 position implemented-scope mismatch: " + key)
    for key in ("dynamic_scroll_manager", "full_sticky_containment", "full_inline_fragmentation",
                "complete_css_position3_claimed", "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 position scope exceeds implemented behavior: " + key)
    if not evidence["validation"]["upstream_reference_rgba_zero_diff"] or \
            not evidence["validation"]["browser_pixel_threshold_pass"]:
        fail("CSS3 position upstream or browser pixel acceptance is not satisfied")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS3 position input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_position_smoke", "athena_css3_position_disabled_smoke",
                   "athena_css3_position_upstream_smoke", "athena_css3_position_pixel_smoke",
                   "athena_css3_position_corpus", "athena_implementation_position3_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 position CTest registration is incomplete: " + target)


def validate_overflow3():
    directory = ROOT / "tests/cases/001249_css3_overflow/golden"
    fields = golden_fields(directory, "overflow-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 103), ("section", 102), ("record_bytes", 14),
            ("records", 21), ("sections", 32), ("commands", 25), ("batches", 25), ("draw_calls", 25),
            ("negative_manifests", 2), ("pixel_package_bytes", 6976), ("pixel_sections", 32),
            ("pixel_records", 15), ("pixel_commands", 14), ("pixel_batches", 14),
            ("d3d_package_bytes", 4736), ("d3d_sections", 28), ("d3d_commands", 6),
            ("d3d_batches", 6), ("d3d_reference_parity", 1),
            ("wpt_total", 1616), ("wpt_supported", 1), ("wpt_pending", 1100), ("wpt_excluded", 515),
            ("wpt_executed", 1), ("computed_exact", 12), ("geometry_exact", 18),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_per_mille", 1), ("raster_threshold_pass", 1), ("package_bytes", 11008),
            ("reference_rgba_deltas", 0), ("complete_css_overflow3", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 overflow manifest mismatch: " + key)
    if float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("CSS3 overflow pixel ratio mismatch")
    identities = {"package_fnv1a": "0x89A12EB8", "rgba_fnv1a": "0x4A598359",
        "pixel_package_fnv1a": "0xE271B2F8", "pixel_rgba_fnv1a": "0x9D8BC0F9",
        "d3d_package_fnv1a": "0xBAEDA5F3",
        "upstream_package_fnv1a": "0x259BB3EA", "reference_package_fnv1a": "0xB0627A63",
        "wpt_inventory_fnv1a": "0x6890C619"}
    if fields["profile"] != "CSS_OVERFLOW_3" or fields["status"] != "PASS" or \
            fields["wpt_tree"] != "df0779d4f242ea404832d3b85ade20b81831801b":
        fail("CSS3 overflow profile/status/WPT identity mismatch")
    for key, expected in identities.items():
        if fields[key] != expected:
            fail("CSS3 overflow identity mismatch: " + key)
    for path, content in generate_overflow3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 overflow reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "overflow-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["feature_id"] != 103 or \
            supported["section"] != 102 or supported["record_bytes"] != 14 or supported["records"] != 21 or \
            supported["commands"] != 25 or supported["batches"] != 25 or supported["draw_calls"] != 25 or \
            supported["negative_manifests"] != 2 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS3 overflow comparison inventory mismatch")
    binary = (directory / "overflow-v1.athb").read_bytes()
    if len(binary) != supported["package_bytes"] or \
            supported["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
        fail("CSS3 overflow package identity mismatch")
    pixel = supported["pixel"]
    if pixel["package_bytes"] != 6976 or pixel["sections"] != 32 or pixel["commands"] != 14 or \
            pixel["batches"] != 14 or pixel["package_fnv1a"] != "0xE271B2F8" or \
            pixel["rgba_fnv1a"] != "0x9D8BC0F9":
        fail("CSS3 overflow pixel package mismatch")
    d3d = supported["d3d"]
    if d3d["package_bytes"] != 4736 or d3d["sections"] != 28 or d3d["commands"] != 6 or \
            d3d["batches"] != 6 or d3d["package_fnv1a"] != "0xBAEDA5F3" or not d3d["reference_parity"]:
        fail("CSS3 overflow D3D package or parity mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "df0779d4f242ea404832d3b85ade20b81831801b" or \
            wpt["total_files"] != 1616 or wpt["supported"] != 1 or wpt["pending"] != 1100 or \
            wpt["excluded"] != 515 or wpt["inventory_fnv1a"] != "0x6890C619" or \
            wpt["full_suite_pass_claimed"] or len(wpt["executed"]) != 1:
        fail("CSS3 overflow WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or len(inventory.splitlines()) != 1621:
        fail("CSS3 overflow WPT inventory identity mismatch")
    actual = wpt["executed"][0]
    if actual["path"] != "overflow-clip-margin-visual-box-and-value.html" or \
            (actual["sections"], actual["commands"], actual["batches"], actual["records"]) != (30, 9, 9, 9) or \
            actual["package_fnv1a"] != "0x259BB3EA" or actual["reference_package_fnv1a"] != "0xB0627A63" or \
            actual["rgba_deltas"] != 0 or actual["status"] != "PASS":
        fail("CSS3 overflow upstream/reference evidence mismatch")
    computed = evidence["browser_comparisons"]["computed"]
    if computed["computed_exact"] != 12 or computed["geometry_exact"] != 18 or \
            computed["browser_version"] != "Brave Browser 159.1.101.68" or \
            computed["viewport"] != "640x480" or computed["dpr"] != 1:
        fail("CSS3 overflow computed Brave comparison mismatch")
    browser = evidence["browser_comparisons"]["pixel"]
    if browser["differing_pixels"] != 0 or browser["total_pixels"] != 307200 or \
            browser["max_channel_delta"] != 0 or browser["channel_deltas"] != 0 or \
            browser["threshold"] != 0.001 or not browser["threshold_pass"] or \
            browser["differing_pixels"] * 1000 > browser["total_pixels"] or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x480" or \
            browser["dpr"] != 1 or not browser["from_surface"]:
        fail("CSS3 overflow per-pixel gate mismatch")
    browser_png = (directory / "browser-overflow-pixel.png").read_bytes()
    if browser["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS3 overflow Brave PNG identity mismatch")
    scope = evidence["scope"]
    for key in ("physical_and_flow_overflow", "clip_margin_origins", "axis_aware_clips",
                "text_ellipsis", "scroll_behavior_records", "classic_gutter_reservation",
                "bounded_programmatic_scroll", "d3d11_reference_parity", "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS3 overflow implemented-scope mismatch: " + key)
    for key in ("dynamic_scroll_manager", "smooth_scroll_animation", "overflow_dependent_auto_gutter",
                "full_scrollable_overflow_area", "rounded_clip_corners", "full_bidi_text_shaping",
                "complete_css_overflow3_claimed", "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 overflow scope exceeds implemented behavior: " + key)
    if not evidence["validation"]["upstream_reference_rgba_zero_diff"] or \
            not evidence["validation"]["browser_pixel_threshold_pass"] or \
            not evidence["validation"]["d3d11_reference_parity"]:
        fail("CSS3 overflow upstream or browser pixel acceptance is not satisfied")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS3 overflow input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_overflow_smoke", "athena_css3_overflow_disabled_smoke",
                   "athena_css3_overflow_package_smoke", "athena_css3_overflow_upstream_smoke",
                   "athena_css3_overflow_pixel_smoke", "athena_css3_overflow_d3d11_smoke",
                   "athena_css3_overflow_corpus", "athena_implementation_overflow3_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 overflow CTest registration is incomplete: " + target)


def validate_fragmentation3():
    directory = ROOT / "tests/cases/001250_css3_fragmentation/golden"
    fields = golden_fields(directory, "fragmentation-manifest.txt")
    expected_fields = (("schema", 1), ("feature_id", 104), ("section", 103),
        ("inline_section", 104), ("record_bytes", 12), ("inline_record_bytes", 16),
        ("records", 18), ("inline_fragments", 4), ("sections", 36), ("commands", 34),
        ("batches", 5), ("draw_calls", 5), ("negative_manifests", 2),
        ("pixel_package_bytes", 27200), ("pixel_sections", 36), ("pixel_records", 9),
        ("pixel_commands", 9), ("pixel_batches", 4), ("paged_package_bytes", 5952),
        ("paged_ranges", 6), ("blank_parity_pages", 2), ("wpt_total", 1661),
        ("wpt_supported", 1), ("wpt_pending", 1413), ("wpt_excluded", 247),
        ("wpt_executed", 1), ("computed_exact", 15), ("raster_differing_pixels", 0),
        ("raster_total_pixels", 307200), ("raster_threshold_per_mille", 1),
        ("raster_threshold_pass", 1), ("package_bytes", 12096), ("reference_rgba_deltas", 0),
        ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
        ("d3d_non_windows_rejection", 0 if sys.platform == "win32" else 1),
        ("complete_css_fragmentation3", 0), ("full_w3c_suite", 0))
    for key, value in expected_fields:
        if int(fields[key], 0) != value:
            fail("CSS3 fragmentation manifest mismatch: " + key)
    if float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("CSS3 fragmentation pixel ratio mismatch")
    identities = {"package_fnv1a": "0x0EA34A29", "pixel_package_fnv1a": "0x0CDE3CBA",
        "pixel_rgba_fnv1a": "0x1208AB45", "paged_package_fnv1a": "0x0FB95281",
        "upstream_package_fnv1a": "0xE6991B07", "reference_package_fnv1a": "0xF18A99A9",
        "wpt_inventory_fnv1a": "0xA26620F3"}
    if fields["profile"] != "CSS_FRAGMENTATION_3" or fields["status"] != "PASS" or \
            fields["wpt_tree"] != "f664359f55adc12ae8eabf82146735ada78e68b0":
        fail("CSS3 fragmentation profile/status/WPT identity mismatch")
    for key, expected in identities.items():
        if fields[key] != expected:
            fail("CSS3 fragmentation identity mismatch: " + key)
    for path, content in generate_fragmentation3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 fragmentation reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "fragmentation-v1.json").read_text(encoding="utf-8"))
    supported = evidence["supported"]
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or supported["feature_id"] != 104 or \
            supported["sections"] != [103, 104] or supported["record_bytes"] != [12, 16] or \
            supported["records"] != 18 or supported["inline_fragments"] != 4 or \
            supported["commands"] != 34 or supported["batches"] != 5 or supported["draw_calls"] != 5 or \
            supported["negative_manifests"] != 2 or supported["differences"] != 0 or \
            not supported["deterministic_repeated_bake"] or not supported["physical_preorder_validated"]:
        fail("CSS3 fragmentation comparison inventory mismatch")
    for name, package_key in (("fragmentation-v1.athb", "package_fnv1a"),
            ("pixel-v1.athb", "pixel_package_fnv1a"), ("paged-v1.athb", "paged_package_fnv1a")):
        binary = (directory / name).read_bytes()
        if name == "fragmentation-v1.athb" and (len(binary) != supported["package_bytes"] or
                supported[package_key] != "0x{:08X}".format(fnv1a(binary))):
            fail("CSS3 fragmentation main package identity mismatch")
        if name == "pixel-v1.athb" and (len(binary) != supported["pixel"]["package_bytes"] or
                supported["pixel"]["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary))):
            fail("CSS3 fragmentation pixel package identity mismatch")
        if name == "paged-v1.athb" and (len(binary) != supported["paged"]["package_bytes"] or
                supported["paged"]["package_fnv1a"] != "0x{:08X}".format(fnv1a(binary))):
            fail("CSS3 fragmentation paged package identity mismatch")
    pixel_rgba = (directory / "pixel-v1.rgba").read_bytes()
    if len(pixel_rgba) != 640 * 480 * 4 or supported["pixel"]["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(pixel_rgba)):
        fail("CSS3 fragmentation pixel RGBA identity mismatch")
    wpt = supported["wpt"]
    if wpt["revision"] != "4ad746aa56904f76f7ae069c404c66de1e30564d" or \
            wpt["tree"] != "f664359f55adc12ae8eabf82146735ada78e68b0" or \
            wpt["total_files"] != 1661 or wpt["supported"] != 1 or wpt["pending"] != 1413 or \
            wpt["excluded"] != 247 or wpt["inventory_fnv1a"] != "0xA26620F3" or \
            wpt["full_suite_pass_claimed"] or len(wpt["executed"]) != 1:
        fail("CSS3 fragmentation WPT execution or inventory mismatch")
    inventory = (ROOT / wpt["inventory_path"]).read_bytes()
    if "0x{:08X}".format(fnv1a(inventory)) != wpt["inventory_fnv1a"] or len(inventory.splitlines()) != 1666:
        fail("CSS3 fragmentation WPT inventory identity mismatch")
    actual = wpt["executed"][0]
    if actual["input"] != "box-decoration-break-clone-inline-001.html" or \
            actual["reference"] != "box-decoration-break-clone-inline-001-ref.html" or \
            actual["actual_fragments"] != [5, 3] or actual["reference_fragments"] != [5, 3] or \
            actual["actual_package_fnv1a"] != "0xE6991B07" or \
            actual["reference_package_fnv1a"] != "0xF18A99A9":
        fail("CSS3 fragmentation upstream/reference evidence mismatch")
    computed = evidence["browser_comparisons"]["computed"]
    if computed["exact"] != 15 or computed["bounded_line_count_suppressions"] != 1 or \
            computed["browser_version"] != "Brave Browser 159.1.101.68":
        fail("CSS3 fragmentation computed Brave comparison mismatch")
    review = evidence["browser_comparisons"]["upstream_reference_review"]
    if review["differing_pixels"] != 800 or review["threshold_pass"]:
        fail("CSS3 fragmentation upstream Brave review mismatch")
    browser = evidence["browser_comparisons"]["pixel"]
    if browser["differing_pixels"] != 0 or browser["total_pixels"] != 307200 or \
            browser["max_channel_delta"] != 0 or browser["channel_deltas"] != 0 or \
            browser["threshold"] != 0.001 or not browser["threshold_pass"] or \
            browser["differing_pixels"] * 1000 > browser["total_pixels"] or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or browser["viewport"] != "640x480" or \
            browser["dpr"] != 1 or not browser["from_surface"]:
        fail("CSS3 fragmentation per-pixel gate mismatch")
    browser_png = (directory / "browser-fragmentation-pixel.png").read_bytes()
    if browser["browser_png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS3 fragmentation Brave PNG identity mismatch")
    scope = evidence["scope"]
    for key in ("computed_break_values", "legacy_page_break_aliases", "bounded_inline_fragments",
                "bounded_page_ranges", "solid_slice_clone_decorations", "shared_multi_module_profile",
                "css1_spacing_and_css2_page_opt_in", "unexecuted_wpt_inputs_are_pending"):
        if not scope[key]:
            fail("CSS3 fragmentation implemented-scope mismatch: " + key)
    for key in ("multicol_flex_grid_region_layout", "full_line_or_page_splitting",
                "rounded_fragment_decorations", "full_bidi_shaping", "complete_css_fragmentation3_claimed",
                "full_w3c_suite_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 fragmentation scope exceeds implemented behavior: " + key)
    if not evidence["validation"]["upstream_reference_rgba_zero_diff"] or \
            not evidence["validation"]["browser_pixel_threshold_pass"] or \
            (sys.platform == "win32" and not evidence["validation"]["d3d11_reference_parity"]) or \
            (sys.platform != "win32" and not evidence["validation"]["d3d11_non_windows_rejection"]):
        fail("CSS3 fragmentation upstream, pixel or backend acceptance is not satisfied")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("CSS3 fragmentation input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_fragmentation_smoke", "athena_css3_fragmentation_disabled_smoke",
                   "athena_css3_fragmentation_package_smoke", "athena_css3_fragmentation_upstream_smoke",
                   "athena_css3_fragmentation_pixel_smoke", "athena_css3_fragmentation_d3d11_smoke",
                   "athena_css3_fragmentation_corpus", "athena_implementation_fragmentation3_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 fragmentation CTest registration is incomplete: " + target)


def validate_lists3():
    directory = ROOT / "tests/cases/001251_css3_lists/golden"
    fields = golden_fields(directory, "lists-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 105), ("section", 105),
            ("symbol_section", 106), ("record_bytes", 32), ("symbol_bytes", 8),
            ("predefined_styles", 59), ("predefined_oracle_cases", 206), ("custom_styles", 4),
            ("custom_symbols", 9), ("custom_package_bytes", 3392), ("custom_generated_glyphs", 22),
            ("list_package_bytes", 7552), ("list_markers", 10), ("list_glyphs", 50),
            ("pixel_package_bytes", 6208), ("pixel_sections", 33), ("pixel_markers", 5),
            ("pixel_glyphs", 21), ("negative_manifests", 2), ("computed_exact", 3),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_per_mille", 1), ("raster_threshold_pass", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0),
            ("font_raster_parity_claimed", 0), ("complete_css_lists3", 0), ("full_w3c_suite", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 lists manifest mismatch: " + key)
    if fields["profile"] != "CSS_LISTS_3" or fields["status"] != "PASS" or \
            fields["pixel_scope"] != "geometry-transparent-text" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("CSS3 lists profile/status/pixel scope mismatch")
    for path, content in generate_lists3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 lists reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "lists-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_LISTS_3" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 105 or evidence["predefined_styles"] != 59 or \
            evidence["predefined_oracle_cases"] != 206 or evidence["custom_styles"] != 4 or \
            evidence["custom_symbols"] != 9 or evidence["negative_manifests"] != 2 or \
            evidence["complete_css_lists3"] or evidence["full_w3c_suite"] or \
            evidence["font_raster_parity_claimed"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"] or \
            (sys.platform == "win32" and not evidence["d3d_reference_parity"]) or \
            (sys.platform != "win32" and not evidence["d3d_non_windows_rejection"]):
        fail("CSS3 lists evidence inventory mismatch")
    for name, key in (("custom", "custom_package"), ("lists", "list_package"),
            ("pixel", "pixel_package")):
        binary = (directory / (name + "-v1.athb")).read_bytes()
        expected = evidence[key]
        if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
            fail("CSS3 lists package identity mismatch: " + name)
    pixel_rgba = (directory / "pixel-v1.rgba").read_bytes()
    if len(pixel_rgba) != 640 * 480 * 4 or \
            evidence["pixel_package"]["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(pixel_rgba)):
        fail("CSS3 lists pixel RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["exact"] != 3 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or pixel["channel_deltas"] != 0 or \
            pixel["differing_pixels"] * 1000 > pixel["total_pixels"] or not pixel["threshold_pass"]:
        fail("CSS3 lists Brave comparison mismatch")
    metadata = json.loads((directory / "browser-lists.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-lists.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS3 lists Brave capture identity mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_lists_smoke", "athena_css3_lists_disabled_smoke",
                   "athena_css3_lists_pixel_smoke", "athena_css3_lists_d3d11_smoke",
                   "athena_css3_lists_corpus",
                   "athena_implementation_lists3_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 lists CTest registration is incomplete: " + target)


def validate_content3():
    directory = ROOT / "tests/cases/001252_css3_content/golden"
    fields = golden_fields(directory, "content-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 106), ("named_section", 107),
            ("content_section", 108), ("string_section", 109), ("named_record_bytes", 16),
            ("content_record_bytes", 16), ("named_strings", 3), ("content_operations", 7),
            ("content_string_bytes", 37), ("text_runs", 15), ("glyphs", 92),
            ("package_bytes", 7808), ("package_sections", 33), ("sequential_reads", 2),
            ("negative_manifests", 2), ("computed_exact", 4), ("browser_deltas", 2),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_per_mille", 1), ("raster_threshold_pass", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0),
            ("font_raster_parity_claimed", 0), ("complete_css_content3", 0),
            ("full_w3c_suite", 0), ("browser_identical_claimed", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 content manifest mismatch: " + key)
    if fields["profile"] != "CSS_CONTENT_3" or fields["status"] != "PASS" or \
            fields["pixel_scope"] != "geometry-transparent-text" or \
            fields["package_fnv1a"] != "0xB6F84621" or fields["rgba_fnv1a"] != "0xABF5BDC5" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("CSS3 content profile/status/identity mismatch")
    for path, content in generate_content3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 content reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "content-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_CONTENT_3" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 106 or \
            evidence["named_strings"] != 3 or evidence["content_operations"] != 7 or \
            evidence["content_string_bytes"] != 37 or evidence["text_runs"] != 15 or \
            evidence["glyphs"] != 92 or evidence["negative_manifests"] != 2 or \
            evidence["complete_css_content3"] or evidence["full_w3c_suite"] or \
            evidence["font_raster_parity_claimed"] or evidence["browser_identical_claimed"] or \
            not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"] or \
            (sys.platform == "win32" and not evidence["d3d_reference_parity"]) or \
            (sys.platform != "win32" and not evidence["d3d_non_windows_rejection"]):
        fail("CSS3 content evidence inventory mismatch")
    package = evidence["package"]
    binary = (directory / "content-v1.athb").read_bytes()
    if len(binary) != package["bytes"] or package["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            package["sections"] != 33 or package["sequential_reads"] != 2:
        fail("CSS3 content package identity mismatch")
    rgba = (directory / "content-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or package["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS3 content RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["exact"] != 4 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or pixel["channel_deltas"] != 0 or \
            pixel["differing_pixels"] * 1000 > pixel["total_pixels"] or not pixel["threshold_pass"] or \
            not browser["unsupported_string_outside_page_margin"] or \
            not browser["unsupported_content_function_in_content_declaration"]:
        fail("CSS3 content Brave comparison mismatch")
    metadata = json.loads((directory / "browser-content.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-content.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS3 content Brave capture identity mismatch")
    for item in evidence["supported_scope"].values():
        if not item:
            fail("CSS3 content supported-scope mismatch")
    for key in ("page_aware_start_entry_exit", "content_marker", "bookmark_properties",
                "complete_css_content3"):
        if evidence["bounded_profile"][key]:
            fail("CSS3 content scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_content_smoke", "athena_css3_content_disabled_smoke",
                   "athena_css3_content_pixel_smoke", "athena_css3_content_d3d11_smoke",
                   "athena_css3_content_corpus", "athena_implementation_content3_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 content CTest registration is incomplete: " + target)


def validate_table_display():
    directory = ROOT / "tests/cases/001253_css3_table_display/golden"
    fields = golden_fields(directory, "table-display-manifest.txt")
    for key, value in (("schema", 1), ("display_feature_id", 100), ("table_feature_id", 78),
            ("display_section", 99), ("table_section", 70), ("display_record_bytes", 12),
            ("table_record_bytes", 32), ("display_records", 49), ("table_records", 42),
            ("cross_profile_equal_sections", 16), ("column_internal_records_fixed", 2),
            ("shared_package_bytes", 17600), ("shared_package_sections", 26),
            ("shared_commands", 132), ("shared_draw_calls", 40), ("pixel_package_bytes", 7360),
            ("pixel_package_sections", 27), ("pixel_commands", 14), ("pixel_draw_calls", 14),
            ("pixel_glyphs", 7), ("sequential_reads", 2), ("negative_manifests", 2),
            ("computed_exact", 14), ("geometry_exact", 8), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_per_mille", 1),
            ("raster_threshold_pass", 1), ("compile_disabled_display_rejected", 1),
            ("compile_disabled_table_rejected", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0),
            ("font_raster_parity_claimed", 0), ("generic_css_table_generation", 0),
            ("full_intrinsic_column_sizing", 0), ("contextual_internal_blockification", 0),
            ("complete_css_display3", 0), ("full_w3c_suite", 0), ("browser_identical_claimed", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 table display manifest mismatch: " + key)
    if fields["profile"] != "CSS_DISPLAY_3_TABLE_ACCEPTANCE" or fields["status"] != "PASS" or \
            fields["pixel_scope"] != "fixed-table-geometry-transparent-text" or \
            fields["shared_package_fnv1a"] != "0x5647CC21" or \
            fields["pixel_package_fnv1a"] != "0xF3FFC525" or \
            fields["rgba_fnv1a"] != "0x7C05B5C5" or float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("CSS3 table display profile/status/identity mismatch")
    for path, content in generate_table_display_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 table display reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "table-display-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_DISPLAY_3_TABLE_ACCEPTANCE" or \
            evidence["status"] != "PASS" or evidence["display_feature_id"] != 100 or \
            evidence["table_feature_id"] != 78 or evidence["display_records"] != 49 or \
            evidence["table_records"] != 42 or evidence["cross_profile_equal_sections"] != 16 or \
            evidence["column_internal_records_fixed"] != 2 or evidence["negative_manifests"] != 2 or \
            not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"] or \
            not evidence["compile_disabled_display_rejected"] or \
            not evidence["compile_disabled_table_rejected"] or \
            (sys.platform == "win32" and not evidence["d3d_reference_parity"]) or \
            (sys.platform != "win32" and not evidence["d3d_non_windows_rejection"]):
        fail("CSS3 table display evidence inventory mismatch")
    for name, key in (("shared", "shared_package"), ("pixel", "pixel_package")):
        binary = (directory / (name + "-v1.athb")).read_bytes()
        expected = evidence[key]
        if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
            fail("CSS3 table display package identity mismatch: " + name)
    rgba = (directory / "pixel-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or \
            evidence["pixel_package"]["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS3 table display RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["computed_exact"] != 14 or browser["geometry_exact"] != 8 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or pixel["channel_deltas"] != 0 or \
            pixel["differing_pixels"] * 1000 > pixel["total_pixels"] or not pixel["threshold_pass"]:
        fail("CSS3 table display Brave comparison mismatch")
    metadata = json.loads((directory / "browser-pixel.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-pixel.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS3 table display Brave capture identity mismatch")
    for key in ("generic_css_table_generation", "full_intrinsic_column_sizing",
                "contextual_internal_blockification", "complete_css_display3", "full_w3c_suite",
                "font_raster_parity_claimed", "browser_identical_claimed"):
        if evidence["scope"][key]:
            fail("CSS3 table display scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_table_display_smoke", "athena_css3_table_display_pixel_smoke",
                   "athena_css3_table_display_d3d11_smoke", "athena_css3_table_display_corpus",
                   "athena_css3_table_display_disabled_display3",
                   "athena_css3_table_display_disabled_table"):
        if target not in cmake:
            fail("CSS3 table display CTest registration is incomplete: " + target)


def validate_writing3():
    directory = ROOT / "tests/cases/001254_css3_writing/golden"
    fields = golden_fields(directory, "writing-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 107), ("section", 110),
            ("record_bytes", 16), ("records", 13), ("text_runs", 6), ("glyphs", 12),
            ("vertical_boxes", 8), ("package_bytes", 6336), ("package_sections", 27),
            ("rgba_fnv1a", 0xB494C5C5), ("commands", 12), ("sequential_reads", 2),
            ("negative_manifests", 2), ("computed_exact", 8), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_per_mille", 1),
            ("raster_threshold_pass", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0),
            ("font_raster_parity_claimed", 0), ("full_uax50", 0),
            ("level4_digits_or_sideways_modes", 0), ("vertical_table_flex_ruby_layout", 0),
            ("complete_css_writing3", 0), ("full_w3c_suite", 0), ("browser_identical_claimed", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 writing manifest mismatch: " + key)
    if fields["profile"] != "CSS_WRITING_MODES_3" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xA3A95824" or \
            fields["pixel_scope"] != "vertical-geometry-transparent-text" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("CSS3 writing profile/status/identity mismatch")
    for path, content in generate_writing3_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 writing reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "writing-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_WRITING_MODES_3" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 107 or \
            evidence["records"] != 13 or evidence["text_runs"] != 6 or evidence["glyphs"] != 12 or \
            evidence["vertical_boxes"] != 8 or evidence["negative_manifests"] != 2 or \
            not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"] or \
            (sys.platform == "win32" and not evidence["d3d_reference_parity"]) or \
            (sys.platform != "win32" and not evidence["d3d_non_windows_rejection"]):
        fail("CSS3 writing evidence inventory mismatch")
    package = evidence["package"]
    binary = (directory / "writing-v1.athb").read_bytes()
    if len(binary) != package["bytes"] or package["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            package["sections"] != 27 or package["commands"] != 12 or package["sequential_reads"] != 2:
        fail("CSS3 writing package identity mismatch")
    rgba = (directory / "writing-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or package["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS3 writing RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["computed_exact"] != 8 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or pixel["channel_deltas"] != 0 or \
            pixel["differing_pixels"] * 1000 > pixel["total_pixels"] or not pixel["threshold_pass"]:
        fail("CSS3 writing Brave comparison mismatch")
    metadata = json.loads((directory / "browser-writing.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-writing.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS3 writing Brave capture identity mismatch")
    for key in ("full_uax50", "font_shaping_or_rotated_contours", "level4_digits_or_sideways_modes",
                "vertical_table_flex_ruby_layout", "complete_css_writing3", "full_w3c_suite",
                "font_raster_parity_claimed", "browser_identical_claimed"):
        if evidence["scope"][key]:
            fail("CSS3 writing scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_writing_smoke", "athena_css3_writing_disabled_smoke",
                   "athena_css3_writing_pixel_smoke", "athena_css3_writing_d3d11_smoke",
                   "athena_css3_writing_corpus", "athena_implementation_writing3_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 writing CTest registration is incomplete: " + target)


def validate_ruby1():
    directory = ROOT / "tests/cases/001255_css3_ruby/golden"
    fields = golden_fields(directory, "ruby-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 108), ("section", 111),
            ("record_bytes", 20), ("records", 43), ("boxes", 45), ("text_runs", 31),
            ("glyphs", 51), ("negative_manifests", 2), ("spec_package_bytes", 39552),
            ("spec_package_sections", 28), ("spec_commands", 62), ("spec_batches", 62),
            ("pixel_package_bytes", 25856), ("pixel_package_sections", 28),
            ("pixel_rgba_fnv1a", 0xF0825BC5), ("pixel_commands", 8), ("pixel_glyphs", 12),
            ("sequential_reads", 2), ("computed_exact", 4), ("geometry_exact", 4),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_per_mille", 1), ("raster_threshold_pass", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0),
            ("explicit_and_implicit_roles", 1), ("ruby_span_attr_and_rbspan", 1),
            ("overhang_computed_records", 1), ("nested_ruby_pairing", 0),
            ("line_breaking_and_general_inline_reflow", 0), ("inter_character_vertical_rl_glyphs", 0),
            ("overhang_adjacent_text_shaping", 0), ("complete_css_ruby1", 0),
            ("full_w3c_suite", 0), ("font_raster_parity_claimed", 0), ("browser_identical_claimed", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 ruby manifest mismatch: " + key)
    if fields["profile"] != "CSS_RUBY_1" or fields["status"] != "PASS" or \
            fields["spec_package_fnv1a"] != "0x2BF7606A" or \
            fields["pixel_package_fnv1a"] != "0xEA5C7113" or \
            fields["bounded_pairing"] != "32-parts-16-groups" or \
            fields["pixel_scope"] != "implicit-bases-over-annotations-transparent-text" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("CSS3 ruby profile/status/identity mismatch")
    for path, content in generate_ruby1_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 ruby reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "ruby-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_RUBY_1" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 108 or \
            evidence["section"] != 111 or evidence["record_bytes"] != 20 or \
            evidence["records"] != 43 or evidence["boxes"] != 45 or evidence["glyphs"] != 51 or \
            evidence["negative_manifests"] != 2 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"] or \
            (sys.platform == "win32" and not evidence["d3d_reference_parity"]) or \
            (sys.platform != "win32" and not evidence["d3d_non_windows_rejection"]):
        fail("CSS3 ruby evidence inventory mismatch")
    for name, key in (("ruby", "spec_package"), ("pixel", "pixel_package")):
        binary = (directory / (name + "-v1.athb")).read_bytes()
        expected = evidence[key]
        if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)):
            fail("CSS3 ruby package identity mismatch: " + name)
    rgba = (directory / "pixel-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or \
            evidence["pixel_package"]["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS3 ruby RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["computed_exact"] != 4 or browser["geometry_exact"] != 4 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or pixel["channel_deltas"] != 0 or \
            pixel["differing_pixels"] * 1000 > pixel["total_pixels"] or not pixel["threshold_pass"]:
        fail("CSS3 ruby Brave comparison mismatch")
    metadata = json.loads((directory / "browser-pixel.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-pixel.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS3 ruby Brave capture identity mismatch")
    deltas = evidence["chromium_deltas"]
    if deltas["explicit_ruby_base_display"] != "inline" or deltas["under_computed"] != "under" or \
            deltas["under_physical_y"] != 0 or deltas["ruby_merge_computed"] != "" or \
            deltas["core_pixel_comparison"] != "NOT_APPLICABLE":
        fail("CSS3 ruby Chromium capability delta mismatch")
    scope = evidence["scope"]
    for key in ("explicit_and_implicit_roles", "bounded_pairing_32_parts_16_groups",
                "separate_merge_auto", "over_under_alternate", "inter_character_horizontal_position",
                "ruby_span_attr_and_rbspan", "overhang_computed_records",
                "ruby_align_content_distribution", "solid_backgrounds_do_not_clip_annotations"):
        if not scope[key]:
            fail("CSS3 ruby implemented-scope mismatch: " + key)
    for key in ("nested_ruby_pairing", "line_breaking_and_general_inline_reflow",
                "inter_character_vertical_rl_glyphs", "overhang_adjacent_text_shaping",
                "complete_css_ruby1", "full_w3c_suite", "font_raster_parity_claimed",
                "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 ruby scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_ruby_smoke", "athena_css3_ruby_disabled_smoke",
                   "athena_css3_ruby_pixel_smoke", "athena_css3_ruby_d3d11_smoke",
                   "athena_css3_ruby_corpus", "athena_implementation_ruby1_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 ruby CTest registration is incomplete: " + target)
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "ATHENA_FEATURE_RUBY_1 = 108" not in header or "ATHENA_RUBY1_ENABLED=0" not in cmake:
        fail("CSS3 ruby feature/compile-disabled contract is missing")


def validate_logical1():
    directory = ROOT / "tests/cases/001261_css3_logical_size/golden"
    fields = golden_fields(directory, "logical-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 109), ("section", 112),
            ("record_bytes", 12), ("records", 26), ("boxes", 12), ("commands", 4),
            ("negative_manifests", 2), ("package_bytes", 6144), ("package_sections", 35),
            ("rgba_fnv1a", 0xBF9617C5), ("sequential_reads", 2), ("computed_exact", 5),
            ("geometry_exact", 5), ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_per_mille", 1), ("raster_threshold_pass", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0),
            ("all_six_dimension_properties", 1), ("horizontal_and_vertical_mapping", 1),
            ("length_percentage_calc_q4", 1), ("physical_logical_cascade", 1),
            ("min_max_constraints", 1), ("logical_margin_padding_insets", 0),
            ("logical_borders_radius", 0), ("logical_float_clear_text_align_caption", 0),
            ("complete_css_logical1", 0), ("full_w3c_suite", 0),
            ("font_raster_parity_claimed", 0), ("browser_identical_claimed", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 logical manifest mismatch: " + key)
    if fields["profile"] != "CSS_LOGICAL_1_DIMENSIONS" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x68413255" or \
            fields["pixel_scope"] != "block-horizontal-vertical-transparent-text" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("CSS3 logical profile/status/identity mismatch")
    for path, content in generate_logical1_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 logical reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "logical-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_LOGICAL_1_DIMENSIONS" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 109 or \
            evidence["section"] != 112 or evidence["record_bytes"] != 12 or \
            evidence["records"] != 26 or evidence["boxes"] != 12 or evidence["commands"] != 4 or \
            evidence["negative_manifests"] != 2 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"] or \
            (sys.platform == "win32" and not evidence["d3d_reference_parity"]) or \
            (sys.platform != "win32" and not evidence["d3d_non_windows_rejection"]):
        fail("CSS3 logical evidence inventory mismatch")
    package = evidence["package"]
    binary = (directory / "logical-v1.athb").read_bytes()
    if len(binary) != package["bytes"] or package["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            package["sections"] != 35 or package["sequential_reads"] != 2:
        fail("CSS3 logical package identity mismatch")
    rgba = (directory / "logical-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or package["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS3 logical RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["computed_exact"] != 5 or browser["geometry_exact"] != 5 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or pixel["channel_deltas"] != 0 or \
            pixel["differing_pixels"] * 1000 > pixel["total_pixels"] or not pixel["threshold_pass"]:
        fail("CSS3 logical Brave comparison mismatch")
    metadata = json.loads((directory / "browser-logical.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-logical.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS3 logical Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("all_six_dimension_properties", "horizontal_and_vertical_mapping",
                "length_percentage_calc_q4", "inherit_initial_unset", "physical_logical_cascade",
                "min_max_constraints", "two_read_precomputed_layout"):
        if not scope[key]:
            fail("CSS3 logical implemented-scope mismatch: " + key)
    for key in ("logical_margin_padding_insets", "logical_borders_radius",
                "logical_float_clear_text_align_caption", "complete_css_logical1", "full_w3c_suite",
                "font_raster_parity_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 logical scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_logical_smoke", "athena_css3_logical_disabled_smoke",
                   "athena_css3_logical_pixel_smoke", "athena_css3_logical_d3d11_smoke",
                   "athena_css3_logical_corpus", "athena_implementation_logical1_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 logical CTest registration is incomplete: " + target)
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "ATHENA_FEATURE_LOGICAL_1 = 109" not in header or "ATHENA_LOGICAL1_ENABLED=0" not in cmake:
        fail("CSS3 logical feature/compile-disabled contract is missing")


def validate_logical1_edges():
    directory = ROOT / "tests/cases/001262_css3_logical_edges/golden"
    fields = golden_fields(directory, "edges-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 109), ("section", 113),
            ("record_bytes", 14), ("records", 66), ("pixel_records", 12), ("negative_manifests", 2),
            ("spec_package_bytes", 9664), ("spec_package_sections", 37), ("spec_commands", 3),
            ("pixel_package_bytes", 4416), ("pixel_package_sections", 37),
            ("rgba_fnv1a", 0xD6599D61), ("pixel_commands", 3), ("sequential_reads", 2),
            ("computed_exact", 3), ("geometry_exact", 3), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_per_mille", 1),
            ("raster_threshold_pass", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0),
            ("all_19_margin_padding_inset_properties", 1), ("longhands_and_shorthands", 1),
            ("horizontal_vertical_ltr_rtl", 1), ("auto_percentage_calc", 1),
            ("physical_logical_cascade", 1), ("vertical_edge_and_flow_correction", 1),
            ("logical_borders_radius", 0), ("logical_float_clear_text_align_caption", 0),
            ("complete_css_logical1", 0), ("full_w3c_suite", 0),
            ("font_raster_parity_claimed", 0), ("browser_identical_claimed", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 logical edges manifest mismatch: " + key)
    if fields["profile"] != "CSS_LOGICAL_1_EDGES" or fields["status"] != "PASS" or \
            fields["spec_package_fnv1a"] != "0x101E08E0" or \
            fields["pixel_package_fnv1a"] != "0x7E63C9A5" or \
            fields["pixel_scope"] != "horizontal-vertical-padding-zero-margins" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("CSS3 logical edges profile/status/identity mismatch")
    for path, content in generate_logical1_edges_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 logical edges reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "edges-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_LOGICAL_1_EDGES" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 109 or \
            evidence["section"] != 113 or evidence["record_bytes"] != 14 or \
            evidence["records"] != 66 or evidence["pixel_records"] != 12 or \
            evidence["negative_manifests"] != 2 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"] or \
            (sys.platform == "win32" and not evidence["d3d_reference_parity"]) or \
            (sys.platform != "win32" and not evidence["d3d_non_windows_rejection"]):
        fail("CSS3 logical edges evidence inventory mismatch")
    for name, key in (("edges", "spec_package"), ("pixel", "pixel_package")):
        binary = (directory / (name + "-v1.athb")).read_bytes()
        expected = evidence[key]
        if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
                expected["sections"] != 37 or expected["sequential_reads"] != 2:
            fail("CSS3 logical edges package identity mismatch: " + name)
    rgba = (directory / "pixel-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or \
            evidence["pixel_package"]["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS3 logical edges RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["computed_exact"] != 3 or browser["geometry_exact"] != 3 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or pixel["channel_deltas"] != 0 or \
            pixel["differing_pixels"] * 1000 > pixel["total_pixels"] or not pixel["threshold_pass"]:
        fail("CSS3 logical edges Brave comparison mismatch")
    metadata = json.loads((directory / "browser-pixel.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-pixel.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("CSS3 logical edges Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("all_19_margin_padding_inset_properties", "longhands_and_shorthands",
                "horizontal_vertical_ltr_rtl", "auto_percentage_calc", "inherit_initial_unset",
                "physical_logical_cascade", "vertical_edge_and_flow_correction",
                "two_read_precomputed_layout"):
        if not scope[key]:
            fail("CSS3 logical edges implemented-scope mismatch: " + key)
    for key in ("logical_borders_radius", "logical_float_clear_text_align_caption",
                "complete_css_logical1", "full_w3c_suite", "font_raster_parity_claimed",
                "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 logical edges scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_logical_edges_smoke", "athena_css3_logical_edges_disabled_smoke",
                   "athena_css3_logical_edges_pixel_smoke", "athena_css3_logical_edges_d3d11_smoke",
                   "athena_css3_logical_edges_corpus", "athena_implementation_logical1_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 logical edges CTest registration is incomplete: " + target)
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "ATHENA_PACKAGE_SECTION_LOGICAL_EDGES_1 = 113" not in header or \
            "ATHENA_LOGICAL1_ENABLED=0" not in cmake:
        fail("CSS3 logical edges section/compile-disabled contract is missing")


def validate_logical1_borders():
    directory = ROOT / "tests/cases/001263_css3_logical_borders/golden"
    fields = golden_fields(directory, "borders-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 109), ("section", 114),
            ("record_bytes", 16), ("records", 101), ("pixel_records", 36), ("negative_manifests", 2),
            ("spec_package_bytes", 11008), ("spec_package_sections", 36), ("spec_commands", 10),
            ("pixel_package_bytes", 4544), ("pixel_package_sections", 36),
            ("rgba_fnv1a", 0x07661D2B), ("pixel_commands", 3), ("sequential_reads", 2),
            ("core_computed_exact", 120), ("core_geometry_exact", 15),
            ("pixel_geometry_exact", 3), ("pixel_style_exact", 36),
            ("raster_differing_pixels", 90), ("raster_total_pixels", 307200),
            ("raster_threshold_per_mille", 1), ("raster_threshold_pass", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0),
            ("all_24_border_properties", 1), ("longhands_and_shorthands", 1),
            ("one_two_value_component_shorthands", 1), ("horizontal_vertical_ltr_rtl", 1),
            ("physical_logical_cascade", 1), ("current_color_and_calc", 1),
            ("horizontal_sibling_flow_correction", 1), ("zero_radius_d3d_tessellation", 1),
            ("logical_radius", 0), ("logical_float_clear_text_align_caption", 0),
            ("complete_css_logical1", 0), ("full_w3c_suite", 0), ("nonzero_radius_d3d", 0),
            ("general_border_pattern_raster_parity", 0), ("font_raster_parity_claimed", 0),
            ("browser_identical_claimed", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 logical borders manifest mismatch: " + key)
    if fields["profile"] != "CSS_LOGICAL_1_BORDERS" or fields["status"] != "PASS" or \
            fields["spec_package_fnv1a"] != "0xBB365DE0" or \
            fields["pixel_package_fnv1a"] != "0xFAC592C3" or \
            fields["pixel_scope"] != "solid-border-rings-diagonal-antialias" or \
            float(fields["raster_ratio_per_mille"]) > 1.0:
        fail("CSS3 logical borders profile/status/identity mismatch")
    for path, content in generate_logical1_borders_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 logical borders reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "borders-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_LOGICAL_1_BORDERS" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 109 or \
            evidence["section"] != 114 or evidence["record_bytes"] != 16 or \
            evidence["records"] != 101 or evidence["pixel_records"] != 36 or \
            evidence["negative_manifests"] != 2 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"] or \
            (sys.platform == "win32" and not evidence["d3d_reference_parity"]) or \
            (sys.platform != "win32" and not evidence["d3d_non_windows_rejection"]):
        fail("CSS3 logical borders evidence inventory mismatch")
    for name, key in (("borders", "spec_package"), ("pixel", "pixel_package")):
        binary = (directory / (name + "-v1.athb")).read_bytes()
        expected = evidence[key]
        if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
                expected["sections"] != 36 or expected["sequential_reads"] != 2:
            fail("CSS3 logical borders package identity mismatch: " + name)
    rgba = (directory / "pixel-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or \
            evidence["pixel_package"]["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS3 logical borders RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["core_computed_exact"] != 120 or browser["core_geometry_exact"] != 15 or \
            browser["pixel_geometry_exact"] != 3 or browser["pixel_style_exact"] != 36 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 90 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 255 or pixel["channel_deltas"] != 213 or \
            pixel["differing_pixels"] * 1000 > pixel["total_pixels"] or not pixel["threshold_pass"]:
        fail("CSS3 logical borders Brave comparison mismatch")
    for name in ("browser-borders", "browser-pixel"):
        metadata = json.loads((directory / (name + ".json")).read_text(encoding="utf-8"))
        browser_png = (directory / (name + ".png")).read_bytes()
        if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
                metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
            fail("CSS3 logical borders Brave capture identity mismatch: " + name)
    scope = evidence["scope"]
    for key in ("all_24_border_properties", "longhands_and_shorthands",
                "one_two_value_component_shorthands", "horizontal_vertical_ltr_rtl",
                "inherit_initial_unset", "physical_logical_cascade", "current_color_and_calc",
                "horizontal_sibling_flow_correction", "zero_radius_d3d_tessellation",
                "two_read_precomputed_layout"):
        if not scope[key]:
            fail("CSS3 logical borders implemented-scope mismatch: " + key)
    for key in ("logical_radius", "logical_float_clear_text_align_caption",
                "complete_css_logical1", "full_w3c_suite", "nonzero_radius_d3d",
                "general_border_pattern_raster_parity", "font_raster_parity_claimed",
                "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 logical borders scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_logical_borders_smoke", "athena_css3_logical_borders_disabled_smoke",
                   "athena_css3_logical_borders_pixel_smoke", "athena_css3_logical_borders_d3d11_smoke",
                   "athena_css3_logical_borders_corpus", "athena_implementation_logical1_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 logical borders CTest registration is incomplete: " + target)
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "ATHENA_PACKAGE_SECTION_LOGICAL_BORDERS_1 = 114" not in header or \
            "ATHENA_LOGICAL1_ENABLED=0" not in cmake:
        fail("CSS3 logical borders section/compile-disabled contract is missing")


def validate_logical1_radius():
    directory = ROOT / "tests/cases/001264_css3_logical_radius/golden"
    fields = golden_fields(directory, "radius-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 109), ("section", 115),
            ("record_bytes", 16), ("records", 16), ("pixel_records", 12), ("negative_manifests", 2),
            ("spec_package_bytes", 6272), ("spec_package_sections", 36), ("spec_commands", 8),
            ("pixel_package_bytes", 3968), ("pixel_package_sections", 36),
            ("rgba_fnv1a", 0xA8C753DD), ("pixel_commands", 3), ("sequential_reads", 2),
            ("core_computed_exact", 24), ("core_geometry_exact", 7),
            ("pixel_geometry_exact", 3), ("pixel_radius_exact", 12),
            ("raster_differing_pixels", 141), ("raster_total_pixels", 307200),
            ("raster_threshold_per_mille", 1), ("raster_threshold_pass", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("d3d_nonzero_radius_rejection", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0),
            ("all_four_radius_properties", 1), ("length_percentage_calc", 1),
            ("elliptical_and_circular", 1), ("horizontal_vertical_ltr_rtl", 1),
            ("physical_logical_cascade", 1), ("vertical_percentage_axes", 1),
            ("mixed_length_percentage_calc", 0), ("d3d_nonzero_radius", 0),
            ("general_browser_antialias_parity", 0), ("logical_float_clear_text_align_caption", 0),
            ("complete_css_logical1", 0), ("full_w3c_suite", 0),
            ("font_raster_parity_claimed", 0), ("browser_identical_claimed", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 logical radius manifest mismatch: " + key)
    if fields["profile"] != "CSS_LOGICAL_1_RADII" or fields["status"] != "PASS" or \
            fields["spec_package_fnv1a"] != "0x78547988" or \
            fields["pixel_package_fnv1a"] != "0x54870349" or \
            fields["pixel_scope"] != "nonzero-corners-hard-edge-bounded-antialias" or \
            float(fields["raster_ratio_per_mille"]) > 1.0:
        fail("CSS3 logical radius profile/status/identity mismatch")
    for path, content in generate_logical1_radius_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 logical radius reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "radius-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_LOGICAL_1_RADII" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 109 or \
            evidence["section"] != 115 or evidence["record_bytes"] != 16 or \
            evidence["records"] != 16 or evidence["pixel_records"] != 12 or \
            evidence["negative_manifests"] != 2 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"] or \
            (sys.platform == "win32" and not evidence["d3d_nonzero_radius_rejection"]) or \
            (sys.platform != "win32" and not evidence["d3d_non_windows_rejection"]):
        fail("CSS3 logical radius evidence inventory mismatch")
    for name, key in (("radius", "spec_package"), ("pixel", "pixel_package")):
        binary = (directory / (name + "-v1.athb")).read_bytes()
        expected = evidence[key]
        if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
                expected["sections"] != 36 or expected["sequential_reads"] != 2:
            fail("CSS3 logical radius package identity mismatch: " + name)
    rgba = (directory / "pixel-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or \
            evidence["pixel_package"]["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS3 logical radius RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["core_computed_exact"] != 24 or browser["core_geometry_exact"] != 7 or \
            browser["pixel_geometry_exact"] != 3 or browser["pixel_radius_exact"] != 12 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 141 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 155 or pixel["channel_deltas"] != 423 or \
            pixel["differing_pixels"] * 1000 > pixel["total_pixels"] or not pixel["threshold_pass"]:
        fail("CSS3 logical radius Brave comparison mismatch")
    for name in ("browser-radius", "browser-pixel"):
        metadata = json.loads((directory / (name + ".json")).read_text(encoding="utf-8"))
        browser_png = (directory / (name + ".png")).read_bytes()
        if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
                metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
            fail("CSS3 logical radius Brave capture identity mismatch: " + name)
    scope = evidence["scope"]
    for key in ("all_four_radius_properties", "length_percentage_calc", "elliptical_and_circular",
                "horizontal_vertical_ltr_rtl", "inherit_initial_unset", "physical_logical_cascade",
                "vertical_percentage_axes", "two_read_precomputed_layout"):
        if not scope[key]:
            fail("CSS3 logical radius implemented-scope mismatch: " + key)
    for key in ("mixed_length_percentage_calc", "d3d_nonzero_radius", "general_browser_antialias_parity",
                "logical_float_clear_text_align_caption", "complete_css_logical1", "full_w3c_suite",
                "font_raster_parity_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 logical radius scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_logical_radius_smoke", "athena_css3_logical_radius_disabled_smoke",
                   "athena_css3_logical_radius_pixel_smoke", "athena_css3_logical_radius_d3d11_smoke",
                   "athena_css3_logical_radius_corpus", "athena_implementation_logical1_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 logical radius CTest registration is incomplete: " + target)
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "ATHENA_PACKAGE_SECTION_LOGICAL_RADII_1 = 115" not in header or \
            "ATHENA_LOGICAL1_ENABLED=0" not in cmake:
        fail("CSS3 logical radius section/compile-disabled contract is missing")


def validate_logical1_keywords():
    directory = ROOT / "tests/cases/001265_css3_logical_keywords/golden"
    fields = golden_fields(directory, "keywords-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 109), ("section", 116),
            ("record_bytes", 12), ("records", 28), ("pixel_records", 8), ("negative_manifests", 2),
            ("spec_package_bytes", 14976), ("spec_package_sections", 38), ("spec_commands", 64),
            ("pixel_package_bytes", 7552), ("pixel_package_sections", 37),
            ("rgba_fnv1a", 0x253474C5), ("pixel_commands", 8), ("sequential_reads", 2),
            ("computed_exact", 24), ("caption_chromium_delta", 4),
            ("float_geometry_exact", 5), ("inline_block_geometry_exact", 3),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_per_mille", 1), ("raster_threshold_pass", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0),
            ("all_eight_logical_keywords", 1), ("containing_block_mapping", 1),
            ("physical_logical_cascade", 1), ("vertical_float_bounds", 1),
            ("clear_and_inline_block_baseline", 1), ("caption_chromium_delta", 4),
            ("general_multiline_inline_block", 0), ("vertical_table_layout", 0),
            ("complete_css_logical1", 0), ("full_w3c_suite", 0),
            ("font_raster_parity_claimed", 0), ("browser_identical_claimed", 0)):
        if int(fields[key], 0) != value:
            fail("CSS3 logical keywords manifest mismatch: " + key)
    if fields["profile"] != "CSS_LOGICAL_1_KEYWORDS" or fields["status"] != "PASS" or \
            fields["spec_package_fnv1a"] != "0xBA895A96" or \
            fields["pixel_package_fnv1a"] != "0x5C716418" or \
            fields["pixel_scope"] != "logical-floats-clear-empty-inline-block" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("CSS3 logical keywords profile/status/identity mismatch")
    for path, content in generate_logical1_keywords_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("CSS3 logical keywords reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "keywords-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_LOGICAL_1_KEYWORDS" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 109 or \
            evidence["section"] != 116 or evidence["record_bytes"] != 12 or \
            evidence["records"] != 28 or evidence["pixel_records"] != 8 or \
            evidence["negative_manifests"] != 2 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"] or \
            (sys.platform == "win32" and not evidence["d3d_reference_parity"]) or \
            (sys.platform != "win32" and not evidence["d3d_non_windows_rejection"]):
        fail("CSS3 logical keywords evidence inventory mismatch")
    for name, key in (("keywords", "spec_package"), ("pixel", "pixel_package")):
        binary = (directory / (name + "-v1.athb")).read_bytes()
        expected = evidence[key]
        if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
                expected["sections"] != (38 if name == "keywords" else 37) or expected["sequential_reads"] != 2:
            fail("CSS3 logical keywords package identity mismatch: " + name)
    rgba = (directory / "pixel-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or \
            evidence["pixel_package"]["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("CSS3 logical keywords RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["computed_exact"] != 24 or browser["caption_delta_count"] != 4 or \
            browser["float_geometry_exact"] != 5 or browser["inline_block_geometry_exact"] != 3 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or pixel["channel_deltas"] != 0 or not pixel["threshold_pass"]:
        fail("CSS3 logical keywords Brave comparison mismatch")
    for name in ("browser-keywords", "browser-pixel"):
        metadata = json.loads((directory / (name + ".json")).read_text(encoding="utf-8"))
        browser_png = (directory / (name + ".png")).read_bytes()
        if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
                metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
            fail("CSS3 logical keywords Brave capture identity mismatch: " + name)
    scope = evidence["scope"]
    for key in ("all_eight_logical_keywords", "containing_block_mapping", "physical_logical_cascade",
                "vertical_float_bounds", "clear_and_inline_block_baseline", "two_read_precomputed_layout",
                "caption_chromium_delta_documented"):
        if not scope[key]:
            fail("CSS3 logical keywords implemented-scope mismatch: " + key)
    for key in ("general_multiline_inline_block", "vertical_table_layout", "complete_css_logical1",
                "full_w3c_suite", "font_raster_parity_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("CSS3 logical keywords scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_logical_keywords_smoke", "athena_css3_logical_keywords_disabled_smoke",
                   "athena_css3_logical_keywords_pixel_smoke", "athena_css3_logical_keywords_d3d11_smoke",
                   "athena_css3_logical_keywords_corpus", "athena_implementation_logical1_disabled_cpp11"):
        if target not in cmake:
            fail("CSS3 logical keywords CTest registration is incomplete: " + target)
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "ATHENA_PACKAGE_SECTION_LOGICAL_KEYWORDS_1 = 116" not in header or \
            "ATHENA_LOGICAL1_ENABLED=0" not in cmake:
        fail("CSS3 logical keywords section/compile-disabled contract is missing")


def validate_flexbox1():
    directory = ROOT / "tests/cases/001266_css3_flexbox/golden"
    fields = golden_fields(directory, "core-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("section", 117),
            ("record_bytes", 12), ("records", 34), ("pixel_records", 15), ("negative_manifests", 2),
            ("core_package_bytes", 37056), ("core_package_sections", 33),
            ("pixel_package_bytes", 25024), ("pixel_package_sections", 33),
            ("rgba_fnv1a", 0x272DD595), ("pixel_commands", 45), ("pixel_batches", 45),
            ("pixel_draw_calls", 45), ("sequential_reads", 2), ("core_computed_exact", 34),
            ("pixel_computed_exact", 15), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_per_mille", 1),
            ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0),
            ("both_display_modes", 1), ("four_directions", 1), ("three_wrap_modes", 1),
            ("six_justify_values", 1), ("five_align_item_values", 1),
            ("seven_align_content_values", 1), ("normal_and_css_wide_keywords", 1),
            ("pixel_snapped_solid_rectangles", 1), ("flex_grow_shrink_basis", 0),
            ("item_order_and_align_self", 0), ("intrinsic_auto_container_sizing", 0),
            ("min_max_flex_resolution", 0), ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("font_raster_parity_claimed", 0), ("browser_identical_claimed", 0)):
        if int(fields[key], 0) != value:
            fail("Flexbox manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_CONTAINERS" or fields["status"] != "PASS" or \
            fields["core_package_fnv1a"] != "0x95BEBB32" or \
            fields["pixel_package_fnv1a"] != "0x9B0D346C" or \
            fields["pixel_scope"] != "definite-containers-existing-item-sizes" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Flexbox profile/status/identity mismatch")
    for path, content in generate_flexbox1_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Flexbox reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "core-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_CONTAINERS" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 110 or \
            evidence["section"] != 117 or evidence["record_bytes"] != 12 or \
            evidence["records"] != 34 or evidence["pixel_records"] != 15 or \
            evidence["negative_manifests"] != 2 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"] or not evidence["browser_pixel_exact"] or \
            (sys.platform == "win32" and not evidence["d3d_reference_parity"]) or \
            (sys.platform != "win32" and not evidence["d3d_non_windows_rejection"]):
        fail("Flexbox evidence inventory mismatch")
    for name, key in (("core", "core_package"), ("pixel", "pixel_package")):
        binary = (directory / (name + "-v1.athb")).read_bytes()
        expected = evidence[key]
        if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
                expected["sections"] != 33 or expected["sequential_reads"] != 2:
            fail("Flexbox package identity mismatch: " + name)
    rgba = (directory / "pixel-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or \
            evidence["pixel_package"]["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Flexbox RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["core_computed_exact"] != 34 or browser["pixel_computed_exact"] != 15 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            not browser["chromium_normal_flow_keywords_normalized"] or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or pixel["channel_deltas"] != 0 or not pixel["threshold_pass"]:
        fail("Flexbox Brave comparison mismatch")
    for name in ("browser-core", "browser-pixel"):
        metadata = json.loads((directory / (name + ".json")).read_text(encoding="utf-8"))
        browser_png = (directory / (name + ".png")).read_bytes()
        if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
                metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
            fail("Flexbox Brave capture identity mismatch: " + name)
    scope = evidence["scope"]
    for key in ("both_display_modes", "four_directions", "three_wrap_modes", "six_justify_values",
                "five_align_item_values", "seven_align_content_values", "normal_and_css_wide_keywords",
                "cascade_and_invalid_value_rejection", "pixel_snapped_solid_rectangles",
                "two_read_precomputed_layout"):
        if not scope[key]:
            fail("Flexbox implemented-scope mismatch: " + key)
    for key in ("flex_grow_shrink_basis", "item_order_and_align_self", "intrinsic_auto_container_sizing",
                "min_max_flex_resolution", "complete_css_flexbox1", "full_w3c_suite",
                "font_raster_parity_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("Flexbox scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flexbox_smoke", "athena_css3_flexbox_disabled_smoke",
                   "athena_css3_flexbox_pixel_smoke", "athena_css3_flexbox_d3d11_smoke",
                   "athena_css3_flexbox_corpus", "athena_implementation_flexbox1_disabled_cpp11"):
        if target not in cmake:
            fail("Flexbox CTest registration is incomplete: " + target)
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "ATHENA_PACKAGE_SECTION_FLEX_CONTAINER_1 = 117" not in header or \
            "ATHENA_FLEXBOX1_ENABLED=0" not in cmake:
        fail("Flexbox section/compile-disabled contract is missing")


def validate_flexbox1_items():
    directory = ROOT / "tests/cases/001267_css3_flex_items/golden"
    fields = golden_fields(directory, "core-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("section", 118),
            ("record_bytes", 18), ("records", 37), ("pixel_records", 40), ("flow_records", 9),
            ("negative_manifests", 2), ("core_package_bytes", 17728), ("core_package_sections", 33),
            ("pixel_package_bytes", 25728), ("pixel_package_sections", 33),
            ("rgba_fnv1a", 0xA39F41A5), ("pixel_commands", 39), ("pixel_batches", 39),
            ("pixel_draw_calls", 39), ("sequential_reads", 2), ("core_computed_exact", 37),
            ("flow_computed_exact", 5), ("freeze_rectangles_exact", 3), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_per_mille", 1),
            ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0),
            ("all_item_longhands", 1), ("flex_and_flow_shorthands", 1), ("q8_grow_shrink", 1),
            ("q4_length_percentage_calc_basis", 1), ("stable_order_layout_and_paint", 1),
            ("align_self", 1), ("total_violation_freezing", 1), ("min_max_clamps", 1),
            ("intrinsic_auto_container_sizing", 0), ("general_margin_border_padding", 0),
            ("general_writing_mode_rtl", 0), ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("font_raster_parity_claimed", 0), ("browser_identical_claimed", 0)):
        if int(fields[key], 0) != value:
            fail("Flex items manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_ITEMS" or fields["status"] != "PASS" or \
            fields["core_package_fnv1a"] != "0x241554B2" or \
            fields["pixel_package_fnv1a"] != "0x76C16717" or \
            fields["pixel_scope"] != "grow-shrink-basis-freezing-order-align-self" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Flex items profile/status/identity mismatch")
    for path, content in generate_flexbox1_items_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Flex items reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "core-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_ITEMS" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 110 or \
            evidence["section"] != 118 or evidence["record_bytes"] != 18 or \
            evidence["records"] != 37 or evidence["pixel_records"] != 40 or \
            evidence["flow_records"] != 9 or evidence["negative_manifests"] != 2 or \
            not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"] or not evidence["browser_pixel_exact"] or \
            (sys.platform == "win32" and not evidence["d3d_reference_parity"]) or \
            (sys.platform != "win32" and not evidence["d3d_non_windows_rejection"]):
        fail("Flex items evidence inventory mismatch")
    for name, key in (("core", "core_package"), ("pixel", "pixel_package")):
        binary = (directory / (name + "-v1.athb")).read_bytes()
        expected = evidence[key]
        if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
                expected["sections"] != 33 or expected["sequential_reads"] != 2:
            fail("Flex items package identity mismatch: " + name)
    rgba = (directory / "pixel-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or \
            evidence["pixel_package"]["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Flex items RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["core_computed_exact"] != 37 or browser["flow_computed_exact"] != 5 or \
            browser["freeze_rectangles_exact"] != 3 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or pixel["channel_deltas"] != 0 or not pixel["threshold_pass"]:
        fail("Flex items Brave comparison mismatch")
    for name in ("browser-core", "browser-pixel"):
        metadata = json.loads((directory / (name + ".json")).read_text(encoding="utf-8"))
        browser_png = (directory / (name + ".png")).read_bytes()
        if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
                metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
            fail("Flex items Brave capture identity mismatch: " + name)
    scope = evidence["scope"]
    for key in ("all_item_longhands", "flex_and_flow_shorthands", "q8_grow_shrink",
                "q4_length_percentage_calc_basis", "stable_order_layout_and_paint", "align_self",
                "total_violation_freezing", "min_max_clamps", "two_read_precomputed_layout"):
        if not scope[key]:
            fail("Flex items implemented-scope mismatch: " + key)
    for key in ("intrinsic_auto_container_sizing", "general_margin_border_padding",
                "general_writing_mode_rtl", "complete_css_flexbox1", "full_w3c_suite",
                "font_raster_parity_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("Flex items scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_items_smoke", "athena_css3_flex_items_disabled_smoke",
                   "athena_css3_flex_items_pixel_smoke", "athena_css3_flex_items_d3d11_smoke",
                   "athena_css3_flex_items_corpus"):
        if target not in cmake:
            fail("Flex items CTest registration is incomplete: " + target)
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "ATHENA_PACKAGE_SECTION_FLEX_ITEM_1 = 118" not in header or \
            "ATHENA_FLEXBOX1_ENABLED=0" not in cmake:
        fail("Flex items section/compile-disabled contract is missing")


def validate_flexbox1_intrinsic():
    directory = ROOT / "tests/cases/001268_css3_flex_intrinsic/golden"
    fields = golden_fields(directory, "intrinsic-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 11),
            ("item_records", 24), ("negative_manifests", 2), ("package_bytes", 22400),
            ("package_sections", 34), ("rgba_fnv1a", 0x9139CE75), ("sequential_reads", 2),
            ("browser_rectangles_exact", 23), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_per_mille", 1),
            ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0),
            ("empty_and_nested_auto_items", 1), ("inline_absolute_shrink_to_fit", 1),
            ("row_column_auto_containers", 1), ("wrap_auto_cross_sizes", 1),
            ("content_and_border_box_basis", 1), ("border_padding_margins", 1),
            ("min_max_clamps", 1), ("intrinsic_text_shaping", 0), ("general_writing_mode_rtl", 0),
            ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("font_raster_parity_claimed", 0), ("browser_identical_claimed", 0)):
        if int(fields[key], 0) != value:
            fail("Intrinsic manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_INTRINSIC" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x1DE087FE" or \
            fields["pixel_scope"] != "text-free-intrinsic-box-model" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Intrinsic profile/status/identity mismatch")
    for path, content in generate_flexbox1_intrinsic_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Intrinsic reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "intrinsic-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_INTRINSIC" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 110 or \
            evidence["container_records"] != 11 or evidence["item_records"] != 24 or \
            evidence["negative_manifests"] != 2 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"] or not evidence["browser_pixel_exact"] or \
            (sys.platform == "win32" and not evidence["d3d_reference_parity"]) or \
            (sys.platform != "win32" and not evidence["d3d_non_windows_rejection"]):
        fail("Intrinsic evidence inventory mismatch")
    binary = (directory / "intrinsic-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 34 or expected["sequential_reads"] != 2:
        fail("Intrinsic package identity mismatch")
    rgba = (directory / "intrinsic-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Intrinsic RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 23 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or pixel["channel_deltas"] != 0 or not pixel["threshold_pass"]:
        fail("Intrinsic Brave comparison mismatch")
    metadata = json.loads((directory / "browser-intrinsic.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-intrinsic.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Intrinsic Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("empty_and_nested_auto_items", "inline_absolute_shrink_to_fit",
                "row_column_auto_containers", "wrap_auto_cross_sizes", "content_and_border_box_basis",
                "border_padding_margins", "min_max_clamps", "two_read_precomputed_layout"):
        if not scope[key]:
            fail("Intrinsic implemented-scope mismatch: " + key)
    for key in ("intrinsic_text_shaping", "general_writing_mode_rtl", "complete_css_flexbox1",
                "full_w3c_suite", "font_raster_parity_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("Intrinsic scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_intrinsic_smoke", "athena_css3_flex_intrinsic_d3d11_smoke",
                   "athena_css3_flex_intrinsic_corpus"):
        if target not in cmake:
            fail("Intrinsic CTest registration is incomplete: " + target)
    if "ATHENA_PACKAGE_SECTION_FLEX_ITEM_1 = 118" not in (ROOT / "athena.h").read_text(encoding="utf-8"):
        fail("Intrinsic item section contract is missing")


def validate_flexbox1_writing():
    directory = ROOT / "tests/cases/001269_css3_flex_writing/golden"
    fields = golden_fields(directory, "writing-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 13),
            ("item_records", 33), ("named_rectangles", 46), ("text_runs", 9), ("glyphs", 20),
            ("commands", 42), ("batches", 42), ("draw_calls", 42), ("negative_manifests", 2),
            ("package_bytes", 45696), ("package_sections", 35), ("rgba_fnv1a", 0x6C285765),
            ("sequential_reads", 2), ("browser_rectangles_exact", 46), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_per_mille", 1),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("horizontal_rtl_and_reverse", 1),
            ("vertical_lr_rl_row_column", 1), ("ahem_intrinsic_row_column", 1),
            ("baseline_alignment", 1), ("vertical_unwrapped_word", 1),
            ("feature_bitmap_metrics_validation", 1), ("general_text_shaping", 0),
            ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("font_raster_parity_claimed", 0), ("browser_identical_claimed", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Flex writing manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_WRITING_TEXT" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x406FE355" or \
            fields["pixel_scope"] != "writing-rtl-ahem-geometry-transparent-text" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Flex writing profile/status/identity mismatch")
    for path, content in generate_flexbox1_writing_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Flex writing reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "writing-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_WRITING_TEXT" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 110 or \
            evidence["container_records"] != 13 or evidence["item_records"] != 33 or \
            evidence["named_rectangles"] != 46 or evidence["text_runs"] != 9 or \
            evidence["glyphs"] != 20 or evidence["commands"] != 42 or evidence["batches"] != 42 or \
            evidence["draw_calls"] != 42 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"] or not evidence["browser_pixel_exact"] or \
            (sys.platform == "win32" and not evidence["d3d_reference_parity"]) or \
            (sys.platform != "win32" and not evidence["d3d_non_windows_rejection"]):
        fail("Flex writing evidence inventory mismatch")
    binary = (directory / "writing-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 35 or expected["sequential_reads"] != 2:
        fail("Flex writing package identity mismatch")
    rgba = (directory / "writing-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Flex writing RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 46 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or pixel["channel_deltas"] != 0 or not pixel["threshold_pass"]:
        fail("Flex writing Brave comparison mismatch")
    metadata = json.loads((directory / "browser-writing.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-writing.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Flex writing Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("horizontal_rtl_and_reverse", "vertical_lr_rl_row_column",
                "logical_physical_auto_dimensions", "ahem_intrinsic_row_column", "baseline_alignment",
                "vertical_unwrapped_word_and_sideways_glyphs", "feature_bitmap_metrics_validation",
                "two_read_precomputed_layout"):
        if not scope[key]:
            fail("Flex writing implemented-scope mismatch: " + key)
    for key in ("general_text_shaping", "complete_css_flexbox1", "full_w3c_suite",
                "font_raster_parity_claimed", "browser_identical_claimed"):
        if scope[key]:
            fail("Flex writing scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_writing_smoke", "athena_css3_flex_writing_d3d11_smoke",
                   "athena_css3_flex_writing_corpus"):
        if target not in cmake:
            fail("Flex writing CTest registration is incomplete: " + target)
    if "flexbox1_metrics" not in (ROOT / "athena.h").read_text(encoding="utf-8"):
        fail("Flex writing text-metric validation is missing")


def validate_flexbox1_min_size():
    directory = ROOT / "tests/cases/001270_css3_flex_min_size/golden"
    fields = golden_fields(directory, "min-size-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 9),
            ("item_records", 10), ("named_rectangles", 19), ("text_runs", 10), ("glyphs", 40),
            ("commands", 20), ("batches", 18), ("draw_calls", 18), ("negative_manifests", 2),
            ("package_bytes", 34880), ("package_sections", 34), ("rgba_fnv1a", 0xE0B16FB5),
            ("sequential_reads", 2), ("browser_rectangles_exact", 19), ("browser_glyphs_exact", 40),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("default_auto_record_absence", 1),
            ("text_min_content", 1), ("specified_size_suggestion", 1), ("max_clamp", 1),
            ("zero_basis_automatic_min", 1), ("explicit_min_zero_and_length", 1),
            ("nested_column_min_height", 1), ("ahem_word_reflow", 1),
            ("scroll_container_automatic_min", 0), ("general_text_shaping", 0),
            ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Flex min-size manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_AUTOMATIC_MIN_SIZE" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xB91D61CD" or \
            fields["pixel_scope"] != "automatic-min-size-ahem-geometry-transparent-text" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Flex min-size profile/status/identity mismatch")
    for path, content in generate_flexbox1_min_size_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Flex min-size reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "min-size-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_AUTOMATIC_MIN_SIZE" or \
            evidence["status"] != "PASS" or evidence["container_records"] != 9 or \
            evidence["item_records"] != 10 or evidence["named_rectangles"] != 19 or \
            evidence["text_runs"] != 10 or evidence["glyphs"] != 40 or evidence["commands"] != 20 or \
            evidence["batches"] != 18 or evidence["draw_calls"] != 18 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"]:
        fail("Flex min-size evidence inventory mismatch")
    binary = (directory / "min-size-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 34 or expected["sequential_reads"] != 2:
        fail("Flex min-size package identity mismatch")
    rgba = (directory / "min-size-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Flex min-size RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 19 or browser["glyphs_exact"] != 40 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Flex min-size Brave comparison mismatch")
    metadata = json.loads((directory / "browser-min-size.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-min-size.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest() or \
            len(metadata["text_metrics"]) == 0:
        fail("Flex min-size Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("default_auto_record_absence", "text_min_content", "specified_size_suggestion",
                "max_clamp", "zero_basis_automatic_min", "explicit_min_zero_and_length",
                "nested_column_min_height", "ahem_word_reflow"):
        if not scope[key]:
            fail("Flex min-size implemented-scope mismatch: " + key)
    for key in ("scroll_container_automatic_min", "general_text_shaping", "complete_css_flexbox1",
                "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Flex min-size scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_min_size_smoke", "athena_css3_flex_min_size_d3d11_smoke",
                   "athena_css3_flex_min_size_corpus"):
        if target not in cmake:
            fail("Flex min-size CTest registration is incomplete: " + target)
    if "flexbox1_minimum_clamp" not in (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8"):
        fail("Flex automatic minimum implementation is missing")


def validate_flexbox1_margins():
    directory = ROOT / "tests/cases/001271_css3_flex_margins/golden"
    fields = golden_fields(directory, "margins-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 11),
            ("item_records", 12), ("named_rectangles", 23), ("commands", 12),
            ("batches", 12), ("draw_calls", 12), ("negative_manifests", 2),
            ("package_bytes", 12544), ("package_sections", 33), ("rgba_fnv1a", 0x2A7F77C5),
            ("sequential_reads", 2), ("browser_rectangles_exact", 23), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("main_auto_start_end_both", 1), ("cross_auto_start_end_both", 1),
            ("auto_slot_equal_distribution", 1), ("negative_free_space", 1),
            ("row_reverse_auto_margin", 1), ("percentage_intrinsic_container", 1),
            ("calc_intrinsic_container", 1), ("vertical_auto_margins", 0),
            ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Flex margins manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_AUTO_MARGINS" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x441AFCDF" or \
            fields["pixel_scope"] != "auto-margins-and-intrinsic-percentage-basis" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Flex margins profile/status/identity mismatch")
    for path, content in generate_flexbox1_margins_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Flex margins reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "margins-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_AUTO_MARGINS" or \
            evidence["status"] != "PASS" or evidence["container_records"] != 11 or \
            evidence["item_records"] != 12 or evidence["named_rectangles"] != 23 or \
            evidence["commands"] != 12 or evidence["batches"] != 12 or evidence["draw_calls"] != 12 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Flex margins evidence inventory mismatch")
    binary = (directory / "margins-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 33 or expected["sequential_reads"] != 2:
        fail("Flex margins package identity mismatch")
    rgba = (directory / "margins-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Flex margins RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 23 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Flex margins Brave comparison mismatch")
    metadata = json.loads((directory / "browser-margins.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-margins.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Flex margins Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("main_auto_start_end_both", "cross_auto_start_end_both", "auto_slot_equal_distribution",
                "negative_free_space", "row_reverse_auto_margin", "percentage_intrinsic_container",
                "calc_intrinsic_container"):
        if not scope[key]:
            fail("Flex margins implemented-scope mismatch: " + key)
    for key in ("vertical_auto_margins", "complete_css_flexbox1", "full_w3c_suite",
                "browser_identical_claimed"):
        if scope[key]:
            fail("Flex margins scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_margins_smoke", "athena_css3_flex_margins_d3d11_smoke",
                   "athena_css3_flex_margins_corpus"):
        if target not in cmake:
            fail("Flex margins CTest registration is incomplete: " + target)
    if "flexbox1_auto_sides" not in (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8"):
        fail("Flex auto-margin implementation is missing")


def validate_flexbox1_vertical_margins():
    directory = ROOT / "tests/cases/001272_css3_flex_vertical_margins/golden"
    fields = golden_fields(directory, "vertical-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 8),
            ("item_records", 8), ("named_rectangles", 16), ("commands", 8), ("batches", 8),
            ("draw_calls", 8), ("negative_manifests", 2), ("package_bytes", 10112),
            ("package_sections", 34), ("rgba_fnv1a", 0xD41B8BC5), ("sequential_reads", 2),
            ("browser_rectangles_exact", 16), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("vertical_lr_rl_main_auto", 1), ("vertical_cross_auto", 1),
            ("vertical_column_auto", 1), ("vertical_rtl_auto_start", 1),
            ("vertical_row_reverse_auto_start", 1), ("anonymous_items", 0),
            ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Vertical margins manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_VERTICAL_AUTO_MARGINS" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xEB3C9D7F" or \
            fields["pixel_scope"] != "vertical-main-cross-auto-margins" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Vertical margins profile/status/identity mismatch")
    for path, content in generate_flexbox1_vertical_margins_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Vertical margins reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "vertical-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_VERTICAL_AUTO_MARGINS" or \
            evidence["status"] != "PASS" or evidence["container_records"] != 8 or \
            evidence["item_records"] != 8 or evidence["named_rectangles"] != 16 or \
            evidence["commands"] != 8 or evidence["batches"] != 8 or evidence["draw_calls"] != 8 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Vertical margins evidence inventory mismatch")
    binary = (directory / "vertical-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 34 or expected["sequential_reads"] != 2:
        fail("Vertical margins package identity mismatch")
    rgba = (directory / "vertical-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Vertical margins RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 16 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Vertical margins Brave comparison mismatch")
    metadata = json.loads((directory / "browser-vertical.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-vertical.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Vertical margins Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("vertical_lr_rl_main_auto", "vertical_cross_auto", "vertical_column_auto",
                "vertical_rtl_auto_start", "vertical_row_reverse_auto_start"):
        if not scope[key]:
            fail("Vertical margins implemented-scope mismatch: " + key)
    for key in ("anonymous_items", "complete_css_flexbox1", "full_w3c_suite",
                "browser_identical_claimed"):
        if scope[key]:
            fail("Vertical margins scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_vertical_margins_smoke", "athena_css3_flex_vertical_margins_d3d11_smoke",
                   "athena_css3_flex_vertical_margins_corpus"):
        if target not in cmake:
            fail("Vertical margins CTest registration is incomplete: " + target)
    if "main_block_reverse" not in (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8"):
        fail("Vertical auto-margin implementation is missing")


def validate_flexbox1_anonymous():
    directory = ROOT / "tests/cases/001273_css3_flex_anonymous/golden"
    fields = golden_fields(directory, "anonymous-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 4),
            ("element_item_records", 4), ("anonymous_items", 6), ("named_rectangles", 8),
            ("text_runs", 7), ("glyphs", 15), ("commands", 11), ("batches", 10),
            ("draw_calls", 10), ("negative_manifests", 2), ("package_bytes", 29120),
            ("package_sections", 34), ("rgba_fnv1a", 0xB65008C5), ("sequential_reads", 2),
            ("browser_rectangles_exact", 8), ("browser_glyphs_exact", 15),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("direct_text_before_after_elements", 1),
            ("anonymous_wrap_cross_size", 1), ("anonymous_baseline", 1), ("anonymous_column", 1),
            ("scratch_only_anonymous_boxes", 1), ("general_inline_sequence_wrapping", 0),
            ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Anonymous manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_ANONYMOUS_ITEMS" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x57B08503" or \
            fields["pixel_scope"] != "anonymous-text-geometry-transparent-glyphs" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Anonymous profile/status/identity mismatch")
    for path, content in generate_flexbox1_anonymous_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Anonymous reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "anonymous-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_ANONYMOUS_ITEMS" or \
            evidence["status"] != "PASS" or evidence["container_records"] != 4 or \
            evidence["element_item_records"] != 4 or evidence["anonymous_items"] != 6 or \
            evidence["named_rectangles"] != 8 or evidence["text_runs"] != 7 or \
            evidence["glyphs"] != 15 or evidence["commands"] != 11 or evidence["batches"] != 10 or \
            evidence["draw_calls"] != 10 or not evidence["browser_pixel_exact"] or \
            not evidence["deterministic_repeated_bake"] or not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"]:
        fail("Anonymous evidence inventory mismatch")
    binary = (directory / "anonymous-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 34 or expected["sequential_reads"] != 2:
        fail("Anonymous package identity mismatch")
    rgba = (directory / "anonymous-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Anonymous RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 8 or browser["glyphs_exact"] != 15 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Anonymous Brave comparison mismatch")
    metadata = json.loads((directory / "browser-anonymous.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-anonymous.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest() or not metadata["text_metrics"]:
        fail("Anonymous Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("direct_text_before_after_elements", "anonymous_wrap_cross_size", "anonymous_baseline",
                "anonymous_column", "scratch_only_anonymous_boxes"):
        if not scope[key]:
            fail("Anonymous implemented-scope mismatch: " + key)
    for key in ("general_inline_sequence_wrapping", "complete_css_flexbox1", "full_w3c_suite",
                "browser_identical_claimed"):
        if scope[key]:
            fail("Anonymous scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_anonymous_smoke", "athena_css3_flex_anonymous_d3d11_smoke",
                   "athena_css3_flex_anonymous_corpus"):
        if target not in cmake:
            fail("Anonymous CTest registration is incomplete: " + target)
    if "flexbox1_anonymous_box" not in (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8"):
        fail("Anonymous item implementation is missing")


def validate_flexbox1_baselines():
    directory = ROOT / "tests/cases/001274_css3_flex_baselines/golden"
    fields = golden_fields(directory, "baselines-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 5),
            ("item_records", 10), ("named_rectangles", 15), ("text_runs", 13), ("glyphs", 13),
            ("commands", 22), ("batches", 18), ("draw_calls", 18), ("negative_manifests", 2),
            ("package_bytes", 32896), ("package_sections", 36), ("rgba_fnv1a", 0x470D24C5),
            ("sequential_reads", 2), ("browser_rectangles_exact", 15), ("browser_glyphs_exact", 13),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("first_baseline_alias", 1),
            ("last_baseline_descent", 1), ("align_self_override", 1),
            ("last_baseline_inheritance", 1), ("multiple_line_text", 1), ("empty_box_fallback", 1),
            ("br_subtree_relocation", 1), ("general_inline_sequence_wrapping", 0),
            ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Baselines manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_BASELINE_SETS" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xA0178CC7" or \
            fields["pixel_scope"] != "first-last-baseline-geometry-transparent-glyphs" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Baselines profile/status/identity mismatch")
    for path, content in generate_flexbox1_baselines_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Baselines reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "baselines-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_BASELINE_SETS" or \
            evidence["status"] != "PASS" or evidence["container_records"] != 5 or \
            evidence["item_records"] != 10 or evidence["named_rectangles"] != 15 or \
            evidence["text_runs"] != 13 or evidence["glyphs"] != 13 or evidence["commands"] != 22 or \
            evidence["batches"] != 18 or evidence["draw_calls"] != 18 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Baselines evidence inventory mismatch")
    binary = (directory / "baselines-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 36 or expected["sequential_reads"] != 2:
        fail("Baselines package identity mismatch")
    rgba = (directory / "baselines-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Baselines RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 15 or browser["glyphs_exact"] != 13 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Baselines Brave comparison mismatch")
    metadata = json.loads((directory / "browser-baselines.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-baselines.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest() or not metadata["text_metrics"]:
        fail("Baselines Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("first_baseline_alias", "last_baseline_descent", "align_self_override",
                "last_baseline_inheritance", "multiple_line_text", "empty_box_fallback",
                "br_subtree_relocation"):
        if not scope[key]:
            fail("Baselines implemented-scope mismatch: " + key)
    for key in ("general_inline_sequence_wrapping", "complete_css_flexbox1", "full_w3c_suite",
                "browser_identical_claimed"):
        if scope[key]:
            fail("Baselines scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_baselines_smoke", "athena_css3_flex_baselines_d3d11_smoke",
                   "athena_css3_flex_baselines_corpus"):
        if target not in cmake:
            fail("Baselines CTest registration is incomplete: " + target)
    if "flexbox1_baseline" not in (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8"):
        fail("Baseline implementation is missing")


def validate_flexbox1_static_position():
    directory = ROOT / "tests/cases/001275_css3_flex_static_position/golden"
    fields = golden_fields(directory, "static-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 7),
            ("flex_item_records", 1), ("out_of_flow_items", 14), ("named_rectangles", 15),
            ("commands", 8), ("batches", 8), ("draw_calls", 8), ("negative_manifests", 2),
            ("package_bytes", 8448), ("package_sections", 33), ("rgba_fnv1a", 0x586A24E5),
            ("sequential_reads", 2), ("browser_rectangles_exact", 15), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("absolute_out_of_flow", 1), ("static_center_end_start", 1),
            ("space_around_single_item", 1), ("specified_insets", 1),
            ("row_reverse_static_start", 1), ("fixed_excluded_and_sibling", 1),
            ("vertical_static_position", 0), ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Static position manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_STATIC_POSITION" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x58B0A501" or \
            fields["pixel_scope"] != "horizontal-static-position-rectangles" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Static position profile/status/identity mismatch")
    for path, content in generate_flexbox1_static_position_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Static position reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "static-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_STATIC_POSITION" or \
            evidence["status"] != "PASS" or evidence["container_records"] != 7 or \
            evidence["flex_item_records"] != 1 or evidence["out_of_flow_items"] != 14 or \
            evidence["named_rectangles"] != 15 or evidence["commands"] != 8 or \
            evidence["batches"] != 8 or evidence["draw_calls"] != 8 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Static position evidence inventory mismatch")
    binary = (directory / "static-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 33 or expected["sequential_reads"] != 2:
        fail("Static position package identity mismatch")
    rgba = (directory / "static-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Static position RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 15 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Static position Brave comparison mismatch")
    metadata = json.loads((directory / "browser-static.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-static.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Static position Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("absolute_out_of_flow", "static_center_end_start", "space_around_single_item",
                "specified_insets", "row_reverse_static_start", "fixed_excluded_and_sibling"):
        if not scope[key]:
            fail("Static position implemented-scope mismatch: " + key)
    for key in ("vertical_static_position", "complete_css_flexbox1", "full_w3c_suite",
                "browser_identical_claimed"):
        if scope[key]:
            fail("Static position scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_static_position_smoke", "athena_css3_flex_static_position_d3d11_smoke",
                   "athena_css3_flex_static_position_corpus"):
        if target not in cmake:
            fail("Static position CTest registration is incomplete: " + target)
    if "flexbox1_static_position" not in (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8"):
        fail("Static position implementation is missing")


def validate_flexbox1_scroll():
    directory = ROOT / "tests/cases/001276_css3_flex_scroll_min/golden"
    fields = golden_fields(directory, "scroll-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 9),
            ("item_records", 9), ("overflow_records", 26), ("clip_records", 8),
            ("named_rectangles", 18), ("text_runs", 11), ("glyphs", 39),
            ("zero_main_size_items", 7), ("content_minimum_items", 2), ("commands", 13),
            ("batches", 11), ("draw_calls", 4), ("negative_manifests", 2),
            ("package_bytes", 34432), ("package_sections", 37), ("rgba_fnv1a", 0xBB21DBC5),
            ("sequential_reads", 2), ("browser_rectangles_exact", 18), ("browser_glyphs_exact", 39),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("scroll_container_zero", 1),
            ("axis_specific_overflow", 1), ("clip_retains_content_minimum", 1),
            ("column_main_axis", 1), ("single_axis_hidden_computes_other_auto", 1),
            ("background_clip_lookup_reuse", 1), ("complete_intrinsic_contributions", 0),
            ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Scroll minimum manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_SCROLL_MINIMUM" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x3FB16F4D" or \
            fields["pixel_scope"] != "scroll-container-automatic-minimum-transparent-glyphs" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Scroll minimum profile/status/identity mismatch")
    for path, content in generate_flexbox1_scroll_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Scroll minimum reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "scroll-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_SCROLL_MINIMUM" or \
            evidence["status"] != "PASS" or evidence["container_records"] != 9 or \
            evidence["item_records"] != 9 or evidence["overflow_records"] != 26 or \
            evidence["clip_records"] != 8 or evidence["named_rectangles"] != 18 or \
            evidence["text_runs"] != 11 or evidence["glyphs"] != 39 or evidence["commands"] != 13 or \
            evidence["batches"] != 11 or evidence["draw_calls"] != 4 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Scroll minimum evidence inventory mismatch")
    binary = (directory / "scroll-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 37 or expected["sequential_reads"] != 2:
        fail("Scroll minimum package identity mismatch")
    rgba = (directory / "scroll-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Scroll minimum RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 18 or browser["glyphs_exact"] != 39 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Scroll minimum Brave comparison mismatch")
    metadata = json.loads((directory / "browser-scroll.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-scroll.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Scroll minimum Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("scroll_container_zero", "axis_specific_overflow", "clip_retains_content_minimum",
                "column_main_axis", "single_axis_hidden_computes_other_auto", "background_clip_lookup_reuse"):
        if not scope[key]:
            fail("Scroll minimum implemented-scope mismatch: " + key)
    for key in ("complete_intrinsic_contributions", "complete_css_flexbox1", "full_w3c_suite",
                "browser_identical_claimed"):
        if scope[key]:
            fail("Scroll minimum scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_scroll_smoke", "athena_css3_flex_scroll_d3d11_smoke",
                   "athena_css3_flex_scroll_corpus"):
        if target not in cmake:
            fail("Scroll minimum CTest registration is incomplete: " + target)
    baker = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    if "flexbox1_scroll_container" not in baker or "clip_order_closed" not in baker:
        fail("Scroll minimum implementation is missing")


def validate_flexbox1_content_basis():
    directory = ROOT / "tests/cases/001277_css3_flex_content_basis/golden"
    fields = golden_fields(directory, "content-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 8),
            ("item_records", 8), ("clip_records", 8), ("named_rectangles", 16),
            ("text_runs", 24), ("glyphs", 40), ("min_content_records", 4),
            ("max_content_records", 4), ("specified_override_checks", 2), ("shrink_checks", 2),
            ("clamp_checks", 2), ("commands", 32), ("batches", 16), ("draw_calls", 16),
            ("negative_manifests", 2), ("package_bytes", 34304), ("package_sections", 37),
            ("rgba_fnv1a", 0xFDB0AAC5), ("sequential_reads", 2),
            ("browser_rectangles_exact", 16), ("browser_glyphs_exact", 40),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("min_content_basis", 1),
            ("max_content_basis", 1), ("specified_width_ignored", 1), ("shrink_resolution", 1),
            ("min_max_clamps", 1), ("unwrapped_max_content_measurement", 1),
            ("soft_wrap_reflow", 1), ("column_intrinsic_basis", 0),
            ("nested_intrinsic_contributions", 0), ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Content basis manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_CONTENT_BASIS" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xC69B9368" or \
            fields["pixel_scope"] != "horizontal-min-max-content-basis-transparent-glyphs" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Content basis profile/status/identity mismatch")
    for path, content in generate_flexbox1_content_basis_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Content basis reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "content-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_CONTENT_BASIS" or \
            evidence["status"] != "PASS" or evidence["container_records"] != 8 or \
            evidence["item_records"] != 8 or evidence["clip_records"] != 8 or \
            evidence["named_rectangles"] != 16 or evidence["text_runs"] != 24 or \
            evidence["glyphs"] != 40 or evidence["commands"] != 32 or evidence["batches"] != 16 or \
            evidence["draw_calls"] != 16 or not evidence["browser_pixel_exact"] or \
            not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Content basis evidence inventory mismatch")
    binary = (directory / "content-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 37 or expected["sequential_reads"] != 2:
        fail("Content basis package identity mismatch")
    rgba = (directory / "content-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Content basis RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 16 or browser["glyphs_exact"] != 40 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Content basis Brave comparison mismatch")
    metadata = json.loads((directory / "browser-content.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-content.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Content basis Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("min_content_basis", "max_content_basis", "specified_width_ignored",
                "shrink_resolution", "min_max_clamps", "unwrapped_max_content_measurement", "soft_wrap_reflow"):
        if not scope[key]:
            fail("Content basis implemented-scope mismatch: " + key)
    for key in ("column_intrinsic_basis", "nested_intrinsic_contributions", "complete_css_flexbox1",
                "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Content basis scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_content_basis_smoke", "athena_css3_flex_content_basis_d3d11_smoke",
                   "athena_css3_flex_content_basis_corpus"):
        if target not in cmake:
            fail("Content basis CTest registration is incomplete: " + target)
    baker = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "flexbox1_text_maximum" not in baker or "flexbox1_min_content" not in baker or \
            "ATHENA_CSS3_FLEX_BASIS_MIN_CONTENT = 5" not in header or \
            "ATHENA_CSS3_FLEX_BASIS_MAX_CONTENT = 6" not in header:
        fail("Content basis implementation is missing")


def validate_flexbox1_column_content():
    directory = ROOT / "tests/cases/001278_css3_flex_column_content/golden"
    fields = golden_fields(directory, "column-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 6),
            ("item_records", 6), ("clip_records", 6), ("named_rectangles", 12),
            ("text_runs", 18), ("glyphs", 30), ("min_content_records", 3),
            ("max_content_records", 3), ("specified_override_checks", 2), ("clamp_checks", 2),
            ("commands", 24), ("batches", 12), ("draw_calls", 12), ("negative_manifests", 2),
            ("package_bytes", 32064), ("package_sections", 37), ("rgba_fnv1a", 0xA1156A85),
            ("sequential_reads", 2), ("browser_rectangles_exact", 12), ("browser_glyphs_exact", 30),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("column_min_content_basis", 1),
            ("column_max_content_basis", 1), ("specified_height_ignored", 1), ("min_max_clamps", 1),
            ("soft_run_block_extent", 1), ("final_glyph_reflow", 1),
            ("nested_intrinsic_contributions", 0), ("general_vertical_writing", 0),
            ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Column content manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_COLUMN_CONTENT" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x26349C5B" or \
            fields["pixel_scope"] != "column-min-max-content-block-extent-transparent-glyphs" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Column content profile/status/identity mismatch")
    for path, content in generate_flexbox1_column_content_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Column content reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "column-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_COLUMN_CONTENT" or \
            evidence["status"] != "PASS" or evidence["container_records"] != 6 or \
            evidence["item_records"] != 6 or evidence["clip_records"] != 6 or \
            evidence["named_rectangles"] != 12 or evidence["text_runs"] != 18 or \
            evidence["glyphs"] != 30 or evidence["commands"] != 24 or evidence["batches"] != 12 or \
            evidence["draw_calls"] != 12 or not evidence["browser_pixel_exact"] or \
            not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Column content evidence inventory mismatch")
    binary = (directory / "column-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 37 or expected["sequential_reads"] != 2:
        fail("Column content package identity mismatch")
    rgba = (directory / "column-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Column content RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 12 or browser["glyphs_exact"] != 30 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Column content Brave comparison mismatch")
    metadata = json.loads((directory / "browser-column.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-column.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Column content Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("column_min_content_basis", "column_max_content_basis", "specified_height_ignored",
                "min_max_clamps", "soft_run_block_extent", "final_glyph_reflow"):
        if not scope[key]:
            fail("Column content implemented-scope mismatch: " + key)
    for key in ("nested_intrinsic_contributions", "general_vertical_writing", "complete_css_flexbox1",
                "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Column content scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_column_content_smoke", "athena_css3_flex_column_content_d3d11_smoke",
                   "athena_css3_flex_column_content_corpus"):
        if target not in cmake:
            fail("Column content CTest registration is incomplete: " + target)
    if "flexbox1_text_block_extent" not in (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8"):
        fail("Column content implementation is missing")


def validate_flexbox1_nested_content():
    directory = ROOT / "tests/cases/001279_css3_flex_nested_content/golden"
    fields = golden_fields(directory, "nested-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 6),
            ("item_records", 6), ("clip_records", 8), ("named_rectangles", 21),
            ("text_runs", 19), ("glyphs", 31), ("commands", 34), ("batches", 22),
            ("draw_calls", 22), ("negative_manifests", 2), ("package_bytes", 35520),
            ("package_sections", 38), ("rgba_fnv1a", 0x3DB29285), ("sequential_reads", 2),
            ("browser_rectangles_exact", 21), ("browser_glyphs_exact", 31),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("nested_box_model_contributions", 1),
            ("specified_sibling_contributions", 1), ("nested_max_clamp", 1),
            ("column_contribution_sum", 1), ("nested_relayout_and_reflow", 1),
            ("inherited_text_clips", 1), ("deep_inline_sequences", 0),
            ("general_vertical_writing", 0), ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Nested content manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_NESTED_CONTENT" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x307A431A" or \
            fields["pixel_scope"] != "nested-intrinsic-box-model-transparent-glyphs" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Nested content profile/status/identity mismatch")
    for path, content in generate_flexbox1_nested_content_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Nested content reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "nested-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_NESTED_CONTENT" or \
            evidence["status"] != "PASS" or evidence["container_records"] != 6 or \
            evidence["item_records"] != 6 or evidence["clip_records"] != 8 or \
            evidence["named_rectangles"] != 21 or evidence["text_runs"] != 19 or \
            evidence["glyphs"] != 31 or evidence["commands"] != 34 or evidence["batches"] != 22 or \
            evidence["draw_calls"] != 22 or not evidence["browser_pixel_exact"] or \
            not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Nested content evidence inventory mismatch")
    binary = (directory / "nested-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 38 or expected["sequential_reads"] != 2:
        fail("Nested content package identity mismatch")
    rgba = (directory / "nested-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Nested content RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 21 or browser["glyphs_exact"] != 31 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Nested content Brave comparison mismatch")
    metadata = json.loads((directory / "browser-nested.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-nested.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Nested content Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("nested_box_model_contributions", "specified_sibling_contributions", "nested_max_clamp",
                "column_contribution_sum", "nested_relayout_and_reflow", "inherited_text_clips"):
        if not scope[key]:
            fail("Nested content implemented-scope mismatch: " + key)
    for key in ("deep_inline_sequences", "general_vertical_writing", "complete_css_flexbox1",
                "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Nested content scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_nested_content_smoke", "athena_css3_flex_nested_content_d3d11_smoke",
                   "athena_css3_flex_nested_content_corpus"):
        if target not in cmake:
            fail("Nested content CTest registration is incomplete: " + target)
    if "flexbox1_nested_layout" not in (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8"):
        fail("Nested content implementation is missing")


def validate_flexbox1_inline_sequence():
    directory = ROOT / "tests/cases/001280_css3_flex_inline_sequence/golden"
    fields = golden_fields(directory, "inline-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 6),
            ("item_records", 6), ("clip_records", 8), ("named_rectangles", 20),
            ("text_runs", 24), ("glyphs", 52), ("commands", 40), ("batches", 32),
            ("draw_calls", 32), ("negative_manifests", 2), ("package_bytes", 35904),
            ("package_sections", 38), ("rgba_fnv1a", 0xBD79BF85), ("sequential_reads", 2),
            ("browser_rectangles_exact", 20), ("browser_non_whitespace_glyphs_exact", 40),
            ("collapsed_whitespace_records", 12), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("inline_max_content_sum", 1), ("inline_block_box_model", 1),
            ("trailing_space_contribution", 1), ("inline_baseline_alignment", 1),
            ("inline_wrap_reflow", 1), ("visible_overflow_without_background_clip", 1),
            ("collapsed_whitespace_reviewed", 1), ("deep_nested_inline_sequences", 0),
            ("general_vertical_writing", 0), ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Inline sequence manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_INLINE_SEQUENCE" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xF9C11252" or \
            fields["pixel_scope"] != "mixed-inline-sequence-transparent-glyphs" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Inline sequence profile/status/identity mismatch")
    for path, content in generate_flexbox1_inline_sequence_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Inline sequence reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "inline-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_INLINE_SEQUENCE" or \
            evidence["status"] != "PASS" or evidence["container_records"] != 6 or \
            evidence["item_records"] != 6 or evidence["clip_records"] != 8 or \
            evidence["named_rectangles"] != 20 or evidence["text_runs"] != 24 or \
            evidence["glyphs"] != 52 or evidence["commands"] != 40 or evidence["batches"] != 32 or \
            evidence["draw_calls"] != 32 or not evidence["browser_pixel_exact"] or \
            not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Inline sequence evidence inventory mismatch")
    binary = (directory / "inline-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 38 or expected["sequential_reads"] != 2:
        fail("Inline sequence package identity mismatch")
    rgba = (directory / "inline-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Inline sequence RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 20 or browser["non_whitespace_glyphs_exact"] != 40 or \
            browser["collapsed_whitespace_records"] != 12 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Inline sequence Brave comparison mismatch")
    metadata = json.loads((directory / "browser-inline.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-inline.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Inline sequence Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("inline_max_content_sum", "inline_block_box_model", "trailing_space_contribution",
                "inline_baseline_alignment", "inline_wrap_reflow", "visible_overflow_without_background_clip",
                "collapsed_whitespace_reviewed"):
        if not scope[key]:
            fail("Inline sequence implemented-scope mismatch: " + key)
    for key in ("deep_nested_inline_sequences", "general_vertical_writing", "complete_css_flexbox1",
                "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Inline sequence scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_inline_sequence_smoke", "athena_css3_flex_inline_sequence_d3d11_smoke",
                   "athena_css3_flex_inline_sequence_corpus"):
        if target not in cmake:
            fail("Inline sequence CTest registration is incomplete: " + target)
    if "flexbox1_inline_layout" not in (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8") or \
            "ATHENA_LAYOUT_INLINE_SEQUENCE = 0x0100" not in (ROOT / "athena.h").read_text(encoding="utf-8"):
        fail("Inline sequence implementation is missing")


def validate_flexbox1_vertical_intrinsic():
    directory = ROOT / "tests/cases/001281_css3_flex_vertical_intrinsic/golden"
    fields = golden_fields(directory, "vertical-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 6),
            ("item_records", 6), ("clip_records", 6), ("named_rectangles", 12),
            ("text_runs", 18), ("glyphs", 30), ("commands", 24), ("batches", 12),
            ("draw_calls", 12), ("negative_manifests", 2), ("package_bytes", 32512),
            ("package_sections", 38), ("rgba_fnv1a", 0x1D57BDC5), ("sequential_reads", 2),
            ("browser_rectangles_exact", 12), ("browser_glyphs_exact", 30),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("vertical_lr_intrinsic", 1),
            ("vertical_rl_intrinsic", 1), ("row_and_column_main_sizes", 1),
            ("post_transform_glyph_correction", 1), ("deterministic_vertical_reflow", 1),
            ("nested_vertical_intrinsic", 0), ("vertical_static_position", 0),
            ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Vertical intrinsic manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_VERTICAL_INTRINSIC" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x27857940" or \
            fields["pixel_scope"] != "vertical-lr-rl-row-column-intrinsic-transparent-glyphs" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Vertical intrinsic profile/status/identity mismatch")
    for path, content in generate_flexbox1_vertical_intrinsic_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Vertical intrinsic reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "vertical-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_VERTICAL_INTRINSIC" or \
            evidence["status"] != "PASS" or evidence["container_records"] != 6 or \
            evidence["item_records"] != 6 or evidence["clip_records"] != 6 or \
            evidence["named_rectangles"] != 12 or evidence["text_runs"] != 18 or \
            evidence["glyphs"] != 30 or evidence["commands"] != 24 or evidence["batches"] != 12 or \
            evidence["draw_calls"] != 12 or not evidence["browser_pixel_exact"] or \
            not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Vertical intrinsic evidence inventory mismatch")
    binary = (directory / "vertical-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 38 or expected["sequential_reads"] != 2:
        fail("Vertical intrinsic package identity mismatch")
    rgba = (directory / "vertical-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Vertical intrinsic RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 12 or browser["glyphs_exact"] != 30 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Vertical intrinsic Brave comparison mismatch")
    metadata = json.loads((directory / "browser-vertical.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-vertical.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Vertical intrinsic Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("vertical_lr_intrinsic", "vertical_rl_intrinsic", "row_and_column_main_sizes",
                "post_transform_glyph_correction", "deterministic_vertical_reflow"):
        if not scope[key]:
            fail("Vertical intrinsic implemented-scope mismatch: " + key)
    for key in ("nested_vertical_intrinsic", "vertical_static_position", "complete_css_flexbox1",
                "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Vertical intrinsic scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_vertical_intrinsic_smoke", "athena_css3_flex_vertical_intrinsic_d3d11_smoke",
                   "athena_css3_flex_vertical_intrinsic_corpus"):
        if target not in cmake:
            fail("Vertical intrinsic CTest registration is incomplete: " + target)
    if "flexbox1_vertical_reflow_text" not in (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8"):
        fail("Vertical intrinsic implementation is missing")


def validate_flexbox1_vertical_static():
    directory = ROOT / "tests/cases/001282_css3_flex_vertical_static/golden"
    fields = golden_fields(directory, "static-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 5),
            ("flex_item_records", 1), ("out_of_flow_items", 5), ("named_rectangles", 11),
            ("commands", 6), ("batches", 6), ("draw_calls", 6), ("negative_manifests", 2),
            ("package_bytes", 7808), ("package_sections", 35), ("rgba_fnv1a", 0xB564B3A5),
            ("sequential_reads", 2), ("browser_rectangles_exact", 11), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("vertical_lr_static_position", 1), ("vertical_rl_static_position", 1),
            ("center_and_end_alignment", 1), ("physical_insets", 1), ("fixed_excluded_and_sibling", 1),
            ("post_transform_resolution", 1), ("nested_vertical_intrinsic", 0),
            ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Vertical static manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_VERTICAL_STATIC" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xD0156817" or \
            fields["pixel_scope"] != "vertical-lr-rl-static-position-rectangles" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Vertical static profile/status/identity mismatch")
    for path, content in generate_flexbox1_vertical_static_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Vertical static reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "static-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_VERTICAL_STATIC" or \
            evidence["status"] != "PASS" or evidence["container_records"] != 5 or \
            evidence["flex_item_records"] != 1 or evidence["out_of_flow_items"] != 5 or \
            evidence["named_rectangles"] != 11 or evidence["commands"] != 6 or \
            evidence["batches"] != 6 or evidence["draw_calls"] != 6 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Vertical static evidence inventory mismatch")
    binary = (directory / "static-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 35 or expected["sequential_reads"] != 2:
        fail("Vertical static package identity mismatch")
    rgba = (directory / "static-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Vertical static RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 11 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Vertical static Brave comparison mismatch")
    metadata = json.loads((directory / "browser-static.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-static.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Vertical static Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("vertical_lr_static_position", "vertical_rl_static_position", "center_and_end_alignment",
                "physical_insets", "fixed_excluded_and_sibling", "post_transform_resolution"):
        if not scope[key]:
            fail("Vertical static implemented-scope mismatch: " + key)
    for key in ("nested_vertical_intrinsic", "complete_css_flexbox1", "full_w3c_suite",
                "browser_identical_claimed"):
        if scope[key]:
            fail("Vertical static scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_vertical_static_smoke", "athena_css3_flex_vertical_static_d3d11_smoke",
                   "athena_css3_flex_vertical_static_corpus"):
        if target not in cmake:
            fail("Vertical static CTest registration is incomplete: " + target)
    if "flexbox1_vertical_static_position" not in (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8"):
        fail("Vertical static implementation is missing")


def validate_flexbox1_deep_inline():
    directory = ROOT / "tests/cases/001283_css3_flex_deep_inline/golden"
    fields = golden_fields(directory, "deep-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 110), ("container_records", 4),
            ("item_records", 4), ("clip_records", 8), ("named_rectangles", 16),
            ("text_runs", 16), ("glyphs", 28), ("commands", 32), ("batches", 26),
            ("draw_calls", 26), ("negative_manifests", 2), ("package_bytes", 34176),
            ("package_sections", 39), ("rgba_fnv1a", 0xB06B3545), ("sequential_reads", 2),
            ("browser_rectangles_exact", 16), ("browser_non_whitespace_glyphs_exact", 20),
            ("whitespace_records", 8), ("collapsed_whitespace_records", 1),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("deep_nested_inline_sequences", 1),
            ("nested_inline_box_model", 1), ("inline_min_max_contributions", 1),
            ("inline_trailing_space_once", 1), ("iterative_bottom_up_measurement", 1),
            ("iterative_preorder_relayout", 1), ("nested_vertical_intrinsic", 1),
            ("general_vertical_writing", 0), ("complete_css_flexbox1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Deep inline manifest mismatch: " + key)
    if fields["profile"] != "CSS_FLEXBOX_1_DEEP_INLINE" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x13DCA029" or \
            fields["pixel_scope"] != "deep-inline-and-nested-vertical-transparent-glyphs" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Deep inline profile/status/identity mismatch")
    for path, content in generate_flexbox1_deep_inline_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Deep inline reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "deep-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_FLEXBOX_1_DEEP_INLINE" or \
            evidence["status"] != "PASS" or evidence["container_records"] != 4 or \
            evidence["item_records"] != 4 or evidence["named_rectangles"] != 16 or \
            evidence["text_runs"] != 16 or evidence["glyphs"] != 28 or \
            evidence["commands"] != 32 or evidence["batches"] != 26 or \
            evidence["draw_calls"] != 26 or not evidence["browser_pixel_exact"] or \
            not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Deep inline evidence inventory mismatch")
    binary = (directory / "deep-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 39 or expected["sequential_reads"] != 2:
        fail("Deep inline package identity mismatch")
    rgba = (directory / "deep-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Deep inline RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 16 or browser["non_whitespace_glyphs_exact"] != 20 or \
            browser["whitespace_records"] != 8 or browser["collapsed_whitespace_records"] != 1 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Deep inline Brave comparison mismatch")
    metadata = json.loads((directory / "browser-deep.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-deep.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Deep inline Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("deep_nested_inline_sequences", "nested_inline_box_model",
                "inline_min_max_contributions", "inline_trailing_space_once",
                "iterative_bottom_up_measurement", "iterative_preorder_relayout",
                "nested_vertical_intrinsic"):
        if not scope[key]:
            fail("Deep inline implemented-scope mismatch: " + key)
    for key in ("general_vertical_writing", "complete_css_flexbox1", "full_w3c_suite",
                "browser_identical_claimed"):
        if scope[key]:
            fail("Deep inline scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_flex_deep_inline_smoke", "athena_css3_flex_deep_inline_d3d11_smoke",
                   "athena_css3_flex_deep_inline_corpus"):
        if target not in cmake:
            fail("Deep inline CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    if "flexbox1_inline_measure" not in source or "flexbox1_deep_inline_layout" not in source:
        fail("Deep inline implementation is missing")


def validate_grid1_explicit():
    directory = ROOT / "tests/cases/001284_css3_grid_explicit/golden"
    fields = golden_fields(directory, "explicit-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 111), ("container_records", 3),
            ("track_records", 12), ("item_records", 8), ("clip_records", 8),
            ("named_rectangles", 11), ("commands", 8), ("batches", 8), ("draw_calls", 8),
            ("negative_manifests", 2), ("compile_time_disabled_smoke", 1),
            ("runtime_disabled_smoke", 1), ("malformed_record_rejection", 1),
            ("package_bytes", 7104), ("package_sections", 34), ("rgba_fnv1a", 0xC53E191D),
            ("sequential_reads", 2), ("browser_rectangles_exact", 11), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("explicit_fixed_lengths", 1), ("explicit_percentages", 1),
            ("automatic_row_placement", 1), ("definite_line_placement", 1),
            ("occupied_cell_avoidance", 1), ("default_stretch", 1), ("linear_binary_records", 1),
            ("spanning", 0), ("flexible_tracks", 0), ("intrinsic_tracks", 0),
            ("implicit_tracks", 0), ("alignment", 0), ("complete_css_grid1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Grid explicit manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRID_1_EXPLICIT" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xA136812A" or \
            fields["pixel_scope"] != "explicit-fixed-percentage-grid-rectangles" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Grid explicit profile/status/identity mismatch")
    for path, content in generate_grid1_explicit_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Grid explicit reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "explicit-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_GRID_1_EXPLICIT" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 111 or \
            evidence["container_records"] != 3 or evidence["track_records"] != 12 or \
            evidence["item_records"] != 8 or evidence["named_rectangles"] != 11 or \
            evidence["commands"] != 8 or evidence["batches"] != 8 or evidence["draw_calls"] != 8 or \
            not evidence["compile_time_disabled_smoke"] or not evidence["runtime_disabled_smoke"] or \
            not evidence["malformed_record_rejection"] or not evidence["browser_pixel_exact"] or \
            not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Grid explicit evidence inventory mismatch")
    binary = (directory / "explicit-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 34 or expected["sequential_reads"] != 2:
        fail("Grid explicit package identity mismatch")
    rgba = (directory / "explicit-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Grid explicit RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 11 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Grid explicit Brave comparison mismatch")
    metadata = json.loads((directory / "browser-explicit.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-explicit.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Grid explicit Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("explicit_fixed_lengths", "explicit_percentages", "automatic_row_placement",
                "definite_line_placement", "occupied_cell_avoidance", "default_stretch",
                "linear_binary_records"):
        if not scope[key]:
            fail("Grid explicit implemented-scope mismatch: " + key)
    for key in ("spanning", "flexible_tracks", "intrinsic_tracks", "implicit_tracks", "alignment",
                "complete_css_grid1", "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Grid explicit scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_grid_explicit_smoke", "athena_css3_grid_disabled_smoke",
                   "athena_css3_grid_explicit_d3d11_smoke", "athena_css3_grid_explicit_corpus"):
        if target not in cmake:
            fail("Grid explicit CTest registration is incomplete: " + target)
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    if "ATHENA_FEATURE_GRID_1 = 111" not in header or "ATHENA_GRID1_ENABLED" not in header or \
            "grid1_apply" not in source or "grid1_append_tracks" not in source:
        fail("Grid explicit implementation or feature switch is missing")


def validate_grid1_spanning():
    directory = ROOT / "tests/cases/001285_css3_grid_spanning/golden"
    fields = golden_fields(directory, "spanning-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 111), ("container_records", 2),
            ("track_records", 12), ("item_records", 6), ("clip_records", 6),
            ("named_rectangles", 8), ("commands", 6), ("batches", 6), ("draw_calls", 6),
            ("negative_manifests", 2), ("out_of_range_span_rejection", 1),
            ("package_bytes", 6464), ("package_sections", 34), ("rgba_fnv1a", 0x5E8AD4B5),
            ("sequential_reads", 2), ("browser_rectangles_exact", 8), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("axis_shorthands", 1), ("start_end_longhands", 1),
            ("shorthand_longhand_cascade", 1), ("span_keyword", 1), ("negative_lines", 1),
            ("occupied_range_avoidance", 1), ("span_area_sizing", 1), ("named_lines", 0),
            ("named_areas", 0), ("order_modified_placement", 0), ("implicit_tracks", 0),
            ("complete_css_grid1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Grid spanning manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRID_1_NUMERIC_SPANNING" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xAFB22D4B" or \
            fields["pixel_scope"] != "numeric-longhand-negative-span-grid-rectangles" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Grid spanning profile/status/identity mismatch")
    for path, content in generate_grid1_spanning_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Grid spanning reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "spanning-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_GRID_1_NUMERIC_SPANNING" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 111 or \
            evidence["container_records"] != 2 or evidence["track_records"] != 12 or \
            evidence["item_records"] != 6 or evidence["named_rectangles"] != 8 or \
            evidence["commands"] != 6 or evidence["batches"] != 6 or evidence["draw_calls"] != 6 or \
            not evidence["out_of_range_span_rejection"] or not evidence["browser_pixel_exact"] or \
            not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Grid spanning evidence inventory mismatch")
    binary = (directory / "spanning-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 34 or expected["sequential_reads"] != 2:
        fail("Grid spanning package identity mismatch")
    rgba = (directory / "spanning-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Grid spanning RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 8 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Grid spanning Brave comparison mismatch")
    metadata = json.loads((directory / "browser-spanning.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-spanning.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Grid spanning Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("axis_shorthands", "start_end_longhands", "shorthand_longhand_cascade",
                "span_keyword", "negative_lines", "occupied_range_avoidance", "span_area_sizing"):
        if not scope[key]:
            fail("Grid spanning implemented-scope mismatch: " + key)
    for key in ("named_lines", "named_areas", "order_modified_placement", "implicit_tracks",
                "complete_css_grid1", "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Grid spanning scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_grid_spanning_smoke", "athena_css3_grid_spanning_d3d11_smoke",
                   "athena_css3_grid_spanning_corpus"):
        if target not in cmake:
            fail("Grid spanning CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    if "grid1_axis" not in source or "grid1_line_value" not in source:
        fail("Grid spanning implementation is missing")


def validate_grid1_named():
    directory = ROOT / "tests/cases/001286_css3_grid_named/golden"
    fields = golden_fields(directory, "named-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 111), ("container_records", 2),
            ("track_records", 12), ("item_records", 8), ("clip_records", 8),
            ("named_rectangles", 10), ("commands", 8), ("batches", 8), ("draw_calls", 8),
            ("negative_manifests", 2), ("out_of_range_span_rejection", 1),
            ("package_bytes", 7552), ("package_sections", 34), ("rgba_fnv1a", 0x72447361),
            ("sequential_reads", 2), ("browser_rectangles_exact", 10), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("bracket_named_lines", 1), ("named_line_longhands", 1), ("template_areas", 1),
            ("named_grid_area", 1), ("empty_area_cells", 1), ("named_area_spans", 1),
            ("automatic_after_named_items", 1), ("order_modified_placement", 0),
            ("implicit_tracks", 0), ("complete_css_grid1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Grid named manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRID_1_NAMED" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x94DBC5BD" or \
            fields["pixel_scope"] != "named-lines-areas-grid-rectangles" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Grid named profile/status/identity mismatch")
    for path, content in generate_grid1_named_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Grid named reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "named-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_GRID_1_NAMED" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 111 or \
            evidence["container_records"] != 2 or evidence["track_records"] != 12 or \
            evidence["item_records"] != 8 or evidence["named_rectangles"] != 10 or \
            evidence["commands"] != 8 or evidence["batches"] != 8 or evidence["draw_calls"] != 8 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Grid named evidence inventory mismatch")
    binary = (directory / "named-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 34 or expected["sequential_reads"] != 2:
        fail("Grid named package identity mismatch")
    rgba = (directory / "named-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Grid named RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 10 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Grid named Brave comparison mismatch")
    metadata = json.loads((directory / "browser-named.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-named.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Grid named Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("bracket_named_lines", "named_line_longhands", "template_areas", "named_grid_area",
                "empty_area_cells", "named_area_spans", "automatic_after_named_items"):
        if not scope[key]:
            fail("Grid named implemented-scope mismatch: " + key)
    for key in ("order_modified_placement", "implicit_tracks", "complete_css_grid1",
                "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Grid named scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_grid_named_smoke", "athena_css3_grid_named_d3d11_smoke",
                   "athena_css3_grid_named_corpus"):
        if target not in cmake:
            fail("Grid named CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    if "grid1_named_line" not in source or "grid1_named_area" not in source:
        fail("Grid named implementation is missing")


def validate_grid1_implicit():
    directory = ROOT / "tests/cases/001287_css3_grid_implicit/golden"
    fields = golden_fields(directory, "implicit-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 111), ("container_records", 3),
            ("track_records", 22), ("item_records", 12), ("clip_records", 12),
            ("named_rectangles", 15), ("commands", 12), ("batches", 12), ("draw_calls", 12),
            ("negative_manifests", 2), ("out_of_range_span_rejection", 1),
            ("package_bytes", 9472), ("package_sections", 35), ("rgba_fnv1a", 0x5E931AFD),
            ("sequential_reads", 2), ("browser_rectangles_exact", 15), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("out_of_range_rows", 1), ("out_of_range_columns", 1), ("fixed_auto_rows", 1),
            ("fixed_auto_columns", 1), ("automatic_implicit_rows", 1),
            ("contiguous_expanded_tracks", 1), ("implicit_track_flags", 1),
            ("fully_auto_cursor_independence", 1), ("order_modified_placement", 0),
            ("intrinsic_auto_tracks", 0), ("complete_css_grid1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Grid implicit manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRID_1_IMPLICIT" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xE26DB7C5" or \
            fields["pixel_scope"] != "fixed-implicit-tracks-auto-flow-grid-rectangles" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Grid implicit profile/status/identity mismatch")
    for path, content in generate_grid1_implicit_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Grid implicit reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "implicit-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_GRID_1_IMPLICIT" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 111 or \
            evidence["container_records"] != 3 or evidence["track_records"] != 22 or \
            evidence["item_records"] != 12 or evidence["named_rectangles"] != 15 or \
            evidence["commands"] != 12 or evidence["batches"] != 12 or evidence["draw_calls"] != 12 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Grid implicit evidence inventory mismatch")
    binary = (directory / "implicit-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 35 or expected["sequential_reads"] != 2:
        fail("Grid implicit package identity mismatch")
    rgba = (directory / "implicit-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Grid implicit RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 15 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Grid implicit Brave comparison mismatch")
    metadata = json.loads((directory / "browser-implicit.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-implicit.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Grid implicit Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("out_of_range_rows", "out_of_range_columns", "fixed_auto_rows", "fixed_auto_columns",
                "automatic_implicit_rows", "contiguous_expanded_tracks", "implicit_track_flags",
                "fully_auto_cursor_independence"):
        if not scope[key]:
            fail("Grid implicit implemented-scope mismatch: " + key)
    for key in ("order_modified_placement", "intrinsic_auto_tracks", "complete_css_grid1",
                "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Grid implicit scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_grid_implicit_smoke", "athena_css3_grid_implicit_d3d11_smoke",
                   "athena_css3_grid_implicit_corpus"):
        if target not in cmake:
            fail("Grid implicit CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    if "grid1_expanded_tracks_" not in source or "grid1_auto_track" not in source:
        fail("Grid implicit implementation is missing")


def validate_grid1_order():
    directory = ROOT / "tests/cases/001288_css3_grid_order/golden"
    fields = golden_fields(directory, "order-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 111), ("container_records", 3),
            ("track_records", 14), ("item_records", 10), ("clip_records", 10),
            ("named_rectangles", 13), ("commands", 10), ("batches", 10), ("draw_calls", 10),
            ("negative_manifests", 2), ("out_of_range_span_rejection", 1),
            ("package_bytes", 8192), ("package_sections", 34), ("rgba_fnv1a", 0x91208305),
            ("sequential_reads", 2), ("browser_rectangles_exact", 13), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("stable_order_sort", 1), ("auto_order_placement", 1), ("definite_order_placement", 1),
            ("order_modified_painting", 1), ("definite_overlap", 1), ("display_order_records", 1),
            ("fully_auto_cursor_independence", 1), ("implicit_tracks", 0), ("intrinsic_auto_tracks", 0),
            ("complete_css_grid1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Grid order manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRID_1_ORDER" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x97C35A9A" or \
            fields["pixel_scope"] != "order-modified-placement-painting-grid-rectangles" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Grid order profile/status/identity mismatch")
    for path, content in generate_grid1_order_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Grid order reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "order-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_GRID_1_ORDER" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 111 or \
            evidence["container_records"] != 3 or evidence["track_records"] != 14 or \
            evidence["item_records"] != 10 or evidence["named_rectangles"] != 13 or \
            evidence["commands"] != 10 or evidence["batches"] != 10 or evidence["draw_calls"] != 10 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Grid order evidence inventory mismatch")
    binary = (directory / "order-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 34 or expected["sequential_reads"] != 2:
        fail("Grid order package identity mismatch")
    rgba = (directory / "order-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Grid order RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 13 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Grid order Brave comparison mismatch")
    metadata = json.loads((directory / "browser-order.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-order.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Grid order Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("stable_order_sort", "auto_order_placement", "definite_order_placement",
                "order_modified_painting", "definite_overlap", "display_order_records",
                "fully_auto_cursor_independence"):
        if not scope[key]:
            fail("Grid order implemented-scope mismatch: " + key)
    for key in ("implicit_tracks", "intrinsic_auto_tracks", "complete_css_grid1",
                "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Grid order scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_grid_order_smoke", "athena_css3_grid_order_d3d11_smoke",
                   "athena_css3_grid_order_corpus"):
        if target not in cmake:
            fail("Grid order CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    if "grid1_order_value" not in source or "grid1_order_" not in source or \
            "layout.grid1_items_" not in source:
        fail("Grid order implementation is missing")


def validate_grid1_fraction():
    directory = ROOT / "tests/cases/001289_css3_grid_fraction/golden"
    fields = golden_fields(directory, "fraction-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 111), ("container_records", 3),
            ("track_records", 14), ("item_records", 10), ("clip_records", 10),
            ("named_rectangles", 13), ("commands", 10), ("batches", 10), ("draw_calls", 10),
            ("negative_manifests", 2), ("out_of_range_span_rejection", 1),
            ("package_bytes", 7808), ("package_sections", 34), ("rgba_fnv1a", 0xA649C67D),
            ("sequential_reads", 2), ("browser_rectangles_exact", 13), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("fractional_tracks", 1), ("weighted_free_space", 1),
            ("percentage_and_fixed_tracks", 1), ("row_column_gap_shorthand", 1),
            ("gap_track_origins", 1), ("resolved_q4_sizes", 1), ("span_gap_contribution", 1),
            ("repeat", 0), ("minmax", 0), ("intrinsic_auto_tracks", 0),
            ("complete_css_grid1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Grid fraction manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRID_1_FRACTION" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x09F80566" or \
            fields["pixel_scope"] != "fractional-tracks-and-gaps-grid-rectangles" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Grid fraction profile/status/identity mismatch")
    for path, content in generate_grid1_fraction_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Grid fraction reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "fraction-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_GRID_1_FRACTION" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 111 or \
            evidence["container_records"] != 3 or evidence["track_records"] != 14 or \
            evidence["item_records"] != 10 or evidence["named_rectangles"] != 13 or \
            evidence["commands"] != 10 or evidence["batches"] != 10 or evidence["draw_calls"] != 10 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Grid fraction evidence inventory mismatch")
    binary = (directory / "fraction-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 34 or expected["sequential_reads"] != 2:
        fail("Grid fraction package identity mismatch")
    rgba = (directory / "fraction-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Grid fraction RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 13 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Grid fraction Brave comparison mismatch")
    metadata = json.loads((directory / "browser-fraction.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-fraction.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Grid fraction Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("fractional_tracks", "weighted_free_space", "percentage_and_fixed_tracks",
                "row_column_gap_shorthand", "gap_track_origins", "resolved_q4_sizes",
                "span_gap_contribution"):
        if not scope[key]:
            fail("Grid fraction implemented-scope mismatch: " + key)
    for key in ("repeat", "minmax", "intrinsic_auto_tracks", "complete_css_grid1",
                "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Grid fraction scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_grid_fraction_smoke", "athena_css3_grid_fraction_d3d11_smoke",
                   "athena_css3_grid_fraction_corpus"):
        if target not in cmake:
            fail("Grid fraction CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    if "grid1_flex_data" not in source or "grid1_gap_value" not in source or \
            "ATHENA_CSS3_GRID_TRACK_FLEX" not in (ROOT / "athena.h").read_text(encoding="utf-8"):
        fail("Grid fraction implementation is missing")


def validate_grid1_repeat():
    directory = ROOT / "tests/cases/001290_css3_grid_repeat_minmax/golden"
    fields = golden_fields(directory, "repeat-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 111), ("container_records", 3),
            ("track_records", 15), ("item_records", 13), ("clip_records", 13),
            ("named_rectangles", 16), ("commands", 13), ("batches", 13), ("draw_calls", 13),
            ("negative_manifests", 2), ("out_of_range_span_rejection", 1),
            ("package_bytes", 9216), ("package_sections", 34), ("rgba_fnv1a", 0x378D67D3),
            ("sequential_reads", 2), ("browser_rectangles_exact", 16), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("fixed_repeat", 1), ("repeat_expansion", 1), ("repeat_flags", 1),
            ("minmax_minimum_clamp", 1), ("minmax_flags", 1), ("minmax_fractional_tracks", 1),
            ("repeat_minmax_combined", 1), ("nonflex_min_free_space", 1), ("resolved_q4_sizes", 1),
            ("intrinsic_auto_tracks", 0), ("complete_css_grid1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Grid repeat manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRID_1_REPEAT_MINMAX" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x58CD0595" or \
            fields["pixel_scope"] != "repeat-minmax-grid-rectangles" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Grid repeat profile/status/identity mismatch")
    for path, content in generate_grid1_repeat_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Grid repeat reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "repeat-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_GRID_1_REPEAT_MINMAX" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 111 or \
            evidence["container_records"] != 3 or evidence["track_records"] != 15 or \
            evidence["item_records"] != 13 or evidence["named_rectangles"] != 16 or \
            evidence["commands"] != 13 or evidence["batches"] != 13 or evidence["draw_calls"] != 13 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Grid repeat evidence inventory mismatch")
    binary = (directory / "repeat-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 34 or expected["sequential_reads"] != 2:
        fail("Grid repeat package identity mismatch")
    rgba = (directory / "repeat-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Grid repeat RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 16 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Grid repeat Brave comparison mismatch")
    metadata = json.loads((directory / "browser-repeat.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-repeat.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Grid repeat Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("fixed_repeat", "repeat_expansion", "repeat_flags", "minmax_minimum_clamp",
                "minmax_flags", "minmax_fractional_tracks", "repeat_minmax_combined",
                "nonflex_min_free_space", "resolved_q4_sizes"):
        if not scope[key]:
            fail("Grid repeat implemented-scope mismatch: " + key)
    for key in ("intrinsic_auto_tracks", "complete_css_grid1", "full_w3c_suite",
                "browser_identical_claimed"):
        if scope[key]:
            fail("Grid repeat scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_grid_repeat_smoke", "athena_css3_grid_repeat_d3d11_smoke",
                   "athena_css3_grid_repeat_corpus"):
        if target not in cmake:
            fail("Grid repeat CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "grid1_repeat_source" not in source or "grid1_minmax_data" not in source or \
            "ATHENA_CSS3_GRID_TRACK_REPEAT" not in header or "ATHENA_CSS3_GRID_TRACK_MINMAX" not in header:
        fail("Grid repeat implementation is missing")


def validate_grid1_intrinsic():
    directory = ROOT / "tests/cases/001291_css3_grid_intrinsic/golden"
    fields = golden_fields(directory, "intrinsic-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 111), ("container_records", 3),
            ("track_records", 14), ("item_records", 7), ("clip_records", 7),
            ("text_runs", 11), ("glyphs", 19), ("named_rectangles", 10),
            ("commands", 18), ("batches", 12), ("draw_calls", 12), ("negative_manifests", 2),
            ("package_bytes", 30848), ("package_sections", 37), ("rgba_fnv1a", 0x9417FFC5),
            ("sequential_reads", 2), ("browser_rectangles_exact", 10), ("browser_glyphs_exact", 19),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("auto_tracks", 1), ("min_content_tracks", 1),
            ("max_content_tracks", 1), ("implicit_intrinsic_tracks", 1),
            ("single_span_text_contributions", 1), ("resolved_column_text_reflow", 1),
            ("flex_automatic_minimum", 1), ("resolved_q4_sizes", 1),
            ("spanned_intrinsic_contributions", 0), ("nested_intrinsic_contributions", 0),
            ("auto_track_free_space_distribution", 0), ("complete_css_grid1", 0),
            ("full_w3c_suite", 0), ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Grid intrinsic manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRID_1_INTRINSIC" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x153E87A7" or \
            fields["pixel_scope"] != "intrinsic-grid-single-span-text-transparent-glyphs" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Grid intrinsic profile/status/identity mismatch")
    for path, content in generate_grid1_intrinsic_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Grid intrinsic reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "intrinsic-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_GRID_1_INTRINSIC" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 111 or \
            evidence["container_records"] != 3 or evidence["track_records"] != 14 or \
            evidence["item_records"] != 7 or evidence["named_rectangles"] != 10 or \
            evidence["commands"] != 18 or evidence["batches"] != 12 or evidence["draw_calls"] != 12 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Grid intrinsic evidence inventory mismatch")
    binary = (directory / "intrinsic-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 37 or expected["sequential_reads"] != 2:
        fail("Grid intrinsic package identity mismatch")
    rgba = (directory / "intrinsic-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Grid intrinsic RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 10 or browser["glyphs_exact"] != 19 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Grid intrinsic Brave comparison mismatch")
    metadata = json.loads((directory / "browser-intrinsic.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-intrinsic.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Grid intrinsic Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("auto_tracks", "min_content_tracks", "max_content_tracks",
                "implicit_intrinsic_tracks", "single_span_text_contributions",
                "resolved_column_text_reflow", "flex_automatic_minimum", "resolved_q4_sizes"):
        if not scope[key]:
            fail("Grid intrinsic implemented-scope mismatch: " + key)
    for key in ("spanned_intrinsic_contributions", "nested_intrinsic_contributions",
                "auto_track_free_space_distribution", "complete_css_grid1", "full_w3c_suite",
                "browser_identical_claimed"):
        if scope[key]:
            fail("Grid intrinsic scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_grid_intrinsic_smoke", "athena_css3_grid_intrinsic_d3d11_smoke",
                   "athena_css3_grid_intrinsic_corpus"):
        if target not in cmake:
            fail("Grid intrinsic CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "grid1_content_size" not in source or "grid1_track_data" not in source or \
            "ATHENA_CSS3_GRID_TRACK_MIN_CONTENT" not in header or \
            "ATHENA_CSS3_GRID_TRACK_MAX_CONTENT" not in header or "grid1_metrics" not in header:
        fail("Grid intrinsic implementation is missing")


def validate_grid1_alignment():
    directory = ROOT / "tests/cases/001292_css3_grid_alignment/golden"
    fields = golden_fields(directory, "alignment-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 111), ("container_records", 5),
            ("track_records", 21), ("item_records", 11), ("clip_records", 11),
            ("container_alignment_records", 5), ("item_alignment_records", 11),
            ("text_runs", 2), ("glyphs", 3), ("named_rectangles", 16),
            ("commands", 13), ("batches", 13), ("draw_calls", 13), ("negative_manifests", 2),
            ("package_bytes", 33216), ("package_sections", 39), ("rgba_fnv1a", 0x52710745),
            ("sequential_reads", 2), ("browser_rectangles_exact", 16), ("browser_glyphs_exact", 3),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("justify_content", 1), ("align_content", 1),
            ("justify_items", 1), ("align_items", 1), ("justify_self", 1), ("align_self", 1),
            ("content_space_distribution", 1), ("auto_track_stretch", 1), ("item_stretch", 1),
            ("flex_alignment_aliases", 1), ("resolved_q4_sizes", 1), ("auto_margins", 0),
            ("baseline_alignment", 0), ("writing_mode_alignment", 0), ("complete_css_grid1", 0),
            ("full_w3c_suite", 0), ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Grid alignment manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRID_1_ALIGNMENT" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x7B32B1BB" or \
            fields["pixel_scope"] != "grid-content-item-self-alignment-transparent-glyphs" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Grid alignment profile/status/identity mismatch")
    for path, content in generate_grid1_alignment_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Grid alignment reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "alignment-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_GRID_1_ALIGNMENT" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 111 or \
            evidence["container_records"] != 5 or evidence["track_records"] != 21 or \
            evidence["item_records"] != 11 or evidence["container_alignment_records"] != 5 or \
            evidence["item_alignment_records"] != 11 or evidence["named_rectangles"] != 16 or \
            evidence["commands"] != 13 or evidence["batches"] != 13 or evidence["draw_calls"] != 13 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Grid alignment evidence inventory mismatch")
    binary = (directory / "alignment-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 39 or expected["sequential_reads"] != 2:
        fail("Grid alignment package identity mismatch")
    rgba = (directory / "alignment-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Grid alignment RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 16 or browser["glyphs_exact"] != 3 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Grid alignment Brave comparison mismatch")
    metadata = json.loads((directory / "browser-alignment.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-alignment.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Grid alignment Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("justify_content", "align_content", "justify_items", "align_items",
                "justify_self", "align_self", "content_space_distribution", "auto_track_stretch",
                "item_stretch", "flex_alignment_aliases", "resolved_q4_sizes"):
        if not scope[key]:
            fail("Grid alignment implemented-scope mismatch: " + key)
    for key in ("auto_margins", "baseline_alignment", "writing_mode_alignment",
                "complete_css_grid1", "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Grid alignment scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_grid_alignment_smoke", "athena_css3_grid_alignment_d3d11_smoke",
                   "athena_css3_grid_alignment_corpus"):
        if target not in cmake:
            fail("Grid alignment CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "grid1_align_tracks" not in source or "grid1_item_offset" not in source or \
            "ATHENA_PACKAGE_SECTION_GRID_ALIGNMENT_1" not in header or \
            "ATHENA_PACKAGE_SECTION_GRID_ITEM_ALIGNMENT_1" not in header or \
            "athena_detail_grid_alignment_view" not in header:
        fail("Grid alignment implementation is missing")


def validate_grid1_auto_margins():
    directory = ROOT / "tests/cases/001293_css3_grid_auto_margins/golden"
    fields = golden_fields(directory, "margins-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 111), ("container_records", 4),
            ("track_records", 14), ("item_records", 10), ("clip_records", 9),
            ("container_alignment_records", 4), ("item_alignment_records", 10),
            ("named_rectangles", 14), ("commands", 9), ("batches", 9), ("draw_calls", 9),
            ("negative_manifests", 2), ("package_bytes", 10112), ("package_sections", 36),
            ("rgba_fnv1a", 0x6310CDC5), ("sequential_reads", 2), ("browser_rectangles_exact", 14),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("single_auto_margins", 1),
            ("paired_auto_margins", 1), ("auto_margin_self_alignment_precedence", 1),
            ("auto_margin_disables_stretch", 1), ("spanned_area_margins", 1),
            ("negative_free_space_clamp", 1), ("used_margin_serialization", 1),
            ("baseline_alignment", 0), ("writing_mode_alignment", 0), ("complete_css_grid1", 0),
            ("full_w3c_suite", 0), ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Grid auto margins manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRID_1_AUTO_MARGINS" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x134E0F13" or \
            fields["pixel_scope"] != "grid-inline-block-auto-margins-negative-free-space" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Grid auto margins profile/status/identity mismatch")
    for path, content in generate_grid1_auto_margins_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Grid auto margins reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "margins-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_GRID_1_AUTO_MARGINS" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 111 or \
            evidence["container_records"] != 4 or evidence["track_records"] != 14 or \
            evidence["item_records"] != 10 or evidence["named_rectangles"] != 14 or \
            evidence["commands"] != 9 or evidence["batches"] != 9 or evidence["draw_calls"] != 9 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Grid auto margins evidence inventory mismatch")
    binary = (directory / "margins-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 36 or expected["sequential_reads"] != 2:
        fail("Grid auto margins package identity mismatch")
    rgba = (directory / "margins-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Grid auto margins RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 14 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Grid auto margins Brave comparison mismatch")
    metadata = json.loads((directory / "browser-margins.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-margins.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Grid auto margins Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("single_auto_margins", "paired_auto_margins", "auto_margin_self_alignment_precedence",
                "auto_margin_disables_stretch", "spanned_area_margins", "negative_free_space_clamp",
                "used_margin_serialization"):
        if not scope[key]:
            fail("Grid auto margins implemented-scope mismatch: " + key)
    for key in ("baseline_alignment", "writing_mode_alignment", "complete_css_grid1",
                "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Grid auto margins scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_grid_auto_margins_smoke", "athena_css3_grid_auto_margins_d3d11_smoke",
                   "athena_css3_grid_auto_margins_corpus"):
        if target not in cmake:
            fail("Grid auto margins CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    if "grid1_item_axis" not in source or "grid1_item_stretch" not in source:
        fail("Grid auto margins implementation is missing")


def validate_grid1_baselines():
    directory = ROOT / "tests/cases/001294_css3_grid_baselines/golden"
    fields = golden_fields(directory, "baselines-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 111), ("container_records", 2),
            ("track_records", 8), ("item_records", 6), ("clip_records", 6),
            ("container_alignment_records", 2), ("item_alignment_records", 6),
            ("named_rectangles", 8), ("text_runs", 8), ("glyphs", 8), ("commands", 14),
            ("batches", 12), ("draw_calls", 12), ("negative_manifests", 2),
            ("baseline_group_bytes", 41), ("last_baseline_group_offset", 59),
            ("package_bytes", 29696), ("package_sections", 39), ("rgba_fnv1a", 0x1B3A0CE5),
            ("sequential_reads", 2), ("browser_rectangles_exact", 8), ("browser_glyphs_exact", 8),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("first_baseline_set", 1), ("last_baseline_set", 1),
            ("baseline_group_track_growth", 1), ("last_baseline_group_end_alignment", 1),
            ("auto_track_stretch_after_baseline", 1), ("writing_mode_alignment", 0),
            ("inline_axis_baseline", 0), ("complete_css_grid1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Grid baselines manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRID_1_BASELINES" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x7E5D1F54" or \
            fields["pixel_scope"] != "grid-first-last-baseline-groups-and-auto-stretch" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Grid baselines profile/status/identity mismatch")
    for path, content in generate_grid1_baselines_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Grid baselines reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "baselines-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_GRID_1_BASELINES" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 111 or \
            evidence["container_records"] != 2 or evidence["track_records"] != 8 or \
            evidence["item_records"] != 6 or evidence["named_rectangles"] != 8 or \
            evidence["commands"] != 14 or evidence["batches"] != 12 or evidence["draw_calls"] != 12 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Grid baselines evidence inventory mismatch")
    binary = (directory / "baselines-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 39 or expected["sequential_reads"] != 2:
        fail("Grid baselines package identity mismatch")
    rgba = (directory / "baselines-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Grid baselines RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 8 or browser["glyphs_exact"] != 8 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Grid baselines Brave comparison mismatch")
    metadata = json.loads((directory / "browser-baselines.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-baselines.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Grid baselines Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("first_baseline_set", "last_baseline_set", "baseline_group_track_growth",
                "last_baseline_group_end_alignment", "auto_track_stretch_after_baseline"):
        if not scope[key]:
            fail("Grid baselines implemented-scope mismatch: " + key)
    for key in ("writing_mode_alignment", "inline_axis_baseline", "complete_css_grid1",
                "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Grid baselines scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_grid_baselines_smoke", "athena_css3_grid_baselines_d3d11_smoke",
                   "athena_css3_grid_baselines_corpus"):
        if target not in cmake:
            fail("Grid baselines CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    if "grid1_baseline_group_size" not in source or "grid1_baseline_offset" not in source:
        fail("Grid baselines implementation is missing")


def validate_grid1_writing():
    directory = ROOT / "tests/cases/001295_css3_grid_writing_modes/golden"
    fields = golden_fields(directory, "writing-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 111), ("container_records", 3),
            ("track_records", 11), ("item_records", 6), ("clip_records", 6),
            ("container_alignment_records", 3), ("item_alignment_records", 6),
            ("named_rectangles", 9), ("commands", 6), ("batches", 6), ("draw_calls", 6),
            ("negative_manifests", 2), ("package_bytes", 7424), ("package_sections", 37),
            ("rgba_fnv1a", 0x194525A5), ("sequential_reads", 2), ("browser_rectangles_exact", 9),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("rtl_inline_direction", 1), ("vertical_lr", 1),
            ("vertical_rl", 1), ("logical_start_end", 1), ("self_alignment_overrides", 1),
            ("physical_axis_mapping", 1), ("explicit_size_items", 1), ("vertical_text_intrinsic", 0),
            ("inline_axis_baseline", 0), ("complete_css_grid1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Grid writing manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRID_1_WRITING_MODES" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xFEA7B2ED" or \
            fields["pixel_scope"] != "grid-rtl-vertical-lr-rl-explicit-size-alignment" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Grid writing profile/status/identity mismatch")
    for path, content in generate_grid1_writing_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Grid writing reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "writing-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_GRID_1_WRITING_MODES" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 111 or \
            evidence["container_records"] != 3 or evidence["track_records"] != 11 or \
            evidence["item_records"] != 6 or evidence["named_rectangles"] != 9 or \
            evidence["commands"] != 6 or evidence["batches"] != 6 or evidence["draw_calls"] != 6 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Grid writing evidence inventory mismatch")
    binary = (directory / "writing-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 37 or expected["sequential_reads"] != 2:
        fail("Grid writing package identity mismatch")
    rgba = (directory / "writing-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Grid writing RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 9 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Grid writing Brave comparison mismatch")
    metadata = json.loads((directory / "browser-writing.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-writing.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Grid writing Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("rtl_inline_direction", "vertical_lr", "vertical_rl", "logical_start_end",
                "self_alignment_overrides", "physical_axis_mapping", "explicit_size_items"):
        if not scope[key]:
            fail("Grid writing implemented-scope mismatch: " + key)
    for key in ("vertical_text_intrinsic", "inline_axis_baseline", "complete_css_grid1",
                "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Grid writing scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_grid_writing_smoke", "athena_css3_grid_writing_d3d11_smoke",
                   "athena_css3_grid_writing_corpus"):
        if target not in cmake:
            fail("Grid writing CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    if "grid1_vertical_writing" not in source or "grid1_item_mode" not in source:
        fail("Grid writing implementation is missing")


def validate_grid1_acceptance():
    directory = ROOT / "tests/cases/001296_css3_grid_acceptance/golden"
    fields = golden_fields(directory, "acceptance-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 111), ("container_records", 2),
            ("track_records", 8), ("item_records", 5), ("clip_records", 4),
            ("container_alignment_records", 2), ("item_alignment_records", 5),
            ("named_rectangles", 6), ("text_runs", 4), ("glyphs", 6), ("commands", 8),
            ("batches", 6), ("draw_calls", 6), ("negative_manifests", 2),
            ("package_bytes", 28544), ("package_sections", 39), ("rgba_fnv1a", 0xFCA13005),
            ("sequential_reads", 2), ("browser_rectangles_exact", 6), ("browser_glyphs_exact", 6),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("nested_grid_layout", 1),
            ("explicit_nested_track_contribution", 1), ("min_content_and_auto_tracks", 1),
            ("repeat_minmax_fractional_tracks", 1), ("spanned_auto_margins", 1),
            ("order_modified_overlap", 1), ("vertical_text_intrinsic", 0),
            ("inline_axis_baseline", 0), ("upstream_wpt_inventory", 0), ("complete_css_grid1", 0),
            ("full_w3c_suite", 0), ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Grid acceptance manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRID_1_ACCEPTANCE" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x241D37DE" or \
            fields["pixel_scope"] != "nested-grid-explicit-contribution-overlap-and-span" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Grid acceptance profile/status/identity mismatch")
    for path, content in generate_grid1_acceptance_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Grid acceptance reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "acceptance-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_GRID_1_ACCEPTANCE" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 111 or \
            evidence["container_records"] != 2 or evidence["track_records"] != 8 or \
            evidence["item_records"] != 5 or evidence["named_rectangles"] != 6 or \
            evidence["commands"] != 8 or evidence["batches"] != 6 or evidence["draw_calls"] != 6 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Grid acceptance evidence inventory mismatch")
    binary = (directory / "acceptance-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 39 or expected["sequential_reads"] != 2:
        fail("Grid acceptance package identity mismatch")
    rgba = (directory / "acceptance-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Grid acceptance RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 6 or browser["glyphs_exact"] != 6 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Grid acceptance Brave comparison mismatch")
    metadata = json.loads((directory / "browser-acceptance.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-acceptance.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Grid acceptance Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("nested_grid_layout", "explicit_nested_track_contribution", "min_content_and_auto_tracks",
                "repeat_minmax_fractional_tracks", "spanned_auto_margins", "order_modified_overlap"):
        if not scope[key]:
            fail("Grid acceptance implemented-scope mismatch: " + key)
    for key in ("vertical_text_intrinsic", "inline_axis_baseline", "upstream_wpt_inventory",
                "complete_css_grid1", "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Grid acceptance scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_grid_acceptance_smoke", "athena_css3_grid_acceptance_d3d11_smoke",
                   "athena_css3_grid_acceptance_corpus"):
        if target not in cmake:
            fail("Grid acceptance CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    capture = (ROOT / "tools/capture_brave.py").read_text(encoding="utf-8")
    if "grid1_item_extent" not in source or "gridTemplateRows" not in capture:
        fail("Grid acceptance implementation or track oracle is missing")


def validate_grid1_upstream():
    directory = ROOT / "tests/cases/001297_css3_grid_upstream/golden"
    fields = golden_fields(directory, "explicit-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 111), ("container_records", 11),
            ("track_records", 34), ("item_records", 27), ("clip_records", 38),
            ("container_alignment_records", 0), ("item_alignment_records", 0),
            ("text_runs", 0), ("glyphs", 0), ("commands", 38), ("batches", 38),
            ("draw_calls", 36), ("negative_manifests", 2), ("upstream_supported", 2),
            ("upstream_pending", 0), ("upstream_excluded", 0), ("package_bytes", 48128),
            ("package_sections", 37), ("rgba_fnv1a", 0x2D42C585), ("sequential_reads", 2),
            ("browser_rectangles_exact", 27), ("browser_track_lists_exact", 11),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("area_derived_explicit_tracks", 1),
            ("default_implicit_tracks", 1), ("mixed_template_area_tracks", 1),
            ("implicit_flag_serialization", 1), ("upstream_input_supported", 1),
            ("vertical_inline_axis_baseline", 1), ("complete_css_grid1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Grid upstream manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRID_1_UPSTREAM" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x3C847B4A" or \
            fields["pixel_scope"] != "wpt-explicit-grid-size-and-area-derived-tracks" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Grid upstream profile/status/identity mismatch")
    for path, content in generate_grid1_upstream_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Grid upstream reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "explicit-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_GRID_1_UPSTREAM" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 111 or \
            evidence["container_records"] != 11 or evidence["track_records"] != 34 or \
            evidence["item_records"] != 27 or evidence["commands"] != 38 or \
            evidence["batches"] != 38 or evidence["draw_calls"] != 36 or \
            evidence["upstream"] != {"revision": "4ad746aa56904f76f7ae069c404c66de1e30564d",
                "supported": 2, "pending": 0, "excluded": 0} or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Grid upstream evidence inventory mismatch")
    binary = (directory / "explicit-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 37 or expected["sequential_reads"] != 2:
        fail("Grid upstream package identity mismatch")
    rgba = (directory / "explicit-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Grid upstream RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 27 or browser["track_lists_exact"] != 11 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Grid upstream Brave comparison mismatch")
    metadata = json.loads((directory / "browser-explicit.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-explicit.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Grid upstream Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("area_derived_explicit_tracks", "default_implicit_tracks", "mixed_template_area_tracks",
                "implicit_flag_serialization", "upstream_input_supported", "vertical_inline_axis_baseline"):
        if not scope[key]:
            fail("Grid upstream implemented-scope mismatch: " + key)
    for key in ("complete_css_grid1", "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Grid upstream scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_grid_upstream_smoke", "athena_css3_grid_upstream_d3d11_smoke",
                   "athena_css3_grid_upstream_corpus"):
        if target not in cmake:
            fail("Grid upstream CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    if "grid1_area_dimensions" not in source or "resolved_height" not in source or \
            "\"pink\", 0xFFC0CBFFu" not in source:
        fail("Grid upstream implementation is missing")


def validate_grid1_vertical_baseline():
    directory = ROOT / "tests/cases/001298_css3_grid_vertical_baseline/golden"
    fields = golden_fields(directory, "baseline-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 111), ("container_records", 1),
            ("track_records", 7), ("item_records", 6), ("clip_records", 6),
            ("container_alignment_records", 1), ("item_alignment_records", 6),
            ("text_runs", 12), ("glyphs", 60), ("commands", 19), ("batches", 13),
            ("draw_calls", 11), ("negative_manifests", 2), ("package_bytes", 31936),
            ("package_sections", 41), ("rgba_fnv1a", 0xEA490625), ("sequential_reads", 2),
            ("browser_rectangles_exact", 7), ("browser_glyphs_exact", 60),
            ("browser_track_lists_exact", 1), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("column_auto_flow", 1), ("vertical_text_intrinsic", 1),
            ("compatible_first_last_baseline_groups", 1), ("physical_fallback_alignment", 1),
            ("vertical_lr_rl_glyph_positions", 1), ("auto_inline_container_extent", 1),
            ("transparent_glyph_layout", 1), ("visible_glyph_raster", 0),
            ("complete_css_grid1", 0), ("full_w3c_suite", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Grid vertical baseline manifest mismatch: " + key)
    if fields["profile"] != "CSS_GRID_1_VERTICAL_BASELINE" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xC2506FA8" or \
            fields["pixel_scope"] != "visible-640x480-viewport-transparent-glyphs-backgrounds-and-border" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Grid vertical baseline profile/status/identity mismatch")
    for path, content in generate_grid1_vertical_baseline_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Grid vertical baseline reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "baseline-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_GRID_1_VERTICAL_BASELINE" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 111 or \
            evidence["container_records"] != 1 or evidence["track_records"] != 7 or \
            evidence["item_records"] != 6 or evidence["commands"] != 19 or \
            evidence["batches"] != 13 or evidence["draw_calls"] != 11 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Grid vertical baseline evidence inventory mismatch")
    binary = (directory / "baseline-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 41 or expected["sequential_reads"] != 2:
        fail("Grid vertical baseline package identity mismatch")
    rgba = (directory / "baseline-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Grid vertical baseline RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 7 or browser["glyphs_exact"] != 60 or \
            browser["track_lists_exact"] != 1 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Grid vertical baseline Brave comparison mismatch")
    metadata = json.loads((directory / "browser-baseline.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-baseline.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Grid vertical baseline Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("column_auto_flow", "vertical_text_intrinsic", "compatible_first_last_baseline_groups",
                "physical_fallback_alignment", "vertical_lr_rl_glyph_positions",
                "auto_inline_container_extent", "transparent_glyph_layout"):
        if not scope[key]:
            fail("Grid vertical baseline implemented-scope mismatch: " + key)
    for key in ("visible_glyph_raster", "complete_css_grid1", "full_w3c_suite", "browser_identical_claimed"):
        if scope[key]:
            fail("Grid vertical baseline scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_css3_grid_vertical_baseline_smoke",
                   "athena_css3_grid_vertical_baseline_d3d11_smoke",
                   "athena_css3_grid_vertical_baseline_corpus"):
        if target not in cmake:
            fail("Grid vertical baseline CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    if "grid1_vertical_baseline_group" not in source or "grid1_vertical_text" not in source or \
            "ATHENA_CSS3_GRID_CONTAINER_FLOW_COLUMN" not in source:
        fail("Grid vertical baseline implementation is missing")


def validate_transform2d_translate():
    directory = ROOT / "tests/cases/001299_css3_transform_translate/golden"
    fields = golden_fields(directory, "translate-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 112), ("transform_records", 10),
            ("record_bytes", 40), ("clip_records", 10), ("text_runs", 1), ("glyphs", 1),
            ("commands", 11), ("batches", 11), ("draw_calls", 11), ("negative_manifests", 2),
            ("runtime_disable_rejected", 1), ("compile_disable_rejected", 1),
            ("malformed_record_rejected", 1), ("package_bytes", 30656), ("package_sections", 35),
            ("rgba_fnv1a", 0xF1AAC345), ("sequential_reads", 2), ("browser_rectangles_exact", 10),
            ("browser_matrices_exact", 10), ("browser_origins_exact", 10), ("browser_glyphs_exact", 1),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("length_translation", 1),
            ("percentage_translation", 1), ("translation_composition", 1), ("nested_translation", 1),
            ("used_transform_origin", 1), ("none_initial_unset", 1), ("inherit", 1),
            ("scale_rotate_skew_matrix", 0), ("animations_transitions", 0),
            ("complete_css_transforms1", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Transform translate manifest mismatch: " + key)
    if fields["profile"] != "CSS_TRANSFORMS_1_TRANSLATE" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x7C8FC5F7" or \
            fields["pixel_scope"] != "translated-backgrounds-transparent-glyph-geometry" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Transform translate profile/status/identity mismatch")
    for path, content in generate_transform2d_translate_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Transform translate reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "translate-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_TRANSFORMS_1_TRANSLATE" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 112 or \
            evidence["transform_records"] != 10 or evidence["record_bytes"] != 40 or \
            evidence["commands"] != 11 or evidence["batches"] != 11 or evidence["draw_calls"] != 11 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"] or \
            not evidence["runtime_disable_rejected"] or not evidence["compile_disable_rejected"] or \
            not evidence["malformed_record_rejected"]:
        fail("Transform translate evidence inventory mismatch")
    binary = (directory / "translate-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 35 or expected["sequential_reads"] != 2:
        fail("Transform translate package identity mismatch")
    rgba = (directory / "translate-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Transform translate RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 10 or browser["matrices_exact"] != 10 or \
            browser["origins_exact"] != 10 or browser["glyphs_exact"] != 1 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Transform translate Brave comparison mismatch")
    metadata = json.loads((directory / "browser-translate.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-translate.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Transform translate Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("length_translation", "percentage_translation", "translation_composition",
                "nested_translation", "used_transform_origin", "none_initial_unset", "inherit"):
        if not scope[key]:
            fail("Transform translate implemented-scope mismatch: " + key)
    for key in ("scale_rotate_skew_matrix", "animations_transitions", "complete_css_transforms1",
                "browser_identical_claimed"):
        if scope[key]:
            fail("Transform translate scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_transform_translate_smoke", "athena_transform_translate_disabled_smoke",
                   "athena_transform_translate_d3d11_smoke", "athena_transform_translate_corpus",
                   "athena_implementation_transforms1_disabled_cpp11"):
        if target not in cmake:
            fail("Transform translate CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "transform2d_apply" not in source or "ATHENA_FEATURE_TRANSFORMS_1 = 112" not in header or \
            "ATHENA_PACKAGE_SECTION_TRANSFORM_2D_1 = 124" not in header:
        fail("Transform translate implementation is missing")


def validate_transform2d_scale():
    directory = ROOT / "tests/cases/001300_css3_transform_scale/golden"
    fields = golden_fields(directory, "scale-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 112), ("transform_records", 11),
            ("record_bytes", 40), ("clip_records", 10), ("text_runs", 1), ("glyphs", 1),
            ("commands", 11), ("batches", 11), ("draw_calls", 11), ("negative_manifests", 2),
            ("runtime_disable_rejected", 1), ("compile_disable_rejected", 1),
            ("malformed_record_rejected", 1), ("package_bytes", 31040), ("package_sections", 35),
            ("rgba_fnv1a", 0x5C3C5FA5), ("sequential_reads", 2), ("browser_rectangles_exact", 11),
            ("browser_matrices_exact", 11), ("browser_origins_exact", 11), ("browser_glyphs_exact", 1),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("scale", 1), ("scale_x_y", 1),
            ("anisotropic_scale", 1), ("scale_translate_composition", 1),
            ("nested_transform_origin", 1), ("zero_scale", 1), ("inherit", 1),
            ("visible_scaled_glyph_raster", 0), ("rotation_skew_general_matrix", 0),
            ("animations_transitions", 0), ("complete_css_transforms1", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Transform scale manifest mismatch: " + key)
    if fields["profile"] != "CSS_TRANSFORMS_1_SCALE" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x285CA12B" or \
            fields["pixel_scope"] != "scaled-backgrounds-transparent-glyph-geometry" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Transform scale profile/status/identity mismatch")
    for path, content in generate_transform2d_scale_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Transform scale reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "scale-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_TRANSFORMS_1_SCALE" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 112 or \
            evidence["transform_records"] != 11 or evidence["record_bytes"] != 40 or \
            evidence["commands"] != 11 or evidence["batches"] != 11 or evidence["draw_calls"] != 11 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"] or \
            not evidence["runtime_disable_rejected"] or not evidence["compile_disable_rejected"] or \
            not evidence["malformed_record_rejected"]:
        fail("Transform scale evidence inventory mismatch")
    binary = (directory / "scale-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 35 or expected["sequential_reads"] != 2:
        fail("Transform scale package identity mismatch")
    rgba = (directory / "scale-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Transform scale RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 11 or browser["matrices_exact"] != 11 or \
            browser["origins_exact"] != 11 or browser["glyphs_exact"] != 1 or \
            browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Transform scale Brave comparison mismatch")
    metadata = json.loads((directory / "browser-scale.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-scale.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Transform scale Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("scale", "scale_x_y", "anisotropic_scale", "scale_translate_composition",
                "nested_transform_origin", "zero_scale", "inherit"):
        if not scope[key]:
            fail("Transform scale implemented-scope mismatch: " + key)
    for key in ("visible_scaled_glyph_raster", "rotation_skew_general_matrix", "animations_transitions",
                "complete_css_transforms1", "browser_identical_claimed"):
        if scope[key]:
            fail("Transform scale scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_transform_scale_smoke", "athena_transform_scale_d3d11_smoke",
                   "athena_transform_scale_corpus"):
        if target not in cmake:
            fail("Transform scale CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    if "transform2d_axis_aligned" not in source or "transform2d_visible_overflow" not in source:
        fail("Transform scale implementation is missing")


def validate_transform2d_matrix():
    directory = ROOT / "tests/cases/001301_css3_transform_matrix/golden"
    fields = golden_fields(directory, "matrix-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 112), ("transform_records", 8),
            ("world_records", 8), ("local_record_bytes", 40), ("world_record_bytes", 48),
            ("clip_records", 8), ("text_runs", 1), ("glyphs", 1), ("commands", 9),
            ("batches", 9), ("draw_calls", 9), ("negative_manifests", 2),
            ("runtime_disable_rejected", 1), ("compile_disable_rejected", 1),
            ("malformed_record_rejected", 1), ("package_bytes", 29888), ("package_sections", 36),
            ("rgba_fnv1a", 0x940B4F6D), ("sequential_reads", 2), ("browser_rectangles_exact", 8),
            ("browser_matrices_exact", 8), ("browser_origins_exact", 8),
            ("browser_world_matrices_exact", 8), ("browser_glyphs_exact", 1),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("matrix", 1), ("rotate_90", 1),
            ("skew_x_y", 1), ("matrix_composition", 1), ("nested_world_transform", 1),
            ("glyph_rectangle_transform", 1), ("arbitrary_angle_antialiasing", 0),
            ("visible_transformed_glyph_raster", 0), ("animations_transitions", 0),
            ("complete_css_transforms1", 0), ("browser_identical_claimed", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Transform matrix manifest mismatch: " + key)
    if fields["profile"] != "CSS_TRANSFORMS_1_MATRIX" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x86DF48FA" or \
            fields["pixel_scope"] != "affine-backgrounds-transparent-glyph-geometry" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Transform matrix profile/status/identity mismatch")
    for path, content in generate_transform2d_matrix_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Transform matrix reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "matrix-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_TRANSFORMS_1_MATRIX" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 112 or \
            evidence["transform_records"] != 8 or evidence["world_records"] != 8 or \
            evidence["local_record_bytes"] != 40 or evidence["world_record_bytes"] != 48 or \
            evidence["commands"] != 9 or evidence["batches"] != 9 or evidence["draw_calls"] != 9 or \
            not evidence["browser_pixel_exact"] or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"] or \
            not evidence["runtime_disable_rejected"] or not evidence["compile_disable_rejected"] or \
            not evidence["malformed_record_rejected"]:
        fail("Transform matrix evidence inventory mismatch")
    binary = (directory / "matrix-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != expected["bytes"] or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 36 or expected["sequential_reads"] != 2:
        fail("Transform matrix package identity mismatch")
    rgba = (directory / "matrix-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Transform matrix RGBA identity mismatch")
    browser = evidence["browser"]
    pixel = browser["pixel"]
    if browser["rectangles_exact"] != 8 or browser["matrices_exact"] != 8 or \
            browser["origins_exact"] != 8 or browser["world_matrices_exact"] != 8 or \
            browser["glyphs_exact"] != 1 or browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            pixel["differing_pixels"] != 0 or pixel["total_pixels"] != 307200 or \
            pixel["max_channel_delta"] != 0 or not pixel["threshold_pass"]:
        fail("Transform matrix Brave comparison mismatch")
    metadata = json.loads((directory / "browser-matrix.json").read_text(encoding="utf-8"))
    browser_png = (directory / "browser-matrix.png").read_bytes()
    if metadata["browser_version"] != browser["browser_version"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
        fail("Transform matrix Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("matrix", "rotate_90", "skew_x_y", "matrix_composition",
                "nested_world_transform", "glyph_rectangle_transform"):
        if not scope[key]:
            fail("Transform matrix implemented-scope mismatch: " + key)
    for key in ("arbitrary_angle_antialiasing", "visible_transformed_glyph_raster",
                "animations_transitions", "complete_css_transforms1", "browser_identical_claimed"):
        if scope[key]:
            fail("Transform matrix scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_transform_matrix_smoke", "athena_transform_matrix_d3d11_smoke",
                   "athena_transform_matrix_corpus"):
        if target not in cmake:
            fail("Transform matrix CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "transform2d_world_owner" not in source or "transform2d_world_glyphs" not in source or \
            "ATHENA_PACKAGE_SECTION_TRANSFORM_WORLD_2D_1 = 125" not in header or \
            "athena_transform_2d_world_at" not in header:
        fail("Transform matrix implementation is missing")


def validate_animations1():
    directory = ROOT / "tests/cases/001302_css3_animations/golden"
    fields = golden_fields(directory, "animations-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 113), ("animation_records", 12),
            ("keyframe_records", 24), ("variant_records", 6), ("animation_record_bytes", 48),
            ("keyframe_record_bytes", 28), ("variant_record_bytes", 16), ("browser_samples_exact", 72),
            ("commands_per_frame", 12), ("batches_per_frame", 12), ("draw_calls_per_frame", 12),
            ("negative_manifests", 2), ("runtime_disable_rejected", 1), ("compile_disable_rejected", 1),
            ("malformed_record_rejected", 1), ("missing_time_rejected", 1), ("package_bytes", 21696),
            ("package_sections", 41), ("sequential_reads", 2), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 1843200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1), ("keyframes", 1),
            ("longhands", 1), ("shorthand", 1), ("linear", 1), ("cubic_bezier", 1), ("steps", 1),
            ("direction", 1), ("positive_negative_delay", 1), ("fill_modes", 1), ("playback", 1),
            ("paused", 1), ("infinite_iterations", 1), ("deterministic_variants", 1),
            ("multiple_animations_per_element", 0), ("implicit_endpoint_keyframes", 0),
            ("transform_animation", 0), ("transitions", 0), ("complete_css_animations1", 0),
            ("browser_identical_claimed", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Animations manifest mismatch: " + key)
    if fields["profile"] != "CSS_ANIMATIONS_1_BACKGROUND" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xC743FBCE" or \
            fields["pixel_scope"] != "solid-background-color-animation" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Animations profile/status/identity mismatch")
    for path, content in generate_animations1_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Animations reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "animations-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_ANIMATIONS_1_BACKGROUND" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 113 or \
            evidence["animation_records"] != 12 or evidence["keyframe_records"] != 24 or \
            evidence["variant_records"] != 6 or evidence["browser_samples_exact"] != 72 or \
            not evidence["deterministic_repeated_bake"] or not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"] or not evidence["runtime_disable_rejected"] or \
            not evidence["compile_disable_rejected"] or not evidence["malformed_record_rejected"] or \
            not evidence["missing_time_rejected"]:
        fail("Animations evidence inventory mismatch")
    binary = (directory / "animations-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != 21696 or len(binary) != expected["bytes"] or \
            expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 41 or expected["sequential_reads"] != 2:
        fail("Animations package identity mismatch")
    times = (0, 250, 500, 750, 1000, 1250)
    if len(evidence["frames"]) != 6:
        fail("Animations frame evidence count mismatch")
    for index, frame in enumerate(evidence["frames"]):
        rgba = (directory / "animations-{:04d}.rgba".format(times[index])).read_bytes()
        if frame["time_ms"] != times[index] or frame["differing_pixels"] != 0 or \
                frame["total_pixels"] != 307200 or frame["max_channel_delta"] != 0 or \
                not frame["threshold_pass"] or frame["commands"] != 12 or frame["batches"] != 12 or \
                frame["draw_calls"] != 12 or len(rgba) != 640 * 480 * 4 or \
                frame["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
            fail("Animations frame identity mismatch: " + str(times[index]))
    metadata = json.loads((directory / "browser-animations.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != evidence["browser"] or not metadata["from_surface"] or \
            len(metadata["frames"]) != 6:
        fail("Animations Brave capture metadata mismatch")
    for frame in metadata["frames"]:
        browser_png = (directory / frame["png"]).read_bytes()
        if frame["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
            fail("Animations Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("keyframes", "longhands", "shorthand", "linear", "cubic_bezier", "steps",
                "direction", "positive_negative_delay", "fill_modes", "playback", "paused",
                "infinite_iterations", "deterministic_variants"):
        if not scope[key]:
            fail("Animations implemented-scope mismatch: " + key)
    for key in ("multiple_animations_per_element", "implicit_endpoint_keyframes", "transform_animation",
                "transitions", "complete_css_animations1", "browser_identical_claimed"):
        if scope[key]:
            fail("Animations scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_animations_smoke", "athena_animations_disabled_smoke",
                   "athena_animations_d3d11_smoke", "athena_animations_corpus",
                   "athena_implementation_animations1_disabled_cpp11"):
        if target not in cmake:
            fail("Animations CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "parse_at_keyframes" not in source or "class animation_builder" not in source or \
            "ATHENA_FEATURE_ANIMATIONS_1 = 113" not in header or \
            "ATHENA_PACKAGE_SECTION_ANIMATION_1 = 126" not in header or \
            "athena_paint_open_animation" not in header:
        fail("Animations implementation is missing")


def validate_transitions1():
    directory = ROOT / "tests/cases/001303_css3_transitions/golden"
    fields = golden_fields(directory, "transitions-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 114), ("transition_records", 1),
            ("event_records", 3), ("variant_records", 7), ("transition_record_bytes", 44),
            ("event_record_bytes", 12), ("variant_record_bytes", 16), ("browser_frames_exact", 7),
            ("static_sibling_exact", 7), ("commands_per_frame", 2), ("batches_per_frame", 2),
            ("draw_calls_per_frame", 2), ("negative_manifests", 2), ("runtime_disable_rejected", 1),
            ("compile_disable_rejected", 1), ("malformed_record_rejected", 1), ("missing_time_rejected", 1),
            ("independent_feature_switches", 1), ("package_bytes", 7936), ("package_sections", 41), ("sequential_reads", 2),
            ("raster_differing_pixels", 0), ("raster_total_pixels", 2150400),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("longhands", 1), ("shorthand", 1),
            ("interpolation", 1), ("duration", 1), ("positive_negative_delay", 1), ("easing", 1),
            ("cancel", 1), ("restart", 1), ("playback", 1), ("static_sibling", 1),
            ("reversing_adjustment", 0), ("multiple_properties", 0), ("transform_transition", 0),
            ("complete_css_transitions1", 0), ("browser_identical_claimed", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Transitions manifest mismatch: " + key)
    if fields["profile"] != "CSS_TRANSITIONS_1_BACKGROUND" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xA275856C" or \
            fields["pixel_scope"] != "solid-background-color-start-cancel-restart" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Transitions profile/status/identity mismatch")
    for path, content in generate_transitions1_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Transitions reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "transitions-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "CSS_TRANSITIONS_1_BACKGROUND" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 114 or \
            evidence["transition_records"] != 1 or evidence["event_records"] != 3 or \
            evidence["variant_records"] != 7 or evidence["browser_frames_exact"] != 7 or \
            evidence["static_sibling_exact"] != 7 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"] or \
            not evidence["runtime_disable_rejected"] or not evidence["compile_disable_rejected"] or \
            not evidence["malformed_record_rejected"] or not evidence["missing_time_rejected"] or \
            not evidence["independent_feature_switches"]:
        fail("Transitions evidence inventory mismatch")
    binary = (directory / "transitions-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != 7936 or len(binary) != expected["bytes"] or \
            expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 41 or expected["sequential_reads"] != 2:
        fail("Transitions package identity mismatch")
    times = (0, 250, 500, 750, 1000, 1250, 1750)
    if len(evidence["frames"]) != 7:
        fail("Transitions frame evidence count mismatch")
    for index, frame in enumerate(evidence["frames"]):
        rgba = (directory / "transitions-{:04d}.rgba".format(times[index])).read_bytes()
        if frame["time_ms"] != times[index] or frame["differing_pixels"] != 0 or \
                frame["total_pixels"] != 307200 or frame["max_channel_delta"] != 0 or \
                not frame["threshold_pass"] or frame["commands"] != 2 or frame["batches"] != 2 or \
                frame["draw_calls"] != 2 or len(rgba) != 640 * 480 * 4 or \
                frame["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
            fail("Transitions frame identity mismatch: " + str(times[index]))
    metadata = json.loads((directory / "browser-transitions.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != evidence["browser"] or not metadata["from_surface"] or \
            len(metadata["frames"]) != 7:
        fail("Transitions Brave capture metadata mismatch")
    for frame in metadata["frames"]:
        browser_png = (directory / frame["png"]).read_bytes()
        if frame["png_sha256"] != hashlib.sha256(browser_png).hexdigest():
            fail("Transitions Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("longhands", "shorthand", "interpolation", "duration", "positive_negative_delay",
                "easing", "cancel", "restart", "playback", "static_sibling"):
        if not scope[key]:
            fail("Transitions implemented-scope mismatch: " + key)
    for key in ("reversing_adjustment", "multiple_properties", "transform_transition",
                "complete_css_transitions1", "browser_identical_claimed"):
        if scope[key]:
            fail("Transitions scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_transitions_smoke", "athena_transitions_disabled_smoke",
                   "athena_transitions_d3d11_smoke", "athena_transitions_no_animations_smoke",
                   "athena_transitions_corpus", "athena_implementation_transitions1_disabled_cpp11"):
        if target not in cmake:
            fail("Transitions CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "class transition_builder" not in source or "transition-event" not in source or \
            "ATHENA_FEATURE_TRANSITIONS_1 = 114" not in header or \
            "ATHENA_PACKAGE_SECTION_TRANSITION_1 = 137" not in header or \
            "athena_paint_open_transition" not in header:
        fail("Transitions implementation is missing")


def validate_damage():
    directory = ROOT / "tests/cases/001304_dirty_paint/golden"
    fields = golden_fields(directory, "damage-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 115), ("region_records", 1),
            ("region_x", 100), ("region_y", 100), ("region_width", 80), ("region_height", 80),
            ("repainted_pixels", 6400), ("damage_draw_calls", 2), ("full_frame_commands", 2),
            ("full_frame_batches", 2), ("full_frame_draw_calls", 2), ("unchanged_noop", 1),
            ("null_previous_full_redraw", 1), ("overlap_rejected", 1), ("runtime_disable_rejected", 1),
            ("compile_disable_rejected", 1), ("snapshot_computations", 64), ("sequential_reads", 2),
            ("linked_package_bytes", 7936), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("bounded_merge", 1), ("non_overlap", 1), ("clip_intersection", 1),
            ("full_frame_parity", 1), ("noop", 1), ("multithreaded_snapshots", 1),
            ("complex_command_coverage", 0), ("complete_damage_tracking", 0),
            ("browser_identical_claimed", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Damage manifest mismatch: " + key)
    if fields["profile"] != "DIRTY_PAINT_BACKGROUND_VARIANT" or fields["status"] != "PASS" or \
            fields["linked_package_fnv1a"] != "0xA275856C" or fields["rgba_fnv1a"] != "0x5BD785C5" or \
            fields["pixel_scope"] != "solid-background-transition-damage" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Damage profile/status/identity mismatch")
    for path, content in generate_damage_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Damage reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "damage-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "DIRTY_PAINT_BACKGROUND_VARIANT" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 115 or \
            evidence["region_records"] != 1 or evidence["repainted_pixels"] != 6400 or \
            evidence["damage_draw_calls"] != 2 or evidence["snapshot_computations"] != 64 or \
            not evidence["unchanged_noop"] or not evidence["null_previous_full_redraw"] or \
            not evidence["overlap_rejected"] or not evidence["runtime_disable_rejected"] or \
            not evidence["compile_disable_rejected"]:
        fail("Damage evidence inventory mismatch")
    rgba = (directory / "damage-0250.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or evidence["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            evidence["raster_differing_pixels"] != 0 or evidence["raster_total_pixels"] != 307200 or \
            not evidence["raster_threshold_pass"]:
        fail("Damage RGBA identity mismatch")
    linked = evidence["linked_package"]
    binary = (ROOT / linked["path"]).read_bytes()
    if linked["bytes"] != 7936 or linked["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            len(binary) != linked["bytes"]:
        fail("Damage linked package identity mismatch")
    browser_png = (ROOT / evidence["browser_frame"]).read_bytes()
    browser_metadata = json.loads((ROOT / "tests/cases/001303_css3_transitions/golden/browser-transitions.json").read_text(encoding="utf-8"))
    frame = next((item for item in browser_metadata["frames"] if item["time_ms"] == 250), None)
    if frame is None or frame["png_sha256"] != hashlib.sha256(browser_png).hexdigest() or \
            evidence["browser_version"] != browser_metadata["browser_version"]:
        fail("Damage Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("bounded_merge", "non_overlap", "clip_intersection", "full_frame_parity",
                "noop", "null_previous_full_redraw", "multithreaded_snapshots"):
        if not scope[key]:
            fail("Damage implemented-scope mismatch: " + key)
    for key in ("complex_command_coverage", "complete_damage_tracking", "browser_identical_claimed"):
        if scope[key]:
            fail("Damage scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_damage_smoke", "athena_damage_disabled_smoke",
                   "athena_damage_d3d11_smoke", "athena_damage_threads_smoke", "athena_damage_corpus",
                   "athena_implementation_dirty_paint_disabled_cpp11"):
        if target not in cmake:
            fail("Damage CTest registration is incomplete: " + target)
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "ATHENA_FEATURE_DIRTY_PAINT = 115" not in header or "athena_damage_compute" not in header or \
            "athena_detail_reference_draw_region" not in header or \
            "athena_detail_d3d_draw_region" not in header:
        fail("Damage implementation is missing")


def validate_media_queries():
    directory = ROOT / "tests/cases/001305_media_queries/golden"
    fields = golden_fields(directory, "media-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 116), ("condition_records", 33),
            ("media_groups", 16), ("media_branches", 17), ("media_record_bytes", 32),
            ("media_variant_records", 12), ("media_variant_directories", 84),
            ("media_variant_record_bytes", 16), ("responsive_raster_differing_pixels", 0),
            ("responsive_raster_total_pixels", 12073916), ("responsive_raster_exact", 1),
            ("responsive_variants", 1), ("environment_count", 14), ("browser_evaluations_exact", 224), ("commands", 15),
            ("batches", 15), ("draw_calls", 15), ("negative_manifests", 2),
            ("runtime_disable_rejected", 1), ("compile_disable_rejected", 1),
            ("malformed_record_rejected", 1), ("package_bytes", 39744), ("package_sections", 41),
            ("rgba_fnv1a", 0x7592C1C5), ("sequential_reads", 2), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("width", 1), ("height", 1), ("orientation", 1), ("aspect_ratio", 1), ("resolution", 1),
            ("not_only_and_or", 1), ("nested", 1), ("print", 1), ("unknown_media_type", 1),
            ("responsive_variants", 1), ("dynamic_relayout", 0), ("complete_mediaqueries3", 0),
            ("browser_identical_claimed", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Media manifest mismatch: " + key)
    if fields["profile"] != "MEDIA_QUERIES_3_EVALUATOR" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xE72DB257" or \
            fields["pixel_scope"] != "media-query-responsive-variants" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Media profile/status/identity mismatch")
    for path, content in generate_media_queries_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Media reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "media-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "MEDIA_QUERIES_3_EVALUATOR" or \
            evidence["status"] != "PASS" or evidence["feature_id"] != 116 or \
            evidence["condition_records"] != 33 or evidence["media_groups"] != 16 or \
            evidence["media_branches"] != 17 or evidence["media_record_bytes"] != 32 or \
            evidence["media_variant_records"] != 12 or evidence["media_variant_directories"] != 84 or \
            evidence["media_variant_record_bytes"] != 16 or evidence["responsive_raster_differing_pixels"] != 0 or \
            evidence["responsive_raster_total_pixels"] != 12073916 or \
            evidence["environment_count"] != 14 or evidence["browser_evaluations_exact"] != 224 or \
            not evidence["deterministic_repeated_bake"] or not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"] or not evidence["runtime_disable_rejected"] or \
            not evidence["compile_disable_rejected"] or not evidence["malformed_record_rejected"]:
        fail("Media evidence inventory mismatch")
    binary = (directory / "media-v1.athb").read_bytes()
    expected = evidence["package"]
    if len(binary) != 39744 or len(binary) != expected["bytes"] or \
            expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["sections"] != 41 or expected["sequential_reads"] != 2:
        fail("Media package identity mismatch")
    rgba = (directory / "media-v1.rgba").read_bytes()
    if len(rgba) != 640 * 480 * 4 or expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
        fail("Media RGBA identity mismatch")
    metadata = json.loads((directory / "browser-media.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != evidence["browser"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256((directory / "browser-media.png").read_bytes()).hexdigest() or \
            len(metadata["frames"]) != 14 or len(metadata["groups"]) != 16:
        fail("Media Brave capture identity mismatch")
    evaluator = json.loads((directory / "athena-media.json").read_text(encoding="utf-8"))
    expected_evaluations = {(frame["width"], frame["height"], frame["media_type"]): frame["matches"]
        for frame in metadata["frames"]}
    actual_evaluations = {(frame["width"], frame["height"],
        "print" if frame["media_type"] == 2 else "screen"): frame["matches"]
        for frame in evaluator["environments"]}
    if expected_evaluations != actual_evaluations:
        fail("Media evaluator differs from matchMedia")
    dimensions = ((320,568),(360,800),(375,812),(390,844),(414,896),(768,1024),
        (1024,768),(1280,720),(1366,768),(1440,900),(1920,1080),(2560,1440))
    for frame in metadata["frames"]:
        if frame["png_sha256"] != hashlib.sha256((directory / frame["png"]).read_bytes()).hexdigest():
            fail("Media responsive Brave capture identity mismatch")
    if len(evidence["responsive_frames"]) != 12:
        fail("Media responsive frame inventory mismatch")
    for index, frame in enumerate(evidence["responsive_frames"]):
        width, height = dimensions[index]
        rgba = (directory / "media-{}x{}.rgba".format(width, height)).read_bytes()
        if frame["width"] != width or frame["height"] != height or frame["differing_pixels"] != 0 or \
                frame["total_pixels"] != width * height or frame["max_channel_delta"] != 0 or \
                not frame["threshold_pass"] or len(rgba) != width * height * 4 or \
                frame["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)):
            fail("Media responsive frame identity mismatch: {}x{}".format(width, height))
    scope = evidence["scope"]
    for key in ("width", "height", "orientation", "aspect_ratio", "resolution",
                "not_only_and_or", "nested", "print", "unknown_media_type", "responsive_variants"):
        if not scope[key]:
            fail("Media implemented-scope mismatch: " + key)
    for key in ("dynamic_relayout", "complete_mediaqueries3", "browser_identical_claimed"):
        if scope[key]:
            fail("Media scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_media_queries_smoke", "athena_media_queries_disabled_smoke",
                   "athena_media_queries_d3d11_smoke", "athena_media_variants_smoke",
                   "athena_media_variants_d3d11_smoke", "athena_media_queries_corpus",
                   "athena_implementation_mediaqueries3_disabled_cpp11"):
        if target not in cmake:
            fail("Media CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "parse_media_queries" not in source or "media_queries_" not in source or \
            "ATHENA_FEATURE_MEDIA_QUERIES_3 = 116" not in header or \
            "ATHENA_PACKAGE_SECTION_MEDIA_QUERY_3 = 148" not in header or \
            "athena_media_query_matches" not in header:
        fail("Media implementation is missing")


def validate_variables1():
    directory = ROOT / "tests/cases/001306_css3_variables/golden"
    fields = golden_fields(directory, "variables-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 117), ("custom_records", 29),
            ("resolved_uses", 17), ("browser_records", 15), ("commands", 14), ("batches", 14),
            ("draw_calls", 14), ("negative_manifests", 3), ("max_custom_per_node", 4),
            ("max_references", 8), ("runtime_disable_rejected", 1), ("compile_disable_rejected", 1),
            ("malformed_record_rejected", 1), ("package_bytes", 12160), ("package_sections", 33),
            ("rgba_fnv1a", 0x50A86A05), ("sequential_reads", 2), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("inheritance", 1), ("important", 1), ("inline", 1), ("nested_fallback", 1),
            ("cycles", 1), ("invalid_at_computed_value_time", 1), ("whole_value_substitution", 1),
            ("token_stream_interpolation", 0), ("arbitrary_property_substitution", 0),
            ("custom_property_animation", 0), ("complete_variables1", 0), ("browser_identical_claimed", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Variables manifest mismatch: " + key)
    if fields["profile"] != "CSS_VARIABLES_1_BOUNDED_CASCADE" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xA88FFB12" or \
            fields["pixel_scope"] != "variables-whole-value-cascade" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Variables profile/status/identity mismatch")
    for path, content in generate_variables1_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Variables reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "variables-v1.json").read_text(encoding="utf-8"))
    expected = evidence["package"]
    binary = (directory / "variables-v1.athb").read_bytes()
    rgba = (directory / "variables-v1.rgba").read_bytes()
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or evidence["feature_id"] != 117 or \
            evidence["custom_records"] != 29 or evidence["resolved_uses"] != 17 or \
            len(binary) != 12160 or expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or expected["sequential_reads"] != 2 or \
            not evidence["deterministic_repeated_bake"] or not evidence["deterministic_reversed_source_order"] or \
            not evidence["deterministic_crlf_sources"]:
        fail("Variables package/evidence identity mismatch")
    metadata = json.loads((directory / "browser-variables.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != evidence["browser"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256((directory / "browser-variables.png").read_bytes()).hexdigest() or \
            len(metadata["records"]) != 15:
        fail("Variables Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("inheritance", "important", "inline", "nested_fallback", "cycles",
                "invalid_at_computed_value_time", "whole_value_substitution"):
        if not scope[key]:
            fail("Variables implemented-scope mismatch: " + key)
    for key in ("token_stream_interpolation", "arbitrary_property_substitution",
                "custom_property_animation", "complete_variables1", "browser_identical_claimed"):
        if scope[key]:
            fail("Variables scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_variables_smoke", "athena_variables_disabled_smoke",
                   "athena_variables_d3d11_smoke", "athena_variables_corpus",
                   "athena_implementation_variables1_disabled_cpp11"):
        if target not in cmake:
            fail("Variables CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "prepare_variable_strings" not in source or "resolve_variable" not in source or \
            "ATHENA_FEATURE_VARIABLES_1 = 117" not in header or \
            "ATHENA_PACKAGE_SECTION_VARIABLES_1 = 158" not in header or \
            "athena_variable_parse" not in header:
        fail("Variables implementation is missing")


def validate_containment():
    directory = ROOT / "tests/cases/001307_css3_containment/golden"
    fields = golden_fields(directory, "containment-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 118), ("records", 9), ("browser_records", 9),
            ("commands", 20), ("batches", 16), ("clips", 14), ("draw_calls", 15),
            ("negative_manifests", 2), ("invalid_values_ignored", 1), ("runtime_disable_rejected", 1),
            ("compile_disable_rejected", 1), ("malformed_record_rejected", 1),
            ("package_bytes", 12352), ("package_sections", 31), ("rgba_fnv1a", 0x447C603D),
            ("sequential_reads", 2), ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("none_strict_content", 1), ("layout", 1),
            ("paint", 1), ("size", 1), ("inline_size", 1), ("style_computed", 1),
            ("padding_box_clips", 1), ("absolute_containing_block", 1), ("external_float_bfc", 1),
            ("style_counter_scoping", 0), ("inline_elements", 0), ("complete_contain1", 0),
            ("complete_contain3", 0), ("browser_identical_claimed", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Containment manifest mismatch: " + key)
    if fields["profile"] != "CSS_CONTAIN_1_3_BOUNDED" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x5083DE29" or \
            fields["pixel_scope"] != "contain-layout-paint-size-inline-size" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Containment profile/status/identity mismatch")
    for path, content in generate_containment_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Containment reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "containment-v1.json").read_text(encoding="utf-8"))
    expected = evidence["package"]
    binary = (directory / "containment-v1.athb").read_bytes()
    rgba = (directory / "containment-v1.rgba").read_bytes()
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or evidence["feature_id"] != 118 or \
            evidence["records"] != 9 or evidence["draw_calls"] != 15 or len(binary) != 12352 or \
            expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            expected["sequential_reads"] != 2 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Containment package/evidence identity mismatch")
    metadata = json.loads((directory / "browser-containment.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != evidence["browser"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256((directory / "browser-containment.png").read_bytes()).hexdigest() or \
            len(metadata["records"]) != 9:
        fail("Containment Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("none_strict_content", "layout", "paint", "size", "inline_size", "style_computed",
                "padding_box_clips", "absolute_containing_block", "external_float_bfc"):
        if not scope[key]:
            fail("Containment implemented-scope mismatch: " + key)
    for key in ("style_counter_scoping", "inline_elements", "complete_contain1", "complete_contain3",
                "browser_identical_claimed"):
        if scope[key]:
            fail("Containment scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_containment_smoke", "athena_containment_disabled_smoke",
                   "athena_containment_d3d11_smoke", "athena_containment_corpus",
                   "athena_implementation_containment_disabled_cpp11"):
        if target not in cmake:
            fail("Containment CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "apply_containment_declaration" not in source or "containment_records_" not in source or \
            "ATHENA_FEATURE_CONTAINMENT = 118" not in header or \
            "ATHENA_PACKAGE_SECTION_CONTAINMENT = 160" not in header or \
            "athena_containment_at" not in header:
        fail("Containment implementation is missing")


def validate_willchange():
    directory = ROOT / "tests/cases/001308_css3_will_change/golden"
    fields = golden_fields(directory, "will-change-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 119), ("records", 10), ("property_records", 10),
            ("browser_records", 10), ("commands", 9), ("batches", 9), ("draw_calls", 9),
            ("negative_manifests", 2), ("invalid_values_ignored", 1), ("runtime_disable_rejected", 1),
            ("compile_disable_rejected", 1), ("malformed_record_rejected", 1),
            ("package_bytes", 7104), ("package_sections", 31), ("rgba_fnv1a", 0xD45E9A05),
            ("sequential_reads", 2), ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("auto", 1), ("known_properties", 1),
            ("custom_idents", 1), ("inheritance", 1), ("stacking_flag", 1), ("max_properties", 4),
            ("var_substitution", 0), ("compositor_layers", 0), ("complete_will_change1", 0),
            ("browser_identical_claimed", 0), ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Will Change manifest mismatch: " + key)
    if fields["profile"] != "CSS_WILL_CHANGE_1_BOUNDED" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xFF12A14A" or fields["pixel_scope"] != "will-change-computed-hints" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Will Change profile/status/identity mismatch")
    for path, content in generate_willchange_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Will Change reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "will-change-v1.json").read_text(encoding="utf-8"))
    expected = evidence["package"]
    binary = (directory / "will-change-v1.athb").read_bytes()
    rgba = (directory / "will-change-v1.rgba").read_bytes()
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or evidence["feature_id"] != 119 or \
            evidence["records"] != 10 or evidence["property_records"] != 10 or len(binary) != 7104 or \
            expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            expected["sequential_reads"] != 2 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Will Change package/evidence identity mismatch")
    metadata = json.loads((directory / "browser-will-change.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != evidence["browser"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256((directory / "browser-will-change.png").read_bytes()).hexdigest() or \
            len(metadata["records"]) != 10:
        fail("Will Change Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("auto", "known_properties", "custom_idents", "inheritance", "stacking_flag"):
        if not scope[key]:
            fail("Will Change implemented-scope mismatch: " + key)
    for key in ("var_substitution", "compositor_layers", "complete_will_change1", "browser_identical_claimed"):
        if scope[key]:
            fail("Will Change scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_willchange_smoke", "athena_willchange_disabled_smoke",
                   "athena_willchange_d3d11_smoke", "athena_willchange_corpus",
                   "athena_implementation_willchange1_disabled_cpp11"):
        if target not in cmake:
            fail("Will Change CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "apply_will_change_declaration" not in source or "willchange1_properties_" not in source or \
            "ATHENA_FEATURE_WILL_CHANGE_1 = 119" not in header or \
            "ATHENA_PACKAGE_SECTION_WILL_CHANGE_1 = 161" not in header or \
            "athena_will_change_at" not in header:
        fail("Will Change implementation is missing")


def validate_multicol():
    directory = ROOT / "tests/cases/001309_css3_multicol/golden"
    fields = golden_fields(directory, "multicol-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 120), ("containers", 3), ("items", 15),
            ("browser_cells", 15), ("commands", 18), ("batches", 18), ("draw_calls", 18),
            ("negative_manifests", 2), ("invalid_values_ignored", 1), ("runtime_disable_rejected", 1),
            ("compile_disable_rejected", 1), ("malformed_record_rejected", 1),
            ("package_bytes", 9664), ("package_sections", 31), ("rgba_fnv1a", 0x47D79F95),
            ("sequential_reads", 2), ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("column_count", 1), ("column_width", 1),
            ("column_gap", 1), ("fill_auto", 1), ("span_all", 1), ("shorthand", 1),
            ("definite_height", 1), ("balanced_fill", 0), ("child_fragmentation", 0),
            ("column_rules", 0), ("overflow_columns", 0), ("complete_multicol1", 0),
            ("browser_identical_claimed", 0), ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Multicol manifest mismatch: " + key)
    if fields["profile"] != "CSS_MULTICOL_1_DEFINITE_AUTO" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x454253ED" or fields["pixel_scope"] != "multicol-definite-auto-fill" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Multicol profile/status/identity mismatch")
    for path, content in generate_multicol_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Multicol reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "multicol-v1.json").read_text(encoding="utf-8"))
    expected = evidence["package"]
    binary = (directory / "multicol-v1.athb").read_bytes()
    rgba = (directory / "multicol-v1.rgba").read_bytes()
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or evidence["feature_id"] != 120 or \
            evidence["containers"] != 3 or evidence["items"] != 15 or len(binary) != 9664 or \
            expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            expected["sequential_reads"] != 2 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Multicol package/evidence identity mismatch")
    metadata = json.loads((directory / "browser-multicol.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != evidence["browser"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256((directory / "browser-multicol.png").read_bytes()).hexdigest() or \
            len(metadata["cells"]) != 15 or len(metadata["containers"]) != 3:
        fail("Multicol Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("column_count", "column_width", "column_gap", "fill_auto", "span_all",
                "shorthand", "definite_height"):
        if not scope[key]:
            fail("Multicol implemented-scope mismatch: " + key)
    for key in ("balanced_fill", "child_fragmentation", "column_rules", "overflow_columns",
                "complete_multicol1", "browser_identical_claimed"):
        if scope[key]:
            fail("Multicol scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_multicol_smoke", "athena_multicol_disabled_smoke",
                   "athena_multicol_d3d11_smoke", "athena_multicol_corpus",
                   "athena_implementation_multicol1_disabled_cpp11"):
        if target not in cmake:
            fail("Multicol CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "apply_multicol_declaration" not in source or "multicol1_items_" not in source or \
            "ATHENA_FEATURE_MULTICOL_1 = 120" not in header or \
            "ATHENA_PACKAGE_SECTION_MULTICOL_1 = 163" not in header or \
            "athena_multicol_at" not in header:
        fail("Multicol implementation is missing")


def validate_multicol_balance():
    directory = ROOT / "tests/cases/001310_css3_multicol_balance/golden"
    fields = golden_fields(directory, "balance-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 120), ("containers", 2), ("items", 7),
            ("browser_cells", 7), ("commands", 9), ("batches", 9), ("draw_calls", 9),
            ("negative_manifests", 2), ("invalid_values_ignored", 1), ("runtime_disable_rejected", 1),
            ("compile_disable_rejected", 1), ("malformed_record_rejected", 1),
            ("package_bytes", 6784), ("package_sections", 33), ("rgba_fnv1a", 0xF37E2315),
            ("sequential_reads", 2), ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("balanced_fill", 1), ("auto_height", 1),
            ("two_columns", 1), ("contiguous_partition", 1), ("break_inside_avoid", 1),
            ("child_fragmentation", 0), ("column_rules", 0), ("complete_multicol1", 0),
            ("browser_identical_claimed", 0), ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Multicol balance manifest mismatch: " + key)
    if fields["profile"] != "CSS_MULTICOL_1_BALANCED_AUTO_HEIGHT" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xEC1C3836" or fields["pixel_scope"] != "multicol-balanced-auto-height" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Multicol balance profile/status/identity mismatch")
    for path, content in generate_multicol_balance_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Multicol balance reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "balance-v1.json").read_text(encoding="utf-8"))
    expected = evidence["package"]
    binary = (directory / "balance-v1.athb").read_bytes()
    rgba = (directory / "balance-v1.rgba").read_bytes()
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or evidence["feature_id"] != 120 or \
            evidence["containers"] != 2 or evidence["items"] != 7 or len(binary) != 6784 or \
            expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            expected["sequential_reads"] != 2 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Multicol balance package/evidence identity mismatch")
    metadata = json.loads((directory / "browser-balance.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != evidence["browser"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256((directory / "browser-balance.png").read_bytes()).hexdigest() or \
            len(metadata["cells"]) != 7 or len(metadata["containers"]) != 2:
        fail("Multicol balance Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("balanced_fill", "auto_height", "two_columns", "contiguous_partition", "break_inside_avoid"):
        if not scope[key]:
            fail("Multicol balance implemented-scope mismatch: " + key)
    for key in ("child_fragmentation", "column_rules", "complete_multicol1", "browser_identical_claimed"):
        if scope[key]:
            fail("Multicol balance scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_multicol_balance_smoke", "athena_multicol_balance_d3d11_smoke",
                   "athena_multicol_balance_corpus"):
        if target not in cmake:
            fail("Multicol balance CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    if "multicol_balance_reflow" not in source:
        fail("Multicol balance implementation is missing")


def validate_multicol_rules():
    directory = ROOT / "tests/cases/001311_css3_multicol_rules/golden"
    fields = golden_fields(directory, "rules-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 121), ("containers", 2), ("items", 7),
            ("rule_records", 2), ("browser_cells", 7), ("commands", 11), ("batches", 11),
            ("draw_calls", 11), ("negative_manifests", 2), ("invalid_values_ignored", 1),
            ("runtime_disable_rejected", 1), ("compile_disable_rejected", 1),
            ("malformed_record_rejected", 1), ("package_bytes", 7040), ("package_sections", 34),
            ("rgba_fnv1a", 0xED9B6285), ("sequential_reads", 2), ("raster_differing_pixels", 0),
            ("raster_total_pixels", 307200), ("raster_threshold_pass", 1), ("raster_exact", 1),
            ("deterministic_repeated", 1), ("deterministic_reversed_crlf", 1),
            ("rule_shorthand", 1), ("longhands", 1), ("solid_rules", 1), ("definite_height", 1),
            ("balanced_height", 1), ("gap_clamping", 1), ("non_solid_styles", 0),
            ("spanner_rule_segments", 0), ("complete_multicol1", 0), ("browser_identical_claimed", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Multicol rules manifest mismatch: " + key)
    if fields["profile"] != "CSS_MULTICOL_1_RULES" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x42304BA6" or fields["pixel_scope"] != "multicol-rules-solid" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Multicol rules profile/status/identity mismatch")
    for path, content in generate_multicol_rules_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Multicol rules reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "rules-v1.json").read_text(encoding="utf-8"))
    expected = evidence["package"]
    binary = (directory / "rules-v1.athb").read_bytes()
    rgba = (directory / "rules-v1.rgba").read_bytes()
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or evidence["feature_id"] != 121 or \
            evidence["rule_records"] != 2 or len(binary) != 7040 or \
            expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            expected["sequential_reads"] != 2 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Multicol rules package/evidence identity mismatch")
    metadata = json.loads((directory / "browser-rules.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != evidence["browser"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256((directory / "browser-rules.png").read_bytes()).hexdigest() or \
            len(metadata["cells"]) != 7 or len(metadata["containers"]) != 2:
        fail("Multicol rules Brave capture identity mismatch")
    scope = evidence["scope"]
    for key in ("rule_shorthand", "longhands", "solid_rules", "definite_height",
                "balanced_height", "gap_clamping"):
        if not scope[key]:
            fail("Multicol rules implemented-scope mismatch: " + key)
    for key in ("non_solid_styles", "spanner_rule_segments", "complete_multicol1",
                "browser_identical_claimed"):
        if scope[key]:
            fail("Multicol rules scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_multicol_rules_smoke", "athena_multicol_rules_disabled_smoke",
                   "athena_multicol_rules_d3d11_smoke", "athena_multicol_rules_corpus",
                   "athena_implementation_multicol_rules_disabled_cpp11"):
        if target not in cmake:
            fail("Multicol rules CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "apply_multicol_rule_declaration" not in source or "multicol_rule_records_" not in source or \
            "ATHENA_FEATURE_MULTICOL_RULES = 121" not in header or \
            "ATHENA_PACKAGE_SECTION_MULTICOL_RULES_1 = 165" not in header or \
            "athena_multicol_rule_at" not in header:
        fail("Multicol rules implementation is missing")


def validate_regions():
    directory = ROOT / "tests/cases/001312_css3_regions/golden"
    fields = golden_fields(directory, "regions-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 122), ("records", 3), ("browser_records", 3),
            ("commands", 3), ("batches", 3), ("draw_calls", 3), ("negative_manifests", 2),
            ("invalid_values_ignored", 1), ("runtime_disable_rejected", 1),
            ("compile_disable_rejected", 1), ("malformed_record_rejected", 1),
            ("package_bytes", 3904), ("package_sections", 30), ("rgba_fnv1a", 0xB4422A85),
            ("sequential_reads", 2), ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("flow_into", 1), ("flow_from", 1),
            ("region_overflow", 1), ("reflow", 0), ("region_chains", 0),
            ("browser_regions_supported", 0), ("complete_regions3", 0), ("browser_identical_claimed", 0),
            ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Regions manifest mismatch: " + key)
    if fields["profile"] != "CSS_REGIONS_3_DECLARATIONS" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0xBFC2ED50" or fields["pixel_scope"] != "regions-declarations-no-reflow" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Regions profile/status/identity mismatch")
    for path, content in generate_regions_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Regions reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "regions-v1.json").read_text(encoding="utf-8"))
    expected = evidence["package"]
    binary = (directory / "regions-v1.athb").read_bytes()
    rgba = (directory / "regions-v1.rgba").read_bytes()
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or evidence["feature_id"] != 122 or \
            evidence["records"] != 3 or len(binary) != 3904 or \
            expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            expected["sequential_reads"] != 2 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Regions package/evidence identity mismatch")
    metadata = json.loads((directory / "browser-regions.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != evidence["browser"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256((directory / "browser-regions.png").read_bytes()).hexdigest() or \
            len(metadata["records"]) != 3 or any(metadata["supports"][key] for key in ("into", "from", "overflow")):
        fail("Regions Brave support/capture identity mismatch")
    scope = evidence["scope"]
    for key in ("flow_into", "flow_from", "region_overflow"):
        if not scope[key]:
            fail("Regions implemented-scope mismatch: " + key)
    for key in ("reflow", "region_chains", "browser_regions_supported", "complete_regions3",
                "browser_identical_claimed"):
        if scope[key]:
            fail("Regions scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_regions_smoke", "athena_regions_disabled_smoke",
                   "athena_regions_d3d11_smoke", "athena_regions_corpus",
                   "athena_implementation_regions3_disabled_cpp11"):
        if target not in cmake:
            fail("Regions CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "apply_region_declaration" not in source or "region_records_" not in source or \
            "ATHENA_FEATURE_REGIONS_3 = 122" not in header or \
            "ATHENA_PACKAGE_SECTION_REGION_FLOW_3 = 166" not in header or \
            "athena_region_flow_at" not in header:
        fail("Regions implementation is missing")


def validate_shapes():
    directory = ROOT / "tests/cases/001313_css3_shapes/golden"
    fields = golden_fields(directory, "shapes-manifest.txt")
    for key, value in (("schema", 1), ("feature_id", 123), ("records", 5), ("browser_rectangles", 3),
            ("commands", 6), ("batches", 6), ("draw_calls", 6), ("negative_manifests", 2),
            ("invalid_values_ignored", 1), ("runtime_disable_rejected", 1),
            ("compile_disable_rejected", 1), ("malformed_record_rejected", 1),
            ("package_bytes", 5952), ("package_sections", 30), ("rgba_fnv1a", 0x67A995B5),
            ("sequential_reads", 2), ("raster_differing_pixels", 0), ("raster_total_pixels", 307200),
            ("raster_threshold_pass", 1), ("raster_exact", 1), ("deterministic_repeated", 1),
            ("deterministic_reversed_crlf", 1), ("inset_outside", 1), ("inline_atomic_exclusions", 1),
            ("shape_margin_records", 1), ("shape_image_threshold_records", 1),
            ("historical_shape_record", 1), ("text_line_shapes", 0), ("image_threshold_raster", 0),
            ("circle_ellipse_polygon_url", 0), ("exclusion_positioning", 0), ("complete_shapes1", 0),
            ("browser_identical_claimed", 0), ("d3d_reference_parity", 1 if sys.platform == "win32" else 0),
            ("d3d_non_windows_rejection", 1 if sys.platform != "win32" else 0)):
        if int(fields[key], 0) != value:
            fail("Shapes manifest mismatch: " + key)
    if fields["profile"] != "CSS_SHAPES_1_INLINE_EXCLUSIONS" or fields["status"] != "PASS" or \
            fields["package_fnv1a"] != "0x6C5FA134" or \
            fields["pixel_scope"] != "shapes-inline-atomic-inset-margin" or \
            float(fields["raster_ratio_per_mille"]) != 0.0:
        fail("Shapes profile/status/identity mismatch")
    for path, content in generate_shapes_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("Shapes reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "shapes-v1.json").read_text(encoding="utf-8"))
    expected = evidence["package"]
    binary = (directory / "shapes-v1.athb").read_bytes()
    rgba = (directory / "shapes-v1.rgba").read_bytes()
    if evidence["schema"] != 1 or evidence["status"] != "PASS" or evidence["feature_id"] != 123 or \
            evidence["records"] != 5 or len(binary) != 5952 or \
            expected["fnv1a"] != "0x{:08X}".format(fnv1a(binary)) or \
            expected["rgba_fnv1a"] != "0x{:08X}".format(fnv1a(rgba)) or \
            expected["sequential_reads"] != 2 or not evidence["deterministic_repeated_bake"] or \
            not evidence["deterministic_reversed_source_order"] or not evidence["deterministic_crlf_sources"]:
        fail("Shapes package/evidence identity mismatch")
    metadata = json.loads((directory / "browser-shapes.json").read_text(encoding="utf-8"))
    if metadata["browser_version"] != evidence["browser"] or not metadata["from_surface"] or \
            metadata["png_sha256"] != hashlib.sha256((directory / "browser-shapes.png").read_bytes()).hexdigest() or \
            len(metadata["after"]) != 3 or len(metadata["floats"]) != 3 or \
            not all(metadata["supports"][key] for key in ("outside", "margin", "threshold")) or \
            metadata["supports"]["shape"]:
        fail("Shapes Brave support/capture identity mismatch")
    scope = evidence["scope"]
    for key in ("inset_outside", "inline_atomic_exclusions", "shape_margin_records",
                "shape_image_threshold_records", "historical_shape_record"):
        if not scope[key]:
            fail("Shapes implemented-scope mismatch: " + key)
    for key in ("text_line_shapes", "image_threshold_raster", "circle_ellipse_polygon_url",
                "exclusion_positioning", "complete_shapes1", "browser_identical_claimed"):
        if scope[key]:
            fail("Shapes scope exceeds implemented behavior: " + key)
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_shapes_smoke", "athena_shapes_disabled_smoke",
                   "athena_shapes_d3d11_smoke", "athena_shapes_corpus",
                   "athena_implementation_shapes1_disabled_cpp11"):
        if target not in cmake:
            fail("Shapes CTest registration is incomplete: " + target)
    source = (ROOT / "tools/athena_bake.cpp").read_text(encoding="utf-8")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "apply_shape_declaration" not in source or "shape_records_" not in source or \
            "historical_shape_inset_q4" not in source or "ATHENA_FEATURE_SHAPES_1 = 123" not in header or \
            "ATHENA_PACKAGE_SECTION_SHAPE_1 = 167" not in header or "athena_shape_at" not in header:
        fail("Shapes implementation is missing")


def validate_document_nodes():
    case = "001187_html50_document_nodes"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "document-manifest.txt")
    for key, value in (("html_profile", 7), ("css_profile", 4),
            ("document_feature_id", 50), ("comment_feature_id", 49),
            ("dom_section_version", 3), ("sections", 16), ("documents", 1),
            ("sources", 2), ("sequential_reads", 2), ("dom_nodes", 17),
            ("doctype_nodes", 1), ("pi_nodes", 1), ("comment_nodes", 2),
            ("corpus_supported", 765), ("corpus_pending", 0), ("corpus_excluded", 168),
            ("browser_documents", 150), ("dom_differences", 0), ("size", 1216)):
        if int(fields[key], 0) != value:
            fail("document manifest mismatch: " + key)
    size, identity = validate_golden(case, "document-v1.athb", "document-manifest.txt")
    if int(fields["size"], 0) != size or int(fields["fnv1a"], 0) != identity or \
            fields["package_flags"] != "0x0031":
        fail("document package identity/flags mismatch")
    for path, content in generate_document_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("document reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "document-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_0_DOCUMENT_NODES" or \
            evidence["status"] != "PASS" or evidence["package"]["document_feature_id"] != 50 or \
            evidence["package"]["comment_feature_id"] != 49 or \
            evidence["package"]["dom_section_version"] != 3 or \
            evidence["package"]["dom_nodes"] != 17 or \
            evidence["browser_comparison"]["dom_differences"] != 0:
        fail("document behavior/browser inventory mismatch")
    if evidence["scope"]["full_html5_conformance_claimed"] or \
            evidence["scope"]["full_doctype_public_system_claimed"] or \
            not evidence["scope"]["simple_doctype_supported"] or \
            not evidence["scope"]["pi_and_comment_serialization_claimed"] or \
            not evidence["scope"]["old_packages_byte_identical"]:
        fail("document scope exceeds implemented behavior")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("document input hash mismatch")
    metadata = evidence["browser_metadata"]
    if metadata["fnv1a"] != html50_metadata_content_id(ROOT / metadata["path"]):
        fail("document browser metadata hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_document_smoke", "athena_document_disabled_smoke",
                   "athena_document_bake_smoke", "athena_document_corpus",
                   "athena_implementation_document_nodes_disabled_cpp11"):
        if target not in cmake:
            fail("document target is not registered: " + target)
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "ATHENA_FEATURE_HTML_5_0_DOCUMENT_NODES = 50" not in header or \
            "ATHENA_HTML50_DOCUMENT_NODES_ENABLED=0" not in cmake:
        fail("document feature/compile-disabled contract is missing")


def validate_html51_temporal():
    case = "001181_html51_temporal"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "temporal-manifest.txt")
    for key, value in (("html_profile", 8), ("css_profile", 4), ("base_feature_id", 42),
            ("delta_feature_id", 45), ("field_count", 38), ("exact_matches", 38),
            ("unexpected_differences", 0), ("invalid_controls", 12),
            ("real_get_submissions", 1), ("dom_documents", 1), ("dom_differences", 0)):
        if int(fields[key], 0) != value:
            fail("HTML 5.1 temporal manifest mismatch: " + key)
    size, identity = validate_golden(case, "temporal-v1.athb", "temporal-manifest.txt")
    if int(fields["size"], 0) != size or int(fields["fnv1a"], 0) != identity or \
            int(fields["post_body_fnv1a"], 0) != fnv1a(HTML51_TEMPORAL_BODY.encode("ascii")):
        fail("HTML 5.1 temporal package/body identity mismatch")
    for generated in (generate_html51_temporal_support(), generate_html51_temporal_evidence()):
        for path, content in generated.items():
            if not path.is_file() or path.read_bytes() != content:
                fail("HTML 5.1 temporal reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "temporal-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_1_TEMPORAL_INPUT_STATES" or \
            evidence["status"] != "PASS" or evidence["package"]["delta_feature_id"] != 45 or \
            evidence["browser_comparison"]["exact_matches"] != 38 or \
            evidence["browser_comparison"]["unexpected_differences"] != 0 or \
            evidence["browser_comparison"]["validity_controls"] != 38 or \
            evidence["browser_comparison"]["invalid_controls"] != 12:
        fail("HTML 5.1 temporal comparison inventory mismatch")
    if evidence["scope"]["full_html51_conformance_claimed"] or \
            evidence["scope"]["other_html51_delta_claimed"] or \
            evidence["scope"]["global_datetime_input_state_claimed"] or \
            evidence["scope"]["browser_pixel_parity_claimed"]:
        fail("HTML 5.1 temporal scope exceeds implemented behavior")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.1 temporal input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_html51_temporal_smoke", "athena_html51_temporal_disabled_smoke",
                   "athena_html51_temporal_bake_smoke", "athena_html51_temporal_corpus"):
        if target not in cmake:
            fail("HTML 5.1 temporal target is not registered: " + target)
    if "athena_implementation_html51_disabled_cpp11" not in cmake or \
            "ATHENA_HTML51_ENABLED=0" not in cmake:
        fail("HTML 5.1 compile-disabled variant is not registered")


def validate_html52_delta():
    case = "001182_html52_delta"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "delta-manifest.txt")
    for key, value in (("html_profile", 9), ("css_profile", 4), ("base_feature_id", 42),
            ("temporal_feature_id", 45), ("delta_feature_id", 46), ("field_count", 1),
            ("keygen_fields", 0), ("exact_matches", 1), ("unexpected_differences", 0),
            ("real_get_submissions", 1), ("open_dialogs_rendered", 1),
            ("closed_dialogs_hidden", 1), ("dom_documents", 1), ("dom_differences", 0)):
        if int(fields[key], 0) != value:
            fail("HTML 5.2 delta manifest mismatch: " + key)
    size, identity = validate_golden(case, "delta-v1.athb", "delta-manifest.txt")
    if int(fields["size"], 0) != size or int(fields["fnv1a"], 0) != identity or \
            int(fields["post_body_fnv1a"], 0) != fnv1a(HTML52_DELTA_BODY.encode("ascii")):
        fail("HTML 5.2 delta package/body identity mismatch")
    for generated in (generate_html52_delta_support(), generate_html52_delta_evidence()):
        for path, content in generated.items():
            if not path.is_file() or path.read_bytes() != content:
                fail("HTML 5.2 delta reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "delta-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_2_DIALOG_AND_REMOVED_KEYGEN" or \
            evidence["status"] != "PASS" or evidence["package"]["delta_feature_id"] != 46 or \
            evidence["request"]["keygen_fields"] != 0 or \
            evidence["browser_comparison"]["open_dialogs_rendered"] != 1 or \
            evidence["browser_comparison"]["closed_dialogs_hidden"] != 1 or \
            evidence["browser_comparison"]["keygen_form_owner"] is not None:
        fail("HTML 5.2 delta comparison inventory mismatch")
    for key in ("full_html52_conformance_claimed", "show_showmodal_close_scripting_claimed",
                "modal_top_layer_alignment_claimed", "javascript_modules_execution_claimed",
                "csp_nonce_enforcement_claimed", "payment_request_api_claimed",
                "browser_pixel_parity_claimed"):
        if evidence["scope"][key]:
            fail("HTML 5.2 delta scope exceeds implemented behavior: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.2 delta input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_html52_delta_smoke", "athena_html52_delta_disabled_smoke",
                   "athena_html52_delta_bake_smoke", "athena_html52_delta_corpus"):
        if target not in cmake:
            fail("HTML 5.2 delta target is not registered: " + target)
    if "athena_implementation_html52_disabled_cpp11" not in cmake or \
            "ATHENA_HTML52_ENABLED=0" not in cmake:
        fail("HTML 5.2 compile-disabled variant is not registered")


def validate_html53_delta():
    case = "001183_html53_delta"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "delta-manifest.txt")
    for key, value in (("html_profile", 10), ("css_profile", 4), ("base_feature_id", 42),
            ("html51_feature_id", 45), ("html52_feature_id", 46), ("delta_feature_id", 47),
            ("field_count", 11), ("object_fields", 0), ("applet_fields", 0),
            ("exact_matches", 11), ("unexpected_differences", 0),
            ("international_email_valid", 2), ("invalid_email", 9),
            ("real_get_submissions", 1), ("dom_documents", 1), ("dom_differences", 0)):
        if int(fields[key], 0) != value:
            fail("HTML 5.3 delta manifest mismatch: " + key)
    size, identity = validate_golden(case, "delta-v1.athb", "delta-manifest.txt")
    if int(fields["size"], 0) != size or int(fields["fnv1a"], 0) != identity or \
            int(fields["post_body_fnv1a"], 0) != fnv1a(HTML53_DELTA_BODY.encode("ascii")):
        fail("HTML 5.3 delta package/body identity mismatch")
    for generated in (generate_html53_delta_support(), generate_html53_delta_evidence()):
        for path, content in generated.items():
            if not path.is_file() or path.read_bytes() != content:
                fail("HTML 5.3 delta reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "delta-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_3_OBJECT_AND_INTERNATIONAL_EMAIL" or \
            evidence["status"] != "PASS" or evidence["package"]["delta_feature_id"] != 47 or \
            evidence["request"]["object_fields"] != 0 or evidence["request"]["applet_fields"] != 0 or \
            evidence["browser_comparison"]["object_form_owner"] != "delta" or \
            evidence["browser_comparison"]["invalid_email"] != 9:
        fail("HTML 5.3 delta comparison inventory mismatch")
    if evidence["scope"]["full_html53_conformance_claimed"] or \
            evidence["scope"]["plugin_execution_claimed"] or \
            not evidence["scope"]["idna_punycode_conversion_claimed"] or \
            evidence["scope"]["browser_pixel_parity_claimed"]:
        fail("HTML 5.3 delta scope exceeds implemented behavior")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("HTML 5.3 delta input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_html53_delta_smoke", "athena_html53_delta_disabled_smoke",
                   "athena_html53_delta_bake_smoke", "athena_html53_delta_corpus"):
        if target not in cmake:
            fail("HTML 5.3 delta target is not registered: " + target)
    if "athena_implementation_html53_disabled_cpp11" not in cmake or \
            "ATHENA_HTML53_ENABLED=0" not in cmake:
        fail("HTML 5.3 compile-disabled variant is not registered")


def validate_dom_mutations():
    case = "001184_dom_mutations"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "mutations-manifest.txt")
    for key, value in (("html_profile", 10), ("css_profile", 4),
            ("html53_feature_id", 47), ("mutation_feature_id", 48),
            ("mutation_feature_serialized", 0), ("initial_nodes", 32),
            ("node_capacity", 48), ("dirty_capacity", 16), ("control_capacity", 32),
            ("fixed_buffer_bytes", 65536), ("growth_budget_bytes", 131072),
            ("initial_fields", 5), ("changed_fields", 4), ("invalid_controls", 1),
            ("browser_records", 11), ("exact_form_and_table_records", 10),
            ("unexpected_differences", 0), ("inserted_rows", 2), ("detached_rows", 1),
            ("preorder_assertions", 7), ("semantic_id_lookups", 2),
            ("external_form_owner", 1)):
        if int(fields[key], 0) != value:
            fail("DOM mutation manifest mismatch: " + key)
    size, identity = validate_golden(case, "mutations-v1.athb", "mutations-manifest.txt")
    if int(fields["size"], 0) != size or int(fields["fnv1a"], 0) != identity:
        fail("DOM mutation package identity mismatch")
    for path, content in generate_dom_mutation_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("DOM mutation reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "mutations-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "BOUNDED_LIVE_DOM_MUTATIONS" or \
            evidence["status"] != "PASS" or \
            evidence["forms"]["changed_body"] != DOM_MUTATION_CHANGED_BODY or \
            not evidence["structure"]["external_form_owner"]:
        fail("DOM mutation behavior inventory mismatch")
    for key in ("full_dom_conformance_claimed", "javascript_execution_claimed",
                "js_event_bubbling_claimed", "dynamic_layout_or_css_claimed",
                "binary_layout_mutation_claimed"):
        if evidence["scope"][key]:
            fail("DOM mutation scope exceeds implemented behavior: " + key)
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("DOM mutation input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_dom_mutation_smoke", "athena_dom_mutation_disabled_smoke",
                   "athena_dom_mutation_fixed_smoke", "athena_dom_mutation_bake_smoke",
                   "athena_dom_mutation_corpus", "athena_implementation_dom_disabled_cpp11",
                   "athena_implementation_dom_fixed_cpp11"):
        if target not in cmake:
            fail("DOM mutation target is not registered: " + target)
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "ATHENA_FEATURE_DOM_MUTATIONS = 48" not in header or \
            "ATHENA_DOM_MUTATIONS_ENABLED=0" not in cmake:
        fail("DOM mutation feature/compile-disabled contract is missing")


def validate_comments():
    case = "001185_html50_comments"
    directory = ROOT / "tests/cases" / case / "golden"
    fields = golden_fields(directory, "comment-manifest.txt")
    for key, value in (("html_profile", 7), ("css_profile", 4),
            ("comment_feature_id", 49), ("dom_section_version", 2),
            ("sections", 23), ("documents", 1), ("sources", 2), ("sequential_reads", 2),
            ("comment_nodes", 1), ("after_body", 1), ("dom_documents", 1),
            ("dom_differences", 0), ("fragment_corpus_supported", 105),
            ("fragment_corpus_pending", 0), ("size", 1024)):
        if int(fields[key], 0) != value:
            fail("comment manifest mismatch: " + key)
    size, identity = validate_golden(case, "comment-v1.athb", "comment-manifest.txt")
    if int(fields["size"], 0) != size or int(fields["fnv1a"], 0) != identity or \
            fields["package_flag"] != "0x0010":
        fail("comment package identity/flag mismatch")
    for path, content in generate_comment_evidence().items():
        if not path.is_file() or path.read_bytes() != content:
            fail("comment reproducible evidence mismatch: " + str(path))
    evidence = json.loads((directory / "comment-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["profile"] != "HTML_5_0_VERSIONED_COMMENT_NODE" or \
            evidence["status"] != "PASS" or evidence["package"]["comment_feature_id"] != 49 or \
            evidence["package"]["dom_section_version"] != 2 or \
            evidence["behavior"]["comment_text"] != "abc" or \
            not evidence["behavior"]["after_body"] or \
            evidence["browser_comparison"]["dom_differences"] != 0:
        fail("comment behavior/browser inventory mismatch")
    if evidence["scope"]["full_html5_conformance_claimed"] or \
            evidence["scope"]["full_fragment_parsing_claimed"] or \
            not evidence["scope"]["comment_serialization_claimed"] or \
            not evidence["scope"]["old_packages_byte_identical"]:
        fail("comment scope exceeds implemented behavior")
    for item in evidence["inputs"].values():
        if item["fnv1a"] != "0x{:08X}".format(fnv1a((ROOT / item["path"]).read_bytes())):
            fail("comment input hash mismatch")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_comment_smoke", "athena_comment_disabled_smoke",
                   "athena_comment_bake_smoke", "athena_comment_corpus",
                   "athena_implementation_comments_disabled_cpp11"):
        if target not in cmake:
            fail("comment target is not registered: " + target)
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "ATHENA_FEATURE_HTML_5_0_COMMENTS = 49" not in header or \
            "ATHENA_HTML50_COMMENTS_ENABLED=0" not in cmake:
        fail("comment feature/compile-disabled contract is missing")


def validate_shared_strings():
    case = "001158_shared_strings"
    directory = ROOT / "tests/cases" / case / "golden"
    package_size, package_id = validate_golden(case, "shared-v1.athb")
    if (package_size, package_id) != (1408, 0xBC35FB0C):
        fail("shared-string package size/content ID changed without reviewed evidence")
    fields = golden_fields(directory)
    for key, expected in (("sections", 16), ("documents", 1), ("sources", 2),
                          ("sequential_reads", 2), ("collision_fnv1a", 0x1B75C11C),
                          ("huge_bytes", 65400), ("session_bytes", 4400)):
        if int(fields[key], 0) != expected:
            fail("shared-string manifest mismatch: " + key)
    if fields["status"] != "PASS":
        fail("shared-string status must be PASS")
    evidence = json.loads((directory / "shared-v1.json").read_text(encoding="utf-8"))
    if evidence["schema"] != 1 or evidence["case"] != case or evidence["status"] != "PASS":
        fail("shared-string evidence identity/status mismatch")
    if evidence["package"] != {"bytes": 1408, "sections": 16, "documents": 1,
            "sources": 2, "sequential_reads": 2, "fnv1a": "0xBC35FB0C"}:
        fail("shared-string JSON package mismatch")
    if evidence["collision"] != {"left": "LGKDIUXG", "right": "GMIIZGAK",
            "fnv1a": "0x1B75C11C", "distinct_ids": True, "full_byte_comparison": True}:
        fail("shared-string collision evidence mismatch")
    for name in ("LGKDIUXG", "GMIIZGAK"):
        if fnv1a(name.encode("ascii")) != 0x1B75C11C:
            fail("shared-string collision inputs no longer match the pinned FNV-1a")
    if evidence["shared_text"] != {"value": "shared", "node_count": 2, "same_string_id": True}:
        fail("shared-string deduplication evidence mismatch")
    if evidence["huge_string"] != {"bytes": 65400, "chunk_bytes": 256,
            "repeated_ranges": 8, "session_bytes": 4400, "evictions": 2045,
            "lease_busy_checked": True}:
        fail("shared-string huge/eviction evidence mismatch")
    for name, item in evidence["inputs"].items():
        data = (ROOT / item["path"]).read_bytes()
        if item["fnv1a"] != "0x{:08X}".format(fnv1a(data)):
            fail("shared-string input hash mismatch: " + name)
    if evidence["lookup_measurement"]["repetitions"] != 32768 or \
            evidence["lookup_measurement"]["performance_threshold"] is not False:
        fail("shared-string lookup measurement policy mismatch")
    if not evidence["determinism"]["repeated_build"] or \
            not evidence["determinism"]["reordered_manifest"] or \
            not evidence["determinism"]["previous_stream_golden_byte_identical"]:
        fail("shared-string determinism evidence mismatch")
    return package_size, package_id


def validate_from_memory():
    case = ROOT / "tests/cases/001159_from_memory"
    for name in ("from_memory_smoke.c", "from_memory_cpp11_consumer.cpp",
                 "from_memory_consumer.cpp", "from_memory_disabled_smoke.c", "README.md"):
        if not (case / name).is_file():
            fail("from-memory case is missing " + name)
    if not (ROOT / "docs/from-memory.md").is_file():
        fail("from-memory public contract is missing")
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "ATHENA_FEATURE_SOURCE_COMPILER = 33" not in header:
        fail("from-memory feature ID 33 is missing or changed")
    smoke = (case / "from_memory_smoke.c").read_text(encoding="utf-8")
    if "golden_size == 3008u" not in smoke or "0x1840DDC5u" not in smoke:
        fail("from-memory package/RGBA parity assertions are missing")
    consumer = (case / "from_memory_consumer.cpp").read_text(encoding="utf-8")
    if "text_size = 65400u" not in consumer or "stats.evictions != 0u" not in consumer:
        fail("from-memory huge streamed-text assertions are missing")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    for target in ("athena_from_memory_smoke", "athena_from_memory_cpp11_smoke",
                   "athena_from_memory_cpp20_smoke", "athena_from_memory_disabled_smoke",
                   "athena_from_memory_fixed_smoke", "athena_from_memory_fixed_cpp20_smoke"):
        if target not in cmake:
            fail("from-memory target is not registered: " + target)
    package_size, package_id = validate_golden(
        "000047_source_to_pixel", "source-to-pixel-v1.athb")
    if (package_size, package_id) != (3008, 0x564C3601):
        fail("from-memory offline parity golden changed without reviewed evidence")


def validate_feature_registry(case_entries, coverage_entries):
    inventory = json.loads((ROOT / "tests/standards/inventory.json").read_text(encoding="utf-8"))
    expected_counts = {
        "css_property_records": 751, "css_unique_properties": 445,
        "html_element_records": 950, "html_unique_elements": 144,
        "rcss_properties": 112, "rml_elements": 23,
    }
    if inventory.get("counts") != expected_counts:
        fail("feature inventory counts differ from the reviewed pinned sources")
    inventory["rml_module_records"] = rows(ROOT / "tests/standards/rml.txt", 6)
    groups = group_inventory(inventory)
    entries = rows(ROOT / "tests/standards/feature-cases.txt", 6)
    if len(entries) != 1099 or len(groups) != len(entries):
        fail("feature registry must contain 1099 unique cases")
    registry = {}
    numeric_ids = []
    case_directories = {entry[0]: entry[2] for entry in case_entries}
    if len(case_directories) != len(case_entries):
        fail("focused and generated feature case IDs must be unique")
    for key, case_id, directory, family, feature, status in entries:
        if key in registry or key not in groups:
            fail("duplicate or unknown feature registry key: " + key)
        if not re.fullmatch(r"[0-9]{6}", case_id) or case_directories.get(case_id) != directory:
            fail("feature registry case is not registered in tests/manifest.txt: " + case_id)
        if not directory.startswith(case_id + "_"):
            fail("feature registry directory identity mismatch: " + directory)
        group = groups[key]
        if family != group["family"] or feature != group["feature"] or status != case_status(group):
            fail("feature registry metadata mismatch: " + key)
        registry[key] = (case_id, directory)
        numeric_ids.append(int(case_id))
        case_file = ROOT / "tests/cases" / directory / "case.txt"
        if not case_file.is_file():
            fail("missing feature case manifest: " + str(case_file))
        fields = {}
        for number, raw in enumerate(case_file.read_text(encoding="utf-8").splitlines(), 1):
            if not raw or "=" not in raw:
                fail("invalid feature case line: {}:{}".format(case_file, number))
            name, value = raw.split("=", 1)
            if name in fields:
                fail("duplicate feature case field: " + name)
            fields[name] = value
        for required in ("schema", "id", "key", "family", "feature", "status", "behavior",
                         "reference", "profiles", "html", "css", "html_fnv1a", "css_fnv1a"):
            if required not in fields:
                fail("missing feature case field {}: {}".format(required, case_file))
        if (fields["schema"], fields["id"], fields["key"], fields["status"]) != \
                ("1", case_id, directory, status) or not fields["reference"].startswith("https://"):
            fail("feature case manifest identity/reference mismatch: " + str(case_file))
        if status.startswith("N/A:") and fields.get("reason") != status[4:]:
            fail("feature case N/A reason mismatch: " + str(case_file))
        if status == "PASS" and not fields.get("evidence"):
            fail("feature case PASS lacks evidence: " + str(case_file))
        css1 = css1_evidence(group)
        if css1 is not None and (fields.get("evidence_case") != css1[0] or
                fields.get("evidence") != css1[1]):
            fail("CSS1 linked evidence mismatch: " + str(case_file))
        css2 = css2_evidence(group)
        if css2 is not None and (css1 is None or css1 == css2) and \
                (fields.get("evidence_case") != css2[0] or fields.get("evidence") != css2[1]):
            fail("CSS2 linked evidence mismatch: " + str(case_file))
        if html10_evidence(group) and (fields.get("evidence_case") != "001157_html10_draft" or
                fields.get("evidence") != "golden/html10-v1.json"):
            fail("HTML 1.0 linked evidence mismatch: " + str(case_file))
        if html20_evidence(group) and (fields.get("evidence_case") != "001160_html20_forms" or
                fields.get("evidence") != "golden/forms-v1.json"):
            fail("HTML 2.0 linked evidence mismatch: " + str(case_file))
        if html32_evidence(group) and (fields.get("evidence_case") != "001161_html32_tables" or
                fields.get("evidence") != "golden/tables-v1.json"):
            fail("HTML 3.2 linked evidence mismatch: " + str(case_file))
        if html401_evidence(group) and (fields.get("evidence_case") != "001162_html401_profiles" or
                fields.get("evidence") != "golden/html401-v1.json"):
            fail("HTML 4.01 linked evidence mismatch: " + str(case_file))
        if xhtml_evidence(group) and (fields.get("evidence_case") != "001168_xhtml_profiles" or
                fields.get("evidence") != "golden/xhtml-v1.json"):
            fail("XHTML linked evidence mismatch: " + str(case_file))
        if html50_evidence(group) and (fields.get("evidence_case") != "001169_html50_parser" or
                fields.get("evidence") != "golden/html50-v1.json"):
            fail("HTML 5.0 linked evidence mismatch: " + str(case_file))
        if fields.get("evidence"):
            evidence_case = fields.get("evidence_case", "")
            if evidence_case:
                if not re.fullmatch(r"[0-9]{6}_[a-z0-9_]+", evidence_case):
                    fail("unsafe linked evidence case: " + evidence_case)
                evidence_directory = ROOT / "tests/cases" / evidence_case
            else:
                evidence_directory = ROOT / "tests/cases" / directory
            evidence_path = evidence_directory / fields["evidence"]
            if fields["evidence"].startswith(("/", "\\")) or ".." in fields["evidence"] or \
                    "\\" in fields["evidence"] or not evidence_path.is_file():
                fail("missing or unsafe feature evidence: " + str(evidence_path))
        elif fields.get("evidence_case"):
            fail("linked evidence case without evidence: " + str(case_file))
        for input_name, hash_name in (("html", "html_fnv1a"), ("css", "css_fnv1a")):
            relative = fields[input_name]
            if relative.startswith(("/", "\\")) or ".." in relative or "\\" in relative:
                fail("unsafe feature case input path: " + relative)
            input_path = ROOT / "tests/cases" / directory / relative
            if not input_path.is_file():
                fail("missing feature case input: " + str(input_path))
            if fields[hash_name] != "0x{:08X}".format(fnv1a(input_path.read_bytes())):
                fail("feature case input hash mismatch: " + str(input_path))
    ordered_ids = sorted(numeric_ids)
    if ordered_ids[0] != 62 or any(left >= right for left, right in zip(ordered_ids, ordered_ids[1:])):
        fail("feature case IDs must be unique and append-only from 000062")

    baseline = [entry for entry in coverage_entries if entry[5] in {
        case_id for case_id, _ in registry.values()}]
    expected_mappings = 0
    for key, (case_id, directory) in registry.items():
        group = groups[key]
        for module, record in group["records"]:
            expected_mappings += 1
            kind = group["kind"]
            feature = "element-" + group["feature"] if kind in ("html", "rml") else group["feature"]
            prop = group["feature"] if kind in ("css", "rcss") else \
                "N/A:behavior-only" if kind == "behavior" else "N/A:{}-element".format(kind)
            reference = profile_reference(module, record)
            expected_standard = group["family"] if kind == "behavior" else module["id"]
            matches = [entry for entry in baseline
                       if entry[0] == expected_standard and entry[2] == feature and
                       entry[3] == prop and entry[5] == case_id and entry[7] == reference]
            if len(matches) != 1:
                fail("missing or duplicate feature coverage for {} in {}".format(key, module["id"]))
            expected_status = ("PASS" if css1_record_evidence(module, record) is not None or
                css2_record_evidence(module, record) is not None or
                css21_record_evidence(module, record) is not None or
                css3_record_evidence(module, record) is not None else
                module_status(module["id"])) if kind == "css" else profile_status(group, module)
            if matches[0][6] != expected_status:
                fail("feature coverage status mismatch for " + key)
    if len(baseline) != expected_mappings:
        fail("feature coverage count mismatch: expected {}, got {}".format(
            expected_mappings, len(baseline)))
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    if "include(tests/feature_registry.cmake)" not in cmake or \
            "add_executable(athena_feature_registry_smoke" not in cmake:
        fail("feature registry runner is not connected to CMake")
    attributes = (ROOT / ".gitattributes").read_text(encoding="utf-8")
    for required in ("/tests/cases/**/golden/*.rgba binary",
                     "/tests/cases/*/case.txt text eol=lf",
                     "/tests/cases/**/input/*.html text eol=lf",
                     "/tests/cases/**/input/**/*.xht text eol=lf",
                     "/tests/cases/**/input/*.css text eol=lf",
                     "/tests/cases/**/input/*.dat text eol=lf",
                     "/tests/cases/**/input/*.md text eol=lf",
                     "/tests/cases/**/expected-*.h text eol=lf"):
        if required not in attributes:
            fail("missing feature registry EOL contract: " + required)
    result = subprocess.run([sys.executable, str(ROOT / "tools/generate_feature_registry.py"),
                             "--check"], cwd=str(ROOT), stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, check=False)
    if result.returncode != 0:
        fail("feature generator reproducibility failed: " + result.stdout)
    return len(entries), expected_mappings


def validate_native_runners():
    legacy = (ROOT / "ide/vs/vs13/verify.bat").read_text(encoding="utf-8")
    legacy_tests = set(re.findall(r"athena_[a-z0-9_]+_smoke\.exe", legacy))
    if len(legacy_tests) != 400:
        fail("VS2013 runner must invoke 400 unique tests, got {}".format(len(legacy_tests)))
    legacy_render = (
        "athena_reference_offscreen_smoke.exe",
        "athena_reference_text_cpp11_smoke.exe",
        "athena_reference_image_cpp11_smoke.exe",
        "athena_reference_clips_smoke.exe",
        "athena_reference_clips_cpp11_smoke.exe",
        "athena_d3d11_offscreen_smoke.exe",
        "athena_source_to_pixel_smoke.exe",
        "athena_zoom_smoke.exe",
        "athena_zoom_d3d11_smoke.exe",
        "athena_zoom_session_smoke.exe",
        "athena_zoom_wrapping_smoke.exe",
        "athena_zoom_cpp11_smoke.exe",
        "athena_html10_smoke.exe",
        "athena_html10_cpp11_smoke.exe",
        "athena_shared_strings_smoke.exe",
        "athena_shared_strings_cpp11_smoke.exe",
        "athena_from_memory_smoke.exe",
        "athena_from_memory_cpp11_smoke.exe",
        "athena_from_memory_disabled_smoke.exe",
        "athena_from_memory_fixed_smoke.exe",
        "athena_html20_smoke.exe",
        "athena_html20_cpp11_smoke.exe",
        "athena_html20_disabled_smoke.exe",
        "athena_html32_smoke.exe",
        "athena_html32_cpp11_smoke.exe",
        "athena_html32_disabled_smoke.exe",
        "athena_html401_smoke.exe",
        "athena_html401_cpp11_smoke.exe",
        "athena_html401_disabled_smoke.exe",
        "athena_xhtml_smoke.exe",
        "athena_xhtml_cpp11_smoke.exe",
        "athena_xhtml_disabled_smoke.exe",
        "athena_html50_smoke.exe",
        "athena_html50_cpp11_smoke.exe",
        "athena_html50_disabled_smoke.exe",
        "athena_html50_forms_smoke.exe",
        "athena_html50_forms_cpp11_smoke.exe",
        "athena_html50_forms_disabled_smoke.exe",
        "athena_html50_values_smoke.exe",
        "athena_html50_values_cpp11_smoke.exe",
        "athena_html50_constraints_smoke.exe",
        "athena_html50_constraints_cpp11_smoke.exe",
        "athena_html50_constraints_disabled_smoke.exe",
        "athena_html50_pattern_smoke.exe",
        "athena_html50_pattern_cpp11_smoke.exe",
        "athena_html50_pattern_disabled_smoke.exe",
        "athena_html50_activated_smoke.exe",
        "athena_html50_activated_cpp11_smoke.exe",
        "athena_html50_activated_disabled_smoke.exe",
        "athena_html50_snapshot_smoke.exe",
        "athena_html50_snapshot_cpp11_smoke.exe",
        "athena_html50_snapshot_disabled_smoke.exe",
        "athena_html50_controls_smoke.exe",
        "athena_html50_controls_cpp11_smoke.exe",
        "athena_html50_controls_disabled_smoke.exe",
        "athena_html50_controls_d3d11_smoke.exe",
        "athena_pmr_string_smoke.exe",
        "athena_pmr_string_disabled_smoke.exe",
        "athena_json_sax_smoke.exe",
        "athena_json_disabled_smoke.exe",
        "athena_json_stream_smoke.exe",
        "athena_json_fixed_smoke.exe",
        "athena_json_serialize_smoke.exe",
        "athena_json_external_default_smoke.exe",
        "athena_feature_registry_smoke.exe",
        "athena_css3_ruby_smoke.exe",
        "athena_css3_ruby_disabled_smoke.exe",
        "athena_css3_ruby_pixel_smoke.exe",
        "athena_css3_ruby_d3d11_smoke.exe",
        "athena_css3_logical_smoke.exe",
        "athena_css3_logical_disabled_smoke.exe",
        "athena_css3_logical_pixel_smoke.exe",
        "athena_css3_logical_d3d11_smoke.exe",
        "athena_css3_logical_edges_smoke.exe",
        "athena_css3_logical_edges_disabled_smoke.exe",
        "athena_css3_logical_edges_pixel_smoke.exe",
        "athena_css3_logical_edges_d3d11_smoke.exe",
        "athena_css3_logical_borders_smoke.exe",
        "athena_css3_logical_borders_disabled_smoke.exe",
        "athena_css3_logical_borders_pixel_smoke.exe",
        "athena_css3_logical_borders_d3d11_smoke.exe",
        "athena_css3_logical_radius_smoke.exe",
        "athena_css3_logical_radius_disabled_smoke.exe",
        "athena_css3_logical_radius_pixel_smoke.exe",
        "athena_css3_logical_radius_d3d11_smoke.exe",
        "athena_css3_logical_keywords_smoke.exe",
        "athena_css3_logical_keywords_disabled_smoke.exe",
        "athena_css3_logical_keywords_pixel_smoke.exe",
        "athena_css3_logical_keywords_d3d11_smoke.exe",
        "athena_css3_flexbox_smoke.exe",
        "athena_css3_flexbox_disabled_smoke.exe",
        "athena_css3_flexbox_pixel_smoke.exe",
        "athena_css3_flexbox_d3d11_smoke.exe",
        "athena_css3_flex_items_smoke.exe",
        "athena_css3_flex_items_disabled_smoke.exe",
        "athena_css3_flex_items_pixel_smoke.exe",
        "athena_css3_flex_items_d3d11_smoke.exe",
        "athena_css3_flex_intrinsic_smoke.exe",
        "athena_css3_flex_intrinsic_d3d11_smoke.exe",
    )
    for name in legacy_render:
        if name not in legacy_tests:
            fail("VS2013 runner does not invoke " + name)
    common = (ROOT / "ide/vs/common/Invoke-NativeVerify.ps1").read_text(encoding="utf-8")
    modern_render = (
        "athena_reference_offscreen_cpp20_smoke.exe",
        "athena_reference_text_cpp20_smoke.exe",
        "athena_reference_image_cpp20_smoke.exe",
        "athena_reference_image_bake_smoke.exe",
        "athena_d3d11_offscreen_cpp20_smoke.exe",
        "athena_source_to_pixel_cpp20_smoke.exe",
        "athena_source_to_pixel_bake_smoke.exe",
        "athena_zoom_cpp20_smoke.exe",
        "athena_zoom_controls_smoke.exe",
        "athena_zoom_bake_smoke.exe",
        "athena_html10_cpp20_smoke.exe",
        "athena_html10_bake_smoke.exe",
        "athena_shared_strings_cpp20_smoke.exe",
        "athena_shared_strings_bake_smoke.exe",
        "athena_from_memory_cpp20_smoke.exe",
        "athena_from_memory_fixed_cpp20_smoke.exe",
        "athena_html20_cpp20_smoke.exe",
        "athena_html20_bake_smoke.exe",
        "athena_html32_cpp20_smoke.exe",
        "athena_html32_bake_smoke.exe",
        "athena_html401_cpp20_smoke.exe",
        "athena_html401_bake_smoke.exe",
        "athena_xhtml_cpp20_smoke.exe",
        "athena_xhtml_bake_smoke.exe",
        "athena_html50_cpp20_smoke.exe",
        "athena_html50_bake_smoke.exe",
        "athena_html50_forms_cpp20_smoke.exe",
        "athena_html50_forms_bake_smoke.exe",
        "athena_html50_values_cpp20_smoke.exe",
        "athena_html50_values_bake_smoke.exe",
        "athena_html50_constraints_cpp20_smoke.exe",
        "athena_html50_constraints_bake_smoke.exe",
        "athena_html50_pattern_cpp20_smoke.exe",
        "athena_html50_pattern_bake_smoke.exe",
        "athena_html50_activated_cpp20_smoke.exe",
        "athena_html50_activated_bake_smoke.exe",
        "athena_html50_snapshot_cpp20_smoke.exe",
        "athena_html50_snapshot_bake_smoke.exe",
        "athena_html50_controls_cpp20_smoke.exe",
        "athena_html50_controls_bake_smoke.exe",
        "athena_pmr_string_cpp20_smoke.exe",
        "athena_json_sax_cpp20_smoke.exe",
        "athena_json_stream_cpp20_smoke.exe",
        "athena_json_serialize_cpp20_smoke.exe",
    )
    for name in legacy_render + modern_render:
        if name not in common:
            fail("native PowerShell runner is missing " + name)
    if "if (-not $IncludeCpp20)" not in common:
        fail("native runner lost its legacy-only render test branch")
    return len(legacy_tests)


def validate_source_contracts():
    header = (ROOT / "athena.h").read_text(encoding="utf-8")
    if "\0" in header:
        fail("athena.h contains a null byte")
    license_header = header[:2048]
    for required in ("Copyright (c) 2026 wh1t3lord", "Apache License, Version 2.0",
                     "SPDX-License-Identifier: Apache-2.0", "LICENSE file"):
        if required not in license_header:
            fail("athena.h license header is missing: " + required)
    if "@" in license_header:
        fail("athena.h license header must not contain an email address")
    code = re.sub(r"/\*.*?\*/", "", header, flags=re.DOTALL)
    code = re.sub(r"//[^\n]*", "", code)
    forbidden = (r"\btry\s*\{", r"\bcatch\s*\(", r"\bthrow\s+")
    for number, line in enumerate(code.splitlines(), 1):
        if any(re.search(pattern, line) for pattern in forbidden):
            fail("athena.h:{}: exception construct is forbidden".format(number))
        if re.match(r"\s*static\s+(?!const(?:expr)?\b)(?!void\b)(?!.*\()", line):
            fail("athena.h:{}: mutable static declaration is forbidden".format(
                number))

    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    workflow = (ROOT / ".github/workflows/ci.yml").read_text(encoding="utf-8")
    for required in ("ATHENA_ENABLE_SANITIZERS", "-fsanitize=address,undefined",
                     "-fno-sanitize-recover=all"):
        if required not in cmake:
            fail("missing sanitizer option in CMake: " + required)
    for required in ("ATHENA_ENABLE_SANITIZERS=ON", "ASAN_OPTIONS: detect_leaks=1",
                     "UBSAN_OPTIONS: halt_on_error=1:print_stacktrace=1"):
        if required not in workflow:
            fail("missing sanitizer CI contract: " + required)
    for required in ("group: athena-build-${{ github.run_id }}-${{ matrix.os }}",
                     "queue: max", "cancel-in-progress: false"):
        if required not in workflow:
            fail("missing per-OS hosted runner queue contract: " + required)

    capture = (ROOT / "tools/capture_brave.py").read_text(encoding="utf-8")
    if '"--dom"' not in capture or 'metadata["dom"] = json.loads(tree["result"]["value"])' not in capture:
        fail("Brave canonical DOM capture contract is missing")

    forbidden_text = re.compile(r"\bstd::string(?![A-Za-z_])|\bstd::to_string\s*\(|\bstd::stoul\s*\(|\.string\s*\(\s*\)")
    dangling_check = re.compile(r"if \([^\n]+\)\n\s+[A-Z][A-Z0-9_]+_CHECK\(")
    for group in ("apps", "tools", "tests"):
        for path in (ROOT / group).rglob("*"):
            if path.suffix not in (".c", ".cpp", ".h"):
                continue
            text = path.read_text(encoding="utf-8")
            match = forbidden_text.search(text)
            if match:
                fail("{}: forbidden owning/converted string use: {}".format(
                    path.relative_to(ROOT), match.group(0)))
            if path.suffix == ".c":
                match = dangling_check.search(text)
                if match:
                    fail("{}:{}: unbraced CHECK macro body is forbidden".format(
                        path.relative_to(ROOT), text.count("\n", 0, match.start()) + 1))


def main():
    try:
        cases = validate_cases()
        standards = validate_standards()
        coverage = validate_coverage(cases)
        solutions = validate_ide_solutions()
        native_test_count = validate_native_runners()
        golden_size, golden_id = validate_golden(
            "000031_compatibility", "single-document-v1.athb")
        semantic_size, semantic_id = validate_golden(
            "000034_semantic_image", "semantic-v1.athb")
        layout_size, layout_id = validate_golden(
            "000038_layout_image", "layout-v1.athb")
        layout_profile = validate_layout_profile()
        paint_size, paint_id = validate_golden(
            "000040_paint_frame", "paint-v1.athb")
        paint_counts = validate_paint_frame()
        text_size, text_id = validate_golden(
            "000043_reference_text", "text-v1.athb")
        image_size, image_id = validate_golden(
            "000044_reference_image", "image-v1.athb")
        reference_width, reference_height, reference_id = validate_reference_png()
        browser_width, browser_height, browser_id = validate_source_to_pixel()
        zoom_visual_count = validate_zoom_cases()
        html10_size, html10_id, html10_rgba = validate_html10()
        html20_size, html20_id, html20_fallback_size, html20_fallback_id, html20_rgba = \
            validate_html20()
        html32_size, html32_id, html32_rgba = validate_html32()
        html401_size, html401_id, html401_rgba = validate_html401()
        xhtml_size, xhtml_id, xhtml_rgba = validate_xhtml()
        html50_size, html50_id, html50_rgba = validate_html50()
        html50_forms_size, html50_forms_id, html50_forms_body_id = validate_html50_forms()
        html50_values_size, html50_values_id, html50_values_body_id = validate_html50_values()
        html50_constraints_size, html50_constraints_id = validate_html50_constraints()
        html50_pattern_size, html50_pattern_id = validate_html50_pattern()
        html50_activated_size, html50_activated_id = validate_html50_activated()
        html50_snapshot_size, html50_snapshot_id = validate_html50_snapshots()
        html50_controls_size, html50_controls_id = validate_html50_controls()
        html50_media_size, html50_media_id = validate_html50_media()
        validate_html50_tokenizer()
        validate_html50_adoption()
        validate_html50_fragments()
        validate_comments()
        validate_html50_tree()
        validate_html50_entities()
        validate_html50_doctype()
        validate_css1_font()
        validate_css1_color()
        validate_css1_background()
        validate_css1_position()
        validate_css1_shorthand()
        validate_css1_spacing()
        validate_css1_decoration()
        validate_css1_transform()
        validate_css1_align()
        validate_css1_indent()
        validate_css1_vertical()
        validate_css1_margin()
        validate_css1_padding()
        validate_css1_border()
        validate_css1_border_color()
        validate_css1_border_style()
        validate_css1_border_shorthand()
        validate_css1_display()
        validate_css1_float()
        validate_css1_list_style()
        validate_css1_box()
        validate_css1_cascade()
        validate_css1_pseudo()
        validate_css1_acceptance()
        validate_css2_selectors()
        validate_css2_origins()
        validate_css2_text()
        validate_css2_position()
        validate_css2_sizing()
        validate_css2_tables()
        validate_css2_content()
        validate_css2_outline()
        validate_css2_pages()
        validate_css2_aural()
        validate_css2_acceptance()
        validate_css21_delta()
        validate_css21_list_font()
        validate_css21_table_content()
        validate_css21_acceptance()
        validate_css_syntax3()
        validate_css_values3()
        validate_css_namespaces3()
        validate_css_grammar3()
        validate_css3_cascade()
        validate_selectors3()
        validate_conditional3()
        validate_css3_acceptance()
        validate_css3_color()
        validate_background3()
        validate_border3()
        validate_font3()
        validate_text3()
        validate_decor3()
        validate_box3()
        validate_sizing3()
        validate_display3()
        validate_inline3()
        validate_position3()
        validate_overflow3()
        validate_fragmentation3()
        validate_lists3()
        validate_content3()
        validate_table_display()
        validate_writing3()
        validate_ruby1()
        validate_logical1()
        validate_logical1_edges()
        validate_logical1_borders()
        validate_logical1_radius()
        validate_logical1_keywords()
        validate_flexbox1()
        validate_flexbox1_items()
        validate_flexbox1_intrinsic()
        validate_flexbox1_writing()
        validate_flexbox1_min_size()
        validate_flexbox1_margins()
        validate_flexbox1_vertical_margins()
        validate_flexbox1_anonymous()
        validate_flexbox1_baselines()
        validate_flexbox1_static_position()
        validate_flexbox1_scroll()
        validate_flexbox1_content_basis()
        validate_flexbox1_column_content()
        validate_flexbox1_nested_content()
        validate_flexbox1_inline_sequence()
        validate_flexbox1_vertical_intrinsic()
        validate_flexbox1_vertical_static()
        validate_flexbox1_deep_inline()
        validate_grid1_explicit()
        validate_grid1_spanning()
        validate_grid1_named()
        validate_grid1_implicit()
        validate_grid1_order()
        validate_grid1_fraction()
        validate_grid1_repeat()
        validate_grid1_intrinsic()
        validate_grid1_alignment()
        validate_grid1_auto_margins()
        validate_grid1_baselines()
        validate_grid1_writing()
        validate_grid1_acceptance()
        validate_grid1_upstream()
        validate_grid1_vertical_baseline()
        validate_transform2d_translate()
        validate_transform2d_scale()
        validate_transform2d_matrix()
        validate_animations1()
        validate_transitions1()
        validate_damage()
        validate_media_queries()
        validate_variables1()
        validate_containment()
        validate_willchange()
        validate_multicol()
        validate_multicol_balance()
        validate_multicol_rules()
        validate_regions()
        validate_shapes()
        validate_document_nodes()
        validate_html51_temporal()
        validate_html52_delta()
        validate_html53_delta()
        validate_dom_mutations()
        shared_size, shared_id = validate_shared_strings()
        validate_from_memory()
        feature_case_count, feature_mapping_count = validate_feature_registry(cases, coverage)
        sidecar_size, sidecar_id, chunk_count = validate_stream_sidecar()
        validate_source_contracts()
    except (OSError, ValueError, KeyError, StopIteration, zlib.error) as error:
        print("manifest validation failed: {}".format(error), file=sys.stderr)
        return 1
    print("manifest validation: {} cases, {} HTML, {} CSS, {} RML records".format(
        len(cases), len(standards["html"]), len(standards["css"]),
        len(standards["rml"])))
    print("Level 3 repository coverage: {}/{}".format(
        len(EXPECTED_LEVEL3), len(EXPECTED_LEVEL3)))
    print("Feature coverage registry: {} partial mappings: PASS".format(len(coverage)))
    print("Committed Visual Studio solutions: {}/{}".format(
        solutions, solutions))
    print("Golden package: {} bytes, FNV-1a 0x{:08X}: PASS".format(
        golden_size, golden_id))
    print("Semantic golden package: {} bytes, FNV-1a 0x{:08X}: PASS".format(
        semantic_size, semantic_id))
    print("Layout golden package: {} bytes, FNV-1a 0x{:08X}: PASS".format(
        layout_size, layout_id))
    print("Layout profile: {} boxes, {} texts, {} glyphs, {}x{} @ {}: PASS".format(
        *layout_profile))
    print("Paint golden package: {} bytes, FNV-1a 0x{:08X}: PASS".format(
        paint_size, paint_id))
    print("Paint frame: {} commands, {} batches, {} clips: PASS".format(
        *paint_counts))
    print("Reference text package: {} bytes, FNV-1a 0x{:08X}: PASS".format(
        text_size, text_id))
    print("Reference image package: {} bytes, FNV-1a 0x{:08X}: PASS".format(
        image_size, image_id))
    print("Reference PNG: {}x{}, decoded RGBA FNV-1a 0x{:08X}: PASS".format(
        reference_width, reference_height, reference_id))
    print("Brave source-to-pixel: {}x{}, RGBA FNV-1a 0x{:08X}, 0 differences: PASS".format(
        browser_width, browser_height, browser_id))
    print("Zoom and wrapping browser comparisons: {}/{} zero-diff: PASS".format(
        zoom_visual_count, zoom_visual_count))
    print("HTML 1.0: 44 elements, {} bytes, FNV-1a 0x{:08X}, RGBA 0x{:08X}: PASS".format(
        html10_size, html10_id, html10_rgba))
    print("HTML 2.0: {} bytes / {} bytes, FNV-1a 0x{:08X} / 0x{:08X}, RGBA 0x{:08X} / 0x{:08X}: PASS".format(
        html20_size, html20_fallback_size, html20_id, html20_fallback_id,
        fnv1a(html20_rgba[0]), fnv1a(html20_rgba[1])))
    print("HTML 3.2: 70 elements, {} bytes, FNV-1a 0x{:08X}, RGBA 0x{:08X}: PASS".format(
        html32_size, html32_id, html32_rgba))
    print("HTML 4.01: three profiles, 77 Strict elements, {} bytes, FNV-1a 0x{:08X}, RGBA 0x{:08X}: PASS".format(
        html401_size, html401_id, html401_rgba))
    print("XHTML: four profiles, 77/83 elements, {} bytes, FNV-1a 0x{:08X}, RGBA 0x{:08X}: PASS".format(
        xhtml_size, xhtml_id, xhtml_rgba))
    print("HTML 5.0: 101 elements, four DOM-parity documents, {} bytes, FNV-1a 0x{:08X}, RGBA 0x{:08X}: PASS".format(
        html50_size, html50_id, html50_rgba))
    print("HTML 5.0 forms: 20 fields, real GET oracle, {} bytes, FNV-1a 0x{:08X}, body 0x{:08X}: PASS".format(
        html50_forms_size, html50_forms_id, html50_forms_body_id))
    print("HTML 5.0 values: 41 fields, 33 exact matches, 8 deltas, {} bytes, FNV-1a 0x{:08X}, body 0x{:08X}: PASS".format(
        html50_values_size, html50_values_id, html50_values_body_id))
    print("HTML 5.0 constraints: 38 states, 16 invalid controls, {} bytes, FNV-1a 0x{:08X}: PASS".format(
        html50_constraints_size, html50_constraints_id))
    print("HTML 5.0 pattern: 39 states, 15 invalid controls, 4 unsupported constructs, {} bytes, FNV-1a 0x{:08X}: PASS".format(
        html50_pattern_size, html50_pattern_id))
    print("HTML 5.0 activated: 9 submissions, 10 request records, {} bytes, FNV-1a 0x{:08X}: PASS".format(
        html50_activated_size, html50_activated_id))
    print("HTML 5.0 snapshots: 3 submissions, 4 request records, {} bytes, FNV-1a 0x{:08X}: PASS".format(
        html50_snapshot_size, html50_snapshot_id))
    print("HTML 5.0 controls: 11 states, 10 boxes, RGBA 0xED077C05, {} bytes, FNV-1a 0x{:08X}: PASS".format(
        html50_controls_size, html50_controls_id))
    print("HTML 5.0 media: 4 matching URLs, 1 documented delta, {} bytes, FNV-1a 0x{:08X}: PASS".format(
        html50_media_size, html50_media_id))
    print("HTML 5.0 tokenizer: 114 exact upstream comparisons, 0 differences, 1 explicit unsupported: PASS")
    print("HTML 5.0 adoption: 20 supported comparisons, 0 differences, 0 pending, 2 excluded: PASS")
    print("HTML 5.0 fragments: 105 supported comparisons, 0 differences, 0 pending, 1 excluded, 23 Brave innerHTML comparisons: PASS")
    print("HTML 5.0 comments: feature 49, DOM v2, after-body comment, 1024 bytes, zero DOM differences: PASS")
    print("HTML 5.0 tree: 765 supported comparisons, 0 differences, 0 pending, 168 excluded, 150 Brave DOM comparisons: PASS")
    print("HTML 5.0 entities: 2231 text + 2231 attribute comparisons, 2125 records, zero differences: PASS")
    print("HTML 5.0 DOCTYPE: 3 public/system packages, section 38, two reads, zero differences: PASS")
    print("CSS1 font: 70 computed + 70 browser comparisons, 63 exact, 7 deltas, zero differences: PASS")
    print("CSS1 color: 36 pairs, 35 exact, 1 delta, 19 Athena/Brave pixel samples: PASS")
    print("CSS1 background: 11 exact, 3154 tiles, 7 draw calls, 20 pixel samples: PASS")
    print("CSS1 position: 14 exact, 1 delta, 2242 tiles, 28 pixel samples: PASS")
    print("CSS1 shorthand: 8 exact, 72 commands, 14 pixel samples: PASS")
    print("CSS1 spacing: 26 exact + 2 computed deltas, 39 exact + 3 glyph deltas, 42 commands, 28 visible glyphs: PASS")
    print("CSS1 decoration: 17 exact computed, 20 exact pixel samples, 16 lines, 33 commands: PASS")
    print("CSS1 transform: 18 exact computed + 18 rendered text, 187 codepoints, one draw call: PASS")
    print("CSS1 align: 14 exact computed + 87 exact glyph positions, 52 commands, one draw call: PASS")
    print("CSS1 indent: 16 exact + 2 computed deltas, 97 exact + 2 glyph deltas, 60 commands: PASS")
    print("CSS1 vertical: 22 exact + 2 relative deltas, 16 exact + 2 heights, 60 glyphs/commands: PASS")
    print("CSS1 margins: 100 exact + 8 computed deltas, 101 exact + 7 geometry deltas, 29 commands: PASS")
    print("CSS1 padding: 72 exact + 8 computed deltas, 73 exact + 7 geometry deltas, 22 commands: PASS")
    print("CSS1 border: 92 exact + 4 computed deltas, 91 exact + 5 geometry deltas, 96 pixels/commands: PASS")
    print("CSS1 border-color: 80 exact computed, 77 exact + 3 geometry deltas, 80 pixels/83 commands: PASS")
    print("CSS1 border-style: 204 exact computed, 101 exact + 3 geometry deltas, 345 exact + 8 pixel deltas, 356 commands: PASS")
    print("CSS1 border-shorthand: 228 exact styles/colors, 113 exact + 3 geometry deltas, 388 exact + 216 pixel deltas, 607 commands: PASS")
    print("CSS1 display: 25 exact display, 85 exact + 3 geometry deltas, 43 exact glyph-Y, 8 markers, 19 commands: PASS")
    print("HTML 5.0 document nodes: feature 50, DOM v3, 17 nodes, 1216 bytes, zero DOM differences: PASS")
    print("HTML 5.1 temporal: 38 exact Brave comparisons, 12 invalid controls, feature 45: PASS")
    print("HTML 5.2 delta: open/closed dialog, removed keygen, exact Brave DOM/rect/GET: PASS")
    print("HTML 5.3 delta: object removal, IDNA domain email, 11 exact comparisons, 9 invalid: PASS")
    print("DOM mutations: bounded forms/tables, generation handles, 11 Brave records: PASS")
    print("Shared strings: collision 0x1B75C11C, {} bytes, FNV-1a 0x{:08X}: PASS".format(
        shared_size, shared_id))
    print("From-memory compiler: feature 33, six targets, exact 3,008-byte parity golden: PASS")
    print("CSS Variables 1: 29 custom records, 17 resolved uses, exact Brave pixels: PASS")
    print("CSS Containment: 9 exact records/DOMRects, 15 draw calls, exact Brave pixels: PASS")
    print("CSS Will Change: 10 records/property names, exact computed hints and Brave pixels: PASS")
    print("CSS Multicol: 3 containers, 15 exact item DOMRects, exact Brave pixels: PASS")
    print("CSS Multicol balance: 2 auto-height containers, 7 exact DOMRects, exact Brave pixels: PASS")
    print("CSS Multicol rules: 2 exact paint records, 7 item DOMRects, exact Brave pixels: PASS")
    print("Historical Regions: 3 flow records, no reflow claim, exact Brave pixels: PASS")
    print("CSS1 acceptance: 53 properties, 6 behaviors, 59 registry links, 23 focused cases: PASS")
    print("CSS2 selectors: 44 exact colors, 192 exact geometry, 44 exact glyph-Y, 22 commands: PASS")
    print("CSS2 origins: 5 author exact, 4 spec-golden ranks, 40 exact geometry, 9 normalized glyph-Y: PASS")
    print("CSS Grammar 3: feature 88, 22 nodes, 4 WPT inputs, 4/276/483-file supported/pending/total inventory: PASS")
    print("CSS Cascade 3: feature 89, 16 records, 3 WPT inputs, 8 author/all exact, 4 origin deltas: PASS")
    print("Per-feature registry: {} cases, {} baseline mappings: PASS".format(
        feature_case_count, feature_mapping_count))
    print("Stream sidecar: {} bytes, FNV-1a 0x{:08X}, {} chunks: PASS".format(
        sidecar_size, sidecar_id, chunk_count))
    print("Native runner registration: {} VS2013 tests and all render targets: PASS".format(
        native_test_count))
    print("Source and sanitizer contract guards: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
