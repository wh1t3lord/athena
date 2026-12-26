# 001167 — External Boost.JSON adapter

## What is tested

This case verifies the external Boost.JSON adapter's conditional activation, resource ownership, runtime behavior, and explicit physical opt-out.

## Expected behavior

- Default Athena declarations need no Boost headers and do not advertise `ATHENA_FEATURE_JSON_EXTERNAL_BOOST`.
- Including `boost/json/stream_parser.hpp` and `boost/json/src.hpp` before `athena.h` enables `athena::json::external::stream_parser` and feature 40 when `ATHENA_JSON_EXTERNAL_BOOST_ENABLED=1`.
- `boost::json::storage_ptr` and `boost::json::value` preserve their native Boost ownership model. The adapter does not convert them into Athena's immutable value storage.
- `reset`, chunked `write_some`, `write`, `finish`, `done`, `release`, parse options, extra-data handling, and runtime `enable(false)` behave consistently with the embedded streaming API and pinned Boost implementation.
- Defining `ATHENA_JSON_EXTERNAL_BOOST_ENABLED=0` removes the adapter and feature 40 even when Boost headers are already present.

The adapter exposes `source_revision()` and `source_url()` for the pinned Boost.JSON revision. Allocation behavior is delegated to the supplied Boost resource. Boost headers and their dependencies are required only for this explicit adapter integration, not for default Athena core.

## Pass criteria

The default C99 target, external smoke executable, and explicit opt-out executable all return zero. The external runs verify resource ownership and complete chunk/reset/error flows without requiring Boost in normal CTest builds.

## Run

```sh
cmake --build build/vs22 --config Debug --target athena_json_external_default_smoke
wsl.exe -e bash -lc 'cd /mnt/d/prj/cpp/athena && python3 tools/check_json_oracle.py'
```

The oracle script checks every dependency's exact commit, builds the normal differential suite plus the external smoke/opt-out executables, and runs all three. Build-only dependency sources stay under `build/` and are never included by default Athena consumers.
