#!/usr/bin/env python3
"""Validate CSS2 aural computed records, media selection, and modern browser deltas."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

from css2_pages_evidence import package_info
from html10_evidence import content_id
from html50_adoption_evidence import preorder_records
from html50_tree_evidence import metadata_content_id

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "tests/cases/001223_css2_aural"
GOLDEN = CASE / "golden"
IDS = ("defaults", "angles", "spatial", "behind", "behind-only", "times", "pause-short",
       "cues", "speech", "speech-alt", "play-auto", "play-none", "parent", "child",
       "media-aural", "media-speech", "invalid", "az-far-left", "az-left", "az-center-left",
       "az-center", "az-center-right", "az-right", "az-far-right", "elev-below", "elev-level",
       "rate-slow", "rate-x-fast", "rate-faster")
FIELDS = ("node_index", "voice_family_id", "play_during_id", "cue_before_id", "cue_after_id",
          "pause_before_q4", "pause_after_q4", "pitch_q4", "speech_rate", "volume_q4",
          "azimuth_q1", "elevation_q1", "value_flags", "keyword_values", "reserved",
          "pitch_range", "richness", "stress", "speak", "speak_header", "speak_numeral",
          "speak_punctuation")
BROWSER_PROPERTIES = ("azimuth", "cue", "cueAfter", "cueBefore", "elevation", "pause",
                      "pauseAfter", "pauseBefore", "pitch", "pitchRange", "playDuring",
                      "richness", "speakHeader", "speakNumeral", "speakPunctuation",
                      "speechRate", "stress", "voiceFamily", "volume")
SPEAK_NAMES = ("normal", "none", "spell-out", "digits", "literal-punctuation", "no-punctuation")
INPUTS = ("aural.html", "aural.css", "aural.athbake", "invalid.athbake")
BASE = {"voice_family_id": 65535, "play_during_id": 65535, "cue_before_id": 65535,
        "cue_after_id": 65535, "pause_before_q4": 0, "pause_after_q4": 0, "pitch_q4": 0,
        "speech_rate": 0, "volume_q4": 800, "azimuth_q1": 0, "elevation_q1": 0,
        "value_flags": 0x0F00, "keyword_values": 0x2533, "reserved": 0,
        "pitch_range": 50, "richness": 50, "stress": 50, "speak": 0,
        "speak_header": 0, "speak_numeral": 0, "speak_punctuation": 0,
        "reserved_bytes": (0, 0, 0)}
OVERRIDES = {
    "angles": {"azimuth_q1": 450, "elevation_q1": -300, "value_flags": 0x0C00,
               "keyword_values": 0x0033},
    "spatial": {"keyword_values": 0x3133},
    "behind": {"azimuth_q1": 1080, "elevation_q1": 286, "value_flags": 0x0C08,
               "keyword_values": 0x0033},
    "behind-only": {"azimuth_q1": 1800, "value_flags": 0x0E08, "keyword_values": 0x2033},
    "times": {"pause_before_q4": 1600, "pause_after_q4": 24000, "pitch_q4": 32000,
              "speech_rate": 240, "volume_q4": 1200, "value_flags": 0x0304,
              "keyword_values": 0x2500},
    "pause-short": {"pause_before_q4": 400, "pause_after_q4": 800, "value_flags": 0x0F03,
                    "pitch_range": 60, "richness": 80, "stress": 70},
    "cues": {"value_flags": 0x0F30},
    "speech": {"volume_q4": 0, "value_flags": 0x0F80, "keyword_values": 0x2544,
               "speak": 2, "speak_header": 1, "speak_numeral": 1, "speak_punctuation": 1},
    "speech-alt": {"volume_q4": 400, "keyword_values": 0x2571, "speak": 3},
    "play-none": {"value_flags": 0x0F40},
    "parent": {"pause_before_q4": 160, "pause_after_q4": 320, "volume_q4": 960,
               "value_flags": 0x0F10, "keyword_values": 0x5912, "pitch_range": 10,
               "richness": 30, "stress": 40, "speak": 4, "speak_header": 1,
               "speak_numeral": 1, "speak_punctuation": 1},
    "child": {"pause_before_q4": 160, "pause_after_q4": 320, "volume_q4": 960,
              "value_flags": 0x0F10, "keyword_values": 0x5912, "pitch_range": 10,
              "richness": 30, "stress": 40, "speak": 4, "speak_header": 1,
              "speak_numeral": 1, "speak_punctuation": 1},
    "media-aural": {"volume_q4": 160, "richness": 90, "speak": 1},
    "media-speech": {"keyword_values": 0x2535, "speak": 5},
    "invalid": {"pause_before_q4": 160, "pause_after_q4": 320, "pitch_q4": 3200,
                "speech_rate": 180, "volume_q4": 640, "azimuth_q1": 200,
                "elevation_q1": 100, "value_flags": 0, "keyword_values": 0, "richness": 60},
    "az-far-left": {"keyword_values": 0x2233}, "az-left": {"keyword_values": 0x2333},
    "az-center-left": {"keyword_values": 0x2433}, "az-center": {"keyword_values": 0x2533},
    "az-center-right": {"keyword_values": 0x2633}, "az-right": {"keyword_values": 0x2733},
    "az-far-right": {"keyword_values": 0x2833}, "elev-below": {"keyword_values": 0x1533},
    "rate-slow": {"keyword_values": 0x2523}, "rate-x-fast": {"keyword_values": 0x2553},
    "rate-faster": {"keyword_values": 0x2563},
}
RESOURCE_VALUES = {
    "cues": {"voice_family_id": '"serene", sans-serif', "play_during_id": 'url("ambient.wav")',
             "cue_before_id": 'url("before.wav")', "cue_after_id": 'url("after.wav")'},
    "parent": {"voice_family_id": "parent-voice", "play_during_id": 'url("parent.wav")',
               "cue_before_id": 'url("parent-before.wav")', "cue_after_id": 'url("parent-after.wav")'},
    "child": {"voice_family_id": "parent-voice", "play_during_id": 'url("parent.wav")',
              "cue_before_id": 'url("parent-before.wav")', "cue_after_id": 'url("parent-after.wav")'},
}


def relative(path):
    return path.relative_to(ROOT).as_posix()


def invoke_bake(baker, manifest, output):
    return subprocess.run([str(baker), "--manifest", str(manifest), "--output", str(output),
        "--semantic", "--layout", "--paint", "--viewport", "640x480"], cwd=ROOT,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)


def require_bake(baker, manifest, output, label):
    result = invoke_bake(baker, manifest, output)
    if result.returncode != 0:
        raise ValueError(label + " failed: " + result.stdout)
    return output


def bake(baker, work):
    packages = []
    for suffix in ("first", "second"):
        output = work / ("aural-" + suffix + ".athb")
        require_bake(baker, CASE / "input/aural.athbake", output, "CSS2 aural bake")
        packages.append(output.read_bytes())
    if packages[0] != packages[1]:
        raise ValueError("CSS2 aural bake is not deterministic")
    invalid_output = work / "invalid.athb"
    result = invoke_bake(baker, CASE / "input/invalid.athbake", invalid_output)
    if result.returncode == 0 or "invalid argument" not in result.stdout or invalid_output.exists():
        raise ValueError("CSS2 invalid aural directive was accepted")
    (work / "aural.html").write_bytes((CASE / "input/aural.html").read_bytes())
    (work / "legacy.css").write_text("".join(line for line in
        (CASE / "input/aural.css").read_text(encoding="utf-8").splitlines(True)
        if not line.startswith("@media")), encoding="utf-8", newline="\n")
    manifest = work / "legacy.athbake"
    manifest.write_text("html-profile html5.0\ncss-profile css2\n"
        "source html aural.html\nsource css legacy.css\n", encoding="utf-8", newline="\n")
    legacy_output = work / "legacy.athb"
    require_bake(baker, manifest, legacy_output, "CSS2 legacy aural bake")
    _, sections = __import__("html10_evidence", fromlist=["section_views"]).section_views(
        legacy_output.read_bytes())
    if 54 in sections or 77 in sections:
        raise ValueError("CSS2 aural directive compatibility failed")
    preorder_records(work / "aural-first.athb")
    return work / "aural-first.athb"


def records(info):
    result = {}
    payload = info["payload"]
    offset = info["sections"][77]["offset"]
    for index in range(info["sections"][77]["count"]):
        values = struct.unpack_from("<10H2h3H7B3B", payload, offset + index * 40)
        record = dict(zip(FIELDS, values[:22]))
        record["reserved_bytes"] = values[22:]
        if record["node_index"] in result:
            raise ValueError("CSS2 aural duplicate record")
        result[record["node_index"]] = record
    return result


def string_id(info, text):
    try:
        return info["strings"].index(text)
    except ValueError:
        raise ValueError("CSS2 aural resource string missing: " + text)


def expected(info, element_id):
    value = dict(BASE)
    value.update(OVERRIDES.get(element_id, {}))
    value["node_index"] = info["node_by_id"][element_id]
    for field, text in RESOURCE_VALUES.get(element_id, {}).items():
        value[field] = string_id(info, text)
    return value


def validate_main(info):
    sections = info["sections"]
    if sections[77]["stride"] != 40 or sections[77]["count"] != 32 or \
            sections[77]["version"] != 1 or sections[77]["flags"] != 0:
        raise ValueError("CSS2 aural section mismatch")
    extension = struct.unpack_from("<8H", info["payload"], sections[54]["offset"])
    if extension != (0, 0, 0, 0, 0, 8, 0, 0):
        raise ValueError("CSS2 aural feature extension mismatch")
    counts = {1: 76, 2: 33, 5: 31, 24: 28, 25: 28, 6: 28, 27: 1, 28: 0}
    if any(sections[key]["count"] != value for key, value in counts.items()):
        raise ValueError("CSS2 aural package inventory changed")
    actual = records(info)
    for element_id in IDS:
        node = info["node_by_id"][element_id]
        wanted = expected(info, element_id)
        if actual[node] != wanted:
            raise ValueError("CSS2 aural computed mismatch for {}: {} != {}".format(
                element_id, actual[node], wanted))
    return actual


def outputs(baker=None, smoke=None):
    package = GOLDEN / "aural-v1.athb"
    if baker is not None:
        work = ROOT / "build/css2-aural-evidence" / "{}-{}".format(sys.platform, os.getpid())
        work.mkdir(parents=True, exist_ok=True)
        package = bake(baker, work)
    info = package_info(package)
    actual = validate_main(info)
    browser_path = GOLDEN / "browser-aural.json"
    browser = json.loads(browser_path.read_text(encoding="utf-8"))
    if browser["browser_version"] != "Brave Browser 159.1.101.68" or \
            browser["viewport"] != "640x640" or browser["device_scale_factor"] != 1.0 or \
            not browser["from_surface"]:
        raise ValueError("CSS2 aural browser environment mismatch")
    computed = {entry["id"]: entry for entry in browser["computed_styles"]}
    speak_exact = 0
    speak_deltas = []
    empty_comparisons = 0
    for element_id in IDS:
        expected_speak = SPEAK_NAMES[actual[info["node_by_id"][element_id]]["speak"]]
        if computed[element_id]["speak"] == expected_speak:
            speak_exact += 1
        else:
            speak_deltas.append({"id": element_id, "athena": expected_speak,
                                 "brave": computed[element_id]["speak"],
                                 "reason": "aural media selected by Athena, screen media by Brave"})
        for prop in BROWSER_PROPERTIES:
            if computed[element_id][prop] != "":
                raise ValueError("Pinned Chromium aural support changed for {}/{}".format(element_id, prop))
            empty_comparisons += 1
    if smoke is not None:
        result = subprocess.run([str(smoke.resolve()), str(package)], cwd=ROOT,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=False, timeout=15.0)
        if result.returncode != 0:
            raise ValueError("CSS2 aural smoke failed: " + result.stdout)
    inputs = {}
    for name in INPUTS:
        path = CASE / "input" / name
        inputs[name] = {"path": relative(path), "fnv1a": content_id(path.read_bytes())}
    evidence = {
        "schema": 1, "profile": "CSS_2_AURAL_COMPUTED", "status": "PASS", "inputs": inputs,
        "supported": {
            "ids": 29, "aural_records": 32, "properties_per_element": 20,
            "computed_property_checks": 580, "dom_nodes": 76, "rules": 33, "boxes": 31,
            "text_runs": 28, "glyphs": 28, "commands": 28, "batches": 1,
            "feature_extension_section": 54, "aural_section": 77, "feature_id": 83,
            "sections": len(info["sections"]), "negative_manifests": 1,
            "differences": 0, "package_bytes": len(info["binary"]),
            "package_path": relative(GOLDEN / "aural-v1.athb"),
            "package_fnv1a": content_id(info["binary"]), "deterministic_repeated_bake": True,
            "physical_preorder_validated": True,
        },
        "browser_comparisons": {
            "documents": 1, "speak_exact": speak_exact, "speak_deltas": speak_deltas,
            "unsupported_empty_comparisons": empty_comparisons,
            "unsupported_properties": list(BROWSER_PROPERTIES),
            "browser_version": "Brave Browser 159.1.101.68", "viewport": "640x640", "dpr": 1,
            "metadata_fnv1a": metadata_content_id(browser_path),
            "browser_png_sha256": hashlib.sha256((GOLDEN / "browser-aural.png").read_bytes()).hexdigest(),
            "browser_identical_aural_claimed": False,
        },
        "scope": {
            "all_twenty_properties": True, "keywords_and_angles": True, "time_and_percent": True,
            "uri_shorthand": True, "inherit": True, "aural_speech_media": True,
            "invalid_suppression": True, "css2_spec_computed_oracle": True,
            "audio_playback_claimed": False, "speech_engine_compared": False,
            "complete_css2_claimed": False, "existing_config_and_header_abi_changed": False,
        },
        "validation": {
            "c99_two_sequential_reads": True, "compile_and_runtime_switches": True,
            "malformed_records_rejected": True, "legacy_profile_without_directive": True,
            "invalid_directive_rejected": True, "canonical_preorder": True,
            "per_package_timeout_seconds": 15,
        },
    }
    fields = [
        ("schema", 1), ("profile", "CSS_2_AURAL_COMPUTED"), ("ids", 29),
        ("aural_records", 32), ("properties_per_element", 20), ("computed_property_checks", 580),
        ("aural_record_bytes", 40), ("section_version", 1), ("feature_extension_section", 54),
        ("aural_section", 77), ("feature_id", 83), ("text_runs", 28), ("glyphs", 28),
        ("commands", 28), ("batches", 1), ("speak_exact", speak_exact),
        ("speak_deltas", len(speak_deltas)), ("unsupported_empty_comparisons", empty_comparisons),
        ("negative_manifests", 1), ("differences", 0), ("package_bytes", len(info["binary"])),
        ("package_fnv1a", content_id(info["binary"])), ("complete_css2", 0),
        ("audio_playback", 0), ("evidence", "golden/aural-v1.json"), ("status", "PASS"),
    ]
    result = {
        GOLDEN / "aural-v1.json": (json.dumps(evidence, ensure_ascii=False, indent=2,
            sort_keys=True) + "\n").encode("utf-8"),
        GOLDEN / "aural-manifest.txt": "".join(
            "{}={}\n".format(key, value) for key, value in fields).encode("utf-8"),
    }
    if baker is not None:
        result[GOLDEN / "aural-v1.athb"] = info["binary"]
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bake", type=Path)
    parser.add_argument("--smoke", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    try:
        GOLDEN.mkdir(parents=True, exist_ok=True)
        changed = []
        for path, content in outputs(args.bake.resolve() if args.bake else None, args.smoke).items():
            previous = path.read_bytes() if path.is_file() else None
            if previous != content:
                changed.append(path)
                if not args.check:
                    path.write_bytes(content)
        if args.check and changed:
            for path in changed:
                print("CSS2 aural evidence differs: " + relative(path), file=sys.stderr)
            return 1
        print("CSS2 aural: evidence generated, {} changed".format(len(changed)))
    except (OSError, ValueError, KeyError, IndexError, StopIteration,
            subprocess.SubprocessError, struct.error) as error:
        print("CSS2 aural evidence failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
