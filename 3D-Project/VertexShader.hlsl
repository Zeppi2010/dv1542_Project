cbuffer WorldBuffer : register(b0)
{
    float4x4 world;
    float4x4 worldInverseTranspose;
};

cbuffer CameraBuffer : register(b1)
{
    float4x4 viewProjection;
    float3 cameraPosition;
};

struct VertexShaderInput
{
    float3 position : POSITION;
    float2 uv : UV;
    float3 normal : NORMAL;
};

struct VertexShaderOutput
{
    float4 position : SV_POSITION;
    float3 worldPosition : WORLD_POSITION;
    float3 normal : NORMAL;
    float2 uv : UV;
};

VertexShaderOutput main(VertexShaderInput input)
{
    VertexShaderOutput output;

    float4 worldPosition = mul(float4(input.position, 1.0f), world);
    output.position = mul(worldPosition, viewProjection);
    output.worldPosition = worldPosition.xyz;

    output.normal = normalize(mul(float4(input.normal, 0.0f), worldInverseTranspose).xyz);
    output.uv = input.uv;

    return output;
}