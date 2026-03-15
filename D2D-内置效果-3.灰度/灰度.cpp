#include<d3d11.h>
#pragma comment(lib,"d3d11.lib")
#include<dxgi.h>
#pragma comment(lib,"dxgi.lib")
#include<d2d1_1.h>//ID2D1Bitmap1、D2DFactory1、D2DDevice、ID2D1DeviceContext
#pragma comment(lib,"d2d1.lib")
#include<d2d1effects_2.h>//内置效果，CLSID_D2D1Grayscale(灰度效果)
#pragma comment(lib,"dxguid.lib")
#include<wincodec.h>
#pragma comment(lib,"windowscodecs.lib")

HWND hwnd;
IWICImagingFactory* _wicImagingFactory;
ID2D1DeviceContext* _d2dDeviceContext;
IDXGISwapChain* _dxgiSwapChain;

void DirectXInit() {
	//创建D3dDevice，如果不创建D3dDevice，就不能获取到DxgiDevice，DxgiDevice不是一个可以独立创建的对象
	ID3D11Device* _d3dDevice;
	D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
		nullptr, 0, D3D11_SDK_VERSION, &_d3dDevice, nullptr, nullptr);

	//创建DxgiFactory
	IDXGIFactory* _dxgiFactory;
	CreateDXGIFactory(IID_PPV_ARGS(&_dxgiFactory));
	//创建DxgiSwapChain
	DXGI_SWAP_CHAIN_DESC scd{};
	scd.OutputWindow = hwnd;//窗口
	scd.Windowed = true;//窗口化
	scd.BufferCount = 1;//后台缓冲区数量，至少为1，不能填0，否则CreateSwapChain出错
	scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;//缓冲区用于输出
	scd.SampleDesc.Count = 1;
	_dxgiFactory->CreateSwapChain(_d3dDevice, &scd, &_dxgiSwapChain);
	//获取DxgiSurface，从DxgiSwapChain中获取DxgiSurface
	IDXGISurface* _dxgiSurface;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_dxgiSurface));
	//获取DxgiDevice，从D3d11Device中获取DxgiDevice，D3d11Device在创建时已与底层Dxgi关联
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
	//封装D2D1Bitmap1，D2D要在DxgiSurface上渲染，需要将DxgiSurface封装成D2D1Bitmap1
	ID2D1Bitmap1* _bitmapTarget;
	_d2dDeviceContext->CreateBitmapFromDxgiSurface(_dxgiSurface, nullptr, &_bitmapTarget);
	//设置D2dDevciceContext
	_d2dDeviceContext->SetTarget(_bitmapTarget);//增加位图的计数引用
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
	hwnd = CreateWindowExW(0, L"MyWindow", L"混沌武士:无幻", WS_OVERLAPPEDWINDOW, 0, 0, 510 + 16, 801 + 39, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	//WIC，Windows图形平台的一部分，独立于DirectX，常与Direct2D配合使用
	CoInitialize(nullptr);
	CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&_wicImagingFactory));

	DirectXInit();

	ID2D1Bitmap* _d2dBitmapTest;
	LoadFileAsd2dbitmap(L"test.bmp", &_d2dBitmapTest);

	ID2D1Effect* _d2dEffect;
	_d2dDeviceContext->CreateEffect(CLSID_D2D1Grayscale, &_d2dEffect);
	_d2dEffect->SetInput(0, _d2dBitmapTest);

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->DrawImage(_d2dEffect);
		_d2dDeviceContext->EndDraw();

		_dxgiSwapChain->Present(0, 0);
	}
}