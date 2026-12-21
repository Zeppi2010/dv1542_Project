#include "SamplerD3D11.h"

#include <stdexcept>

SamplerD3D11::SamplerD3D11(ID3D11Device* device, D3D11_TEXTURE_ADDRESS_MODE adressMode,
	std::optional<std::array<float, 4>> borderColour)
{
	Initialize(device, adressMode, borderColour);
}

SamplerD3D11::~SamplerD3D11()
{
	if (sampler != nullptr)
	{
		sampler->Release();
	}
}

void SamplerD3D11::Initialize(ID3D11Device* device, D3D11_TEXTURE_ADDRESS_MODE adressMode,
	std::optional<std::array<float, 4>> borderColour)
{
	D3D11_SAMPLER_DESC samplerDesc = {};
	samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	samplerDesc.AddressU = adressMode;
	samplerDesc.AddressV = adressMode;
	samplerDesc.AddressW = adressMode;
	samplerDesc.MipLODBias = 0.0f;
	samplerDesc.MaxAnisotropy = 1;
	samplerDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;

	if (borderColour.has_value())
	{
		for (int i = 0; i < 4; ++i)
		{
			samplerDesc.BorderColor[i] = borderColour.value()[i];
		}
	}

	samplerDesc.MinLOD = 0.0f;
	samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

	HRESULT hr = device->CreateSamplerState(&samplerDesc, &sampler);
	if (FAILED(hr))
	{
		throw std::runtime_error("Failed to create sampler state!");
	}
}

ID3D11SamplerState* SamplerD3D11::GetSamplerState() const
{
	return sampler;
}