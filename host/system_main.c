#include <stdio.h>
#include <string.h>

#include "shim.h"

#include "audio_apu_heap.h"
#include "audio_acphal_types.h"
#include "audio_xapu_types.h"
#include "audio_xdsp_types.h"
#include "graphics_xg_types.h"
#include "storage_dstorage_types.h"

HRESULT WINAPI GameInputCreate(void **game_input);
HRESULT __cdecl XGSuggestSwizzleMode(const XG_RESOURCE_DESC *desc, UINT32 flags, XG_TEXTURE_LAYOUT *layout);
HRESULT WINAPI DStorageGetFactory(REFIID riid, void **factory);

static int checks;
static int failures;

static void check(int ok, const char *name, const char *detail)
{
    checks++;
    if (!ok)
        failures++;
    printf("%s %-56s %s\n", ok ? "ok  " : "FAIL", name, detail ? detail : "");
}

static void apu_checks(void)
{
    SHAPE_CONTEXTS shapes;
    void *cached = NULL;
    void *aligned = NULL;
    void *overflow = NULL;
    APU_ADDRESS physical = 0;
    HRESULT hr;

    hr = ApuCreateHeap(4u << 20, 1u << 20);
    check(hr == S_OK, "ApuCreateHeap reserves the region", "");
    check(ApuCreateHeap(4u << 20, 0) == APU_E_HEAP_ALREADY_ALLOCATED, "second ApuCreateHeap is refused", "");

    hr = ApuAlloc(&cached, &physical, 1024, 4, APU_ALLOC_CACHED);
    {
        char detail[64];
        snprintf(detail, sizeof detail, "hr=0x%08x ptr=%p", (unsigned)hr, cached);
        check(hr == S_OK && cached != NULL, "ApuAlloc returns cached memory", detail);
    }
    check(physical != 0 && ApuMapApuAddress(physical) == cached, "physical address maps back to the virtual address", "");
    check(ApuMapVirtualAddress(cached) == physical, "ApuMapVirtualAddress agrees with the allocation", "");
    check(ApuMapApuAddress(physical) == cached, "ApuMapApuAddress agrees with the allocation", "");
    check(ApuIsVirtualAddressValid(cached, 64), "allocation is 64-byte aligned as requested", "");

    hr = ApuAlloc(&aligned, NULL, 4096, 65536, APU_ALLOC_NONCACHED);
    check(hr == S_OK && aligned != NULL && ((uintptr_t)aligned % 65536) == 0, "ApuAlloc honours a 64 KiB alignment", "");

    hr = ApuAlloc(&overflow, NULL, 3u << 20, 4, APU_ALLOC_NONCACHED);
    check(hr == E_OUTOFMEMORY && overflow == NULL, "ApuAlloc refuses a request larger than the span", "");
    hr = ApuAlloc(&overflow, NULL, 16, 131072, APU_ALLOC_CACHED);
    check(hr == E_INVALIDARG, "ApuAlloc refuses alignment above 64 KiB", "");
    hr = ApuAlloc(NULL, NULL, 16, 4, APU_ALLOC_CACHED);
    check(hr == E_POINTER, "ApuAlloc refuses a null output", "");
    hr = ApuAlloc(&overflow, NULL, 0, 4, APU_ALLOC_CACHED);
    check(hr == E_INVALIDARG, "ApuAlloc refuses a zero size", "");

    memset(&shapes, 0, sizeof shapes);
    check(AcpHalAllocateShapeContexts(&shapes) == E_NOTIMPL, "AcpHalAllocateShapeContexts is honestly not implemented", "");
    check(AcpHalReleaseShapeContexts() == ACP_E_NOT_ALLOCATED, "AcpHalReleaseShapeContexts reports nothing allocated", "");
}

static void acp_checks(void)
{
    IAcpHal *hal = NULL;
    SHAPE_CONTEXTS shapes;

    check(AcpHalCreate(&hal) == S_OK && hal != NULL, "AcpHalCreate returns a hal", "");
    check(hal->vtbl->Connect(hal, 16, 16) == S_OK, "AcpHalConnect connects", "");
    check(hal->vtbl->Connect(hal, 16, 16) == ACP_E_ALREADY_CONNECTED, "second connect is refused", "");
    check(hal->vtbl->SubmitCommand(hal, 0, 1, 0, NULL, 0) == S_OK, "submit on a connected hal succeeds", "");
    check(hal->vtbl->GetNumMessages(hal) == 0, "no messages are queued", "");
    check(hal->vtbl->Disconnect(hal) == S_OK, "disconnect succeeds", "");
    check(hal->vtbl->Disconnect(hal) == ACP_E_NOT_CONNECTED, "second disconnect is refused", "");
    hal->vtbl->Release(hal);
    (void)shapes;
}

