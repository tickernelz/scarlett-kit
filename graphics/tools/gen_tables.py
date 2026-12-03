import json, sys, os, re

slots = json.load(open(sys.argv[1]))
out_dir = sys.argv[2]
os.makedirs(out_dir, exist_ok=True)

COMMON = {
    "GetPrivateData": "sk_object_GetPrivateData", "SetPrivateData": "sk_object_SetPrivateData",
    "SetPrivateDataInterface": "sk_object_SetPrivateDataInterface", "SetName": "sk_object_SetName",
}

KINDS = {
    "Q": ("D3D12CommandQueue_Function_Table", "sk_queue_table", {
        "QueryInterface": "sk_queue_QueryInterface", "AddRef": "sk_queue_AddRef", "Release": "sk_queue_Release",
        "GetDevice": "sk_child_GetDevice", "ExecuteCommandLists": "sk_queue_ExecuteCommandLists",
        "Signal": "sk_queue_Signal", "Wait": "sk_queue_Wait", "GetTimestampFrequency": "sk_queue_GetTimestampFrequency",
        "GetDesc": "sk_queue_GetDesc", "SuspendX": "sk_queue_SuspendX", "ResumeX": "sk_queue_ResumeX",
        "ExecuteCommandLists2X": "sk_queue_ExecuteCommandLists2X",
        "PresentX": "sk_queue_PresentX",
        "CopyPageMappingsX": "sk_queue_CopyPageMappingsX", "ClearPageMappingsX": "sk_queue_ClearPageMappingsX",
        "CopyPageMappingsBatchX": "sk_queue_CopyPageMappingsBatchX",
    }),
    "A": ("D3D12CommandAllocator_Function_Table", "sk_allocator_table", {
        "QueryInterface": "sk_queue_QueryInterface", "AddRef": "sk_queue_AddRef", "Release": "sk_queue_Release",
        "GetDevice": "sk_child_GetDevice", "Reset": "sk_allocator_Reset",
    }),
    "H": ("D3D12DescriptorHeap_Function_Table", "sk_heap_table", {
        "QueryInterface": "sk_heap_QueryInterface", "AddRef": "sk_heap_AddRef", "Release": "sk_heap_Release",
        "GetDevice": "sk_child_GetDevice", "GetCPUDescriptorHandleForHeapStart": "sk_heap_GetCPUDescriptorHandleForHeapStart",
        "GetGPUDescriptorHandleForHeapStart": "sk_heap_GetGPUDescriptorHandleForHeapStart", "GetDesc": "sk_heap_GetDesc",
    }),
    "R": ("D3D12Resource_Function_Table", "sk_resource_table", {
        "QueryInterface": "sk_resource_QueryInterface", "AddRef": "sk_resource_AddRef", "Release": "sk_resource_Release",
        "GetDevice": "sk_child_GetDevice", "GetGPUVirtualAddress": "sk_resource_GetGPUVirtualAddress",
        "GetDesc": "sk_resource_GetDesc", "Map": "sk_resource_Map", "Unmap": "sk_resource_Unmap",
        "WriteToSubresource": "sk_resource_WriteToSubresource", "ReadFromSubresource": "sk_resource_ReadFromSubresource",
    }),
    "D": ("D3D12Device11_Function_Table", "sk_device11_table", {
        "QueryInterface": "sk_device_QueryInterface", "AddRef": "sk_device_AddRef", "Release": "sk_device_Release",
        "GetNodeCount": "sk_device_GetNodeCount", "CreateCommandQueue": "sk_device_CreateCommandQueue",
        "CreateCommandAllocator": "sk_device_CreateCommandAllocator", "CreateCommandList": "sk_device_CreateCommandList",
        "CreateCommandListX": "sk_device_CreateCommandListX",
        "CheckFeatureSupport": "sk_device_CheckFeatureSupport", "CreateDescriptorHeap": "sk_device_CreateDescriptorHeap",
        "GetDescriptorHandleIncrementSize": "sk_device_GetDescriptorHandleIncrementSize",
        "CreateCommittedResource": "sk_device_CreateCommittedResource",
        "CreateRenderTargetView": "sk_device_CreateRenderTargetView", "CopyDescriptorsSimple": "sk_device_CopyDescriptorsSimple",
        "GetDeviceRemovedReason": "sk_device_GetDeviceRemovedReason",
        "CreateRootSignature": "sk_device_CreateRootSignature",
        "CreateConstantBufferView": "sk_device_CreateConstantBufferView", "CreateShaderResourceView": "sk_device_CreateShaderResourceView",
        "CreateUnorderedAccessView": "sk_device_CreateUnorderedAccessView", "CreateDepthStencilView": "sk_device_CreateDepthStencilView",
        "CreateSampler": "sk_device_CreateSampler", "CopyDescriptors": "sk_device_CopyDescriptors",
        "CreateHeap": "sk_device_CreateHeap", "CreatePlacedResource": "sk_device_CreatePlacedResource", "CreateReservedResource": "sk_device_CreateReservedResource",
        "CreateFence": "sk_device_CreateFence", "CreateQueryHeap": "sk_device_CreateQueryHeap", "CreateCommandSignature": "sk_device_CreateCommandSignature",
        "GetCopyableFootprints": "sk_device_GetCopyableFootprints", "GetAdapterLuid": "sk_device_GetAdapterLuid",
        "CreateGraphicsPipelineState": "sk_device_CreateGraphicsPipelineState", "CreateComputePipelineState": "sk_device_CreateComputePipelineState",
        "CreatePipelineState": "sk_device_CreatePipelineState",
        "CreateGraphicsPipelineStateX": "sk_device_CreateGraphicsPipelineStateX", "CreateComputePipelineStateX": "sk_device_CreateComputePipelineStateX",
        "CreateSamplerX": "sk_device_CreateSamplerX", "GetResourceAllocationInfo": "sk_device_GetResourceAllocationInfo", "GetResourceAllocationInfo2": "sk_device_GetResourceAllocationInfo2", "CreateCommittedResource3": "sk_device_CreateCommittedResource3", "RegisterPagePoolX": "sk_device_RegisterPagePoolX", "UnregisterPagePoolX": "sk_device_UnregisterPagePoolX", "CreatePlacedRawShaderResourceViewX": "sk_device_CreatePlacedRawShaderResourceViewX", "CreatePlacedRawUnorderedAccessViewX": "sk_device_CreatePlacedRawUnorderedAccessViewX", "CreatePlacedResourceX": "sk_device_CreatePlacedResourceX", "CreatePlacedResourceX1": "sk_device_CreatePlacedResourceX1", "CreateCommittedResourceX": "sk_device_CreateCommittedResourceX",
        "OpenExistingHeapFromAddress": "sk_device_OpenExistingHeapFromAddress",
        "CreateCommandQueueX": "sk_device_CreateCommandQueueX",
        "SetFrameIntervalX": "sk_device_SetFrameIntervalX", "ScheduleFrameEventX": "sk_device_ScheduleFrameEventX",
        "WaitFrameEventX": "sk_device_WaitFrameEventX", "GetFrameStatisticsX": "sk_device_GetFrameStatisticsX",
        "GetCustomHeapProperties": "sk_device_GetCustomHeapProperties",
        "GetRaytracingAccelerationStructurePrebuildInfo": "sk_device_rt_prebuild",
        "GetRaytracingAccelerationStructurePrebuildInfoX": "sk_device_rt_prebuild_x",
    }),
    "L": ("D3D12GraphicsCommandList8_Function_Table", "sk_list8_table", {
        "SyncTopOfPipeX": "sk_list_SyncTopOfPipeX", "SyncBottomOfPipeX": "sk_list_SyncBottomOfPipeX",
        "QueryInterface": "sk_list_QueryInterface", "AddRef": "sk_list_AddRef", "Release": "sk_list_Release",
        "GetDevice": "sk_child_GetDevice", "GetType": "sk_list_GetType",
        "Close": "sk_list_Close", "Reset": "sk_list_Reset", "ClearState": "sk_list_ClearState",
        "OMSetRenderTargets": "sk_list_OMSetRenderTargets", "ClearRenderTargetView": "sk_list_ClearRenderTargetView",
        "DrawInstanced": "sk_list_DrawInstanced", "DrawIndexedInstanced": "sk_list_DrawIndexedInstanced", "Dispatch": "sk_list_Dispatch",
        "CopyBufferRegion": "sk_list_CopyBufferRegion", "CopyTextureRegion": "sk_list_CopyTextureRegion", "CopyTextureRegionX": "sk_list_CopyTextureRegionX",
        "CopyResource": "sk_list_CopyResource", "CopyResourceX": "sk_list_CopyResourceX", "ResolveSubresource": "sk_list_ResolveSubresource",
        "IASetPrimitiveTopology": "sk_list_IASetPrimitiveTopology", "RSSetViewports": "sk_list_RSSetViewports", "RSSetScissorRects": "sk_list_RSSetScissorRects",
        "OMSetBlendFactor": "sk_list_OMSetBlendFactor", "OMSetStencilRef": "sk_list_OMSetStencilRef", "SetPipelineState": "sk_list_SetPipelineState",
        "ResourceBarrier": "sk_list_ResourceBarrier", "ResourceBarrierX": "sk_list_ResourceBarrierX",
        "Barrier": "sk_list_Barrier",
        "Write32BitValueBottomOfPipeX": "sk_list_Write32BitValueBottomOfPipeX",
        "Write64BitValueBottomOfPipeX": "sk_list_Write64BitValueBottomOfPipeX",
        "Wait64BitValueX": "sk_list_Wait64BitValueX",
        "BeginQuery": "sk_list_BeginQuery", "EndQuery": "sk_list_EndQuery", "ResolveQueryData": "sk_list_ResolveQueryData", "SetPredication": "sk_list_SetPredication",
        "SetDescriptorHeaps": "sk_list_SetDescriptorHeaps", "SetComputeRootSignature": "sk_list_SetComputeRootSignature", "SetGraphicsRootSignature": "sk_list_SetGraphicsRootSignature",
        "SetComputeRootDescriptorTable": "sk_list_SetComputeRootDescriptorTable", "SetGraphicsRootDescriptorTable": "sk_list_SetGraphicsRootDescriptorTable",
        "SetComputeRoot32BitConstant": "sk_list_SetComputeRoot32BitConstant", "SetGraphicsRoot32BitConstant": "sk_list_SetGraphicsRoot32BitConstant",
        "SetComputeRoot32BitConstants": "sk_list_SetComputeRoot32BitConstants", "SetGraphicsRoot32BitConstants": "sk_list_SetGraphicsRoot32BitConstants",
        "SetComputeRootConstantBufferView": "sk_list_SetComputeRootConstantBufferView", "SetGraphicsRootConstantBufferView": "sk_list_SetGraphicsRootConstantBufferView",
        "SetComputeRootShaderResourceView": "sk_list_SetComputeRootShaderResourceView", "SetGraphicsRootShaderResourceView": "sk_list_SetGraphicsRootShaderResourceView",
        "SetComputeRootUnorderedAccessView": "sk_list_SetComputeRootUnorderedAccessView", "SetGraphicsRootUnorderedAccessView": "sk_list_SetGraphicsRootUnorderedAccessView",
        "IASetIndexBuffer": "sk_list_IASetIndexBuffer", "IASetVertexBuffers": "sk_list_IASetVertexBuffers", "SOSetTargets": "sk_list_SOSetTargets",
        "ClearDepthStencilView": "sk_list_ClearDepthStencilView", "ClearUnorderedAccessViewUint": "sk_list_ClearUnorderedAccessViewUint",
        "ClearUnorderedAccessViewFloat": "sk_list_ClearUnorderedAccessViewFloat", "DiscardResource": "sk_list_DiscardResource",
        "SetMarker": "sk_list_SetMarker", "BeginEvent": "sk_list_BeginEvent", "EndEvent": "sk_list_EndEvent",
        "ExecuteIndirect": "sk_list_ExecuteIndirect", "ExecuteBundle": "sk_list_ExecuteBundle", "DispatchX": "sk_list_DispatchX", "DispatchMeshX": "sk_list_DispatchMeshX",
        "WriteBufferImmediate": "sk_list_WriteBufferImmediate",
        "OMSetDepthBoundsX": "sk_list_OMSetDepthBoundsX", "ResetX": "sk_list_ResetX",
        "BuildRaytracingAccelerationStructure": "sk_list_rt_build",
        "BuildRaytracingAccelerationStructureBatchedX": "sk_list_rt_build_batched",
        "BuildRaytracingAccelerationStructureBatched2X": "sk_list_rt_build_batched2",
        "CopyRaytracingAccelerationStructure": "sk_list_rt_copy",
        "EmitRaytracingAccelerationStructurePostbuildInfo": "sk_list_rt_emit_postbuild",
    }),
    "RS": ("D3D12RootSignature_Function_Table", "sk_rootsig_table", {
        "QueryInterface": "sk_rootsig_QueryInterface", "AddRef": "sk_rootsig_AddRef", "Release": "sk_rootsig_Release",
        "GetDevice": "sk_child_GetDevice", "GetComputeDescriptorX": "sk_rootsig_GetComputeDescriptorX",
    }),
    "F1": ("D3D12Fence1_Function_Table", "sk_fence1_table", {
        "QueryInterface": "sk_fence_QueryInterface", "AddRef": "sk_fence_AddRef", "Release": "sk_fence_Release",
        "GetDevice": "sk_child_GetDevice", "GetCompletedValue": "sk_fence_GetCompletedValue", "SetEventOnCompletion": "sk_fence_SetEventOnCompletion", "Signal": "sk_fence_Signal",
        "GetCreationFlags": "sk_fence_GetCreationFlags", "GetGpuAddressX": "sk_fence_GetGpuAddressX",
    }),
    "H2": ("D3D12Heap_Function_Table", "sk_d3d12_heap_table", {
        "QueryInterface": "sk_d3d12heap_QueryInterface", "AddRef": "sk_d3d12heap_AddRef", "Release": "sk_d3d12heap_Release",
        "GetDevice": "sk_child_GetDevice", "GetDesc": "sk_d3d12heap_GetDesc",
    }),
    "QH": ("D3D12QueryHeap_Function_Table", "sk_queryheap_table", {
        "QueryInterface": "sk_queryheap_QueryInterface", "AddRef": "sk_queryheap_AddRef", "Release": "sk_queryheap_Release",
        "GetDevice": "sk_child_GetDevice",
    }),
    "CS": ("D3D12CommandSignature_Function_Table", "sk_cmdsig_table", {
        "QueryInterface": "sk_cmdsig_QueryInterface", "AddRef": "sk_cmdsig_AddRef", "Release": "sk_cmdsig_Release",
        "GetDevice": "sk_child_GetDevice",
    }),
    "PSO": ("D3D12PipelineState_Function_Table", "sk_pso_table", {
        "QueryInterface": "sk_pso_QueryInterface", "AddRef": "sk_pso_AddRef", "Release": "sk_pso_Release",
        "GetDevice": "sk_child_GetDevice", "GetCachedBlob": "sk_pso_GetCachedBlob",
    }),
}

