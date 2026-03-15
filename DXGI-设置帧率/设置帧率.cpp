#include<d3d11.h>
#pragma comment(lib,"d3d11.lib")
#include<dxgi1_3.h>
#include<iostream>

using namespace std;

int main() {
	WNDCLASSW wndCls{};
	wndCls.lpszClassName = L"MyWindow";
	wndCls.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {return DefWindowProc(hwnd, msg, wp, lp); };
	RegisterClassW(&wndCls);
	HWND hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 800 + 16, 600 + 39, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	DXGI_SWAP_CHAIN_DESC swapChainDesc = { {0,0,{},DXGI_FORMAT_R8G8B8A8_UNORM},{1},
		DXGI_USAGE_RENDER_TARGET_OUTPUT,1,hwnd,TRUE };
	ID3D11Device* _d3d11Device; IDXGISwapChain2* _dxgiSwapChain; ID3D11DeviceContext* _d3d11DeviceContext;
	D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, nullptr, 0,
		D3D11_SDK_VERSION, &swapChainDesc, (IDXGISwapChain**)&_dxgiSwapChain, &_d3d11Device, nullptr, &_d3d11DeviceContext);

	ID3D11Texture2D* _d3d11Texture;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_d3d11Texture));
	ID3D11RenderTargetView* _renderTargetView;
	_d3d11Device->CreateRenderTargetView(_d3d11Texture, nullptr, &_renderTargetView);
	_d3d11DeviceContext->OMSetRenderTargets(1, &_renderTargetView, nullptr);

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		float color[4]{ 1,0,0,1 };
		_d3d11DeviceContext->ClearRenderTargetView(_renderTargetView, color);
		_dxgiSwapChain->Present(1, 0);
	}
}