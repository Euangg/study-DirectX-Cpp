#include<d2d1_1.h>
#pragma comment(lib,"d2d1.lib")
#include<d3d11.h>
#pragma comment(lib,"d3d11.lib")
#include<dxgi1_2.h>
#pragma comment(lib,"dxgi.lib")
#include<wincodec.h>
#pragma comment(lib,"windowscodecs.lib")


HWND hwnd;
ID2D1DeviceContext* _d2dDeviceContext;
IDXGISwapChain1* _dxgiSwapChain;
ID2D1Bitmap* _d2dBitmapTest;
void Init() {
	WNDCLASSW wndCls{};
	wndCls.lpszClassName = L"MyWindow";
	wndCls.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {return DefWindowProc(hwnd, msg, wp, lp); };

	RegisterClassW(&wndCls);

	hwnd = CreateWindowExW(0, L"MyWindow", L"赛博之魂", WS_OVERLAPPEDWINDOW, 0, 0, 400, 400, 0, 0, 0, 0);
	
	//创建d3d设备
	D3D_FEATURE_LEVEL featureLevels[] = {
		D3D_FEATURE_LEVEL_11_1,
		D3D_FEATURE_LEVEL_11_0,
	};
	ID3D11Device* _d3dDevice;
	ID3D11DeviceContext* _d3dDeviceContext;
	HRESULT hr=D3D11CreateDevice(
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
	if (FAILED(hr))return;
	//获取DXGI设备
	IDXGIDevice* _dxgiDevice;
	hr=_d3dDevice->QueryInterface(__uuidof(IDXGIDevice), (void**)&_dxgiDevice);
	if (FAILED(hr))return;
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
	IDXGIAdapter* _dxgiAdapter;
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

	_dxgiFactory->CreateSwapChainForHwnd(
		_d3dDevice,
		hwnd,
		&scd,
		nullptr,
		nullptr,
		&_dxgiSwapChain
	);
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
	IWICImagingFactory* _wicImagingFactory;
	hr=CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&_wicImagingFactory));
	if (FAILED(hr))return;
	IWICBitmapDecoder* _wicBitmapDecoder;
	_wicImagingFactory->CreateDecoderFromFilename(L"test.png", nullptr, GENERIC_READ,
		WICDecodeOptions::WICDecodeMetadataCacheOnLoad, &_wicBitmapDecoder);
	
	IWICBitmapFrameDecode* _wicBitmapFrameDecode;
	_wicBitmapDecoder->GetFrame(0, &_wicBitmapFrameDecode);
	
	IWICFormatConverter* _wicFormatConverter;
	_wicImagingFactory->CreateFormatConverter(&_wicFormatConverter);
	_wicFormatConverter->Initialize(_wicBitmapFrameDecode, GUID_WICPixelFormat32bppPBGRA,
		WICBitmapDitherType::WICBitmapDitherTypeNone, nullptr, 0.0,
		WICBitmapPaletteType::WICBitmapPaletteTypeCustom);
	
	_d2dDeviceContext->CreateBitmapFromWicBitmap(_wicFormatConverter, &_d2dBitmapTest);

	ShowWindow(hwnd, SW_SHOW);
}

int main() {
	Init();

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		_d2dDeviceContext->BeginDraw();
		_d2dDeviceContext->Clear(D2D1::ColorF(D2D1::ColorF::BlueViolet));
		_d2dDeviceContext->DrawBitmap(_d2dBitmapTest, {0,0,400,400}, 1, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
		_d2dDeviceContext->EndDraw();

		_dxgiSwapChain->Present(1,0);
	};
}