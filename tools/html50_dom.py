#!/usr/bin/env python3
"""Compare Athena's baked preorder DOM with a Brave Runtime.evaluate DOM tree."""

import argparse
import json
from pathlib import Path
import struct
import sys

from html10_evidence import section_views


def load_package(path, fragment=False, document=False):
    binary = path.read_bytes()
    if binary[:4] != b"ATHB":
        raise ValueError("invalid ATHB magic: " + str(path))
    payload, sections = section_views(binary)
    pool = payload[sections[3]["offset"]:sections[3]["offset"] + sections[3]["size"]]
    strings = [struct.unpack_from("<IHH", payload, sections[16]["offset"] + index * 8)
               for index in range(sections[16]["count"])]
    nodes = [struct.unpack_from("<12H", payload, sections[1]["offset"] + index * 24)
             for index in range(sections[1]["count"])]
    attributes = [struct.unpack_from("<4H", payload, sections[17]["offset"] + index * 8)
                  for index in range(sections[17]["count"])] if 17 in sections else []
    doctypes = [struct.unpack_from("<4H", payload, sections[38]["offset"] + index * 8)
                for index in range(sections[38]["count"])] if 38 in sections else []

    def text(string_id):
        if string_id == 0xFFFF:
            return ""
        offset, size, _ = strings[string_id]
        return pool[offset:offset + size].decode("utf-8")

    def children(index):
        if index == 0xFFFF:
            return []
        result = []
        child = nodes[index][3]
        while child != 0xFFFF:
            result.append(child)
            child = nodes[child][4]
        return result

    def canonical(index):
        node = nodes[index]
        if node[11] & 0x0010:
            result = {"type": 10}
            for doctype in doctypes:
                if doctype[0] == index:
                    public_id, system_id = text(doctype[1]), text(doctype[2])
                    if public_id or system_id:
                        result["publicId"] = public_id
                        result["systemId"] = system_id
            return result
        if node[11] & 0x0020:
            return {"type": 7, "target": text(node[0]), "text": text(node[1])}
        if node[11] & 0x0008:
            return {"type": 8, "text": text(node[1])}
        if (node[11] & 3) == 3:
            return {"type": 3, "text": text(node[1])}
        return {
            "type": 1,
            "name": text(node[0]),
            "attributes": [{"name": text(attribute[0]), "value": text(attribute[1])}
                           for attribute in sorted(attributes, key=lambda item: text(item[0]))
                           if attribute[2] == index],
            "children": [canonical(child) for child in children(index)],
        }

    if fragment:
        root = next(index for index, node in enumerate(nodes) if (node[11] & 3) == 1)
        return {"type": 9, "children": [canonical(child) for child in children(root)]}
    if document:
        root = next(index for index, node in enumerate(nodes) if (node[11] & 3) == 1)
        return {"type": 9, "children": [canonical(child) for child in children(root)]}
    root = next(index for index, node in enumerate(nodes) if (node[11] & 3) == 2)
    return canonical(root)


def canonical_browser(node, include_comments=False, document=False):
    node_type = node.get("type")
    if node_type == 10:
        result = {"type": 10}
        if node.get("publicId") or node.get("systemId"):
            result["publicId"] = node.get("publicId", "")
            result["systemId"] = node.get("systemId", "")
        return result if document else None
    if node_type == 7:
        return {"type": 7, "target": node.get("target", ""),
                "text": node.get("text", "")} if document else None
    if node_type == 3:
        return {"type": 3, "text": node.get("text", "")}
    if node_type == 8:
        return {"type": 8, "text": node.get("text", "")} if include_comments else None
    if node_type == 9:
        return {"type": 9, "children": [child for child in
            (canonical_browser(item, include_comments, document) for item in node.get("children", []))
            if child is not None]}
    if node_type != 1:
        return None
    return {
        "type": 1,
        "name": node["name"],
        "attributes": sorted(node.get("attributes", []),
                             key=lambda attribute: attribute["name"]),
        "children": [child for child in
                     (canonical_browser(item, include_comments, document) for item in node.get("children", []))
                     if child is not None],
    }


def significant(node):
    if node is None:
        return False
    return node["type"] != 3 or bool(node.get("text", "").strip())


def compact(node):
    if node["type"] in (3, 7, 8, 10):
        return node
    result = dict(node)
    result["children"] = [compact(child) for child in node["children"] if significant(child)]
    return result


def first_difference(expected, actual, path="html"):
    if expected != actual:
        if type(expected) is not type(actual) or \
                (isinstance(expected, dict) and isinstance(actual, dict) and
                 expected.get("type") != actual.get("type")):
            return path, expected, actual
        if isinstance(expected, dict) and isinstance(actual, dict):
            for key in ("type", "name", "text", "attributes"):
                if expected.get(key) != actual.get(key):
                    return path + "/@" + key, expected.get(key), actual.get(key)
            left = expected.get("children", [])
            right = actual.get("children", [])
            for index, (left_child, right_child) in enumerate(zip(left, right)):
                difference = first_difference(left_child, right_child,
                                               path + "/" + str(index))
                if difference:
                    return difference
            if len(left) != len(right):
                return path + "/child-count", len(left), len(right)
            return None
    return None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pair", action="append", required=True,
                        help="browser-metadata.json:package.athb")
    parser.add_argument("--summary", type=Path)
    parser.add_argument("--fragment", action="store_true",
                        help="Compare browser html children with a fragment document root")
    parser.add_argument("--document", action="store_true",
                        help="Compare the complete document including DOCTYPE, PI and comments")
    args = parser.parse_args()
    differences = []
    nodes = 0
    if args.fragment and args.document:
        parser.error("--fragment and --document are mutually exclusive")
    try:
        for pair in args.pair:
            browser_path, package_path = pair.rsplit(":", 1)
            browser = json.loads(Path(browser_path).read_text(encoding="utf-8"))
            expected = compact(canonical_browser(browser["dom"],
                include_comments=args.fragment or args.document, document=args.document))
            actual = compact(load_package(Path(package_path), fragment=args.fragment,
                document=args.document))
            if args.fragment:
                html = expected.get("children", [])[0]
                expected = {"type": 9, "children": html.get("children", []) +
                    expected.get("children", [])[1:]}
            elif not args.document:
                expected = expected.get("children", [])[0] if expected.get("children") else expected
            difference = first_difference(expected, actual)
            if difference:
                differences.append({"pair": pair, "difference": difference})
            nodes += len(actual.get("children", []))
        if args.summary:
            args.summary.parent.mkdir(parents=True, exist_ok=True)
            args.summary.write_text(json.dumps({
                "documents": len(args.pair), "differences": differences,
            }, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    except (OSError, ValueError, KeyError, IndexError, StopIteration, struct.error) as error:
        print("HTML5 DOM comparison failed: {}".format(error), file=sys.stderr)
        return 1
    if differences:
        print(json.dumps(differences, indent=2, sort_keys=True), file=sys.stderr)
        return 1
    print("HTML5 DOM parity: {} documents, 0 differences".format(len(args.pair)))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
