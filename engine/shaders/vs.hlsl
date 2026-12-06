cbuffer Constants : register(b0, space0){
  float4x4 world;
};

cbuffer Cammera : register(b1, space0){
  float4x4 view_proj;
};

struct VSInput {
  float3 position : POSITION;
  float3 normals : NORMAL;
  float2 texcoords : TEXCOORD0;
};

struct VSOutput {
  float4 position : SV_POSITION;
  float2 texcoords : TEXCOORD0;
};

VSOutput VSMain(VSInput input) {
  VSOutput output;
  float4x4 wvp = mul(world, view_proj);
  output.position = mul(float4(input.position, 1.0f), wvp);
  output.texcoords = input.texcoords;
  return output;
}
