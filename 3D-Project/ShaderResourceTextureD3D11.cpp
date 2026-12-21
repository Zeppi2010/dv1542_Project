#include "ShaderResourceTextureD3D11.h"

#include <stdexcept>
#include <string>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

ShaderResourceTextureD3D11::ShaderResourceTextureD3D11(ID3D11Device* device, UINT width, UINT height, void* textureData)
{
	Initialize(device, width, height, textureData);
}

ShaderResourceTextureD3D11::ShaderResourceTextureD3D11(ID3D11Device* device, const char* pathToTextureFile)
{
	Initialize(device, pathToTextureFile);
}

ShaderResourceTextureD3D11::~ShaderResourceTextureD3D11()
{
	if (srv != nullptr)
	{
		srv->Release();
	}
	if (texture != nullptr)
	{
		texture->Release();
	}
}

void ShaderResourceTextureD3D11::Initialize(ID3D11Device* device, UINT width, UINT height, void* textureData)
{
	D3D11_TEXTURE2D_DESC textureDesc = {};
	textureDesc.Width = width;
	textureDesc.Height = height;
	textureDesc.MipLevels = 1;
	textureDesc.ArraySize = 1;
	textureDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	textureDesc.SampleDesc.Count = 1;
	textureDesc.SampleDesc.Quality = 0;
	textureDesc.Usage = D3D11_USAGE_IMMUTABLE;
	textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

	D3D11_SUBRESOURCE_DATA data = {};
	data.pSysMem = textureData;
	data.SysMemPitch = width * 4;

	HRESULT hr = device->CreateTexture2D(&textureDesc, &data, &texture);
	if (FAILED(hr))
	{
		throw std::runtime_error("Failed to create texture!");
	}

	hr = device->CreateShaderResourceView(texture, nullptr, &srv);
	if (FAILED(hr))
	{
		throw std::runtime_error("Failed to create shader resource view!");
	}
}

void ShaderResourceTextureD3D11::Initialize(ID3D11Device* device, const char* pathToTextureFile)
{
	int width = 0;
	int height = 0;
	int channels = 0;
	unsigned char* imageData = stbi_load(pathToTextureFile, &width, &height, &channels, 4);
	if (imageData == nullptr)
	{
		throw std::runtime_error(std::string("Failed to load texture file: ") + pathToTextureFile);
	}

	try
	{
		Initialize(device, static_cast<UINT>(width), static_cast<UINT>(height), imageData);
	}
	catch (...)
	{
		stbi_image_free(imageData);
		throw;
	}

	stbi_image_free(imageData);
}

ID3D11ShaderResourceView* ShaderResourceTextureD3D11::GetSRV() const
{
	return srv;
}