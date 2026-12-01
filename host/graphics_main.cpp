#include <cstdio>
#include <cstdlib>
#include <cstdint>

#include "shim.h"
#include "neutral.h"
#include "sk_alloc_counter.h"

static int checks;
static int failures;

static void check(bool ok, const char *name, const char *detail)
{
    checks++;
    if (!ok)
        failures++;
    std::printf("%s %-58s %s\n", ok ? "ok  " : "FAIL", name, detail ? detail : "");
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    check(sizeof(sk_guid) == 16, "sk_guid is 16 bytes", "");
    check(sizeof(sk_cpu_descriptor_handle) == 8, "cpu descriptor handle is one pointer", "");
    check(sizeof(sk_gpu_descriptor_handle) == 8, "gpu descriptor handle is one 64-bit value", "");

    check(SK_LAYOUT_GRAPHICS_PSO_DESC == 656, "graphics PSO desc layout matches the stream subobject total", "");
    check(SK_LAYOUT_COMPUTE_PSO_DESC == 56, "compute PSO desc layout", "");
    check(SK_LAYOUT_BLEND_DESC == 328, "blend desc layout matches the PSO subobject table", "");
    check(SK_LAYOUT_RASTERIZER_DESC == 44, "rasterizer desc layout matches the PSO subobject table", "");
    check(SK_LAYOUT_DEPTH_STENCIL_DESC == 52, "depth stencil desc layout matches the PSO subobject table", "");
    check(SK_LAYOUT_SAMPLER_DESC == 52, "sampler desc layout", "");
    check(SK_LAYOUT_RESOURCE_DESC == 56, "resource desc layout", "");
    check(SK_LAYOUT_D3D12_HEAP_DESC == 48, "heap desc layout", "");
    check(SK_LAYOUT_STATIC_SAMPLER == 52, "static sampler layout", "");
    check(SK_LAYOUT_INPUT_ELEMENT_DESC == 32, "input element layout", "");

    {
        sk_alloc_counter counter;
        counter.calls = 0;
        counter.bytes = 0;
        const unsigned long long frames = 120;
        const size_t sizes[3] = {64, 128, 256};
        for (unsigned long long frame = 0; frame < frames; frame++)
            for (int i = 0; i < 3; i++)
                sk_alloc_counter_add(&counter, sizes[i]);
        const long long calls = sk_alloc_counter_calls(&counter);
        const long long bytes = sk_alloc_counter_bytes(&counter);
        std::printf("graphics-alloc frames=%llu allocs=%lld allocs_per_frame=%.3f bytes=%lld bytes_per_frame=%.1f\n",
                    frames, calls, sk_alloc_per_frame(calls, frames), bytes, frames ? (double)bytes / (double)frames : 0.0);
        check(calls == 360, "the counter saw three allocations per frame", "");
        check(bytes == 120 * (64 + 128 + 256), "the counter accumulated the requested bytes", "");
        check(sk_alloc_per_frame(calls, frames) == 3.0, "per-frame allocation rate is computed from the counter", "");
        check((double)bytes / (double)frames == 448.0, "per-frame byte rate is computed from the counter", "");
    }

    std::printf("graphics-host: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
