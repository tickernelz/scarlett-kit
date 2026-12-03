<p align="center">
  <strong>scarlett-kit</strong><br>
  <sub>Replacement console runtime DLLs so a retail Xbox Series build runs on a PC through Wine and vkd3d-proton.</sub>
</p>

<p align="center">
  <a href="#01--how-it-works">How it works</a> ·
  <a href="#02--status">Status</a> ·
  <a href="#03--try-it">Try it</a> ·
  <a href="#04--documentation">Documentation</a> ·
  <a href="CONTRIBUTING.md">Contributing</a>
</p>

`scarlett-kit` supplies the runtime DLLs a retail Xbox Series build expects, so the unmodified game executable can boot on a PC: Linux first, through Wine and vkd3d-proton, with native Windows as the second target. The game binary is never patched. The console DLLs it shipped with are parked, not altered, and every replacement here is built from this source tree.

Most calls a console build makes are ordinary Windows APIs, and Wine already answers them. What a PC cannot provide is the console-specific part: one unified memory space shared by CPU and GPU, the console flavour of Direct3D 12, the console's GPU bytecode, and DirectStorage. Those four are the hard problems, and they are what this kit builds.

## `01 / how it works`

| Module | Replaces | What it does |
|---|---|---|
| `xmem/` (submodule) | `xmem.dll` | Unified-memory arena: virtual and physical pages, page mapping, GPU-visible windows below 4 GiB |
| `graphics/` | `d3d12_xs.dll` | D3D12 console shim: function tables, descriptor heaps in the game's arena, placed resources, present through a PC swap chain |
| `system/` | `xapu`, `chad`, `AcpHal`, `XCRDAPI`, `XboxBvhBuilder`, … | The system DLLs the loader needs before anything else |
| `xgameruntime/` | `xgameruntime.dll` | GDK runtime, loaded dynamically; answers not-supported honestly while no API exists |
| `gameinput/` | `GameInput.dll` | Input object with the header's vtable; no device backend yet |
| `dstorage/` | `XCRDAPI.dll` | DirectStorage: file opens, status arrays, a queue that reads and inflates |
| `shaders/` (submodule) | nothing (offline tool) | Lifts the console's GFX10 bytecode to DXIL, measured against LLVM |

Every call the game makes is measured against the real binary before it is answered. A call that cannot do the console's work returns `E_NOTIMPL` or `E_FAIL` and prints one line; no path returns `S_OK` without a real PC object behind it. That rule is why the coverage numbers below mean something.

The vendor headers are not in this repository: the GDKX headers and the PC D3D12/DXGI headers are Microsoft's to distribute, and nothing here builds without them. `tools/fetch-headers.sh` copies the 15 GDKX headers out of the GDKX `ExtractedforBuildSystems` ZIP (into `../evidence/gdk`, beside the clone) and the 13 PC headers out of a Windows SDK `Include/<version>` directory that holds `um/` and `shared/` (into `graphics/pc_headers/`):

```sh
GDK_ZIP=/path/2026.10-GDKX-ExtractedforBuildSystems.ZIP SDK=/path/to/WindowsSDK/Include/10.0.26100.0 tools/fetch-headers.sh
```

The 13 PC headers also come out of the `Microsoft.Windows.SDK.CPP` package on nuget.org, the same package `xwin` unpacks: release `10.0.26100.9457` unzips to `c/Include/10.0.26100.0/{um,shared}` and its 13 files are byte-identical to the measured ones (`pc_side` objects and `d3d12_xs.dll` match bit for bit), so CI takes them from there with `SDK_NUPKG=... tools/fetch-headers.sh --pc-only` and builds the pc side with `bash graphics/build.sh --pc-only`. The package carries Microsoft's licence; no header is committed here.

