#include "MeshD3D11.h"

void MeshD3D11::Initialize(ID3D11Device* device, const MeshData& meshInfo)
{
	vertexBuffer.Initialize(device,
		static_cast<UINT>(meshInfo.vertexInfo.sizeOfVertex),
		static_cast<UINT>(meshInfo.vertexInfo.nrOfVerticesInBuffer),
		meshInfo.vertexInfo.vertexData);

	indexBuffer.Initialize(device,
		meshInfo.indexInfo.nrOfIndicesInBuffer,
		meshInfo.indexInfo.indexData);

	for (const MeshData::SubMeshInfo& info : meshInfo.subMeshInfo)
	{
		SubMeshD3D11 subMesh;
		subMesh.Initialize(info.startIndexValue, info.nrOfIndicesInSubMesh,
			info.ambientTextureSRV, info.diffuseTextureSRV,
			info.specularTextureSRV, info.shininess);
		subMeshes.push_back(subMesh);
	}
}

void MeshD3D11::BindMeshBuffers(ID3D11DeviceContext* context) const
{
	UINT stride = vertexBuffer.GetVertexSize();
	UINT offset = 0;
	ID3D11Buffer* buffer = vertexBuffer.GetBuffer();

	context->IASetVertexBuffers(0, 1, &buffer, &stride, &offset);
	context->IASetIndexBuffer(indexBuffer.GetBuffer(), DXGI_FORMAT_R32_UINT, 0);
}

void MeshD3D11::PerformSubMeshDrawCall(ID3D11DeviceContext* context, size_t subMeshIndex) const
{
	subMeshes[subMeshIndex].PerformDrawCall(context);
}

size_t MeshD3D11::GetNrOfSubMeshes() const
{
	return subMeshes.size();
}

ID3D11ShaderResourceView* MeshD3D11::GetAmbientSRV(size_t subMeshIndex) const
{
	return subMeshes[subMeshIndex].GetAmbientSRV();
}

ID3D11ShaderResourceView* MeshD3D11::GetDiffuseSRV(size_t subMeshIndex) const
{
	return subMeshes[subMeshIndex].GetDiffuseSRV();
}

ID3D11ShaderResourceView* MeshD3D11::GetSpecularSRV(size_t subMeshIndex) const
{
	return subMeshes[subMeshIndex].GetSpecularSRV();
}

float MeshD3D11::GetShininess(size_t subMeshIndex) const
{
	return subMeshes[subMeshIndex].GetShininess();
}