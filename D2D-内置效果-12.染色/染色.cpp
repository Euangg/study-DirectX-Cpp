#include<d2d1_1.h>
#pragma comment(lib,"d2d1.lib")
#pragma comment(lib,"d3d10_1.lib")
#include<d2d1effects_2.h>
#pragma comment(lib,"dxguid.lib")
#include<wincodec.h>
#pragma comment(lib,"windowscodecs.lib")
#include<iostream>
using namespace std;

int main() {
	WNDCLASSW wndCls{ {}, [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {return DefWindowProc(hwnd, msg, wp, lp); } };
	wndCls.lpszClassName = L"MyWindow";
	RegisterClassW(&wndCls);
	HWND hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 360 + 16, 450 + 39, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	ID3D10Device1* _d3dDevice;
	IDXGISwapChain* _dxgiSwapChain;
	DXGI_SWAP_CHAIN_DESC scd{ {0,0,{},DXGI_FORMAT_B8G8R8A8_UNORM},{1},DXGI_USAGE_RENDER_TARGET_OUTPUT,1,hwnd,true };
	D3D10CreateDeviceAndSwapChain1(nullptr, D3D10_DRIVER_TYPE_HARDWARE, nullptr, D3D10_CREATE_DEVICE_BGRA_SUPPORT,
		D3D10_FEATURE_LEVEL_10_1, D3D10_1_SDK_VERSION, &scd, &_dxgiSwapChain, &_d3dDevice);
	IDXGISurface* _dxgiSurface;
	ID2D1DeviceContext* _d2dDeviceContext;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_dxgiSurface));
	D2D1CreateDeviceContext(_dxgiSurface, D2D1_CREATION_PROPERTIES(), &_d2dDeviceContext);//直接渲染DXGISurface

	IWICImagingFactory* _wicImagingFactory;
	IWICBitmapDecoder* _wicBitmapDecoder;
	IWICBitmapFrameDecode* _wicBitmapFrameDecode;
	ID2D1Bitmap* _d2dBitmap;
	CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&_wicImagingFactory));
	_wicImagingFactory->CreateDecoderFromFilename(L"test.bmp", 0, GENERIC_READ, WICDecodeOptions(0), &_wicBitmapDecoder);
	_wicBitmapDecoder->GetFrame(0, &_wicBitmapFrameDecode);//bmp文件可以到此为止，png还需进一步创建IWICFormatConverter
	_d2dDeviceContext->CreateBitmapFromWicBitmap(_wicBitmapFrameDecode, &_d2dBitmap);

	ID2D1Effect* _d2dEffect;
	_d2dDeviceContext->CreateEffect(CLSID_D2D1Tint, &_d2dEffect);
	_d2dEffect->SetInput(0, _d2dBitmap);

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		if (GetAsyncKeyState('Q'))_d2dEffect->SetValue(D2D1_TINT_PROP_COLOR,
			D2D1::Vector4F(float(rand()) / RAND_MAX, float(rand()) / RAND_MAX, float(rand()) / RAND_MAX, 1));//每个值范围[0,1] ,默认1,1,1,1
	
		if (GetAsyncKeyState('A'))_d2dEffect->SetValue(D2D1_TINT_PROP_CLAMP_OUTPUT, TRUE);
		if (GetAsyncKeyState('S'))_d2dEffect->SetValue(D2D1_TINT_PROP_CLAMP_OUTPUT, FALSE);

		BOOL v;
		_d2dEffect->GetValue(D2D1_TINT_PROP_CLAMP_OUTPUT, &v);
		cout <<v<< endl;

		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->Clear(D2D1::ColorF(D2D1::ColorF::White));
		_d2dDeviceContext->DrawImage(_d2dEffect);
		_d2dDeviceContext->EndDraw();
		_dxgiSwapChain->Present(1, 0);
	}
}