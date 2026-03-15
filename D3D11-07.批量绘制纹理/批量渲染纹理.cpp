#pragma comment(lib,"d3d11.lib")
#include<WICTextureLoader.h>
#include<SpriteBatch.h>
#include<CommonStates.h>

HWND hwnd;
ID3D11Device* _d3d11Device;
IDXGISwapChain* _dxgiSwapChain;
ID3D11DeviceContext* _d3d11DeviceContext;
ID3D11RenderTargetView* _renderTargetView;
void DirectXInit() {
	DXGI_SWAP_CHAIN_DESC swapChainDesc = { {0,0,{},DXGI_FORMAT_R8G8B8A8_UNORM},{1},DXGI_USAGE_RENDER_TARGET_OUTPUT,1,hwnd,true };
	D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, nullptr, 0,
		D3D11_SDK_VERSION, &swapChainDesc, &_dxgiSwapChain, &_d3d11Device, nullptr, &_d3d11DeviceContext);

	D3D11_VIEWPORT viewPort{ 0,0,800,600,0,1 };
	_d3d11DeviceContext->RSSetViewports(1, &viewPort);

	ID3D11Texture2D* _d3d11Texture;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_d3d11Texture));
	_d3d11Device->CreateRenderTargetView(_d3d11Texture, nullptr, &_renderTargetView);
	_d3d11DeviceContext->OMSetRenderTargets(1, &_renderTargetView, nullptr);
}

int main() {
	WNDCLASSW wndCls{};
	wndCls.lpszClassName = L"MyWindow";
	wndCls.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {return DefWindowProc(hwnd, msg, wp, lp); };
	RegisterClassW(&wndCls);
	hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 800 + 16, 600 + 39, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	DirectXInit();

	//加载图片为ShaderResourceView
	ID3D11ShaderResourceView* _srvBackground, * _srcCharacter;
	DirectX::CreateWICTextureFromFile(_d3d11Device, L"Background.png", nullptr, &_srvBackground);
	DirectX::CreateWICTextureFromFile(_d3d11Device, L"Character.png", nullptr, &_srcCharacter);
	RECT rtCharacter{ 12,117,43,161 };

	//创建SpriteBatch和CommonStates
	DirectX::SpriteBatch spriteBatch(_d3d11DeviceContext);
	DirectX::CommonStates commonStates(_d3d11Device);

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		_d3d11DeviceContext->ClearRenderTargetView(_renderTargetView, DirectX::Colors::BlueViolet);
		spriteBatch.Begin(
			DirectX::DX11::SpriteSortMode_Deferred,
			nullptr,
			commonStates.PointClamp()//最近邻采样，拉伸后保持像素感
		);
		spriteBatch.Draw(_srvBackground, RECT{ 0,0,800,500 }, DirectX::Colors::Red);
		spriteBatch.Draw(_srcCharacter, RECT{ 350,200,350 + 31 * 3,200 + 45 * 3 }, &rtCharacter);
		spriteBatch.End();

		_dxgiSwapChain->Present(0, 0);
	}
}