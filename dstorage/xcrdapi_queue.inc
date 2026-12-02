static void QueueRecordFailure(DStorageQueue* q, HRESULT hr, const QueueCommand* cmd)
{
    EnterCriticalSection(&q->lock);
    if (q->failureCount == 0) {
        DSTORAGE_ERROR_RECORD_FIRST_FAILURE* ff = &q->errorRecord.FirstFailure;
        ZeroMemory(ff, sizeof(*ff));
        ff->HResult = hr;
        ff->CommandType = cmd ? cmd->type : DSTORAGE_COMMAND_TYPE_NONE;
        if (cmd && cmd->type == DSTORAGE_COMMAND_TYPE_REQUEST) {
            DStorageFile* f = FileFromRequest(cmd->request.File);
            ff->Request.Options = cmd->request.Options;
            ff->Request.Destination = cmd->request.Destination;
            ff->Request.DestinationSize = cmd->request.DestinationSize;
            ff->Request.FileOffset = cmd->request.FileOffset;
            ff->Request.Source = cmd->request.Source;
            ff->Request.SourceSize = cmd->request.SourceSize;
            ff->Request.CancellationTag = cmd->request.CancellationTag;
            CopyAnsi(ff->Request.Name, DSTORAGE_REQUEST_MAX_NAME, cmd->request.Name);
            if (f) CopyWide(ff->Request.Filename, MAX_PATH, f->path);
        }
        if (cmd && cmd->type == DSTORAGE_COMMAND_TYPE_STATUS) {
            ff->Status.StatusArray = cmd->statusArray;
            ff->Status.Index = cmd->statusIndex;
        }
        if (cmd && cmd->type == DSTORAGE_COMMAND_TYPE_EVENT) ff->Event.Handle = cmd->event;
    }
    q->failureCount++;
    q->errorRecord.FailureCount = q->failureCount;
    if (!q->failurePending) {
        q->failurePending = TRUE;
        q->firstFailureSincePrev = hr;
    }
    SetEvent(q->errorEvent);
    LeaveCriticalSection(&q->lock);
}

static HRESULT QueueTakeStatusError(DStorageQueue* q)
{
    HRESULT status;
    EnterCriticalSection(&q->lock);
    status = q->failurePending ? q->firstFailureSincePrev : S_OK;
    q->failurePending = FALSE;
    q->firstFailureSincePrev = S_OK;
    LeaveCriticalSection(&q->lock);
    return status;
}

static void* ZlibAlloc(void* opaque, UINT items, UINT size)
{
    (void)opaque;
    return HeapAlloc(GetProcessHeap(), 0, (SIZE_T)items * (SIZE_T)size);
}

static void ZlibFree(void* opaque, void* address)
{
    (void)opaque;
    if (address) HeapFree(GetProcessHeap(), 0, address);
}

static HRESULT QueueInflate(z_stream* stream, const BYTE* source, DWORD sourceBytes, void* dest, DWORD destBytes)
{
    int rc;
    if (sourceBytes < 2) return E_DSTORAGE_ZLIB_BAD_HEADER;
    if ((source[0] & 0x0F) != 8 || (((UINT32)source[0] << 8) | source[1]) % 31 != 0) return E_DSTORAGE_ZLIB_BAD_HEADER;
    if (source[1] & 0x20) return E_DSTORAGE_ZLIB_BAD_HEADER;
    if (inflateReset(stream) != Z_OK) return E_DSTORAGE_DECOMPRESSION_ERROR;
    stream->next_in = (Bytef*)source;
    stream->avail_in = (uInt)sourceBytes;
    stream->next_out = (Bytef*)dest;
    stream->avail_out = (uInt)destBytes;
    rc = inflate(stream, Z_FINISH);
    if (rc != Z_STREAM_END) {
        const char* msg = stream->msg;
        if (rc == Z_DATA_ERROR && msg && (lstrcmpA(msg, "incorrect data check") == 0 || lstrcmpA(msg, "incorrect length check") == 0))
            return E_DSTORAGE_ZLIB_PARITY_FAIL;
        if (rc == Z_DATA_ERROR || rc == Z_BUF_ERROR || rc == Z_NEED_DICT) return E_DSTORAGE_ZLIB_BAD_DATA;
        return E_DSTORAGE_DECOMPRESSION_ERROR;
    }
    if (stream->total_out != destBytes || stream->total_in != sourceBytes) return E_DSTORAGE_ZLIB_PARITY_FAIL;
    return S_OK;
}

