#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "shim.h"

#include "audio_apu_heap.h"
#include "audio_acphal_types.h"
#include "audio_xapu_types.h"
#include "audio_xdsp_types.h"
#include "storage_dstorage_types.h"

HRESULT WINAPI GameInputCreate(void **game_input);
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

static void isolated(const char *name, void (*body)(void))
{
    pid_t pid;
    int status = 0;

    fflush(stdout);
    pid = fork();
    if (pid == 0) {
        failures = 0;
        body();
        fflush(stdout);
        _exit(failures ? 1 : 0);
    }
    if (pid > 0)
        waitpid(pid, &status, 0);
    check(pid > 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0, name, "");
}

static SHAPE_CONTEXTS shape_request(UINT32 src, UINT32 eqcomp, UINT32 filtvol, UINT32 dma, UINT32 xma, UINT32 pcm)
{
    SHAPE_CONTEXTS shapes;
    memset(&shapes, 0xcd, sizeof shapes);
    shapes.numContexts[SHAPE_CONTEXT_SRC] = src;
    shapes.numContexts[SHAPE_CONTEXT_EQCOMP] = eqcomp;
    shapes.numContexts[SHAPE_CONTEXT_FILTVOL] = filtvol;
    shapes.numContexts[SHAPE_CONTEXT_DMA] = dma;
    shapes.numContexts[SHAPE_CONTEXT_XMA] = xma;
    shapes.numContexts[SHAPE_CONTEXT_PCM] = pcm;
    return shapes;
}

static int bytes_are_zero(const void *data, size_t size)
{
    const unsigned char *bytes = data;
    for (size_t i = 0; i < size; i++)
        if (bytes[i])
            return 0;
    return 1;
}

static void shape_game_sequence(void)
{
    SHAPE_CONTEXTS shapes = shape_request(0, 0, 0, 0, 350, 0);
    SHAPE_CONTEXTS again = shape_request(0, 0, 0, 0, 350, 0);
    UINT8 *xma;
    void *mixer = NULL;
    IAcpHal *hal = NULL;
    int others_empty = 1;

    check(ApuCreateHeap(0x1c7u << 20, 0x226e00) == S_OK, "game heap: ApuCreateHeap(0x1c7 MiB, 0x226e00)", "");
    check(AcpHalAllocateShapeContexts(&shapes) == S_OK, "game request (350 XMA) is allocated", "");
    xma = shapes.contextArray[SHAPE_CONTEXT_XMA];
    for (int i = 0; i < SHAPE_CONTEXT_TYPE_COUNT; i++)
        if (i != SHAPE_CONTEXT_XMA && (shapes.contextArray[i] || shapes.apuContextArray[i]))
            others_empty = 0;
    check(xma != NULL && others_empty, "only the requested XMA array is returned", "");
    if (!xma)
        return;
    check(shapes.numContexts[SHAPE_CONTEXT_XMA] == 350, "the requested counts are kept", "");
    check(ApuMapVirtualAddress(xma) == shapes.apuContextArray[SHAPE_CONTEXT_XMA] && ApuMapApuAddress(shapes.apuContextArray[SHAPE_CONTEXT_XMA]) == xma,
          "CPU and APU addresses name the same heap block", "");
    check(ApuIsVirtualAddressValid(xma, 64) && ApuMapVirtualAddress(xma + 350 * 64 - 1) != 0, "the whole XMA array lies in the APU heap", "");
    check(bytes_are_zero(xma, 350 * 64), "the XMA array starts zeroed", "");
    memset(xma, 0xab, 350 * 64);
    check(ApuAlloc(&mixer, NULL, 0x222e00, 0x800, APU_ALLOC_NONCACHED) == S_OK && mixer != NULL, "the game's next non-cached ApuAlloc still fits", "");
    check(AcpHalAllocateShapeContexts(&again) == ACP_E_ALREADY_ALLOCATED, "a second allocation is refused", "");
    check(AcpHalCreate(&hal) == S_OK && hal->vtbl->Connect(hal, 0x1000, 0x1000) == S_OK, "the game's ACP connect succeeds", "");
    check(AcpHalReleaseShapeContexts() == ACP_E_STILL_CONNECTED, "release is refused while a connection exists", "");
    hal->vtbl->Release(hal);
    check(AcpHalReleaseShapeContexts() == S_OK, "release succeeds once the hal is gone", "");
    check(ApuMapVirtualAddress(xma) == 0, "released arrays no longer map", "");
    check(AcpHalReleaseShapeContexts() == ACP_E_NOT_ALLOCATED, "a second release reports nothing allocated", "");
    again = shape_request(0, 0, 0, 0, 350, 0);
    check(AcpHalAllocateShapeContexts(&again) == S_OK && again.contextArray[SHAPE_CONTEXT_XMA] == xma, "the released room is reused", "");
    check(bytes_are_zero(xma, 350 * 64), "a reused XMA array is zeroed again", "");
}

