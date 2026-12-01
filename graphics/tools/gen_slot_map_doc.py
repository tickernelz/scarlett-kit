import json, os, sys, collections

HERE = os.path.dirname(os.path.abspath(__file__))

SITES = json.load(open(sys.argv[1]))
ALL = json.load(open(sys.argv[2]))
OUT = sys.argv[3]
slots = json.load(open(os.path.join(HERE, "slots.json")))
tables = {t["name"]: t for t in slots["tables"]}
NAMED = ("D3D12CommandQueue", "D3D12CommandAllocator", "D3D12DescriptorHeap", "D3D12Resource", "D3D12Heap", "D3D12Fence",
         "D3D12RootSignature", "D3D12CommandSignature", "D3D12QueryHeap", "D3D12PipelineState")

_flat_cache = {}

def flat_rows(name):
    if name not in _flat_cache:
        t = tables[name]
        rows = flat_rows(t["parent"]) if t["parent"] else []
        rows = rows + [{"table": name, "own_index": i, "member": m, "flat_index": len(rows) + i} for i, m in enumerate(t["members"])]
        _flat_cache[name] = rows
    return _flat_cache[name]

def row_at(name, off):
    for e in flat_rows(name):
        if e["flat_index"] * 8 == off:
            return e
    return None

def names_at(off):
    out = {}
    for key, label in (("device11_flat", "device"), ("list8_flat", "list")):
        for e in slots[key]:
            if e["flat_index"] * 8 == off:
                out[label] = e["member"]
    for t in slots["tables"]:
        label = t["name"].replace("_Function_Table", "")
        if label in NAMED:
            e = row_at(t["name"], off)
            if e:
                out[label] = e["member"]
    return out

def sig_of(kind, off):
    if kind == "device":
        for e in slots["device11_flat"]:
            if e["flat_index"] * 8 == off:
                return tables[e["table"]]["returns"][e["own_index"]]
        return ""
    e = row_at(kind + "_Function_Table", off)
    return tables[e["table"]]["returns"][e["own_index"]] if e else ""

all_counts = collections.Counter(int(o, 16) for _, o, _ in ALL["sites"])
g_counts = collections.Counter((int(o, 16), k) for _, o, _, k in SITES)
g_where = collections.defaultdict(list)
for a, o, fn, k in SITES:
    g_where[(int(o, 16), k)].append("0x%s" % a)

