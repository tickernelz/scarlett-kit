# graphics: the d3d12_xs.dll replacement

The title imports three names from `d3d12_xs.dll`: `D3D12XboxCreateDevice`, `D3D12ConfigureVirtualMemoryX` and `D3D12SerializeVersionedRootSignature`. Everything else runs through the object that `D3D12XboxCreateDevice` returns. On the console that object is not a COM vtable: it stores a function-table pointer at offset 0 and every interface casts it to its own table. This module rebuilds those tables, translates console descriptors into PC D3D12 descriptors, and presents through a PC swap chain.

`xbox_side/` is compiled against the GDKX headers and speaks the console shape; `pc_side/` is compiled against the PC D3D12 headers and talks to vkd3d-proton or native D3D12. They meet in `neutral/neutral_api.h`. The slot order and object sizes are generated from the headers and pinned by `static_assert`, never guessed.

## Build

Fetch the headers first (`tools/fetch-headers.sh`, see the top-level README), then:

```sh
bash graphics/build.sh
```

That writes `graphics/build/d3d12_xs.dll` and prints its export table. It needs `evidence/gdk/d3d12_xs.h` and `graphics/pc_headers/`; without them it fails before compiling anything. The link uses `-Wl,--no-insert-timestamp`, so two builds of the same source give the same `.text`. `bash graphics/build.sh --pc-only` compiles the three `pc_side` translation units and needs only `graphics/pc_headers/`, which is what CI runs; a missing header stops either mode with exit 75 and the fetch command instead of a compiler error.

## Test

```sh
bash graphics/tests/run.sh [proton-files-dir] [proton-root]
```

`run.sh` builds `slot_order_test`, `fence1_slot_test`, `fence_hotpath_bench`, `cpu_shim_test`, `abi_probe`, `flag_translation_test`, `pso_translate_test`, `pso_resolve_test` and `dxil_race_test`, then, when given a Proton files directory, runs them under Wine with vkd3d-proton on the path. Under Wine it also renders the probe blobs through `graphics/tools/dxil_cache.py` and repeats `dxil_race_test` `SK_RACE_REPEAT` times (default 120; a value below 1, a non-number or more than 6 digits exits 2) so one lucky process cannot hide a cold-start race. Without that argument it builds only and says so. The host tests (`host_present_test`, `slot_semantics_test`) run on Linux through `make -C host check` and the scripts beside them. `make -C host check` also runs `graphics/tools/test_dxil_cache.py`, which writes a `.dxil` file through the offline tool and asserts that the kit's parser accepts it and refuses a wrong source sha256, a missing header, an old lifter version and a truncated payload. The same check runs `host/out/dxil_race_host` under ASan: eight threads per barrier on a cold cache, 64 keys, every thread must read the cached payload, so a lookup path that frees or hands out the wrong pointer aborts the run instead of passing under Wine.

A test that needs the GPU prints the measurement it took; a failure prints the slot and the HRESULT. `graphics/tests/run.sh` is also the place to reproduce a coverage number from run logs quoted in [docs/graphics.md](../docs/graphics.md).

## Where the numbers live

- [docs/graphics.md](../docs/graphics.md): descriptors, heaps, resources, fences, present, and what is not done
- [docs/coverage.md](../docs/coverage.md): slot coverage and what each measure counts
- [docs/architecture.md](../docs/architecture.md): the function-table model and the two-sided compile
