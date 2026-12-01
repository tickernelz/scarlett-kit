# scarlett-kit

Replacement GDKX DLLs (written from scratch, except `xg_xs.dll`, which is built from TuxBox source in `system/xg_xs/`) that let an Xbox Series console build boot and run on a PC through Wine + vkd3d-proton. Every slot the game calls is measured against the real binary first; nothing returns a fake `S_OK`.

**Status:** the title boots to `Game Init` and stops there. Every pipeline state is still `E_NOTIMPL` (the console ships RDNA2 machine code, not DXIL), so nothing is drawn: **Present = 0**, **visual coverage 0 %**. 11 of the 12 boot gates pass; the run after `Game Init` stops at `int3 0x145707B8C`, where the shim refuses a `CreatePlacedResourceX1` whose console location is outside an active xmem window. [Coverage](docs/coverage.md) has every number and its definition; [gates](docs/gates.md) has the sequence and the run behind each row.

## What is in the box

| Module | Replaces | Role |
|---|---|---|
| `xmem/` (submodule) | `xmem.dll` | Unified-memory arena: XMem virtual/physical allocation, page mapping, GPU-visible windows below 4 GiB |
| `graphics/` | `d3d12_xs.dll` | D3D12X shim: function-table slots, descriptor heaps in the game arena, placed resources, command signatures |
| `system/` | `xapu`, `chad`, `AcpHal`, `XCRDAPI`, `XboxBvhBuilder`, … | System DLLs the loader needs before anything else |
| `xgameruntime/` | `xgameruntime.dll` | GDK runtime, loaded dynamically, honest `E_NOTIMPL` for what is not implemented |
| `gameinput/` | `GameInput.dll` | Input; `GameInputCreate` returns an honest failure until a backend exists |
| `dstorage/` | `XCRDAPI` (DirectStorage) | Real DirectStorage: `OpenFile`, status windows, workerless drain |
| `shaders/` (submodule) | nothing (offline tool) | Lifter from the console's GFX10 shader bytecode to DXIL, measured against LLVM |

The vendor headers this kit compiles against are **not** part of this repository - the GDKX headers (`d3d12_xs.h`, `xmem.h`, `GameInput.h`, ...) and the PC D3D12/DXGI headers are Microsoft's to distribute, and nothing here builds without them. `tools/fetch-headers.sh` copies the 15 GDKX headers out of the GDKX `ExtractedforBuildSystems` ZIP and the 13 PC headers out of a Windows SDK `Include/<version>` directory that holds `um/` and `shared/`:

```sh
GDK_ZIP=/path/2026.10-GDKX-ExtractedforBuildSystems.ZIP SDK=/path/to/WindowsSDK/Include/10.0.26100.0 tools/fetch-headers.sh
```

