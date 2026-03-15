#include<d2d1_1.h>//ID2D1Bitmap1、D2DFactory1、D2DDevice、ID2D1DeviceContext
#pragma comment(lib,"d2d1.lib")
#include<d2d1effects_2.h>//内置效果，CLSID_D2D1Exposure(曝光效果)
#pragma comment(lib,"dxguid.lib")
#include<d3d11.h>
#pragma comment(lib,"d3d11.lib")
#include<dxgi.h>
#pragma comment(lib,"dxgi.lib")

#include<wincodec.h>
#pragma comment(lib,"windowscodecs.lib")

HWND hwnd;
ID2D1DeviceContext* _d2dDeviceContext;
IDXGISwapChain* _dxgiSwapChain;
IWICImagingFactory* _wicImagingFactory;
void DirectXInit() {
	//创建d3d设备
	ID3D11Device* _d3dDevice;
	D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
		nullptr, 0, D3D11_SDK_VERSION, &_d3dDevice, nullptr, nullptr);
	//获取DXGI设备
	IDXGIDevice* _dxgiDevice;
	_d3dDevice->QueryInterface(IID_PPV_ARGS(&_dxgiDevice));

	//创建d2dFactory
	ID2D1Factory1* _d2dFactory;//d2dFactory1以上才能创建d2dDevice
	D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, IID_PPV_ARGS(&_d2dFactory));
	//创建d2dDevice
	ID2D1Device* _d2dDevice;
	_d2dFactory->CreateDevice(_dxgiDevice, &_d2dDevice);
	_d2dFactory->Release();
	_dxgiDevice->Release();
	//创建d2dDevciceContext
	_d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &_d2dDeviceContext);
	_d2dDevice->Release();

	//创建DXGIFactory
	IDXGIFactory* _dxgiFactory;
	CreateDXGIFactory(IID_PPV_ARGS(&_dxgiFactory));
	//创建DXGISwapChain
	RECT rc;
	GetClientRect(hwnd, &rc);

	DXGI_SWAP_CHAIN_DESC scd{};
	scd.BufferCount = 2;//双缓冲
	scd.BufferDesc.Width = rc.right;
	scd.BufferDesc.Height = rc.bottom;
	scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	scd.OutputWindow = hwnd;
	scd.SampleDesc.Count = 1;
	scd.Windowed = true;
	scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
	
	_dxgiFactory->CreateSwapChain(_d3dDevice, &scd, &_dxgiSwapChain);
	_dxgiFactory->Release();
	_d3dDevice->Release();
	//创建DXGISurface
	IDXGISurface* _dxgiSurface;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_dxgiSurface));
	//创建D2D1Bitmap1
	ID2D1Bitmap1* _bitmapTarget;
	_d2dDeviceContext->CreateBitmapFromDxgiSurface(_dxgiSurface, nullptr, &_bitmapTarget);
	_dxgiSurface->Release();
	//设置d2dDevciceContext
	_d2dDeviceContext->SetTarget(_bitmapTarget);
	_bitmapTarget->Release();
	
	//WIC
	CoInitialize(nullptr);
	CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&_wicImagingFactory));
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
	hwnd = CreateWindowExW(0, L"MyWindow", L"See You Again", WS_OVERLAPPEDWINDOW, 0, 0, 1372, 839, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	DirectXInit();

	ID2D1Bitmap* _d2dBitmapTest;
	LoadFileAsd2dbitmap(L"test.jpg", &_d2dBitmapTest);

	ID2D1Effect* _d2dEffect;
	_d2dDeviceContext->CreateEffect(CLSID_D2D1Exposure, &_d2dEffect);
	_d2dEffect->SetInput(0, _d2dBitmapTest);
	_d2dEffect->SetValue(D2D1_EXPOSURE_PROP_EXPOSURE_VALUE, 5.0f);//范围:[-2.0f,2.0f]

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		if(GetAsyncKeyState('Q'))_d2dEffect->SetValue(D2D1_EXPOSURE_PROP_EXPOSURE_VALUE, -5.0f);

		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->DrawImage(_d2dEffect);
		_d2dDeviceContext->EndDraw();

		_dxgiSwapChain->Present(0, 0);//第一个参数：垂直同步
	}
}