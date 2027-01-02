# CSS Custom Properties Level 1 implementation notes

## Scope

Athena implements bounded custom-property cascade and whole-value `var()` substitution for `color`, `background-color`, `width`, and `height`. Custom names are case-sensitive and inherit independently of ordinary properties. Local declarations participate in the existing origin/importance/specificity/order cascade before any consumer is evaluated.

Supported behavior includes `initial`, `inherit`, `unset`, inline declarations, direct and nested references, fallback expressions, empty fallbacks, missing-name invalidity, and dependency-cycle invalidity. A failed inherited property becomes `unset` and inherits; a failed non-inherited property receives its initial value. `all` does not participate in custom-property assignment.

This stage does not claim token-stream interpolation inside a larger value, arbitrary property substitution, custom-property animation, or complete [CSS Variables 1](https://www.w3.org/TR/css-variables-1/).

## Binary and API model

Default-on feature 117 and `ATHENA_VARIABLES1_ENABLED` use the extension bitmap independently of other CSS modules. A manifest enables the feature with `variables1` under `css-profile css3`.

Optional section 158 stores 12-byte `athena_variable_t` records ordered by node and name string ID. Each record identifies the winning declaration and computed custom value, with inherited/invalid/cycle flags. Section 159 stores 12-byte `athena_variable_use_t` records with the original consumer declaration, property name, resolved value, and resolution flags.

`athena_variable_parse()` parses one complete `var()` expression, including balanced nested fallback and quoted parentheses, without allocation. `athena_variable_at()`, `athena_variable()`, and `athena_variable_use_at()` expose validated binary lookups. Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`.

The baker interns fallback tokens before canonical string remapping. It computes all custom slots into a temporary four-record array before publishing them, so both sides of a dependency cycle become invalid together. A maximum of four distinct custom properties per element and eight followed references bounds work and memory. Runtime lookup performs no substitution, parsing, allocation, DOM rebuild, or layout.

## Executable evidence

Case `001306_css3_variables` has 15 elements, 29 computed custom records, 17 resolved uses, and 14 visible solid commands/batches/draw calls. It covers direct/inherited/inline values, `!important`, case-sensitive names, nested and missing fallbacks, cycles, invalid inherited foreground color, and variable dimensions.

Brave **159.1.101.68** supplies computed custom values, colors, and dimensions at 640×480/DPR 1. Reference RGBA and D3D11 match its PNG with **0 differing pixels / 307,200**. Repeated, reversed-source-order, and CRLF bakes are byte-identical. Invalid profile, duplicate feature, and per-node overflow manifests are rejected.

Run:

```bat
py -3 tools/variables1_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_variables_smoke.exe --disabled-smoke build/vs26/Debug/athena_variables_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_variables_d3d11_smoke.exe --check
```

Refresh the browser oracle after reviewing an input or environment change:

```bat
py -3 tools/variables1_capture.py --browser "C:/Program Files/BraveSoftware/Brave-Browser/Application/brave.exe"
```
