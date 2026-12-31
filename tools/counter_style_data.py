#!/usr/bin/env python3
"""Generate bounded CSS Counter Styles Level 3 lookup data from the pinned specification."""

import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "build/spec-sources/css-counter-styles-3.source"
OUT = ROOT / "build/counter-style-data.inc"
EXTRA_OUT = ROOT / "build/counter-style-extra.inc"
JSON_OUT = ROOT / "build/counter-style-data.json"
ORACLE = ROOT / "tests/cases/001251_css3_lists/input/predefined-oracle.txt"
HEADER = ROOT / "athena.h"
SIMPLE = (
    "decimal", "decimal-leading-zero", "arabic-indic", "armenian", "upper-armenian",
    "lower-armenian", "bengali", "cambodian", "khmer", "cjk-decimal", "devanagari",
    "georgian", "gujarati", "gurmukhi", "hebrew", "kannada", "lao", "malayalam",
    "mongolian", "myanmar", "oriya", "persian", "lower-roman", "upper-roman",
    "tamil", "telugu", "thai", "tibetan", "lower-alpha", "lower-latin",
    "upper-alpha", "upper-latin", "lower-greek", "hiragana", "hiragana-iroha",
    "katakana", "katakana-iroha", "disc", "circle", "square", "disclosure-open",
    "disclosure-closed", "cjk-earthly-branch", "cjk-heavenly-stem",
    "japanese", "japanese-formal", "japanese-informal",
    "korean-hangul", "korean-hangul-formal", "korean-hanja", "korean-hanja-formal",
    "korean-hanja-informal", "simp-chinese", "simp-chinese-formal", "trad-chinese",
    "trad-chinese-formal", "simp-chinese-informal", "trad-chinese-informal", "cjk-ideographic",
)
SYSTEMS = {"numeric": 1, "alphabetic": 2, "symbolic": 3, "additive": 4, "cyclic": 5, "fixed": 6}
FLAGS = {"range": 0x02, "pad": 0x04, "negative": 0x08, "prefix": 0x10,
         "suffix": 0x20, "fallback": 0x40, "extends": 0x80}


def tokens(text):
    result, current, quote, escape = [], [], None, False
    for char in text:
        if escape:
            current.append(char)
            escape = False
        elif char == "\\":
            current.append(char)
            escape = True
        elif quote is not None:
            current.append(char)
            if char == quote:
                quote = None
        elif char in "'\"":
            current.append(char)
            quote = char
        elif char.isspace() or char == ",":
            if current:
                result.append("".join(current))
                current = []
        else:
            current.append(char)
    if current:
        result.append("".join(current))
    return result


def symbol(token):
    if len(token) >= 2 and token[0] in "'\"" and token[-1] == token[0]:
        token = token[1:-1]
    def replace(match):
        return chr(int(match.group(1), 16))
    token = re.sub(r"\\([0-9a-fA-F]{1,6})(?=\s|\\|$)", replace, token)
    return token.replace("\\'", "'").replace('\\"', '"').replace("\\\\", "\\")


def descriptors(body):
    body = re.sub(r"/\*.*?\*/", "", body, flags=re.S)
    return {match.group(1): match.group(2).strip() for match in re.finditer(
        r"(system|range|symbols|additive-symbols|negative|prefix|suffix|fallback|pad)\s*:\s*([^;]+);", body)}


