Texture2D inputTexture:register(t0);
SamplerState samplerState:register(s0);

struct PixelInput {
	float4 position:SV_POSITION;
	float2 uv:TEXCOORD;
};

float4 main(PixelInput input) : SV_TARGET
{
	float4 color = inputTexture.Sample(samplerState,input.uv);
	color.rgb = 1.0 - color.rgb;
	return color;
}