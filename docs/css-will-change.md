# CSS Will Change Level 1 implementation notes

## Scope

Athena parses `will-change: auto` and up to four comma-separated custom identifiers/property names. Known names receive compact flags for `transform`, `opacity`, `scroll-position`, and `contents`; `transform` and `opacity` also carry the required stacking-context flag. `initial`, `inherit`, and `unset` follow the non-inherited initial-auto model.

A summary is published only after the entire list validates. `auto` mixed with another property, CSS-wide keywords inside a list, unknown grammar, and lists longer than four entries are ignored without partial records. Property tokens are interned before canonical string remapping.

This stage implements computed hints. It does not claim `var()` substitution, compositor layer construction, all stacking/containing-block effects, or complete [Will Change 1](https://www.w3.org/TR/css-will-change-1/).

## Binary and API model

Default-on feature 119 and `ATHENA_WILLCHANGE1_ENABLED` use the extension bitmap independently of other CSS modules. A manifest enables it with `willchange1` under `css-profile css3`.

Optional section 161 stores 12-byte `athena_will_change_t` summaries ordered by node: declaration, first-property range, count, and flags. Section 162 stores 4-byte `athena_will_change_property_t` name records. `athena_will_change_at()`, binary `athena_will_change()`, and `athena_will_change_property_at()` expose validated lookups. Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`.

Runtime lookup performs no layer creation, cache allocation, CSS parsing, DOM rebuild, or relayout. Existing paint batches remain unchanged when hints do not alter document styling.

## Executable evidence

Case `001308_css3_will_change` has ten summary records and ten property-name records. Brave **159.1.101.68**, 640×480, DPR 1 confirms all computed strings. Nine visible solid commands/batches/draw calls have identical geometry regardless of hints, and reference/D3D11 pixels match Brave with **0 differing pixels / 307,200**.

Runtime/compile switches and malformed records are tested. Invalid lists produce no records; repeated, reversed-source-order, and CRLF bakes are byte-identical.

Run:

```bat
py -3 tools/willchange_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_willchange_smoke.exe --disabled-smoke build/vs26/Debug/athena_willchange_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_willchange_d3d11_smoke.exe --check
```

Refresh the browser oracle after reviewing an input or environment change:

```bat
py -3 tools/willchange_capture.py --browser "C:/Program Files/BraveSoftware/Brave-Browser/Application/brave.exe"
```
