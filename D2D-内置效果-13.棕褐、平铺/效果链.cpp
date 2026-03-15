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
	ID2D1Effect* _d2dEffectSepia, * _d2dEffectTile;
	_d2dDeviceContext->CreateEffect(CLSID_D2D1Sepia, &_d2dEffectSepia);//复古色调
	_d2dDeviceContext->CreateEffect(CLSID_D2D1Tile, &_d2dEffectTile);//平铺特效
	//效果链
	ID2D1Image* _imageOutput;
	_d2dEffectSepia->SetInput(0, _d2dBitmap);
	_d2dEffectTile->SetInputEffect(0, _d2dEffectSepia);
	_d2dEffectTile->SetValue(D2D1_TILE_PROP_RECT, D2D1_VECTOR_4F{ 60,85,300,250 });
	//主循环
	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		POINT pointMouse;
		GetCursorPos(&pointMouse);
		_d2dEffectSepia->SetValue(D2D1_SEPIA_PROP_INTENSITY, float(pointMouse.x / 1919.));//范围[0,1]，默认0.5

		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->DrawImage(_d2dEffectSepia);
		_d2dDeviceContext->EndDraw();
		_dxgiSwapChain->Present(1, 0);
	}
}