#!/usr/bin/env python3
"""Generate HTML5 media source-selection, resource-I/O and Brave evidence."""

import argparse
import json
from pathlib import Path
import struct
import subprocess
import sys

from html10_evidence import content_id, section_views

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001177_html50_media"
GOLDEN = CASE / "golden"
PUBLICATION = "https://www.w3.org/TR/2014/REC-html5-20141028/#media-elements"
PACKAGE_BYTES = 3456
PACKAGE_ID = "0x7417E263"
EXPECTED = {
    "video": ("movie.av1", "video", "READY"),
    "video_fallback": ("fallback.av1", "video", "EXTERNAL"),
    "video_src": ("movie.av1", "video", "READY"),
    "audio": ("audio.av1", "audio", "EXTERNAL"),
}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def outputs(smoke=None):
    package_path = GOLDEN / "media-v1.athb"
    sidecar_path = GOLDEN / "media-v1.athb.resources"
    binary = package_path.read_bytes()
    sidecar = sidecar_path.read_bytes()
    if binary[:4] != b"ATHB" or len(binary) != PACKAGE_BYTES or content_id(binary) != PACKAGE_ID:
        raise ValueError("HTML5 media package identity changed")
    if len(sidecar) != 27 or sidecar[:4] != b"ATHR" or sidecar[16:] != b"AV1FALLBACK":
        raise ValueError("HTML5 media resource sidecar changed")
    if struct.unpack_from("<H", binary, 24)[0] != 7 or \
            struct.unpack_from("<H", binary, 26)[0] != 4 or \
            struct.unpack_from("<H", binary, 40)[0] & (1 << (44 - 32)) == 0:
        raise ValueError("HTML5 media profile/feature mismatch")
    _, sections = section_views(binary)
    if len(sections) != 25:
        raise ValueError("HTML5 media section count changed")
    if smoke is not None:
        result = subprocess.run([
            str(smoke), str(package_path),
            str(ROOT / "tests/cases/001174_html50_activated_forms/golden/activated-v1.athb"),
            str(CASE / "input"),
        ], cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            text=True, check=False)
        if result.returncode != 0:
            raise ValueError("media smoke failed: " + result.stdout)
    browser = json.loads((GOLDEN / "browser-media.json").read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["layout_metrics"]["clientWidth"] != 640 or \
            browser["layout_metrics"]["clientHeight"] != 480 or \
            browser["layout_metrics"]["scale"] != 1:
        raise ValueError("HTML5 media browser environment changed")
    media = {item["id"]: item for item in browser["media"]}
    if set(media) != set(EXPECTED) | {"empty"}:
        raise ValueError("HTML5 media browser inventory changed")
    differences = []
    for name, (path, _, _) in EXPECTED.items():
        actual = media[name]["currentSrc"].rsplit("/", 1)[-1]
        if actual != path:
            differences.append({"id": name, "athena": path, "chromium": actual})
    if differences:
        raise ValueError("media source differential failed: " + json.dumps(differences, sort_keys=True))
    if media["empty"]["currentSrc"].rsplit("/", 1)[-1] != "missing.av1":
        raise ValueError("missing-resource browser behavior changed")
    if any(item["networkState"] != 3 or item["readyState"] != 0 for item in media.values()):
        raise ValueError("metadata fixtures unexpectedly became decodable media")
    summary = json.loads((GOLDEN / "dom-summary.json").read_text(encoding="utf-8"))
    if summary != {"documents": 1, "differences": []}:
        raise ValueError("HTML5 media DOM parity is not zero-difference")
    inputs = {}
    for name in ("media.html", "media.athbake", "site.css", "movie.av1",
                 "fallback.av1", "audio.av1"):
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "HTML_5_0_MEDIA_RESOURCE_METADATA", "status": "PASS",
        "reference": {
            "publication": PUBLICATION, "revision": "W3C HTML 5.0; 28 October 2014",
            "kind": "BRAVE_LOCAL_HTML50", "browser_version": browser["browser_version"],
            "browser_engine": "Chromium 159", "capture": "Runtime.evaluate media state",
            "viewport": [640, 480], "device_scale_factor": 1,
        },
        "inputs": inputs,
        "package": {
            "path": relative(package_path), "bytes": len(binary), "fnv1a": content_id(binary),
            "sections": len(sections), "documents": 1, "sources": 5, "sequential_reads": 2,
            "feature_id": 44, "feature_presence": "optional", "html_profile": 7, "css_profile": 4,
            "sidecar_path": relative(sidecar_path), "sidecar_bytes": len(sidecar),
            "sidecar_fnv1a": content_id(sidecar),
        },
        "browser_comparison": {
            "documents": 1, "dom_differences": 0, "media_elements": 5,
            "selected_url_matches": 4, "selected_url_differences": 0,
            "documented_missing_resource_deltas": 1, "unexpected_differences": 0,
            "missing_resource": {
                "athena": "UNSUPPORTED_FEATURE", "chromium_currentSrc": "missing.av1",
                "chromium_networkState": 3, "chromium_readyState": 0,
            },
            "decode_parity_claimed": False,
        },
        "selection": [
            {"id": name, "resource": value[0], "kind": value[1], "state": value[2]}
            for name, value in EXPECTED.items()
        ],
        "behavior": {
            "session_bytes": 16, "session_version": 1, "metadata_only": True,
            "unsupported_mime_fallback": True, "missing_candidate_fallback": True,
            "direct_src_uses_resource_sentinel": True, "empty_candidates_do_not_alias_resource_zero": True,
            "embedded_memcpy_reads": 8, "external_baked_callback_reads": 11,
            "external_runtime_declared_bytes": 8, "external_runtime_content_id": 0,
            "external_baked_sidecar_offset": 16, "dependency_relation": "USES|PREFETCH",
            "short_read_returns_io_error": True, "failed_read_preserves_position": True,
            "cancel_resets_position": True, "ended_read_is_empty": True,
            "runtime_disable_returns_unsupported": True, "physical_disable_returns_not_compiled": True,
            "ordinary_package_returns_profile_mismatch": True,
            "playback_returns_unsupported": True,
        },
        "scope": {
            "source_metadata_and_resource_io": True, "actual_av1_fixtures": False,
            "decode_or_playback_claimed": False, "browser_network_state_mapping_claimed": False,
            "dav1d_integration_pending": True, "canvas_and_navigation_pending": True,
        },
        "validation": {
            "c99_cpp11_cpp20_consumers": True, "disabled_consumer": True,
            "deterministic_rebuild": True, "reordered_manifest": True, "crlf_identical": True,
            "browser_metadata": "browser-media.json", "dom_summary": "dom-summary.json",
        },
    }
    fields = [
        ("format_major", struct.unpack_from("<H", binary, 6)[0]),
        ("format_minor", struct.unpack_from("<H", binary, 8)[0]),
        ("format_patch", struct.unpack_from("<H", binary, 10)[0]),
        ("serialization_abi", struct.unpack_from("<H", binary, 12)[0]),
        ("directory_version", struct.unpack_from("<H", binary, 14)[0]),
        ("html_profile", 7), ("css_profile", 4), ("feature_id", 44),
        ("feature_presence", "optional"), ("sections", len(sections)),
        ("documents", 1), ("sources", 5), ("sequential_reads", 2),
        ("media_elements", 5), ("selected_url_matches", 4),
        ("documented_missing_resource_deltas", 1), ("unexpected_differences", 0),
        ("dom_documents", 1), ("dom_differences", 0),
        ("sidecar_bytes", len(sidecar)), ("sidecar_fnv1a", content_id(sidecar)),
        ("size", len(binary)), ("fnv1a", content_id(binary)),
        ("source", relative(CASE / "input/media.athbake")),
        ("package", relative(package_path)), ("evidence", "golden/media-v1.json"),
        ("reference", "BRAVE_LOCAL_HTML50 1.101.68; " + PUBLICATION), ("status", "PASS"),
    ]
    return {
        GOLDEN / "media-v1.json": (json.dumps(evidence, indent=2, sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "media-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        changed = []
        for path, content in outputs(args.smoke).items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("HTML5 media evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("HTML 5.0 media evidence: 4 matching URLs, 1 documented delta, "
              "0 unexpected differences, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration, struct.error) as error:
        print("HTML5 media evidence generation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
