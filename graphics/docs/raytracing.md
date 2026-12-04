# Ray tracing

The kit answers every ray-tracing entry point the console build reaches with a real PC D3D12 call, on the PC device the shim
already owns (vkd3d-proton -> `VK_KHR_acceleration_structure` + `ray_query` on the RX 6800 XT). Anything the PC cannot
represent is refused with one logged line and a counter, never silently ignored.

## Measured on this box (2026-12-03)

| Fact | Value | Source |
|---|---|---|
| Ray tracing tier the PC device reports | `D3D12_RAYTRACING_TIER_1_1` (0xb) | `vkd3d-proton cae8353ed`, RADV 26.2.7, `tests/rt_query_test.exe` |
| BLAS, 1 triangle (12-byte stride) | result 384 B, scratch 65780 B, update 4 B | same |
| TLAS, 1 instance | result 448 B, scratch 98596 B | same |
| Ray query against that TLAS | hit at t = 1.0000, bary = 0.2500, instance ID 7 | same, `tests/rt_query.hlsl` |
| `sizeof(D3D12_RAYTRACING_GEOMETRY_DESC)` on both sides | 56 B, identical field order | `static_assert` in `xbox_side/xbox_rt.cpp` and `pc_side/pc_d3d12.cpp` |

## What maps, and how

The Xbox structs and the PC structs are the same size and field order (the `static_assert`s pin it), so the shim copies
the desc, validates it, and hands it to `ID3D12GraphicsCommandList4` / `ID3D12Device5`.

| Xbox entry point | PC call |
|---|---|
| `ID3D12Device5::GetRaytracingAccelerationStructurePrebuildInfo` | same method on `ID3D12Device5` |
| `ID3D12Device8::GetRaytracingAccelerationStructurePrebuildInfoX(inputs, stream, info)` | same, with the stream checked first |
| `ID3D12GraphicsCommandList4::BuildRaytracingAccelerationStructure(desc, numPostbuild, postbuild)` | same signature on the PC list |
| `ID3D12GraphicsCommandList6::BuildRaytracingAccelerationStructureBatched2X(count, descs)` | one PC build per desc, plus `EmitRaytracingAccelerationStructurePostbuildInfo` for each postbuild desc |
| `ID3D12GraphicsCommandList6::BuildRaytracingAccelerationStructureBatchedX(count, descs)` | same, without the stream |
| `ID3D12GraphicsCommandList4::EmitRaytracingAccelerationStructurePostbuildInfo` | same method |
| `ID3D12GraphicsCommandList4::CopyRaytracingAccelerationStructure(dst, src, mode)` | same, modes 0..4 |

The `D3D12XBOX_XDXR_STREAM_DESC` ("ExtraOptions") is walked as 16-byte subobjects:

- **PARAMS1 / PARAMS2 / PARAMS3 at their default values** are accepted (they only ask for the internal defaults); a
  non-default box, treelet, triangle-split, k-DOP, TLAS-optimisation or instance-split value is refused.
- **`NumberOfElementsAllocated` (PARAMS2)** has no PC build-time effect but sizes the prebuild, so it is passed as an
  instance-count override to `GetRaytracingAccelerationStructurePrebuildInfo`.

## What is refused (one logged line, counted in `sk_rt_stats`)

- `D3D12XBOX_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_DEHYDRATE` (0x40000000) and any flag outside 0x3f.
- Copy modes `SERIALIZE_AND_COMPRESS` / `SERIALIZE_AND_COMPRESS_FOR_GPU` (0x80000005/6).
- Postbuild info type `D3D12XBOX_RAYTRACING_ACCELERATION_STRUCTURE_POSTBUILD_INFO_OFFLINE_STATISTICS` (0x10).
- `BuildRaytracingAccelerationStructureFromCanonicalBVH` (console offline BVH stream) stays an honest stub: the canonical
  node format has no PC counterpart.
- `RehydrateRaytracingAccelerationStructureBatched2X` still returns `E_NOTIMPL`: a console serialized BVH cannot be
  deserialized by any PC driver.

## Counters

`d3d12_xs.dll` exports `sk_rt_stats(void* out_16_u64)`: prebuild calls / answered / refused, builds, BLAS, TLAS,
geometries, triangles, AABBs, instances, build refusals, copy calls, copy refusals, postbuild calls, zero-size prebuilds.

`XboxBvhBuilder.dll` reaches the same path through `sk_rt_prebuild_info`, `sk_rt_build_batched` and `sk_rt_copy_as`.
Its prebuild answers with the PC measurement; only when the PC device cannot answer does it fall back to the fixed 32 MiB
upper bound, with a log line that says so.

## Tests

`bash tests/rt_run.sh <runtime dir> [base d3d12_xs.dll] <run dir>`

- `tests/rt_query_test.exe`: raw PC D3D12, builds a 1-triangle BLAS and a 1-instance TLAS, dispatches
  `tests/rt_query.hlsl` (dxc, `cs_6_5`) and requires a committed triangle hit at t ~ 1.
- `tests/rt_shim_test.exe`: drives the Xbox-facing slots of the shim, requires a non-zero prebuild, two real builds, the
  DEHYDRATE refusal and a zero-desc refusal. Fails on a shim without the RT path (measured: base exit 2, fixed exit 0).
