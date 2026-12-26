#!/usr/bin/env python3
"""Extract pinned HTML, CSS, RML, and RCSS feature inventories with stdlib only."""

import argparse
import html
import json
from pathlib import Path
import re
import time
import urllib.error
import urllib.parse
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT / "build" / "spec-sources"


def rows(path, fields):
    result = []
    for raw in path.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        parts = [part.strip() for part in line.split("|")]
        if len(parts) != fields:
            raise ValueError("invalid record in {}: {}".format(path, line))
        result.append(parts)
    return result


def references():
    return {entry[0]: entry for entry in rows(ROOT / "tests/standards/references.txt", 4)}


def fetch(url, destination, offline=False):
    if offline and destination.is_file():
        return destination.read_text(encoding="utf-8")
    destination.parent.mkdir(parents=True, exist_ok=True)
    error = None
    for attempt in range(4):
        try:
            request = urllib.request.Request(url, headers={"User-Agent": "athena-spec-inventory"})
            with urllib.request.urlopen(request, timeout=60) as response:
                data = response.read(33554433)
            if len(data) > 33554432:
                raise ValueError("source exceeds 32 MiB: " + url)
            text = data.decode("utf-8-sig")
            destination.write_text(text, encoding="utf-8", newline="\n")
            destination.with_name(destination.name + ".url").write_text(
                url + "\n", encoding="utf-8", newline="\n")
            return text
        except (OSError, ValueError, urllib.error.URLError) as caught:
            error = caught
            if attempt != 3:
                time.sleep(attempt + 1)
    raise ValueError("unable to fetch {}: {}".format(url, error))


def fetch_first(urls, destination, offline=False):
    provenance = destination.with_name(destination.name + ".url")
    if offline and destination.is_file() and provenance.is_file():
        recorded = provenance.read_text(encoding="utf-8").strip()
        if recorded not in urls:
            raise ValueError("cached source is no longer a candidate: " + recorded)
        return fetch(recorded, destination, True), recorded
    last_error = None
    for url in urls:
        try:
            return fetch(url, destination, offline), url
        except ValueError as error:
            last_error = error
    raise ValueError("no source candidate for {}: {}".format(destination, last_error))


def plain(source, multiline=False):
    text = re.sub(r"<[^>]*>", "", source)
    text = html.unescape(text).replace("\u00a0", " ")
    if multiline:
        return [" ".join(line.split()) for line in text.splitlines()]
    return " ".join(text.split())


def names(text):
    candidates = [part.strip() for part in text.split(",")]
    valid = r"(?:--\*|-{0,2}[A-Za-z_][A-Za-z0-9_-]*\*?)"
    if len(candidates) == 1 and " " in text:
        tokens = text.split()
        if all(re.fullmatch(valid, token) for token in tokens):
            candidates = tokens
    return [candidate for candidate in candidates if re.fullmatch(valid, candidate)]


def pre_fields(body):
    result = {}
    current = None
    for line in plain(body, True):
        match = re.match(r"^([A-Za-z][A-Za-z ]*):\s*(.*)$", line)
        if match:
            current = match.group(1).lower().replace(" ", "_")
            result[current] = match.group(2).strip()
        elif current and line:
            result[current] = (result[current] + " " + line).strip()
    return result


def table_fields(body):
    result = {}
    for row in re.split(r"<tr\b[^>]*>", body, flags=re.I)[1:]:
        row = row.split("</tr>", 1)[0]
        label = re.search(r"<th\b[^>]*>(.*?)</th>", row, re.I | re.S)
        cells = re.split(r"<td\b[^>]*>", row, flags=re.I)[1:]
        if label and cells:
            key = plain(label.group(1)).rstrip(":").lower().replace(" ", "_")
            result[key] = plain(cells[0])
        elif len(cells) >= 2:
            key = plain(cells[0]).rstrip(":").lower().replace(" ", "_")
            if key in ("name", "value", "initial", "applies_to", "inherited",
                       "percentages", "computed_value", "animation_type", "animatable"):
                result[key] = plain(cells[1])
    return result


