# shaders

The console ships GFX10 (RDNA2) bytecode in `shaders.rpf`. A PC GPU cannot run it and there is no official converter, so `kit/shaders` lifts it to DXIL, measuring every step against LLVM.

## Pipeline

`rpf9_shaders.py` reads the archive → `amdgcn.py` decodes GFX10 words → `lift.py` emits HLSL → `dxc -T vs_6_0` → `dxv` → `evaluate.py` compares against a CPU evaluator.

## What is measured

Each row below is a command in `shaders/README.md` run against the console archive; the code that produces it is in the `shaders/` submodule.

| Measure | Value |
|---|---|
| Records that lift and validate | 23 / 100 (`measure.py <path-to-shaders.rpf> --count 100`) |
| Evaluator parity on those | 23 / 23 (`components mismatch=0`) |
| Whole-stage name parity vs `llvm-mc` (no re-anchor) | 307 / 307 stages, 101,513 instructions |
| Spread sample (every 66th record, 400 records) | 228 identical / 174 differing - the spread gate is now a fixed check |
| Containers inside the title exe that lift and validate | 10 / 10 (`shaders/README.md`, `exe_dxbc.py`) |

## What the evaluator can and cannot catch

The evaluator takes deterministic random registers per lane (16 lanes). Mutants of the templates die at the per-op vector layer (M1/M2/M3/M8). It is blind to defects in `amdgcn.py` itself: a wrong operand field is read the same way by the decoder and the evaluator. Those are caught only by name and operand parity against `llvm-mc` (`parity_gate.py`), which is why parity runs on a spread sample of the whole corpus, not the first 300 records.

## Known open items

- Opcodes whose target is ambiguous between gfx1010 and gfx1030 (`VOP3 0x140`, `VOP2 0x06`) are Unsupported until a GPU readback decides.
- Full-corpus parity is about one hour of CPU; it is recorded as a limit, not a claim.
- License of the lifted output follows the repository license.

## The exe carries its own DXBC

`shaders.rpf` is not the only source: the title binary embeds 10 DXBC containers. `exe_dxbc.py` finds each by its container magic, checks the chunk table (`SFI0 ISG1 OSG1 PSV0 HASH DXIL PRIV`), lifts the code through the same path and evaluates it on the CPU evaluator: 10 containers, 10 compile, 10 equivalent. A container that cannot be lifted is reported with its failure class (`unsupported`, `lifter_error`, `no_profile`, `dxc_error`, `dxv_reject`, each with the instruction offset) instead of being skipped, because a silent skip would hide the exact record the lifter still fails on.