static HRESULT QueueProcessRequest(DStorageQueue* q, const DSTORAGE_REQUEST* request)
{
    DStorageFactory* f = q->factory;
    HANDLE event = q->ioEvent;
    HRESULT hr;
    DStorageFile* file;
    LARGE_INTEGER fileSize;
    const BYTE* source;

    if (request->Options.Reserved) return E_DSTORAGE_RESERVED_FIELDS;
    if (request->Options.DestinationIsPhysicalPages) {
        DebugLine("IDStorageQueueX: request has DestinationIsPhysicalPages (bit 21); no physical-page bridge exists, failing honestly");
        return E_NOTIMPL;
    }
    if (request->Options.SourceIsPhysicalPages) {
        DebugLine("IDStorageQueueX: request has SourceIsPhysicalPages; no physical-page bridge exists, failing honestly");
        return E_NOTIMPL;
    }
    if (request->Options.SwizzleMode != DSTORAGE_SWIZZLE_MODE_NONE) {
        if (request->Options.SwizzleMode >= DSTORAGE_SWIZZLE_MODE_MAX) return E_DSTORAGE_INVALID_SWIZZLE_MODE;
        DebugLine("IDStorageQueueX: swizzle request; swizzle is not implemented on PC, failing honestly");
        return E_NOTIMPL;
    }
    if (request->Options.BcpackMode != DSTORAGE_BCPACK_MODE_NONE) {
        if (request->Options.BcpackMode > DSTORAGE_BCPACK_MODE_BC7) return E_DSTORAGE_INVALID_BCPACK_MODE;
        DebugLine("IDStorageQueueX: BCPack request; the BCPack decoder is not implemented on PC, failing honestly");
        return E_NOTIMPL;
    }
    if (request->Options.SourceType != DSTORAGE_REQUEST_SOURCE_FILE && request->Options.SourceType != DSTORAGE_REQUEST_SOURCE_MEMORY)
        return E_DSTORAGE_INVALID_SOURCE_TYPE;
    if (request->DestinationSize > DSTORAGE_MAX_DESTINATION_SIZE) return E_DSTORAGE_REQUEST_TOO_LARGE;
    if (!request->Destination && request->DestinationSize) return E_DSTORAGE_ACCESS_VIOLATION;
    if (request->DestinationSize && IsBadWritePtr(request->Destination, request->DestinationSize)) return E_DSTORAGE_ACCESS_VIOLATION;
    if (request->Options.SourceType == DSTORAGE_REQUEST_SOURCE_MEMORY && request->SourceSize && !PointerReadable(request->Source, 1)) return E_DSTORAGE_ACCESS_VIOLATION;

    if (request->Options.SourceType == DSTORAGE_REQUEST_SOURCE_FILE) {
        file = FileFromRequest(request->File);
        if (!file) return E_DSTORAGE_INVALID_FILE_HANDLE;
        if (!file->handle) return E_DSTORAGE_FILE_NOT_OPEN;
        if (!GetFileSizeEx(file->handle, &fileSize)) return HRESULT_FROM_WIN32(GetLastError());
        if (request->FileOffset > (ULONGLONG)fileSize.QuadPart) return E_DSTORAGE_END_OF_FILE;
        if ((ULONGLONG)request->SourceSize > (ULONGLONG)fileSize.QuadPart - request->FileOffset) return E_DSTORAGE_END_OF_FILE;
    } else {
        file = NULL;
        if (!request->Source && request->SourceSize) return E_DSTORAGE_ACCESS_VIOLATION;
    }

    if (request->Options.ZlibDecompress) {
        if (request->Options.SourceType == DSTORAGE_REQUEST_SOURCE_FILE) {
            hr = FactoryReadCompressed(f, event, file, request->FileOffset, request->SourceSize, &source);
            if (FAILED(hr)) return hr;
            hr = QueueInflate(q->inflateStream, source, request->SourceSize, request->Destination, request->DestinationSize);
            ReleaseSRWLockExclusive(&f->stagingLock);
            return hr;
        }
        return QueueInflate(q->inflateStream, (const BYTE*)request->Source, request->SourceSize, request->Destination, request->DestinationSize);
    }

    if (request->DestinationSize != request->SourceSize) return E_DSTORAGE_INVALID_DESTINATION_SIZE;
    if (request->Options.SourceType == DSTORAGE_REQUEST_SOURCE_FILE)
        return FactoryRead(f, event, file, request->FileOffset, request->Destination, request->DestinationSize);
    CopyMemory(request->Destination, request->Source, request->DestinationSize);
    return S_OK;
}