def nearest_anchor(source, offset, fields, fallback):
    explicit = re.search(r"<dfn\b[^>]*\bid=[\"']?([A-Za-z0-9_-]+)", fields)
    if explicit:
        return explicit.group(1)
    headings = list(re.finditer(
        r"<h[1-6]\b[^>]*\bid=[\"']?([A-Za-z0-9_-]+)", source[:offset], re.I))
    return headings[-1].group(1) if headings else fallback


def property_record(name, fields, publication, anchor, shorthand=False):
    return {
        "name": name,
        "href": publication + "#" + anchor,
        "value": fields.get("value", ""),
        "initial": fields.get("initial", ""),
        "inherited": fields.get("inherited", ""),
        "applies_to": fields.get("applies_to", ""),
        "computed": fields.get("computed_value", ""),
        "shorthand": shorthand,
    }


def extract_propdefs(source, publication):
    records = []
    pattern = re.compile(
        r"<(?P<kind>pre|table)\b(?=[^>]*\bpropdef\b)(?P<attrs>[^>]*)>(?P<body>.*?)</(?P=kind)>",
        re.I | re.S)
    for match in pattern.finditer(source):
        body = match.group("body")
        fields = pre_fields(body) if match.group("kind").lower() == "pre" else table_fields(body)
        if "name" not in fields:
            continue
        shorthand = "shorthand" in match.group("attrs").lower()
        for name in names(fields["name"]):
            fallback = "propdef-" + name.replace("*", "")
            anchor = nearest_anchor(source, match.start(), body, fallback)
            records.append(property_record(
                name, fields, publication, anchor, shorthand))
    return records


def extract_css1(source, publication):
    records = []
    for match in re.finditer(r"<A\s+HREF=\"([^\"]+)\">(.*?)</A>", source, re.I | re.S):
        text = plain(match.group(2))
        item = re.match(r"^(5(?:\.[0-9]+)+)\s+'([^']+)'$", text)
        if item and names(item.group(2)):
            records.append(property_record(
                item.group(2), {}, publication, match.group(1).lstrip("#")))
    return unique_named(records)


def extract_css_index(source, publication):
    records = []
    for row in re.split(r"<tr\b[^>]*>", source, flags=re.I)[1:]:
        match = re.search(
            r"<td\b[^>]*>\s*<a\s+href=\"([^\"]+)\"[^>]*>\s*"
            r"<span\s+class=\"propinst-[^\"]+\"[^>]*>(.*?)</span>", row, re.I | re.S)
        if not match:
            continue
        href = match.group(1)
        name = plain(match.group(2)).strip("'").strip()
        if not names(name):
            continue
        cells = [plain(cell) for cell in re.split(r"<td\b[^>]*>", row, flags=re.I)[1:]]
        fields = {
            "value": cells[1] if len(cells) > 1 else "",
            "initial": cells[2] if len(cells) > 2 else "",
            "inherited": cells[4] if len(cells) > 4 else "",
        }
        anchor = href.split("#", 1)[1] if "#" in href else ""
        records.append(property_record(name, fields, publication, anchor))
    return unique_named(records)


def unique_named(records):
    result = {}
    for record in records:
        result.setdefault(record["name"], record)
    return [result[name] for name in sorted(result)]


