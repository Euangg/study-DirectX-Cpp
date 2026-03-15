#include<d2d1_1.h>
#include<d2d1effects_2.h>
#pragma comment(lib,"d2d1.lib")
#include<d3d11.h>
#pragma comment(lib,"d3d11.lib")
#include<dxgi1_2.h>
#pragma comment(lib,"dxgi.lib")
#pragma comment(lib,"dxguid.lib")
#include<wincodec.h>
#pragma comment(lib,"windowscodecs.lib")

HWND hwnd;
ID2D1DeviceContext* _d2dDeviceContext;
IDXGISwapChain1* _dxgiSwapChain;
IWICImagingFactory* _wicImagingFactory;

void DirectXInit() {
	//创建d3d设备
	D3D_FEATURE_LEVEL featureLevels[] = {
		D3D_FEATURE_LEVEL_11_1,
		D3D_FEATURE_LEVEL_11_0,
	};
	ID3D11Device* _d3dDevice;
	ID3D11DeviceContext* _d3dDeviceContext;
	D3D11CreateDevice(
		nullptr,//默认适配器
		D3D_DRIVER_TYPE_HARDWARE,//使用硬件加速
		nullptr,//无软件渲染
		D3D11_CREATE_DEVICE_BGRA_SUPPORT,//支持2D渲染
		featureLevels,//特性级别
		ARRAYSIZE(featureLevels),//特性数量
		D3D11_SDK_VERSION,//SDK版本
		&_d3dDevice,//输出ID3D11Device
		nullptr,//选择的特性级别
		&_d3dDeviceContext//输出ID3D11DeviceContext
	);
	//获取DXGI设备
	IDXGIDevice* _dxgiDevice;
	_d3dDevice->QueryInterface(__uuidof(IDXGIDevice), (void**)&_dxgiDevice);
	//创建d2dFactory
	ID2D1Factory1* _d2dFactory;
	D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), (void**)&_d2dFactory);
	//创建d2dDevice
	ID2D1Device* _d2dDevice;
	_d2dFactory->CreateDevice(_dxgiDevice, &_d2dDevice);
	_dxgiDevice->Release();
	//创建d2dDevciceContext
	_d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &_d2dDeviceContext);
	//创建交换链
	IDXGIFactory2* _dxgiFactory;
	CreateDXGIFactory1(__uuidof(IDXGIFactory2), (void**)&_dxgiFactory);

	RECT rc;
	GetClientRect(hwnd, &rc);

	DXGI_SWAP_CHAIN_DESC1 scd{};
	scd.Width = rc.right;
	scd.Height = rc.bottom;
	scd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	scd.SampleDesc.Count = 1;
	scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	scd.BufferCount = 2;
	scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;

	_dxgiFactory->CreateSwapChainForHwnd(_d3dDevice, hwnd, &scd, nullptr, nullptr, &_dxgiSwapChain);
	//创建D2D目标位图
	IDXGISurface* _dxgiSurface;
	_dxgiSwapChain->GetBuffer(0, __uuidof(IDXGISurface), (void**)&_dxgiSurface);
	D2D1_BITMAP_PROPERTIES1 bitmapProps = D2D1::BitmapProperties1(
		D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
		D2D1::PixelFormat(DXGI_FORMAT_R8G8B8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)
	);
	ID2D1Bitmap1* _bitmapTarget;
	_d2dDeviceContext->CreateBitmapFromDxgiSurface(_dxgiSurface, &bitmapProps, &_bitmapTarget);
	_dxgiSurface->Release();
	_d2dDeviceContext->SetTarget(_bitmapTarget);
	_bitmapTarget->Release();

	//WIC
	CoInitialize(nullptr);
	CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&_wicImagingFactory));
}

void LoadFileAsd2dbitmap(const wchar_t* file_path,ID2D1Bitmap** bitmap) {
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
	hwnd = CreateWindowExW(0, L"MyWindow", L"图形程序", WS_OVERLAPPEDWINDOW, 0, 0, 565, 726, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	DirectXInit();

	ID2D1Bitmap* _d2dBitmapTest;
	LoadFileAsd2dbitmap(L"test.png", &_d2dBitmapTest);

	ID2D1Effect* _d2dEffect;
	_d2dDeviceContext->CreateEffect(CLSID_D2D1Invert, &_d2dEffect);
	_d2dEffect->SetInput(0, _d2dBitmapTest);
	
	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->DrawImage(_d2dEffect, 
			D2D1::Point2F(0, 0), //绘制位置
			D2D1::RectF(0, 0, 549, 687),//源图区域
			D2D1_INTERPOLATION_MODE::D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);

		_d2dDeviceContext->EndDraw();

		_dxgiSwapChain->Present(1, 0);
	};
}