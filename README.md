<div align="center">

# ATHENA

**Single-header UI infrastructure for linear data, constrained memory, and offline rendering.**

C99 API · C++11 implementation · C++20 integration · no external dependencies in core

[![CI](https://github.com/wh1t3lord/athena/actions/workflows/ci.yml/badge.svg)](https://github.com/wh1t3lord/athena/actions/workflows/ci.yml)
![C99](https://img.shields.io/badge/C-99-00599C?logo=c&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-11%20%2F%2020-00599C?logo=cplusplus&logoColor=white)
![MSVC](https://img.shields.io/badge/MSVC-2013--2026-68217A?logo=visualstudio&logoColor=white)
![WSL](https://img.shields.io/badge/WSL-GCC%20%7C%20Clang-F05032?logo=linux&logoColor=white)
[![License](https://img.shields.io/badge/license-Apache%202.0-3DA639)](LICENSE)

</div>

---

## Overview

Athena is designed as a data-oriented UI library: linear DOM, layout, and paint structures, compact indices, bounded memory pools, precomputed binary packages, and batching for multiple graphics backends.

**Infrastructure stage 0 and the complete memory/streaming stage are complete.** They provide the working single-header foundation, language interoperability, a versioned binary header, bounded memory resources and containers, a generation-checked offset allocator, adaptive memory policy, bounded CPU streaming and a GPU fence-lifecycle model, native Visual Studio solutions, C++20 applications, manifests, and CI.

> HTML and CSS parsing, DOM, the baker, layout, and graphics rendering belong to the next stages in [`TASKS.md`](TASKS.md). Full HTML/CSS support is not claimed yet.

### What works today

| Area | Current implementation |
| --- | --- |
| Single header | `athena.h`, `ATHENA_IMPLEMENTATION`, no `athena.cpp` |
| Memory and containers | Fixed/monotonic/pool resources, 16-bit vectors, aligned inline storage, spans, stable chunks, opt-in counters, offset allocation, adaptive policy, bounded CPU streaming, and a GPU fence-lifecycle model |
| Languages | C99 declarations, C++11 implementation, C++20 consumers |
| Unicode | UTF-8 views and validation, `char8_t`, `std::u8string` |
| Binary contract | 64-byte header, format/ABI/directory versions, 24-byte section records, two-read loading, and direct section views |
| Visual Studio | Ready-to-open solutions for VS2013–VS2026 and offline regeneration |
| Applications | `athena_conformance`, `athena_stress`, `athena_profiler` |
| Tests | 24 numbered cases with dedicated README files |
| Standards inventory | HTML/XHTML, 66 CSS records, 36/36 Level 3 modules, RML/RCSS |
| CI | Windows, Linux, macOS; Debug/Release; hosted and legacy workflows |

## Quick start

### 1. Add the implementation

In exactly one `.cpp` file:

```cpp
#define ATHENA_IMPLEMENTATION
#include "athena.h"
```

In every other file:

```cpp
#include "athena.h"
```

The core does not require FreeType, Boost, ANTLR, or any other package.

### 2. Use the C99 API

```c
#include "athena.h"

#include <stdio.h>

int main(void)
{
    const athena_version_t version = athena_get_version();
    printf("Athena %u.%u.%u\n",
           (unsigned)version.major,
           (unsigned)version.minor,
           (unsigned)version.patch);
    return 0;
}
```

A C99 consumer can link against the implementation compiled as C++11.

### 3. Use C++20 and `char8_t`

```cpp
#include "athena.h"

#include <string>

int main()
{
    const std::u8string text = u8"Hello, Athena \U0001F600";
    const athena_text_view_t view = athena::make_text_view(
        text.data(), static_cast<uint32_t>(text.size()));

    return athena_text_view_is_valid_utf8(view) ? 0 : 1;
}
```

The C ABI carries only UTF-8 bytes and an explicit size. `char8_t` and STL types stay outside the ABI. For C99 and MSVC v120, non-ASCII data is passed through UTF-8 byte arrays or resources.

### Optional offset allocator

Enable `ATHENA_OFFSET_ALLOCATOR_ENABLED=1` consistently in the implementation and consumer translation units. The allocator owns only its metadata, allocated once from the selected resource; the addressed byte range can belong to a CPU buffer, GPU heap, or another owner.

```cpp
athena::system_memory_resource memory;
athena::offset_allocator offsets(memory);
if (offsets.init(4096u, 64u) == ATHENA_STATUS_SUCCESS)
{
    athena::offset_allocation range;
    if (offsets.allocate(256u, range) == ATHENA_STATUS_SUCCESS)
    {
        offsets.free(range);
    }
    offsets.release();
}
```

Regular bin lookup is O(1). Fragmented sizes use a metadata-bounded fitting-bin fallback with an explicit size check, avoiding undersized allocations.

### Adaptive streaming policy

The C99 policy is caller-owned and allocation-free. It tracks occupancy through `frame` calls and returns resident, growth, stream, or rejection decisions without growing a pool behind the caller's back.

```c
athena_streaming_config_t config = athena_streaming_config_create();
athena_streaming_policy_t policy;
athena_stream_decision_t decision;
athena_streaming_policy_init(&policy, &config, ATHENA_STREAM_DOMAIN_CPU);
athena_streaming_policy_set_runtime(&policy, ATHENA_STREAM_RUNTIME_CPU);
athena_streaming_policy_frame(&policy, 48u, 16u);
athena_streaming_policy_admit(&policy, 256u,
    ATHENA_STREAM_HINT_SEQUENTIAL, &decision);
```

Enable `ATHENA_STREAMING_POLICY_ENABLED` and the required CPU/GPU streaming macros in the implementation translation unit. Runtime streaming remains independently opt-in.

## Ready-to-use Visual Studio solutions

Open the required `athena.sln` directly. No CMake configuration is needed.

| IDE | Toolset | Solution | Projects |
| --- | --- | --- | --- |
| VS2013 | v120 | [`ide/vs/vs13/athena.sln`](ide/vs/vs13/athena.sln) | 22 core |
| VS2017 | v141 | [`ide/vs/vs17/athena.sln`](ide/vs/vs17/athena.sln) | 22 core |
| VS2019 | v142 | [`ide/vs/vs19/athena.sln`](ide/vs/vs19/athena.sln) | 28 core + apps |
| VS2022 | v143 | [`ide/vs/vs22/athena.sln`](ide/vs/vs22/athena.sln) | 28 core + apps |
| VS2026 | v145 | [`ide/vs/vs26/athena.sln`](ide/vs/vs26/athena.sln) | 28 core + apps |

All projects use relative paths. Build output is written only to `build/ide/<version>`.

### Offline workflow

```bat
rem Generate build-tree solutions for every IDE
ide\vs\generate_all.bat

rem Regenerate committed .sln/.vcxproj files
ide\vs\generate_committed.bat

rem Rebuild and run applications for every toolchain
ide\vs\verify_all.bat
```

For a custom VS2013 installation path:

```bat
set ATHENA_VS13_ROOT=D:\Program Files (x86)\Microsoft Visual Studio 12.0
```

See [`ide/vs/README.md`](ide/vs/README.md) for per-IDE commands.

## CMake builds

Two independent options are available:

```text
ATHENA_BUILD_TESTS         ON/OFF, default ON
ATHENA_BUILD_APPLICATIONS  ON/OFF, default ON
ATHENA_ENABLE_SANITIZERS   ON/OFF, default OFF; GCC/Clang ASan+UBSan
```

<details>
<summary><strong>VS2022 / VS2019 / VS2026</strong></summary>

```bat
cmake -S . -B build/vs22 -G "Visual Studio 17 2022" -A x64
cmake --build build/vs22 --config Debug --parallel 2
ctest --test-dir build/vs22 -C Debug --output-on-failure
```

For VS2019 and VS2026, use `Visual Studio 16 2019` and `Visual Studio 18 2026`.

</details>

<details>
<summary><strong>VS2017</strong></summary>

```bat
cmake -S . -B build/vs17 -G "Visual Studio 15 2017" -A x64
cmake --build build/vs17 --config Debug --parallel 2
ctest --test-dir build/vs17 -C Debug --output-on-failure
```

VS2013 and VS2017 validate the C++22 core. C++20 applications are created only on supporting toolchains.

</details>

<details>
<summary><strong>WSL GCC / Clang</strong></summary>

```sh
# GCC
cmake -S /mnt/d/prj/cpp/athena \
      -B /mnt/d/prj/cpp/athena/build/wsl-gcc \
      -G Ninja -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
cmake --build /mnt/d/prj/cpp/athena/build/wsl-gcc --parallel 2
ctest --test-dir /mnt/d/prj/cpp/athena/build/wsl-gcc --output-on-failure

# Clang: use build/wsl-clang, clang, and clang++ instead.
```

</details>

## Applications

### `athena_conformance`

```sh
athena_conformance --root . --list
athena_conformance --root . --case 000005
athena_conformance --root . --smoke
```

Provides an ordered manifest, README validation, case selection, cyclic Left/Right navigation, and held-key repeat with a 350 ms delay and a 90 ms interval.

### `athena_stress`

```sh
athena_stress --smoke
athena_stress --frames 32 --tasks 64 --mode simulation-render
athena_stress --frames 32 --tasks 64 --mode tasks
```

Render-thread, simulation/render, and task-system modes are compared using the same checksum, operation count, and frame count.

### `athena_profiler`

```sh
athena_profiler --smoke
athena_profiler --frames 16 --nodes 100000
```

Displays heavy-document counters and an integrated CPU/GPU overlay in the same output. At the infrastructure stage, samples are explicitly labeled `simulated`; hardware timestamps and Tracy transport arrive with the profiling/backend stage.

## Tests and specifications

Every test has a stable number and dedicated documentation:

```text
tests/cases/NNNNNN_slug/README.md
```

Each README describes:

- the tested behavior and normative references;
- inputs and environment;
- expected behavior;
- pass criteria;
- run commands and developer notes.

| Manifest | Purpose |
| --- | --- |
| [`tests/manifest.txt`](tests/manifest.txt) | Ordered test registry |
| [`tests/standards/html.txt`](tests/standards/html.txt) | HTML 1.0–5.3 and XHTML profiles |
| [`tests/standards/css.txt`](tests/standards/css.txt) | CSS1/2/2.1, Level 3, and related families |
| [`tests/standards/rml.txt`](tests/standards/rml.txt) | RML/RCSS inventory |
| [`tests/standards/references.txt`](tests/standards/references.txt) | Pinned specifications, WPT, and browser references |

Validate metadata and committed solutions:

```sh
python3 tools/check_manifests.py
```

## Planned rendering backends

The memory roadmap includes bounded CPU/GPU streaming, adaptive residency with hysteresis and capped headroom, and large-resource streaming bypass to prevent steady-state growth. The rendering roadmap includes D3D9/10/11/12, Vulkan, NRI, BGFX, Sokol, OpenGL 2/3 compatibility profiles, and wgpu-native. OpenGL integration will embed generated glad compatibility profiles without extensions, with compile-time support for user-provided glad headers and runtime loader callbacks. All backends consume the same batched frame packet and support direct and offscreen targets.

The backend architecture uses mapped heaps partitioned by Athena's offset allocator: one region for vertex/index/root arguments, typed GPU addresses where supported, and offset-based fallback paths elsewhere. Native paths use shared C++/Slang declarations, bindless texture/sampler indices, root-argument pointers, and work-based global barriers. Pipeline keys exclude resource-binding and vertex layouts; viewport, scissor, and depth/stencil state remain independent. API-required native objects and layouts stay inside each adapter rather than leaking into the public allocation model.

## CI/CD

### Hosted matrix

[`.github/workflows/ci.yml`](.github/workflows/ci.yml) contains a dedicated manifests job, eight build jobs, and two sanitizer jobs:

| OS | Compiler | Configurations |
| --- | --- | --- |
| Windows | MSVC | Debug, Release |
| Ubuntu | GCC | Debug, Release |
| Ubuntu | Clang | Debug, Release |
| macOS | AppleClang | Debug, Release |

Every platform job performs configure, build, CTest, and an applications-only build. GCC and Clang sanitizer jobs additionally run the complete CTest suite with AddressSanitizer, UndefinedBehaviorSanitizer, and leak detection.

### Legacy toolchains

[`.github/workflows/legacy-windows.yml`](.github/workflows/legacy-windows.yml) runs manually on a self-hosted runner:

- VS2013, VS2017, VS2019, VS2022, VS2026;
- WSL GCC and Clang;
- verified offline generators and native solutions.

## Repository layout

```text
athena.h                 Single-header library
apps/                    Three C++20 applications
ide/vs/                  Committed solutions and native generators
tests/cases/             Numbered tests + README files
tests/standards/         Pinned standards inventory
tests/support/           Shared implementation translation units
tools/check_manifests.py Metadata and solutions validator
.github/workflows/       Hosted and legacy CI
AGENTS.md                Development rules (Russian)
TASKS.md                 Roadmap and statuses (Russian)
HISTORY.md               Changes and verification (Russian)
```

## Development

- [`AGENTS.md`](AGENTS.md) — memory policy, ABI, no-exceptions, no-global-state, binary invariants, and the commit checklist.
- [`TASKS.md`](TASKS.md) — roadmap for memory, binary packages, HTML/CSS/RML, SVG, Lottie, video, and backends.
- [`HISTORY.md`](HISTORY.md) — completed work and verification results.

Applicable compiler checks and application runs are required before every `git acp`.

## License

[Apache License 2.0](LICENSE).
