#include "VertexBufferD3D11.h"

#include <stdexcept>

VertexBufferD3D11::VertexBufferD3D11(ID3D11Device* device, UINT sizeOfVertex, UINT nrOfVerticesInBuffer, void* vertexData)
{
	Initialize(device, sizeOfVertex, nrOfVerticesInBuffer, vertexData);
}

VertexBufferD3D11::~VertexBufferD3D11()
{
	if (buffer != nullptr)
	{
		buffer->Release();
	}
}

void VertexBufferD3D11::Initialize(ID3D11Device* device, UINT sizeOfVertex,
	UINT nrOfVerticesInBuffer, void* vertexData)
{
	vertexSize = sizeOfVertex;
	nrOfVertices = nrOfVerticesInBuffer;

	D3D11_BUFFER_DESC bufferDesc = {};
	bufferDesc.ByteWidth = vertexSize * nrOfVertices;
	bufferDesc.Usage = D3D11_USAGE_IMMUTABLE;
	bufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

	D3D11_SUBRESOURCE_DATA data = {};
	data.pSysMem = vertexData;

	HRESULT hr = device->CreateBuffer(&bufferDesc, &data, &buffer);
	if (FAILED(hr))
	{
		throw std::runtime_error("Failed to create vertex buffer!");
	}
}

UINT VertexBufferD3D11::GetNrOfVertices() const
{
	return nrOfVertices;
}

UINT VertexBufferD3D11::GetVertexSize() const
{
	return vertexSize;
}

ID3D11Buffer* VertexBufferD3D11::GetBuffer() const
{
	return buffer;
}