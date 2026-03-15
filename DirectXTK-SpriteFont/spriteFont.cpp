#include<SpriteFont.h>
#pragma comment(lib,"d3d11.lib")

int main() {
	WNDCLASSW wndCls{};
	wndCls.lpszClassName = L"MyWindow";
	wndCls.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {return DefWindowProc(hwnd, msg, wp, lp); };
	RegisterClassW(&wndCls);
	HWND hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 800 + 16, 600 + 39, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	IDXGISwapChain* _dxgiSwapChain;
	ID3D11Device* _d3d11Device;
	ID3D11DeviceContext* _d3d11DeviceContext;
	DXGI_SWAP_CHAIN_DESC swapChainDesc = { {0,0,{},DXGI_FORMAT_R8G8B8A8_UNORM},{1},DXGI_USAGE_RENDER_TARGET_OUTPUT,1,hwnd,true };
	D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, nullptr, 0,
		D3D11_SDK_VERSION, &swapChainDesc, &_dxgiSwapChain, &_d3d11Device, nullptr, &_d3d11DeviceContext);

	D3D11_VIEWPORT viewPort{ 0,0,800,600,0,1 };
	_d3d11DeviceContext->RSSetViewports(1, &viewPort);

	ID3D11Texture2D* _d3d11Texture;
	ID3D11RenderTargetView* _renderTargetView;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_d3d11Texture));
	_d3d11Device->CreateRenderTargetView(_d3d11Texture, nullptr, &_renderTargetView);
	_d3d11DeviceContext->OMSetRenderTargets(1, &_renderTargetView, nullptr);

	DirectX::SpriteBatch spriteBatch(_d3d11DeviceContext);
	DirectX::SpriteFont spriteFont(_d3d11Device, L"myfile.spritefont");
	
	while (1) {
		MSG msg{};
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		_d3d11DeviceContext->ClearRenderTargetView(_renderTargetView, DirectX::Colors::BlueViolet);
		spriteBatch.Begin();
		spriteFont.DrawString(&spriteBatch, L"Hello World!!", DirectX::FXMVECTOR{ 70,70 }, DirectX::Colors::Green, 0,
			DirectX::FXMVECTOR{ 0,0 }, 2);
		spriteBatch.End();

		_dxgiSwapChain->Present(0, 0);
	}
}