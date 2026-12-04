# Coverage

One source for the numbers: [`coverage.json`](coverage.json). `tools/coverage.py` renders this page and recounts the two slot measures from the generated tables; the chart is a Mermaid xychart that GitHub draws natively.

```text
Boot milestones passed | ██████████████████░░ 91%
D3D12Device11 slots with an implementation | ████████░░░░░░░░░░░░ 42%
Console PSO streams translated to a PC pipeline state | ████████████████████ 100%
All function-table slots with an implementation | ████████████░░░░░░░░ 58%
Shader records lifted to valid DXIL | ██░░░░░░░░░░░░░░░░░░ 10%
Game Init compute shaders lifted | ████████████████████ 100%
Game Init compute PSOs with a binding plan | ████████████████████ 100%
Game Init compute shaders lifting through the plan | ████████████████████ 100%
Decoder name/operand parity vs llvm-mc | ████████████████████ 100%
Game Init compute PSOs with a PC pipeline | ████████████████████ 100%
Visual coverage (pixels matching the console) | ░░░░░░░░░░░░░░░░░░░░ 0%
```

```mermaid
xychart-beta horizontal
    title "Coverage by measure (percent)"
    x-axis ["Boot gates", "Device slots", "PSO streams", "Function tables", "Shader records", "CS shaders", "CS bindings", "CS GPU path", "Decoder parity", "CS PSOs", "Visual coverage"]
    y-axis "percent" 0 --> 100
    bar [91, 42, 100, 58, 10, 100, 100, 100, 100, 100, 0]
```

Measured on 2026-12-02. Every number is counted from the tree (tools) or from a run log (gates). Nothing here is an estimate.

| Measure | Value | Percent | Definition |
|---|---|---|---|
| Boot milestones passed | 10 / 11 gates | 91% | Each gate is an int3 in the game that fires when the shim answers wrongly; passed when the next gate appears. Gate 10 (RegisterPagePoolX, slot 74) passed in run e14s11. Gate 11 is active: the title asserts the high dword of SizeInBytes is 0 (int3 0x140344196), fired by run e14s27 on the published base, and the shim answers that desc through GetResourceAllocationInfo at caller rva 0x344188. |
| D3D12Device11 slots with an implementation | 59 / 139 slots | 42% | Slots of D3D12Device11_Function_Table bound to a real sk_device_*/sk_object_* function. 15 of them still return E_NOTIMPL for cases the shim does not support (graphics PSO, some heaps, command lists); 84 are honest stubs. |
| Console PSO streams translated to a PC pipeline state | 48 / 48 streams | 100% | Every distinct graphics pipeline-state stream of the run walks to its declared size with zero unknown subobject tags. Translation and device creation are proven on the host; a run shows hr=0 only for streams whose shaders are in the DXIL cache, every miss is logged with its key. |
| All function-table slots with an implementation | 247 / 428 slots | 58% | Entries bound to a non-stub function across device, command queue, allocator, list, resource, heap, fence, root signature, pipeline state, query heap and command signature tables. |
| Shader records lifted to valid DXIL | 2676 / 26503 records | 10% | Records of shaders.rpf that lift to DXIL and pass dxc + dxv on their first hardware stage; 2471/2471 all stages equivalent on the CPU evaluator, 0 not equivalent, 205 not checked (202 export nothing to compare, 3 CS the evaluator refuses); PS alone 1913/1913. |
| Game Init compute shaders lifted | 42 / 42 shaders | 100% | The 42 compute shaders the runtime hands to CreateComputePipelineStateX at Game Init: dxc+dxv valid 42/42 and workgroup-equivalent 42/42 against the ISA reference. |
| Game Init compute PSOs with a binding plan | 42 / 42 PSOs | 100% | Compute PSOs whose user SGPRs are mapped to root signature parameters by binding_plan.py (s0..s3 driver, s4 descriptor table, then root constants) and whose RSRC2 user SGPR count matches that plan; cs_gate.py reports 0 plan_mismatch over the 42. The lifter consumes this plan on its GPU path (see the next measure). |
| Game Init compute shaders lifting through the plan | 42 / 42 shaders | 100% | The same 42 compute shaders lifted in GPU mode: no g_mem/g_out, one declared resource per plan slot (SRV/UAV texture, CBV cbuffer, b502 root constant), dxc+dxv valid 42/42 with each shader's root signature attached (-setrootsignature). The emitted RTS0 gives every ISA slot its own range (count 1, offset = slot); the blob is parsed back and checked per slot. Against the game signature the parameter kinds/order, per-kind base register, space and b502 match; the 22 static samplers are dropped and 30 shaders split a count-1 range per slot (reported per shader). Negative controls: shifted offsets -> 42/42 mismatch, a slot relabelled cbv -> 41/42. The CPU reference path is unchanged at 42/42 valid and 42/42 equivalent. |
| Decoder name/operand parity vs llvm-mc | 307 / 307 stages | 100% | Whole-stage parity of amdgcn.py against llvm-mc on the sampled corpus (101,513 instructions). Full-corpus parity is about one hour of CPU and is recorded as a limit. |
| Game Init compute PSOs with a PC pipeline | 42 / 42 PSOs | 100% | CreateComputePipelineStateX calls at Game Init whose shader became a PC compute PSO. The slot resolves every one of the 42 through the shared DXIL cache and PC CreateComputePipelineState accepts all 42 (S_OK 42 / E_NOTIMPL 0) because the PC root signature appends the lift's g_mem SRV t0 and g_out UAV u0 when the game signature lacks them. The kit binds that appended table to null raw views at Set*RootSignature and SetDescriptorHeaps (tests/lift_table_run.sh). |
| Visual coverage (pixels matching the console) | 0 / 100 percent | 0% | Share of pixels in a presented frame that match the console output. Stays 0 until a frame is presented; afterwards it tracks shader parity on the drawn passes. |

## How to read the percentages

They are not averages of each other and must not be summed. Boot gates measure how far the game gets before it stops; slot coverage measures how much of the graphics interface has a real function behind it; shader coverage measures the offline lifter on every record of shaders.rpf; visual coverage measures the picture. A high slot number with 0 % visual means the shim answers honestly but has not drawn anything yet.

## Updating

Change `coverage.json`, run `python3 tools/coverage.py --write` to render this page and refresh the slot counts, then `--check` to confirm the counts, the rendered page and the JSON formatting all match; commit both. A number without a source line is removed in review.
