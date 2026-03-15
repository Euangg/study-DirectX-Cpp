#include<d2d1_1.h>
#pragma comment(lib,"d2d1.lib")
#pragma comment(lib,"d3d10_1.lib")
#pragma comment(lib,"dxgi.lib")
#include<wincodec.h>
#pragma comment(lib,"windowscodecs.lib")

HWND hwnd;
IWICImagingFactory* _wicImagingFactory;
IDXGISwapChain* _dxgiSwapChain;
ID2D1DeviceContext* _d2dDeviceContext;
ID2D1Bitmap1* _d2dBitmap1Temp;
ID2D1Bitmap1* _d2dBitmap1Dxgi;

void DirectXInit() {
	ID3D10Device1* _d3d10Device;
	DXGI_SWAP_CHAIN_DESC scd{};
	scd.OutputWindow = hwnd;
	scd.Windowed = true;
	scd.BufferCount = 1;//后台缓冲区数量
	scd.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;//缓冲区用于输出
	scd.SampleDesc.Count = 1;//多重采样次数，至少为1
	HRESULT hr = D3D10CreateDeviceAndSwapChain1(nullptr, D3D10_DRIVER_TYPE_HARDWARE, nullptr, D3D10_CREATE_DEVICE_BGRA_SUPPORT,
		D3D10_FEATURE_LEVEL_10_1, D3D10_1_SDK_VERSION, &scd, &_dxgiSwapChain, &_d3d10Device);
	IDXGIDevice* _dxgiDevice;
	_dxgiSwapChain->GetDevice(IID_PPV_ARGS(&_dxgiDevice));

	//创建D2dFactory、D2dDevice、D2dDeviceContext、d2dBitmap1Temp（离屏渲染区）
	ID2D1Factory1* _d2dFactory;
	D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, IID_PPV_ARGS(&_d2dFactory));
	ID2D1Device* _d2dDevice;
	_d2dFactory->CreateDevice(_dxgiDevice, &_d2dDevice);
	_d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &_d2dDeviceContext);
	D2D1_PIXEL_FORMAT pixelFormat = D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED);
	_d2dDeviceContext->CreateBitmap(D2D1::SizeU(134, 155), nullptr, 0, D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET, pixelFormat), &_d2dBitmap1Temp);

	//获取DxgiSurface，创建关联d2dBitmap1Dxgi
	IDXGISurface* _dxgiSurface;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_dxgiSurface));
	_d2dDeviceContext->CreateBitmapFromDxgiSurface(_dxgiSurface, nullptr, &_d2dBitmap1Dxgi);
	_dxgiSurface->Release();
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


LRESULT __stdcall WindowProcess(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
	switch (msg) {
	case WM_SIZE: {
		_d2dDeviceContext->SetTarget(nullptr);
		_d2dBitmap1Dxgi->Release();
		_dxgiSwapChain->ResizeBuffers(1, LOWORD(lp), HIWORD(lp), DXGI_FORMAT_B8G8R8A8_UNORM, 0);
		IDXGISurface* _dxgiSurface;
		_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_dxgiSurface));
		_d2dDeviceContext->CreateBitmapFromDxgiSurface(_dxgiSurface, nullptr, &_d2dBitmap1Dxgi);
		_dxgiSurface->Release();
		break;
	}
	}
	return DefWindowProc(hwnd, msg, wp, lp);
};

int main() {
	WNDCLASSW wndCls{};
	wndCls.lpszClassName = L"MyWindow";
	wndCls.lpfnWndProc = WindowProcess;
	RegisterClassW(&wndCls);
	hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 134*1.5+16, 155*1.5+39, 0, 0, 0, 0);
	
	CoInitialize(nullptr);
	CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&_wicImagingFactory));

	DirectXInit();
	ShowWindow(hwnd, SW_SHOW);

	ID2D1Bitmap* _d2dBitmapTest;
	LoadFileAsD2dbitmap(L"test.png", &_d2dBitmapTest);
	
	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		_d2dDeviceContext->SetTarget(_d2dBitmap1Temp);
		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->DrawBitmap(_d2dBitmapTest, D2D1::RectF(0, 0, _d2dBitmap1Temp->GetSize().width, _d2dBitmap1Temp->GetSize().height),
			1, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
		_d2dDeviceContext->EndDraw();

		_d2dDeviceContext->SetTarget(_d2dBitmap1Dxgi);
		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->DrawBitmap(_d2dBitmap1Temp, D2D1::RectF(0, 0, _d2dBitmap1Dxgi->GetSize().width, _d2dBitmap1Dxgi->GetSize().height),
			1, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
		_d2dDeviceContext->EndDraw();

		_dxgiSwapChain->Present(0, 0);
	};
}