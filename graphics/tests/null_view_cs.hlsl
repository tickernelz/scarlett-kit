Texture2D<float4> tex : register(t0);
Buffer<uint> src : register(t1);
RWBuffer<uint> discarded : register(u0);
RWBuffer<uint> dst : register(u1);

[numthreads(1, 1, 1)]
void main()
{
    const float4 v = tex.Load(int3(0, 0, 0));
    discarded[0] = 0xffffffffu;
    dst[0] = src[0] == 1u ? (v.x == 0.0f && v.y == 0.0f && v.z == 0.0f && v.w == 0.0f ? 1u : 2u) : 8u;
}