def base(name, values):
    style = {"name": name, "system": 1, "symbols": [], "weights": [], "range": None,
             "negative": None, "prefix": None, "suffix": None, "fallback": None, "pad": None,
             "extends": None}
    system = values.get("system", "numeric").split()
    if system[0] == "extends":
        style["extends"] = system[1]
    else:
        style["system"] = SYSTEMS[system[0]]
    if "range" in values:
        low, high = values["range"].split()
        style["range"] = [int(low), None if high == "infinite" else int(high)]
    if "negative" in values:
        parts = tokens(values["negative"])
        style["negative"] = [symbol(parts[0]), symbol(parts[1]) if len(parts) > 1 else ""]
    if "prefix" in values:
        style["prefix"] = " ".join(symbol(part) for part in tokens(values["prefix"]))
    if "suffix" in values:
        style["suffix"] = " ".join(symbol(part) for part in tokens(values["suffix"]))
    if "fallback" in values:
        style["fallback"] = values["fallback"].split()[0]
    if "pad" in values:
        parts = tokens(values["pad"])
        style["pad"] = [int(parts[0]), symbol(parts[1])]
    if "symbols" in values:
        style["symbols"] = [symbol(part) for part in tokens(values["symbols"])]
    if "additive-symbols" in values:
        parts = tokens(values["additive-symbols"])
        if len(parts) % 2:
            raise ValueError("Odd additive tuple count for " + name)
        style["weights"] = [int(parts[index]) for index in range(0, len(parts), 2)]
        style["symbols"] = [symbol(parts[index]) for index in range(1, len(parts), 2)]
    return style


def resolved(name, rules, trail=()):
    if name in trail:
        raise ValueError("Counter-style extends cycle")
    current = rules[name]
    if current["extends"] is None:
        return dict(current)
    parent_name = current["extends"]
    parent = resolved(parent_name, rules, trail + (name,))
    result = dict(parent)
    result["name"] = name
    result["extends"] = parent_name
    for key in ("range", "negative", "prefix", "suffix", "fallback", "pad"):
        if current[key] is not None:
            result[key] = current[key]
    return result


def fnv16(text):
    value = 0x811C9DC5
    for byte in text.encode("utf-8"):
        value = ((value ^ byte) * 0x01000193) & 0xFFFFFFFF
    return value & 0xFFFF


def decimal(value):
    return str(value)


def chinese_representation(style, value):
    if value == 0:
        return chr(style["digits"][0])
    magnitude = abs(value)
    markers = [("", 1000), ("", 100), ("", 10), ("", 1)]
    parts = []
    for marker, unit in markers:
        digit = magnitude // unit % 10
        if digit:
            parts.append(chr(style["digits"][digit]) + style["markers"][markers.index((marker, unit))])
        elif parts and magnitude % unit:
            if not parts[-1].startswith(chr(style["digits"][0])):
                parts.append(chr(style["digits"][0]))
    result = "".join(parts).rstrip(chr(style["digits"][0]))
    if style["system"] in (9, 11) and 10 <= magnitude <= 19:
        result = result[1:]
    if value < 0:
        result = style["negative"][0] + result
    return result


