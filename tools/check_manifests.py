#!/usr/bin/env python3
"""Validate Athena test and standards manifests without external packages."""

from pathlib import Path
import re
import struct
import sys
import zlib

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
        if status == "PASS" and "BRAVE_LOCAL" not in reference:
            fail("visual PASS requires pinned BRAVE_LOCAL evidence: " + case_id)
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
    for required in ("CSSWG_DRAFTS", "WHATWG_HTML", "WPT", "RMLUI"):
        if required not in reference_ids:
            fail("missing reference: " + required)
    for entry in references:
        if entry[0] in ("CSSWG_DRAFTS", "WHATWG_HTML", "WPT", "RMLUI"):
            if not re.fullmatch(r"[0-9a-f]{40}", entry[1]):
                fail("invalid source commit: " + entry[0])
    return result


def validate_ide_solutions():
    expected = {
        "vs13": ("v120", 42),
        "vs17": ("v141", 42),
        "vs19": ("v142", 65),
        "vs22": ("v143", 65),
        "vs26": ("v145", 65),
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


def golden_fields(directory):
    fields = {}
    for number, raw in enumerate((directory / "manifest.txt").read_text(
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


def validate_golden(case_name, binary_name):
    directory = ROOT / "tests/cases" / case_name / "golden"
    fields = golden_fields(directory)
    required = ("format_major", "format_minor", "format_patch",
                "serialization_abi", "directory_version", "size", "fnv1a", "source")
    for key in required:
        if key not in fields:
            fail("missing golden manifest key: " + key)
    if not (ROOT / fields["source"]).is_file():
        fail("golden source manifest is missing: " + fields["source"])
    binary = (directory / binary_name).read_bytes()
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
    content_id = 2166136261
    for value in binary:
        content_id = ((content_id ^ value) * 16777619) & 0xFFFFFFFF
    if len(binary) != int(fields["png_size"], 0) or content_id != int(fields["png_fnv1a"], 0):
        fail("reference PNG size/content ID mismatch")
    if binary[:8] != b"\x89PNG\r\n\x1a\n":
        fail("reference image has invalid PNG magic")
    width = int(fields["width"], 0)
    height = int(fields["height"], 0)
    stride = int(fields["stride"], 0)
    if width != 640 or height != 480 or stride != width * 4:
        fail("unsupported reference image dimensions or stride")
    cursor = 8
    compressed = bytearray()
    header = None
    ended = False
    while cursor < len(binary):
        if cursor + 12 > len(binary):
            fail("truncated PNG chunk")
        size = int.from_bytes(binary[cursor:cursor + 4], "big")
        kind = binary[cursor + 4:cursor + 8]
        start = cursor + 8
        end = start + size
        if end + 4 > len(binary):
            fail("truncated PNG chunk payload")
        chunk = binary[start:end]
        expected_crc = int.from_bytes(binary[end:end + 4], "big")
        if (zlib.crc32(chunk, zlib.crc32(kind)) & 0xFFFFFFFF) != expected_crc:
            fail("PNG chunk CRC mismatch")
        if kind == b"IHDR":
            header = chunk
        elif kind == b"IDAT":
            compressed.extend(chunk)
        elif kind == b"IEND":
            ended = True
            if end + 4 != len(binary):
                fail("unexpected bytes after PNG IEND")
        cursor = end + 4
    if not ended or header is None or len(header) != 13:
        fail("PNG requires IHDR and IEND")
    actual_width, actual_height, depth, color_type, compression, filtering, interlace = \
        struct.unpack(">IIBBBBB", header)
    if (actual_width, actual_height) != (width, height) or depth != 8 or color_type != 6:
        fail("reference PNG must be 640x480 RGBA8")
    if compression != 0 or filtering != 0 or interlace != 0:
        fail("unsupported PNG compression/filter/interlace method")
    packed = zlib.decompress(bytes(compressed))
    if len(packed) != height * (stride + 1):
        fail("unexpected PNG scanline byte count")
    decoded = bytearray()
    previous = bytearray(stride)
    cursor = 0
    for _ in range(height):
        method = packed[cursor]
        cursor += 1
        row = bytearray(packed[cursor:cursor + stride])
        cursor += stride
        for x in range(stride):
            left = row[x - 4] if x >= 4 else 0
            above = previous[x]
            upper_left = previous[x - 4] if x >= 4 else 0
            if method == 1:
                row[x] = (row[x] + left) & 0xFF
            elif method == 2:
                row[x] = (row[x] + above) & 0xFF
            elif method == 3:
                row[x] = (row[x] + ((left + above) // 2)) & 0xFF
            elif method == 4:
                estimate = left + above - upper_left
                left_distance = abs(estimate - left)
                above_distance = abs(estimate - above)
                corner_distance = abs(estimate - upper_left)
                predictor = left if left_distance <= above_distance and left_distance <= corner_distance else \
                    (above if above_distance <= corner_distance else upper_left)
                row[x] = (row[x] + predictor) & 0xFF
            elif method != 0:
                fail("unsupported PNG scanline filter: {}".format(method))
        decoded.extend(row)
        previous = row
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


def validate_native_runners():
    legacy = (ROOT / "ide/vs/vs13/verify.bat").read_text(encoding="utf-8")
    legacy_tests = set(re.findall(r"athena_[a-z0-9_]+_smoke\.exe", legacy))
    if len(legacy_tests) != 36:
        fail("VS2013 runner must invoke 36 unique tests, got {}".format(len(legacy_tests)))
    legacy_render = (
        "athena_reference_offscreen_smoke.exe",
        "athena_reference_text_cpp11_smoke.exe",
        "athena_reference_image_cpp11_smoke.exe",
        "athena_reference_clips_smoke.exe",
        "athena_reference_clips_cpp11_smoke.exe",
        "athena_d3d11_offscreen_smoke.exe",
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
    code = re.sub(r"/\*.*?\*/", "", header, flags=re.DOTALL)
    code = re.sub(r"//[^\n]*", "", code)
    forbidden = (r"\btry\s*\{", r"\bcatch\s*\(", r"\bthrow\s+")
    for number, line in enumerate(code.splitlines(), 1):
        if any(re.search(pattern, line) for pattern in forbidden):
            fail("athena.h:{}: exception construct is forbidden".format(number))
        if re.match(r"\s*static\s+(?!const\b)(?!void\b)(?!.*\()", line):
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
        sidecar_size, sidecar_id, chunk_count = validate_stream_sidecar()
        validate_source_contracts()
    except (OSError, ValueError, zlib.error) as error:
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
    print("Stream sidecar: {} bytes, FNV-1a 0x{:08X}, {} chunks: PASS".format(
        sidecar_size, sidecar_id, chunk_count))
    print("Native runner registration: {} VS2013 tests and all render targets: PASS".format(
        native_test_count))
    print("Source and sanitizer contract guards: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
