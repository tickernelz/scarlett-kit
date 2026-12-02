# Contributing

This repository replaces the console runtime DLLs of one retail Xbox Series build so the game boots on a PC. Everything here is measured against the real binary: a function either does the console's work through a real PC object or returns an honest failure with one log line. Help that keeps that rule is welcome, and so is help that proves a rule wrong.

## What you need

- Linux with mingw-w64 (GCC 15 or 16, C++20) and GNU ld
- clang-cl and lld-link, for `system/out/XboxBvhBuilder.dll` (its exports are MSVC-decorated C++ names, which mingw cannot emit)
- Wine 11 or newer with vkd3d-proton, on an AMD GPU for the graphics modules (RADV; Mesa 25 or newer)
- Rust 1.98.1 with the `x86_64-pc-windows-gnu` target, for `system/xg_xs` (`rustup toolchain install 1.98.1 --profile minimal --target x86_64-pc-windows-gnu`)
- The GDKX headers and a Windows SDK 10.0.26100 include tree, fetched with `tools/fetch-headers.sh`
- Your own copy of the game files; they are never redistributed here

## From a clean clone to a run

```sh
git clone --recursive https://github.com/tickernelz/scarlett-kit.git
cd scarlett-kit

GDK_ZIP=/path/2026.10-GDKX-ExtractedforBuildSystems.ZIP \
SDK=/path/WindowsSDK/Include/10.0.26100.0 \
tools/fetch-headers.sh
```

The ZIP is the GDKX `ExtractedforBuildSystems` package; the SDK directory is one that holds `um/` and `shared/`, for example the output of `xwin splat --output <dir>` (use `<dir>/sdk/include`). The GDKX headers land beside your clone (`../evidence/gdk`, because the module build scripts include them from there) and the PC headers land in the clone's `graphics/pc_headers/`. Both are git-ignored.

Build the modules that need no GDK headers first, then the rest:

```sh
make -C system all layout
bash xgameruntime/build.sh
make -C dstorage all
bash xmem/build.sh
bash gameinput/build.sh
bash graphics/build.sh        # needs the headers fetched above
```

`graphics/build.sh` fails with a clear message when the headers are missing. `system/xg_xs/build.sh` needs the Rust toolchain above and downloads the two crates pinned in `system/xg_xs/Cargo.lock` on the first build; [system/README.md](system/README.md) shows how to build without network. `make -C system` calls it.

Point the launcher at your game once, then build the overlay and run:

```sh
cat > tools/launcher.env <<'EOF'
SCARLETT_GAME=/path/to/installed/game
SCARLETT_EXE=<game exe file name>
SCARLETT_IMPORTS=/path/to/imports_by_dll.txt
EOF

tools/launcher.sh build
tools/launcher.sh check
tools/launcher.sh run
```

`tools/launcher.env` is git-ignored. `SCARLETT_IMPORTS` is a dump of the exe's import table: one `## <dll> (<count>)` line per imported DLL, then one `  iat=0x<va> ord=<ordinal|none> hint=<hint> <name>` line per function, as `objdump -p` prints it. [docs/launcher.md](docs/launcher.md) lists every variable and the exit codes. The launcher never writes into the game folder and runs the title inside an empty network namespace; a run that could not isolate itself prints `NONE` on its isolation line.

Expected output today: the overlay is built, `check` prints that every referenced DLL name resolves beside the exe, and the run ends in the game's own Game Init state with no frame presented. Anything further is news worth reporting.

## Checks every change must pass

Run these before you open a pull request; CI runs the same ones.

```sh
git diff origin/main...HEAD -- '*.c' '*.cpp' '*.h' '*.py' '*.sh' '*.yml' \
  | grep -E '^\+\s*(//|#|/\*|\*([[:space:]]|/|$))' \
  | grep -v -E '^\+\s*#!' \
  | grep -v -E '^\+\s*#\s*(include|if|ifdef|ifndef|else|elif|endif|define|undef|pragma|error|line)\b'
```

That command must print nothing: the tree carries no comments in source, only shebangs and preprocessor lines.

```sh
! git grep -n -I -E '/home/[a-z]+|/mnt/[c-e]/|ghp_[A-Za-z0-9]{20,}|github_p''at_|-----BEGIN [A-Z ]*PRIVATE KEY' -- . ':!*.def' ':!.github/workflows/ci.yml'
```

