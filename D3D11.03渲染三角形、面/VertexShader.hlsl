float4 main(float2 position : POSITION) : SV_POSITION{
    float2 ndcPosition = {
        (2.f * position.x / 800.f) - 1.f,
		1.f - (2.f * position.y / 600.f)
    };
    return float4(ndcPosition, 0.0f, 1.0f);
}