tables = {t["name"]: t for t in slots["tables"]}

def chain(table):
    out = []
    cur = table
    while cur:
        out.append(cur)
        cur = tables[cur]["parent"]
    out.reverse()
    return out

def strip_sal(text):
    out = []
    i = 0
    n = len(text)
    while i < n:
        is_start = i == 0 or not (text[i - 1].isalnum() or text[i - 1] == "_")
        if text[i] == "_" and is_start:
            j = i + 1
            while j < n and (text[j].isalnum() or text[j] == "_"):
                j += 1
            if j < n and text[j] == "(":
                depth = 0
                k = j
                while k < n:
                    if text[k] == "(":
                        depth += 1
                    elif text[k] == ")":
                        depth -= 1
                        if depth == 0:
                            break
                    k += 1
                i = k + 1
                continue
            i = j
            continue
        out.append(text[i])
        i += 1
    return "".join(out)

def clean_params(params):
    p = strip_sal(params)
    p = re.sub(r"\bconst\b", "const ", p)
    p = re.sub(r"\s+", " ", p)
    p = re.sub(r"\(\s*", "(", p)
    p = re.sub(r"\s*\)", ")", p)
    p = re.sub(r",\s*\)", ")", p)
    p = re.sub(r"\(\s*,", "(", p)
    p = re.sub(r"\s*,\s*", ", ", p)
    p = re.sub(r"\s*\*", "*", p)
    p = re.sub(r"\*\s+", "* ", p)
    p = re.sub(r",\s+", ", ", p)
    return p.strip()

