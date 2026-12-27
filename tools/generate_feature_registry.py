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
        if html10_record(group["records"][0][0]) or html20_evidence(group) or \
                html32_evidence(group) or html401_evidence(group) or xhtml_evidence(group) or \
                html50_evidence(group):
            return "PASS"
        return group["status"]
    if group["kind"] == "css":
        statuses = {module_status(module["id"]) for module, _ in group["records"]}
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
        "evidence": "golden/html10-v1.json" if html10_evidence(group) else
            "golden/forms-v1.json" if html20_evidence(group) else
            "golden/tables-v1.json" if html32_evidence(group) else
            "golden/html401-v1.json" if html401_evidence(group) else
            "golden/xhtml-v1.json" if xhtml_evidence(group) else
            "golden/html50-v1.json" if html50_evidence(group) else "",
        "evidence_case": "001157_html10_draft" if html10_evidence(group) else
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
                row_status = module_status(module["id"])
                result.append("|".join((
                    module["id"], module["revision"], group["feature"], group["feature"],
                    "Registry baseline for grammar, cascade, computed value, layout and paint",
                    case_id, row_status, record["href"],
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
