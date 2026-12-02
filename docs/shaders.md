# shaders

The console ships GFX10 (RDNA2) bytecode in `shaders.rpf`. A PC GPU cannot run it and there is no official converter, so `kit/shaders` lifts it to DXIL, measuring every step against LLVM.

## Pipeline

`rpf9_shaders.py` reads the archive → `amdgcn.py` decodes GFX10 words → `lift.py` emits HLSL → `dxc -T vs_6_0` → `dxv` → `evaluate.py` compares against a CPU evaluator.

## What is measured

Each row below is a command in `shaders/README.md` run against the console archive; the code that produces it is in the `shaders/` submodule.

| Measure | Value |
|---|---|
| Records that lift and validate | 2676 / 26503 (`blocker_census.py <path-to-shaders.rpf>`; the census is kept on the shaders `coverage` branch) |
| Evaluator parity on those | 2471 / 2471 all stages (CPU evaluator, same census; 205 not checked (202 export nothing to compare, 3 CS the evaluator refuses)) |
| Pixel shaders alone | 1913 / 1913 equivalent of 2109 that compile (PS stage of the same census; 196 PS records export nothing to compare) |
| Game Init compute shaders that lift, validate and match the workgroup evaluator | 42 / 42 (`cs_gate.py <dump> <path-to-shaders.rpf> <workdir> <out.json>`) |
| Game Init compute PSOs with a binding plan whose user SGPR count matches RSRC2 | 42 / 42 (`binding_plan.py verify <dump>`; `compute_binding_plan.json`) |
| Game Init compute shaders lifting through that plan on the GPU path | 42 / 42 (`gpu_gate.py <dump> <path-to-shaders.rpf> <workdir> <out.json>`; no `g_mem`/`g_out`, dxc+dxv valid) |
| Hardware stage name and operand parity vs `llvm-mc` (`parity_gate.py <path-to-shaders.rpf> --stride 66`) | 404 / 404 and 403 / 403 stages identical, exit 0 |
| Records whose exports the ISA and the HLSL disagree on | 0 (`blocker_census.py`, PS and VS, valid mask and components) |
| Containers inside the title exe that lift and validate | 10 / 10 (`shaders/README.md`, `exe_dxbc.py`) |

## Compute shaders

The runtime hands 42 compute shaders to `CreateComputePipelineStateX` during Game Init; all 42 are `im:CS_*` records of `shaders.rpf`, byte-identical to the containers the boot dump recorded. The lifter's compute mode reads the entry shape from the container, not from one sample: `numthreads` from `PSV0`, and the input registers from `COMPUTE_PGM_RSRC2` at `FSSM+0x138` (user SGPR count at bits 1..5, the three group-id enables at bits 7..9, the thread-id component count at bits 11..12). Group ids land in `SV_GroupID`, thread ids in `SV_GroupThreadID`, and everything the descriptor does not supply stays a seeded constant, so a shader whose prologue reads a user SGPR where another reads the group id is lifted the way its disassembly says.

`image_store` writes raw dwords into a `RWByteAddressBuffer`, `ds_*` and `s_barrier` lower to `groupshared`, and `ds_swizzle_b32` / `v_readlane_b32` go through a groupshared round trip with two barriers. The evaluator runs every thread of a group, stops at each `s_barrier`, and compares every written UAV word and every groupshared word against the ISA reference: 42 of 42 match, 512 to 11,904 words per shader.

The lifter refuses what the model cannot back: a swizzle with QDMode set, a thread group with a z dimension, a barrier, swizzle, readlane or second `v_cmpx` after an early return, and a divergent stop in the workgroup runner.

## Compute binding plan

`binding_plan.py` reads the two root signatures the 42 Game Init compute PSOs use (RTS0 1.1, from the same dump) and the user SGPR count in each shader's `COMPUTE_PGM_RSRC2`, and writes `compute_binding_plan.json`. s0..s3 belong to the driver; root parameters follow from s4 in parameter order: a descriptor table takes one SGPR (the low word of its address; the shader zeroes the high word), root constants take one SGPR per value (only `CS_UIOverlayAlphaCompensation`: s5 = b502 space 0). The 41 shaders on root signature `6d7fd31d` read up to six 32-byte table slots (SRV, one UAV per mip, CBV) although the signature declares one descriptor per range, so the lifter binds by slot. `cs_gate.py` refuses a shader whose RSRC2 disagrees with the plan (`plan_mismatch`). Details and negative controls: `shaders/DESIGN.md` section 16.

