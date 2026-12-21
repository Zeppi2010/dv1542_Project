#include "CameraD3D11.h"

using namespace DirectX;

namespace
{
	struct CameraBufferData
	{
		XMFLOAT4X4 viewProjection;
		XMFLOAT3 position;
		float padding;
	};
}

CameraD3D11::CameraD3D11(ID3D11Device* device, const ProjectionInfo& projectionInfo,
	const XMFLOAT3& initialPosition)
{
	Initialize(device, projectionInfo, initialPosition);
}

void CameraD3D11::Initialize(ID3D11Device* device, const ProjectionInfo& projectionInfo,
	const XMFLOAT3& initialPosition)
{
	projInfo = projectionInfo;
	position = initialPosition;

	cameraBuffer.Initialize(device, sizeof(CameraBufferData));
}

void CameraD3D11::MoveInDirection(float amount, const XMFLOAT3& direction)
{
	XMVECTOR positionVector = XMLoadFloat3(&position);
	XMVECTOR directionVector = XMLoadFloat3(&direction);

	positionVector = XMVectorAdd(positionVector, XMVectorScale(directionVector, amount));

	XMStoreFloat3(&position, positionVector);
}

void CameraD3D11::RotateAroundAxis(float amount, const XMFLOAT3& axis)
{
	XMVECTOR axisVector = XMLoadFloat3(&axis);
	XMMATRIX rotation = XMMatrixRotationAxis(axisVector, amount);

	XMVECTOR forwardVector = XMVector3TransformNormal(XMLoadFloat3(&forward), rotation);
	XMVECTOR upVector = XMVector3TransformNormal(XMLoadFloat3(&up), rotation);

	forwardVector = XMVector3Normalize(forwardVector);
	XMVECTOR rightVector = XMVector3Normalize(XMVector3Cross(upVector, forwardVector));
	upVector = XMVector3Cross(forwardVector, rightVector);

	XMStoreFloat3(&forward, forwardVector);
	XMStoreFloat3(&right, rightVector);
	XMStoreFloat3(&up, upVector);
}

void CameraD3D11::MoveForward(float amount)
{
	MoveInDirection(amount, forward);
}

void CameraD3D11::MoveRight(float amount)
{
	MoveInDirection(amount, right);
}

void CameraD3D11::MoveUp(float amount)
{
	MoveInDirection(amount, XMFLOAT3(0.0f, 1.0f, 0.0f));
}

void CameraD3D11::RotateForward(float amount)
{
	RotateAroundAxis(amount, forward);
}

void CameraD3D11::RotateRight(float amount)
{
	RotateAroundAxis(amount, right);
}

void CameraD3D11::RotateUp(float amount)
{
	RotateAroundAxis(amount, XMFLOAT3(0.0f, 1.0f, 0.0f));
}

const XMFLOAT3& CameraD3D11::GetPosition() const
{
	return position;
}

const XMFLOAT3& CameraD3D11::GetForward() const
{
	return forward;
}

const XMFLOAT3& CameraD3D11::GetRight() const
{
	return right;
}

const XMFLOAT3& CameraD3D11::GetUp() const
{
	return up;
}

XMFLOAT4X4 CameraD3D11::GetViewProjectionMatrix() const
{
	XMVECTOR positionVector = XMLoadFloat3(&position);
	XMVECTOR forwardVector = XMLoadFloat3(&forward);
	XMVECTOR upVector = XMLoadFloat3(&up);

	XMMATRIX view = XMMatrixLookToLH(positionVector, forwardVector, upVector);
	XMMATRIX projection = XMMatrixPerspectiveFovLH(projInfo.fovAngleY, projInfo.aspectRatio,
		projInfo.nearZ, projInfo.farZ);

	XMFLOAT4X4 viewProjection;
	XMStoreFloat4x4(&viewProjection, view * projection);
	return viewProjection;
}

void CameraD3D11::UpdateInternalConstantBuffer(ID3D11DeviceContext* context)
{
	XMFLOAT4X4 viewProjection = GetViewProjectionMatrix();

	CameraBufferData data = {};
	XMStoreFloat4x4(&data.viewProjection, XMMatrixTranspose(XMLoadFloat4x4(&viewProjection)));
	data.position = position;

	cameraBuffer.UpdateBuffer(context, &data);
}

ID3D11Buffer* CameraD3D11::GetConstantBuffer() const
{
	return cameraBuffer.GetBuffer();
}