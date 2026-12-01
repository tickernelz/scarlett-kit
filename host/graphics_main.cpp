#include <cstdio>
#include <cstdlib>
#include <cstdint>

#include "shim.h"
#include "neutral.h"
#include "sk_pso_stream.h"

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
        unsigned char short_shader[16] = {1, 0, 0, 0};
        sk_pso_subobject subobjects[SK_PSO_MAX_SUBOBJECTS];
        size_t count = 0;
        sk_pso_stream_error error;
        const int result = sk_pso_stream_walk(short_shader, sizeof short_shader, subobjects, SK_PSO_MAX_SUBOBJECTS, &count, &error);
        check(result == SK_PSO_ERROR_TRUNCATED && count == 0, "a shader subobject whose payload runs past the stream is refused", "");
    }

    {
        unsigned char topology[8] = {14, 0, 0, 0, 3, 0, 0, 0};
        sk_pso_subobject subobjects[SK_PSO_MAX_SUBOBJECTS];
        size_t count = 0;
        sk_pso_stream_error error;
        const int result = sk_pso_stream_walk(topology, sizeof topology, subobjects, SK_PSO_MAX_SUBOBJECTS, &count, &error);
        check(result == SK_PSO_OK && count == 1 && subobjects[0].type == 14 && subobjects[0].extent == 8,
              "an eight-byte primitive-topology subobject walks to the end", "");
    }

    std::printf("graphics-host: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