static DWORD WINAPI QueueThread(LPVOID param)
{
    DStorageQueue* q = (DStorageQueue*)param;
    z_stream stream;
    ZeroMemory(&stream, sizeof(stream));
    stream.zalloc = ZlibAlloc;
    stream.zfree = ZlibFree;
    if (inflateInit(&stream) != Z_OK) {
        DebugLine("IDStorageQueueX: inflateInit failed; zlib requests on this queue will fail with E_DSTORAGE_DECOMPRESSION_ERROR");
        ZeroMemory(&stream, sizeof(stream));
    }
    q->inflateStream = &stream;
    for (;;) {
        QueueCommand cmd;
        HRESULT hr;
        EnterCriticalSection(&q->lock);
        while (q->count == 0 && !q->closed)
            SleepConditionVariableCS(&q->wake, &q->lock, INFINITE);
        if (q->count == 0) {
            LeaveCriticalSection(&q->lock);
            break;
        }
        cmd = q->commands[q->head];
        q->head = (UINT16)((q->head + 1) % q->capacity);
        q->count = (UINT16)(q->count - 1);
        WakeConditionVariable(&q->slotFree);
        LeaveCriticalSection(&q->lock);

        if (cmd.cancelled) {
            if (cmd.type == DSTORAGE_COMMAND_TYPE_STATUS && cmd.statusArray) StatusRelease(cmd.statusArray);
            continue;
        }
        if (cmd.type == DSTORAGE_COMMAND_TYPE_REQUEST) {
            hr = QueueProcessRequest(q, &cmd.request);
            if (FAILED(hr)) {
                DebugLineHex("IDStorageQueueX: request failed", hr);
                QueueRecordFailure(q, hr, &cmd);
                InterlockedIncrement(&q->factory->requestFailed);
            } else {
                InterlockedIncrement(&q->factory->requestDone);
                InterlockedExchangeAdd64(&q->factory->sourceBytes, (LONG64)cmd.request.SourceSize);
                InterlockedExchangeAdd64(&q->factory->destinationBytes, (LONG64)cmd.request.DestinationSize);
            }
        } else if (cmd.type == DSTORAGE_COMMAND_TYPE_STATUS) {
            if (cmd.statusArray) {
                StatusSet(cmd.statusArray, cmd.statusIndex, QueueTakeStatusError(q));
                StatusRelease(cmd.statusArray);
                InterlockedIncrement(&q->factory->statusDone);
            }
        } else if (cmd.type == DSTORAGE_COMMAND_TYPE_EVENT) {
            if (cmd.event) SetEvent(cmd.event);
            InterlockedIncrement(&q->factory->eventsSet);
        }
        FactoryReportProgress(q->factory, *(volatile UINT16*)&q->count == 0);
    }
    if (stream.state) inflateEnd(&stream);
    return 0;
}

static void QueueStartWorker(DStorageQueue* q)
{
    HANDLE thread;
    if (InterlockedCompareExchange(&q->workerStarted, 1, 0) != 0) return;
    if (!q->ioEvent) q->ioEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    thread = CreateThread(NULL, 0, QueueThread, q, 0, NULL);
    q->thread = thread;
    if (!thread) {
        q->workerStarted = 0;
        DebugLine("IDStorageQueueX: CreateThread failed; requests on this queue will never run");
    }
}

