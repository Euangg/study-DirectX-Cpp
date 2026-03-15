#include<d2d1_1.h>
#pragma comment(lib,"d2d1.lib")
#pragma comment(lib,"d3d10_1.lib")
#include<d2d1effects_2.h>
#pragma comment(lib,"dxguid.lib")
#include<wincodec.h>
#pragma comment(lib,"windowscodecs.lib")

int main() {
	WNDCLASSW wndCls{ {}, [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {return DefWindowProc(hwnd, msg, wp, lp); } };
	wndCls.lpszClassName = L"MyWindow";
	RegisterClassW(&wndCls);
	HWND hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 1000 + 16, 600 + 39, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);
	//DirectX
	ID3D10Device1* _d3dDevice;
	IDXGISwapChain* _dxgiSwapChain;
	DXGI_SWAP_CHAIN_DESC scd{ {0,0,{},DXGI_FORMAT_B8G8R8A8_UNORM},{1},DXGI_USAGE_RENDER_TARGET_OUTPUT,1,hwnd,true };
	D3D10CreateDeviceAndSwapChain1(nullptr, D3D10_DRIVER_TYPE_HARDWARE, nullptr, D3D10_CREATE_DEVICE_BGRA_SUPPORT,
		D3D10_FEATURE_LEVEL_10_1, D3D10_1_SDK_VERSION, &scd, &_dxgiSwapChain, &_d3dDevice);
	IDXGISurface* _dxgiSurface;
	ID2D1DeviceContext* _d2dDeviceContext;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_dxgiSurface));
	D2D1CreateDeviceContext(_dxgiSurface, D2D1_CREATION_PROPERTIES(), &_d2dDeviceContext);//与DXGISurface已绑定
	//WIC
	IWICImagingFactory* _wicImagingFactory;
	IWICBitmapDecoder* _wicBitmapDecoder;
	IWICBitmapFrameDecode* _wicBitmapFrameDecode;
	ID2D1Bitmap* _d2dBitmap;
	CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&_wicImagingFactory));
	_wicImagingFactory->CreateDecoderFromFilename(L"test.bmp", 0, GENERIC_READ, WICDecodeOptions(0), &_wicBitmapDecoder);
	_wicBitmapDecoder->GetFrame(0, &_wicBitmapFrameDecode);//32位bmp，接下来直接CreateBitmapFromWicBitmap
	_d2dDeviceContext->CreateBitmapFromWicBitmap(_wicBitmapFrameDecode, &_d2dBitmap);
	//D2D内置特效
	ID2D1Effect* _d2dEffectSharpen, * _d2dEffectScale;
	_d2dDeviceContext->CreateEffect(CLSID_D2D1Sharpen, &_d2dEffectSharpen);//锐化
	_d2dDeviceContext->CreateEffect(CLSID_D2D1Scale, &_d2dEffectScale);//缩放
	//效果链
	_d2dEffectSharpen->SetInput(0, _d2dBitmap);
	_d2dEffectScale->SetInputEffect(0, _d2dEffectSharpen);
	_d2dEffectScale->SetValue(D2D1_SCALE_PROP_SCALE, D2D1_VECTOR_2F{ 2, 3 });//缩放倍率
	_d2dEffectScale->SetValue(D2D1_SCALE_PROP_CENTER_POINT, D2D1_VECTOR_2F{ 780, 660 });//缩放中心点

	//主循环
	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		POINT pointMouse;
		GetCursorPos(&pointMouse);
		_d2dEffectSharpen->SetValue(D2D1_SHARPEN_PROP_SHARPNESS, 10 * float(pointMouse.x / 1919.));//范围[0,10]，默认0

		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->DrawImage(_d2dEffectScale);
		_d2dDeviceContext->EndDraw();
		_dxgiSwapChain->Present(1, 0);
	}
}