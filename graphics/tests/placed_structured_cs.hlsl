ByteAddressBuffer src : register(t0);
RWByteAddressBuffer dst : register(u0);

[numthreads(1, 1, 1)]
void main()
{
    for (uint i = 0; i < 8; ++i)
        dst.Store(i * 4, src.Load(i * 4));
}
