# Survey mode (SK_SURVEY)

Purpose: turn one boot run into a list of gates instead of one gate. A normal run stops at the first
`int3` assert inside the game module, so each CERT run buys exactly one new gate (measured rate: 12 gates in
24 h, 2 Dec 13:33 to 3 Dec 13:36). Survey mode records the assert, steps past it, and keeps going; it also
records the kit's own refusals so a report says why each stop happened, not only where.

Survey output is discovery only. Every fix that comes out of a survey list is still proved by a normal CERT
run with no survey environment set.

## What is on and where

| Piece | File | Effect when `SK_SURVEY` is unset |
|---|---|---|
| Recorder, report writer, VEH | `survey/survey.c` | `sk_survey_active()` is false after one `GetEnvironmentVariableA("SK_SURVEY")` per module; no handler is installed, no file is opened, no line is written |
| Attach point | `system/xapu.c` constructor | one call, returns immediately |
| Kit refusals | `graphics/xbox_side/xbox_device.cpp` | `sk_survey_note` returns after the same check |
| Report reader | `survey/report.py` | not used by the game |

The recorder is compiled into `xapu.dll` (loaded from the executable's static import table, so it is present
before any game code runs) and into `d3d12_xs.dll` (the module that produces most refusals). Each copy carries
its own state and its own `owner=` tag; any copy that installs a vectored handler records the assert, and a
handler that returns `EXCEPTION_CONTINUE_EXECUTION` ends the dispatch, so one assert produces one line.

## What counts as a finding

1. `kind=assert`: `EXCEPTION_BREAKPOINT` whose `ExceptionAddress` is inside the executable image. Recorded
   with rva, the 16 top stack frames, the general registers, the bytes at the site, and a hit count. Then the
   instruction pointer is set to `site + 1` and execution continues.
2. `kind=refuse`: a kit stub that returns `E_NOTIMPL`/zero/whatever the slot's return type holds, or a
   `GetResourceAllocationInfo` answer of `UINT64_MAX`. Recorded with the label the kit already logs (that label
   carries the desc: format, flags, slot, size) and the caller rva.
3. `kind=failfast`: a stub whose return type cannot be faked (`sk_stub_enter` with `returns_in_rax == false`
   and `sk_stub_getter_unimplemented`) would call `RaiseFailFastException` and end the process. Under survey the
   fail-fast is suppressed, the zero return is delivered, and the suppression is recorded.

A gate is a gate when the next different finding is reached. Findings after the first skipped assert are
candidates, not facts: the state the game keeps after a failed assert is not the state a passing run would have.

## Stops

`SK_SURVEY_MAX` handled asserts (default 40) or `SK_SURVEY_SECONDS` (default 90) after attach, whichever comes
first. Each unique assert site is skipped at most `SK_SURVEY_SKIPS` times (default 2); the third hit at the same
rva is passed to the default handler, so a loop that re-asserts cannot run forever. When a stop is reached the
handler stops acting and the process dies the way it would without survey; the report already holds every line
written before that point.

## Report

One line per event, appended and flushed per line, so a run that dies mid-boot still leaves a usable report:

```
survey start owner=xapu pid=1234 base=0x140000000 span=0x1d00000 cap=40 seconds=90 skips=2 out=T:\run1.log veh=1
survey note kind=assert owner=xapu seq=1 rva=0x344196 site=0x140344196 hits=1 bytes=cc frames=16 stack=+0x344196,+0x3441a0,... regs=rax:0x0,...
survey note kind=refuse owner=d3d12_xs seq=2 rva=0x344188 hits=1 value=0x80004001 label=unimplemented slot: D3D12Device11.X (slot 86, offset 0x2b0)
survey stop reason=events handled=40
```

`survey/report.py` folds the lines into the unique list in first-seen order with exact hit counts, and groups
them by owner (one owner row per kit module) so lanes can be cut along module lines.

## Trade-offs

- Stepping past an assert keeps running code that assumed the assert would never fire. The report marks order,
  and the doc for the lanes says which findings are candidates. That is the point: discovery, not proof.
- Patching the instruction pointer is the only mechanism that works without a debugger attached and without
  modifying the title: the title stays byte-identical, the survey lives in our DLLs.
- The frame walk uses `RtlCaptureStackBackTrace`, so frames are best effort: a JIT or hand-written frame ends
  the walk. `frames=0` means the walk found nothing, not that the stack was empty.
- Registers and desc bytes are read from the exception context and the site, nothing is interpreted.
- `SK_SURVEY_OUT` must be a Windows path. The launcher maps `T:` to the run scratch directory, so
  `SK_SURVEY_OUT=T:\zha9054-run1.log` lands in `overlay/<profile>/scratch-T/zha9054-run1.log`.
- Two modules append to the same file with `SetFilePointer(FILE_END)` before each write; boot asserts and
  refusals are single-threaded in practice, and each line is one `WriteFile` call.

## What will be measured

1. `SK_SURVEY` unset: the host test proves the recorder is inert and that an `int3` still kills the process.
   The launcher run without the variable must reach exactly the same gate as before.
2. Three runs with `SK_SURVEY=1` from a clean `origin/main` build: number of unique findings per run, compared
   with 1 gate per run for a normal run.
3. Every finding is checked against the run log line that produced it, so a finding without a kit or game log
   line behind it is not reported as a gate.