static BOOL QueueEnqueue(DStorageQueue* q, const QueueCommand* cmd)
{
    BOOL ok;
    EnterCriticalSection(&q->lock);
    while (!q->closed && q->count >= q->capacity) {
        InterlockedIncrement(&q->enqueueWaits);
        InterlockedIncrement(&q->factory->enqueueWaits);
        SleepConditionVariableCS(&q->slotFree, &q->lock, INFINITE);
    }
    ok = !q->closed;
    if (ok) {
        q->commands[(q->head + q->count) % q->capacity] = *cmd;
        q->count = (UINT16)(q->count + 1);
    }
    LeaveCriticalSection(&q->lock);
    return ok;
}

static void QueueReleaseRunner(DStorageQueue* q)
{
    QueueStartWorker(q);
    EnterCriticalSection(&q->lock);
    WakeConditionVariable(&q->wake);
    LeaveCriticalSection(&q->lock);
}

static void QueueCountRequest(DStorageFactory* f, const DSTORAGE_REQUEST* request)
{
    LONG total;
    if (request->Options.DestinationIsPhysicalPages) InterlockedIncrement(&f->requestBit21);
    if (request->Options.SourceType == DSTORAGE_REQUEST_SOURCE_MEMORY) InterlockedIncrement(&f->requestBit22);
    if (request->Options.ZlibDecompress) InterlockedIncrement(&f->requestZlib);
    if (request->Options.BcpackMode != DSTORAGE_BCPACK_MODE_NONE) InterlockedIncrement(&f->requestBcpack);
    if (request->Options.SwizzleMode != DSTORAGE_SWIZZLE_MODE_NONE) InterlockedIncrement(&f->requestSwizzle);
    total = InterlockedIncrement(&f->requestTotal);
    if (total <= 8 || total == 16 || total == 32 || total == 64 || total == 128 || total == 256 || total == 512 || total == 1024 || total == 2048 || total == 4096 || total == 8192 || total == 16384) {
        DebugLineNum("IDStorageQueueX: requests enqueued so far =", total);
        DebugLineNum("IDStorageQueueX:   with bit 21 DestinationIsPhysicalPages =", AtomicRead(&f->requestBit21));
        DebugLineNum("IDStorageQueueX:   with bit 22 memory source =", AtomicRead(&f->requestBit22));
        DebugLineNum("IDStorageQueueX:   with zlib =", AtomicRead(&f->requestZlib));
        DebugLineNum("IDStorageQueueX:   with BCPack =", AtomicRead(&f->requestBcpack));
        DebugLineNum("IDStorageQueueX:   with swizzle =", AtomicRead(&f->requestSwizzle));
        DebugLineNum("IDStorageQueueX:   failed so far =", AtomicRead(&f->requestFailed));
        DebugLineNum("IDStorageQueueX:   file reads straight to the destination (sector aligned) =", AtomicRead(&f->stagingDirectReads));
        DebugLineNum("IDStorageQueueX:   file reads through the factory staging buffer (unaligned) =", AtomicRead(&f->stagingUnalignedReads));
    }
}

static HRESULT WINAPI QueueQueryInterface(DStorageQueue* self, REFIID riid, void** ppv)
{
    if (!ppv) return E_POINTER;
    *ppv = NULL;
    if (!IsEqualGUID(riid, &gIidIUnknown) && !IsEqualGUID(riid, &gIidQueueX) &&
        !IsEqualGUID(riid, &gIidQueueX1) && !IsEqualGUID(riid, &gIidQueueX2)) return E_NOINTERFACE;
    *ppv = self;
    InterlockedIncrement(&self->refs);
    return S_OK;
}

static ULONG WINAPI QueueAddRef(DStorageQueue* self)
{
    return (ULONG)InterlockedIncrement(&self->refs);
}

static void QueueDrainWithoutWorker(DStorageQueue* self)
{
    UINT16 total;
    UINT16 start;
    UINT16 i;
    EnterCriticalSection(&self->lock);
    if (self->thread) {
        LeaveCriticalSection(&self->lock);
        return;
    }
    total = self->count;
    start = self->head;
    self->head = 0;
    self->count = 0;
    LeaveCriticalSection(&self->lock);
    for (i = 0; i < total; i++) {
        QueueCommand* c = &self->commands[(start + i) % self->capacity];
        if (c->type == DSTORAGE_COMMAND_TYPE_STATUS && c->statusArray) {
            StatusRelease(c->statusArray);
            c->statusArray = NULL;
        }
    }
}

