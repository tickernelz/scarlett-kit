# shaders

The console ships GFX10 (RDNA2) bytecode in `shaders.rpf`. A PC GPU cannot run it and there is no official converter, so `kit/shaders` lifts it to DXIL, measuring every step against LLVM.

## Pipeline

`rpf9_shaders.py` reads the archive → `amdgcn.py` decodes GFX10 words → `lift.py` emits HLSL → `dxc -T vs_6_0` → `dxv` → `evaluate.py` compares against a CPU evaluator.

## What is measured

Each row below is a command in `shaders/README.md` run against the console archive; the code that produces it is in the `shaders/` submodule.

| Measure | Value |
|---|---|
| Records that lift and validate | 24 / 100 (`measure.py <path-to-shaders.rpf> --count 100`) |
| Evaluator parity on those | 24 / 24 (`components mismatch=0`) |
| Game Init compute shaders that lift, validate and match the workgroup evaluator | 42 / 42 (`cs_gate.py <zha8624 dump> <path-to-shaders.rpf> <workdir> <out.json>`) |
| Whole-stage name parity vs `llvm-mc` (no re-anchor) | 307 / 307 stages, 101,513 instructions |
| Spread sample (every 66th record, 400 records) | 228 identical / 174 differing - the spread gate is now a fixed check |
| Containers inside the title exe that lift and validate | 10 / 10 (`shaders/README.md`, `exe_dxbc.py`) |

## Compute shaders

The runtime hands 42 compute shaders to `CreateComputePipelineStateX` during Game Init; all 42 are `im:CS_*` records of `shaders.rpf`, byte-identical to the containers the dump recorded (ZHA-8624). The lifter's compute mode reads the entry shape from the container, not from one sample: `numthreads` from `PSV0`, and the input registers from `COMPUTE_PGM_RSRC2` at `FSSM+0x138` (user SGPR count at bits 1..5, the three group-id enables at bits 7..9, the thread-id component count at bits 11..12). Group ids land in `SV_GroupID`, thread ids in `SV_GroupThreadID`, and everything the descriptor does not supply stays a seeded constant, so a shader whose prologue reads a user SGPR where another reads the group id is lifted the way its disassembly says.

`image_store` writes raw dwords into a `RWByteAddressBuffer`, `ds_*` and `s_barrier` lower to `groupshared`, and `ds_swizzle_b32` / `v_readlane_b32` go through a groupshared round trip with two barriers. The evaluator runs every thread of a group, stops at each `s_barrier`, and compares every written UAV word and every groupshared word against the ISA reference: 42 of 42 match, 512 to 11,904 words per shader.

The lifter refuses what the model cannot back: a swizzle with QDMode set, a thread group with a z dimension, a barrier, swizzle, readlane or second `v_cmpx` after an early return, and a divergent stop in the workgroup runner.

## What the evaluator can and cannot catch

The evaluator takes deterministic random registers per lane (16 lanes). Mutants of the templates die at the per-op vector layer (M1/M2/M3/M8). It is blind to defects in `amdgcn.py` itself: a wrong operand field is read the same way by the decoder and the evaluator. Those are caught only by name and operand parity against `llvm-mc` (`parity_gate.py`), which is why parity runs on a spread sample of the whole corpus, not the first 300 records.

## Known open items

- Opcodes whose target is ambiguous between gfx1010 and gfx1030 (`VOP3 0x140`, `VOP2 0x06`) are Unsupported until a GPU readback decides.
- Full-corpus parity is about one hour of CPU; it is recorded as a limit, not a claim.
- License of the lifted output follows the repository license.

## The exe carries its own DXBC

`shaders.rpf` is not the only source: the title binary embeds 10 DXBC containers. `exe_dxbc.py` finds each by its container magic, checks the chunk table (`SFI0 ISG1 OSG1 PSV0 HASH DXIL PRIV`), lifts the code through the same path and evaluates it on the CPU evaluator: 10 containers, 10 compile, 10 equivalent. A container that cannot be lifted is reported with its failure class (`unsupported`, `lifter_error`, `no_profile`, `dxc_error`, `dxv_reject`, each with the instruction offset) instead of being skipped, because a silent skip would hide the exact record the lifter still fails on.