BOOT = [
    ("0x1424785b7", "exports D3D12XboxCreateDevice", "rcx=0 (pAdapter NULL); rdx=&params at 0xd0(%rsp): Version=0x20004, ProcessDebugFlags=0x100000 (INSTRUMENTED), GraphicsCommandQueueRingSizeBytes=byte[0x14a943954], GraphicsScratchMemorySizeBytes=byte[0x14a943957], ComputeScratchMemorySizeBytes=1, DisableGeometryShaderAllocations=0x20, DisableTessellationShaderAllocations=1, sisanya 0; r8=IID_ID3D12Device11 (5405c344-d457-444e-b4dd-2366e45aee39); r9=&out 0x1475df048",
     "HRESULT checked (js -> bail). the device is copied to 0x148759d00 and 10 other globals; the game's only device (default adapter)."),
    ("0x142478698", "device 49 SetDriverHintX (+0x188)", "rcx=device; rdx=0x11f; r8=1; only if the OS version >= 0xa000065f4259c",
     "return UINT64 ignored. A 0 stub is enough (no PC counterpart)."),
    ("0x14247870d / 0x142478731 / 0x142478758", "device 26 GetCustomHeapProperties (+0xd0)", "rcx=&out D3D12_HEAP_PROPERTIES (stack, lea 0xd0(%rsp)); rdx=device [0x148759d00]; r8d = 0 nodeMask; r9d = 1 UPLOAD, 2 READBACK, 3 CUSTOM (penomoran header GDKX == PC)",
     "returns a 20 B struct: ABI MS x64 puts the hidden return pointer in RCX and pDevice in RDX - same as the GDKX slot prototype compiled by g++ (disasm sk_device_GetCustomHeapProperties). the game uses the result as the heap-type key."),
    ("0x14247878a", "device 8 CreateCommandQueue (+0x40)", "rcx=device; rdx=&D3D12_COMMAND_QUEUE_DESC {Type=0 DIRECT, Priority=0, Flags=0, NodeMask=1}; r8=IID_ID3D12CommandQueue (0ec870a6-5d7e-4c22-8cfc-5baae07616ed); r9=&out",
     "out stored to 0x1475e7020/28 and 0x148759ff8 = the main queue (present + submit)."),
    ("0x142478813", "device 48 CreateCommandQueueX (+0x180)", "desc {Type=2 COMPUTE, Flags=0, EngineOrPipeIndex=1, QueueIndex=0}", "queue compute #1 (0x1475e7038)."),
    ("0x142478853", "device 48 CreateCommandQueueX (+0x180)", "desc {Type=2, Flags=0, EngineOrPipeIndex=0, QueueIndex=1} (vmovddup from 0x14615c1b0)", "compute queue #2 (0x1475e7040)."),
    ("0x142478893", "device 48 CreateCommandQueueX (+0x180)", "desc {Type=2, Flags=0, EngineOrPipeIndex=3, QueueIndex=0}", "queue compute #3 (0x1475e7048)."),
    ("0x1424788d3", "device 48 CreateCommandQueueX (+0x180)", "desc {Type=2, Flags=0, EngineOrPipeIndex=0, QueueIndex=1}", "queue compute #4 (0x1475e7050)."),
    ("0x142478b2d", "device 9 CreateCommandAllocator (+0x48)", "rcx=device; edx=0 DIRECT; r8=IID_ID3D12CommandAllocator (6102dee4-af59-4b09-b999-b44d73f09b24); r9=&out", "allocator list DIRECT pertama."),
    ("0x142478b71", "device 73 CreateCommandListX (+0x248)", "rcx=device; rdx=&D3D12XBOX_COMMAND_LIST_DESC {Type=0 DIRECT, Flags=0x2 DISABLE_AUTOMATIC_KICKOFFS, NodeMask=1, ResourceBarrierBatchSize=0}; r8=allocator; r9=NULL initial state; [rsp+0x20]=IID_ID3D12GraphicsCommandList6 (c3827890-4024-474c-98cf-645b51dc4874); [rsp+0x28]=&out",
     "list DIRECT pertama. Shim menolak Flags!=0 (E_NOTIMPL) -> game int3."),
    ("0x142478b9e", "list 132 SyncBottomOfPipeX (+0x420)", "rcx=list; edx=0x700000 (CS|VS|PS_PARTIAL_FLUSH); r8d=0; r9d=0; [rsp+0x20]=0xffffffffffffff00; [rsp+0x28]=0", "void. Stub log-ok benar (PC sync via barrier)."),
    ("0x142478bbf", "list 131 SyncTopOfPipeX (+0x418)", "rcx=list; edx=0xc3c0; r8d=0x80020000 (ControlFlags); r9d=0; [rsp+0x20]=0xffffffffffffff00; [rsp+0x28]=0", "void. Stub log-ok."),
    ("0x142478bcd", "list 9 Close (+0x48)", "rcx=list", "HRESULT checked (int3 on failure)."),
    ("0x142478c3b", "device 9 CreateCommandAllocator (+0x48)", "edx=2 COMPUTE; loop r13=1..4", "4 allocator COMPUTE."),
    ("0x142478c70", "device 73 CreateCommandListX (+0x248)", "desc {Type=2 COMPUTE, Flags=0x2, NodeMask=1, BatchSize=0}; compute allocator; IID List6", "COMPUTE list (loop 1..4), followed by the same Sync/Close."),
    ("0x142478de4", "device 79 ScheduleFrameEventX (+0x278)", "rcx=device; edx=2 DISPLAY_FLIP; r8d=0; r9=NULL; [rsp+0x20]=0", "HRESULT dicek. Dipanggil ulang tiap frame present (0x1424900e3)."),
    ("0x142482405 / 0x142482448 / 0x142484637", "device 80 WaitFrameEventX (+0x280)", "rcx=device; three sites in frame loop", "HRESULT. The game waits for the flip here; a stub E_NOTIMPL stops the render loop."),
    ("0x142478e42 / e5f / e71 / e83 / e9a", "device 15 GetDescriptorHandleIncrementSize (+0x78)", "edx = 0 CBV_SRV_UAV, 1 SAMPLER, 2 RTV, 3 DSV, 4 (XS: outside the 4 PC types)", "UINT -> ring of 5 dwords at 0x1475e7000.. type 4 must be real (console)."),
    ("0x14249009f", "queue 23 SuspendX (+0xb8)", "rcx=queue utama [0x148759ff8]; edx=0 Flags", "HRESULT ignored. Awal helper frame 0x142490080."),
    ("0x1424900b4", "queue 24 ResumeX (+0xc0)", "rcx=main queue; no arguments", "HRESULT ignored. Then ScheduleFrameEventX(DISPLAY_FLIP) at 0x1424900e3. This frame helper does NOT call PresentX."),
    ("0x1424841a6", "queue 18 GetTimestampFrequency (+0x90)", "rcx=queue; rdx=&out UINT64", "HRESULT; shim mengisi through queue_get_timestamp_frequency."),
    ("0x14248bcc4..cf8", "queue 2 Release (+0x10)", "rcx=queue (main + 4 compute queues)", "ULONG; 5x Release at shutdown, not a submit."),
    ("0x14248b68a / 0x14248d847", "queue 32 PresentX (+0x100)", "rcx=queue utama; edx=0 (PlaneCount=0); r8d=0; r9d=0", "PresentX(0, NULL, NULL) - only in two shutdown functions; the game never hands a plane to PresentX. The frame source has not been found."),
]

