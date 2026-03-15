#include<d2d1_3.h>
#pragma comment(lib,"d2d1.lib")
#include<dxgi1_6.h>
#pragma comment(lib,"dxgi.lib")
#include<d2d1effects_2.h>
#pragma comment(lib,"dxguid.lib")
#include<d3d12.h>
#pragma comment(lib,"d3d12.lib")
#include<d3d11on12.h>
#pragma comment(lib,"d3d11.lib")
#include<wincodec.h>
#pragma comment(lib,"windowscodecs.lib")

HWND hwnd;
IWICImagingFactory* _wicImagingFactory;
IDXGISwapChain* _dxgiSwapChain;
ID2D1DeviceContext* _d2dDeviceContext;

void DirectXInit() {
	//启动D3D调试层
	ID3D12Debug* _d3dDebug;
	D3D12GetDebugInterface(IID_PPV_ARGS(&_d3dDebug));
	_d3dDebug->EnableDebugLayer();

	//创建DxgiFactory、获取DxgiAdapter->获取DxgiDevice
	IDXGIFactory* _dxgiFactory;
	CreateDXGIFactory2(DXGI_CREATE_FACTORY_DEBUG, IID_PPV_ARGS(&_dxgiFactory));
	IDXGIAdapter* _dxgiAdapter;
	_dxgiFactory->EnumAdapters(0, &_dxgiAdapter);

	//创建D3d12Device、D3d11Device、DxgiDevice
	ID3D12Device* _d3d12Device;
	D3D12CreateDevice(_dxgiAdapter, D3D_FEATURE_LEVEL::D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&_d3d12Device));
	ID3D11Device* _d3d11Device;
	D3D11On12CreateDevice(_d3d12Device, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, nullptr, 0, 0, &_d3d11Device, nullptr, nullptr);
	IDXGIDevice* _dxgiDevice;
	_d3d11Device->QueryInterface(IID_PPV_ARGS(&_dxgiDevice));

	//DxgiSwapChain
	DXGI_SWAP_CHAIN_DESC swapChainDesc = {};
	swapChainDesc.OutputWindow = hwnd;
	swapChainDesc.Windowed = TRUE;
	swapChainDesc.BufferCount = 1;
	swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.SampleDesc.Count = 1;
	_dxgiFactory->CreateSwapChain(_dxgiDevice, &swapChainDesc, &_dxgiSwapChain);

	//创建D2dFactory、D2dDevice、D2dDeviceContext
	ID2D1Factory1* _d2dFactory;
	D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, IID_PPV_ARGS(&_d2dFactory));
	ID2D1Device* _d2dDevice;
	_d2dFactory->CreateDevice(_dxgiDevice, &_d2dDevice);
	_d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &_d2dDeviceContext);

	//获取DxgiSurface，创建关联D2dBitmap
	IDXGISurface* _dxgiSurface;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_dxgiSurface));//缓冲区引用增加-1
	ID2D1Bitmap1* _d2dBitmap1;
	_d2dDeviceContext->CreateBitmapFromDxgiSurface(_dxgiSurface, nullptr, &_d2dBitmap1);//缓冲区引用增加-2
	_d2dDeviceContext->SetTarget(_d2dBitmap1);//缓冲区引用增加-3
	_d2dBitmap1->Release();//缓冲区引用减少-2
	_dxgiSurface->Release();//缓冲区引用减少-1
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
	hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 1137 + 16, 758 + 39, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);
	//WIC
	CoInitialize(nullptr);
	CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&_wicImagingFactory));

	DirectXInit();

	ID2D1Bitmap* _d2dBitmapTest;
	LoadFileAsD2dbitmap(L"test.jpg", &_d2dBitmapTest);

	ID2D1Effect* _d2dEffect;
	_d2dDeviceContext->CreateEffect(CLSID_D2D1Contrast, &_d2dEffect);
	_d2dEffect->SetInput(0, _d2dBitmapTest);

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		POINT pointMouse;
		GetCursorPos(&pointMouse);
		_d2dEffect->SetValue(D2D1_CONTRAST_PROP_CONTRAST, float(-1 + 2 * pointMouse.x / 1919.));//范围[-1,1]，默认0

		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->DrawImage(_d2dEffect);
		_d2dDeviceContext->EndDraw();
		_dxgiSwapChain->Present(0, 0);
	}
}