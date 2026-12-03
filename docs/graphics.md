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
| `pc_side/` | `pc_headers/d3d12.h` (SDK 10.0.26100 from `tools/fetch-headers.sh`, **without** `_MSC_VER`) | LoadLibrary d3d12.dll, wraps the PC objects |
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
The probe waits for the GPU readback in slices (`SK_ARENA_PROBE_SLICE_MS`, default 5000) up to a total budget
(`SK_ARENA_PROBE_MS`, default 60000). A wait that exhausts the budget proves nothing: the window stays unproven and the next call
re-probes it. Only a completed readback whose bytes differ from the CPU pattern publishes the negative verdict. The
completion event is registered before the copy is submitted, and the fence value is polled once the wait budget runs out, so
a completion that lands between the signal and the registration is not mistaken for a stall.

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
…

…

…
- Non-null `SetPrivateDataInterface`, MSAA, and dimensions other than BUFFER/TEXTURE2D -> E_NOTIMPL + one log.
[[omp-fabric:truncated]] {"tool":"read","partial":true,"reasons":["byteBudget"],"totalBytes":115050,"deliveredBytes":51098,"continue":null,"note":"A single line exceeded the host per-read byte budget and no read selector continues a partial line; split the file (omp.bash with fold or split) and read the pieces."}
