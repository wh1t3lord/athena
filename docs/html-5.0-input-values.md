# HTML 5.0 advanced input values

## Scope

The shared C99 `athena_html50_form_encode` path implements bounded W3C HTML 5.0 value sanitization for `date`, `time`, `number`, `range`, and `color`. Legacy `datetime` and the HTML 5.1 `month`, `week`, and `datetime-local` states use the HTML 5.0 unknown-type text fallback, with separate evidence for their profile differences. The implementation uses the existing semantic image, runtime feature configuration, and caller output. No heap allocation, recursion, locale-sensitive conversion, DOM mutation, network operation, or scripting is performed. Constraint validation and control-rendering conformance are separate stages.

## Temporal and number grammar

- Year/month/date parsing accepts four or more digits with a nonzero year and validates Gregorian month/day/leap-year rules. ISO week validation computes whether the year has 52 or 53 weeks using January 1 and leap-year lookup.
- Time validates 00–23 hours, 00–59 minutes/seconds, and one-to-three-digit fractional seconds. HTML 5.1 month/week/datetime-local controls instead use the HTML 5.0 unknown-type text fallback and preserve source spelling.
- Legacy `datetime` uses the HTML 5.0 unknown-type text fallback: offsets, invalid dates, spaces, and source spelling are preserved instead of being converted to UTC.
- Number accepts the W3C sign/digits/fraction/exponent grammar and maps invalid values to empty. No floating-point representation is needed for this submission path.

All parsers are iterative and use compact records. Normalized temporal values use a 64-byte stack buffer. larger intermediate conversions return `UNSUPPORTED_FEATURE`.

## Exact range arithmetic

Range values use signed scaled decimal records rather than binary floating-point formatting:

- missing/invalid values use the specified midpoint or minimum for reversed bounds;
- underflow/overflow clamps to minimum/maximum;
- `step=any` preserves the valid input value;
- other steps use the minimum as step base and round to the nearest step, with exact ties toward positive infinity;
- decimal output is emitted from the scaled integer without a locale or a double-to-string routine.

The arithmetic retains at most nine fractional digits and coefficient magnitude `2,147,483,647`; midpoint uses one additional decimal digit. Intermediate overflow returns `UNSUPPORTED_FEATURE`. This bounded profile does not claim unbounded decimal arithmetic.

Color accepts `#RRGGBB`, emits lowercase, and maps missing/invalid values to `#000000`. In particular, named `red` is not a W3C simple color and maps to black.

## Executable and browser evidence

Case [`001171_html50_input_values`](../tests/cases/001171_html50_input_values/README.md) contains 41 fields. Its package is **9,856 bytes**, FNV-1a **`0xE10D068E`**, with 23 sections and two sources. C99, C++11, and C++20 consumers compare the exact target/body and field count. Repeated, reversed-manifest, and CRLF builds are byte-identical, and matched loading uses two reads.

The pinned browser is **Brave Browser 159.1.101.68 (Chromium 159)** at 640×480 and DPR 1. Evidence includes actual controls, `FormData`, one real GET URL, and canonical DOM with zero differences. There are **33 exact matches** and eight explicitly documented deltas:

- `range_step=50`, retained by Chromium but rounded to `60` by the W3C positive-infinity tie rule;
- `range_zero_exponent=0e999`, canonicalized to `0` by Chromium but preserved as a valid source representation by the W3C path without applying the intermediate exponent limit to zero;
- `month_invalid=2026-13`, `week_invalid_53=2021-W53`, and `week_zero=2020-W00`, removed by HTML 5.1 sanitization but preserved by the HTML 5.0 text fallback;
- `local_space`, normalized by HTML 5.1 to `T` and a shorter fraction but preserved with a space and `.500` by the HTML 5.0 text fallback;
- `local_zero_seconds`, shortened by HTML 5.1 but preserved with `:00.000` by the HTML 5.0 text fallback;

The HTML 5.1 behavior referenced by these deltas is implemented and verified separately in [`html-5.1-temporal.md`](html-5.1-temporal.md) and case `001181_html51_temporal`; this document still describes the HTML 5.0 fallback.
- named `red`, converted to `#ff0000` by Chromium but to `#000000` by the W3C simple-color sanitizer.

The generator rejects every unexpected ninth difference. Full form validation, unbounded arithmetic, and browser pixel parity are not claimed. The earlier `001170_html50_forms` case also checks nine valid advanced reference fields. `tools/html50_values_evidence.py --check` reproduces all machine-readable evidence.
