#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>

#include <Windows.h>
#include <d3d11.h>

#include "WindowHelper.h"
#include "D3D11Helper.h"
#include "CameraD3D11.h"
#include "ConstantBufferD3D11.h"
#include "InputLayoutD3D11.h"
#include "MeshD3D11.h"
#include "OBJParserD3D11.h"
#include "SamplerD3D11.h"
#include "ShaderD3D11.h"

#include <DirectXMath.h>

#include <chrono>
#include <exception>
#include <string>

struct WorldBufferData
{
	DirectX::XMFLOAT4X4 world;
	DirectX::XMFLOAT4X4 worldInverseTranspose;
};

struct MaterialBufferData
{
	float shininess;
	float padding[3];
};

void HandleCameraInput(CameraD3D11& camera, float deltaTime)
{
	const float moveSpeed = 5.0f;        // Units per second
	const float rotationSpeed = 1.5f;    // Radians per second

	float moveAmount = moveSpeed * deltaTime;
	float rotationAmount = rotationSpeed * deltaTime;

	if (GetAsyncKeyState('W') & 0x8000) camera.MoveForward(moveAmount);
	if (GetAsyncKeyState('S') & 0x8000) camera.MoveForward(-moveAmount);
	if (GetAsyncKeyState('D') & 0x8000) camera.MoveRight(moveAmount);
	if (GetAsyncKeyState('A') & 0x8000) camera.MoveRight(-moveAmount);
	if (GetAsyncKeyState(VK_SPACE) & 0x8000) camera.MoveUp(moveAmount);
	if (GetAsyncKeyState(VK_CONTROL) & 0x8000) camera.MoveUp(-moveAmount);

	if (GetAsyncKeyState(VK_RIGHT) & 0x8000) camera.RotateUp(rotationAmount);
	if (GetAsyncKeyState(VK_LEFT) & 0x8000) camera.RotateUp(-rotationAmount);
	if (GetAsyncKeyState(VK_DOWN) & 0x8000) camera.RotateRight(rotationAmount);
	if (GetAsyncKeyState(VK_UP) & 0x8000) camera.RotateRight(-rotationAmount);
}

