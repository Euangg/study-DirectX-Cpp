struct VERTEX_SHADER_OUT{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
};

VERTEX_SHADER_OUT main(float4 position : POSITION) {
    float2 ndcPosition = {
        (2.f * position.x / 800.f) - 1.f,
		1.f - (2.f * position.y / 600.f)
    };
    VERTEX_SHADER_OUT output;
    output.position = float4(ndcPosition, 0.f, 1.f);
    output.texcoord = float2(position[2], position[3]);
    return output;
}