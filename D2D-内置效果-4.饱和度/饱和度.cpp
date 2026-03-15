#include<d2d1_1.h>//ID2D1Bitmap1、D2DFactory1、D2DDevice、ID2D1DeviceContext，其中包含<d3d10_1.h><dxgi.h>
#pragma comment(lib,"d2d1.lib")
#pragma comment(lib,"d3d10_1.lib")
#pragma comment(lib,"dxgi.lib")
#include<d2d1effects.h>//内置效果
#pragma comment(lib,"dxguid.lib")
#include<wincodec.h>
#pragma comment(lib,"windowscodecs.lib")

#include<iostream>
using namespace std;

HWND hwnd;
IWICImagingFactory* _wicImagingFactory;
ID2D1DeviceContext* _d2dDeviceContext;
IDXGISwapChain* _dxgiSwapChain;

void DirectXInit() {
	//创建D3dDevice，使用ID3D10Device1版本，原版获取的DxgiDevice无法通过ID2D1Factory1::CreateDevice创建D2dDevice
	ID3D10Device1* _d3dDevice;
	D3D10CreateDevice1(nullptr, D3D10_DRIVER_TYPE_HARDWARE, nullptr,
		D3D10_CREATE_DEVICE_BGRA_SUPPORT, D3D10_FEATURE_LEVEL_10_1, D3D10_1_SDK_VERSION, &_d3dDevice);

	//创建DxgiFactory
	IDXGIFactory* _dxgiFactory;
	CreateDXGIFactory(IID_PPV_ARGS(&_dxgiFactory));
	//创建DxgiSwapChain
	DXGI_SWAP_CHAIN_DESC scd{};
	scd.OutputWindow = hwnd;
	scd.Windowed = true;
	scd.BufferCount = 1;//后台缓冲区数量
	scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;//缓冲区用于输出
	scd.SampleDesc.Count = 1;
	_dxgiFactory->CreateSwapChain(_d3dDevice, &scd, &_dxgiSwapChain);
	//获取DxgiSurface，从DxgiSwapChain中获取DxgiSurface
	IDXGISurface* _dxgiSurface;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_dxgiSurface));
	//获取DxgiDevice，从D3d10Device中获取DxgiDevice
	IDXGIDevice* _dxgiDevice;
	_d3dDevice->QueryInterface(IID_PPV_ARGS(&_dxgiDevice));

	//创建D2dFactory
	ID2D1Factory1* _d2dFactory;
	D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, IID_PPV_ARGS(&_d2dFactory));
	//创建D2dDevice
	ID2D1Device* _d2dDevice;
	_d2dFactory->CreateDevice(_dxgiDevice, &_d2dDevice);
	//创建D2dDevciceContext
	_d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &_d2dDeviceContext);
	//封装D2D1Bitmap1，将DxgiSurface封装成D2D1Bitmap1
	ID2D1Bitmap1* _bitmapTarget;
	_d2dDeviceContext->CreateBitmapFromDxgiSurface(_dxgiSurface, nullptr, &_bitmapTarget);
	//设置D2dDevciceContext
	_d2dDeviceContext->SetTarget(_bitmapTarget);
}

void LoadFileAsd2dbitmap(const wchar_t* file_path, ID2D1Bitmap** bitmap) {
	IWICBitmapDecoder* _wicBitmapDecoder;
	_wicImagingFactory->CreateDecoderFromFilename(file_path, nullptr, GENERIC_READ,
		WICDecodeOptions::WICDecodeMetadataCacheOnLoad, &_wicBitmapDecoder);

	IWICBitmapFrameDecode* _wicBitmapFrameDecode;
	_wicBitmapDecoder->GetFrame(0, &_wicBitmapFrameDecode);

	IWICFormatConverter* _wicFormatConverter;
	_wicImagingFactory->CreateFormatConverter(&_wicFormatConverter);
	_wicFormatConverter->Initialize(_wicBitmapFrameDecode, GUID_WICPixelFormat32bppPBGRA,
		WICBitmapDitherType::WICBitmapDitherTypeNone, nullptr, 0.0,
		WICBitmapPaletteType::WICBitmapPaletteTypeCustom);

	_d2dDeviceContext->CreateBitmapFromWicBitmap(_wicFormatConverter, bitmap);

	_wicFormatConverter->Release();
	_wicBitmapFrameDecode->Release();
	_wicBitmapDecoder->Release();
}

int main() {
	WNDCLASSW wndCls{};
	wndCls.lpszClassName = L"MyWindow";
	wndCls.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {return DefWindowProc(hwnd, msg, wp, lp); };
	RegisterClassW(&wndCls);
	hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 1000 + 16, 590 + 39, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	//WIC
	CoInitialize(nullptr);
	CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&_wicImagingFactory));

	DirectXInit();

	ID2D1Bitmap* _d2dBitmapTest;
	LoadFileAsd2dbitmap(L"test.png", &_d2dBitmapTest);

	ID2D1Effect* _d2dEffect;
	_d2dDeviceContext->CreateEffect(CLSID_D2D1Saturation, &_d2dEffect);
	_d2dEffect->SetInput(0, _d2dBitmapTest);
	_d2dEffect->SetValue(D2D1_SATURATION_PROP_SATURATION, 1.0f);//默认值1.0f，范围[0.0f,2.0f];

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		POINT pointMouse;
		GetCursorPos(&pointMouse);
		_d2dEffect->SetValue(D2D1_SATURATION_PROP_SATURATION, float(2. * pointMouse.x / 1919.));
		float v;
		_d2dEffect->GetValue(D2D1_SATURATION_PROP_SATURATION, &v);
		cout << v << endl;

		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->DrawImage(_d2dEffect);
		_d2dDeviceContext->EndDraw();

		_dxgiSwapChain->Present(0, 0);
	}
}