#include "ConstantBufferD3D11.h"

#include <cstring>
#include <stdexcept>

ConstantBufferD3D11::ConstantBufferD3D11(ID3D11Device* device, size_t byteSize, void* initialData)
{
	Initialize(device, byteSize, initialData);
}

ConstantBufferD3D11::~ConstantBufferD3D11()
{
	if (buffer != nullptr)
	{
		buffer->Release();
	}
}

ConstantBufferD3D11::ConstantBufferD3D11(ConstantBufferD3D11&& other) noexcept
{
	buffer = other.buffer;
	bufferSize = other.bufferSize;

	other.buffer = nullptr;
	other.bufferSize = 0;
}

ConstantBufferD3D11& ConstantBufferD3D11::operator=(ConstantBufferD3D11&& other) noexcept
{
	if (this != &other)
	{
		if (buffer != nullptr)
		{
			buffer->Release();
		}

		buffer = other.buffer;
		bufferSize = other.bufferSize;

		other.buffer = nullptr;
		other.bufferSize = 0;
	}

	return *this;
}

void ConstantBufferD3D11::Initialize(ID3D11Device* device, size_t byteSize, void* initialData)
{
	if (byteSize % 16 != 0)
	{
		throw std::runtime_error("Constant buffer size must be a multiple of 16 bytes!");
	}

	bufferSize = byteSize;

	D3D11_BUFFER_DESC bufferDesc = {};
	bufferDesc.ByteWidth = static_cast<UINT>(bufferSize);
	bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	HRESULT hr;
	if (initialData != nullptr)
	{
		D3D11_SUBRESOURCE_DATA data = {};
		data.pSysMem = initialData;
		hr = device->CreateBuffer(&bufferDesc, &data, &buffer);
	}
	else
	{
		hr = device->CreateBuffer(&bufferDesc, nullptr, &buffer);
	}

	if (FAILED(hr))
	{
		throw std::runtime_error("Failed to create constant buffer!");
	}
}

size_t ConstantBufferD3D11::GetSize() const
{
	return bufferSize;
}

ID3D11Buffer* ConstantBufferD3D11::GetBuffer() const
{
	return buffer;
}

void ConstantBufferD3D11::UpdateBuffer(ID3D11DeviceContext* context, void* data)
{
	D3D11_MAPPED_SUBRESOURCE mappedResource = {};
	HRESULT hr = context->Map(buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	if (FAILED(hr))
	{
		throw std::runtime_error("Failed to map constant buffer!");
	}

	std::memcpy(mappedResource.pData, data, bufferSize);
	context->Unmap(buffer, 0);
}