static void shape_default_noncached(void)
{
    SHAPE_CONTEXTS shapes = shape_request(4096, 4096, 4096, 4096, 512, 3584);

    check(ApuCreateHeap(1u << 20, 0) == S_OK, "ApuCreateHeap with a zero non-cached size", "");
    check(AcpHalAllocateShapeContexts(&shapes) == S_OK, "the default non-cached size holds every maximum", "");
}

static void shape_default_heap(void)
{
    SHAPE_CONTEXTS shapes = shape_request(4096, 4096, 4096, 4096, 512, 3584);
    int all = 1;

    check(AcpHalAllocateShapeContexts(&shapes) == S_OK, "every context maximum fits the default heap", "");
    for (int i = 0; i < SHAPE_CONTEXT_TYPE_COUNT; i++)
        if (!shapes.contextArray[i] || ApuMapVirtualAddress(shapes.contextArray[i]) != shapes.apuContextArray[i])
            all = 0;
    check(all, "all six arrays are returned with their APU addresses", "");
    check(ApuCreateHeap(4u << 20, 1u << 20) == APU_E_HEAP_ALREADY_ALLOCATED, "a later ApuCreateHeap sees the default heap", "");
}

static void shape_rollback(void)
{
    SHAPE_CONTEXTS shapes = shape_request(0, 0, 0, 4096, 1, 0);
    SHAPE_CONTEXTS dma = shape_request(0, 0, 0, 4096, 0, 0);

    check(ApuCreateHeap(1u << 20, 0x10000) == S_OK, "small heap: 64 KiB non-cached", "");
    check(AcpHalAllocateShapeContexts(&shapes) == E_OUTOFMEMORY, "a request larger than the heap fails", "");
    check(shapes.contextArray[SHAPE_CONTEXT_DMA] == NULL && shapes.apuContextArray[SHAPE_CONTEXT_DMA] == 0, "a failed request returns no arrays", "");
    check(AcpHalReleaseShapeContexts() == ACP_E_NOT_ALLOCATED, "a failed request leaves nothing allocated", "");
    check(AcpHalAllocateShapeContexts(&dma) == S_OK, "the partial allocation was given back", "");
}

static void shape_argument_checks(void)
{
    SHAPE_CONTEXTS shapes;

    check(AcpHalAllocateShapeContexts(NULL) == E_INVALIDARG, "a null record is refused", "");
    shapes = shape_request(0, 0, 0, 0, 513, 0);
    check(AcpHalAllocateShapeContexts(&shapes) == E_INVALIDARG, "513 XMA contexts exceed the maximum", "");
    shapes = shape_request(0, 4097, 0, 0, 0, 0);
    check(AcpHalAllocateShapeContexts(&shapes) == E_INVALIDARG, "4097 EQ/Comp contexts exceed the maximum", "");
    shapes = shape_request(10, 0, 0, 0, 4, 5);
    check(AcpHalAllocateShapeContexts(&shapes) == E_INVALIDARG, "SRC count must equal XMA plus PCM", "");
    shapes = shape_request(0, 0, 0, 0, 0, 1);
    check(AcpHalAllocateShapeContexts(&shapes) == E_INVALIDARG, "PCM contexts need matching SRC contexts", "");
    check(AcpHalReleaseShapeContexts() == ACP_E_NOT_ALLOCATED, "refused requests allocate nothing", "");
}

static void apu_checks(void)
{
    void *cached = NULL;
    void *reused = NULL;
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
    check(hr == E_INVALIDARG, "ApuAlloc refuses a null output", "");
    hr = ApuAlloc(&overflow, NULL, 0, 4, APU_ALLOC_CACHED);
    check(hr == E_INVALIDARG, "ApuAlloc refuses a zero size", "");

    ApuFree(cached);
    check(ApuMapVirtualAddress(cached) == 0, "ApuFree invalidates the address", "");
    hr = ApuAlloc(&reused, NULL, 1024, 4, APU_ALLOC_CACHED);
    check(hr == S_OK && reused == cached, "ApuAlloc reuses a freed block", "");
    check(ApuMapVirtualAddress((UINT8 *)reused + 1024) == 0, "the byte after the last block does not map", "");
    ApuFree((UINT8 *)reused + 16);
    check(ApuMapVirtualAddress(reused) != 0, "ApuFree of an interior pointer keeps the block", "");
    check(ApuAlloc(&overflow, NULL, 16, 2, APU_ALLOC_CACHED) == E_INVALIDARG, "ApuAlloc refuses alignment 2", "");
    check(ApuAlloc(&overflow, NULL, 16, 6, APU_ALLOC_CACHED) == E_INVALIDARG, "ApuAlloc refuses a non-power-of-two alignment", "");
    check(ApuAlloc(&overflow, NULL, 16, 4, 0) == E_INVALIDARG, "ApuAlloc refuses flag 0", "");
    check(ApuAlloc(&overflow, NULL, 16, 4, APU_ALLOC_CACHED | APU_ALLOC_NONCACHED) == E_INVALIDARG, "ApuAlloc refuses both heap flags", "");
    check(ApuCreateHeap(0, 1u << 20) == E_INVALIDARG, "ApuCreateHeap refuses a zero cached size", "");
}

