# HTML 5.0 advanced input values

## Scope

The shared C99 `athena_html50_form_encode` path implements bounded W3C HTML 5.0 value sanitization for legacy global `datetime`, `date`, `month`, `week`, `time`, `datetime-local`, `number`, `range`, and `color`. It uses the existing semantic image, runtime feature configuration, and caller output. No heap allocation, recursion, locale-sensitive conversion, DOM mutation, network operation, or scripting is performed. Constraint validation and control-rendering conformance are separate stages.

## Temporal and number grammar

- Year/month/date parsing accepts four or more digits with a nonzero year and validates Gregorian month/day/leap-year rules. ISO week validation computes whether the year has 52 or 53 weeks using January 1 and leap-year lookup.
- Time validates 00–23 hours, 00–59 minutes/seconds, and one-to-three-digit fractional seconds. Local date/time uses `T`, omits zero seconds, and trims fractional trailing zeros; ordinary `time` preserves valid source spelling.
- Global date/time accepts `Z` or signed hour/minute offsets, converts to UTC, handles day/month/year rollover, and emits shortest forced-UTC time. A conversion before year 1 yields the empty value.
- Number accepts the W3C sign/digits/fraction/exponent grammar and maps invalid values to empty. No floating-point representation is needed for this submission path.

All parsers are iterative and use compact records. Normalized temporal values use a 64-byte stack buffer. Cross-year UTC conversion supports up to nine year digits; larger intermediate conversions return `UNSUPPORTED_FEATURE`.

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

The pinned browser is **Brave Browser 159.1.101.68 (Chromium 159)** at 640×480 and DPR 1. Evidence includes actual controls, `FormData`, one real GET URL, and canonical DOM with zero differences. There are **34 exact matches** and seven explicitly documented deltas:

- four legacy `datetime` fields, which Chromium treats as text without W3C UTC/invalid-date processing;
- `range_step=50`, retained by Chromium but rounded to `60` by the W3C positive-infinity tie rule;
- `range_zero_exponent=0e999`, canonicalized to `0` by Chromium but preserved as a valid source representation by the W3C path without applying the intermediate exponent limit to zero;
- named `red`, converted to `#ff0000` by Chromium but to `#000000` by the W3C simple-color sanitizer.

The generator rejects every unexpected eighth difference. Full form validation, unbounded arithmetic, and browser pixel parity are not claimed. The earlier `001170_html50_forms` case also checks nine valid advanced reference fields. `tools/html50_values_evidence.py --check` reproduces all machine-readable evidence.
