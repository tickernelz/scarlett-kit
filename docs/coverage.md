# Coverage

One source for the numbers: [`coverage.json`](coverage.json). `tools/coverage.py` renders this page and recounts the two slot measures from the generated tables; the chart is a Mermaid xychart that GitHub draws natively.

```text
M0 boot gates passed | ██████████████████░░ 92%
D3D12Device11 slots with an implementation | ████████░░░░░░░░░░░░ 41%
All function-table slots with an implementation | ███████████░░░░░░░░░ 54%
Shader records lifted to valid DXIL | █████░░░░░░░░░░░░░░░ 23%
Decoder name/operand parity vs llvm-mc | ████████████████████ 100%
Visual coverage (pixels matching the console) | ░░░░░░░░░░░░░░░░░░░░ 0%
```

```mermaid
xychart-beta horizontal
    title "Coverage by measure (percent)"
    x-axis ['M0 boot gates passed', 'D3D12Device11 slots with an implementation', 'All function-table slots with an implementation', 'Shader records lifted to valid DXIL', 'Decoder name/operand parity vs llvm-mc', 'Visual coverage']
    y-axis "percent" 0 --> 100
    bar [92, 41, 54, 23, 100, 0]
```

Measured on 2026-12-01. Every number is counted from the tree (tools) or from a run log (gates). Nothing here is an estimate.

| Measure | Value | Percent | Definition |
|---|---|---|---|
| M0 boot gates passed | 11 / 12 gates | 92% | Each gate is an int3 in the game that fires when the shim answers wrongly; passed when the next gate appears. Gate 11 (the title asserts the high dword of SizeInBytes is 0, int3 0x140344196) stopped firing after run e14s27. Gate 12 (int3 0x145707B8C, a CreatePlacedResourceX1 whose console location is outside an active arena window) is active: run e14s45 reaches Game State Game Init, Frame 0, then stops there. |
| D3D12Device11 slots with an implementation | 57 / 139 slots | 41% | Slots of D3D12Device11_Function_Table bound to a real sk_device_*/sk_object_* function. 15 of them still return E_NOTIMPL for cases the shim does not support (PSO, some heaps, command lists); 84 are honest stubs. |
| All function-table slots with an implementation | 230 / 426 slots | 54% | Entries bound to a non-stub function across device, command queue, allocator, list, resource, heap, fence, root signature, pipeline state, query heap and command signature tables. |
| Shader records lifted to valid DXIL | 23 / 100 records | 23% | VS/MS records from shaders.rpf that lift to DXIL and pass dxc + dxv. Evaluator parity on those: 23/23. |
| Decoder name/operand parity vs llvm-mc | 307 / 307 stages | 100% | Whole-stage parity of amdgcn.py against llvm-mc on the sampled corpus (101,513 instructions). Full-corpus parity is about one hour of CPU and is recorded as a limit. |
| Visual coverage (pixels matching the console) | 0 / 100 percent | 0% | Share of pixels in a presented frame that match the console output. Stays 0 until M3 presents a frame; afterwards it tracks shader parity on the drawn passes. |

## How to read the percentages

They are not averages of each other and must not be summed. Boot gates measure how far the game gets before it stops; slot coverage measures how much of the graphics interface has a real function behind it; shader coverage measures the offline lifter on a fixed sample of 100 records; visual coverage measures the picture. A high slot number with 0 % visual means the shim answers honestly but has not drawn anything yet.

## Updating

Change `coverage.json`, run `python3 tools/coverage.py --check` to confirm the slot counts still match the tables (or `--write` to refresh them), commit both. A number without a source line is removed in review.
