#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "storage_dstorage_types.h"
#include "storage_dstorage_errors.h"

typedef struct DStorageFactory DStorageFactory;
typedef struct DStorageFile DStorageFile;
typedef struct DStorageStatusArray DStorageStatusArray;
typedef struct DStorageQueue DStorageQueue;

typedef struct DStorageFactoryVtbl {
    HRESULT (WINAPI* QueryInterface)(DStorageFactory* self, REFIID riid, void** ppv);
    ULONG (WINAPI* AddRef)(DStorageFactory* self);
    ULONG (WINAPI* Release)(DStorageFactory* self);
    HRESULT (WINAPI* CreateQueue)(DStorageFactory* self, const DSTORAGE_QUEUE_DESC* desc, REFIID riid, void** ppv);
    HRESULT (WINAPI* OpenFile)(DStorageFactory* self, const WCHAR* path, REFIID riid, void** ppv);
    HRESULT (WINAPI* CreateStatusArray)(DStorageFactory* self, UINT32 capacity, const CHAR* name, REFIID riid, void** ppv);
    HRESULT (WINAPI* SetCpuAffinity)(DStorageFactory* self, UINT64 affinity);
    void (WINAPI* SetDebugFlags)(DStorageFactory* self, UINT32 flags);
    HRESULT (WINAPI* SetStagingBufferSize)(DStorageFactory* self, UINT32 size);
    void (WINAPI* GetStats)(DStorageFactory* self, DSTORAGE_STATS* stats);
    HRESULT (WINAPI* CreateQueue1)(DStorageFactory* self, const DSTORAGE_QUEUE_DESC1* desc, REFIID riid, void** ppv);
} DStorageFactoryVtbl;

typedef struct DStorageFileVtbl {
    HRESULT (WINAPI* QueryInterface)(DStorageFile* self, REFIID riid, void** ppv);
    ULONG (WINAPI* AddRef)(DStorageFile* self);
    ULONG (WINAPI* Release)(DStorageFile* self);
    void (WINAPI* Close)(DStorageFile* self);
    HANDLE (WINAPI* GetHandle)(DStorageFile* self);
} DStorageFileVtbl;

typedef struct DStorageStatusArrayVtbl {
    HRESULT (WINAPI* QueryInterface)(DStorageStatusArray* self, REFIID riid, void** ppv);
    ULONG (WINAPI* AddRef)(DStorageStatusArray* self);
    ULONG (WINAPI* Release)(DStorageStatusArray* self);
    BOOL (WINAPI* IsComplete)(DStorageStatusArray* self, UINT32 index);
    HRESULT (WINAPI* GetHResult)(DStorageStatusArray* self, UINT32 index);
} DStorageStatusArrayVtbl;

typedef struct DStorageQueueVtbl {
    HRESULT (WINAPI* QueryInterface)(DStorageQueue* self, REFIID riid, void** ppv);
    ULONG (WINAPI* AddRef)(DStorageQueue* self);
    ULONG (WINAPI* Release)(DStorageQueue* self);
    void (WINAPI* EnqueueRequest)(DStorageQueue* self, const DSTORAGE_REQUEST* request);
    void (WINAPI* EnqueueStatus)(DStorageQueue* self, DStorageStatusArray* statusArray, UINT32 index);
    void (WINAPI* EnqueueSignal)(DStorageQueue* self, void* fence, UINT64 value);
    void (WINAPI* Submit)(DStorageQueue* self);
    void (WINAPI* CancelRequestsWithTag)(DStorageQueue* self, UINT64 mask, UINT64 value);
    void (WINAPI* Close)(DStorageQueue* self);
    HANDLE (WINAPI* GetErrorEvent)(DStorageQueue* self);
    void (WINAPI* RetrieveErrorRecord)(DStorageQueue* self, DSTORAGE_ERROR_RECORD* record);
    void (WINAPI* Query)(DStorageQueue* self, DSTORAGE_QUEUE_INFO* info);
    void (WINAPI* EnqueueSetEvent)(DStorageQueue* self, HANDLE handle);
    void (WINAPI* Query1)(DStorageQueue* self, DSTORAGE_QUEUE_INFO1* info);
} DStorageQueueVtbl;

struct DStorageFactory { const DStorageFactoryVtbl* vtbl; };
struct DStorageFile { const DStorageFileVtbl* vtbl; };
struct DStorageStatusArray { const DStorageStatusArrayVtbl* vtbl; };
struct DStorageQueue { const DStorageQueueVtbl* vtbl; };