def download_css(entry, refs, offline):
    spec_id, _, revision, publication, source_path, _ = entry
    safe = spec_id.lower().replace("_", "-")
    if spec_id == "CSS_1":
        url = publication
        text = fetch(url, CACHE / (safe + ".html"), offline)
        records = extract_css1(text, publication)
    elif spec_id in ("CSS_2_0", "CSS_2_1"):
        url = urllib.parse.urljoin(publication, "propidx.html")
        text = fetch(url, CACHE / (safe + "-propidx.html"), offline)
        records = extract_css_index(text, publication)
    else:
        if source_path == "historical reference only":
            return {
                "id": spec_id, "revision": revision, "publication": publication,
                "source": "superseded-reference", "properties": [], "reference_only": True,
            }
        if source_path == "historical":
            text, url = fetch_first(
                [publication + "single-page.html", publication + "Overview.html", publication],
                CACHE / (safe + ".html"), offline)
        else:
            base = "https://raw.githubusercontent.com/w3c/csswg-drafts/{}/{}/".format(
                refs["CSSWG_DRAFTS"][1], source_path)
            special = {"css-floats-3": ["float-notes.md"]}.get(source_path, [])
            text, url = fetch_first(
                [base + name for name in special] +
                [base + "Overview.bs", base + "Overview.html", base + "index.bs",
                 base + "index.html", base + "README.md", base + "README"],
                CACHE / (safe + ".source"), offline)
        records = extract_propdefs(text, publication)
    return {
        "id": spec_id, "revision": revision, "publication": publication,
        "source": url, "properties": unique_named(records),
        "reference_only": (source_path == "css-contain-3" or
                           url.endswith(("README", "README.md", "notes.md"))),
    }


def dtd_elements(source):
    source = html.unescape(source)
    entities = {
        match.group(1): match.group(2)
        for match in re.finditer(r"<!ENTITY\s+%\s+([A-Za-z][\w.]*)\s+[\"']([^\"']+)[\"']", source, re.S)
    }

    def expand(expression, depth=0):
        if depth > 16:
            raise ValueError("DTD entity recursion")
        expression = expression.strip()
        while expression.startswith("(") and expression.endswith(")"):
            expression = expression[1:-1].strip()
        entity = re.fullmatch(r"%([A-Za-z][\w.]*);?", expression)
        if entity:
            body = entities.get(entity.group(1), "")
            return expand(body, depth + 1)
        result = []
        for part in expression.split("|"):
            part = part.strip()
            if re.fullmatch(r"%[A-Za-z][\w.]*;?", part) or part.startswith("("):
                result.extend(expand(part, depth + 1))
            elif re.fullmatch(r"[A-Za-z][A-Za-z0-9]*", part):
                if part.upper() not in ("EMPTY", "CDATA", "RCDATA", "PCDATA"):
                    result.append(part.lower())
        return result

    result = set()
    for match in re.finditer(r"<!ELEMENT\s+(\([^)]*\)|%?[A-Za-z][\w.]*;?)", source):
        result.update(expand(match.group(1)))
    return sorted(result)


def html_dtd_records(source, publication, source_url):
    return [{"name": name, "href": publication, "source": source_url}
            for name in dtd_elements(source)]


def html_modern_records(source, publication):
    result = {}
    pattern = re.compile(
        r"<h[1-6]\b[^>]*\bid=\"the-([a-z][a-z0-9-]*)-element\"[^>]*>(.*?)</h[1-6]>",
        re.I | re.S)
    for match in pattern.finditer(source):
        name = match.group(1)
        if re.search(r"<code[^>]*>\s*" + re.escape(name) + r"\s*</code>", match.group(2), re.I):
            result[name] = {
                "name": name, "href": publication + "#the-" + name + "-element",
            }
    for match in re.finditer(
            r"<dfn\s+element\s*>\s*<code[^>]*>([a-z][a-z0-9-]*)</code>\s*</dfn>",
            source, re.I | re.S):
        name = match.group(1)
        heading = source.rfind("<h", 0, match.start())
        anchor = "the-" + name + "-element"
        result.setdefault(name, {"name": name, "href": publication + "#" + anchor})
    return [result[name] for name in sorted(result)]


