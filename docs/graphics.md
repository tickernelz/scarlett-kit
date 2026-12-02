# graphics: the d3d12_xs.dll replacement

## What it replaces

The game (`game_scarlett_master.exe`) imports three names from `d3d12_xs.dll`:
`D3D12XboxCreateDevice`, `D3D12ConfigureVirtualMemoryX`, `D3D12SerializeVersionedRootSignature`
(the title's import table). Everything else runs through the object returned by
`D3D12XboxCreateDevice`, and a D3D12X object on Scarlett is **not** a COM vtable: the object stores
`m_pFunction` (offset 0) and each interface casts it to its own `*_Function_Table`
(`Table->Method(this, args...)`). Slot order = declaration order in `evidence/gdk/d3d12_xs.h`.

Evidence from the binary: at 0x14247870d the game does `mov rax,[rdx]` then `call qword [rax+0xd0]` -
`m_pFunction` is read from offset 0 and the slot is called through the table. The IID requested in
`D3D12XboxCreateDevice` (0x1461e0638) = `5405c344-d457-444e-b4dd-2366e45aee39` = `IID_ID3D12Device11`.

## Slot count (correction to the shared run log)

From compiling the official header with mingw g++ (`static_assert` in xbox_side/xbox_device.cpp):
- `sizeof(D3D12Device11_Function_Table)` = 1112 = **139** slots (not 129).
- `sizeof(D3D12GraphicsCommandList8_Function_Table)` = 1200 = **150** slots (not 133).
- Map of 289 slots -> PC: the device-list slot map kept with the review record (139 device + 150 list).

One object = one `m_pFunction` = one full table of the top version. A game holding
`ID3D12Device*` (an older version) reads the leading slots of the same table, because the struct is chained.

## XS object layout (from the header, not guessed)

The shim object **must** be the size of the concrete XS class, because the header inlines read object members directly:
- `IGraphicsUnknown` 16 (`m_pFunction` @0), `ID3D12Device11` 88 (`m_NullConstantBufferAddress` @16, `m_OutOfLineFlags` @24).
- `ID3D12CommandQueue` 24 (`m_Type` @16), `ID3D12CommandAllocator`/`DescriptorHeap`/`Resource` 16.
- `ID3D12GraphicsCommandList8` **1384** (`m_Type` @16, `m_Putter` @24, 296 bytes). The inline `DrawInstanced`
  (d3d12_xs.h:19414) reads `m_Putter.m_pCurrent < m_Putter.m_pLimit_Draw` without a slot call. The object is
  allocated zeroed, so `0 < 0` is false and the inline falls through to the `DrawInstanced` slot. With a 16 B object
  (round 1) the inline read outside the heap block. Test: `after inline DrawInstanced` in slot_order_test.
- `m_OutOfLineFlags = SK_DEVICE_FORCE_OUT_OF_LINE` (1) forces `DoInline()` false. Binary evidence (round 2,
  a correction to my own round reasoning): the inline descriptor path **does exist** in the binary; what decides is the game
  reading the flag at runtime. A disassembly of the title binary, 0x14247924f: `cmpb $0x0,0x18(%rcx); jne -> call *0x88(%rax)` (the
  CreateConstantBufferView slot); when the `jne` is not taken the game writes the 16 B descriptor straight to the handle
  (`mov %rax,(%r8); mov %rcx,0x8(%r8)`). Same shape at 0x14006ddf5. Offset 0x18 = `m_OutOfLineFlags`
  (static_assert ID3D12Device11 @24). A NO_DEBUG build has no `cmpb` here, so the flag is what forces the slot path.
  My scan details (764/124/511/198 slot call sites; 0 `movdqu` loops) remain correct as an inventory but are not the main proof.

## Two compilation sides, no shared headers

`d3d12_xs.h` refuses to be mixed with the PC headers (`#error` on `__dxgiformat_h__`, `_D3D11_H_`, etc.).

| side | includes | role |
|---|---|---|
| `xbox_side/` | `evidence/gdk/d3d12_xs.h` (INITGUID, `__in_ecount_opt` shim) | shim objects + full Function_Table + 3 exports |
| `pc_side/` | `pc_headers/d3d12.h` (symlink to SDK 10.0.26100, **without** `_MSC_VER`) | LoadLibrary d3d12.dll, wraps the PC objects |
| `neutral/` | no graphics header | its own structs + `sk_pc_api` vtable |

There is no static link to d3d12. No PC COM vtable is read on the xbox_side: the serialized blob is wrapped
through `sk_pc_api->blob_get_buffer/blob_get_size` and `serialize_versioned_root_signature`.

### Struct-return ABI on pc_side (round 2, blocker #1)

The SDK header picks its struct-return method declaration with `#if defined(_MSC_VER) || !defined(_WIN32)`.
mingw g++ **without** `_MSC_VER` takes the `#else` branch: `GetCPUDescriptorHandleForHeapStart(D3D12_CPU_DESCRIPTOR_HANDLE* RetVal)`,
the real Windows x64 ABI (result written to `*RDX`, that pointer returned in RAX). Defining `_MSC_VER`
makes g++ compile a return-by-RAX that is **wrong** for this method (round 1: garbage handle / page fault).
Disassembly of `sk_heap_get_cpu_start`: `lea 0x28(%rsp),%rdx; call *0x48(%rax); mov 0x28(%rsp),%rax`.
Same for `GetGPUDescriptorHandleForHeapStart`, `GetDesc` (heap/resource), `GetAdapterLuid`.

## Source layout

The device code of each side is one translation unit. Its `.cpp` file holds the headers, layout asserts and shared helpers, and includes its `.inc` fragments in order, so static helpers stay file-local and the build lists only the `.cpp` files. No hand-written file goes over 2000 lines (`tools/check-file-size.sh` fails CI) and the target is 1000. A new function goes into the fragment of its family, after the helpers it uses.

| File | Holds |
|---|---|
| `xbox_side/xbox_device.cpp` | headers, XS layout asserts, logging and stubs, generated slot tables, the object core (wrap, refcount, QueryInterface) |
| `xbox_side/device_create.inc` | device children: command queue, allocator and list creation, descriptor heaps, allocation info, committed resources, RTVs, feature support, QueryInterface of root signatures, fences, heaps, query heaps, command signatures and PSOs |
| `xbox_side/device_views.inc` | CBV, SRV, UAV, DSV and sampler creation, heaps, placed and reserved resources, fences, query heaps, command signatures, copyable footprints |
| `xbox_side/pipeline_state.inc` | graphics and compute pipeline state creation, `OpenExistingHeapFromAddress` |
| `xbox_side/arena_window.inc` | arena windows over xmem, window adoption, the arena readback probe, `CreatePlacedResourceX` |
| `xbox_side/arena_radv.inc` | the RADV identity window: the alias space declaration, the shown allocation backing, the full content fold before and after the copy, the sampled comparison of the window against the copy before the alias space declaration that refuses the identity path on any difference, the setup duration line and the unified memory proof line, opt-in with `SK_RADV_IDENTITY` |
| `xbox_side/arena_map.inc` | arena map: cover lookup, registration, page fill, the xg texture computer, copies from external memory |
| `xbox_side/arena_shift.inc` | the guest to PC page table: publish, withdraw, window release and the lock-free read |
| `xbox_side/arena_guest.inc` | `sk_guest_to_pc`: table fast path, cover fallback, refusal counters, the `SK_VA_SHIFT_ORACLE` comparison |
| `xbox_side/null_view.inc` | the null view rule: `ResourceLocation == 0` becomes a PC null descriptor for placed raw SRV and UAV |
| `xbox_side/arena_materialize.inc` | dirty tracking and materialized copies, placed raw views, X1 probes |
| `xbox_side/resource_placed.inc` | `CreatePlacedResourceX1`, top/bottom-of-pipe sync, display planes, `CreateCommittedResource3`/`X`, page pools, `CreateCommandQueueX` |
| `xbox_side/list_labels.inc` | command list draw, dispatch, copy and barrier slots, the label worker, `ExecuteCommandLists2X` |
| `xbox_side/list_state.inc` | pipe writes, barriers, queries, root parameters, vertex and index buffers, `ResetX` |
| `xbox_side/present.inc` | frame clock and frame events, the present window, queue `PresentX`/`Signal`/`Wait`, fence, heap, resource, root signature and PSO getters |
| `xbox_side/sk_frametime.inc` | per-window frame timing accounting and the `frametime v=1` log lines the frame-rate gate reads; the tick is read under the window lock so a thread that enters late cannot hand back an earlier tick |
| `xbox_side/xbox_exports.cpp` | the three exported functions |
| `pc_side/pc_d3d12.cpp` | PC headers and layout asserts, the d3d12.dll loader, device creation, flag and state translation, views, root signatures, PSOs |
| `pc_side/pc_resources.inc` | heaps, placed, committed and reserved resources, fences, query heaps, command signatures, footprints |
| `pc_side/pc_command_list.inc` | command list operations, barriers, the timestamp ring, fence, queue and resource calls, queue idle wait |
| `pc_side/pc_present.inc` | the DXGI factory, adapter name, present objects and copy, the `sk_pc_api` table |

## Neutral structs = per-field evidence, not size alone

Every struct passed as a raw pointer has **every field's offsetof** verified on **both** sides
against its official header (`SK_FIELD_XS` in xbox_device.cpp, `SK_FIELD_XS_PC` in pc_d3d12.cpp), plus enum values.
Two-header probe (tools: lay_xs/lay_pc, 2026-11-30): 0 differences for QUEUE_DESC, HEAP_DESC, HEAP_PROPERTIES,
RESOURCE_DESC, RTV_DESC (+ sub-structs TEX2D/TEX2D_ARRAY/TEX3D/BUFFER_RTV), CLEAR_VALUE, ROOT_PARAMETER1,
ROOT_DESCRIPTOR1, DESCRIPTOR_RANGE1, STATIC_SAMPLER_DESC, ROOT_SIGNATURE_DESC1, VERSIONED_ROOT_SIGNATURE_DESC.
Enum values XS == PC for DXGI_FORMAT, HEAP_TYPE, TEXTURE_LAYOUT, RESOURCE_FLAGS, descriptor heap type, RTV dimension,
command list type, D3D_ROOT_SIGNATURE_VERSION, heap flags, and 34 D3D12_FEATURE values (two-header probe, 2026-11-30).
`CheckFeatureSupport`: 33 FEATURE_DATA structs are size-identical XS == PC (static_assert on both sides) and pass through
a whitelist with a size check; `D3D12_FEATURE_DATA_D3D12_OPTIONS` **differs** (XS 64 B: it inserts
`D3D12_ASTC_PROFILE ASTCProfile` @44, PC 60 B) and is translated per field (`ASTCProfile = D3D12_ASTC_PROFILE_NOT_SUPPORTED`).
A feature outside the whitelist -> E_NOTIMPL + a one-line log.
Differences found and handled: `D3D12_RESOURCE_STATE_PRESENT` XS = 0x100000, PC = 0;
`GENERIC_READ` XS = 0x8C3, PC = 0x0AC3 -> `sk_map_resource_state` on the xbox_side before reaching PC.
`CheckFeatureSupport` data per `D3D12_FEATURE` has not been verified per field -> it is passed through raw only for
equal sizes (XS vs PC feature data structs are not offsetof-checked yet); this is recorded under "what is NOT done".

## Generator

`tools/extract_slots.py` -> `tools/slots.json` (name, return type, raw signature per slot, parent chain).
`tools/gen_tables.py` -> `xbox_side/generated/*.inc`: six tables (`sk_device11_table` 139, `sk_list8_table` 150,
`sk_queue_table` 38, `sk_allocator_table` 10, `sk_heap_table` 12, `sk_resource_table` 18) as nested
designated initializers, plus `sk_slots_proto.inc` (signatures copied exactly from the header, SAL stripped) and
`sk_tables.inc` holding **one thunk per slot** (`sk_stub_<Table>_<Member>`) with the exact header signature and
**no function-pointer cast** (the compiler checks the ABI of every slot).

Stub rules (R-quiet): a thunk decides the ABI class from the real type through the compiler
(`sizeof(RET) <= 8 && std::is_trivially_copyable<RET>` -> return in RAX; otherwise hidden pointer):
- HRESULT -> `E_NOTIMPL` + one log per slot (named).
- void with an `_Out_*` parameter (getter) -> log + `RaiseFailFastException` (never fills the result struct with zeros).
- void without an out parameter (command) -> one log per slot, return (nothing is faked).
- trivially-copyable return <= 8 bytes (including `D3D12XBOX_RESOURCE_BARRIER_ACTIONS` = `enum : UINT64`, 8 B) -> one log, neutral value 0.
- return > 8 bytes / non-trivial (`GetResourceAllocationInfo`, `GetCustomHeapProperties`, `GetPlacementDescX`, a state object's `GetDesc`) -> log + `RaiseFailFastException`
  (the hidden pointer is not written; round 1's `memset(ret,0,64)` overflowed the caller's stack and overwrote the list object).
One log per slot: a `static volatile LONG` flag per thunk (emitted by the generator) + `InterlockedCompareExchange`; implementation functions use the
`SK_LOG_ONCE` macro (function-local static flag). No scan on the hot path.

## Shim objects

```
struct sk_wrap { volatile LONG refs; sk_kind kind; sk_pc_object* pc; void* owner; uint32_t xs_flags; void* heap; uint64_t arena_address; void* mapped_data; };
```
(`xs_flags` = the original XS flag word for `GetDesc`; `heap` = the XS heap object for a placed resource, holding one ref; `arena_address` = the arena ResourceLocation; `mapped_data` = the last Map result.)
Allocated as `[sk_wrap][concrete XS object zeroed]`; `this` = the XS object, `sk_wrap_of(this)` steps back
`sizeof(sk_wrap)`. A single refcount (Interlocked). A child holds a ref on the owner device. `QueryInterface` accepts
every IID in that object's version chain (XS IID == PC IID). A queue/list `m_Type` is filled from the desc; `GetType` reads it back.

## Stage (b): what is already wired to PC (on top of stage a)

Device: CreateRootSignature; CreateConstantBufferView/CreateShaderResourceView/CreateUnorderedAccessView/CreateDepthStencilView/CreateSampler (XS desc == PC per field, 260-line probe);
CopyDescriptors; CreateHeap; CreatePlacedResource; CreateReservedResource; CreateFence (the `DSTORAGE_DEBUG_USE_AFTER_FREE` flag is rejected with E_INVALIDARG); CreateQueryHeap;
CreateCommandSignature (only indirect argument types that exist on PC); GetCopyableFootprints; GetAdapterLuid; OpenExistingHeapFromAddress; CreateCommandQueueX;
CreateCommittedResourceX (DCC default only -> RESOURCE_DESC); CreatePlacedResourceX (arena, see D7); CreateDescriptorHeap(SHADER_VISIBLE) is now passed through
(only the `SAMPLER_UNBOUNDED` type is rejected).
CommandList: ClearState(null), DrawInstanced, DrawIndexedInstanced, Dispatch, DispatchX (non-NONE flags that change semantics are rejected), DispatchMeshX (only without args/payload),
CopyBufferRegion, CopyTextureRegion(+X, decompress/sample-to-RGB flags rejected), CopyResource(+X), ResolveSubresource, IASetPrimitiveTopology, IASetIndexBuffer, IASetVertexBuffers,
RSSetViewports, RSSetScissorRects, OMSetBlendFactor, OMSetStencilRef, OMSetDepthBoundsX, SetPipelineState, ResourceBarrier (returns ACTION_NONE), ResourceBarrierX (pActions zero),
BeginQuery, EndQuery, ResolveQueryData, SetPredication, SetDescriptorHeaps, SetCompute/GraphicsRootSignature, SetCompute/GraphicsRootDescriptorTable, ...32BitConstant(s),
...ConstantBufferView/ShaderResourceView/UnorderedAccessView, SOSetTargets, ClearDepthStencilView, ClearUnorderedAccessViewUint/Float, DiscardResource, SetMarker, BeginEvent, EndEvent,
ExecuteIndirect, ExecuteBundle, ResetX (flags 0). CommandAllocator: Reset. Resource: Map, Unmap, WriteToSubresource, ReadFromSubresource.
CommandQueue: Signal, Wait, GetTimestampFrequency, GetDesc. New shim objects: ID3D12RootSignature (GetComputeDescriptorX E_NOTIMPL), ID3D12Fence (GetCompletedValue/SetEventOnCompletion/Signal
from PC; a completed value is **never** reported before it is observed), ID3D12Heap (GetDesc from PC), ID3D12QueryHeap, ID3D12CommandSignature, ID3D12PipelineState (GetCachedBlob E_NOTIMPL).
PSO: CreateGraphicsPipelineState(+X) -> **E_NOTIMPL + one log** (RDNA2 bytecode, D4); CreateComputePipelineStateX resolves the console DXBC through the shared DXIL cache and submits a PC compute PSO, `E_NOTIMPL` with a named reason on a miss (D4); CreatePipelineState (slot 86, stream) walks the console stream with `neutral/sk_pso_stream.h`, resolves the root-signature object and both shader blobs, translates the stream to PC subobjects (`pc_side/sk_pso.cpp`), resolves shader bytecode to translated DXIL by content key from `%SK_DXIL_CACHE%` (`pc_side/sk_dxil.cpp`) and submits it through `device_create_pipeline_state_stream`; a cache file is a 64-byte header (magic, header version, lifter version, source DXBC sha256, payload length) followed by the DXIL, and a file whose header names another source blob or another lifter is refused with a `dxil cache refused: <reason>` log instead of being used (`graphics/tools/dxil_cache.py` writes that header from the same layout; bump `SK_DXIL_LIFTER_VERSION` in `pc_side/sk_dxil.h` whenever the offline lifter changes its output); `S_OK` only after a real `ID3D12PipelineState`. A missing DXIL or an untranslatable component returns `E_NOTIMPL` naming the component.
Generator: 180 implemented prototypes, 191 stub thunks (stage a: 41 / 244). 11 Function_Table tables are emitted (6 from stage a + RootSignature 9, Fence1 13, Heap 9, QueryHeap 8, CommandSignature 8, PipelineState 14 slots).

## Stage (a): what is already wired to PC

Device: QueryInterface/AddRef/Release, GetPrivateData/SetPrivateData/SetPrivateDataInterface(null)/SetName,
GetNodeCount, CreateCommandQueue, CreateCommandAllocator, CreateCommandList + CreateCommandListX (DIRECT,
no initial state, Flags NONE), CheckFeatureSupport, CreateDescriptorHeap (non-shader-visible),
GetDescriptorHandleIncrementSize, CreateCommittedResource (BUFFER/TEXTURE2D 1-sample, HeapFlags NONE, state mapped),
CreateRenderTargetView, CopyDescriptorsSimple, GetDeviceRemovedReason.
CommandList: Close, Reset, OMSetRenderTargets, ClearRenderTargetView, GetType. CommandQueue: ExecuteCommandLists.
DescriptorHeap: GetCPUDescriptorHandleForHeapStart, GetGPUDescriptorHandleForHeapStart, GetDesc (from PC).
Resource: GetGPUVirtualAddress, GetDesc (from PC).

Note on GetDesc (two layers, do not mix them): the **slot** `D3D12DescriptorHeap_Function_Table::GetDesc` and
`D3D12Resource_Function_Table::GetDesc` is `void (self, OUT desc*)` (that is what the shim implements). The header's **inline method**
`ID3D12DescriptorHeap::GetDesc()` / `ID3D12Resource::GetDesc()` returns the struct with no arguments; it wraps the slot
(`GetDesc(this, &Desc); return Desc;`). A caller through the header uses the inline method; a direct slot caller uses the slot signature.
"XS GetDesc(void+out-param)" in the round-1 notes refers to the slot, not the method.

## Resource placement: buffers zero-copy, textures copied

The PC heap opened on the arena is a `SHARED | SHARED_CROSS_ADAPTER` heap (`flags 0xe1`), and vkd3d-proton accepts buffers only on it: a `TEX2D` there is `E_INVALIDARG` at every offset and format. Placement goes through three paths:

- `sk_device_CreatePlacedResourceX1` opens the heap on the xmem window that holds `ResourceLocation` (`sk_arena_open_for`) and places the resource there: zero-copy for a buffer. If the PC refuses a non-buffer desc, an MSAA resource (`SampleDesc.Count > 1`) is created on a device heap **without upload** (the guest bytes are a location token; the contents come from GPU work), and any other texture is copied through `sk_materialize_copy_pc`.
- `sk_materialize_location` (reached from `CreatePlacedRawShaderResourceViewX` and `CreatePlacedRawUnorderedAccessViewX`) adopts the committed region that holds a location the arena map does not know, opens one heap on its base and places the resource at `location - base` (`SK_PATH_ZERO_COPY`); when the PC refuses, `sk_materialize_copy_fallback` copies the guest bytes into a device resource (`SK_PATH_DEVICE_COPY`).
- `sk_refresh_external_entry` re-copies a `SK_PATH_DEVICE_COPY` entry when the write-watch baseline shows the guest wrote that location again.

A silent alias stays forbidden: a texture the window heap cannot hold is copied, never aliased.

## Arena readback (required before a frame can be trusted) - honest status

xmem builds an arena of physical pages in ordinary process RAM and exports `xmem_kit_arena_base/_size/_page_size/
_is_physical_address/_resolve`. The GPU half of UMA is this module's obligation: the D3D12 heaps/resources the shim creates must
stand on those arena pages so the GPU reads the same bytes the CPU wrote through the address returned by
`XMemMapPhysicalPages`. **Not implemented** in stage (a): `CreateCommittedResource` creates a driver-owned DEFAULT heap
(a separate copy, not an arena alias). Plan:
1. Windows: `ID3D12Device3::OpenExistingHeapFromAddress` / `CreateHeap1` + `D3D12_HEAP_TYPE_CUSTOM` with
   `CPUPageProperty = WRITE_BACK` on top of the arena (needs `VirtualAlloc2` `MemExtendedParameter` / a `D3D12ConfigureVirtualMemoryX`
   equivalent: `D3D12_VIRTUAL_MEMORY_CONFIGURATION` does not exist on PC; the nearest equivalent is a custom heap + placed resource).
2. Linux (vkd3d-proton): `VK_EXT_external_memory_host` / `VK_KHR_external_memory_fd` - vkd3d-proton supports
   `OpenExistingHeapFromAddress` when that extension is present; otherwise the honest fallback is a staged copy (CPU arena -> upload heap)
   recorded in this README with its cost (a memcpy per frame per buffer). A silent alias is forbidden.
3. Arena readback proof: a test writes a pattern from the CPU at the arena address and reads it back from the GPU (copy to readback); the bytes match.
   That test is written when the arena heap is implemented; until then a frame travelling through arena memory proves nothing.
Today (stage a) there is no frame - only a clear to a driver-owned render target.

## Stage (b): design decisions (written before implementation)

### D1. Shader-visible descriptor heap: passed through to PC, not imitated

XS has no descriptor memory the game can write freely: the game writes descriptors **only** through the `Create*View` /
`CopyDescriptors` slots **or** through the header inline path (`d3d12_xs.h:19414` ff.) that reads `m_OutOfLineFlags` (see "XS object layout").
The shim already forces `m_OutOfLineFlags = SK_DEVICE_FORCE_OUT_OF_LINE`, so every descriptor write goes through a slot.

**Correction (measured, 2026-12-02): the per-draw descriptor tables bypass the slots.** Two ring fillers, `0x4D9EFC0`
(graphics, called from `0x321D3` and `0x248C413`) and `0x4EEC8D0` (compute, from `0x248C7D3`), copy 32 bytes per descriptor
with `vmovups ymm` into a per-draw ring block without reading `m_OutOfLineFlags` (`evidence/text.asm` `0x144d9f055` and
`0x144d9f113`). The source is the descriptor slot the game passed to the `Create*View` slot: at `0x144d9ddf9` the per-view record's
`+0x18` field is the destination CPU handle, and the filler reads that pointer at `0x144d9f03f` and copies 32 bytes from it at `0x144d9f055`. The destination
offset is `(entry >> 11) & 0x7fe0`, so the ring is a 32-byte-stride array while vkd3d-proton stores a descriptor in 64 bytes.
Left alone, the ring would carry the first half of each descriptor at the wrong stride.

The kit installs a signature-checked detour (a 12-byte `mov rax, imm64; jmp rax` on each entry, trampolines replaying
`add rcx, imm` and jumping to the body) and, after the original runs, walks the same three descriptor sections
(`table + 0x0b/0x0d/0x0f` counts, entries at `table + 0x18`, view tables at `base + 0x40`, `+0x39c0`, `+0x540`).
Measured on a warm profile: `ring fill graphics: call=2 dest=0x8162de00 counts=2/0/0 records=2 handle=0x30163de00 sources=1 mirrored=1`,
one source inside the two-sided heap (`0x7fff1880` -> `0x7f1430ec08c0`), one source outside every registered span
(`0x0927c901`), which is counted and skipped, never guessed.

The ring block sits **inside** the two-sided descriptor heap arena, so the game's GPU handle for a ring table is
`pc_gpu0 + (dest - arena_base)` and its slots step by 32 bytes. The mirror therefore lives in the **same PC heap the game binds**:
`CreateDescriptorHeap(SHADER_VISIBLE, CBV_SRV_UAV)` reserves `SK_RING_WINDOW_SLOTS` (131072) descriptors after the game's range, and a
ring slot maps linearly to descriptor `count + (slot - window_start)`. A handle in the ring range translates to
`pc_gpu0 + 64 * (count + slot - window_start)`, which is a valid index of the bound heap, so vkd3d-proton's
`(uint32_t)ptr / 64` decode lands on the mirrored descriptor. A table is written only when every record's source is inside a
registered span and the whole table fits in one window (all-or-nothing, so a translated table never has a hole); a table outside
the window or with an unmapped source is skipped and counted.

The two root descriptor table slots (`SetGraphicsRootDescriptorTable`, `SetComputeRootDescriptorTable`) call
`sk_ring_table_handle`: a handle that names a mirrored slot is replaced by the mirror address, any other handle passes through
untouched. Both handle spaces are accepted (the ring destination's own arena address and the `pc_gpu0`-offset form), because
the game derives ring handles from arena addresses while normal tables use `GetGPUDescriptorHandleForHeapStart`.
The window is a single fixed range of `SK_RING_WINDOW_SLOTS` (131072) slots, centred on the first fill's table start (half a
window of headroom above it) and never moved again; the fill writes each record in a single walk and marks the slot range from
the table start to the last record only after every record has landed, so a table is never translated with a hole and a skipped
table (including one with no records) has that range unmarked before the handler returns. Record offsets are relative to the
table start and cannot be negative, so seeding the range with the start slot covers tables whose first record sits at a
non-zero offset. A separate process runs the suite with the first fill 22 slots below a window boundary and records past it, so
the centring is pinned by a test that fails when the window is aligned down instead. Measured ring extent so far: destinations at slots
728817..733048 with record offsets up to 513 slots, inside the window 663414..794486, so the reserve covers the measured extent
plus the largest record offset (1023 slots). `sk_descriptor_lookup` reads an immutable span snapshot
with acquire loads and no per-call lock.

Decision: `CreateDescriptorHeap(Flags = SHADER_VISIBLE)` is passed to PC; `GetCPUDescriptorHandleForHeapStart` /
`GetGPUDescriptorHandleForHeapStart` return the PC driver's handle untranslated. `SetDescriptorHeaps` is passed through.
Consequence (honest): the descriptor increment size **differs** between XS (RTV 16 B? not verified) and PC (vkd3d-proton: RTV 32, CBV/SRV/UAV 64).
Because the game **never** computes a descriptor address itself (always `handle + i * GetDescriptorHandleIncrementSize(...)`), the difference is transparent.
Evidence: the `slot_order_test` test creates a shader-visible CBV/SRV/UAV heap, calls `SetDescriptorHeaps`, and runs `ClearUnorderedAccessViewUint` with a GPU handle from that heap.

### D2. `D3D12XBOX_SHADER_RESOURCE_VIEW_DESC` / `D3D12XBOX_UNORDERED_ACCESS_VIEW_DESC` != PC

The Xbox variants (`D3D12XBOX_*_VIEW_DESC`) add `ResourceLocation`, `ImageFormat`, `MemoryType`, `TextureWarnLevelOfDetail`, `TexturePerfModulation`
after the PC fields, so the first 40 bytes of an Xbox view desc are the PC desc; `null_view.inc` and `arena_materialize.inc` pin that with
`offsetof` static_asserts on both sides. The slots that take them (`CreatePlacedShaderResourceViewX`, `CreatePlacedUnorderedAccessViewX`,
`CreatePlacedRaw*ViewX`) resolve `ResourceLocation` to a placed resource and pass the desc prefix, never the whole Xbox struct.

### D3. Barriers: XS states and flags with no PC equivalent are masked, not rejected

Two-header probe (2026-11-30, `tools/`): the 22 base `D3D12_RESOURCE_STATE_*` bits are **identical** XS == PC. Differences:
- XS `D3D12_RESOURCE_STATE_PRESENT = 0x100000`; PC `PRESENT = 0`, and `0x100000` = `RESERVED_INTERNAL_100000` -> mapped to `COMMON` (done, stage a).
- XS `GENERIC_READ = 0x8C3` (without `INDIRECT_ARGUMENT`); PC `0xAC3` -> mapped in `pc_side`.
- Nine `D3D12XBOX_RESOURCE_STATE_PRESERVE_*` flags (bits `0x02000000`..`0x40000000`) **do not exist** on PC. A state is mapped against a **whitelist** of public PC states
  (`0x3FFF | VIDEO_DECODE_{READ,WRITE} | VIDEO_PROCESS_{READ,WRITE} | VIDEO_ENCODE_{READ,WRITE} | RAYTRACING 0x400000 | SHADING_RATE 0x1000000` = `0x1EF3FFF`, from PC header names, see
  `static_assert(SK_XS_RESOURCE_STATE_PUBLIC_MASK == 0x1EF3FFFu)`); only `RESERVED_INTERNAL_*` and XS `PRESERVE_*` bits are dropped, with one log per value (`sk_pc_resource_state`).
  `dropped` is computed **after** PRESENT and GENERIC_READ are handled (round-2 review N3: the earlier false alarm `state 0x00100000` consumed the single log line). A transition whose mapped before == after is skipped (PRESENT -> COMMON on a COMMON resource, etc.).
- `D3D12XBOX_RESOURCE_BARRIER_FLAG_PREVENT_PIPELINE_FLUSH = 0x10000` does not exist on PC -> `sk_list_ResourceBarrier` copies each barrier into a 64-entry chunk array (stack), clears that bit and
  maps the resource pointer to the PC object; `BEGIN_ONLY`/`END_ONLY` stay (PC has them). The slot returns `D3D12XBOX_RESOURCE_BARRIER_ACTION_NONE` (the slot signature returns 8 B, not void).
  pc_side translates states per chunk and issues **one** `ResourceBarrier(n)` per chunk (round-1 review #4: previously one PC call per barrier). Numbers (`sk_barrier_bench`, median of 5 reps,
  median-of-medians across 3 alternating before/after rounds, same workload, RADV NAVI21 + vkd3d-proton cae8353ed): record n=256 **3.3 -> 1.8 us** (per round 4.9/3.3/3.1 vs 3.4/1.7/1.8);
  record n=1 0.3 -> 0.4 us, n=16 0.6 -> 0.7 us; submit+observe n=1 81 -> 74 us, n=16 70 -> 67 us, n=256 69 -> 66 us (all inside the noise; a 0.4-1 ms tail appears in both builds).
  Conclusion: not a bottleneck at this load; what changed is the number of vkd3d calls per slot call (n -> ceil(n/64)).
- `D3D12_RESOURCE_FLAGS` **differs in one value**: `RAYTRACING_ACCELERATION_STRUCTURE` XS = `0x80`, PC = `0x100` (XS `0x80` on PC = `VIDEO_ENCODE_REFERENCE_ONLY`); 0x100/0x200 on XS are
  `FORCE_HTILE/DCC/FMASK_TEXTURE_COMPATIBILITY` (PC 0x100 = RTAS). Other Xbox flags: `PREFER_INDEX_BUFFER 0x10000`, `PREFER_INDIRECT_BUFFER 0x20000`, `PREFER_PREDICATION_BUFFER 0x40000`,
  `PREFER_STREAM_OUTPUT 0x80000`, `DENY_*_COMPRESSION_DATA 0x100000/0x200000`, `ALLOW_DCC 0x400000`, `FORCE_TEXTURE_COMPATIBILITY 0x800000`, `DENY_*_COMPRESSION_{EXPCLEAR,PLANES,SMEM} 0x1000000..0x4000000`,
  `DENY_DEPTH_STENCIL_HTILE 0x80000000`. **The whole flag and state mapping lives in `pc_side`** (`sk_pc_resource_flags`, `sk_pc_resource_state`; PC constants static_asserted against the PC header);
  the xbox_side only sends raw XS numbers. Round-1 review, finding 1: the first version mapped on the xbox_side using `D3D12_*` names that still held XS values, so RTAS XS 0x80 was sent as 0x80
  (PC: `VIDEO_ENCODE_REFERENCE_ONLY`) and `GetDesc` returned raw PC flags. Now `sk_wrap::xs_flags` keeps the original XS flag word and `GetDesc` writes it back.
  Evidence: abi_probe `XS flags 0x00010084 reached the PC as 0x00000104`; slot_order_test `XS flags 0x00010084 come back from GetDesc as 0x00010084` (old build: `0x00000084`, test failed = negative control).
- `ResourceBarrierX`: `Flags = PREVENT_PIPELINE_SYNC (0x10000)` is ignored (no PC equivalent; PC always fully synchronizes through the layout transition);
  `pActions` (out) is filled with **zero** (`ACTION_NONE`), because the shim performs no flush/decompress: the caller reads
  `pActions` only to issue extra `FlushPipelineX`/`SyncTopOfPipeX`, all slots with no PC counterpart (stub, one log). This is not "pretending success".

### D4. PSO: RDNA2 bytecode becomes a PC PSO only through a resolved DXIL, never a fake

`D3D12_GRAPHICS_PIPELINE_STATE_DESC` / `D3D12_COMPUTE_PIPELINE_STATE_DESC` are XS == PC **per field** (static_assert on both sides), but
the shader inside is **RDNA2 machine code**, not DXIL. vkd3d-proton rejects it. Decision: a desc-form PSO is created only when the
shared DXIL resolver (`pc_side/sk_dxil.cpp`, the same one the stream form uses) returns a lifted DXIL for the exact source bytes;
otherwise `E_NOTIMPL` (no fake PSO). `CreateGraphicsPipelineState(+X)` still returns `E_NOTIMPL` (graphics goes through the stream
form, slot 86); `CreateComputePipelineStateX` resolves as below.

Compute, measured (run-20261201-223153, `SK_CS_DUMP`): at Game Init `CreateComputePipelineStateX` is called 42 times from one caller
(rva 0x247fe6d) with 42 distinct `CS.pShaderBytecode` blobs. Each blob is a DXBC container (`SFI0 ISG1 OSG1 PSV0 HASH DXIL PRIV`, the
`DXIL` chunk holds FSSM with GFX10 code) that is byte-identical (sha256) to one `im:CS_*` record of `shaders.rpf`, so the offline
lifter reads exactly the bytes the game passes. The game asks `DeserializeComputePipelineStateX` (slot 67, the console-finalized
program from the shader pack in the `shaders.rpf` tail) first and falls back to this call when slot 67 fails.

- `CreateComputePipelineStateX` resolves in this order: sha256 of the DXBC container (the probe) -> `sk_dxil_lookup` -> PC
  `CreateComputePipelineState` with the PC object behind the game's root signature. `numthreads` is read from the container's
  `PSV0` chunk (the same source the lifter emits it from; `FSSM+0x13C` agrees 42/42) and stored on the PSO wrapper for dispatch.
  A `ShaderLimits` extended desc has no PC equivalent: it is discarded and named in the per-shader log (`limits=discarded`);
  any other extended desc type is refused. The console `CachedPSO` blob is not passed to the PC (it names console-finalized code)
  and Xbox-only pipeline flags are masked to the PC set.
- One log line per distinct shader sha256 with the outcome (`result=S_OK` or `result=E_NOTIMPL reason=...`), then a running
  summary `CreateComputePipelineStateX: S_OK n / E_NOTIMPL m (cache_miss=... pc=... invalid=... extended=... wrap=...)` counted over
  distinct sha256. `rs sha256` is the sha256 of the root signature blob the PSO binds (`CreateRootSignature` records it per
  object); the 42 Game Init PSOs bind 2 distinct root signatures.
- The PC root signature behind every game root signature carries the lift's bindings: `CreateRootSignature` appends one
  descriptor table (visible to all stages) holding only the bindings the game signature lacks, SRV t0 space 0
  (`ByteAddressBuffer g_mem`) at table offset 0 and/or UAV u0 space 0 (`RWByteAddressBuffer g_out`) at table offset 1,
  so the game's parameter indices stay as they are. `device_create_root_signature` reports the parameter count including
  that table (`lift_params`, 0 when nothing was appended). `graphics/tests/rs_lift_bindings_test.cpp` creates a t0+u0
  compute PSO through this path against four root signatures, checks `lift_params`, and has raw-blob negative controls
  that PC must refuse.
- The kit binds the appended table. Every shader-visible CBV/SRV/UAV heap gets two PC descriptors after the ring mirror
  window (index = game count + 131072): a null raw SRV and a null raw UAV, so `g_mem` reads 0 and `g_out` stores are
  dropped. A list remembers the root signature of each bind point and the bound heap's table, and calls
  `Set{Graphics,Compute}RootDescriptorTable(lift_params - 1, table)` after `Set*RootSignature` and after
  `SetDescriptorHeaps`; `Reset` and `ClearState` forget it. The first bind and the first draw or dispatch that
  finds the table bound are logged once (`lift table: first graphics bind, root parameter N`); a draw or dispatch on an
  augmented root signature with no table bound logs `lift table: draw on an augmented root signature with no table bound,
  count=N` at the first and every 4096th. The bound path does no atomic work. Null views rather than the guest
  arena: the cached DXIL is the lifter's CPU-reference form, whose user SGPRs are seeded constants (`_rc(key, idx)` in
  shaders `lift/render.py`), so its `_ld`/`_st` addresses are not guest addresses; an arena UAV would let `g_out` write
  title memory at those addresses, and an unbound table reads whatever descriptors sit at the start of the heap.
  Evidence, host: `tests/lift_table_run.sh` drives the shim's device, heap, root signature and list slots and dispatches
  the t0+u0 shader on the PC list. With test descriptors in the kit slots the dispatch copies the kit SRV (`0xc0ffee11`)
  whether heaps are set before or after the root signature, and a game-owned t0 plus the kit's u0 copies the game SRV; the
  control that sets the root signature on the PC list directly reads heap slot 0 (`0x0bad0bad`). With
  `sk_lift_table_bind` neutralized the three kit cases fail. Evidence, game (fresh overlay profile, `VKD3D_DEBUG=warn`):
  `lift table: null raw SRV t0 and UAV u0 written at heap index 933888`, graphics `ok=14070 ... create_failed=0`, compute
  `S_OK 42 / E_NOTIMPL 0`, 0 `Failed to remap`, `lift table: first graphics bind, root parameter 1` and `lift table: first
  graphics draw with the table bound, root parameter 1`, and no `no table bound` line before the run ends at PresentX #16.
  Cost (`tests/lift_table_bench_run.sh`, shims from main and this change, quiet-round minima): DrawInstanced 82.4 vs
  81.2 ns, SetDescriptorHeaps + SetGraphicsRootSignature 72.9 vs 77.5 ns.
- Measured (run-20261202-180513, d3d12_xs 645a6ed0, DXIL cache lifter-27b6af3 1736 files): the 42 Game Init
  CreateComputePipelineStateX calls all became PC compute PSOs, `S_OK 42 / E_NOTIMPL 0 (cache=0 pc=0 ...)`, with 0 dxil-spirv
  `Failed to remap` lines, and the graphics summary stayed `ok=14070 ... create_failed=0`. Before (run-20261202-174508, d3d12_xs
  505a0b53, appending SRV t0 only): `S_OK 0 / E_NOTIMPL 42 (cache=0 pc=42 ...)` with 42 `Failed to remap UAV 0:0`.
- `SK_CS_DUMP=<windows dir>` (off when unset) also writes `calls.tsv` (call, caller rva, sha256, size, fresh, root signature sha256,
  extended descs, flags, cached blob size), `cs-<sha256>.bin` per distinct shader and `rs-<sha256>.bin` per distinct root signature.
  Lines are formatted under the probe lock and logged after it is released: logging under the lock changed the game's
  init outcome (exit 5 at System Init instead of exit 3 at Game Init, 2/2 runs each way).

### D5. Fences: passed through, Fence1 slots answered from a value cell

`ID3D12Fence` Function_Table: `D3D12Pageable` (8) + `GetCompletedValue` + `SetEventOnCompletion` + `Signal`. All three are passed to PC.
`CreateFence(Flags = D3D12XBOX_FENCE_FLAG_DSTORAGE_DEBUG_USE_AFTER_FREE = 0x80)` -> rejected with `E_INVALIDARG` (console debug flag);
`SHARED`/`SHARED_CROSS_ADAPTER`/`NON_MONITORED` are passed as-is (enum values XS == PC).
Every fence object carries the 13-slot `ID3D12Fence1` table, so `GetCreationFlags` (slot 11) and `GetGpuAddressX` (slot 12) are real whether the game asked for `ID3D12Fence` or `ID3D12Fence1`:
`GetCreationFlags` returns the flags the object was created with; `GetGpuAddressX` returns the host address of a per-fence 64-bit cell that starts at `InitialValue`.
The cell is raised monotonically with a compare-exchange loop by `Signal`, by `GetCompletedValue`, and by the completed value the PC fence reports after `SetEventOnCompletion` and a queue `Signal`/`Wait`. The fence carries the cell inside its own allocation, so there is no side table to outlive a released fence.
A queue `Signal` whose value the cell has not reached also puts the fence on the label worker's watch list (one entry per fence holding a reference and the highest pending value) and registers the worker's wake event with the PC fence through `SetEventOnCompletion`. On every wake the worker raises each watched cell to the PC fence's completed value and drops the entry, with its reference, once the highest value is reached. The cell therefore moves when the GPU finishes, as the console's GPU write does, without any further fence call. A fence that is later signalled with a lower value keeps its entry until the higher value completes; a refused `SetEventOnCompletion` falls back to a 1 ms poll for that fence and logs once per occurrence class.
Why the watch: the game's fence wait (game rva 0x4fb0ad0, reached from 0x4fb0ac4) calls `GetGpuAddressX` once and then only reads the cell between `monitorx`/`mwaitx` (D9) until it reaches the 56-bit target. Before the watch, the cell moved only when some thread called into that fence, so the wait ended only if another thread happened to: run `run-20261202-174508.log` (dll `505a0b53`) saw the cell move from 0x19 to 0x2d during the spin and reached `PresentX #32`, while `run-20261202-180513.log` (dll `645a6ed0`) spun on `cell=0x2` past `mwaitx ... count=1000000` after `PresentX #2` until the 600 s timeout.
`tests/fence1_slot_test.cpp` reproduces that wait: the queue waits on a gate fence, the fence is queue-signalled to 3 and 4, the gate opens from the CPU and the test reads only the cell. On dll `645a6ed0` the cell stays 0x0 (2 of 2 runs fail); with the watch it reads 0x4 (2 of 2 pass).
Real runs on one overlay copy, `GATE_RUN_TIMEOUT=600`, last `PresentX` and how the run ended:

| dll | runs | stalled in the fence wait | last `PresentX` per run |
|---|---|---|---|
| `645a6ed0` (main) | 4 | 2 (`cell=0x2`, `mwaitx` past 1000000, timeout) | #2, #32, #16, #2 |
| `b5232307` (watch) | 7 | 0 | #4096 (still running at 600 s), #16 x5, none (System Init) |

In the watch run that reached #4096 the same wait starts at `cell=0x2` and the cell moves to 0x3, 0x10 and 0x1b while the game spins. The runs that stop at #16 or #32 end with exit 3 on the game's own `int3` at 0x1443AD94E (minidump exception `0x80000003`), on both dlls; the System Init run ends with exit 5 on an access violation at 0x142215C35 that the old dll also hits. Neither is a fence wait.
Queue `Signal` cost with a rising value (`tests/fence_hotpath_bench.cpp`, the path that registers a watch, 20,000 calls, alternating dlls on a loaded box): main 8.4-19.8 us per call, watch 3.2-16.5 us; the spread is larger than any difference, so the watch costs no measurable time next to the vkd3d submit.
Why: a run on 2026-12-02 faulted in `sk_iid_is_rootsig` on `riid=0x2`. The game calls slot 12 on a fence (game rva 0x4fb0aef, `mov (%rcx),%rax; call *0x60(%rax)`), the fence object only carried the 11-slot fence table, and slot 12 read past it into the next table in `.rdata`, `sk_rootsig_table[0]`; the game's fence-value argument `0x2` was then dereferenced as a REFIID.
Measured after the fix in the run logged as `run-20261202-065924.log`: `GetGpuAddressX: cell=0x2fd0e8 value=0x2 [caller rva 0x4fb0aef]`.
`tests/fence1_slot_test.cpp` builds a real device and fence and calls `GetGpuAddressX`/`Signal`/`GetCreationFlags`: it faults on dll `62c79185` (execute of slot 12 past the table) and passes on the fixed dll.

### D7. Arena readback: alias the arena only when a GPU read proves it (revised after measurement, not guessed)

Measured facts (2026-11-30, this box: RADV NAVI21 VK 1.4.354, vkd3d-proton cae8353ed, GE-Proton11-14 / Wine 11.0 Staging):
- xmem arena (`xmem/xmem_kit.c:179`, now split under `xmem/`, see its DESIGN.md section 16) = `CreateFileMapping2(INVALID_HANDLE_VALUE, PAGE_READWRITE, SEC_COMMIT)` + `MapViewOfFile` (64 MB with `XMEM_KIT_ARENA_MB=64`). The CPU address is valid and writable.
- `D3D12ConfigureVirtualMemoryX` fills the graphics range = the arena exactly (test: `0x3880000..0x787ffff matches arena: 1`).
- `OpenExistingHeapFromAddress(arena)` **succeeds** (`hr=0`), heap `GetDesc`: `size=67108864 type=CUSTOM(4) cpuPage=WRITE_BACK(3) pool=L0(1) alignment=65536 flags=0xe1`.
  `0xe1 = ALLOW_ONLY_BUFFERS | SHARED | SHARED_CROSS_ADAPTER` - exactly `device.c:7565` of vkd3d-proton (`heap_desc.Flags |= SHARED | SHARED_CROSS_ADAPTER` when `VK_EXT_external_memory_host` is present).
- vkd3d `resource.c:4633 d3d12_resource_validate_heap`: a resource on a `SHARED_CROSS_ADAPTER` heap **must** carry `D3D12_RESOURCE_FLAG_ALLOW_CROSS_ADAPTER` (0x10, identical XS == PC), otherwise `E_INVALIDARG`.
  The shim adds that flag to the desc it passes to PC only for arena resources (`sk_map_resource_desc(..., on_arena_heap = true)`).
- With that flag, `CreatePlacedResourceX(arena)` returns `S_OK` **but the GPU reads zeros** (the readback probe reports identical=0 got=0x00000000). The vkd3d log explains:
  `warn:vkd3d-proton:vkd3d_import_host_memory: Failed to import host memory, hr 0x8007000e` and
  `warn:vkd3d-proton:vkd3d_try_allocate_device_memory: Failed to allocate 67108864 bytes on memory type 10, vr -1` (then type 5, `vr -1`).
  vkd3d then takes `resource.c:4659` ("Placing resource on heap with no memory backing it. Falling back to committed resource.") = a **separate copy**, and `Map` still returns the arena address
  (the heap's host_ptr), so a CPU-vs-CPU check through `Map` **misleads** (`pc: arena alias check ... identical=1` in abi_probe is not proof of a GPU alias).
Design decision (round 2, after findings 2, 3 and 10):
1. **The shim proves the alias once per process with a GPU read** (`sk_arena_alias_probe`): save the first 4 KB of the arena, write a pattern from the CPU to the arena address, `CopyBufferRegion` arena -> readback,
   wait on a fence, `memcmp`, then **restore** those 4 KB. It runs from `D3D12XboxCreateDevice` (`sk_arena_open`) through `InitOnceExecuteOnce` (heap + one-block probe): a second thread waits
   for the first to finish; no more silent `E_FAIL` and no double probe. If xmem is not loaded when the first device is created, `sk_arena_open` returns `nullptr` **without** locking; the final
   decision is taken on the first device created after the arena exists. The arena heap belongs to that device (`sk_arena_owner_device`); `CreatePlacedResourceX` from another device -> `E_FAIL` (a D3D12 heap is not cross-device).
   A 30 s fence timeout during the probe -> `RaiseFailFastException` (the object is not released while the GPU may still be using it). The arena heap is held by the shim for the process lifetime (one object, never released).
2. **Alias proven** -> `CreatePlacedResourceX` in the arena works (`CreatePlacedResource` on the arena heap + `ALLOW_CROSS_ADAPTER`, mapped in pc_side).
3. **Alias not proven** -> `CreatePlacedResourceX` returns **`E_FAIL`** + one log per message. No silent staged copy.
4. **A staged copy (CPU arena -> upload heap) is NOT implemented**: it needs a correct synchronization point (CPU finished writing -> copy before `ExecuteCommandLists`), which is only available by hooking
   `XMemMapPhysicalPages`/`XMemTransferMemory`/`ExecuteCommandLists` + dirty-page tracking - a design decision of its own (see "what is NOT done"). Cost if chosen: one memcpy per dirty buffer per submit
   + one upload heap the size of the buffer; without dirty tracking = the whole arena (64 MB+) per submit.
5. The vkd3d arena heap allows **buffers only** (`ALLOW_ONLY_BUFFERS`, flags 0xe1): a texture in the arena fails `E_INVALIDARG` even if the alias is proven (recorded under "what is NOT done").
6. `GetGPUVirtualAddress` on an arena resource is **not** the arena CPU address on PC (`0xffff800102400000` vs `0x3880000`); on Scarlett UMA the two are identical. A game relying on the identity
   `XMemMapPhysicalPages`-address == GPU-address does **not** work through this path on PC; that is a consequence to accept or to solve in the xmem layer, not in d3d12_xs.
Status on this platform: **no GPU-visible arena** (evidence: `slot_order_test` arena readback block, `CreatePlacedResourceX hr=0x80004005`). A likely cause of `-1` (not proven): winevulkan does not forward
`VkImportMemoryHostPointerInfoEXT` for `MapViewOfFile`, or RADV rejects the memory type vkd3d picked. Outside this kit's scope; it needs a direct `VK_EXT_external_memory_host` experiment (a small Vulkan script) before D7 changes.

### D8. Present: options and recommendation (path A proven by a host test; the game's frame source is WAITING FOR A DECISION)

From the header (not a guess): Scarlett presentation is **not** a DXGI swap chain. There is a `D3D12CommandQueue_Function_Table::PresentX` slot
(**flat 32 of 38**, offset `+0x100`; own 24 of 30; `d3d12_xs.h:21658`) with the signature `(pQueue, PlaneCount <= D3D12XBOX_PRESENT_PLANES_MAX=2,
const D3D12XBOX_PRESENT_PLANE_PARAMETERS* pPlaneParameters, const D3D12XBOX_PRESENT_PARAMETERS*)`. One plane = a frame-pipeline `Token` + `ResourceCount` +
`ID3D12Resource** ppResources` + `pSrcViewRects` + `pDestPlacementBase` + `ColorSpace` + `ScaleFilter` + extended descs + flags.
One plane = the game hands **already rendered resources** to the queue; the console compositor does scanout/compose.
From the binary (a disassembly of the title binary, re-read 2026-11-30; slot map section 1/3 after the flat-index correction), with the game's global queue `0x148759ff8` the game calls **only**:
- `+0xb8` `SuspendX(0)` (0x14249009f) and `+0xc0` `ResumeX()` (0x1424900b4), in that order, inside the frame helper `0x142490080`, then `ScheduleFrameEventX(DISPLAY_FLIP)` (0x1424900e3);
- `+0x100` `PresentX(PlaneCount=0, NULL, NULL)` in two **shutdown** functions only (0x14248b68a, 0x14248d847);
- `+0x90` `GetTimestampFrequency`, `+0x10` `Release` x5.
There is **no** `PresentX` call-site with `PlaneCount >= 1`, and the frame helper does not call `PresentX`. Correction: an earlier version of this section said
`PresentX` = "slot 24 / offset 0xC8" (wrong - that is `ResumeX`; cause: `gen_slot_map_doc.py` used its own indices without the 8-slot parent chain).
Options:
- **A. Blit into a PC swap chain inside `PresentX` (IMPLEMENTED, proven by the host slot-map test for `PlaneCount>=1`).** The shim creates `IDXGIFactory4` +
  `CreateSwapChainForHwnd(HWND)` flip-model (2 buffers) on its own DIRECT queue, then per frame: the game queue signals a persistent fence and the present queue waits on it
  on the GPU, `CopyResource` into `GetBuffer(GetCurrentBackBufferIndex())` (the source must already be `COPY_SOURCE` or `COMMON` - the shim does not barrier the source), the
  present queue signals a second persistent fence that the game queue waits on before it may overwrite the plane, `Present`. The CPU waits only when a per-buffer command
  allocator is still in flight, and before `ResizeBuffers` (whose result is checked; a format change also resizes). `PlaneCount=0` keeps the last presented frame on screen and
  presents nothing (a `Present` without a copy would flip to a back buffer that never received that frame), `E_FAIL` if no plane ever arrived. Every power-of-two `PresentX` and every failed one logs `PresentX #<n> hr=<hr>`.
  Cost: one copy per plane per frame. Scaling != 1:1 needs a fullscreen shader from the lifter.
- **B. A real XS `IDXGISwapChain`.** Does not exist: the game does not import `CreateDXGIFactory*` (the title's import table). Not viable.
- **C. No present (offscreen).** Useful for lifter tracing; not the target.
- **D. Present through a heuristic `ExecuteCommandLists2X(Token, Flags)`.** It carries no resource; the shim would have to guess the plane resource. Fragile; rejected.
Measured conclusion: path A works, but **the game never hands a plane to `PresentX`** - so A is never triggered by the game. The game's frame source has not been
found (see E3). A stays the recommendation for plane-carrying calls, and the frame source without a plane needs **its own decision**.

### D9. Illegal instructions: clzero is emulated, and the fence wait is patched once to a bounded wait

The host CPU is an Intel i5-12600K; Scarlett code uses AMD-only instructions. `sk_cpu_illegal_instruction` (`xbox_side/sk_fast_wait.cpp`, installed from `DllMain` unless `SK_CPU_SHIM=0`) catches `EXCEPTION_ILLEGAL_INSTRUCTION`:
- `0f 01 fc` clzero: zero 64 bytes at `RAX` when that range is committed writable, otherwise skip it and log up to 3 times; `Rip += 3`.
- the game's fence-wait helper (`0x144fb0bd7` monitorx, `0x144fb0c00` mwaitx): the two call sites are patched once, so the loop never pays a trap. monitorx's three bytes become `nop nop nop` and the six bytes from mwaitx through the `mov (%rdi),%rdx` after it become `jmp rel32; nop` to `sk_fast_wait_site`, which snapshots the cell at `RDI` itself (the game has already overwritten `RDX` with `cell - target` at `0x144fb0bed`, so the incoming `RDX` is not the monitored value), polls it with `pause` until it moves or the EBX timeout elapses (TSC ticks, MWAITX timer bit `ECX[1]`, clamped by `SK_FAST_WAIT_TICKS`, default 2000000), re-executes the skipped `mov (%rdi),%rdx` and jumps to `0x144fb0c06`.
- the installer thread resolves the image, checks both six-byte signatures and places the far stub before it suspends anything; the suspended window contains only `VirtualProtect`/`memcpy`/`FlushInstructionCache`. After each `SuspendThread` it reads the thread context and moves a `Rip` that landed inside the rewritten bytes back to the site start (`mwaitx`) or past it (`monitorx`); if any thread cannot be opened or stopped the patch is abandoned and the trap path stays. The far stub is 14 bytes, `jmp qword ptr [rip+0]` plus the absolute address, so it touches no register, and its page is dropped to `PAGE_EXECUTE_READ` after the write.
- the handler recognises the two sites by address, not by the bytes under `Rip`: a trap at the mwaitx site writes `RDX = *(u64*)RDI` and resumes at `0x144fb0c06`, so a thread that entered the handler just before the patch cannot resume inside the new `jmp`; a trap at the monitorx site resumes at `+3`.
- any other monitorx/mwaitx execution does `Rip += 3`, no sleep; for monitorx the helper hands the watched address and `RSI` to `sk_fence_wait_seen` and logs a one-second wait line (the loading-stall diagnostic).
Everything is off with `SK_CPU_FAST_WAIT=0`; `SK_FAST_WAIT_DELAY` holds the installer back that many milliseconds after `DllMain`. The file on disk is never written: the patch goes to the mapped image's private page.

Each emulation logs at counts 1, 2, 3, 10, 100, ... 1000000 with the fault rva and the caller rva (unwound from the context with `RtlVirtualUnwind`); monitorx adds the target and the cell value it reads, mwaitx adds the hint, ECX and EBX it was given. A sampler thread logs `cpu shim stats` every two seconds while any counter moves: the trap counters, and the fast wait's call, changed and timeout counters, all cumulative.

Host test `tests/cpu_shim_test.cpp` spawns children that execute the raw bytes (an RWX page for monitorx and mwaitx, plus one inline copy inside the exe so the caller-rva unwind is exercised); its exe does not carry the call-site signature, so the installer logs `sites do not match this image` and the trap path stays. `tests/fast_wait_test.cpp` proves the wait semantics on a threaded pattern (value changed before the wait, value changed 333 us after it started, a 1 ms timeout with no writer, the 2M-tick cap) and drives the site stub itself with an in-test landing label that checks RAX/RCX/R8-R11 and the flags across the call; `-DSK_FAST_WAIT_NOOP` makes the wait return immediately and `tests/run.sh` fails unless that control exits non-zero. `--stress N` builds a private page with the same two signatures, spins a thread through the trap path and patches it from another thread N times, checking every round completes; `tests/run.sh` also runs `-DSK_FAST_WAIT_LEGACY -DSK_FAST_WAIT_NO_CTXFIX` (the handler and suspension of the first patch attempt) on the same stress and fails unless it dies: on this box it exits non-zero with `Unhandled exception: illegal instruction` at a patched site, which is the failure the stress test exists to catch.

Measured on one run of this tree (log `run-20261203-054259.log`, 100 s, patch deferred to 40 s so both paths ran in the same process):
- trap path, before the patch: monitorx 1,804,859 and mwaitx 1,804,593 traps, 89,912 monitorx per second (about 180k trap dispatches per second), the hot game thread at 96.3% CPU.
- fast path, after the patch: both trap counters frozen, 21,273,616 wait calls in 56.3 s = 234,700 per second, 459 of them returned because the cell moved and 21,273,157 on the 1000-tick timeout, the same thread at 97.4% CPU.
- phase frametime before 55.9 ms/frame (1000/55.9 = 17.9 fps, 703 presents), after 51.7 ms/frame (19.3 fps, 786 presents): the same loop, so the wait path changes no timing. A later run on the merged tree (log `run-20261203-062603.log`) installed against 61 suspended threads, froze the trap counters at 2,058,658 and kept presenting. The thread stays near one core because it is a spin either way; what disappears is the 89,912 per second round trips through Wine's segv handler and the syscall dispatcher.

The first pass (dll `e437f89b`, log `run-20261202-074424.log`) is kept in `notes.md`: it measured the trap emulation itself (`exit=3`, the fence cell `0x2fd138` advancing `0x5 -> 0x7 -> 0xb`).

### D10. `ResourceLocation == 0` is a null view: a real PC null descriptor, never an unwritten slot

The game deliberately creates views with no resource behind them (the run below sends 8: six `R32_FLOAT` and two `R9G9B9E5_SHAREDEXP`,
all `TEXTURE2D`). On the console that is a valid null descriptor: reads return 0 and every bind stays legal. The kit used to leave those
slots unwritten, so a draw later bound whatever the PC heap held at that offset (undefined rendering or a GPU fault once the PSO wall falls).

Decision: `CreatePlacedRawShaderResourceViewX` and its UAV sibling treat `ResourceLocation == 0` before any arena lookup and call
`CreateShaderResourceView` / `CreateUnorderedAccessView` with a NULL resource and the caller's format, dimension, mip and array fields.
The image table also asserts the desc prefix, so no console field leaks into the PC call. Counters log one line per kind (call 1, then
every 64), never one per view. A non-zero location that is not in the arena map keeps the old honest failure: no write, one counted line,
and the bind-time `unfilled descriptor used` report stays as the alarm. A desc the PC cannot accept (unknown format, invalid dimension,
a UAV counter location without a resource) also stays an honest failure: the slot is registered as unfilled so the alarm still fires.

DSV with `ResourceLocation == 0` would be a separate case: PC has no null DSV, and the measured run never creates one (every
`CreateDepthStencilView` line carries `resource=object`), so no resource is invented for it.

Evidence, host: `tests/null_view_run.sh` builds `tests/null_view_test.cpp` and `tests/null_view_cs.hlsl`, creates the shim device, writes a
null SRV through the Xbox slot and reads it with a compute shader. The shim cannot create a PC compute PSO yet (D4), so the test creates the
PSO, root signature, queue and readback on the same PC device the shim owns. Results: a real `R32_FLOAT` texture reads 2, a null `R32_FLOAT`
SRV reads 1 (all four components 0), a null `R9G9B9E5_SHAREDEXP` SRV replacing it reads 1, a real texture put back reads 2, an unmapped
location `0x12345000` leaves that texture untouched (reads 2, "NOT IN ARENA MAP, not written"), and a null `R32_UINT` BUFFER UAV bound at
`u0` keeps the dispatch running (its writes are discarded). Device removed reason 0, 0 `unfilled descriptor used` lines.

Evidence, game (warm-profile run `run-20261202-104805.log` on the build box, d3d12_xs `f9f14874`): `unfilled descriptor used` goes from 5
(`run-20261202-094729.log`, `8cd7a8db`) to 0, `null view: CreatePlacedRawShaderResourceViewX location 0 fmt=67 dim=4 wrote a null descriptor`
appears, no null view is refused, and nothing else moves: `translation blocked` stays 50,468, the present lines reach `PresentX #32` (the
baseline log's last line is `PresentX #16`), `exit=3`, `Game State: Game Init`. A cold-prefix run of the same DLL (`run-20261202-103843.log`)
also reports 0 unfilled and 50,468 blocked. The build is reproducible (two runs, same DLL `f9f14874`, same `.text` `ffb2495c`).

### D11. Console primitive topologies: mapped by name, emulated, or refused with a log line

The GDKX header (`d3d12_xs.h`, `D3D_PRIMITIVE_TOPOLOGY` and `D3D12_PRIMITIVE_TOPOLOGY_TYPE`) adds five topologies and two pipeline topology types that PC D3D12 does not have. vkd3d-proton turns an unknown topology into a point list (the default case of `vk_topology_from_d3d12_topology`), so forwarding them draws the wrong primitive. `graphics/neutral/sk_topology.h` holds the map; both sides pin the values with `static_assert`.

| Console value | PC path |
|---|---|
| `TRIANGLEFAN` (6) | native: the PC header has the same value |
| `RECTLIST` (17) | `TRIANGLELIST`; the pipeline (type `RECT`, 19) gets a geometry shader that emits v0 v1 v2 and then the corner opposite the longest edge mirrored (`b + c - a` for every float output), so the fourth vertex is derived after the vertex shader as on the console |
| `LINELOOP` (18) | `LINELIST` indexed through a kit index pattern: segments `i, i+1`, then `n-1, 0` |
| `QUADLIST` (19) | `TRIANGLELIST` indexed through the pattern: `0 1 2, 0 2 3` per quad (pipeline type `QUAD`, 32, becomes `TRIANGLE`) |
| `QUADSTRIP` (20) | `TRIANGLELIST` indexed through the pattern: `0 1 3, 0 3 2` per quad, two vertices per step |
| anything else outside the PC set | refused: not forwarded, draws under it skipped, one log line per value |

The quad and loop orders follow Mesa's `u_indices_gen.py` with the first vertex as provoking vertex (the D3D rule); the rect corner rule follows RADV's rect-list vertex order and Xenia's longest-edge choice. The pattern buffer (16384 primitives per section, one upload buffer per device) serves `DrawInstanced` only; the title's index buffer view is restored after each emulated draw. `DrawIndexedInstanced` and draw-type `ExecuteIndirect` under a quad or loop topology are skipped with a log line, because their indices or arguments come from the title or the GPU and would have to be expanded first.

The rect geometry shaders live in the DXIL cache, one per distinct VS output signature, keyed by `SKRECTGS` followed by the VS's `OSG1` chunk. `graphics/tools/rect_gs.py` writes them (`dxil_cache.py` calls it after a build, `launcher.sh build` calls it on a reused cache without a `.rect-gs` stamp) and refuses any whose compiled input or output signature differs from the VS output. A rect pipeline whose VS has no geometry shader in the cache is refused (`rect_gs_missing` in the translate summary). Integer and `nointerpolation` outputs of the second triangle take the first vertex's value; a float output that the pixel shader reads as `nointerpolation` takes the value of the second triangle's first vertex, because the VS signature does not say how the pixel shader interpolates.

Evidence: `make -C host check` (every value, the index orders, chunking, refusals), `graphics/tests/pso_translate_test.cpp` (type rewrite, GS appended or filled, refusals) and `graphics/tests/rect_gs_run.sh <runtime dir> <run dir>`, which draws three rects with the corner at v0, v1 and v2 through vkd3d-proton and requires every pixel covered with the exact attribute, requires the same draw with back-face culling to keep or cull each rect whole as its input winding says (a geometry shader that emits the derived triangle with the opposite winding fails it), and requires the draw without the geometry shader to fail (it covers 120 of each rect's 256 pixels).

## The host test follows the shape of the game's calls

The host test (`tests/host_present_test.cpp` + `host_present_run.sh`) reproduces the game's call shape slot by slot, so a shim regression shows up without the game.
The full per-slot map is kept with the review record (the host slot map and the xbox-side slot map); the raw run logs are kept outside this repository.
What the test proved, in the order it was built:
- Host slot map: 38/38 queue, 139/139 device, 150/150 list slots decoded to matching symbols (cross-checked against the built DLL tables).
- Clear + present on RADV: a 640x360 solid `#00BFBF` screenshot equals clear (0, 0.75, 0.75).
- E1 `GetCustomHeapProperties` numbering, E4 `SyncTopOfPipeX`/`SyncBottomOfPipeX` as real ALL->ALL barriers, E7/E9/E10 `CreatePlacedResourceX1` real, E13 two-sided descriptor heap
  with the arena address reported to the game, E14 display plane (a PC texture behind an identity arena block), and the lazy page-pool cookie for `RegisterPagePoolX`.
Each claim above is backed by a raw log kept outside this repository and by a two-build sha256 in the same directory.

## Present path and frame clock (three defects, host-tested)

The first real `PresentX` (3840x2160, 3 swap chain images) exposed three present-path defects that only show once frames carry content.
`tests/present_path_test.cpp` (run with `HP_TEST=present_path_test tests/host_present_run.sh <vkd3d-proton dir> <run dir>`) checks each one through the shim, the way the game
calls it; the runner sets `VKD3D_DEBUG=warn` and fails on any vkd3d-proton `never been rendered` warning.

| Defect | Test | Before (main `bf2c7c8`) | After |
|---|---|---|---|
| The copy always went to `GetBuffer(0)` while vkd3d-proton rotates the user index every `Present`, so every second frame showed a buffer that was never written | 8 `PresentX` with a different clear colour each; the window is captured after each | 4/8 frames show their colour, odd frames black, 4 `never been rendered` warnings | 8/8, 0 warnings |
| `PresentX` waited on the CPU for the game queue to go idle, then again for the copy, so frame time was CPU + GPU instead of max(CPU, GPU) | `PresentX` right after 72 ms of queued GPU copies; then a poison clear of the plane, which must not reach the screen | `PresentX` took 72.72 ms | 0.05-0.13 ms (3 runs), presented colour correct, poison not shown |
| `WaitFrameEventX` rescheduled to `now + interval` with `Sleep(1)`, one clock for every event type, and a token-on-timeout poll of `ORIGIN` pushed the flip deadline | Game pattern at 30 Hz: poll `ORIGIN` (timeout 0, token on timeout), 10 ms work, wait `DISPLAY_FLIP`, 5 ms present; 300 periods after 30 warm-up | mean 38.810 ms, p99 40.801 ms | mean 33.333 ms, p99 33.411 ms, max 35.975 ms |

The frame clock is a fixed grid per event type: tick `k` of a type is `origin + offset[type] + k * interval`. `ScheduleFrameEventX` stores the offset (it does not
accumulate), `SetFrameIntervalX` re-anchors the origin only when the interval changes, and a wait returns at once when a tick passed since the type last fired, otherwise
it sleeps on a high-resolution waitable timer (`Sleep(1)` where that is unavailable) until 2 ms before the tick and spins the rest. The 2 ms margin is measured: with
1 ms the Wine waitable timer woke up to 11.6 ms late under a load average of 13, with 2 ms the worst of 300 waits was 0.007 ms late. The test gates on the mean
(33.333 +/- 0.05 ms) and on no period above 50 ms; p99 is printed but not gated, because a loaded box preempts the test thread itself (one run under load 12 measured
p99 36.5 ms with the mean still 33.333 ms).

`SetFrameIntervalX` sets the grid interval to `LengthInMicroseconds` alone. `PeriodInIntervals` is the pipeline depth (1 to 4): how many intervals a frame may
take from its origin until it reaches the display (`id3d12device_setframeintervalx.md` in the GDK reference). It is not a rate multiplier. A period outside 1-4 or a
zero length returns `E_INVALIDARG` and leaves the clock untouched. The game calls it with
(33333, 3) from caller rva `0x247abde`, then per frame polls `ORIGIN` with timeout 0 and `PROCESS_TOKEN_ON_TIMEOUT` (`0x248244e`) and waits `DISPLAY_FLIP` with an
infinite timeout (`0x248240b`). While the kit multiplied length by period, the flip grid ran at 99,999 us and the game showed a 10 fps lock: 830 frames at a mean
of 99.999 ms with a maximum of 100.107 ms. With the length alone the same build ran 270 frames at a mean of 49.06 ms (20.4 fps, maximum 73.2 ms) and the average flip
wait fell from 81.3 ms to 0.001 ms, so the frame is bound by its own cost, not by the clock. The grid math lives in `graphics/neutral/sk_frame_clock.h`;
`host/graphics_main.cpp` checks the 120, 60, 40 and 30 Hz lengths with every period and a repeated origin offset. `d3d12_xs` logs the first 16 calls of
`SetFrameIntervalX`, `ScheduleFrameEventX` and `WaitFrameEventX` with their arguments and caller rva, and one `pacing v=1` line per 100 `PresentX` calls.

## Unaligned placed buffers

`ID3D12Device::CreatePlacedResource1` refuses a heap offset that is not a multiple of 65536 (measured: guest location
`0xe5c6fc0`, remainder `0x6fc0`, a 16 B `ALLOW_UNORDERED_ACCESS` buffer in window 2, `E_INVALIDARG`). The shim serves
such a buffer without a copy:

- every placed buffer goes to the 64 KiB boundary at or below its guest address (`offset & ~0xffff`) with the width
  rounded up to the page and clamped to the window, so the placement itself is always legal;
- any placement whose range a live page cover already holds reuses that cover (`reused=1`), aligned buffers included,
  so one page holds one PC resource and the page-base case cannot create a second, aliasing resource;
- the page cover owns one reference to its PC resource (`object_add_ref` at registration) and is released, with its
  hash slot cleared, when its last wrapper dies (`page_users`); a cover that is handed to a second buffer is therefore
  safe to reuse after its creator is released;
- covers live in their own sorted array (4096 entries, keyed by base, PC VA cached per cover), so an address anywhere
  inside a cover resolves, not just its first 64 KiB. A 512-slot page hint turns the first pages of covers up to
  1 MiB into a single probe; larger covers fall through to a binary search, which walks back up to 8 sorted entries so a
  grown cover that spans a smaller live one still resolves. The bounds are the lowest base and the highest end across
  all covers, so a grown cover past a higher-based live one is still inside them. Reads run under a seqlock (writers are
  the exclusive-lock placement and release paths) and fall back to a shared-lock lookup, never to the raw address;
- the offset is carried into every consumer: `CreatePlacedRaw*ViewX` and `Create{ShaderResource,UnorderedAccess}View`
  add it to `FirstElement` (raw buffers: bytes, structured: elements; `CounterOffsetInBytes` for a counter),
  `CreateConstantBufferView` translates its `BufferLocation`, `CopyResource`/`CopyResourceX` become a
  `CopyBufferRegion` over the guest width, `Map` returns the page pointer plus the offset, and root binds, index/vertex/
  stream-output views, buffer and texture copies, predication, indirect arguments, resolve destinations and
  `WriteBufferImmediate` (in chunks of 64) take guest addresses through `sk_guest_to_pc`;
- `GetGPUVirtualAddress` returns the guest (arena) address for a placed resource, so the game's own arithmetic stays in
  console space; `GetDesc` reports the guest width.

Known limit: a guest address that is *inside* an indirect argument buffer, or a guest pointer the title stores in GPU
memory, cannot be translated at record time; those buffers must carry PC VAs until a command-signature path translates
their contents.

Evidence: `tests/placed_unaligned_test.cpp` (run with `tests/placed_unaligned_run.sh <vkd3d-proton dir> <run dir>`)
commits one arena page through `XMemVirtualAlloc` plus `XMemMapPhysicalPages`, places A at `page+0x6fc0` and B at
`page+0x7f00`, writes the byte patterns only after creation, copies both through the GPU into a readback buffer and
compares: `readback A 16/16 B 16/16`, failures 0, exit 0, with the second placement logged as `reused=1`. It also
holds the review regressions: C aligned at the page base (reuses the cover), release A and B, then E at `page+0x100`
must still find the live cover, release C and E, then F at `page+0x200` must create a new one; and a 0x30000 buffer
whose second and third pages are addressed by `WriteBufferImmediate` at `+0x100` and `+0x20100`
(`lo=0x11111111 hi=0x22222222`). Against `5e3b563` (`d3d12_xs` sha `584aa529`) the use-after-free probe still
ends in `Unhandled page fault on execute access to 0x0`.

Buffer views on a skewed placement carry the offset by element kind: a raw view (R32_TYPELESS with the RAW flag) and a
typed view add `skew / element_bytes` to `FirstElement` (4 bytes for raw), a structured view adds
`skew / StructureByteStride`, and a view whose offset is not a whole element is refused. Texture-dimension views at an
offset inside a block keep the block base, as main did.

`tests/guest_va_bench.cpp` (128 page covers plus one 0x30000 cover, `SetGraphicsRootConstantBufferView`, minimum of
7 batches of 2000, run under `heavy`): main `2cb4819` 5.3 ns/call at 1 thread and 6.4 ns at 8 threads; this change
7.8 ns and 10.0 ns at 128 covers, 7.8 ns inside the 0x30000 cover at `+0x100` and `+0x20100`, and 7.4 ns / 8.8 ns for
an address that is not a placement at all (a committed buffer with 128 covers alive), because the cover bounds
short-circuit it before any lock.

Real game run `run-20261202-091441.log` (`preflight=ok:session`, `d3d12_xs`
sha `d60e3b59`, after merging main `6b4e94f`): the gate line is
`CreatePlacedResourceX1: path=window-placed page dim=1 offset=0xe5c6fc0 skew=0x6fc0 page=0x80e5c0000 placed=0x10000 hr=0x00000000`,
101 placed views are written with no refusal (0 x `cannot carry that offset`), and the next blocker is shader translation:
50,468 x `CreatePipelineState: translation blocked: vs not resolved to a PC object`, after which the game stops at
Game Init (exit 5, TileHeap 678 Mb, no page fault).

## Build and test gate (round 3, findings N1/N2)

- `build.sh` and `tests/run.sh` use `-Werror=return-type`: the `sk_arena_open` path that fell off the end of a non-void function (round-2 blocker N1; GCC -O2 turned it into
  `xor %eax,%eax; ret`, so the arena readback success path was dead while the `-Wreturn-type` warning printed and was ignored) can no longer slip through. In round 3 `sk_arena_open` disassembles as:
  `cmpb sk_arena_gpu_alias; cmp sk_arena_owner_device; mov sk_arena_heap_pc,%rax; ret`.
- `tests/run.sh` exits with `[ "$abi_status" -eq 0 ] && [ "$status" -eq 0 ]` (round-2 N2: previously only the slot_order_test status counted, so a regression visible only in abi_probe passed
  with `heavy exit=0`). Proven negative: a tree copy with the RTAS mapping broken to 0x80 -> `abi_probe exit=1 slot_order_test exit=0` -> `heavy exit=1`.
- Barrier numbers (raw log kept with the review record, one test binary, 5 reps x 3 alternating rounds): record n=256 r1(`86a60b66`) 3.4/4.2/4.6 us vs r3(`53c34599`) 1.9/2.1/2.1 us
  (median-of-medians 4.2 -> 2.1 us); n=1, n=16 and submit+observe stay inside the noise; every median lies inside [min,max] (the round-2 benchmark sort bug is fixed).

## Deterministic build

`build.sh` uses `-Wl,--no-insert-timestamp,--image-base,0x180000000`: two consecutive builds of the same tree produce the
same sha256 (proven in round 2: 169623a9b7d8d0034fd92a5134a893e335688a75fd35136834ee77a9dff41688). Without `--image-base`,
mingw ld picks a random ImageBase per link (ASLR default), so the checksum and the absolute pointers in .data change every build.

## Verification (run, not claimed) - round 2

See the design note "d3d12_xs.dll: build, export and test verification" (updated from the original run logs, kept outside this repository).
`tests/run.sh` copies **vkd3d-proton** `d3d12.dll` + `d3d12core.dll` (`files/lib/wine/vkd3d-proton/x86_64-windows`)
into the exe directory, sets `WINEDLLPATH` there, `WINEDLLOVERRIDES=d3d12,d3d12core=n`, and records `+loaddll`
into the log so the loaded modules can be checked (round 1: wrong path -> Wine's builtin d3d12 -> "no ID3D12Device11").

## Guest address translation: one load instead of a cover search

`sk_guest_to_pc` turns a console GPU address into the PC address that serves it. It used to read the cover registry only: a 512-entry hint table, then a binary search over up to 4096 covers. On the build box (i5-12600K, `gcc -O2`, 50,000 addresses per rep, best of 200) that costs 58.2 ns per address when the hint misses, 19.2 ns per address for an in-window address with no cover, and 0.6 ns outside the covered range. Laras measured the same search at 49.3 ns on random addresses over 24 GiB elsewhere in the plan; both numbers are the same algorithm on different address sets. At 50,000 translated addresses per frame the search spends 2.5-2.9 ms of the 4 ms kit budget.

`xbox_side/arena_shift.inc` puts a page table in front of it: one `uint64_t` per 64 KiB page over the low 64 GiB, `1 << 20` entries (8 MiB), allocated with `VirtualAlloc` on the first publish. A slot holds the PC address of that page base, `0` for a page the table knows nothing about, and `~0` for a page inside an indexed window that has no cover.

- The slots are written from the covers themselves: `sk_cover_place` publishes the resource's `GetGPUVirtualAddress()` minus the page base, so a mapped page answers `slot + (address & 0xffff)`, and a page with no cover answers "unchanged" - exactly what the cover search returned. Withdrawing a cover puts the page back to `~0`.
- The first publish inside a window marks every page of that window `~0`, using `xmem_kit_window_of` for the bounds. That call is the source of truth: a cover outside the window every existing page range is refused, so the table never claims a page the arena does not own.
- Publish, withdraw and window release bump a seqlock epoch around their slot writes; the read path takes no lock. It reads the epoch, the slot, an acquire fence, then the epoch again, and retries when a write overlapped; the writers store the slots as relaxed atomics between a release fence and the epoch increments, so the seqlock is race-free in C11 and not only on x86-64. When a write overlapped, or the table has no answer, the read falls through to the cover search. The cover search stays the authority, so the table is a cache, never a second source of truth.
- Two exact refusal counters replace the old silent "return the address unchanged": `inside a tracked arena window with no cover` (an unfilled binding, or a window whose pages the table has not indexed) and `no cover found (window not indexed, or outside every window)` (a PC address, or an address the arena does not own). A table miss runs `sk_va_shift_in_window` to pick the reason. Each reason has its own per-thread tally and one shared counter that every refusal increments by 1, and the first refusal of that reason on a thread logs the exact total, so a single refusal logs `count=1` instead of a 4096 flush batch.
- `SK_VA_SHIFT_ORACLE=1` runs every table-served address (MAPPED or ABSENT) through the cover search as well and logs a line on a mismatch. The cover-fallback path serves the address the search found and does not compare it with itself, so the oracle count and its MAPPED/ABSENT breakdown describe only what the table answered. It is off by default and costs the covers lookup per address when on.

Measured on the same box and address sets (`graphics/tests/va_shift_bench.c`, best of 200 reps):

| Address set | Cover search | Shift table |
|---|---|---|
| Covered page, hints hit (4096 covers) | 58.2 ns | 0.94 ns |
| Inside an indexed window, no cover | 19.2 ns | 2.1 ns |
| 90% covered, 10% uncovered | 55.1 ns | 1.3 ns |
| In-table UNKNOWN page, never published | 0.6 ns | 0.9 ns |

The table covers 50,000 addresses in 47 us at 0.94 ns each. The last row's addresses (0x100000000..0x200000000) lie inside the 64 GiB table on pages the bench never published, so the 0.9 ns is a table read returning UNKNOWN; `new_lookup` returns the address unchanged there and does not run the cover fallback, and the 0.6 ns in the cover column is `old_lookup`'s span early-out. An address that falls through to the cover search in `sk_guest_to_pc` pays 0.9 + 0.6 = 1.5 ns computed from the two rows, not measured as one. The cost of a mapped page is bounded by the number of distinct pages addressed per frame (4096 covers -> 32 KiB of slots, L2-resident), not by the size of the table.

Equivalence and concurrency are proven in `graphics/tests/va_shift_test.c`: 412,076 checks over the three window geometries the game uses (`0x7fff0000+0x7ff00000`, `0x800000000+0x89800000`, `0x127c00000+0x1400000`), a randomized publish/extend/withdraw sequence compared against an independent reference, a deliberately corrupted slot that `check()` must report as exactly one more failure, and six readers on a covered page against a writer alternating `sk_va_shift_withdraw_window` and `sk_va_shift_publish`, requiring that a reader never observes the transient ABSENT of a re-index sweep or a wrong PC (UNKNOWN is allowed). `graphics/tests/va_shift_controls.sh` compiles the same test with the seqlock enter/leave and with `check()` neutralized and requires it to fail (1,648,440 ABSENT readings on a covered page in one run; the negative control undetected). In the real `d3d12_xs.dll` under Wine the oracle compared 151,552 addresses (151,552 mapped, 0 absent) with 0 mismatches while `tests/guest_va_bench_run.sh` placed and bound 128 arena buffers, and the launcher run logs one refused address (`0x800001b00`, count=1) instead of returning it silently.

Not claimed: the per-frame number of translated addresses is still unknown (it needs the counters that live in the per-frame inventory work), and the current gate stops at Game Init, so the table currently serves the placement path only.

## Per-frame cost counters (perf line)

`SK_PERF=1` (default on; `SK_PERF=0` disables) emits one `perf` line per second from the present path, next to the memstats line. The arena truth guard is off unless `SK_PERF_ARENA=1`, because folding every live arena page inside the present path costs 2.5 ms at the 1029 pages of the boot run and up to 144 ms at the 128x512 page limit; when enabled it folds at most 64 pages per second with a rotating cursor and reports `arena_guard=1 arena_checked=<pages this tick> arena_unseen_pages=<changed pages in the last complete sweep> arena_pages=<pages in that sweep>`. `emit_us_prev` carries the measured cost of the previous emit, so the line prices its own work. Every field except `indirect_max_cmds_total` is a delta for that second. The counters are atomics or tallies in a Win32 TLS slot (with one atomic overflow block past 64 threads), never a log per event, and they report the kit own cost on every console-only path the game reaches. The line goes to stderr when that handle is usable so Wine's debug-string truncation cannot cut it, and falls back to the debug output otherwise:

- `draw`, `dispatch`, `list_calls`, `list_ext_calls`, `list_putter_nonzero` and `indirect`/`indirect_max_cmds_total`/`indirect_ms` come from the command-list slots (58 slots instrumented, the XS-only ones counted separately) plus `ExecuteIndirect`;
- `view_cbv/srv/uav/rtv/dsv/copy/placed` and `caller_drops` count the seven descriptor-writing slots, each with the top caller rva appended (`;0=0x.../count`); callers beyond the eight tracked per slot are counted as drops instead of disappearing;
- `translate`, `translate_ns_per_call` (sampled 1 in 256) and `translate_ms` measure `sk_translate_cpu_handle`; the SRW lock is gone since the ring mirror, so there is no lock wait to report;
- `ring_tables`, `ring_descs`, `ring_skipped`, `ring_ms` come from the ring mirror (sampled 1 in 16);
- `arena_unseen_pages`/`arena_pages` folds the write-watch baselines of every live arena page, so a guest write outside the slots shows up as a non-zero count;
- `bvh_calls`, `bvh_descs` and `bvh_kind` count the seven acceleration-structure stubs (build, canonical, batched, batched2, copy, rehydrate, rehydrate-batched), with the declared descriptor counts;
- `present`, `present ok/fail`, `present_ms_avg`, `present_ms_max` and `frame_stats`/`ok` cover the present path and the `GetFrameStatisticsX` calls (which still return `E_NOTIMPL`; the counter only records that the game asked). The duration is measured from that frame's own call to its return.

Measured on the build box (i5-12600K, mingw g++ -O2, best of three 2,000,000-iteration repetitions per counter, Wine): `list_slot_ns=0.91`, `translate_ns=1.44` (1-in-256 sampling), `view_ns=1.77`, `indirect_ns=5.34` (1-in-32), `frame_tick_ns=66.79` (once per present), 1.57 ns per list call with eight worker threads and 1.45 ns with 72, and 1.48 ns for a second 72-thread batch because the FlsAlloc callback folds a finished thread into a retired block and frees its slot. At the per-frame volumes of the per-frame inventory (52k list calls, 10k translates, 10k view calls) the projected counter cost is 79.76 us/frame; the counter itself reports the real per-frame volumes so the budget can be re-derived from a run instead of the inventory estimate. Measured in the game (run log `run-20261202-224014.log`, DLL `e964d6e5`): `emit_us_prev=18.1` for a 14-frame window, `arena_guard=0`, `present=14 ok=14 fail=0 present_ms_avg=0.0982`, and `draw=28` from the DrawIndexedX stub (slot 83), which the stub wiring now counts; before that wiring the field stayed 0 for a console-only draw path. `tests/perf_counters_test.cpp` parses and asserts every emitted field value, the present duration across a frame tick, exact totals from 8 and 72 worker threads, the caller rva capture and those costs, and runs as part of `tests/run.sh`.

## What is NOT done (honest status, end of stage b)

- Present: path D8-A **exists and is proven by the host test** (`PlaneCount>=1`, host slot map above). Missing: the **game's frame source** - the game never calls `PresentX` with a plane (D8/E3); the game's submit to the queue is not traced yet; scaling != 1:1 needs a shader from the lifter.
- `SyncTopOfPipeX`/`SyncBottomOfPipeX` (slots 131/132) are **real** ALL->ALL barriers (E4, proven by runs `x1`/`final4`); debt: per-bit-class precision once the barrier count per frame is measured, and correction evidence (UAV write -> read) needs a shader from the lifter.
- Slot 133 `CreatePlacedResourceX1` is **real** (E7/E9/E10); the 0-FAIL test log for shim `d64aad61` is kept with the review record (Windows host test).
- A `ResourceLocation` outside every xmem window is no longer an instant `E_FAIL`: `sk_window_claim` asks `VirtualQuery` for the location, takes its `AllocationBase`, requires `MEM_COMMIT` and `MEM_PRIVATE` and the location inside that region, then calls `xmem_kit_window_adopt(AllocationBase, RegionSize)` and re-resolves the window, so the heap opens at the base vkd3d needs. The game's own reservation is such a region: a run on the merged tree adopted `base=0x127c00000 size=0x1400000` (state `0x1000`, type `0x20000`) instead of refusing it.
- Every X1 refusal prints reason, location, resource dim/width/height, region base/size/state/type, location state/type, window and the adopt counters; the first 8 print in full and every 64th after that. `XMEM_KIT_ADOPT_CAP=1` was used as the negative control and produced `CreatePlacedResourceX1 refused #1 ... region base=0x127c00000 size=0x1400000 state=0x1000 type=0x20000`.
- The device window table holds 64 entries and a full table refuses with its own line. The xmem exports `xmem_kit_window_adopt_stats`, `xmem_kit_window_adopted_count`, `xmem_kit_window_release` and `xmem_kit_window_release_watch` are resolved with `GetProcAddress`, and the pin (`81aecef`) provides all four: the adopt counters come from xmem, the release watch is armed (`window watch: xmem_kit_window_release_watch armed, a released window drops its device heap`) and a released window drops its PC heap. A run on 2026-12-02 on a tree built from the pin (log `run-20261202-023810.log` on the build box) (xmem `3f25c4ec`, d3d12_xs `cfdcc876`) adopted both windows: `materialize: adopted window index=2 base=0x800000000 size=0x89800000` and `adopted window index=3 base=0x127c00000 size=0x1400000 ... adopt live=2 regions=2 windows=2 released=0`. The negative control `XMEM_KIT_ADOPT_CAP=1` (`run-20261202-024026.log`) refuses the second region with `window adopt refused (table full)` / `adopt stats table full live=1 regions=1 windows=1 released=0 peak=1 cap=1 limit=1` and the kit prints `CreatePlacedResourceX1 refused #1` for it.
- Gates passed in the real game, in order: arena readback; `CreatePlacedResourceX1` S_OK at offset 0x1600000 (64 KiB aligned); descriptor heap assert `0x141CF336C` (E13, decided as descriptor-in-arena); display plane and scope assert `0x14247AF2D`/`0x140CC2834` (E14); `CreateCommandSignature` `DISPATCH_L2` `0x1419F4F58`; `RegisterPagePoolX` cookie (E14 step 7, gate 10).
  Current gate: `int3 0x140344196` = `GetResourceAllocationInfo` returns an invalid (> 2^32) size for a resource whose desc still carries XS layout/flags (the next work).
- Slot map: flat index with the parent chain **is fixed** (`gen_slot_map_doc.py` `flat_rows()`); the cross-check against the built DLL tables matches 38/38 queue, 139/139 device, 150/150 list slots.
  Still untraced: the game's submit (`ExecuteCommandLists`/`KickoffX`/`ExecuteCommandLists2X`).
- The launcher's `runtime-upstream` overlay does not yet carry the `libvkd3d-*.dll` that `d3d12core.dll` needs (E6).
- Arena readback: the arena alias is **not available** on this platform (D7, vkd3d log evidence). The shim fails hard (`E_FAIL`) for `CreatePlacedResourceX` in the arena. If the alias exists on another platform,
  the vkd3d arena heap still accepts **buffers only** (flags 0xe1): `CreatePlacedResourceX` with a texture -> `E_INVALIDARG` + one log. A staged copy is a design decision of its own
  (synchronization point + dirty-page tracking in xmem), not implemented. Until then, **any frame that goes through arena memory is not proof**.
- Shaders: RDNA2 bytecode, no DXIL -> every PSO is `E_NOTIMPL`; `Draw*`/`Dispatch*` are passed to PC but draw nothing without a PSO (vkd3d ignores a draw with no PSO).
- Slots with no PC counterpart (50 device + 55 list, the device-list slot map kept with the review record) -> thunks per the stub rules (E_NOTIMPL / one log / fail-fast getter).
  Slots that have a counterpart but are **not** written in stage b: CopyTiles, ResolveSubresourceRegion, AtomicCopyBufferUINT(64), SetSamplePositions, SetViewInstanceMask, WriteBufferImmediate (neutral exists, slot not),
  Begin/EndRenderPass, meta commands, raytracing (Build/Emit/Copy AS, SetPipelineState1, DispatchRays(+X)), RSSetShadingRate(+X), Barrier (List7 enhanced), OMSetFrontAndBackStencilRef,
  SetProtectedResourceSession, CreatePipelineLibrary, CreateCommandList1, CreateCommittedResource1/2/3, CreatePlacedResource1/2, CreateReservedResource1/2,
  CreateSampler2, CreateShaderCacheSession, ShaderCacheControl, CreateCommandQueue1, GetResourceAllocationInfo*, GetCustomHeapProperties, MakeResident/Evict, GetResourceTiling,
  OpenExistingHeapFromFileMapping, SetEventOnMultipleFenceCompletion, SetResidencyPriority, SetBackgroundProcessingMode, every state-object/DXR device slot, shared handles.
- Non-DIRECT / bundle / copy / compute command lists are still `E_NOTIMPL` (stage a); a PSO initial state in Reset/CreateCommandList is `E_NOTIMPL`.
- Non-null `SetPrivateDataInterface`, MSAA, and dimensions other than BUFFER/TEXTURE2D -> E_NOTIMPL + one log.Measured on one run of this tree (dll `db61ff09`, log `run-20261203-054259.log`, 100 s, patch deferred to 40 s so both paths ran in the same process):
- trap path, before the patch: monitorx 1,804,859 and mwaitx 1,804,593 traps, 89,912 monitorx per second (about 180k trap dispatches per second), the hot game thread at 96.3% CPU.
- fast path, after the patch: both trap counters frozen, 21,273,616 wait calls in 56.3 s = 234,700 per second, 459 of them returned because the cell moved and 21,273,157 on the 1000-tick timeout, the same thread at 97.4% CPU.
- phase frametime before 55.9 ms/frame (1000/55.9 = 17.9 fps, 703 presents), after 51.7 ms/frame (19.3 fps, 786 presents): the same loop, so the wait path changes no timing. A later run on the fixed installer (log `run-20261203-062603.log`) installed with 61 threads suspended, froze the trap counters at 2,058,658 and kept presenting (60.4 -> 79.0 ms/frame as loading advanced). The thread stays near one core because it is a spin either way; what disappears is the 89,912 per second round trips through Wine's segv handler and the syscall dispatcher.

Host test `tests/fast_wait_test.cpp` proves the wait semantics on a threaded pattern (value changed before the wait, value changed 333 us after it started, a 1 ms timeout with no writer, the 2M-tick cap) and drives the site stub itself with an in-test landing label that checks RAX/RCX/R8-R11 and the flags across the call; `-DSK_FAST_WAIT_NOOP` makes the wait return immediately and `tests/run.sh` fails unless that negative control exits non-zero. `--stress N` builds a private page with the same two signatures, spins a thread through the trap path and patches it from another thread N times, checking every round completes; `tests/run.sh` also runs `-DSK_FAST_WAIT_LEGACY -DSK_FAST_WAIT_NO_CTXFIX` (the handler and suspension of the first patch attempt) on the same stress and fails unless it dies: on this box it exits 29 with `Unhandled exception: illegal instruction` at the mwaitx site, which is the failure the stress test exists to catch. The game's unpatched path is still covered by `tests/cpu_shim_test.cpp`, whose child exe does not carry the call-site signature, so the installer logs `sites do not match this image` and the trap path stays in place.

Host test `tests/cpu_shim_test.cpp` spawns children that execute the raw bytes (an RWX page for monitorx and mwaitx, plus one inline copy inside the exe so the caller-rva unwind is exercised). `tests/run.sh` fails the suite when the inline line carries no non-zero caller rva, so an unwind that always returned 0 cannot pass. On the unfixed DLL all three die with `0xc000001d`; on this DLL all three return 0.

Measured on a working copy built from the tree that produced the crash, with only this handler change:
- before (dll `709bb0bb`, log `run-20261202-074113.log` on the build box): `exit=29`, 6961 `c000001d`, the last at `addr=0x144FB0BD7` = `monitorx %rax,%ecx,%edx` in the fence-wait helper `0x144fb0ad0`; the last frametime line of the window reports `present_calls=1`, `ok_total=2`, `pso_calls=50460`.
- after (dll `e437f89b`, log `run-20261202-074424.log`): `exit=3`; each counter reached its 10 mark, so at least 10 and fewer than 100 emulations; the fence cell `0x2fd138` advanced `0x5 -> 0x7 -> 0xb`; the last frametime line reports `present_calls=10`, `ok_total=12`, `pso_calls=50448`.
- the run then stops at one `int3 0x1443AD94E` (log `run-20261202-074547.log`, `+seh`, `pso_calls=50460`): the slot-86 CreatePipelineState wall that `notes.md` records as a claim from ScarlettCompat, now measured here. It is not this decision's subject.

### D10. `ResourceLocation == 0` is a null view: a real PC null descriptor, never an unwritten slot

The game deliberately creates views with no resource behind them (the run below sends 8: six `R32_FLOAT` and two `R9G9B9E5_SHAREDEXP`,
all `TEXTURE2D`). On the console that is a valid null descriptor: reads return 0 and every bind stays legal. The kit used to leave those
slots unwritten, so a draw later bound whatever the PC heap held at that offset (undefined rendering or a GPU fault once the PSO wall falls).

Decision: `CreatePlacedRawShaderResourceViewX` and its UAV sibling treat `ResourceLocation == 0` before any arena lookup and call
`CreateShaderResourceView` / `CreateUnorderedAccessView` with a NULL resource and the caller's format, dimension, mip and array fields.
The image table also asserts the desc prefix, so no console field leaks into the PC call. Counters log one line per kind (call 1, then
every 64), never one per view. A non-zero location that is not in the arena map keeps the old honest failure: no write, one counted line,
and the bind-time `unfilled descriptor used` report stays as the alarm. A desc the PC cannot accept (unknown format, invalid dimension,
a UAV counter location without a resource) also stays an honest failure: the slot is registered as unfilled so the alarm still fires.

DSV with `ResourceLocation == 0` would be a separate case: PC has no null DSV, and the measured run never creates one (every
`CreateDepthStencilView` line carries `resource=object`), so no resource is invented for it.

Evidence, host: `tests/null_view_run.sh` builds `tests/null_view_test.cpp` and `tests/null_view_cs.hlsl`, creates the shim device, writes a
null SRV through the Xbox slot and reads it with a compute shader. The shim cannot create a PC compute PSO yet (D4), so the test creates the
PSO, root signature, queue and readback on the same PC device the shim owns. Results: a real `R32_FLOAT` texture reads 2, a null `R32_FLOAT`
SRV reads 1 (all four components 0), a null `R9G9B9E5_SHAREDEXP` SRV replacing it reads 1, a real texture put back reads 2, an unmapped
location `0x12345000` leaves that texture untouched (reads 2, "NOT IN ARENA MAP, not written"), and a null `R32_UINT` BUFFER UAV bound at
`u0` keeps the dispatch running (its writes are discarded). Device removed reason 0, 0 `unfilled descriptor used` lines.

Evidence, game (warm-profile run `run-20261202-104805.log` on the build box, d3d12_xs `f9f14874`): `unfilled descriptor used` goes from 5
(`run-20261202-094729.log`, `8cd7a8db`) to 0, `null view: CreatePlacedRawShaderResourceViewX location 0 fmt=67 dim=4 wrote a null descriptor`
appears, no null view is refused, and nothing else moves: `translation blocked` stays 50,468, the present lines reach `PresentX #32` (the
baseline log's last line is `PresentX #16`), `exit=3`, `Game State: Game Init`. A cold-prefix run of the same DLL (`run-20261202-103843.log`)
also reports 0 unfilled and 50,468 blocked. The build is reproducible (two runs, same DLL `f9f14874`, same `.text` `ffb2495c`).

### D11. Console primitive topologies: mapped by name, emulated, or refused with a log line

The GDKX header (`d3d12_xs.h`, `D3D_PRIMITIVE_TOPOLOGY` and `D3D12_PRIMITIVE_TOPOLOGY_TYPE`) adds five topologies and two pipeline topology types that PC D3D12 does not have. vkd3d-proton turns an unknown topology into a point list (the default case of `vk_topology_from_d3d12_topology`), so forwarding them draws the wrong primitive. `graphics/neutral/sk_topology.h` holds the map; both sides pin the values with `static_assert`.

| Console value | PC path |
|---|---|
| `TRIANGLEFAN` (6) | native: the PC header has the same value |
| `RECTLIST` (17) | `TRIANGLELIST`; the pipeline (type `RECT`, 19) gets a geometry shader that emits v0 v1 v2 and then the corner opposite the longest edge mirrored (`b + c - a` for every float output), so the fourth vertex is derived after the vertex shader as on the console |
| `LINELOOP` (18) | `LINELIST` indexed through a kit index pattern: segments `i, i+1`, then `n-1, 0` |
| `QUADLIST` (19) | `TRIANGLELIST` indexed through the pattern: `0 1 2, 0 2 3` per quad (pipeline type `QUAD`, 32, becomes `TRIANGLE`) |
| `QUADSTRIP` (20) | `TRIANGLELIST` indexed through the pattern: `0 1 3, 0 3 2` per quad, two vertices per step |
| anything else outside the PC set | refused: not forwarded, draws under it skipped, one log line per value |

The quad and loop orders follow Mesa's `u_indices_gen.py` with the first vertex as provoking vertex (the D3D rule); the rect corner rule follows RADV's rect-list vertex order and Xenia's longest-edge choice. The pattern buffer (16384 primitives per section, one upload buffer per device) serves `DrawInstanced` only; the title's index buffer view is restored after each emulated draw. `DrawIndexedInstanced` and draw-type `ExecuteIndirect` under a quad or loop topology are skipped with a log line, because their indices or arguments come from the title or the GPU and would have to be expanded first.

The rect geometry shaders live in the DXIL cache, one per distinct VS output signature, keyed by `SKRECTGS` followed by the VS's `OSG1` chunk. `graphics/tools/rect_gs.py` writes them (`dxil_cache.py` calls it after a build, `launcher.sh build` calls it on a reused cache without a `.rect-gs` stamp) and refuses any whose compiled input or output signature differs from the VS output. A rect pipeline whose VS has no geometry shader in the cache is refused (`rect_gs_missing` in the translate summary). Integer and `nointerpolation` outputs of the second triangle take the first vertex's value; a float output that the pixel shader reads as `nointerpolation` takes the value of the second triangle's first vertex, because the VS signature does not say how the pixel shader interpolates.

Evidence: `make -C host check` (every value, the index orders, chunking, refusals), `graphics/tests/pso_translate_test.cpp` (type rewrite, GS appended or filled, refusals) and `graphics/tests/rect_gs_run.sh <runtime dir> <run dir>`, which draws three rects with the corner at v0, v1 and v2 through vkd3d-proton and requires every pixel covered with the exact attribute, requires the same draw with back-face culling to keep or cull each rect whole as its input winding says (a geometry shader that emits the derived triangle with the opposite winding fails it), and requires the draw without the geometry shader to fail (it covers 120 of each rect's 256 pixels).

## The host test follows the shape of the game's calls

The host test (`tests/host_present_test.cpp` + `host_present_run.sh`) reproduces the game's call shape slot by slot, so a shim regression shows up without the game.
The full per-slot map is kept with the review record (the host slot map and the xbox-side slot map); the raw run logs are kept outside this repository.
What the test proved, in the order it was built:
- Host slot map: 38/38 queue, 139/139 device, 150/150 list slots decoded to matching symbols (cross-checked against the built DLL tables).
- Clear + present on RADV: a 640x360 solid `#00BFBF` screenshot equals clear (0, 0.75, 0.75).
- E1 `GetCustomHeapProperties` numbering, E4 `SyncTopOfPipeX`/`SyncBottomOfPipeX` as real ALL->ALL barriers, E7/E9/E10 `CreatePlacedResourceX1` real, E13 two-sided descriptor heap
  with the arena address reported to the game, E14 display plane (a PC texture behind an identity arena block), and the lazy page-pool cookie for `RegisterPagePoolX`.
Each claim above is backed by a raw log kept outside this repository and by a two-build sha256 in the same directory.

## Present path and frame clock (three defects, host-tested)

The first real `PresentX` (3840x2160, 3 swap chain images) exposed three present-path defects that only show once frames carry content.
`tests/present_path_test.cpp` (run with `HP_TEST=present_path_test tests/host_present_run.sh <vkd3d-proton dir> <run dir>`) checks each one through the shim, the way the game
calls it; the runner sets `VKD3D_DEBUG=warn` and fails on any vkd3d-proton `never been rendered` warning.

| Defect | Test | Before (main `bf2c7c8`) | After |
|---|---|---|---|
| The copy always went to `GetBuffer(0)` while vkd3d-proton rotates the user index every `Present`, so every second frame showed a buffer that was never written | 8 `PresentX` with a different clear colour each; the window is captured after each | 4/8 frames show their colour, odd frames black, 4 `never been rendered` warnings | 8/8, 0 warnings |
| `PresentX` waited on the CPU for the game queue to go idle, then again for the copy, so frame time was CPU + GPU instead of max(CPU, GPU) | `PresentX` right after 72 ms of queued GPU copies; then a poison clear of the plane, which must not reach the screen | `PresentX` took 72.72 ms | 0.05-0.13 ms (3 runs), presented colour correct, poison not shown |
| `WaitFrameEventX` rescheduled to `now + interval` with `Sleep(1)`, one clock for every event type, and a token-on-timeout poll of `ORIGIN` pushed the flip deadline | Game pattern at 30 Hz: poll `ORIGIN` (timeout 0, token on timeout), 10 ms work, wait `DISPLAY_FLIP`, 5 ms present; 300 periods after 30 warm-up | mean 38.810 ms, p99 40.801 ms | mean 33.333 ms, p99 33.411 ms, max 35.975 ms |

The frame clock is a fixed grid per event type: tick `k` of a type is `origin + offset[type] + k * interval`. `ScheduleFrameEventX` stores the offset (it does not
accumulate), `SetFrameIntervalX` re-anchors the origin only when the interval changes, and a wait returns at once when a tick passed since the type last fired, otherwise
it sleeps on a high-resolution waitable timer (`Sleep(1)` where that is unavailable) until 2 ms before the tick and spins the rest. The 2 ms margin is measured: with
1 ms the Wine waitable timer woke up to 11.6 ms late under a load average of 13, with 2 ms the worst of 300 waits was 0.007 ms late. The test gates on the mean
(33.333 +/- 0.05 ms) and on no period above 50 ms; p99 is printed but not gated, because a loaded box preempts the test thread itself (one run under load 12 measured
p99 36.5 ms with the mean still 33.333 ms).

`SetFrameIntervalX` sets the grid interval to `LengthInMicroseconds` alone. `PeriodInIntervals` is the pipeline depth (1 to 4): how many intervals a frame may
take from its origin until it reaches the display (`id3d12device_setframeintervalx.md` in the GDK reference). It is not a rate multiplier. A period outside 1-4 or a
zero length returns `E_INVALIDARG` and leaves the clock untouched. The game calls it with
(33333, 3) from caller rva `0x247abde`, then per frame polls `ORIGIN` with timeout 0 and `PROCESS_TOKEN_ON_TIMEOUT` (`0x248244e`) and waits `DISPLAY_FLIP` with an
infinite timeout (`0x248240b`). While the kit multiplied length by period, the flip grid ran at 99,999 us and the game showed a 10 fps lock: 830 frames at a mean
of 99.999 ms with a maximum of 100.107 ms. With the length alone the same build ran 270 frames at a mean of 49.06 ms (20.4 fps, maximum 73.2 ms) and the average flip
wait fell from 81.3 ms to 0.001 ms, so the frame is bound by its own cost, not by the clock. The grid math lives in `graphics/neutral/sk_frame_clock.h`;
`host/graphics_main.cpp` checks the 120, 60, 40 and 30 Hz lengths with every period and a repeated origin offset. `d3d12_xs` logs the first 16 calls of
`SetFrameIntervalX`, `ScheduleFrameEventX` and `WaitFrameEventX` with their arguments and caller rva, and one `pacing v=1` line per 100 `PresentX` calls.

## Unaligned placed buffers

`ID3D12Device::CreatePlacedResource1` refuses a heap offset that is not a multiple of 65536 (measured: guest location
`0xe5c6fc0`, remainder `0x6fc0`, a 16 B `ALLOW_UNORDERED_ACCESS` buffer in window 2, `E_INVALIDARG`). The shim serves
such a buffer without a copy:

- every placed buffer goes to the 64 KiB boundary at or below its guest address (`offset & ~0xffff`) with the width
  rounded up to the page and clamped to the window, so the placement itself is always legal;
- any placement whose range a live page cover already holds reuses that cover (`reused=1`), aligned buffers included,
  so one page holds one PC resource and the page-base case cannot create a second, aliasing resource;
- the page cover owns one reference to its PC resource (`object_add_ref` at registration) and is released, with its
  hash slot cleared, when its last wrapper dies (`page_users`); a cover that is handed to a second buffer is therefore
  safe to reuse after its creator is released;
- covers live in their own sorted array (4096 entries, keyed by base, PC VA cached per cover), so an address anywhere
  inside a cover resolves, not just its first 64 KiB. A 512-slot page hint turns the first pages of covers up to
  1 MiB into a single probe; larger covers fall through to a binary search, which walks back up to 8 sorted entries so a
  grown cover that spans a smaller live one still resolves. The bounds are the lowest base and the highest end across
  all covers, so a grown cover past a higher-based live one is still inside them. Reads run under a seqlock (writers are
  the exclusive-lock placement and release paths) and fall back to a shared-lock lookup, never to the raw address;
- the offset is carried into every consumer: `CreatePlacedRaw*ViewX` and `Create{ShaderResource,UnorderedAccess}View`
  add it to `FirstElement` (raw buffers: bytes, structured: elements; `CounterOffsetInBytes` for a counter),
  `CreateConstantBufferView` translates its `BufferLocation`, `CopyResource`/`CopyResourceX` become a
  `CopyBufferRegion` over the guest width, `Map` returns the page pointer plus the offset, and root binds, index/vertex/
  stream-output views, buffer and texture copies, predication, indirect arguments, resolve destinations and
  `WriteBufferImmediate` (in chunks of 64) take guest addresses through `sk_guest_to_pc`;
- `GetGPUVirtualAddress` returns the guest (arena) address for a placed resource, so the game's own arithmetic stays in
  console space; `GetDesc` reports the guest width.

Known limit: a guest address that is *inside* an indirect argument buffer, or a guest pointer the title stores in GPU
memory, cannot be translated at record time; those buffers must carry PC VAs until a command-signature path translates
their contents.

Evidence: `tests/placed_unaligned_test.cpp` (run with `tests/placed_unaligned_run.sh <vkd3d-proton dir> <run dir>`)
commits one arena page through `XMemVirtualAlloc` plus `XMemMapPhysicalPages`, places A at `page+0x6fc0` and B at
`page+0x7f00`, writes the byte patterns only after creation, copies both through the GPU into a readback buffer and
compares: `readback A 16/16 B 16/16`, failures 0, exit 0, with the second placement logged as `reused=1`. It also
holds the review regressions: C aligned at the page base (reuses the cover), release A and B, then E at `page+0x100`
must still find the live cover, release C and E, then F at `page+0x200` must create a new one; and a 0x30000 buffer
whose second and third pages are addressed by `WriteBufferImmediate` at `+0x100` and `+0x20100`
(`lo=0x11111111 hi=0x22222222`). Against `5e3b563` (`d3d12_xs` sha `584aa529`) the use-after-free probe still
ends in `Unhandled page fault on execute access to 0x0`.

Buffer views on a skewed placement carry the offset by element kind: a raw view (R32_TYPELESS with the RAW flag) and a
typed view add `skew / element_bytes` to `FirstElement` (4 bytes for raw), a structured view adds
`skew / StructureByteStride`, and a view whose offset is not a whole element is refused. Texture-dimension views at an
offset inside a block keep the block base, as main did.

`tests/guest_va_bench.cpp` (128 page covers plus one 0x30000 cover, `SetGraphicsRootConstantBufferView`, minimum of
7 batches of 2000, run under `heavy`): main `2cb4819` 5.3 ns/call at 1 thread and 6.4 ns at 8 threads; this change
7.8 ns and 10.0 ns at 128 covers, 7.8 ns inside the 0x30000 cover at `+0x100` and `+0x20100`, and 7.4 ns / 8.8 ns for
an address that is not a placement at all (a committed buffer with 128 covers alive), because the cover bounds
short-circuit it before any lock.

Real game run `run-20261202-091441.log` (`preflight=ok:session`, `d3d12_xs`
sha `d60e3b59`, after merging main `6b4e94f`): the gate line is
`CreatePlacedResourceX1: path=window-placed page dim=1 offset=0xe5c6fc0 skew=0x6fc0 page=0x80e5c0000 placed=0x10000 hr=0x00000000`,
101 placed views are written with no refusal (0 x `cannot carry that offset`), and the next blocker is shader translation:
50,468 x `CreatePipelineState: translation blocked: vs not resolved to a PC object`, after which the game stops at
Game Init (exit 5, TileHeap 678 Mb, no page fault).

## Build and test gate (round 3, findings N1/N2)

- `build.sh` and `tests/run.sh` use `-Werror=return-type`: the `sk_arena_open` path that fell off the end of a non-void function (round-2 blocker N1; GCC -O2 turned it into
  `xor %eax,%eax; ret`, so the arena readback success path was dead while the `-Wreturn-type` warning printed and was ignored) can no longer slip through. In round 3 `sk_arena_open` disassembles as:
  `cmpb sk_arena_gpu_alias; cmp sk_arena_owner_device; mov sk_arena_heap_pc,%rax; ret`.
- `tests/run.sh` exits with `[ "$abi_status" -eq 0 ] && [ "$status" -eq 0 ]` (round-2 N2: previously only the slot_order_test status counted, so a regression visible only in abi_probe passed
  with `heavy exit=0`). Proven negative: a tree copy with the RTAS mapping broken to 0x80 -> `abi_probe exit=1 slot_order_test exit=0` -> `heavy exit=1`.
- Barrier numbers (raw log kept with the review record, one test binary, 5 reps x 3 alternating rounds): record n=256 r1(`86a60b66`) 3.4/4.2/4.6 us vs r3(`53c34599`) 1.9/2.1/2.1 us
  (median-of-medians 4.2 -> 2.1 us); n=1, n=16 and submit+observe stay inside the noise; every median lies inside [min,max] (the round-2 benchmark sort bug is fixed).

## Deterministic build

`build.sh` uses `-Wl,--no-insert-timestamp,--image-base,0x180000000`: two consecutive builds of the same tree produce the
same sha256 (proven in round 2: 169623a9b7d8d0034fd92a5134a893e335688a75fd35136834ee77a9dff41688). Without `--image-base`,
mingw ld picks a random ImageBase per link (ASLR default), so the checksum and the absolute pointers in .data change every build.

## Verification (run, not claimed) - round 2

See the design note "d3d12_xs.dll: build, export and test verification" (updated from the original run logs, kept outside this repository).
`tests/run.sh` copies **vkd3d-proton** `d3d12.dll` + `d3d12core.dll` (`files/lib/wine/vkd3d-proton/x86_64-windows`)
into the exe directory, sets `WINEDLLPATH` there, `WINEDLLOVERRIDES=d3d12,d3d12core=n`, and records `+loaddll`
into the log so the loaded modules can be checked (round 1: wrong path -> Wine's builtin d3d12 -> "no ID3D12Device11").

## Guest address translation: one load instead of a cover search

`sk_guest_to_pc` turns a console GPU address into the PC address that serves it. It used to read the cover registry only: a 512-entry hint table, then a binary search over up to 4096 covers. On the build box (i5-12600K, `gcc -O2`, 50,000 addresses per rep, best of 200) that costs 58.2 ns per address when the hint misses, 19.2 ns per address for an in-window address with no cover, and 0.6 ns outside the covered range. Laras measured the same search at 49.3 ns on random addresses over 24 GiB elsewhere in the plan; both numbers are the same algorithm on different address sets. At 50,000 translated addresses per frame the search spends 2.5-2.9 ms of the 4 ms kit budget.

`xbox_side/arena_shift.inc` puts a page table in front of it: one `uint64_t` per 64 KiB page over the low 64 GiB, `1 << 20` entries (8 MiB), allocated with `VirtualAlloc` on the first publish. A slot holds the PC address of that page base, `0` for a page the table knows nothing about, and `~0` for a page inside an indexed window that has no cover.

- The slots are written from the covers themselves: `sk_cover_place` publishes the resource's `GetGPUVirtualAddress()` minus the page base, so a mapped page answers `slot + (address & 0xffff)`, and a page with no cover answers "unchanged" - exactly what the cover search returned. Withdrawing a cover puts the page back to `~0`.
- The first publish inside a window marks every page of that window `~0`, using `xmem_kit_window_of` for the bounds. That call is the source of truth: a cover outside the window every existing page range is refused, so the table never claims a page the arena does not own.
- Publish, withdraw and window release bump a seqlock epoch around their slot writes; the read path takes no lock. It reads the epoch, the slot, an acquire fence, then the epoch again, and retries when a write overlapped; the writers store the slots as relaxed atomics between a release fence and the epoch increments, so the seqlock is race-free in C11 and not only on x86-64. When a write overlapped, or the table has no answer, the read falls through to the cover search. The cover search stays the authority, so the table is a cache, never a second source of truth.
- Two exact refusal counters replace the old silent "return the address unchanged": `inside a tracked arena window with no cover` (an unfilled binding, or a window whose pages the table has not indexed) and `no cover found (window not indexed, or outside every window)` (a PC address, or an address the arena does not own). A table miss runs `sk_va_shift_in_window` to pick the reason. Each reason has its own per-thread tally and one shared counter that every refusal increments by 1, and the first refusal of that reason on a thread logs the exact total, so a single refusal logs `count=1` instead of a 4096 flush batch.
- `SK_VA_SHIFT_ORACLE=1` runs every table-served address (MAPPED or ABSENT) through the cover search as well and logs a line on a mismatch. The cover-fallback path serves the address the search found and does not compare it with itself, so the oracle count and its MAPPED/ABSENT breakdown describe only what the table answered. It is off by default and costs the covers lookup per address when on.

Measured on the same box and address sets (`graphics/tests/va_shift_bench.c`, best of 200 reps):

| Address set | Cover search | Shift table |
|---|---|---|
| Covered page, hints hit (4096 covers) | 58.2 ns | 0.94 ns |
| Inside an indexed window, no cover | 19.2 ns | 2.1 ns |
| 90% covered, 10% uncovered | 55.1 ns | 1.3 ns |
| In-table UNKNOWN page, never published | 0.6 ns | 0.9 ns |

The table covers 50,000 addresses in 47 us at 0.94 ns each. The last row's addresses (0x100000000..0x200000000) lie inside the 64 GiB table on pages the bench never published, so the 0.9 ns is a table read returning UNKNOWN; `new_lookup` returns the address unchanged there and does not run the cover fallback, and the 0.6 ns in the cover column is `old_lookup`'s span early-out. An address that falls through to the cover search in `sk_guest_to_pc` pays 0.9 + 0.6 = 1.5 ns computed from the two rows, not measured as one. The cost of a mapped page is bounded by the number of distinct pages addressed per frame (4096 covers -> 32 KiB of slots, L2-resident), not by the size of the table.

Equivalence and concurrency are proven in `graphics/tests/va_shift_test.c`: 412,076 checks over the three window geometries the game uses (`0x7fff0000+0x7ff00000`, `0x800000000+0x89800000`, `0x127c00000+0x1400000`), a randomized publish/extend/withdraw sequence compared against an independent reference, a deliberately corrupted slot that `check()` must report as exactly one more failure, and six readers on a covered page against a writer alternating `sk_va_shift_withdraw_window` and `sk_va_shift_publish`, requiring that a reader never observes the transient ABSENT of a re-index sweep or a wrong PC (UNKNOWN is allowed). `graphics/tests/va_shift_controls.sh` compiles the same test with the seqlock enter/leave and with `check()` neutralized and requires it to fail (1,648,440 ABSENT readings on a covered page in one run; the negative control undetected). In the real `d3d12_xs.dll` under Wine the oracle compared 151,552 addresses (151,552 mapped, 0 absent) with 0 mismatches while `tests/guest_va_bench_run.sh` placed and bound 128 arena buffers, and the launcher run logs one refused address (`0x800001b00`, count=1) instead of returning it silently.

Not claimed: the per-frame number of translated addresses is still unknown (it needs the counters that live in the per-frame inventory work), and the current gate stops at Game Init, so the table currently serves the placement path only.

## Per-frame cost counters (perf line)

`SK_PERF=1` (default on; `SK_PERF=0` disables) emits one `perf` line per second from the present path, next to the memstats line. The arena truth guard is off unless `SK_PERF_ARENA=1`, because folding every live arena page inside the present path costs 2.5 ms at the 1029 pages of the boot run and up to 144 ms at the 128x512 page limit; when enabled it folds at most 64 pages per second with a rotating cursor and reports `arena_guard=1 arena_checked=<pages this tick> arena_unseen_pages=<changed pages in the last complete sweep> arena_pages=<pages in that sweep>`. `emit_us_prev` carries the measured cost of the previous emit, so the line prices its own work. Every field except `indirect_max_cmds_total` is a delta for that second. The counters are atomics or tallies in a Win32 TLS slot (with one atomic overflow block past 64 threads), never a log per event, and they report the kit own cost on every console-only path the game reaches. The line goes to stderr when that handle is usable so Wine's debug-string truncation cannot cut it, and falls back to the debug output otherwise:

- `draw`, `dispatch`, `list_calls`, `list_ext_calls`, `list_putter_nonzero` and `indirect`/`indirect_max_cmds_total`/`indirect_ms` come from the command-list slots (58 slots instrumented, the XS-only ones counted separately) plus `ExecuteIndirect`;
- `view_cbv/srv/uav/rtv/dsv/copy/placed` and `caller_drops` count the seven descriptor-writing slots, each with the top caller rva appended (`;0=0x.../count`); callers beyond the eight tracked per slot are counted as drops instead of disappearing;
- `translate`, `translate_ns_per_call` (sampled 1 in 256) and `translate_ms` measure `sk_translate_cpu_handle`; the SRW lock is gone since the ring mirror, so there is no lock wait to report;
- `ring_tables`, `ring_descs`, `ring_skipped`, `ring_ms` come from the ring mirror (sampled 1 in 16);
- `arena_unseen_pages`/`arena_pages` folds the write-watch baselines of every live arena page, so a guest write outside the slots shows up as a non-zero count;
- `bvh_calls`, `bvh_descs` and `bvh_kind` count the seven acceleration-structure stubs (build, canonical, batched, batched2, copy, rehydrate, rehydrate-batched), with the declared descriptor counts;
- `present`, `present ok/fail`, `present_ms_avg`, `present_ms_max` and `frame_stats`/`ok` cover the present path and the `GetFrameStatisticsX` calls (which still return `E_NOTIMPL`; the counter only records that the game asked). The duration is measured from that frame's own call to its return.

Measured on the build box (i5-12600K, mingw g++ -O2, best of three 2,000,000-iteration repetitions per counter, Wine): `list_slot_ns=0.91`, `translate_ns=1.44` (1-in-256 sampling), `view_ns=1.77`, `indirect_ns=5.34` (1-in-32), `frame_tick_ns=66.79` (once per present), 1.57 ns per list call with eight worker threads and 1.45 ns with 72, and 1.48 ns for a second 72-thread batch because the FlsAlloc callback folds a finished thread into a retired block and frees its slot. At the per-frame volumes of the per-frame inventory (52k list calls, 10k translates, 10k view calls) the projected counter cost is 79.76 us/frame; the counter itself reports the real per-frame volumes so the budget can be re-derived from a run instead of the inventory estimate. Measured in the game (run log `run-20261202-224014.log`, DLL `e964d6e5`): `emit_us_prev=18.1` for a 14-frame window, `arena_guard=0`, `present=14 ok=14 fail=0 present_ms_avg=0.0982`, and `draw=28` from the DrawIndexedX stub (slot 83), which the stub wiring now counts; before that wiring the field stayed 0 for a console-only draw path. `tests/perf_counters_test.cpp` parses and asserts every emitted field value, the present duration across a frame tick, exact totals from 8 and 72 worker threads, the caller rva capture and those costs, and runs as part of `tests/run.sh`.

## What is NOT done (honest status, end of stage b)

- Present: path D8-A **exists and is proven by the host test** (`PlaneCount>=1`, host slot map above). Missing: the **game's frame source** - the game never calls `PresentX` with a plane (D8/E3); the game's submit to the queue is not traced yet; scaling != 1:1 needs a shader from the lifter.
- `SyncTopOfPipeX`/`SyncBottomOfPipeX` (slots 131/132) are **real** ALL->ALL barriers (E4, proven by runs `x1`/`final4`); debt: per-bit-class precision once the barrier count per frame is measured, and correction evidence (UAV write -> read) needs a shader from the lifter.
- Slot 133 `CreatePlacedResourceX1` is **real** (E7/E9/E10); the 0-FAIL test log for shim `d64aad61` is kept with the review record (Windows host test).
- A `ResourceLocation` outside every xmem window is no longer an instant `E_FAIL`: `sk_window_claim` asks `VirtualQuery` for the location, takes its `AllocationBase`, requires `MEM_COMMIT` and `MEM_PRIVATE` and the location inside that region, then calls `xmem_kit_window_adopt(AllocationBase, RegionSize)` and re-resolves the window, so the heap opens at the base vkd3d needs. The game's own reservation is such a region: a run on the merged tree adopted `base=0x127c00000 size=0x1400000` (state `0x1000`, type `0x20000`) instead of refusing it.
- Every X1 refusal prints reason, location, resource dim/width/height, region base/size/state/type, location state/type, window and the adopt counters; the first 8 print in full and every 64th after that. `XMEM_KIT_ADOPT_CAP=1` was used as the negative control and produced `CreatePlacedResourceX1 refused #1 ... region base=0x127c00000 size=0x1400000 state=0x1000 type=0x20000`.
- The device window table holds 64 entries and a full table refuses with its own line. The xmem exports `xmem_kit_window_adopt_stats`, `xmem_kit_window_adopted_count`, `xmem_kit_window_release` and `xmem_kit_window_release_watch` are resolved with `GetProcAddress`, and the pin (`81aecef`) provides all four: the adopt counters come from xmem, the release watch is armed (`window watch: xmem_kit_window_release_watch armed, a released window drops its device heap`) and a released window drops its PC heap. A run on 2026-12-02 on a tree built from the pin (log `run-20261202-023810.log` on the build box) (xmem `3f25c4ec`, d3d12_xs `cfdcc876`) adopted both windows: `materialize: adopted window index=2 base=0x800000000 size=0x89800000` and `adopted window index=3 base=0x127c00000 size=0x1400000 ... adopt live=2 regions=2 windows=2 released=0`. The negative control `XMEM_KIT_ADOPT_CAP=1` (`run-20261202-024026.log`) refuses the second region with `window adopt refused (table full)` / `adopt stats table full live=1 regions=1 windows=1 released=0 peak=1 cap=1 limit=1` and the kit prints `CreatePlacedResourceX1 refused #1` for it.
- Gates passed in the real game, in order: arena readback; `CreatePlacedResourceX1` S_OK at offset 0x1600000 (64 KiB aligned); descriptor heap assert `0x141CF336C` (E13, decided as descriptor-in-arena); display plane and scope assert `0x14247AF2D`/`0x140CC2834` (E14); `CreateCommandSignature` `DISPATCH_L2` `0x1419F4F58`; `RegisterPagePoolX` cookie (E14 step 7, gate 10).
  Current gate: `int3 0x140344196` = `GetResourceAllocationInfo` returns an invalid (> 2^32) size for a resource whose desc still carries XS layout/flags (the next work).
- Slot map: flat index with the parent chain **is fixed** (`gen_slot_map_doc.py` `flat_rows()`); the cross-check against the built DLL tables matches 38/38 queue, 139/139 device, 150/150 list slots.
  Still untraced: the game's submit (`ExecuteCommandLists`/`KickoffX`/`ExecuteCommandLists2X`).
- The launcher's `runtime-upstream` overlay does not yet carry the `libvkd3d-*.dll` that `d3d12core.dll` needs (E6).
- Arena readback: the arena alias is **not available** on this platform (D7, vkd3d log evidence). The shim fails hard (`E_FAIL`) for `CreatePlacedResourceX` in the arena. If the alias exists on another platform,
  the vkd3d arena heap still accepts **buffers only** (flags 0xe1): `CreatePlacedResourceX` with a texture -> `E_INVALIDARG` + one log. A staged copy is a design decision of its own
  (synchronization point + dirty-page tracking in xmem), not implemented. Until then, **any frame that goes through arena memory is not proof**.
- Shaders: RDNA2 bytecode, no DXIL -> every PSO is `E_NOTIMPL`; `Draw*`/`Dispatch*` are passed to PC but draw nothing without a PSO (vkd3d ignores a draw with no PSO).
- Slots with no PC counterpart (50 device + 55 list, the device-list slot map kept with the review record) -> thunks per the stub rules (E_NOTIMPL / one log / fail-fast getter).
  Slots that have a counterpart but are **not** written in stage b: CopyTiles, ResolveSubresourceRegion, AtomicCopyBufferUINT(64), SetSamplePositions, SetViewInstanceMask, WriteBufferImmediate (neutral exists, slot not),
  Begin/EndRenderPass, meta commands, raytracing (Build/Emit/Copy AS, SetPipelineState1, DispatchRays(+X)), RSSetShadingRate(+X), Barrier (List7 enhanced), OMSetFrontAndBackStencilRef,
  SetProtectedResourceSession, CreatePipelineLibrary, CreateCommandList1, CreateCommittedResource1/2/3, CreatePlacedResource1/2, CreateReservedResource1/2,
  CreateSampler2, CreateShaderCacheSession, ShaderCacheControl, CreateCommandQueue1, GetResourceAllocationInfo*, GetCustomHeapProperties, MakeResident/Evict, GetResourceTiling,
  OpenExistingHeapFromFileMapping, SetEventOnMultipleFenceCompletion, SetResidencyPriority, SetBackgroundProcessingMode, every state-object/DXR device slot, shared handles.
- Non-DIRECT / bundle / copy / compute command lists are still `E_NOTIMPL` (stage a); a PSO initial state in Reset/CreateCommandList is `E_NOTIMPL`.
- Non-null `SetPrivateDataInterface`, MSAA, and dimensions other than BUFFER/TEXTURE2D -> E_NOTIMPL + one log.