static ULONG WINAPI QueueRelease(DStorageQueue* self)
{
    ULONG refs = (ULONG)InterlockedDecrement(&self->refs);
    if (refs == 0) {
        HANDLE thread;
        QueueClose(self);
        QueueDrainWithoutWorker(self);
        EnterCriticalSection(&self->lock);
        thread = self->thread;
        LeaveCriticalSection(&self->lock);
        if (thread) {
            WaitForSingleObject(thread, INFINITE);
            CloseHandle(thread);
            self->thread = NULL;
        }
        if (self->errorEvent) CloseHandle(self->errorEvent);
        if (self->ioEvent) CloseHandle(self->ioEvent);
        if (self->commands) HeapFree(GetProcessHeap(), 0, self->commands);
        DeleteCriticalSection(&self->lock);
        InterlockedDecrement(&self->factory->openQueues);
        HeapFree(GetProcessHeap(), 0, self);
    }
    return refs;
}

static void WINAPI QueueEnqueueRequest(DStorageQueue* self, const DSTORAGE_REQUEST* request)
{
    QueueCommand cmd;
    static volatile LONG64 sites[8];
    if (!request) return;
    DebugCallSite(sites, 8, "EnqueueRequest", __builtin_return_address(0));
    QueueCountRequest(self->factory, request);
    if (InterlockedCompareExchange(&self->closed, 0, 0) != 0) return;
    ZeroMemory(&cmd, sizeof(cmd));
    cmd.type = DSTORAGE_COMMAND_TYPE_REQUEST;
    cmd.request = *request;
    if (QueueEnqueue(self, &cmd) && (self->desc.Options.AsUINT64 & 1ULL)) {
        InterlockedIncrement(&self->unsubmitted);
        InterlockedIncrement(&self->factory->unsubmitted);
    }
    if (!(self->desc.Options.AsUINT64 & 1ULL)) QueueReleaseRunner(self);
    FactoryReportProgress(self->factory, FALSE);
}

static void WINAPI QueueEnqueueStatus(DStorageQueue* self, DStorageStatusArray* statusArray, UINT32 index)
{
    QueueCommand cmd;
    static volatile LONG64 sites[8];
    DebugCallSite(sites, 8, "EnqueueStatus", __builtin_return_address(0));
    if (!StatusIsOurs(statusArray) || index >= statusArray->capacity) {
        DebugLineHex("IDStorageQueueX::EnqueueStatus rejected", E_DSTORAGE_INVALID_STATUS_ARRAY);
        return;
    }
    if (InterlockedCompareExchange(&self->closed, 0, 0) != 0) {
        StatusSet(statusArray, index, E_DSTORAGE_QUEUE_CLOSED);
        return;
    }
    ZeroMemory(&cmd, sizeof(cmd));
    cmd.type = DSTORAGE_COMMAND_TYPE_STATUS;
    cmd.statusArray = statusArray;
    cmd.statusIndex = index;
    StatusAddRef(statusArray);
    InterlockedExchange((volatile LONG*)&statusArray->hresults[index], E_PENDING);
    if (!QueueEnqueue(self, &cmd)) {
        StatusSet(statusArray, index, E_DSTORAGE_QUEUE_CLOSED);
        StatusRelease(statusArray);
        return;
    }
    if (!(self->desc.Options.AsUINT64 & 1ULL)) QueueReleaseRunner(self);
}

static void WINAPI QueueEnqueueSignal(DStorageQueue* self, void* fence, UINT64 value)
{
    (void)self; (void)fence; (void)value;
    DebugLineHex("IDStorageQueueX::EnqueueSignal is not implemented on PC (no D3D12X fence exists yet)", E_DSTORAGE_INVALID_FENCE);
}

static void WINAPI QueueSubmit(DStorageQueue* self)
{
    static volatile LONG64 sites[8];
    DebugCallSite(sites, 8, "Submit", __builtin_return_address(0));
    InterlockedIncrement(&self->factory->submits);
    InterlockedExchangeAdd(&self->factory->unsubmitted, -InterlockedExchange(&self->unsubmitted, 0));
    QueueReleaseRunner(self);
    FactoryReportProgress(self->factory, FALSE);
}

