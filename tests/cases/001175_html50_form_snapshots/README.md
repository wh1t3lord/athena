# 001175 — HTML 5.0 caller-owned form snapshots

## What is tested

This case exercises `athena_html50_form_encode_snapshot` with sorted caller-owned records. It covers `VALUE`, `CHECKEDNESS`, and `SELECTEDNESS` bit flags, combined value/state overrides, binary lookup, radio-group selection, single/multiple option behavior, textarea CRLF, and activated submitter values.

Negative checks cover unsorted and duplicate node IDs, wrong owners, invalid flags and states, null value pointers, malformed form descriptors, file-value overrides, keygen/object controls, bounded output, runtime disable, and physical feature removal.

The normative reference is [W3C HTML 5.0 constructing the form data set](https://www.w3.org/TR/2014/REC-html5-20141028/#constructing-the-form-data-set). The browser oracle is **Brave Browser 159.1.101.68 (Chromium 159)** at 640×480 and DPR 1. Three independent DOM scenarios produce real GET queries matching Athena with **zero unexpected differences**. Canonical DOM has zero differences after restoring browser properties and form attributes.

## Inputs

- [`snapshots.html`](input/snapshots.html) contains text, checkboxes, radios, single/multiple selects, textarea, submitter, and separate file/keygen/object/other-owner forms.
- [`snapshots.athbake`](input/snapshots.athbake) selects HTML 5.0/CSS3.
- [`browser-snapshots.json`](golden/browser-snapshots.json) stores actual Runtime, requestSubmit, and Network metadata.
- [`snapshot-summary.json`](golden/snapshot-summary.json) is generated from four actual C99 request records.
- [`dom-summary.json`](golden/dom-summary.json) records one canonical DOM comparison with zero differences.

The package is **6,272 bytes**, FNV-1a **`0xBCF341D7`**, with 23 sections, one document, two sources, and exactly two sequential reads. Repeated, reversed-manifest, and CRLF builds are byte-identical.

## Expected behavior

The initial no-submitter body has seven fields:

```text
text=initial&check=yes&radio=a&single=a&multiple=a&multiple=c&area=initial
```

The changed activated GET target is:

```text
snapshot?text=changed&uncheck=yes&radio=B&single=B2&multiple=B2&area=line1%0D%0Aline2&go=activated
```

The all-off body is `text=&single=a&area=` with three fields. Chromium selects the first enabled option in the single select even after all option `selected` properties are set to false. A repeated initial request is byte-identical to the original, proving that snapshots do not mutate or retain document state.

Unsorted/duplicate records and invalid record shapes return `INVALID_ARGUMENT`. File values, keygen values, and object/plugin values return `UNSUPPORTED_FEATURE`. Small output returns `OUT_OF_MEMORY`; runtime disable returns `UNSUPPORTED_FEATURE`; physical removal returns `NOT_COMPILED`.

## Pass criteria

- C99, C++11, and C++20 consumers validate every override, negative status, repeated initial state, and two-read loading. The disabled consumer checks physical removal.
- `tools/html50_snapshot_evidence.py --smoke <consumer>` compares actual Athena payloads and field counts with three real browser submissions.
- `tools/html50_dom.py` reports one DOM document with zero differences.
- `tools/html50_snapshot_evidence.py --check` reproduces `snapshot-summary.json`, `snapshots-v1.json`, and `snapshots-manifest.txt` with zero changed files.
- Repeated, reversed-manifest, and CRLF builds match the committed package. Registry and manifest guards pass.

## Run

From the repository root with a configured `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug \
  --target athena_bake athena_html50_snapshot_smoke \
  athena_html50_snapshot_cpp11_smoke athena_html50_snapshot_cpp20_smoke \
  athena_html50_snapshot_disabled_smoke athena_html50_snapshot_bake_smoke

build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001175_html50_form_snapshots/input/snapshots.athbake \
  --output build/html50-snapshot-work/snapshots.athb \
  --paint --viewport 640x480 --font-size 16

build/dev-zoom/Debug/athena_html50_snapshot_smoke.exe \
  tests/cases/001175_html50_form_snapshots/golden/snapshots-v1.athb

build/dev-zoom/Debug/athena_html50_snapshot_bake_smoke.exe \
  build/dev-zoom/Debug/athena_bake.exe \
  tests/cases/001175_html50_form_snapshots/input \
  tests/cases/001175_html50_form_snapshots/golden/snapshots-v1.athb \
  build/html50-snapshot-bake-work

py -3 tools/html50_snapshot_evidence.py \
  --smoke build/dev-zoom/Debug/athena_html50_snapshot_smoke.exe
py -3 tools/html50_snapshot_evidence.py --check
py -3 tools/html50_dom.py \
  --pair tests/cases/001175_html50_form_snapshots/golden/browser-snapshots.json:tests/cases/001175_html50_form_snapshots/golden/snapshots-v1.athb
py -3 tools/generate_feature_registry.py --check
py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. Refresh browser metadata with `tools/capture_brave.py --dom --snapshot-forms`, then regenerate the DOM summary and request evidence. General DOM mutations and dirty constraint validation belong to stage 4.10; control-rendering parity remains separate.