The kit was measured against SDK **10.0.26100** as split by [`xwin`](https://github.com/rust-lang/xwin) (`xwin splat --output <dir>`; pass `<dir>/sdk/include` as `SDK`). With that input every extracted header is byte-identical to the ones the measured builds used, and a fresh clone rebuilds `XCRDAPI.dll` byte for byte and the `d3d12_xs.dll` `.text` that passed gate 9. A same-version Windows SDK installed under `Program Files` yielded two different files (`d3d12.h`, `dxgicommon.h`), so compare header hashes before trusting a diff.

The script extracts the 15 GDKX headers the build includes (verified byte-identical against the ones this kit was developed with) into `evidence/gdk/`, and the PC headers into `graphics/pc_headers/`. Both directories are ignored by git. The FidelityFX SDK headers (`ffx_api*.h`, MIT, Copyright (C) 2026 Advanced Micro Devices, Inc.) are in `vendor/fidelityfx/` with their license intact.

The two submodules are pinned to the commit each was built and measured with: `git submodule update --init --recursive`. Both track `main`. `xmem` holds the arena; `shaders` holds the archive reader, the GFX10 decoder and the stage-1 lifter (`amdgcn.py`, `lift.py`, `evaluate.py`, `vectors.py`, `parity_gate.py`). The numbers in [docs/shaders.md](docs/shaders.md) come from that submodule, and `shaders/README.md` lists the command that reproduces each one.

`system/xg_xs/` holds source code from [brcly/TuxBox](https://github.com/brcly/TuxBox) at `b3873ec` under Apache-2.0: its `runtime/xg` and `runtime/xg-layout` crates, unmodified, with `LICENSE` and a `NOTICE` that lists what is new. Their crates.io dependencies (windows-sys 0.61.2, windows-link 0.2.1) are vendored unmodified in `system/xg_xs/vendor/`, so the build runs with `cargo --offline`. `system/xg_xs/build.sh` builds them with Rust 1.98.1 for `x86_64-pc-windows-gnu` (`rustup toolchain install 1.98.1 --target x86_64-pc-windows-gnu`) into `system/out/xg_xs.dll`, exporting the two names the title imports; `make -C system` calls it. A copy of that DLL handed to anyone carries the Apache-2.0 text. [system/README.md](system/README.md) holds its measurements against AddrLib and a GPU readback. A local first-party `xg_xs.dll`, kept as a differential oracle, belongs in `system/first-party/`, which git ignores.

Documentation language is English at the top level (`README.md`, `docs/`). The per-module `README.md` and `DESIGN.md` files inside `xmem/` and `graphics/` are still being translated and may be in Indonesian.

## Build, check, run

```sh
cd .. && bash launcher/scarlett.sh build   # builds every module (see the note on reproducibility below)
bash launcher/scarlett.sh check            # comment gate + export-table check against the import table
bash launcher/scarlett.sh run              # runs the game through Wine with the replacement DLLs installed
```

The launcher runs the title inside an empty network namespace (`unshare -rn`, no root): the title's crash handler otherwise reaches `submit.backtrace.io` over winhttp, and no run may phone home. If `unshare` is unavailable the launcher prints `NONE` and keeps going; every run log carries the launcher's isolation line, so an unisolated run is visible in its log rather than assumed.

Requires: mingw-w64 (C++20), Wine ≥ 11 with vkd3d-proton, an AMD GPU (RADV). The launcher is not part of this repository; the per-module commands it runs are the ones in the CI workflow: `make -C system all layout`, `bash xgameruntime/build.sh`, `make -C dstorage all`, `make -C dstorage/test all`, `bash xmem/build.sh`, `bash graphics/build.sh` (the last one needs the headers from `tools/fetch-headers.sh`).

The modules that need no GDK headers (`system`, `xgameruntime`, `dstorage` tests, `xmem`) are built on every push by `.github/workflows/ci.yml`. `system`, `xgameruntime` and `xmem` are reproducible there (two builds, same sha256) and the workflow checks all three. Each build script passes `-Wl,--no-insert-timestamp`: measured on Fedora ld 2.46 with mingw-w64 GCC 16, `xgameruntime.dll` and `xmem.dll` are byte-identical across builds seconds apart, while the same scripts without the flag differed in 3 bytes (xgameruntime) and 3 to 5 bytes on Fedora ld 2.46 and Ubuntu ld 2.41 (xmem), all of them the PE TimeDateStamp.

## Roadmap

1. **First frame.** Serve the one placement case left after `Game Init` (a resource whose console location is outside an active arena window), then root signature, first draw, and the first frame handed to `PresentX` through the plane path.
2. **Render in-game.** Pipeline state for the calls the game actually makes (slot 86 stream, 50,450 calls per run) and the VS/PS bytecode path from the shader lifter, so a draw produces the console picture instead of nothing.
3. **30 fps.** Frame time measured per frame against a fixed budget, the memory copy budget enforced by the run itself, and a steady 30 fps on the game's own scenes as the gate (not a screenshot).
4. **Windows native.** The three upstream runtime DLLs that load `winevulkan`, and the launcher's network isolation, without Wine.

## Coverage

```text
M0 boot gates passed | ██████████████████░░ 92%
D3D12Device11 slots with an implementation | ████████░░░░░░░░░░░░ 41%
All function-table slots with an implementation | ███████████░░░░░░░░░ 54%
Shader records lifted to valid DXIL | █████░░░░░░░░░░░░░░░ 23%
Visual coverage (pixels matching the console) | ░░░░░░░░░░░░░░░░░░░░ 0%
```

Numbers are counted from the tree (`tools/coverage.py --check` fails CI when the slot counts drift from the generated tables) or read from run logs. [docs/coverage.md](docs/coverage.md) has the chart, the definition of each measure and its source.

## Documentation

- `docs/architecture.md` – how the shim replaces a non-COM function table, the two-sided compile, object layout
- `docs/gates.md` – the M0 gate sequence with addresses and the evidence for each
- `docs/xmem.md` – arena, windows, adopted reservations, the Wine placeholder facts
- `docs/shaders.md` – decoder, lifter, parity harness, what the evaluator can and cannot catch
- `docs/decisions.md` – every design decision with the measurement that forced it
- `docs/coverage.md` – coverage numbers, definitions and sources (rendered from `docs/coverage.json`)
- `docs/` holds every design decision and the measured numbers (one file per module)

## License

MIT. See [LICENSE](LICENSE). Headers from the GDK are not part of this repository.
