# tools

Scripts that operate the kit from outside: no module is built here.

| Tool | What it does |
|---|---|
| `launcher.sh` | Builds an overlay beside the game, links the game files, installs the module outputs, checks every DLL against the exe's import table, and runs the exe through Wine inside an empty network namespace. `build`, `check`, `run [wine\|native]`. |
| `fetch-headers.sh` | Copies the 15 GDKX headers out of the GDKX `ExtractedforBuildSystems` ZIP and the 13 PC D3D12/DXGI headers out of a Windows SDK include directory into git-ignored paths. |
| `coverage.py` | Renders `docs/coverage.md` from `docs/coverage.json` and recounts the slot measures from the generated tables. `--check` writes nothing and fails when the slot counts, the rendered page, or the JSON formatting drift; `--write` refreshes both files. |
| `tests/launcher-integrity.sh` | Host test for the launcher: proves a DLL swapped mid-run is detected, the profile lock refuses a second run, and the recorded hashes match what the run used. |

Configuration and exit codes for the launcher are in [docs/launcher.md](../docs/launcher.md). `tools/launcher.env` is a git-ignored per-machine file holding the game folder, exe name and import list.
