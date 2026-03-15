struct VERTEX_SHADER_OUT{
    float4 position : SV_Position;
    float2 texcoord : TEXCOORD0;
};

Texture2D texture0 : register(t0);//绑定到纹理寄存器t0
SamplerState sampler0 : register(s0);//绑定到采样器寄存器s0

float4 main(VERTEX_SHADER_OUT input) : SV_TARGET{
    return texture0.Sample(sampler0, input.texcoord);
}