static void acp_checks(void)
{
    IAcpHal *hal = NULL;

    check(AcpHalCreate(&hal) == S_OK && hal != NULL, "AcpHalCreate returns a hal", "");
    check(hal->vtbl->Connect(hal, 16, 16) == S_OK, "AcpHalConnect connects", "");
    check(hal->vtbl->Connect(hal, 16, 16) == ACP_E_ALREADY_CONNECTED, "second connect is refused", "");
    check(hal->vtbl->SubmitCommand(hal, 0, 1, 0, NULL, 0) == S_OK, "submit on a connected hal succeeds", "");
    check(hal->vtbl->GetNumMessages(hal) == 0, "no messages are queued", "");
    check(hal->vtbl->Disconnect(hal) == S_OK, "disconnect succeeds", "");
    check(hal->vtbl->Disconnect(hal) == ACP_E_NOT_CONNECTED, "second disconnect is refused", "");
    hal->vtbl->Release(hal);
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

    in.processType = XAPU_PROCESS_CONVERT_PCM;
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

static HRESULT xapu_try(XApuConnectInputParameters in, XApuHandle *handle, XApuConnectOutputParameters *out)
{
    memset(out, 0xcd, sizeof *out);
    *handle = (XApuHandle)(uintptr_t)1;
    return XApuConnect(&in, out, handle);
}

static void xapu_connect_checks(void)
{
    XApuConnectInputParameters game = {XAPU_PROCESS_DECODE_OPUS, 256, 2, 0x104000, 0, XAPU_CONNECT_DISABLE_FIFO_ORDERING};
    XApuConnectInputParameters bad;
    XApuConnectOutputParameters out;
    XApuHandle handle;
    HRESULT hr;

    hr = xapu_try(game, &handle, &out);
    check(hr == S_OK && handle != NULL, "game parameters (Opus decode, 256 streams) connect", "");
    check(out.baseData != NULL && ((uintptr_t)out.baseData & 15) == 0 && out.resultReadyEvent == NULL,
          "base data is 16-byte aligned, no event without the option", "");
    if (hr == S_OK) {
        memset(out.baseData, 0x5a, game.baseDataLength);
        check(XApuDisconnect(handle) == S_OK, "the game connection disconnects", "");
    }

    bad = game; bad.processType = 0;
    check(xapu_try(bad, &handle, &out) == E_INVALIDARG && handle == NULL && out.baseData == NULL, "process type None is refused", "");
    bad = game; bad.processType = 4;
    check(xapu_try(bad, &handle, &out) == E_INVALIDARG, "an unknown process type is refused", "");
    bad = game; bad.maxStreamCount = 0;
    check(xapu_try(bad, &handle, &out) == E_INVALIDARG, "zero streams are refused", "");
    bad = game; bad.maxStreamCount = 501;
    check(xapu_try(bad, &handle, &out) == E_INVALIDARG, "501 streams exceed the maximum", "");
    bad = game; bad.maxQueuedCommandsPerStream = 0;
    check(xapu_try(bad, &handle, &out) == E_INVALIDARG, "zero queued commands are refused", "");
    bad = game; bad.maxQueuedCommandsPerStream = 17;
    check(xapu_try(bad, &handle, &out) == E_INVALIDARG, "17 queued commands exceed the maximum", "");
    bad = game; bad.baseDataLength = 0;
    check(xapu_try(bad, &handle, &out) == E_INVALIDARG, "zero base data is refused", "");
    bad = game; bad.maxFrameCountPerOutput = 480;
    check(xapu_try(bad, &handle, &out) == E_INVALIDARG, "Opus decode needs a zero output frame count", "");
    bad = game; bad.processType = XAPU_PROCESS_CONVERT_PCM;
    check(xapu_try(bad, &handle, &out) == E_INVALIDARG, "PCM conversion needs an output frame count", "");
    bad.maxFrameCountPerOutput = 500;
    check(xapu_try(bad, &handle, &out) == E_INVALIDARG, "500 output frames is not a listed size", "");
    bad = game; bad.options = 0x10;
    check(xapu_try(bad, &handle, &out) == E_INVALIDARG, "an unknown connect option is refused", "");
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
    isolated("isolated: shape contexts in the game's heap sequence", shape_game_sequence);
    isolated("isolated: shape contexts create the default heap", shape_default_heap);
    isolated("isolated: a failed shape request gives memory back", shape_rollback);
    isolated("isolated: a zero non-cached size takes the default", shape_default_noncached);
    sk_alloc_stats_reset();
    apu_checks();
    acp_checks();
    xapu_checks();
    xapu_connect_checks();
    shape_argument_checks();
    xdsp_checks();
    dstorage_stub_checks();
    gameinput_checks();
    sk_alloc_report("apu-requests", 6);
    printf("system-host: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