## GPU-path bindings

`lift` emits a second HLSL for each compute shader: the same body, but the CPU reference model (`g_mem` ByteAddressBuffer, `g_out` RWByteAddressBuffer) is replaced by resources declared from the binding plan. Every 32-byte table slot becomes a `Texture2D<uint4>`, `RWTexture2D<uint4>` or `cbuffer`, at the register and space the game root signature uses for that kind; width and height come from `GetDimensions` instead of the descriptor dword; `16a31657` keeps its `b502` root constant. Sampling keeps the reference bilinear math on real loads, so the GPU shader and the evaluator stay the same function. Each shader also gets a root signature blob built from the plan: one range per ISA slot, `count` 1, the kind's base register plus its ordinal, and `OffsetInDescriptorsFromTableStart` = the slot number, so PC table index = ISA slot. The blob is attached to dxc (`-setrootsignature`) so the compiler validates the resources against it, and parsed back and checked per slot. Against the game signature the parameter kinds and order, each kind's base register and space, and `b502` match; the 22 static samplers are dropped (the path declares no sampler) and 30 shaders split a count-1 game range into one range per slot, which the gate reports per shader rather than hiding. Negative controls: `--mutate-blob` shifts every offset and the gate reports 42/42 binding mismatches; a plan with a slot relabelled `cbv` makes the lifter refuse that shader (41/42). The CPU reference path stays the evaluator's subject and is unchanged at 42/42. Details: `shaders/DESIGN.md` section 17.

## Shader pack (the engine's pipeline cache)

The 275,540,780 bytes after the shader records of `shaders.rpf` (4,205 zlib streams) are the engine's pipeline cache: header `PS\0\x09`, 25,471 graphics and 2,693 compute entries, blob and program tables. `shader_pack.py` reads it and joins each compute entry to its shader record through the first 8 bytes of the record's 12-byte tail: 2,689 of 2,689 compute records and 2,550 of 2,550 `CS_` records join, 4 entries exist only in the pack. The packet `numthreads` equals `FSSM+0x13C` and `PSV0` on all 2,689; the packet `RSRC2` differs from `FSSM+0x138` on 1,687 (thread-id count, group-id enables, `TG_SIZE_EN`, `LDS_SIZE`; never the user SGPR count), so the lifter keeps reading the record, not the pack.

`DeserializeComputePipelineStateX` (slot 67) hands the game's pack programs to the shim: the 42 Game Init calls are pack entries 0..41, the same shaders as the 42 `CreateComputePipelineStateX` containers. Those programs are the console driver's finalized code (24-byte program id, three inserted words, remapped SGPRs), so slot 67 stays `E_NOTIMPL` and the title falls back to the DXBC container. Every bad input to the reader ends with exit 2 and one `[shader_pack]` line; the negative controls are listed in the reader's review.

## What the evaluator can and cannot catch

The evaluator takes deterministic random registers per lane (16 lanes). Mutants of the templates die at the per-op vector layer, before any later stage. It is blind to defects in `amdgcn.py` itself: a wrong operand field is read the same way by the decoder and the evaluator. Those are caught only by name and operand parity against `llvm-mc` (`parity_gate.py`), which is why parity runs on a spread sample of the whole corpus, not the first 300 records.

## Known open items

- Opcodes whose target is ambiguous between gfx1010 and gfx1030 (`VOP3 0x140`, `VOP2 0x06`) are Unsupported until a GPU readback decides.
- Full-corpus parity is about one hour of CPU; it is recorded as a limit, not a claim.
- License of the lifted output follows the repository license.

## The exe carries its own DXBC

`shaders.rpf` is not the only source: the title binary embeds 10 DXBC containers. `exe_dxbc.py` finds each by its container magic, checks the chunk table (`SFI0 ISG1 OSG1 PSV0 HASH DXIL PRIV`), lifts the code through the same path and evaluates it on the CPU evaluator: 10 containers, 10 compile, 10 equivalent. A container that cannot be lifted is reported with its failure class (`unsupported`, `lifter_error`, `no_profile`, `dxc_error`, `dxv_reject`, each with the instruction offset) instead of being skipped, because a silent skip would hide the exact record the lifter still fails on.