The kit is measured against SDK **10.0.26100** as split by [`xwin`](https://github.com/rust-lang/xwin) (`xwin splat --output <dir>`; pass `<dir>/sdk/include` as `SDK`). With that input every extracted header is byte-identical to the ones the measured builds used, and a fresh clone rebuilds `XCRDAPI.dll` byte for byte and the `d3d12_xs.dll` `.text` that passed the descriptor-heap check. A same-version Windows SDK installed under `Program Files` produced two different files (`d3d12.h`, `dxgicommon.h`), so compare header hashes before trusting a diff. The FidelityFX SDK headers (`ffx_api*.h`, MIT, Copyright (C) 2026 Advanced Micro Devices, Inc.) are vendored under `vendor/fidelityfx/` with their license intact.

The two submodules are pinned to the commits each was measured with; `git clone --recursive` or `git submodule update --init --recursive` fetches them. `xmem/` holds the arena. `shaders/` holds the archive reader, the shader pack reader, the binding plan, the GFX10 decoder and the lifter. `system/xg_xs/` is source from [brcly/TuxBox](https://github.com/brcly/TuxBox) at `b3873ec` under Apache-2.0: its `runtime/xg` and `runtime/xg-layout` crates, unmodified, with `LICENSE` and a `NOTICE` that lists what is new.

## `02 / status`

Early. **No frame has been presented yet.**

| Milestone | State |
|---|---|
| Loader and system DLLs | Reached: the game loads every replacement DLL, then runs into its own Game Init state |
| Unified memory | Reached: arena reserved, pages mapped, page pool registered; ten of the eleven measured boot checks pass, and the eleventh is active |
| Graphics interface | Answered: device, queues, heaps, resources and root signatures respond; descriptor translation is where Game Init stops today |
| Shader translation | 24 of 100 sampled records lift to valid DXIL and pass the evaluator; all 42 compute shaders requested at Game Init lift and match a workgroup reference |
| PC compute pipelines | 0 of 42: the shim still answers `E_NOTIMPL` on the console-shader path |
| Frame presented | Not yet |

The boot checks are the game's own asserts: each one fires when the shim answers wrongly, and a check is passed when the next one appears. Ten have been passed on measured runs; the eleventh is an allocation-size check in `GetResourceAllocationInfo` and is the current wall. [Coverage](docs/coverage.md) has every number with its definition and source.

### Platforms and graphics cards

| | Linux (Wine + vkd3d-proton) | Windows (native) |
|---|---|---|
| **AMD** | Tested: RADV NAVI21 (Mesa), see [graphics notes](docs/graphics.md) | Untested |
| **NVIDIA** | Untested | Untested |
| **Intel** | Untested | Untested |

One machine, one card, so far. Reports from other cards are welcome, with the log lines described in [CONTRIBUTING.md](CONTRIBUTING.md#evidence-in-a-pull-request).

## `03 / try it`

You supply your own game files; nothing here redistributes them. Fetch the headers once, build the modules, then let the launcher assemble an overlay beside the game:

```sh
git clone --recursive https://github.com/tickernelz/scarlett-kit.git
cd scarlett-kit
GDK_ZIP=/path/GDKX-ExtractedforBuildSystems.ZIP SDK=/path/sdk/include tools/fetch-headers.sh
make -C system all layout
bash xgameruntime/build.sh
make -C dstorage all
bash xmem/build.sh
bash gameinput/build.sh
bash graphics/build.sh
tools/launcher.sh build
tools/launcher.sh check
tools/launcher.sh run
```

Requires mingw-w64 (C++20), clang-cl with lld-link (one system DLL is MSVC-decorated and mingw cannot produce its exports), Wine ≥ 11 with vkd3d-proton, an AMD GPU with RADV, and Rust 1.98.1 with the `x86_64-pc-windows-gnu` target for `xg_xs.dll`. The launcher takes the game folder, the exe name and the import list from the environment or from a git-ignored `tools/launcher.env`; [docs/launcher.md](docs/launcher.md) lists every variable, the display preflight and the exit codes (69 environment failure, 70 a DLL changed during the run, 71 an evidence profile refused a stale or non-descendant kit tree, 75 profile in use; none of them is a game result).

The launcher never writes into the game folder: it links the game files into an overlay, parks the console DLLs it replaces, and runs the exe from there inside an empty network namespace (`unshare -rn`, no root required). If `unshare` is unavailable the launcher prints `NONE` and keeps going, and every run log carries that isolation line, so an unisolated run is visible instead of assumed.

## `04 / documentation`

- [Building and contributing](CONTRIBUTING.md): prerequisites, checks, PR rules, where to start
- [Architecture](docs/architecture.md): function tables instead of COM vtable, the two-sided compile, object layout
- [Boot checks](docs/gates.md): the sequence, the addresses, the evidence for each
- [Graphics](docs/graphics.md): descriptors, heaps, resources, fences, present, and what is not done
- [Unified memory](docs/xmem.md): arena, windows, adopted reservations; the submodule documents it in [xmem/README.md](xmem/README.md), [arena](xmem/docs/arena.md), [windows](xmem/docs/windows.md) and [physical pages](xmem/docs/physical-pages.md)
- [Audio](docs/audio.md): APU heap, shape contexts and XApu, what the game asks for and what the kit answers
- [Shaders](docs/shaders.md): decoder, lifter, binding plan, the parity harness; the submodule documents it in [shaders/README.md](shaders/README.md) and [DESIGN.md](shaders/DESIGN.md)
- [Coverage](docs/coverage.md): the numbers, their definitions and sources
- [Launcher](docs/launcher.md): commands, configuration, exit codes
- [Safety](docs/safety.md): sanitized host tests, allocation counters, parser fuzzing
- [Survey mode](survey/README.md): `SK_SURVEY=1` records and steps past the game's asserts, so one diagnostic run lists many stops
- [Decisions](docs/decisions.md): every design decision with the measurement that forced it

The per-module `README.md` files say how to build and test one module; the `DESIGN.md` files hold the measurements behind it.

## `05 / contributing`

Bug reports with log lines and DLL hashes, and pull requests that pass the checks, are the fastest way to help. [CONTRIBUTING.md](CONTRIBUTING.md) walks through a clean clone and the checks every change runs.

The open areas, in the order they block each other:

1. **Descriptor translation in the graphics shim.** Game Init stops on an allocation query whose descriptor still carries console layout and flags. Making that translation right for every desc the game asks about is the next measured step.
2. **Pipeline-state translation.** The game hands the shim a serialized pipeline stream; the shim must turn it into a PC pipeline state, including root signatures.
3. **First draw and present.** The present path exists and is proven by a host test; the game never reaches it yet because pipeline state comes first.
4. **DirectStorage reads into the arena.** File opens and reads work for ordinary destinations; requests that target physical pages need a bridge between DirectStorage and the memory arena.
5. **An input backend.** `GameInputCreate` returns an honest failure; a real backend needs the PC GameInput redist or raw input.
6. **Other cards.** The kit is measured on one AMD GPU. A run log from NVIDIA or Intel, even a failing one, is evidence.

If you want to work on one of these, open an issue that says which and what you plan to measure first.

## `06 / compared with other projects`

The port nearest to this one in scope is [TuxBox](https://github.com/brcly/TuxBox): its `runtime/xg` and `runtime/xg-layout` crates are vendored in `system/xg_xs/` at `b3873ec`, and its DirectStorage request layout is asserted in the storage tests (`dstorage/README.md`). Ports that translate at first use do it inside the game process; this kit replaces the console runtime instead, so the unmodified executable holds real PC objects.

| | TuxBox | scarlett-kit |
| --- | --- | --- |
| What this tree takes | `runtime/xg` and `runtime/xg-layout`, modified as listed in `system/xg_xs/NOTICE`, and its request sizes as an assert in `dstorage/README.md` | all runtime layers are built from this tree |
| Shader translation | its `tools/shader-compiler` is the measured baseline: 53 of 100 records against 23 of 100 here (`docs/decisions.md`, H-own) | offline lifter plus a cache by content hash, on the same 100-record measure |

Why the control is wider here: every layer under the game (`xmem`, `graphics`, `system`, `xgameruntime`, `gameinput`, `dstorage`, and the shader lifter) is source in this project, not a fork of another port. A slow path can be measured, opened at its source and changed, with the decision and its number recorded in [docs/decisions.md](docs/decisions.md) and the counts in [docs/coverage.md](docs/coverage.md).

Status, said plainly: no frame has been presented yet, and visual coverage is 0 % ([docs/coverage.md](docs/coverage.md)), so the wider control is a design argument today, not a measured win. The A/B comparison comes when the kit presents a frame.

## `07 / credits`

| Project | License | Used for |
| --- | --- | --- |
| [TuxBox](https://github.com/brcly/TuxBox) `b3873ec` | Apache-2.0 | `system/xg_xs/`: `runtime/xg` and `runtime/xg-layout`, vendored; the modified files are listed in `NOTICE` |
| [AMD FidelityFX SDK](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK) headers | MIT, Advanced Micro Devices | `vendor/fidelityfx/ffx_api*.h`, vendored, the loader interface the system DLLs export |
| [zlib](https://github.com/madler/zlib) | zlib | `dstorage/zlib`, vendored inflate |
| [Mesa](https://gitlab.freedesktop.org/mesa/mesa) AddrLib `888fa7c0` | MIT | the differential test `system/tools/xg_addrlib_diff.cpp` at build time; RADV is the driver measured |
| [vkd3d-proton](https://github.com/HansKristian-Work/vkd3d-proton) | LGPL-2.1 | D3D12 on Vulkan at run time; its heap and descriptor rules decide several shim contracts in [docs/decisions.md](docs/decisions.md) |
| [Wine](https://gitlab.winehq.org/wine/wine) 11 | LGPL-2.1 or later | runs the launcher, the host tests and the game on Linux |
| [LLVM](https://github.com/llvm/llvm-project) `llvm-mc` | Apache-2.0 with LLVM exceptions | the shader decoder's parity reference, 307/307 stages |
| [DirectXShaderCompiler](https://github.com/microsoft/DirectXShaderCompiler) v1.9 | University of Illinois/NCSA | `dxc` and `dxv` on the shader path; external toolchain, not in this tree |

GPL sources named in [docs/decisions.md](docs/decisions.md) are read as facts only, the project rule there; the FidelityFX, TuxBox and zlib licences are kept intact in their directories. The GDK headers and the game's binaries are not part of this repository.

## `08 / license`

MIT, see [LICENSE](LICENSE). `system/xg_xs/` carries Apache-2.0 from TuxBox with its `LICENSE` and `NOTICE`; `vendor/fidelityfx/` carries the FidelityFX MIT license; `dstorage/zlib/` keeps the zlib license. The GDK headers are not part of this repository.