static void xapu_checks(void)
{
    XApuConnectInputParameters in;
    XApuConnectOutputParameters out;
    XApuHandle handle = NULL;
    XApuCommandId command;
    XApuResult result;
    uint32_t count = 0;
    uint32_t results = 0;

    memset(&in, 0, sizeof in);
    memset(&out, 0, sizeof out);
    memset(&command, 0, sizeof command);
    memset(&result, 0, sizeof result);

    in.maxStreamCount = 2;
    in.maxQueuedCommandsPerStream = 8;
    in.baseDataLength = 4096;
    in.maxFrameCountPerOutput = 480;
    in.options = XAPU_CONNECT_ENABLE_RESULT_READY_EVENT;
    check(XApuConnect(&in, &out, &handle) == S_OK && handle != NULL, "XApuConnect returns a handle", "");
    check(out.baseData != NULL && out.resultReadyEvent != NULL, "connect fills the base data and event", "");
    check(XApuEnqueueCommand(handle, &command, &count) == S_OK && count == 1, "first enqueue counts one", "");
    check(XApuEnqueueCommand(handle, &command, &count) == S_OK && count == 2, "second enqueue counts two", "");
    check(XApuDequeueResult(handle, &result) == XAPU_E_PENDING_RESULTS, "no result is pending", "");
    check(XApuGetResultCount(handle, &results) == 0 && results == 0, "result count is zero", "");
    check(XApuDisconnect(handle) == S_OK, "XApuDisconnect releases the connection", "");
}

static void xdsp_checks(void)
{
    float buffer[4 * 128];
    XDspClientHandle client = NULL;
    XDspStatus *status = NULL;
    XDspStreamHandle stream = NULL;
    XDspActivationParameters activation;
    XDspCommand command;
    uint32_t sequence = 0;

    memset(&activation, 0, sizeof activation);
    memset(&command, 0, sizeof command);
    activation.blockFrameCount = 128;
    activation.channelCount = 4;

    check(XDspConnectWithMaximumStreamLimit(buffer, (uint32_t)sizeof buffer, 1, 2, 4, &client) == S_OK && client != NULL, "XDspConnect returns a client", "");
    check(XDspActivate(client, &activation, &status, &stream) == S_OK && status != NULL && stream != NULL, "XDspActivate returns a status and stream", "");
    command.outputBlockBuffer = buffer;
    buffer[0] = 5.0f;
    command.outputBlockBuffer[3] = 7.0f;
    check(XDspSubmitCommand(stream, &command, &sequence) == S_OK && sequence == 1, "submit advances the sequence", "");
    check(buffer[0] == 0.0f && command.outputBlockBuffer[3] == 0.0f, "submit zeroes the in-range output block", "");
    check(XDspDeactivate(stream) == S_OK, "deactivate succeeds", "");
    check(XDspDisconnect(client) == S_OK, "disconnect succeeds once no stream is active", "");
    check(XDspDisconnect(NULL) == E_INVALIDARG, "disconnect refuses a null client", "");
}

static void xg_checks(void)
{
    XG_RESOURCE_DESC desc;
    XG_TEXTURE_LAYOUT layout = 0xDEADBEEF;

    memset(&desc, 0, sizeof desc);
    desc.Dimension = XG_RESOURCE_DIMENSION_TEXTURE2D;
    check(XGSuggestSwizzleMode(NULL, 0, NULL) == E_POINTER, "XGSuggestSwizzleMode refuses a null layout", "");
    check(XGSuggestSwizzleMode(NULL, 0, &layout) == E_INVALIDARG, "XGSuggestSwizzleMode refuses a null desc", "");
    layout = 0xDEADBEEF;
    check(XGSuggestSwizzleMode(&desc, 0, &layout) == S_OK && layout == 0x100u, "XGSuggestSwizzleMode answers linear for a texture", "");
}

static void dstorage_stub_checks(void)
{
    IID unknown = {0x12345678, 0x1234, 0x5678, {1, 2, 3, 4, 5, 6, 7, 8}};
    void *factory = NULL;

    check(DStorageGetFactory(&unknown, &factory) == E_NOINTERFACE && factory == NULL, "system XCRDAPI refuses an unknown IID", "");
    check(DStorageGetFactory(&unknown, NULL) == E_POINTER, "system XCRDAPI refuses a null output", "");
}

static void gameinput_checks(void)
{
    void *input = (void *)0x1;
    check(GameInputCreate(NULL) == E_POINTER, "GameInputCreate refuses a null output", "");
    check(GameInputCreate(&input) == E_NOINTERFACE && input == NULL, "GameInputCreate answers honestly not implemented", "");
}

int main(void)
{
    sk_alloc_stats_reset();
    apu_checks();
    acp_checks();
    xapu_checks();
    xdsp_checks();
    xg_checks();
    dstorage_stub_checks();
    gameinput_checks();
    sk_alloc_report("apu-requests", 6);
    printf("system-host: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