def representation(style, value, rules=None):
    if style["range"] is not None:
        low, high = style["range"]
        if value < low or (high is not None and value > high):
            if rules is not None and style["fallback"] is not None:
                return representation(rules[style["fallback"]], value, rules)
            return decimal(value)
    system = style["system"]
    if system >= 9:
        return chinese_representation(style, value)
    count = len(style["symbols"])
    magnitude = abs(value)
    result = ""
    if system == 1:
        if count == 0:
            return decimal(value)
        if magnitude == 0:
            result = style["symbols"][0]
        else:
            remaining = magnitude
            while remaining:
                result = style["symbols"][remaining % count] + result
                remaining //= count
    elif system == 2:
        if magnitude == 0 or count == 0:
            return decimal(value)
        remaining = magnitude
        while remaining:
            remaining -= 1
            result = style["symbols"][remaining % count] + result
            remaining //= count
    elif system == 3:
        if magnitude == 0 or count == 0:
            return decimal(value)
        result = style["symbols"][(magnitude - 1) % count] * ((magnitude - 1) // count + 1)
    elif system == 4:
        if count == 0:
            return decimal(value)
        if magnitude == 0:
            return style["symbols"][style["weights"].index(0)] if 0 in style["weights"] else decimal(value)
        remaining = magnitude
        for weight, glyph in zip(style["weights"], style["symbols"]):
            while weight <= remaining and weight != 0:
                result += glyph
                remaining -= weight
        if remaining:
            return decimal(value)
    elif system == 5:
        if count == 0:
            return decimal(value)
        index = (value - 1) % count if value > 0 else value % count + count - 1
        result = style["symbols"][index]
    elif system == 6:
        if value <= 0 or value > count:
            return decimal(value)
        result = style["symbols"][value - 1]
    if len(result) > 60:
        return decimal(value)
    if style["pad"] is not None and len(result) < style["pad"][0]:
        result = style["pad"][1] * (style["pad"][0] - len(result)) + result
    if value < 0 and system not in (5, 6):
        negative = style["negative"] if style["negative"] is not None else ["-", ""]
        result = negative[0] + result + negative[1]
    if len(result) > 60:
        return decimal(value)
    return result


def generate_oracle(styles):
    lookup = {style["name"]: style for style in styles}
    lines = []
    for style in styles:
        for value in (4, -2):
            lines.append("{}|{}|{}".format(style["name"], value,
                representation(style, value, lookup).encode("utf-8").hex()))
        if style["range"] is not None and style["range"][1] is not None and style["system"] < 9:
            lines.append("{}|{}|{}".format(style["name"], style["range"][1] + 1,
                representation(style, style["range"][1] + 1, lookup).encode("utf-8").hex()))
        if style["system"] >= 9:
            for value in (0, 10, 11, 99, 100, 101, 1001, 6001, 10000):
                lines.append("{}|{}|{}".format(style["name"], value,
                    representation(style, value, lookup).encode("utf-8").hex()))
    for name, value in (("lower-roman", 4000), ("upper-roman", 4000), ("hebrew", 15),
            ("hebrew", 16), ("decimal-leading-zero", 0), ("decimal-leading-zero", -4),
            ("cjk-decimal", 0), ("lower-greek", 27), ("upper-latin", 27), ("disc", 32767)):
        style = next(item for item in styles if item["name"] == name)
        lines.append("{}|{}|{}".format(name, value,
            representation(style, value, lookup).encode("utf-8").hex()))
    ORACLE.parent.mkdir(parents=True, exist_ok=True)
    ORACLE.write_text("\n".join(lines) + "\n", encoding="ascii", newline="\n")
    return len(lines)


def generate():
    text = SOURCE.read_text(encoding="utf-8")
    blocks = re.findall(r"@counter-style\s+([\w-]+)\s*\{(.*?)\}", text, re.S)
    rules = {name: base(name, descriptors(body)) for name, body in blocks}
    informal_digits = [0x96F6, 0x4E00, 0x4E8C, 0x4E09, 0x56DB, 0x4E94, 0x516D, 0x4E03, 0x516B, 0x4E5D]
    simp_formal_digits = [0x96F6, 0x58F9, 0x8D30, 0x53C1, 0x8086, 0x4F0D, 0x9646, 0x67D2, 0x634C, 0x7396]
    trad_formal_digits = [0x96F6, 0x58F9, 0x8CB3, 0x53C3, 0x8086, 0x4F0D, 0x9678, 0x67D2, 0x634C, 0x7396]
    for name, system, sign, digits, markers in (
            ("simp-chinese", 9, "负", informal_digits, ["千", "百", "十", ""]),
            ("simp-chinese-formal", 10, "负", simp_formal_digits, ["仟", "佰", "拾", ""]),
            ("trad-chinese", 11, "負", informal_digits, ["千", "百", "十", ""]),
            ("trad-chinese-formal", 12, "負", trad_formal_digits, ["仟", "佰", "拾", ""])):
        rules[name] = base(name, {"range": "-9999 9999", "suffix": "'、'", "fallback": "cjk-decimal"})
        rules[name].update(system=system, negative=[sign, ""], digits=digits, markers=markers)
    for alias, target in (("japanese-informal", "japanese"),
            ("korean-hangul-formal", "korean-hangul"),
            ("korean-hanja-informal", "korean-hanja"),
            ("simp-chinese-informal", "simp-chinese"),
            ("trad-chinese-informal", "trad-chinese"), ("cjk-ideographic", "trad-chinese")):
        rules[alias] = base(alias, {"system": "extends " + target})
    styles = [resolved(name, rules) for name in SIMPLE]
    styles.sort(key=lambda style: fnv16(style["name"]))
    base_styles = [style for style in styles if style["name"] in SIMPLE[:44]]
    names = [style["name"] for style in base_styles]
    texts, text_ids = [], {}
    def intern(value):
        data = value.encode("utf-8")
        if data not in text_ids:
            text_ids[data] = len(texts)
            texts.append(data)
        return text_ids[data]
    symbols, symbol_ids, style_symbol_indices = [], {}, []
    for style in base_styles:
        style["name_id"] = names.index(style["name"])
        style["extends_id"] = names.index(style["extends"]) if style["extends"] else 0xFFFF
        style["fallback_id"] = names.index(style["fallback"]) if style["fallback"] else names.index("decimal")
        style["hash"] = fnv16(style["name"])
        style["negative_ids"] = [intern(style["negative"][0] if style["negative"] else "-"),
                                  intern(style["negative"][1] if style["negative"] else "")]
        style["prefix_id"] = intern(style["prefix"] if style["prefix"] is not None else "")
        style["suffix_id"] = intern(style["suffix"] if style["suffix"] is not None else ". ")
        style["pad_symbol_id"] = intern(style["pad"][1] if style["pad"] else "")
        if style["system"] >= 9:
            style["digit_ids"] = [intern(chr(value)) for value in style["digits"]]
            style["marker_ids"] = [intern(value) for value in style["markers"]]
        style["symbol_offset"] = len(style_symbol_indices)
        for index, value in enumerate(style["symbols"]):
            weight = style["weights"][index] if style["weights"] else 0
            key = (weight, value)
            if key not in symbol_ids:
                symbol_ids[key] = len(symbols)
                symbols.append({"weight": weight, "text": value, "text_id": intern(value)})
            style_symbol_indices.append(symbol_ids[key])
        style["symbol_count"] = len(style["symbols"])
        style["flags"] = 1
        for key, bit in FLAGS.items():
            if style[key] is not None:
                style["flags"] |= bit
    def emit_u16(name, values):
        lines.append("static const uint16_t {}[] = {{".format(name))
        for start in range(0, len(values), 24):
            lines.append("    " + ",".join("{}u".format(value) for value in values[start:start + 24]) + ",")
        lines.append("};")
    def emit_bytes(name, values):
        lines.append("static const uint8_t {}[] = {{".format(name))
        for start in range(0, len(values), 24):
            lines.append("    " + ",".join("0x{:02X}".format(value) for value in values[start:start + 24]) + ",")
        lines.append("};")
    lines = ["/* Generated from css-counter-styles-3.source; see tools/counter_style_data.py. */"]
    text_offsets, packed = [], []
    for data in texts:
        text_offsets.append(len(packed))
        packed.extend(data)
        packed.append(0)
    emit_u16("athena_detail_counter_text_offsets", text_offsets)
    emit_bytes("athena_detail_counter_text_storage", packed)
    name_offsets, name_bytes = [], bytearray()
    for name in names:
        name_offsets.append(len(name_bytes))
        name_bytes.extend(name.encode("ascii"))
        name_bytes.append(0)
    emit_u16("athena_detail_counter_name_offsets", name_offsets)
    emit_bytes("athena_detail_counter_name_storage", name_bytes)
    lines.append("static const athena_css3_counter_symbol_t athena_detail_counter_symbols[] = {")
    for start in range(0, len(symbols), 4):
        lines.append("    " + ",".join("{{{}u, {}u, {{0u, 0u}}}}".format(
            item["weight"], item["text_id"]) for item in symbols[start:start + 4]) + ",")
    lines.append("};")
    emit_u16("athena_detail_counter_style_symbol_indices", style_symbol_indices)
    lines.append("static const athena_css3_counter_style_t athena_detail_counter_styles[] = {")
    for style in base_styles:
        low = style["range"][0] if style["range"] else -32768
        high = style["range"][1] if style["range"] and style["range"][1] is not None else 32767
        pad = style["pad"][0] if style["pad"] else 0
        values = ("{}u".format(style["name_id"]), "65535u", "{}u".format(style["extends_id"]),
            "{}u".format(style["symbol_offset"]), "{}u".format(style["symbol_count"]),
            "{}u".format(style["negative_ids"][0]), "{}u".format(style["negative_ids"][1]),
            "{}u".format(style["prefix_id"]), "{}u".format(style["suffix_id"]), low, high,
            "{}u".format(pad), "{}u".format(style["pad_symbol_id"]),
            "{}u".format(style["fallback_id"]), "{}u".format(style["system"]),
            "{}u".format(style["flags"]), "0x{:04X}u".format(style["hash"]))
        lines.append("    {" + ", ".join(str(value) for value in values) + "},")
    lines.append("};")
    OUT.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    extra = [dict(style) for style in styles if style["system"] >= 9 or style["name"] in (
        "japanese", "japanese-formal", "japanese-informal", "korean-hangul",
        "korean-hangul-formal", "korean-hanja", "korean-hanja-formal", "korean-hanja-informal")]
    extra.sort(key=lambda style: fnv16(style["name"]))
    extra_names = [style["name"] for style in extra]
    main_names = {name: index for index, name in enumerate(sorted(SIMPLE[:44], key=fnv16))}
    texts, text_ids = [], {}
    def extra_intern(value):
        data = value.encode("utf-8")
        if data not in text_ids:
            text_ids[data] = len(texts)
            texts.append(data)
        return text_ids[data]
    symbols, symbol_ids, style_symbol_indices = [], {}, []
    for style in extra:
        style["name_id"] = 0x4000 + extra_names.index(style["name"])
        style["hash"] = fnv16(style["name"])
        if style["extends"] is not None:
            style["extends_id"] = 0x4000 + extra_names.index(style["extends"]) \
                if style["extends"] in extra_names else main_names[style["extends"]]
        else:
            style["extends_id"] = 0xFFFF
        if style["fallback"] is not None:
            style["fallback_id"] = 0x4000 + extra_names.index(style["fallback"]) \
                if style["fallback"] in extra_names else main_names[style["fallback"]]
        else:
            style["fallback_id"] = main_names["decimal"]
        style["negative_ids"] = [extra_intern(style["negative"][0] if style["negative"] else "-"),
                                  extra_intern(style["negative"][1] if style["negative"] else "")]
        style["prefix_id"] = extra_intern(style["prefix"] if style["prefix"] is not None else "")
        style["suffix_id"] = extra_intern(style["suffix"] if style["suffix"] is not None else ". ")
        style["pad_symbol_id"] = extra_intern(style["pad"][1] if style["pad"] else "")
        if style["system"] >= 9:
            style["digit_ids"] = [extra_intern(chr(value)) for value in style["digits"]]
            style["marker_ids"] = [extra_intern(value) for value in style["markers"]]
        style["symbol_offset"] = len(style_symbol_indices)
        for index, value in enumerate(style["symbols"]):
            weight = style["weights"][index] if style["weights"] else 0
            key = (weight, value)
            if key not in symbol_ids:
                symbol_ids[key] = len(symbols)
                symbols.append({"weight": weight, "text": value, "text_id": extra_intern(value)})
            style_symbol_indices.append(symbol_ids[key])
        style["symbol_count"] = len(style["symbols"])
        style["flags"] = 1
        for key, bit in FLAGS.items():
            if style[key] is not None:
                style["flags"] |= bit
    lines = ["/* Generated complex counter styles; see tools/counter_style_data.py. */"]
    text_offsets, packed = [], []
    for data in texts:
        text_offsets.append(len(packed))
        packed.extend(data)
        packed.append(0)
    emit_u16("athena_detail_counter_extra_text_offsets", text_offsets)
    emit_bytes("athena_detail_counter_extra_text_storage", packed)
    name_offsets, name_bytes = [], bytearray()
    for name in extra_names:
        name_offsets.append(len(name_bytes))
        name_bytes.extend(name.encode("ascii"))
        name_bytes.append(0)
    emit_u16("athena_detail_counter_extra_name_offsets", name_offsets)
    emit_bytes("athena_detail_counter_extra_name_storage", name_bytes)
    lines.append("static const athena_css3_counter_symbol_t athena_detail_counter_extra_symbols[] = {")
    for start in range(0, len(symbols), 4):
        lines.append("    " + ",".join("{{{}u, {}u, {{0u, 0u}}}}".format(
            item["weight"], item["text_id"]) for item in symbols[start:start + 4]) + ",")
    lines.append("};")
    emit_u16("athena_detail_counter_extra_symbol_indices", style_symbol_indices)
    lines.append("static const uint16_t athena_detail_counter_chinese_digits[4][10] = {")
    for system in (9, 10, 11, 12):
        style = next(item for item in extra if item["system"] == system)
        lines.append("    {" + ",".join("{}u".format(value) for value in style["digit_ids"]) + "},")
    lines.append("};")
    lines.append("static const uint16_t athena_detail_counter_chinese_markers[4][4] = {")
    for system in (9, 10, 11, 12):
        style = next(item for item in extra if item["system"] == system)
        lines.append("    {" + ",".join("{}u".format(value) for value in style["marker_ids"]) + "},")
    lines.append("};")
    lines.append("static const athena_css3_counter_style_t athena_detail_counter_extra_styles[] = {")
    for style in extra:
        low = style["range"][0] if style["range"] else -32768
        high = style["range"][1] if style["range"] and style["range"][1] is not None else 32767
        pad = style["pad"][0] if style["pad"] else 0
        values = ("{}u".format(style["name_id"]), "65535u", "{}u".format(style["extends_id"]),
            "{}u".format(style["symbol_offset"]), "{}u".format(style["symbol_count"]),
            "{}u".format(style["negative_ids"][0]), "{}u".format(style["negative_ids"][1]),
            "{}u".format(style["prefix_id"]), "{}u".format(style["suffix_id"]), low, high,
            "{}u".format(pad), "{}u".format(style["pad_symbol_id"]),
            "{}u".format(style["fallback_id"]), "{}u".format(style["system"]),
            "{}u".format(style["flags"]), "0x{:04X}u".format(style["hash"]))
        lines.append("    {" + ", ".join(str(value) for value in values) + "},")
    lines.append("};")
    EXTRA_OUT.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    public = [{"name": style["name"], "system": style["system"], "range": style["range"],
               "negative": style["negative"], "prefix": style["prefix"], "suffix": style["suffix"],
               "fallback": style["fallback"], "pad": style["pad"], "extends": style["extends"],
               "symbols": style["symbols"], "weights": style["weights"]} for style in styles]
    JSON_OUT.write_text(json.dumps({"revision": "fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a",
        "supported": len(public), "pending_complex": 0, "optional_extended_range": False, "styles": public}, ensure_ascii=False,
        indent=2, sort_keys=True) + "\n", encoding="utf-8", newline="\n")
    oracle_count = generate_oracle(styles)
    header = HEADER.read_text(encoding="utf-8")
    begin = header.index("/* Generated from css-counter-styles-3.source; see tools/counter_style_data.py. */")
    end = header.index("#define ATHENA_DETAIL_COUNTER_STYLE_COUNT", begin)
    generated = OUT.read_text(encoding="utf-8") + EXTRA_OUT.read_text(encoding="utf-8")
    HEADER.write_text(header[:begin] + generated + header[end:], encoding="utf-8", newline="\n")
    print("counter styles: {} algorithmic, {} symbols, {} text bytes, {} oracle cases".format(
        len(styles), len(symbols), sum(len(data) + 1 for data in texts), oracle_count))


if __name__ == "__main__":
    generate()
