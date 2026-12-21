#include "ShaderD3D11.h"

#include <d3dcompiler.h>

#include <cstring>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

ShaderD3D11::ShaderD3D11(ID3D11Device* device, ShaderType shaderType, const void* dataPtr, size_t dataSize)
{
	Initialize(device, shaderType, dataPtr, dataSize);
}

ShaderD3D11::ShaderD3D11(ID3D11Device* device, ShaderType shaderType, const char* csoPath)
{
	Initialize(device, shaderType, csoPath);
}

ShaderD3D11::~ShaderD3D11()
{
	switch (type)
	{
	case ShaderType::VERTEX_SHADER:
		if (shader.vertex != nullptr) shader.vertex->Release();
		break;
	case ShaderType::HULL_SHADER:
		if (shader.hull != nullptr) shader.hull->Release();
		break;
	case ShaderType::DOMAIN_SHADER:
		if (shader.domain != nullptr) shader.domain->Release();
		break;
	case ShaderType::GEOMETRY_SHADER:
		if (shader.geometry != nullptr) shader.geometry->Release();
		break;
	case ShaderType::PIXEL_SHADER:
		if (shader.pixel != nullptr) shader.pixel->Release();
		break;
	case ShaderType::COMPUTE_SHADER:
		if (shader.compute != nullptr) shader.compute->Release();
		break;
	}

	if (shaderBlob != nullptr)
	{
		shaderBlob->Release();
	}
}

void ShaderD3D11::Initialize(ID3D11Device* device, ShaderType shaderType, const void* dataPtr, size_t dataSize)
{
	type = shaderType;

	HRESULT hr = D3DCreateBlob(dataSize, &shaderBlob);
	if (FAILED(hr))
	{
		throw std::runtime_error("Failed to create shader blob!");
	}
	std::memcpy(shaderBlob->GetBufferPointer(), dataPtr, dataSize);

	switch (type)
	{
	case ShaderType::VERTEX_SHADER:
		hr = device->CreateVertexShader(dataPtr, dataSize, nullptr, &shader.vertex);
		break;
	case ShaderType::HULL_SHADER:
		hr = device->CreateHullShader(dataPtr, dataSize, nullptr, &shader.hull);
		break;
	case ShaderType::DOMAIN_SHADER:
		hr = device->CreateDomainShader(dataPtr, dataSize, nullptr, &shader.domain);
		break;
	case ShaderType::GEOMETRY_SHADER:
		hr = device->CreateGeometryShader(dataPtr, dataSize, nullptr, &shader.geometry);
		break;
	case ShaderType::PIXEL_SHADER:
		hr = device->CreatePixelShader(dataPtr, dataSize, nullptr, &shader.pixel);
		break;
	case ShaderType::COMPUTE_SHADER:
		hr = device->CreateComputeShader(dataPtr, dataSize, nullptr, &shader.compute);
		break;
	}

	if (FAILED(hr))
	{
		throw std::runtime_error("Failed to create shader!");
	}
}

void ShaderD3D11::Initialize(ID3D11Device* device, ShaderType shaderType, const char* csoPath)
{
	std::ifstream reader(csoPath, std::ios::binary | std::ios::ate);
	if (!reader.is_open())
	{
		throw std::runtime_error(std::string("Could not open shader file: ") + csoPath);
	}

	std::streamsize fileSize = reader.tellg();
	reader.seekg(0, std::ios::beg);

	std::vector<char> shaderData(static_cast<size_t>(fileSize));
	reader.read(shaderData.data(), fileSize);

	Initialize(device, shaderType, shaderData.data(), shaderData.size());
}

const void* ShaderD3D11::GetShaderByteData() const
{
	return shaderBlob->GetBufferPointer();
}

size_t ShaderD3D11::GetShaderByteSize() const
{
	return shaderBlob->GetBufferSize();
}

void ShaderD3D11::BindShader(ID3D11DeviceContext* context) const
{
	switch (type)
	{
	case ShaderType::VERTEX_SHADER:
		context->VSSetShader(shader.vertex, nullptr, 0);
		break;
	case ShaderType::HULL_SHADER:
		context->HSSetShader(shader.hull, nullptr, 0);
		break;
	case ShaderType::DOMAIN_SHADER:
		context->DSSetShader(shader.domain, nullptr, 0);
		break;
	case ShaderType::GEOMETRY_SHADER:
		context->GSSetShader(shader.geometry, nullptr, 0);
		break;
	case ShaderType::PIXEL_SHADER:
		context->PSSetShader(shader.pixel, nullptr, 0);
		break;
	case ShaderType::COMPUTE_SHADER:
		context->CSSetShader(shader.compute, nullptr, 0);
		break;
	}
}