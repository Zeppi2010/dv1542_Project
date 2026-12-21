#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>

#include <Windows.h>
#include <d3d11.h>

#include "WindowHelper.h"
#include "D3D11Helper.h"
#include "CameraD3D11.h"

#include <chrono>
#include <exception>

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

			float clearColour[4] = { 0.1f, 0.2f, 0.4f, 1.0f };
			immediateContext->ClearRenderTargetView(rtv, clearColour);
			immediateContext->ClearDepthStencilView(dsView, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

			swapChain->Present(0, 0);
		}
	}
	catch (const std::exception& e)
	{
		std::string message = std::string("Exception: ") + e.what() + "\n";
		OutputDebugStringA(message.c_str());
	}


	dsView->Release();
	dsTexture->Release();
	rtv->Release();
	swapChain->Release();
	immediateContext->Release();
	device->Release();

	return 0;
}