That one must print nothing too: no home directories, no mounted Windows drives, no access tokens or private keys. The token name is split across two quotes so this page does not trip its own check. Keep personal paths in `tools/launcher.env`, which is git-ignored.

```sh
python3 tools/check-comments.py
```

That must end with `0 findings`; the rule it enforces is under Rules below.

```sh
tools/check-language.sh
```

That must print `no Indonesian words`: the repository and its history are English, and the script keeps the word list out of the prose.

```sh
python3 tools/coverage.py --check
```

`coverage.py --check` fails when a slot count in `docs/coverage.json` drifts from the generated tables; fix the table or run `--write` and commit both files. Builds must be reproducible where the module claims it: build twice and compare sha256 (`make -C dstorage reproducible` does this for DirectStorage, and CI does it for `system`, `xgameruntime` and `xmem`).

The sanitized host tests and the fuzzers run in CI and can be run locally:

```sh
make -C host check
python -m unittest discover -s shaders/tests
python graphics/tools/pso_stream.py selftest fuzz/corpus/pso
```

The launcher has its own gate:

```sh
bash tools/tests/launcher-integrity.sh
```

It must end with `all launcher tests passed`: it starts a real run in a scratch work directory, then checks the profile lock, the overlay guard and the exit codes. CI also runs the configuration preflight, where `tools/launcher.sh check` exits 78 because the scratch work directory has no built profile.

A changeset that touches the graphics side also runs `graphics/tests/run.sh` under Wine; it needs a display or Xvfb.

## Report what a run did

A bug report is most useful with these four things:

- `git rev-parse HEAD` and the sha256 of every DLL the overlay loaded (`sha256sum overlay/*/game/*.dll`)
- the launcher's isolation line and the last `exit=` line
- the `scarlett-kit` and `_kit]` debug lines from the log, unedited
- what you expected and what happened instead

A run log lives under the overlay's `logs/` directory. Nothing in this repository requires you to publish a log that contains paths you would rather not share; trim the path prefixes and say you did.

## Running the game safely

Use the launcher, never the game exe directly. The launcher builds its own overlay, parks the console DLLs rather than touching them, and isolates the run's network. Run one game instance at a time; a second run on the same overlay is refused while the profile is locked. If you experiment with the launcher, do it on your own overlay name and delete the overlay afterwards.

## Rules

- **No fake success.** A function that cannot do what the console does returns `E_NOTIMPL` or `E_FAIL` and logs one line. `S_OK` is only for work that really happened, with the PC object behind it.
- **Evidence in the pull request.** The log line, counter, sha256 or test output that proves the change, next to the claim. A number without a source line is removed in review.
- **One topic per pull request.** A split or a rename is its own change; a behaviour change is another. If a change touches more than one module, say why in the description.
- **Conventional Commits**, imperative, under 72 characters. The body says why, and how it was verified.
- **No internal task ids** in branches, commit messages, files or pull request titles. Describe the work by what it does.
- **No bloated comments or docstrings.** A docstring or doc comment is one line, two only when a caller cannot use the symbol otherwise. No block of three or more comment lines outside a license header at the top of a file, no comment on every line or every function, and comment lines stay under 10% of the code lines of a file. `python3 tools/check-comments.py` enforces this in CI and `python3 tools/test_check_comments.py` holds its controls; a repository with third-party or generated code lists those paths in `.comments-allow`.
- **English only** in everything that lands here.

## Where to start

The open areas, in the order they block each other:

1. **Descriptor translation in the graphics shim.** Game Init stops on an allocation query whose descriptor still carries console layout and flags. Making that translation right for every desc the game asks about is the next measured step.
2. **Pipeline-state translation.** The game hands the shim a serialized pipeline stream; the shim must turn it into a PC pipeline state, including root signatures.
3. **First draw and present.** The present path exists and is proven by a host test; the game never reaches it yet because pipeline state comes first.
4. **DirectStorage reads into the arena.** File opens and reads work for ordinary destinations; requests that target physical pages need a bridge between DirectStorage and the memory arena.
5. **An input backend.** `GameInputCreate` returns an honest failure; a real backend needs the PC GameInput redist or raw input.
6. **Other cards.** The kit is measured on one AMD GPU. A run log from NVIDIA or Intel, even a failing one, is evidence.

If you want to work on one of these, open an issue that says which and what you plan to measure first.
