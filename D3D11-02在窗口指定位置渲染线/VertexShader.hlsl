float4 main(uint id:SV_VertexID) :SV_POSITION{
	float2 screenPosition[] ={
		{ 0, 0 },
		{ 800, 600 }
	};
	float2 ndcPosition ={
		(2.f * screenPosition[id].x / 800.f) - 1.f,
		1.f - (2.f * screenPosition[id].y / 600.f)
	};
	return float4(ndcPosition, 0.0f, 1.0f);
}