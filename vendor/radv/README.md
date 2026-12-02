# RADV identity arena (opt-in)

`mesa-identity.patch` applies on top of the unified-memory RADV patch shipped by the victory-linux-perf fork (`patches/mesa.patch` at commit `2e73ea6`, Mesa 26.3.1 / `fec8830`) and adds one opt-in: with `RADV_VUM_ARENA_IDENTITY=1` the unified-memory arena window is reserved at the title's own addresses (`arena_va == space_start`; the part below 4 GiB with `AMDGPU_VA_RANGE_32_BIT`, the rest with flags 0). A refused identity reservation logs one line and falls back to the high window, so default behaviour is unchanged. With the identity window in place, guest GPU addresses need no per-frame translation to PC addresses on Linux; vkd3d needs no change because a heap's GPU address comes from the buffer device address of the imported allocation. Windows keeps the shift table.

## Build

    git clone https://gitlab.freedesktop.org/mesa/mesa.git && cd mesa && git checkout mesa-26.3.1
    git apply /path/to/victory-linux-perf/patches/mesa.patch
    git apply /path/to/kit/vendor/radv/mesa-identity.patch
    python3 -m venv .venv && .venv/bin/pip install meson mako
    .venv/bin/meson setup build --prefix "$PWD/inst" --buildtype release -Db_ndebug=true -Dvulkan-drivers=amd -Dgallium-drivers= -Dplatforms=x11,wayland -Dllvm=disabled -Dgles1=disabled -Dgles2=disabled -Dopengl=false -Dgbm=disabled -Dglx=disabled -Degl=disabled -Dvideo-codecs= -Dvulkan-layers= -Dtools=
    .venv/bin/meson install -C build

Point the loader at the result (`VK_DRIVER_FILES=$PWD/inst/share/vulkan/icd.d/radeon_icd.x86_64.json`) and run with `RADV_VUM_MIRROR_ARENA=1 VICTORY_MIRROR_ARENA=1 RADV_VUM_ARENA_IDENTITY=1`.

## Verify

`um_identity_probe.c` (beside this file) replays the runtime's declare-space + host-import sequence and checks every arena chunk.

    cc -O1 -I src/amd/vulkan /path/to/kit/vendor/radv/um_identity_probe.c -lvulkan -o /tmp/um_identity_probe
    VK_DRIVER_FILES=$PWD/inst/share/vulkan/icd.d/radeon_icd.x86_64.json RADV_VUM_MIRROR_ARENA=1 VICTORY_MIRROR_ARENA=1 RADV_VUM_ARENA_IDENTITY=1 /tmp/um_identity_probe

A passing run ends with `all_identity=1 all_zero=1 canary_cpu=1 canary_gpu=1` and exit 0. The same probe without `RADV_VUM_ARENA_IDENTITY` prints high `0xffff8...` GPU addresses and exits 2 while the data still matches (the negative control).

Measured on an RX 6800 XT (RADV 26.3.1): chunks at 0x400000, 0x80400000 and 0x100400000 all reported gpu == base, and a CPU-written canary was read back by the GPU at the same numeric address (0x600000), with no kernel GPU faults. A full game run on that box stops in System Init before the first mirror, with identity on and off alike, so no frame-time delta exists yet.
