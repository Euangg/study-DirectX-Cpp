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
	ID2D1Effect* _d2dEffectEmboss, * _d2dEffectCrop;
	_d2dDeviceContext->CreateEffect(CLSID_D2D1Emboss, &_d2dEffectEmboss);//浮雕
	_d2dDeviceContext->CreateEffect(CLSID_D2D1Crop, &_d2dEffectCrop);//剪裁
	//效果链
	_d2dEffectEmboss->SetInput(0, _d2dBitmap);
	_d2dEffectCrop->SetInputEffect(0, _d2dEffectEmboss);
	_d2dEffectCrop->SetValue(D2D1_CROP_PROP_RECT, D2D1_VECTOR_4F{ 440, 465, 1120, 945 });
	
	//主循环
	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		POINT pointMouse;
		GetCursorPos(&pointMouse);
		POINT vector{ pointMouse.x - 1920 / 2,pointMouse.y - 1080 / 2 };
		float vectorLength = sqrt(vector.x * vector.x + vector.y * vector.y);
		float vectorAngle = (atan2(vector.y, vector.x) + 3.141592653) * 180 / 3.141592653;
		_d2dEffectEmboss->SetValue(D2D1_EMBOSS_PROP_HEIGHT, 10 *vectorLength/540);//范围[0,10]，默认1
		_d2dEffectEmboss->SetValue(D2D1_EMBOSS_PROP_DIRECTION, vectorAngle);//范围[0,360]，默认0

		float v1, v2;
		_d2dEffectEmboss->GetValue(D2D1_EMBOSS_PROP_HEIGHT, &v1);
		_d2dEffectEmboss->GetValue(D2D1_EMBOSS_PROP_DIRECTION, &v2);
		cout << v1 << "," << v2 << endl;

		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->DrawImage(_d2dEffectCrop, { -440,-465 });
		_d2dDeviceContext->EndDraw();
		_dxgiSwapChain->Present(1, 0);
	}
}