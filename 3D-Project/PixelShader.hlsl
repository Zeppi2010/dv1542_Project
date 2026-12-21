Texture2D ambientTexture : register(t0);
Texture2D diffuseTexture : register(t1);
Texture2D specularTexture : register(t2);
SamplerState textureSampler : register(s0);

cbuffer CameraBuffer : register(b1)
{
    float4x4 viewProjection;
    float3 cameraPosition;
};

cbuffer MaterialBuffer : register(b2)
{
    float shininess;
};

struct PixelShaderInput
{
    float4 position : SV_POSITION;
    float3 worldPosition : WORLD_POSITION;
    float3 normal : NORMAL;
    float2 uv : UV;
};

float4 main(PixelShaderInput input) : SV_TARGET
{
    // Temporary hard-coded directional light, replaced by real lights in the deferred light pass
    const float3 lightDirection = normalize(float3(-0.5f, -1.0f, 0.5f));
    const float3 lightColour = float3(1.0f, 1.0f, 1.0f);
    const float ambientStrength = 0.15f;

    float3 ambientColour = ambientTexture.Sample(textureSampler, input.uv).rgb;
    float3 diffuseColour = diffuseTexture.Sample(textureSampler, input.uv).rgb;
    float3 specularColour = specularTexture.Sample(textureSampler, input.uv).rgb;

    float3 normal = normalize(input.normal);
    float3 toLight = -lightDirection;
    float3 toCamera = normalize(cameraPosition - input.worldPosition);
    float3 halfVector = normalize(toLight + toCamera);

    float diffuseFactor = max(dot(normal, toLight), 0.0f);
    float specularFactor = 0.0f;
    if (diffuseFactor > 0.0f)
    {
        specularFactor = pow(max(dot(normal, halfVector), 0.0f), shininess);
    }

    float3 ambient = ambientColour * ambientStrength;
    float3 diffuse = diffuseColour * diffuseFactor * lightColour;
    float3 specular = specularColour * specularFactor * lightColour;

    return float4(ambient + diffuse + specular, 1.0f);
}