def download_html(entry, refs, offline):
    spec_id, _, revision, publication, _, _ = entry
    safe = spec_id.lower().replace("_", "-")
    if spec_id == "WHATWG_HTML_ORACLE":
        url = "https://raw.githubusercontent.com/whatwg/html/{}/source".format(refs["WHATWG_HTML"][1])
        text = fetch(url, CACHE / "whatwg-html.source", offline)
        records = html_modern_records(text, publication)
    elif spec_id in ("HTML_5_0", "HTML_5_1", "HTML_5_2", "HTML_5_3"):
        url = publication + "single-page.html"
        text = fetch(url, CACHE / (safe + ".html"), offline)
        records = html_modern_records(text, publication)
    else:
        urls = {
            "HTML_1_0": [publication],
            "HTML_2_0": ["https://www.rfc-editor.org/rfc/rfc1866.txt"],
            "HTML_3_2": [publication],
            "HTML_4_01": [publication.rstrip("/") + "/strict.dtd"],
            "XHTML_1_0": ["https://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd"],
            "XHTML_1_1": ["https://www.w3.org/TR/xhtml11/DTD/xhtml11.dtd"],
        }
        text, url = fetch_first(urls[spec_id], CACHE / (safe + ".source"), offline)
        records = html_dtd_records(text, publication, url)
        if spec_id == "XHTML_1_1":
            modules = (
                "struct", "text", "inlstruct", "inlphras", "blkstruct", "blkphras",
                "inlpres", "blkpres", "hypertext", "list", "edit", "bdo", "ruby", "pres",
                "link", "meta", "base", "script", "style", "image", "csismap", "ssismap",
                "param", "object", "table", "form",
            )
            known = {record["name"] for record in records}
            for module in modules:
                module_url = "https://www.w3.org/MarkUp/DTD/xhtml-{}-1.mod".format(module)
                source = fetch(module_url, CACHE / ("xhtml11-" + module + ".mod"), offline)
                for name in dtd_elements(source):
                    if name not in known:
                        records.append({"name": name, "href": publication, "source": module_url})
                        known.add(name)
            records.sort(key=lambda record: record["name"])
    return {
        "id": spec_id, "revision": revision, "publication": publication,
        "source": url, "elements": records,
    }


def split_md_row(line):
    return [part.strip().replace("\\|", "|") for part in re.split(r"(?<!\\)\|", line)]


def markdown_text(source):
    source = re.sub(r"\[([^\]]+)\]\([^\)]+\)", r"\1", source)
    source = re.sub(r"\[([^\]]+)\]\[[^\]]+\]", r"\1", source)
    source = source.replace("`", "").replace("{:.prop}", "").replace("{:.tag}", "")
    return " ".join(source.split())


def rml_properties(source):
    links = dict(re.findall(r"^\[([^\]]+)\]:\s*(\S+)", source, re.M))

    def documentation_url(target):
        relative = re.fullmatch(r"\{\{\"([^\"]+)\"\|relative_url\}\}", target)
        if relative:
            return "https://mikke89.github.io/RmlUiDoc/" + relative.group(1)
        return urllib.parse.urljoin("https://mikke89.github.io/RmlUiDoc/pages/rcss/", target)

    result = []
    for line in source.splitlines():
        if "{:.prop}" not in line or "|" not in line:
            continue
        cells = split_md_row(line)
        if len(cells) < 2:
            continue
        declarations = re.findall(r"`([^`]+)`\{:\.prop\}\]\[([^\]]+)\]", cells[0])
        for name, anchor in declarations:
            result.append({
                "name": name,
                "href": documentation_url(links.get(anchor, anchor)),
                "value": markdown_text(cells[1]),
                "initial": markdown_text(cells[2]) if len(cells) > 2 else "",
                "inherited": markdown_text(cells[4]) if len(cells) > 4 else "",
                "notes": markdown_text(cells[6]) if len(cells) > 6 else "",
            })
    return unique_named(result)


def rml_elements(source):
    result = {}
    plugin = False
    for line in source.splitlines():
        if "additionally enabled" in line:
            plugin = True
        match = re.search(r"<([a-z][a-z0-9-]+)>`\{:\.tag\}(?:\]\(([^\)]+)\))?", line)
        if match:
            name = match.group(1)
            href = match.group(2) or ""
            result[name] = {
                "name": name,
                "href": urllib.parse.urljoin("https://mikke89.github.io/RmlUiDoc/pages/rml/", href),
                "plugin": plugin,
            }
    return [result[name] for name in sorted(result)]


