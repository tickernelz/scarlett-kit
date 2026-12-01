#include <stddef.h>
#include <stdint.h>

#include "sk_pso_stream.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    sk_pso_subobject out[SK_PSO_MAX_SUBOBJECTS];
    size_t count = 0;
    sk_pso_stream_error error;
    const int result = sk_pso_stream_walk(data, size, out, SK_PSO_MAX_SUBOBJECTS, &count, &error);
    if (result == SK_PSO_OK)
    {
        size_t offset = 0;
        const size_t recorded = count < SK_PSO_MAX_SUBOBJECTS ? count : SK_PSO_MAX_SUBOBJECTS;
        for (size_t i = 0; i < recorded; i++)
        {
            if (out[i].offset != offset)
                __builtin_trap();
            if (out[i].extent == 0 || out[i].offset + out[i].extent > size)
                __builtin_trap();
            offset = out[i].offset + out[i].extent;
        }
        if (recorded < SK_PSO_MAX_SUBOBJECTS && offset != size)
            __builtin_trap();
        if (offset > size)
            __builtin_trap();
    }
    return 0;
}