static void WINAPI QueueCancelRequestsWithTag(DStorageQueue* self, UINT64 mask, UINT64 value)
{
    UINT16 i;
    EnterCriticalSection(&self->lock);
    for (i = 0; i < self->count; i++) {
        QueueCommand* c = &self->commands[(self->head + i) % self->capacity];
        if (c->type == DSTORAGE_COMMAND_TYPE_REQUEST && (c->request.CancellationTag & mask) == value) c->cancelled = TRUE;
    }
    LeaveCriticalSection(&self->lock);
}

static void WINAPI QueueClose(DStorageQueue* self)
{
    UINT16 i;
    EnterCriticalSection(&self->lock);
    if (self->closed) {
        LeaveCriticalSection(&self->lock);
        return;
    }
    self->closed = 1;
    for (i = 0; i < self->count; i++) {
        QueueCommand* c = &self->commands[(self->head + i) % self->capacity];
        if (c->type == DSTORAGE_COMMAND_TYPE_STATUS && c->statusArray)
            StatusSet(c->statusArray, c->statusIndex, E_DSTORAGE_QUEUE_CLOSED);
        c->cancelled = TRUE;
    }
    WakeConditionVariable(&self->wake);
    WakeAllConditionVariable(&self->slotFree);
    LeaveCriticalSection(&self->lock);
}

static HANDLE WINAPI QueueGetErrorEvent(DStorageQueue* self)
{
    return self->errorEvent;
}

static void WINAPI QueueRetrieveErrorRecord(DStorageQueue* self, DSTORAGE_ERROR_RECORD* record)
{
    if (!record) return;
    EnterCriticalSection(&self->lock);
    *record = self->errorRecord;
    ZeroMemory(&self->errorRecord, sizeof(self->errorRecord));
    self->failureCount = 0;
    ResetEvent(self->errorEvent);
    LeaveCriticalSection(&self->lock);
}

static void WINAPI QueueQuery(DStorageQueue* self, DSTORAGE_QUEUE_INFO* info)
{
    if (!info) return;
    ZeroMemory(info, sizeof(*info));
    info->Desc.SourceType = self->desc.SourceType;
    info->Desc.Capacity = self->desc.Capacity;
    info->Desc.Priority = self->desc.Priority;
    info->Desc.Name = self->desc.Name;
    EnterCriticalSection(&self->lock);
    info->EmptySlotCount = (UINT16)(self->capacity > self->count ? (self->capacity - self->count - 1) : 0);
    LeaveCriticalSection(&self->lock);
}

static void WINAPI QueueEnqueueSetEvent(DStorageQueue* self, HANDLE handle)
{
    QueueCommand cmd;
    if (!handle) return;
    if (InterlockedCompareExchange(&self->closed, 0, 0) != 0) return;
    ZeroMemory(&cmd, sizeof(cmd));
    cmd.type = DSTORAGE_COMMAND_TYPE_EVENT;
    cmd.event = handle;
    QueueEnqueue(self, &cmd);
    if (!(self->desc.Options.AsUINT64 & 1ULL)) QueueReleaseRunner(self);
}

static void WINAPI QueueQuery1(DStorageQueue* self, DSTORAGE_QUEUE_INFO1* info)
{
    if (!info) return;
    ZeroMemory(info, sizeof(*info));
    info->Desc = self->desc;
    EnterCriticalSection(&self->lock);
    info->EmptySlotCount = (UINT16)(self->capacity > self->count ? (self->capacity - self->count - 1) : 0);
    LeaveCriticalSection(&self->lock);
}

static const DStorageQueueVtbl gQueueVtbl = {
    QueueQueryInterface, QueueAddRef, QueueRelease,
    QueueEnqueueRequest, QueueEnqueueStatus, QueueEnqueueSignal, QueueSubmit,
    QueueCancelRequestsWithTag, QueueClose, QueueGetErrorEvent, QueueRetrieveErrorRecord,
    QueueQuery, QueueEnqueueSetEvent, QueueQuery1
};
