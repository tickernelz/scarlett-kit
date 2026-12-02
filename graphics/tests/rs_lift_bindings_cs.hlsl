ByteAddressBuffer g_mem : register(t0);
RWByteAddressBuffer g_out : register(u0);

[numthreads(8, 8, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    g_out.Store(id.x * 4, g_mem.Load(id.x * 4));
}
