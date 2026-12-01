# Safety checks

The kit stays in C and C++. Memory risk is controlled by three measured checks that run without a title binary: sanitized host tests, allocation counters printed by those tests, and 60-second fuzz runs for the two parsers that consume game-provided bytes.

## Sanitized host tests

Build and run them with:

```sh
make -C host check
```

The host Makefile compiles every target with clang and `-fsanitize=address,undefined`, with no sanitizer recovery. A small Windows-compatible shim in `host/shim/` supplies the Win32 surface the module code calls; it contains declarations and implementations written for this repository, not vendor header content.

| Test | Module source exercised on the Linux host | What remains Windows or Wine only, and why |
|---|---|---|
| `xmem_host_test` | The current `xmem/xmem_kit.c`, including the arena allocator and title allocation hooks | The PE build still runs through `xmem/build.sh`; the host build is the sanitizer build |
| `system_host_test` | `apu.c`, `acphal.c`, `xapu.c`, `chad.c`, `XCRDAPI.c`, `GameInput.c` and `ffx.c` | `system/xg_xs` is a Rust crate built for `x86_64-pc-windows-gnu`; there is no Linux-host object to link into this test |
| `xgameruntime_host_test` | The full `xgameruntime/xgameruntime.c` | Only the PE packaging remains Windows-specific |
| `dstorage_host_test` | `dstorage/XCRDAPI.c` plus the vendored zlib objects it uses | Only the PE packaging remains Windows-specific |
| `graphics_host_test` | The neutral layout checks and the shared allocation counter declared in `graphics/neutral/sk_alloc_counter.h` | `graphics/xbox_side/` and `graphics/pc_side/` include GDKX and PC D3D12 declarations that are not distributed in this repository, and the resulting DLL is a PE. Compile it with `graphics/build.sh` after `tools/fetch-headers.sh`; run it through `graphics/tests/run.sh` under Wine |
| `gameinput_host_test` | The timestamp conversion in `gameinput/kit_timestamp.h` used by the module | `gameinput/gameinput_kit.cpp` includes `GameInput.h`, which is not distributed in this repository, and produces a PE for Wine |

## Allocation counters

The host shim tracks every block returned by its `HeapAlloc` implementation and removed by `HeapFree`. The xmem test resets that counter, drives 200 allocator requests, and prints allocations and bytes per request.

The graphics module uses `sk_alloc_counter` from `graphics/neutral/sk_alloc_counter.h`. Wrapped-object creation in `graphics/xbox_side/xbox_device.cpp`, the large resource-desc translation buffer in the same file, and the PC-side translation buffer in `graphics/pc_side/pc_d3d12.cpp` increment the shared counter. The graphics host test drives the same counter for 120 synthetic frames and prints its calls, bytes, calls per frame and bytes per frame.

## Parser fuzzing

Both fuzz targets use Atheris, the Python binding for libFuzzer, and import their target under `atheris.instrument_imports()` so coverage reaches the parser module.

| Target | Parser | Seed |
|---|---|---|
| `fuzz/pso_stream_fuzz.py` | `graphics/tools/pso_stream.py`, the proven PSO stream walker model; the C++ walker itself needs the GDKX headers described above | `fuzz/corpus/pso/minimal_stream.bin` |
| `fuzz/rpf9_shaders_fuzz.py` | `shaders/rpf9_shaders.py`, the RPF9 archive reader from the pinned shaders submodule | `fuzz/corpus/rpf9/one_record.bin` |

Regenerate the seeds with:

```sh
python3 fuzz/make_corpus.py
```

Run each target the same way CI does:

```sh
python3 fuzz/pso_stream_fuzz.py -max_total_time=60 -max_len=65536 -print_final_stats=1 fuzz/corpus/pso
python3 fuzz/rpf9_shaders_fuzz.py -max_total_time=60 -max_len=65536 -print_final_stats=1 fuzz/corpus/rpf9
```

The first instrumented run found one RPF9 record-header boundary bug: a 17-byte header beginning one byte before the end of a 178-byte buffer passed the old guard and made `struct.unpack_from` escape as a crash. The pinned shaders submodule carries the one-line bound fix and a regression test at `shaders/tests/test_rpf9_shaders.py`; the test fails against the previous guard and passes with the fix.

## CI

The `safety` job in `.github/workflows/ci.yml` installs clang and Python 3.13, runs `make -C host check`, runs the shader and PSO parser regression tests, then fuzzes each target for 60 seconds. A libFuzzer crash exits non-zero, fails the job, and uploads any `crash-*` artifact for reproduction.
