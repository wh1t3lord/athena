# HTML 5.3 object removal and international email

## Scope and evidence

Stage 4.9 implements an HTML 5.3 delta slice from the pinned [W3C HTML 5.3 Working Draft, 4 October 2018](https://www.w3.org/TR/2018/WD-html53-20181004/). The relevant changes deprecate `object` from forms, remove `applet`, and permit internationalized email domains. Case `001183_html53_delta` verifies **11 controls and nine invalid states** against **Brave Browser 159.1.101.68 / Chromium 159** at 640×480, DPR 1.

The real browser capture confirms:

- `object.form` remains the form, but `FormData` and GET contain no object field;
- `applet` remains metadata without plugin execution or submission fields;
- non-ASCII local parts produce `typeMismatch`;
- a valid Unicode domain is accepted and converted with IDNA/punycode, including `User@пример.рф` → `User@xn--e1afmkfd.xn--p1ai`;
- multiple-email tokens, malformed addresses, Unicode whitespace/control, and exact UTF-8 GET encoding all match.

This is not a complete HTML 5.3 conformance claim. Plugin execution, JavaScript modules, CSP behavior, and browser pixel parity are outside scope.

## Feature and form behavior

`ATHENA_HTML53_ENABLED` defaults to **1**. The opt-in `html53-delta` manifest directive registers optional feature **47** together with required features 42, 45, and 46 in profile 10 packages. Keeping the directive opt-in preserves byte-identical legacy packages. `ATHENA_HTML53_ENABLED=0` physically removes the IDNA delta and returns `NOT_COMPILED`; runtime disable returns `UNSUPPORTED_FEATURE`.

`object` is excluded from associated-control iteration and form encoding in HTML 5.3. `applet` produces no plugin work or submission fields. Existing HTML5.0/5.1/5.2 behavior and binary layouts are unchanged.

## Bounded IDNA and validation

Non-ASCII local parts are rejected to match the actual Chromium behavior. Valid Unicode domains are converted label by label using RFC 3492 punycode:

- at most 64 codepoints per label;
- 256-byte stack output storage with explicit `UNSUPPORTED_FEATURE` on overflow;
- UTF-8 decoding with whitespace/control rejection and a 63-byte domain-label limit;
- no heap allocation, global table, IDNA dependency, or unbounded cache.

Invalid Unicode-local values preserve their source spelling and `typeMismatch`; they are not silently converted. Multiple-email values are processed token by token. GET output uses exact UTF-8 percent encoding.

## Reproduction

```sh
py -3 tools/html53_delta_evidence.py --check
build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001183_html53_delta/input/delta.athbake \
  --output tests/cases/001183_html53_delta/golden/delta-v1.athb \
  --paint --viewport 640x480 --font-size 16
ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html53_delta_"
```

The committed browser capture comes from `tools/capture_brave.py --dom --forms --forms-submit`; `dom-summary.json` is produced by `tools/html50_dom.py`. Hosted tests use that capture and require no browser installation.
