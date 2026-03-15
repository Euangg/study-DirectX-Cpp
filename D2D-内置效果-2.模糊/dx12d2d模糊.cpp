#include<d2d1_1.h>//ID2D1Bitmap1、D2DFactory1、D2DDevice、ID2D1DeviceContext，其中包含<dxgi.h>
#pragma comment(lib,"d2d1.lib")
#pragma comment(lib,"dxgi.lib")
#include<d3d12.h>
#pragma comment(lib,"d3d12.lib")
#include<d3d11on12.h>
#pragma comment(lib,"d3d11.lib")
#include<d2d1effects_2.h>
#pragma comment(lib,"dxguid.lib")
#include<wincodec.h>
#pragma comment(lib,"windowscodecs.lib")

HWND hwnd;
IWICImagingFactory* _wicImagingFactory;
ID2D1DeviceContext* _d2dDeviceContext;
IDXGISwapChain* _dxgiSwapChain;

void DirectXInit() {
	//创建D3d12Device
	ID3D12Device* _d3d12Device;
	HRESULT hr = D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&_d3d12Device));
	//创建D3d11Device，从D3d12Device
	ID3D11Device* _d3d11Device;
	hr = D3D11On12CreateDevice(_d3d12Device, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, nullptr, 0, 0, &_d3d11Device, nullptr, nullptr);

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
	_dxgiFactory->CreateSwapChain(_d3d11Device, &scd, &_dxgiSwapChain);
	//获取DxgiSurface，从DxgiSwapChain中获取DxgiSurface
	IDXGISurface* _dxgiSurface;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_dxgiSurface));
	//获取DxgiDevice，从D3d12Device中获取DxgiDevice
	IDXGIDevice* _dxgiDevice;
	hr=_d3d11Device->QueryInterface(IID_PPV_ARGS(&_dxgiDevice));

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

void LoadFileAsD2dbitmap(const wchar_t* file_path, ID2D1Bitmap** bitmap) {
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
	hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 1500 + 16 + 50, 1000 + 39 + 50, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	//WIC
	CoInitialize(nullptr);
	CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&_wicImagingFactory));

	DirectXInit();

	ID2D1Bitmap* _d2dBitmapTest;
	LoadFileAsD2dbitmap(L"test.png", &_d2dBitmapTest);

	ID2D1Effect* _d2dEffect;
	_d2dDeviceContext->CreateEffect(CLSID_D2D1GaussianBlur, &_d2dEffect);
	_d2dEffect->SetInput(0, _d2dBitmapTest);
	_d2dEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, 3.0f);//默认值3.0f，范围[0.0f,250.0f];
	_d2dEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION, D2D1_DIRECTIONALBLUR_OPTIMIZATION_BALANCED);//默认值
	_d2dEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_BORDER_MODE, D2D1_BORDER_MODE_SOFT);//默认值

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		POINT pointMouse;
		GetCursorPos(&pointMouse);
		_d2dEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, float(250. * pointMouse.x / 1919.));
		if (GetAsyncKeyState('Q')) _d2dEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION, D2D1_DIRECTIONALBLUR_OPTIMIZATION_SPEED);
		if (GetAsyncKeyState('W')) _d2dEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION, D2D1_DIRECTIONALBLUR_OPTIMIZATION_BALANCED);
		if (GetAsyncKeyState('E')) _d2dEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION, D2D1_DIRECTIONALBLUR_OPTIMIZATION_QUALITY);
		if (GetAsyncKeyState('A')) _d2dEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_BORDER_MODE, D2D1_BORDER_MODE_SOFT);
		if (GetAsyncKeyState('S')) _d2dEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_BORDER_MODE, D2D1_BORDER_MODE_HARD);

		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->Clear(D2D1::ColorF(D2D1::ColorF::LightBlue));
		_d2dDeviceContext->DrawImage(_d2dEffect, { 25,25 });
		_d2dDeviceContext->EndDraw();

		_dxgiSwapChain->Present(0, 0);
	}
}