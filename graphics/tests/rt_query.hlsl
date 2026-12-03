
RaytracingAccelerationStructure g_scene : register(t0);
StructuredBuffer<float3> g_vertices : register(t1);
RWStructuredBuffer<float4> g_result : register(u0);

[numthreads(1, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    RayDesc ray;
    ray.Origin = float3(0.25f, 0.25f, -1.0f);
    ray.Direction = float3(0.0f, 0.0f, 1.0f);
    ray.TMin = 0.0f;
    ray.TMax = 100.0f;
    RayQuery<RAY_FLAG_NONE> query;
    query.TraceRayInline(g_scene, 0, 0xFF, ray);
    query.Proceed();
    float4 result = float4(0.0f, 0.0f, 0.0f, 0.0f);
    if (query.CommittedStatus() == COMMITTED_TRIANGLE_HIT)
    {
        result.x = query.CommittedRayT();
        result.y = query.CommittedTriangleBarycentrics().x;
        result.z = 1.0f;
        result.w = float(query.CommittedInstanceID());
    }
    g_result[id.x] = result;
}