static const IID gIidIUnknown __attribute__((unused)) = {0x00000000, 0x0000, 0x0000, {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const IID gIidFactoryX = {0xfb3b54ac, 0xbf82, 0x463a, {0xb7, 0x77, 0x73, 0x19, 0x58, 0x37, 0x86, 0x4d}};
static const IID gIidFactoryX1 __attribute__((unused)) = {0xc74c2a5b, 0x1e43, 0x46a5, {0xa2, 0x24, 0x91, 0x16, 0x35, 0x8e, 0x11, 0x18}};
static const IID gIidFactoryX2 = {0x62959d11, 0xd45f, 0x4884, {0xa0, 0xa3, 0xf7, 0x86, 0x2e, 0xa2, 0x43, 0xae}};
static const IID gIidFileX = {0x43704f9f, 0x27c6, 0x4a9f, {0x88, 0x15, 0xd1, 0x65, 0x27, 0x89, 0x4d, 0xf4}};
static const IID gIidStatusArrayX = {0xcd66d752, 0x2786, 0x44f7, {0x90, 0x70, 0xe2, 0xa6, 0xfd, 0xad, 0x3f, 0x1b}};
static const IID gIidQueueX = {0xa3f6649a, 0x8c2c, 0x4b3a, {0x8b, 0x6e, 0x10, 0x18, 0x6a, 0x04, 0xb9, 0xbc}};
static const IID gIidQueueX1 = {0x3c02cb0c, 0xc050, 0x4195, {0x99, 0xa1, 0xa1, 0xce, 0x94, 0xba, 0x33, 0xc5}};
static const IID gIidQueueX2 __attribute__((unused)) = {0x3af5c948, 0x6297, 0x426c, {0xbf, 0xfc, 0x8f, 0x18, 0x95, 0x9f, 0xb8, 0x7b}};
static const IID gIidBogus = {0x11223344, 0x5566, 0x7788, {0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x00}};

typedef HRESULT (WINAPI* FnGetFactory)(REFIID riid, void** ppv);

static DStorageFactory* f;
static BYTE src16[16]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16}, dst16[16];
static DStorageQueue* mkq(UINT64 opts){
    DSTORAGE_QUEUE_DESC1 d; DStorageQueue* q=NULL;
    ZeroMemory(&d,sizeof(d)); d.SourceType=DSTORAGE_REQUEST_SOURCE_FILE; d.Capacity=0x80; d.Priority=DSTORAGE_PRIORITY_NORMAL; d.Name="r2"; d.Options.AsUINT64=opts;
    f->vtbl->CreateQueue1(f,&d,&gIidQueueX1,(void**)&q); return q;
}
static void req(DStorageQueue* q,UINT32 dsz){
    DSTORAGE_REQUEST r; ZeroMemory(&r,sizeof(r)); r.Options.SourceType=DSTORAGE_REQUEST_SOURCE_MEMORY; r.Source=src16; r.SourceSize=16; r.Destination=dst16; r.DestinationSize=dsz; q->vtbl->EnqueueRequest(q,&r);
}
static int waitc(DStorageStatusArray* sa,UINT32 i){DWORD s=GetTickCount(); while(!sa->vtbl->IsComplete(sa,i)){ if(GetTickCount()-s>5000) return 0; Sleep(1);} return 1;}
int main(void){
    FnGetFactory g=(FnGetFactory)GetProcAddress(LoadLibraryA("XCRDAPI.dll"),"DStorageGetFactory");
    if(!g||g(&gIidFactoryX,(void**)&f)!=S_OK){printf("no factory\n");return 2;}
    {
        DStorageQueue* q=mkq(0); DStorageStatusArray* sa=NULL;
        f->vtbl->CreateStatusArray(f,2,"a",&gIidStatusArrayX,(void**)&sa);
        req(q,8); Sleep(100);
        printf("auto-submit queue, failing request ran before EnqueueStatus: error event=%d\n",WaitForSingleObject(q->vtbl->GetErrorEvent(q),0)==WAIT_OBJECT_0);
        q->vtbl->EnqueueStatus(q,sa,0); waitc(sa,0);
        printf("status hr=0x%08lx (expected E_DSTORAGE_INVALID_DESTINATION_SIZE=0x%08lx)\n",(unsigned long)sa->vtbl->GetHResult(sa,0),(unsigned long)E_DSTORAGE_INVALID_DESTINATION_SIZE);
        req(q,16); q->vtbl->EnqueueStatus(q,sa,1); waitc(sa,1);
        printf("next window (ok request) hr=0x%08lx (expected S_OK)\n",(unsigned long)sa->vtbl->GetHResult(sa,1));
        q->vtbl->Close(q); q->vtbl->Release(q); sa->vtbl->Release(sa);
    }
    {
        DStorageQueue* q=mkq(1); DStorageStatusArray* sa=NULL; ULONG r;
        f->vtbl->CreateStatusArray(f,1,"b",&gIidStatusArrayX,(void**)&sa);
        req(q,16); q->vtbl->EnqueueStatus(q,sa,0);
        q->vtbl->Close(q);
        printf("AutoSubmitDisabled, no Submit, Close: slot hr=0x%08lx\n",(unsigned long)sa->vtbl->GetHResult(sa,0));
        r=q->vtbl->Release(q); printf("queue Release -> %lu\n",(unsigned long)r);
        r=sa->vtbl->Release(sa); printf("status array final Release -> %lu (expected 0)\n",(unsigned long)r);
    }
    return 0;
}

