#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>

#include "shim.h"
#include "neutral.h"
#include "sk_pso_stream.h"
#include "sk_dxil.h"

static int checks;
static int failures;

static void check(bool ok, const char *name, const char *detail)
{
    checks++;
    if (!ok)
        failures++;
    std::printf("%s %-58s %s\n", ok ? "ok  " : "FAIL", name, detail ? detail : "");
}

static void hex(const unsigned char *in, size_t bytes, char *out)
{
    static const char digits[] = "0123456789abcdef";
    for (size_t i = 0; i < bytes; ++i)
    {
        out[i * 2] = digits[in[i] >> 4];
        out[i * 2 + 1] = digits[in[i] & 15];
    }
    out[bytes * 2] = 0;
}

static int verify_file(const char *path)
{
    std::FILE *f = std::fopen(path, "rb");
    if (!f)
    {
        std::printf("error unreadable\n");
        return 2;
    }
    std::fseek(f, 0, SEEK_END);
    const long size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    if (size <= 0)
    {
        std::fclose(f);
        std::printf("error unreadable\n");
        return 2;
    }
    unsigned char *blob = static_cast<unsigned char *>(std::malloc(static_cast<size_t>(size)));
    if (!blob)
    {
        std::fclose(f);
        std::printf("error unreadable\n");
        return 2;
    }
    const size_t got = std::fread(blob, 1, static_cast<size_t>(size), f);
    std::fclose(f);
    if (got != static_cast<size_t>(size))
    {
        std::free(blob);
        std::printf("error unreadable\n");
        return 2;
    }
    const void *code = nullptr;
    uint32_t code_bytes = 0;
    const sk_dxil_outcome outcome = sk_dxil_resolve(blob, static_cast<uint32_t>(size), &code, &code_bytes);
    const bool found = outcome == SK_DXIL_HIT;
    if (found)
    {
        unsigned char sha[32];
        char digest[65];
        sk_sha256(code, code_bytes, sha);
        hex(sha, sizeof(sha), digest);
        std::printf("accept %u %s\n", static_cast<unsigned>(code_bytes), digest);
    }
    else
    {
        std::printf("refuse %s\n", sk_dxil_outcome_name(outcome));
    }
    std::free(blob);
    return found ? 0 : 1;
}

int main(int argc, char **argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    if (argc == 3 && std::strcmp(argv[1], "--dxil-verify") == 0)
        return verify_file(argv[2]);
    if (argc != 1)
    {
        std::printf("usage: graphics_host_test [--dxil-verify <blob.dxbc>]\n");
        return 2;
    }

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

    {
        static const char empty_digest[] = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
        static const char abc_digest[] = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
        unsigned char sha[32];
        char digest[65];
        sk_sha256("", 0, sha);
        hex(sha, sizeof(sha), digest);
        check(std::strcmp(digest, empty_digest) == 0, "sha256 of the empty input matches the reference", digest);
        sk_sha256("abc", 3, sha);
        hex(sha, sizeof(sha), digest);
        check(std::strcmp(digest, abc_digest) == 0, "sha256 of abc matches the reference", digest);
    }

    std::printf("graphics-host: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