void DrawMesh(ID3D11DeviceContext* context, const MeshD3D11& mesh, ConstantBufferD3D11& materialBuffer)
{
	mesh.BindMeshBuffers(context);

	for (size_t i = 0; i < mesh.GetNrOfSubMeshes(); ++i)
	{
		MaterialBufferData materialData = {};
		materialData.shininess = mesh.GetShininess(i);
		materialBuffer.UpdateBuffer(context, &materialData);

		ID3D11ShaderResourceView* textures[3] =
		{
			mesh.GetAmbientSRV(i),
			mesh.GetDiffuseSRV(i),
			mesh.GetSpecularSRV(i)
		};
		context->PSSetShaderResources(0, 3, textures);

		mesh.PerformSubMeshDrawCall(context, i);
	}
}

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
	_In_opt_ HINSTANCE hPrevInstance,
	_In_ LPWSTR lpCmdLine,
	_In_ int nCmdShow)
{
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

	const UINT WIDTH = 1280;
	const UINT HEIGHT = 720;

	HWND window = nullptr;
	if (!SetupWindow(hInstance, WIDTH, HEIGHT, nCmdShow, window))
	{
		OutputDebugStringA("Failed to set up window!\n");
		return -1;
	}

	ID3D11Device* device = nullptr;
	ID3D11DeviceContext* immediateContext = nullptr;
	IDXGISwapChain* swapChain = nullptr;
	ID3D11RenderTargetView* rtv = nullptr;
	ID3D11Texture2D* dsTexture = nullptr;
	ID3D11DepthStencilView* dsView = nullptr;
	D3D11_VIEWPORT viewport = {};

	if (!SetupD3D11(WIDTH, HEIGHT, window, device, immediateContext, swapChain,
		rtv, dsTexture, dsView, viewport))
	{
		OutputDebugStringA("Failed to set up D3D11!\n");
		return -1;
	}

	try
	{
		ProjectionInfo projectionInfo;
		projectionInfo.fovAngleY = DirectX::XM_PIDIV4;
		projectionInfo.aspectRatio = static_cast<float>(WIDTH) / static_cast<float>(HEIGHT);
		projectionInfo.nearZ = 0.1f;
		projectionInfo.farZ = 100.0f;

		CameraD3D11 camera(device, projectionInfo, DirectX::XMFLOAT3(0.0f, 0.0f, -5.0f));

		OBJParserD3D11 parser;
		parser.SetBaseDirectory("Assets/");
		MeshD3D11* cubeMesh = parser.LoadMesh(device, "cube.obj");

		ShaderD3D11 vertexShader(device, ShaderType::VERTEX_SHADER, "VertexShader.cso");
		ShaderD3D11 pixelShader(device, ShaderType::PIXEL_SHADER, "PixelShader.cso");

		InputLayoutD3D11 inputLayout;
		inputLayout.AddInputElement("POSITION", DXGI_FORMAT_R32G32B32_FLOAT);
		inputLayout.AddInputElement("UV", DXGI_FORMAT_R32G32_FLOAT);
		inputLayout.AddInputElement("NORMAL", DXGI_FORMAT_R32G32B32_FLOAT);
		inputLayout.FinalizeInputLayout(device, vertexShader.GetShaderByteData(), vertexShader.GetShaderByteSize());

		SamplerD3D11 sampler(device, D3D11_TEXTURE_ADDRESS_WRAP);

		ConstantBufferD3D11 worldBuffer(device, sizeof(WorldBufferData));
		ConstantBufferD3D11 materialBuffer(device, sizeof(MaterialBufferData));

		float cubeRotation = 0.0f;

		auto previousTime = std::chrono::steady_clock::now();

		bool running = true;
		while (running)
		{
			MSG msg = {};
			while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
			{
				if (msg.message == WM_QUIT)
				{
					running = false;
				}
				TranslateMessage(&msg);
				DispatchMessage(&msg);
			}

			if (GetKeyState(VK_ESCAPE) & 0x8000)
			{
				running = false;
			}

			if (!running)
			{
				break;
			}

			auto currentTime = std::chrono::steady_clock::now();
			float deltaTime = std::chrono::duration<float>(currentTime - previousTime).count();
			previousTime = currentTime;

			HandleCameraInput(camera, deltaTime);
			camera.UpdateInternalConstantBuffer(immediateContext);

			cubeRotation += 0.5f * deltaTime;

			DirectX::XMMATRIX world = DirectX::XMMatrixRotationY(cubeRotation) * DirectX::XMMatrixRotationX(-0.5f);
			DirectX::XMMATRIX worldInverseTranspose = DirectX::XMMatrixTranspose(DirectX::XMMatrixInverse(nullptr, world));

			WorldBufferData worldData = {};
			DirectX::XMStoreFloat4x4(&worldData.world, DirectX::XMMatrixTranspose(world));
			DirectX::XMStoreFloat4x4(&worldData.worldInverseTranspose, DirectX::XMMatrixTranspose(worldInverseTranspose));
			worldBuffer.UpdateBuffer(immediateContext, &worldData);

			float clearColour[4] = { 0.1f, 0.2f, 0.4f, 1.0f };
			immediateContext->ClearRenderTargetView(rtv, clearColour);
			immediateContext->ClearDepthStencilView(dsView, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

			immediateContext->OMSetRenderTargets(1, &rtv, dsView);
			immediateContext->RSSetViewports(1, &viewport);

			immediateContext->IASetInputLayout(inputLayout.GetInputLayout());
			immediateContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

			vertexShader.BindShader(immediateContext);
			pixelShader.BindShader(immediateContext);

			ID3D11Buffer* vertexShaderBuffers[2] = { worldBuffer.GetBuffer(), camera.GetConstantBuffer() };
			immediateContext->VSSetConstantBuffers(0, 2, vertexShaderBuffers);

			ID3D11Buffer* pixelShaderBuffers[2] = { camera.GetConstantBuffer(), materialBuffer.GetBuffer() };
			immediateContext->PSSetConstantBuffers(1, 2, pixelShaderBuffers);

			ID3D11SamplerState* samplerState = sampler.GetSamplerState();
			immediateContext->PSSetSamplers(0, 1, &samplerState);

			DrawMesh(immediateContext, *cubeMesh, materialBuffer);

			swapChain->Present(0, 0);
		}
	}
	catch (const std::exception& e)
	{
		std::string message = std::string("Exception: ") + e.what() + "\n";
		OutputDebugStringA(message.c_str());
	}

	immediateContext->ClearState();
	immediateContext->Flush();

	dsView->Release();
	dsTexture->Release();
	rtv->Release();
	swapChain->Release();
	immediateContext->Release();
#ifdef _DEBUG
	ID3D11Debug* debugInterface = nullptr;
	if (SUCCEEDED(device->QueryInterface(__uuidof(ID3D11Debug), reinterpret_cast<void**>(&debugInterface))))
	{
		debugInterface->ReportLiveDeviceObjects(D3D11_RLDO_DETAIL | D3D11_RLDO_IGNORE_INTERNAL);
		debugInterface->Release();
	}
#endif
	device->Release();

	return 0;
}
