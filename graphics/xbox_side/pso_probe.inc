#define SK_PSO_PROBE_RS_MAX 4096
#define SK_PSO_PROBE_BLOB_MAX 4096

struct sk_pso_probe_rs
{
    const void* object;
    unsigned char sha[32];
    SIZE_T size;
};

struct sk_pso_probe_blob
{
    unsigned char sha[32];
    SIZE_T size;
};

struct sk_pso_probe_set
{
    LONG count;
    LONG untracked;
    sk_pso_probe_blob items[SK_PSO_PROBE_BLOB_MAX];
};

struct sk_pso_probe_state
{
    SRWLOCK lock;
    LONG mode;
    char dir[MAX_PATH];
    HANDLE cs_rows;
    LONG rs_count;
    sk_pso_probe_rs rs[SK_PSO_PROBE_RS_MAX];
    sk_pso_probe_set rs_dumped;
    LONG cs_calls;
    sk_pso_probe_set cs;
    sk_pso_probe_set cs_rs;
};

static sk_pso_probe_state sk_pso_probe;

static uint32_t sk_sha256_ror(uint32_t x, int n)
{
    return (x >> n) | (x << (32 - n));
}

static void sk_sha256_block(uint32_t h[8], const unsigned char* p)
{
    static const uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };
    uint32_t w[64];
    for (int i = 0; i < 16; ++i)
        w[i] = (uint32_t)p[i * 4] << 24 | (uint32_t)p[i * 4 + 1] << 16 | (uint32_t)p[i * 4 + 2] << 8 | (uint32_t)p[i * 4 + 3];
    for (int i = 16; i < 64; ++i)
    {
        const uint32_t s0 = sk_sha256_ror(w[i - 15], 7) ^ sk_sha256_ror(w[i - 15], 18) ^ (w[i - 15] >> 3);
        const uint32_t s1 = sk_sha256_ror(w[i - 2], 17) ^ sk_sha256_ror(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
    for (int i = 0; i < 64; ++i)
    {
        const uint32_t t1 = hh + (sk_sha256_ror(e, 6) ^ sk_sha256_ror(e, 11) ^ sk_sha256_ror(e, 25)) + ((e & f) ^ (~e & g)) + k[i] + w[i];
        const uint32_t t2 = (sk_sha256_ror(a, 2) ^ sk_sha256_ror(a, 13) ^ sk_sha256_ror(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        hh = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    h[0] += a;
    h[1] += b;
    h[2] += c;
    h[3] += d;
    h[4] += e;
    h[5] += f;
    h[6] += g;
    h[7] += hh;
}

static void sk_sha256(const void* data, SIZE_T size, unsigned char out[32])
{
    uint32_t h[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    const unsigned char* p = static_cast<const unsigned char*>(data);
    const SIZE_T full = size & ~(SIZE_T)63;
    for (SIZE_T at = 0; at < full; at += 64)
        sk_sha256_block(h, p + at);
    unsigned char tail[128] = {};
    const SIZE_T rest = size - full;
    if (rest)
        memcpy(tail, p + full, rest);
    tail[rest] = 0x80;
    const SIZE_T tail_size = rest + 9 <= 64 ? 64 : 128;
    const uint64_t bits = (uint64_t)size * 8;
    for (int i = 0; i < 8; ++i)
        tail[tail_size - 1 - i] = (unsigned char)(bits >> (8 * i));
    for (SIZE_T at = 0; at < tail_size; at += 64)
        sk_sha256_block(h, tail + at);
    for (int i = 0; i < 8; ++i)
    {
        out[i * 4] = (unsigned char)(h[i] >> 24);
        out[i * 4 + 1] = (unsigned char)(h[i] >> 16);
        out[i * 4 + 2] = (unsigned char)(h[i] >> 8);
        out[i * 4 + 3] = (unsigned char)h[i];
    }
}

static void sk_pso_probe_hex(const unsigned char* bytes, SIZE_T size, char* out)
{
    static const char hex[] = "0123456789abcdef";
    for (SIZE_T i = 0; i < size; ++i)
    {
        out[i * 2] = hex[bytes[i] >> 4];
        out[i * 2 + 1] = hex[bytes[i] & 15];
    }
    out[size * 2] = 0;
}

static bool sk_pso_probe_add(sk_pso_probe_set* set, const unsigned char sha[32], SIZE_T size)
{
    for (LONG i = 0; i < set->count; ++i)
        if (set->items[i].size == size && memcmp(set->items[i].sha, sha, 32) == 0)
            return false;
    if (set->count >= SK_PSO_PROBE_BLOB_MAX)
    {
        ++set->untracked;
        return false;
    }
    memcpy(set->items[set->count].sha, sha, 32);
    set->items[set->count].size = size;
    ++set->count;
    return true;
}

static bool sk_pso_probe_dumping_locked(char* note, SIZE_T note_size)
{
    if (sk_pso_probe.mode == 0)
    {
        const DWORD n = GetEnvironmentVariableA("SK_CS_DUMP", sk_pso_probe.dir, sizeof(sk_pso_probe.dir));
        sk_pso_probe.mode = (n > 0 && n < sizeof(sk_pso_probe.dir)) ? 1 : 2;
        if (sk_pso_probe.mode == 1)
            _snprintf_s(note, note_size, _TRUNCATE, "SK_CS_DUMP: dumping PSO blobs to %s", sk_pso_probe.dir);
        else if (n > 0)
            _snprintf_s(note, note_size, _TRUNCATE, "SK_CS_DUMP: value is %lu chars, longer than MAX_PATH; dumping stays off", (unsigned long)n);
    }
    return sk_pso_probe.mode == 1;
}

static HANDLE sk_pso_probe_rows_locked(HANDLE* rows, const char* name, char* note, SIZE_T note_size)
{
    if (*rows == nullptr)
    {
        char path[MAX_PATH + 32];
        const bool fits = _snprintf_s(path, sizeof(path), _TRUNCATE, "%s\\%s", sk_pso_probe.dir, name) > 0;
        *rows = fits ? CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr) : INVALID_HANDLE_VALUE;
        if (*rows == INVALID_HANDLE_VALUE)
            _snprintf_s(note, note_size, _TRUNCATE, "SK_CS_DUMP: cannot open %s\\%s (error %lu)", sk_pso_probe.dir, name,
                fits ? (unsigned long)GetLastError() : 0ul);
    }
    return *rows;
}

static void sk_pso_probe_append_locked(HANDLE rows, const char* row, int size)
{
    DWORD written = 0;
    if (rows != INVALID_HANDLE_VALUE && size > 0)
        WriteFile(rows, row, (DWORD)size, &written, nullptr);
}

static bool sk_pso_probe_save_locked(const char* prefix, const char* sha_hex, const char* ext, const void* bytes, SIZE_T size)
{
    if (size > 0x7fffffff || (size && !bytes))
        return false;
    char path[MAX_PATH + 128];
    if (_snprintf_s(path, sizeof(path), _TRUNCATE, "%s\\%s-%s.%s", sk_pso_probe.dir, prefix, sha_hex, ext) < 0)
        return false;
    HANDLE f = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return false;
    DWORD written = 0;
    const BOOL ok = size == 0 || WriteFile(f, bytes, (DWORD)size, &written, nullptr);
    CloseHandle(f);
    return ok && written == (DWORD)size;
}

static const sk_pso_probe_rs* sk_pso_probe_rs_locked(const void* object, char out[65])
{
    if (!object)
    {
        strcpy(out, "none");
        return nullptr;
    }
    for (LONG i = 0; i < sk_pso_probe.rs_count; ++i)
    {
        if (sk_pso_probe.rs[i].object == object)
        {
            sk_pso_probe_hex(sk_pso_probe.rs[i].sha, 32, out);
            return &sk_pso_probe.rs[i];
        }
    }
    strcpy(out, "unknown");
    return nullptr;
}

static void sk_pso_probe_root_signature(const void* object, const void* blob, SIZE_T size)
{
    if (!object || !blob)
        return;
    unsigned char sha[32];
    sk_sha256(blob, size, sha);
    char note[MAX_PATH + 96] = {};
    AcquireSRWLockExclusive(&sk_pso_probe.lock);
    LONG slot = -1;
    for (LONG i = 0; i < sk_pso_probe.rs_count && slot < 0; ++i)
        if (sk_pso_probe.rs[i].object == object)
            slot = i;
    if (slot < 0 && sk_pso_probe.rs_count < SK_PSO_PROBE_RS_MAX)
        slot = sk_pso_probe.rs_count++;
    if (slot >= 0)
    {
        sk_pso_probe.rs[slot].object = object;
        memcpy(sk_pso_probe.rs[slot].sha, sha, 32);
        sk_pso_probe.rs[slot].size = size;
    }
    if (sk_pso_probe_dumping_locked(note, sizeof(note)) && sk_pso_probe_add(&sk_pso_probe.rs_dumped, sha, size))
    {
        char hex[65];
        sk_pso_probe_hex(sha, 32, hex);
        sk_pso_probe_save_locked("rs", hex, "bin", blob, size);
    }
    ReleaseSRWLockExclusive(&sk_pso_probe.lock);
    if (note[0])
        sk_xbox_log(note);
}

static void sk_pso_probe_compute(const D3D12_COMPUTE_PIPELINE_STATE_DESC* desc, UINT ext_count,
    const D3D12XBOX_EXTENDED_COMPUTE_PIPELINE_STATE_DESC* ext, unsigned long long caller)
{
    const void* bytes = desc ? desc->CS.pShaderBytecode : nullptr;
    const SIZE_T size = bytes ? desc->CS.BytecodeLength : 0;
    unsigned char sha[32];
    sk_sha256(bytes, size, sha);
    char sha_hex[65];
    sk_pso_probe_hex(sha, 32, sha_hex);
    char types[48] = "-";
    int used = 0;
    for (UINT i = 0; ext && i < ext_count && i < 4; ++i)
    {
        const int n = _snprintf_s(types + used, sizeof(types) - used, _TRUNCATE, i ? ",%u" : "%u", (unsigned)ext[i].Type);
        if (n <= 0)
            break;
        used += n;
    }
    char fresh_line[400] = {};
    char summary[200] = {};
    char note[MAX_PATH + 96] = {};
    AcquireSRWLockExclusive(&sk_pso_probe.lock);
    const LONG call = ++sk_pso_probe.cs_calls;
    char rs_hex[65];
    const sk_pso_probe_rs* rs = sk_pso_probe_rs_locked(desc ? desc->pRootSignature : nullptr, rs_hex);
    if (rs)
        sk_pso_probe_add(&sk_pso_probe.cs_rs, rs->sha, rs->size);
    const bool fresh = sk_pso_probe_add(&sk_pso_probe.cs, sha, size);
    const bool dumping = sk_pso_probe_dumping_locked(note, sizeof(note));
    bool saved = false;
    if (dumping)
    {
        if (fresh)
            saved = sk_pso_probe_save_locked("cs", sha_hex, "bin", bytes, size);
        char row[400];
        const int n = _snprintf_s(row, sizeof(row), _TRUNCATE, "%ld\t0x%llx\t%s\t0x%llx\t%d\t%s\t%u\t%s\t0x%x\t0x%llx\n",
            (long)call, caller, sha_hex, (unsigned long long)size, fresh ? 1 : 0, rs_hex, ext_count, types,
            desc ? (unsigned)desc->Flags : 0u, desc ? (unsigned long long)desc->CachedPSO.CachedBlobSizeInBytes : 0ull);
        sk_pso_probe_append_locked(sk_pso_probe_rows_locked(&sk_pso_probe.cs_rows, "calls.tsv", note, sizeof(note)), row, n);
    }
    if (fresh)
        _snprintf_s(fresh_line, sizeof(fresh_line), _TRUNCATE,
            "CreateComputePipelineStateX: call=%ld cs sha256=%s size=0x%llx rs sha256=%s ext=%u types=%s saved=%d, E_NOTIMPL until a lifted DXIL exists [caller rva 0x%llx]",
            (long)call, sha_hex, (unsigned long long)size, rs_hex, ext_count, types, saved ? 1 : 0, caller);
    if ((call & (call - 1)) == 0)
        _snprintf_s(summary, sizeof(summary), _TRUNCATE,
            "CreateComputePipelineStateX: summary calls=%ld distinct_cs=%ld distinct_rs=%ld untracked=%ld dumping=%d",
            (long)call, (long)sk_pso_probe.cs.count, (long)sk_pso_probe.cs_rs.count, (long)sk_pso_probe.cs.untracked, dumping ? 1 : 0);
    ReleaseSRWLockExclusive(&sk_pso_probe.lock);
    if (note[0])
        sk_xbox_log(note);
    if (fresh_line[0])
        sk_xbox_log(fresh_line);
    if (summary[0])
        sk_xbox_log(summary);
}
