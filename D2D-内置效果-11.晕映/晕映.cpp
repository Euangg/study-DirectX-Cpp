#include<d2d1_1.h>
#pragma comment(lib,"d2d1.lib")
#pragma comment(lib,"d3d10_1.lib")
#include<d2d1effects_2.h>
#pragma comment(lib,"dxguid.lib")

HWND hwnd;
IDXGISwapChain* _dxgiSwapChain;
ID2D1DeviceContext* _d2dDeviceContext;
void DirectXInit() {
	ID3D10Device1* _d3dDevice;
	IDXGISurface* _dxgiSurface;
	DXGI_SWAP_CHAIN_DESC scd{ {0,0,{},DXGI_FORMAT_B8G8R8A8_UNORM},{1},DXGI_USAGE_RENDER_TARGET_OUTPUT,1,hwnd,true };
	D3D10CreateDeviceAndSwapChain1(nullptr, D3D10_DRIVER_TYPE_HARDWARE, nullptr, D3D10_CREATE_DEVICE_BGRA_SUPPORT,
		D3D10_FEATURE_LEVEL_10_1, D3D10_1_SDK_VERSION, &scd, &_dxgiSwapChain, &_d3dDevice);
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_dxgiSurface));
	D2D1CreateDeviceContext(_dxgiSurface, D2D1_CREATION_PROPERTIES(), &_d2dDeviceContext);//可直接渲染DXGISurface
}

int main() {
	WNDCLASSW wndCls{ {}, [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {return DefWindowProc(hwnd, msg, wp, lp); } };
	wndCls.lpszClassName = L"MyWindow";
	RegisterClassW(&wndCls);
	hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 1000 + 16, 600 + 39, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	DirectXInit();

	ID2D1Bitmap* _d2dBitmap;
	_d2dDeviceContext->CreateBitmap({ 800,600 }, { DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED }, &_d2dBitmap);
	ID2D1Effect* _d2dEffect;
	_d2dDeviceContext->CreateEffect(CLSID_D2D1Vignette, &_d2dEffect);
	_d2dEffect->SetInput(0, _d2dBitmap);

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		POINT pointMouse;
		GetCursorPos(&pointMouse);
		_d2dEffect->SetValue(D2D1_VIGNETTE_PROP_TRANSITION_SIZE, float(pointMouse.x / 1919.));//范围[0,1]，默认0.1
		_d2dEffect->SetValue(D2D1_VIGNETTE_PROP_STRENGTH, float(pointMouse.y / 1079.));//范围[0,1]，默认0.5
		if (GetAsyncKeyState('Q'))_d2dEffect->SetValue(D2D1_VIGNETTE_PROP_COLOR,
			D2D1::Vector4F(float(rand()) / RAND_MAX, float(rand()) / RAND_MAX, float(rand()) / RAND_MAX, 1));//每个值范围[0,1] ,默认0,0,0,1

		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->Clear(D2D1::ColorF(D2D1::ColorF::White));
		_d2dDeviceContext->DrawImage(_d2dEffect);
		_d2dDeviceContext->EndDraw();
		_dxgiSwapChain->Present(1, 0);
	}
}