def is_getter(raw_params):
    return re.search(r"_Out_|_Outptr|_Out_writes|_Outptr_opt|_Outptr_result", raw_params) is not None

BVH_COUNTED = {
    "BuildRaytracingAccelerationStructure": 0,
    "BuildRaytracingAccelerationStructureFromCanonicalBVH": 1,
    "BuildRaytracingAccelerationStructureBatchedX": 2,
    "BuildRaytracingAccelerationStructureBatched2X": 3,
    "CopyRaytracingAccelerationStructure": 4,
    "RehydrateRaytracingAccelerationStructureX": 5,
    "RehydrateRaytracingAccelerationStructureBatchedX": 6,
}

BVH_COUNT_LINE = {0: "sk_perf_bvh_call(0, 1, pDesc ? pDesc->Inputs.NumDescs : 0);\n    ",
                  1: "sk_perf_bvh_call(1, 1, 0);\n    ",
                  2: "sk_perf_bvh_call(2, NumBuildDescs, 0);\n    ",
                  3: "sk_perf_bvh_call(3, NumBuildDescs, 0);\n    ",
                  4: "sk_perf_bvh_call(4, 1, 0);\n    ",
                  5: "sk_perf_bvh_call(5, 1, 0);\n    ",
                  6: "sk_perf_bvh_call(6, NumInputs, 0);\n    "}

