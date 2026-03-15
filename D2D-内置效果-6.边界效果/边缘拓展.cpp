#include<d2d1_3.h>//ID2D1DeviceContext，其中包含<d3d10_1.h><dxgi.h>
#pragma comment(lib,"d2d1.lib")
#pragma comment(lib,"d3d10_1.lib")
#pragma comment(lib,"dxgi.lib")
#include<d2d1effects_2.h>
#pragma comment(lib,"dxguid.lib")
#include<wincodec.h>
#pragma comment(lib,"windowscodecs.lib")

HWND hwnd;
IWICImagingFactory* _wicImagingFactory;
ID2D1DeviceContext* _d2dDeviceContext;
ID2D1SolidColorBrush* _d2dBrush;
IDXGISwapChain* _dxgiSwapChain;

void DirectXInit() {
	//创建D3dDevice
	ID3D10Device1* _d3dDevice;
	D3D10CreateDevice1(nullptr, D3D10_DRIVER_TYPE_HARDWARE, nullptr, D3D10_CREATE_DEVICE_BGRA_SUPPORT,
		D3D10_FEATURE_LEVEL_10_1, D3D10_1_SDK_VERSION, &_d3dDevice);

	//创建DxgiFactory
	IDXGIFactory* _dxgiFactory;
	CreateDXGIFactory(IID_PPV_ARGS(&_dxgiFactory));
	//创建DxgiSwapChain
	DXGI_SWAP_CHAIN_DESC scd{};
	scd.OutputWindow = hwnd;
	scd.Windowed = true;
	scd.BufferCount = 1;//后台缓冲区数量
	scd.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;//缓冲区用于输出
	scd.SampleDesc.Count = 1;
	_dxgiFactory->CreateSwapChain(_d3dDevice, &scd, &_dxgiSwapChain);
	//获取DxgiSurface，从DxgiSwapChain中获取DxgiSurface
	IDXGISurface* _dxgiSurface;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_dxgiSurface));

	//创建D2dFactory
	ID2D1Factory* _d2dFactory;
	D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, IID_PPV_ARGS(&_d2dFactory));
	//创建D2dDeviceContext，从DxgiSurface
	_d2dFactory->CreateDxgiSurfaceRenderTarget(_dxgiSurface,
		D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
			D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)),
		(ID2D1RenderTarget**)(&_d2dDeviceContext));
	_d2dDeviceContext->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::Red), &_d2dBrush);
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
	_d2dDeviceContext->CreateEffect(CLSID_D2D1Border, &_d2dEffect);
	_d2dEffect->SetInput(0, _d2dBitmapTest);

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		if (GetAsyncKeyState('Q'))_d2dEffect->SetValue(D2D1_BORDER_PROP_EDGE_MODE_X, D2D1_BORDER_EDGE_MODE_CLAMP);//默认值
		if (GetAsyncKeyState('W'))_d2dEffect->SetValue(D2D1_BORDER_PROP_EDGE_MODE_X, D2D1_BORDER_EDGE_MODE_WRAP);
		if (GetAsyncKeyState('E'))_d2dEffect->SetValue(D2D1_BORDER_PROP_EDGE_MODE_X, D2D1_BORDER_EDGE_MODE_MIRROR);
		if (GetAsyncKeyState('A'))_d2dEffect->SetValue(D2D1_BORDER_PROP_EDGE_MODE_Y, D2D1_BORDER_EDGE_MODE_CLAMP);//默认值
		if (GetAsyncKeyState('S'))_d2dEffect->SetValue(D2D1_BORDER_PROP_EDGE_MODE_Y, D2D1_BORDER_EDGE_MODE_WRAP);
		if (GetAsyncKeyState('D'))_d2dEffect->SetValue(D2D1_BORDER_PROP_EDGE_MODE_Y, D2D1_BORDER_EDGE_MODE_MIRROR);
		
		POINT pointMouse;
		GetCursorPos(&pointMouse);

		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->Clear(D2D1::ColorF(D2D1::ColorF::LightBlue));
		_d2dDeviceContext->DrawImage(_d2dEffect, { float(pointMouse.x),float(pointMouse.y) });
		//_d2dDeviceContext->DrawRectangle({ float(pointMouse.x),float(pointMouse.y) ,float(pointMouse.x + 363),float(pointMouse.y + 405) }, _d2dBrush);
		_d2dDeviceContext->EndDraw();

		_dxgiSwapChain->Present(0, 0);
	}
}