def build_inventory(offline=False):
    refs = references()
    css = [download_css(entry, refs, offline) for entry in rows(ROOT / "tests/standards/css.txt", 6)]
    html_profiles = [download_html(entry, refs, offline) for entry in rows(ROOT / "tests/standards/html.txt", 6)]
    doc_revision = refs["RMLUI_DOC"][1]
    doc_base = "https://raw.githubusercontent.com/mikke89/RmlUiDoc/{}/pages/".format(doc_revision)
    property_url = doc_base + "rcss/property_index.md"
    element_url = doc_base + "rml/element_index.md"
    property_source = fetch(property_url, CACHE / "rml-properties.md", offline)
    element_source = fetch(element_url, CACHE / "rml-elements.md", offline)
    result = {
        "schema_version": 1,
        "css": css,
        "html": html_profiles,
        "rml": {
            "revision": doc_revision,
            "property_source": property_url,
            "element_source": element_url,
            "properties": rml_properties(property_source),
            "elements": rml_elements(element_source),
        },
    }
    result["counts"] = {
        "css_property_records": sum(len(module["properties"]) for module in css),
        "css_unique_properties": len({record["name"] for module in css for record in module["properties"]}),
        "html_element_records": sum(len(profile["elements"]) for profile in html_profiles),
        "html_unique_elements": len({record["name"] for profile in html_profiles for record in profile["elements"]}),
        "rcss_properties": len(result["rml"]["properties"]),
        "rml_elements": len(result["rml"]["elements"]),
    }
    result["css_modules_without_properties"] = [
        module["id"] for module in css if not module["properties"] and not module.get("reference_only")
    ]
    expected_counts = {
        "css_property_records": 745, "css_unique_properties": 440,
        "html_element_records": 950, "html_unique_elements": 144,
        "rcss_properties": 112, "rml_elements": 23,
    }
    if result["counts"] != expected_counts:
        raise ValueError("inventory count regression: expected {}, got {}".format(
            expected_counts, result["counts"]))
    expected_html = {
        "HTML_1_0": 44, "HTML_2_0": 49, "HTML_3_2": 70, "HTML_4_01": 77,
        "XHTML_1_0": 77, "XHTML_1_1": 83, "HTML_5_0": 101,
        "HTML_5_1": 107, "HTML_5_2": 105, "HTML_5_3": 104,
        "WHATWG_HTML_ORACLE": 133,
    }
    for profile in html_profiles:
        if len(profile["elements"]) != expected_html[profile["id"]]:
            raise ValueError("HTML element count regression in " + profile["id"])
    expected_behavior_only = {
        "CSS_CONDITIONAL_3", "CSS_COUNTER_STYLES_3", "CSS_FONT_LOADING_3",
        "CSS_NAMESPACES_3", "CSS_SYNTAX_3", "CSS_VALUES_3", "MEDIAQUERIES_3",
        "SELECTORS_3", "CSS_EASING_1",
    }
    if set(result["css_modules_without_properties"]) != expected_behavior_only:
        raise ValueError("CSS behavior-only module inventory changed: {}".format(
            result["css_modules_without_properties"]))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--offline", action="store_true")
    args = parser.parse_args()
    try:
        result = build_inventory(args.offline)
        payload = (json.dumps(result, ensure_ascii=False, indent=2, sort_keys=True) + "\n")
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(payload, encoding="utf-8", newline="\n")
        print(json.dumps(result["counts"], sort_keys=True))
        print("CSS modules without properties: " + ", ".join(result["css_modules_without_properties"]))
        for profile in result["html"]:
            print("{}: {} elements".format(profile["id"], len(profile["elements"])))
    except (OSError, ValueError) as error:
        print("spec inventory failed: {}".format(error))
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