def stub_name(table, member):
    return "sk_stub_" + table.replace("_Function_Table", "") + "_" + member

def first_param_name(clean):
    inner = clean.strip()
    if inner.startswith("(") and inner.endswith(")"):
        inner = inner[1:-1]
    first = inner.split(",")[0].strip()
    if not first:
        return None
    return first.split()[-1].lstrip("*")


def stub_body(table, member, ret, raw_params, clean, flat_index):
    name = stub_name(table, member)
    label = table.replace("_Function_Table", "") + "." + member + " (slot " + str(flat_index) + ", offset 0x" + format(flat_index * 8, "x") + ")"
    flag = "sk_stub_logged_" + table.replace("_Function_Table", "") + "_" + member
    counted = BVH_COUNTED.get(member)
    count_line = BVH_COUNT_LINE[counted] if counted is not None else ""
    if table.startswith("D3D12GraphicsCommandList") and member.startswith(("Draw", "Dispatch", "Execute")):
        arg = first_param_name(clean)
        if arg:
            ext = 1 if member.endswith("X") else 0
            count_line = count_line + "sk_perf_list_slot(%d, %d, %s);\n    " % (flat_index, ext, arg)
    if ret == "HRESULT":
        return name, ('    ' + count_line + 'if (InterlockedCompareExchange(&%s, 1, 0) == 0)\n        sk_stub_log("unimplemented slot: %s -> E_NOTIMPL", __builtin_return_address(0));\n'
                      '    return E_NOTIMPL;\n') % (flag, label)
    if ret == "void":
        if is_getter(raw_params):
            return name, '    ' + count_line + 'sk_stub_getter_unimplemented("%s", __builtin_return_address(0));\n' % label
        return name, ('    ' + count_line + 'if (InterlockedCompareExchange(&%s, 1, 0) == 0)\n        sk_stub_log("unimplemented command slot ignored: %s", __builtin_return_address(0));\n') % (flag, label)
    return name, ('    ' + count_line + 'if (InterlockedCompareExchange(&%s, 1, 0) == 0)\n        sk_stub_enter("%s", sizeof(%s) <= 8 && std::is_trivially_copyable<%s>::value, __builtin_return_address(0));\n'
                  '    return sk_stub_value<%s>();\n') % (flag, label, ret, ret, ret)

