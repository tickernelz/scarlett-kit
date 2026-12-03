# survey

Discovery mode for the boot gates. One run lists many stops instead of one.

A normal run dies at the first `int3` assert inside the game module, so every CERT run buys exactly one gate.
With `SK_SURVEY=1` the kit records the assert, steps past it and keeps going, and it also records the refusals
the kit itself makes on the way. The output is a list of unique stops per run, with the desc the kit logged.

Discovery only: a finding from a survey run is a candidate. The fix is proved by a normal run with no survey
environment set.

## Run

```sh
SCARLETT_PROFILE=zha9054 SCARLETT_KIT=$PWD/work-zha9054/kit \
  SK_SURVEY=1 SK_SURVEY_OUT='T:\run1.log' GATE_RUN_TIMEOUT=150 \
  bash launcher/scarlett.sh run
```

`T:` is the launcher's run scratch volume, so the report lands in `overlay/<profile>/scratch-T/run1.log`.
Without `SK_SURVEY_OUT` the same lines go to stderr and end up in the run log.

| Variable | Default | Meaning |
|---|---|---|
| `SK_SURVEY` | unset | `1` enables. Anything else, or unset, leaves the kit unchanged |
| `SK_SURVEY_OUT` | stderr | Windows path of the report file (appended, flushed per line) |
| `SK_SURVEY_MAX` | 40 | handled asserts before the handler stops acting |
| `SK_SURVEY_SECONDS` | 90 | wall clock after attach before the handler stops acting |
| `SK_SURVEY_SKIPS` | 2 | skips allowed at one assert site before it is passed to the default handler |
| `SK_SURVEY_TRACE` | unset | `1` writes each handler decision to stderr (debugging the survey itself) |

## Read

```sh
python3 survey/report.py run1.log run2.log run3.log
python3 survey/report.py --json run1.log
```

The report folds the event lines into one row per unique finding, in first-seen order, with the exact hit count
and the desc the kit logged. It also prints one `lane candidate` line per kit module, which is how the parallel
lane list is cut.

## Report format

```
survey start owner=xapu pid=1234 base=0x140000000 span=0x1d00000 cap=40 seconds=90 skips=2 veh=1 out=T:\run1.log
survey note kind=assert owner=xapu seq=1 rva=0x344196 hits=1 site=0x140344196 bytes=cc frames=16 stack=+0x344196,... regs=rax:0x0,...
survey note kind=refuse owner=d3d12_xs seq=2 rva=0x344188 hits=1 value=0x0 label=unimplemented slot: D3D12Device11.X (slot 86, offset 0x2b0)
survey note kind=failfast owner=d3d12_xs seq=3 rva=0x3441a0 hits=1 value=0x0 label=D3D12Device5.GetRaytracingAccelerationStructurePrebuildInfo (slot 102, offset 0x330)
survey stop reason=events handled=40 cap=40
```

`kind=assert` is an `int3` in the game image that the survey stepped past. `kind=refuse` is a kit stub
answering `E_NOTIMPL`/zero/`UINT64_MAX`. `kind=failfast` is a stub whose return type cannot be faked and which
would have killed the process; under survey the kill is suppressed and the finding is recorded.

Findings after the first skipped assert are candidates: the state the game keeps after a failed assert is not
the state a passing run would have.

## Where it lives

| File | Role |
|---|---|
| `survey.c`, `survey.h` | recorder, report writer, vectored handler, the `sk_survey_*` API |
| `report.py` | folds event lines into unique findings and lane candidates |
| `DESIGN.md` | decisions, trade-offs, what is measured |
| `../system/xapu.c` | constructor that attaches the recorder; `xapu.dll` is in the executable import table |
| `../graphics/xbox_side/xbox_device.cpp` | records stub refusals and suppresses fail-fasts under survey |
| `../host/survey_main.c` | host test: inert path, step-past, dedupe, cap |

Host test: `make -C host survey && ./host/out/survey_host_test`.
