# 000018 — Offset allocator behavior and PR regressions

## What is tested

Offset allocation, splitting and coalescing, exact free-region reporting, generation-checked handles, runtime enable/disable, bounded metadata, move ownership, and explicit upstream regressions.

## References

- `athena.h`, SECTIONS 19–20, including the upstream MIT notice and pinned revision `3610a7377088b1e8c8f1525f458c96038a4e6fc0`.
- [Upstream OffsetAllocator](https://github.com/sebbbi/OffsetAllocator).
- [PR #10](https://github.com/sebbbi/OffsetAllocator/pull/10): metadata exhaustion.
- [PR #11](https://github.com/sebbbi/OffsetAllocator/pull/11): fragmented bin fitting and overlap reports.
- [PR #14](https://github.com/sebbbi/OffsetAllocator/pull/14): unsafe round-down proposal and its overlap report in the discussion.
- [PR #15](https://github.com/sebbbi/OffsetAllocator/pull/15): clang-cl intrinsic selection.
- PR #4/#5/#8: explicit initialization, ownership/move, and header protection.

A browser reference is not applicable because this test validates memory allocation.

## Inputs and environment

- `ATHENA_OFFSET_ALLOCATOR_ENABLED=1` without requiring vector reallocation support.
- The `324 / allocate(255) / allocate(67)` bin-fit regression.
- Bin-list tail and middle removal with different actual sizes in one bin.
- Repeated partial allocations at the live-allocation limit.
- Sizes above `0xF0000000` and the largest supported `uint32_t` offset range.
- Runtime disable/re-enable, clear/release, move construction, move assignment, stale/double frees, invalid arguments, and a small upstream metadata buffer.

## Expected behavior

- Every successful range is within capacity and does not overlap another live range.
- The fitting fallback checks actual node sizes; an undersized candidate is never returned.
- Metadata capacity is `2 * max_allocations + 1`, bounding the worst alternating live/free layout and the initial free node. `max_allocations` is at most 32767.
- Freeing adjacent ranges coalesces them and clears recycled-node links. `largest_free_region` reports the actual largest region rather than a bin estimate.
- Generation changes invalidate old handles. Disabling preserves state but rejects mutations with `ATHENA_STATUS_INVALID_STATE`.
- Move transfers metadata and live handles. Release returns all metadata bytes to the configured resource.
- Fixed-size bit lookup uses portable C++11 and no compiler intrinsics, so MSVC, clang-cl, GCC, and Clang share the same path.
- The application prints `athena offset allocator smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang, including sanitizer runs. Case `000010` confirms `ATHENA_STATUS_NOT_COMPILED` when the feature macro is absent.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_offset_allocator_smoke$' --output-on-failure
```