stubs = []
protos = {}
FLAT = {}
for kind, (root, var, impl) in KINDS.items():
    idx = 0
    for tbl in chain(root):
        for m in tables[tbl]["members"]:
            FLAT[(tbl, m)] = idx
            idx += 1
for kind, (root, var, impl) in KINDS.items():
    with open(os.path.join(out_dir, var + ".inc"), "w") as f:
        f.write("extern const " + root + " " + var + ";\n")
    for tbl in chain(root):
        t = tables[tbl]
        short = tbl.replace("_Function_Table", "")
        for i, m in enumerate(t["members"]):
            fn = impl.get(m) or COMMON.get(m)
            ret, raw = t["sigs"][i]
            clean = clean_params(raw)
            flat_index = FLAT[(tbl, m)]
            if fn is not None:
                if fn not in protos:
                    protos[fn] = ret + " D3DAPI " + fn + clean + ";"
                continue
            sname, body = stub_body(tbl, m, ret, raw, clean, flat_index)
            key = sname
            if key not in protos:
                protos[key] = "static " + ret + " D3DAPI " + sname + clean + " {\n" + body + "}\n"
                stubs.append(key)
    print("declared", var, "slots:", sum(len(tables[x]["members"]) for x in chain(root)))

def emit_nested(table, impl, indent):
    t = tables[table]
    pad = "    " * indent
    s = pad + "{\n"
    if t["parent"]:
        s += pad + "    ." + t["parent_field"] + " = "
        s += emit_nested(t["parent"], impl, indent + 1).lstrip() + ",\n"
    for m in t["members"]:
        fn = impl.get(m) or COMMON.get(m) or stub_name(table, m)
        s += pad + "    ." + m + " = " + fn + ",\n"
    s += pad + "}"
    return s

