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

static FnGetFactory getf;
static DStorageFactory* f;
static BYTE* big;
static BYTE* bigDst;
static DStorageQueue* mkq(void){
    DSTORAGE_QUEUE_DESC1 d; DStorageQueue* q=NULL; HRESULT hr;
    ZeroMemory(&d,sizeof(d)); d.SourceType=DSTORAGE_REQUEST_SOURCE_FILE; d.Capacity=0x80; d.Priority=DSTORAGE_PRIORITY_NORMAL; d.Name="kit_probe"; d.Options.AsUINT64=1;
    hr=f->vtbl->CreateQueue1(f,&d,&gIidQueueX1,(void**)&q); printf("CreateQueue1 hr=0x%08lx\n",(unsigned long)hr); return q;
}
static void slow(DStorageQueue* q,int n){
    DSTORAGE_REQUEST r; int i;
    for(i=0;i<n;i++){ZeroMemory(&r,sizeof(r)); r.Options.SourceType=DSTORAGE_REQUEST_SOURCE_MEMORY; r.Source=big; r.SourceSize=0x2000000; r.Destination=bigDst; r.DestinationSize=0x2000000; q->vtbl->EnqueueRequest(q,&r);}
}
static BYTE small[16]={9,8,7,6,5,4,3,2,1,1,2,3,4,5,6,7}, smallDst[16];
static void failing(DStorageQueue* q){
    DSTORAGE_REQUEST r; ZeroMemory(&r,sizeof(r)); r.Options.SourceType=DSTORAGE_REQUEST_SOURCE_MEMORY; r.Source=small; r.SourceSize=16; r.Destination=smallDst; r.DestinationSize=8; q->vtbl->EnqueueRequest(q,&r);
}
static void ok(DStorageQueue* q){
    DSTORAGE_REQUEST r; ZeroMemory(&r,sizeof(r)); r.Options.SourceType=DSTORAGE_REQUEST_SOURCE_MEMORY; r.Source=small; r.SourceSize=16; r.Destination=smallDst; r.DestinationSize=16; q->vtbl->EnqueueRequest(q,&r);
}
static int waitc(DStorageStatusArray* sa,UINT32 i,DWORD ms){DWORD s=GetTickCount(); while(!sa->vtbl->IsComplete(sa,i)){ if(GetTickCount()-s>ms) return 0; Sleep(1);} return 1;}
int main(int argc,char** argv){
    const char* mode=argc>1?argv[1]:"status";
    HMODULE m=LoadLibraryA("XCRDAPI.dll"); getf=(FnGetFactory)GetProcAddress(m,"DStorageGetFactory");
    if(!getf||getf(&gIidFactoryX,(void**)&f)!=S_OK){printf("no factory\n");return 2;}
    printf("SetStagingBufferSize hr=0x%08lx\n",(unsigned long)f->vtbl->SetStagingBufferSize(f,DSTORAGE_STAGING_BUFFER_SIZE_16MB));
    big=VirtualAlloc(NULL,0x2000000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE); bigDst=VirtualAlloc(NULL,0x2000000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    memset(big,1,0x2000000); memset(bigDst,2,0x2000000);
    if(!strcmp(mode,"status")){
        DStorageQueue* q=mkq(); DStorageStatusArray* sa=NULL; DWORD t0;
        f->vtbl->CreateStatusArray(f,2,"s",&gIidStatusArrayX,(void**)&sa);
        failing(q); slow(q,24); q->vtbl->EnqueueStatus(q,sa,0); t0=GetTickCount(); q->vtbl->Submit(q);
        Sleep(30);
        printf("S1 complete before second status enqueue: %d\n",sa->vtbl->IsComplete(sa,0));
        ok(q); q->vtbl->EnqueueStatus(q,sa,1); q->vtbl->Submit(q);
        printf("wait S1=%d S2=%d (%lu ms)\n",waitc(sa,0,30000),waitc(sa,1,30000),(unsigned long)(GetTickCount()-t0));
        printf("S1 hr=0x%08lx (expected E_DSTORAGE_INVALID_DESTINATION_SIZE=0x%08lx)\nS2 hr=0x%08lx (expected S_OK)\n",(unsigned long)sa->vtbl->GetHResult(sa,0),(unsigned long)E_DSTORAGE_INVALID_DESTINATION_SIZE,(unsigned long)sa->vtbl->GetHResult(sa,1));
        printf("control without second enqueue:\n");
        { DStorageQueue* q2=mkq(); DStorageStatusArray* sb=NULL; f->vtbl->CreateStatusArray(f,1,"c",&gIidStatusArrayX,(void**)&sb);
          failing(q2); slow(q2,24); q2->vtbl->EnqueueStatus(q2,sb,0); q2->vtbl->Submit(q2); waitc(sb,0,30000);
          printf("control S1 hr=0x%08lx\n",(unsigned long)sb->vtbl->GetHResult(sb,0)); }
    } else if(!strcmp(mode,"close4")||!strcmp(mode,"close40")){
        int n=!strcmp(mode,"close4")?4:40, i; DStorageQueue* q=mkq(); DStorageStatusArray* sa=NULL; ULONG r;
        f->vtbl->CreateStatusArray(f,n,"c",&gIidStatusArrayX,(void**)&sa);
        slow(q,24); for(i=0;i<n;i++) q->vtbl->EnqueueStatus(q,sa,i);
        q->vtbl->Submit(q); Sleep(10);
        printf("Close with %d pending statuses while worker busy\n",n); fflush(stdout);
        q->vtbl->Close(q); printf("Close returned\n"); fflush(stdout);
        r=q->vtbl->Release(q); printf("Release -> %lu\n",(unsigned long)r); fflush(stdout);
        for(i=0;i<n;i+=(n>4?13:1)) printf("slot %d IsComplete=%d hr=0x%08lx (README: E_DSTORAGE_QUEUE_CLOSED=0x%08lx)\n",i,sa->vtbl->IsComplete(sa,i),(unsigned long)sa->vtbl->GetHResult(sa,i),(unsigned long)E_DSTORAGE_QUEUE_CLOSED);
    } else if(!strcmp(mode,"tail")){
        HANDLE h; DWORD w; static BYTE data[1000]; static BYTE dst[64]; int i; DStorageFile* file=NULL; DStorageQueue* q; DStorageStatusArray* sa=NULL; WCHAR full[MAX_PATH]; DSTORAGE_REQUEST r; HRESULT hr;
        for(i=0;i<1000;i++) data[i]=(BYTE)(i*7+3);
        h=CreateFileW(L"kit_probe_tail.bin",GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL); WriteFile(h,data,1000,&w,NULL); CloseHandle(h);
        GetFullPathNameW(L"kit_probe_tail.bin",MAX_PATH,full,NULL);
        hr=f->vtbl->OpenFile(f,full,&gIidFileX,(void**)&file); printf("OpenFile(1000-byte file) hr=0x%08lx\n",(unsigned long)hr);
        q=mkq(); f->vtbl->CreateStatusArray(f,3,"t",&gIidStatusArrayX,(void**)&sa);
        ZeroMemory(&r,sizeof(r)); r.Options.SourceType=DSTORAGE_REQUEST_SOURCE_FILE; r.File=file; r.FileOffset=990; r.SourceSize=10; r.Destination=dst; r.DestinationSize=10;
        q->vtbl->EnqueueRequest(q,&r); q->vtbl->EnqueueStatus(q,sa,0);
        r.FileOffset=0; r.SourceSize=1000; r.DestinationSize=1000; r.Destination=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE); r.Destination=(BYTE*)r.Destination+1;
        q->vtbl->EnqueueRequest(q,&r); q->vtbl->EnqueueStatus(q,sa,1);
        r.FileOffset=100; r.SourceSize=10; r.DestinationSize=10; r.Destination=dst+32;
        q->vtbl->EnqueueRequest(q,&r); q->vtbl->EnqueueStatus(q,sa,2);
        q->vtbl->Submit(q); waitc(sa,2,10000);
        printf("offset 990 len 10 (last sector partial): hr=0x%08lx bytes match=%d\n",(unsigned long)sa->vtbl->GetHResult(sa,0),memcmp(dst,data+990,10)==0);
        printf("offset 0 len 1000 (whole file, unaligned dest): hr=0x%08lx\n",(unsigned long)sa->vtbl->GetHResult(sa,1));
        printf("offset 100 len 10 (control, first sector): hr=0x%08lx bytes match=%d\n",(unsigned long)sa->vtbl->GetHResult(sa,2),memcmp(dst+32,data+100,10)==0);
    } else if(!strcmp(mode,"submit")){
        DStorageQueue* q=mkq(); DStorageStatusArray* sa=NULL;
        f->vtbl->CreateStatusArray(f,2,"u",&gIidStatusArrayX,(void**)&sa);
        ok(q); q->vtbl->EnqueueStatus(q,sa,0); q->vtbl->Submit(q); waitc(sa,0,5000);
        memset(smallDst,0,16); ok(q); q->vtbl->EnqueueStatus(q,sa,1); Sleep(200);
        printf("AutoSubmitDisabled, second batch WITHOUT Submit after 200 ms: IsComplete=%d dest written=%d\n",sa->vtbl->IsComplete(sa,1),smallDst[0]==small[0]&&smallDst[0]!=0);
    }
    printf("probe %s end\n",mode); return 0;
}

