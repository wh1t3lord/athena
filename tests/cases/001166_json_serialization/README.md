# 001166 — Streaming JSON serialization

## What is tested

Case `001166_json_serialization` verifies `athena::json::serializer` with one-byte output reads.

## Expected behavior

- Exact Boost-compatible scientific doubles: `0e+00`, `-0e+00`, `1e+00`, `1e-01`, `5e-324`, and maximum finite values.
- Shortest round-trip conversion using bounded exact rational arithmetic and 1–17 digit candidates, without `snprintf`, locale state, or dynamic temporary strings.
- Signed and unsigned integer limits, duplicate-key filtering, container order, string escapes, raw string reset, `Infinity`, `NaN`, and the default non-finite representations.
- Inline depth limits, caller-provided serializer scratch for 40 nested arrays, and output reads as small as one byte.

The serializer never builds a whole-document temporary string. Container state uses inline frames or caller scratch; number formatting uses a fixed 64-byte pending buffer. Text runs are copied directly from the document. `Infinity` and `NaN` are controlled independently by `serialize_options::allow_infinity_and_nan`.

## Pass criteria

Both targets return zero and preserve memory-resource balance after all views and serializers are destroyed.

## Run

```sh
cmake --build build/vs22 --config Debug --target athena_json_serialize_smoke athena_json_serialize_cpp20_smoke
ctest --test-dir build/vs22 -C Debug -R "athena_json_serialize" --output-on-failure
```
