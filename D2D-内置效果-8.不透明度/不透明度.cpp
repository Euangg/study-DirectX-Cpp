#include<d2d1_3.h>
#pragma comment(lib,"d2d1.lib")
#pragma comment(lib,"d3d10_1.lib")
#pragma comment(lib,"dxgi.lib")
#include<d2d1effects_2.h>
#pragma comment(lib,"dxguid.lib")
#include<wincodec.h>
#pragma comment(lib,"windowscodecs.lib")

D2D1_PIXEL_FORMAT pixelFormat = D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED);
D2D1_SIZE_U sizeClient = D2D1::SizeU(360, 411);

HWND hwnd;
IWICImagingFactory* _wicImagingFactory;
ID2D1DeviceContext* _d2dDeviceContext;
ID2D1Bitmap1* _d2dBitmapDraw;
ID2D1SolidColorBrush* _d2dBrush;
ID2D1HwndRenderTarget* _hwndRenderTarget;

void DirectXInit() {
	//创建D3dDevice
	ID3D10Device1* _d3dDevice;
	D3D10CreateDevice1(nullptr, D3D10_DRIVER_TYPE_HARDWARE, nullptr, D3D10_CREATE_DEVICE_BGRA_SUPPORT,
		D3D10_FEATURE_LEVEL_10_1, D3D10_1_SDK_VERSION, &_d3dDevice);
	//获取DxgiDevice
	IDXGIDevice* _dxgiDevice;
	_d3dDevice->QueryInterface(IID_PPV_ARGS(&_dxgiDevice));


	//创建D2dFactory
	ID2D1Factory1* _d2dFactory;
	D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, IID_PPV_ARGS(&_d2dFactory));
	
	//创建D2dDevice
	ID2D1Device* _d2dDevice;
	_d2dFactory->CreateDevice(_dxgiDevice, &_d2dDevice);
	//创建D2dDeviceContext
	_d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &_d2dDeviceContext);
	_d2dDeviceContext->CreateBitmap(sizeClient, nullptr, 0, D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET, pixelFormat), &_d2dBitmapDraw);
	_d2dDeviceContext->SetTarget(_d2dBitmapDraw);
	_d2dDeviceContext->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::Red), &_d2dBrush);

	//创建D2dHwndRenderTarget
	_d2dFactory->CreateHwndRenderTarget(
		D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_HARDWARE, pixelFormat, 0.f, 0.f, D2D1_RENDER_TARGET_USAGE_FORCE_BITMAP_REMOTING),
		D2D1::HwndRenderTargetProperties(hwnd, sizeClient, D2D1_PRESENT_OPTIONS_NONE), &_hwndRenderTarget);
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
	hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, sizeClient.width + 16, sizeClient.height + 39, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);
	//WIC
	CoInitialize(nullptr);
	CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&_wicImagingFactory));

	DirectXInit();

	ID2D1Bitmap* _d2dBitmapTest;
	LoadFileAsD2dbitmap(L"test.png", &_d2dBitmapTest);

	ID2D1Effect* _d2dEffect;
	_d2dDeviceContext->CreateEffect(CLSID_D2D1Opacity, &_d2dEffect);
	_d2dEffect->SetInput(0, _d2dBitmapTest);

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		//渲染_d2dBitmapDraw
		POINT pointMouse;
		GetCursorPos(&pointMouse);
		_d2dEffect->SetValue(D2D1_OPACITY_PROP_OPACITY, float(pointMouse.x / 1919.));//范围[0,1]，默认1
		
		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->Clear(D2D1::ColorF(D2D1::ColorF::Black));
		
		for(float y=0;y<450;y+=10)
			for (float x = 0; x < 376; x+=10) {
				D2D1_ELLIPSE ellipse = D2D1::Ellipse({ x,y }, 2, 2);
				_d2dDeviceContext->FillEllipse(ellipse,_d2dBrush);
			}
		
		_d2dDeviceContext->DrawImage(_d2dEffect);
		_d2dDeviceContext->EndDraw();

		//将_d2dBitmapDraw(d2dDeviceContext)的内容拷贝到bitmapTemp(d2dHwndRenderTarget)
		ID2D1Bitmap1* bitmapCopy;
		_d2dDeviceContext->CreateBitmap(sizeClient, nullptr, 0,
			D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_CPU_READ | D2D1_BITMAP_OPTIONS_CANNOT_DRAW, pixelFormat), &bitmapCopy);
		bitmapCopy->CopyFromBitmap(nullptr, _d2dBitmapDraw, nullptr);

		BYTE* pixelData = new BYTE[sizeClient.width * sizeClient.height * 4];
		D2D1_MAPPED_RECT mappedRect;
		bitmapCopy->Map(D2D1_MAP_OPTIONS_READ, &mappedRect);
		for (UINT y = 0; y < sizeClient.height; ++y) 
			memcpy(&pixelData[y * sizeClient.width * 4], &mappedRect.bits[y * mappedRect.pitch], sizeClient.width * 4);
		
		bitmapCopy->Unmap();
		bitmapCopy->Release();

		ID2D1Bitmap* bitmapTemp;
		_hwndRenderTarget->CreateBitmap(sizeClient, pixelData, sizeClient.width * 4, D2D1::BitmapProperties(pixelFormat), &bitmapTemp);
		delete[] pixelData;

		//渲染窗口
		_hwndRenderTarget->BeginDraw();
		_hwndRenderTarget->DrawBitmap(bitmapTemp);
		_hwndRenderTarget->EndDraw();
		bitmapTemp->Release();
	}
}