def main():
    L = []
    L.append("# M2b: map of the D3D12X slots the game calls (from the binary, not guessed)\n\n")
    L.append("Sources: `evidence/text.asm` (objdump -d) + `.pdata` function bounds + `kit/graphics/tools/slots.json` (slot order = declaration order in `evidence/gdk/d3d12_xs.h`). ")
    L.append("Regenerate: `python3 kit/graphics/tools/scan_callsites.py evidence/m2b-callsites.json` (pattern `mov (%rX),%rA ; call *off(%rA)`, 31,930 sites) and `python3 kit/graphics/tools/scan_globals.py evidence/m2b-callsites-globals.json` (source register traced to the game's device/queue globals, 75 sites), then `gen_slot_map_doc.py`.\n\n")
    L.append("Slot index = FLAT index including the parent chain (each table places its parent table as the first member: GraphicsUnknown 3 + Object 1 + DeviceChild 1 + Pageable 1 = 8 slots before its own members; `D3D12CommandQueue` = 38 flat). \"flat\" is recomputed from `parent` in `slots.json` by `flat_rows()` and exactly matches `device11_flat`/`list8_flat`.\n\n")
    L.append("The `sites` column in the offset table = number of call-sites in the whole binary with the `m_pFunction` pattern at that offset: **an upper bound**, because the same pattern is used by every Function_Table-style GDKX interface and slots 0..8 belong to every table. What is **proven** to belong to D3D12X is the per-object table (source register traced to the game's device/queue globals) and the boot path.\n\n")
    L.append("## 1. Boot path (real order from the game's device init function 0x142478440..0x142478e9a + present helper 0x142490080)\n\n")
    L.append("| address | slot | arguments read | meaning |\n|---|---|---|---|\n")
    for addr, slot, args, note in BOOT:
        L.append("| `%s` | %s | %s | %s |\n" % (addr, slot, args, note))
    L.append("\n## 2. Device slots with call-sites traced to the game's device global\n\n")
    L.append("| off | slot | member | return | sites | alamat |\n|---|---|---|---|---|---|\n")
    for (off, kind), n in sorted(g_counts.items(), key=lambda kv: kv[0]):
        if kind != "device":
            continue
        e = row_at("D3D12Device11_Function_Table", off)
        L.append("| 0x%03x | %d | %s | %s | %d | %s |\n" % (off, off // 8, e["member"] if e else "(outside the table)", sig_of("device", off), n, " ".join(g_where[(off, kind)])))
    L.append("\n## 3. Queue slots with call-sites traced to the game's queue global\n\n")
    L.append("| off | slot | member | return | sites | alamat |\n|---|---|---|---|---|---|\n")
    for (off, kind), n in sorted(g_counts.items(), key=lambda kv: kv[0]):
        if kind != "queue":
            continue
        e = row_at("D3D12CommandQueue_Function_Table", off)
        L.append("| 0x%03x | %d | %s | %s | %d | %s |\n" % (off, off // 8, e["member"] if e else "(outside the table)", sig_of("D3D12CommandQueue", off), n, " ".join(g_where[(off, kind)])))
    L.append("\n## 4. Offset histogram over the whole binary (upper bound per offset; name = candidate interfaces at that offset)\n\n")
    L.append("| off | slot | sites | candidate interfaces at that offset |\n|---|---|---|---|\n")
    for off, n in all_counts.most_common():
        L.append("| 0x%03x | %d | %d | %s |\n" % (off, off // 8, n, ", ".join("%s:%s" % (k, v) for k, v in sorted(names_at(off).items()))))
    open(OUT, "w").write("".join(L))
    print("wrote", OUT, "device rows", sum(1 for (o, k) in g_counts if k == "device"), "queue rows", sum(1 for (o, k) in g_counts if k == "queue"))

main()