with open(os.path.join(out_dir, "sk_tables.inc"), "w") as f:
    f.write("#include <type_traits>\n")
    f.write("#include <string.h>\n")
    f.write("namespace {\n")
    for fn in sorted(protos):
        if fn.startswith("sk_stub_"):
            f.write("static volatile LONG " + fn.replace("sk_stub_", "sk_stub_logged_", 1) + " = 0;\n")
    for fn in sorted(protos):
        if fn.startswith("sk_stub_"):
            f.write(protos[fn] + "\n")
    f.write("}\n")
    f.write("static_assert(std::is_trivially_copyable<D3D12_CPU_DESCRIPTOR_HANDLE>::value && std::is_trivially_copyable<D3D12_GPU_DESCRIPTOR_HANDLE>::value && std::is_trivially_copyable<LUID>::value, \"rax-return types must stay trivially copyable\");\n")
    for kind, (root, var, impl) in KINDS.items():
        f.write("const " + root + " " + var + " =\n" + emit_nested(root, impl, 1) + ";\n\n")

with open(os.path.join(out_dir, "sk_slots_proto.inc"), "w") as f:
    f.write('extern "C" {\n')
    for fn in sorted(protos):
        if not fn.startswith("sk_stub_"):
            f.write(protos[fn] + "\n")
    f.write("}\n")
print("implemented protos:", len([k for k in protos if not k.startswith("sk_stub_")]), "stub thunks:", len(stubs))
