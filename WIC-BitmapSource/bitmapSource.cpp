#include<d2d1_1.h>
#pragma comment(lib,"d2d1.lib")
#pragma comment(lib,"d3d10_1.lib")
#include<wincodec.h>
#include<iostream>
using namespace std;
int main() {
	WNDCLASSW wndCls{ {}, [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {return DefWindowProc(hwnd, msg, wp, lp); } };
	wndCls.lpszClassName = L"MyWindow";
	RegisterClassW(&wndCls);
	HWND hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 1000 + 16, 600 + 39, 0, 0, 0, 0);
	//DirectX
	ID3D10Device1* _d3dDevice;
	IDXGISwapChain* _dxgiSwapChain;
	DXGI_SWAP_CHAIN_DESC scd{ {0,0,{},DXGI_FORMAT_B8G8R8A8_UNORM},{1},DXGI_USAGE_RENDER_TARGET_OUTPUT,1,hwnd,true };
	D3D10CreateDeviceAndSwapChain1(nullptr, D3D10_DRIVER_TYPE_HARDWARE, nullptr, D3D10_CREATE_DEVICE_BGRA_SUPPORT,
		D3D10_FEATURE_LEVEL_10_1, D3D10_1_SDK_VERSION, &scd, &_dxgiSwapChain, &_d3dDevice);
	IDXGISurface* _dxgiSurface;
	ID2D1DeviceContext* _d2dDeviceContext;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_dxgiSurface));
	D2D1CreateDeviceContext(_dxgiSurface, D2D1_CREATION_PROPERTIES(), &_d2dDeviceContext);//与DXGISurface已绑定

	CoInitialize(0);
	IWICImagingFactory* _wicImagingFactory;
	CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&_wicImagingFactory));
	IWICBitmapDecoder* _wicBitmapDecoder;
	_wicImagingFactory->CreateDecoderFromFilename(L"test2.bmp", 0, GENERIC_READ, WICDecodeOptions(0), &_wicBitmapDecoder);
	IWICBitmapFrameDecode* _wicBitmapFrameDecode;
	_wicBitmapDecoder->GetFrame(0, &_wicBitmapFrameDecode);//png会解析为32bppBGRA，bmp会解析为32bppBGR
	WICPixelFormatGUID format;
	_wicBitmapFrameDecode->GetPixelFormat(&format);

	UINT width, height;
	_wicBitmapFrameDecode->GetSize(&width, &height);
	BYTE* _data = new BYTE[width * height * 4];
	HRESULT hr = _wicBitmapFrameDecode->CopyPixels(0, width * 4, width * height * 4, _data);
	int x{ 113 }, y{ 170 };
	cout << (int)_data[(y * width + x) * 4 + 0] << endl;
	cout << (int)_data[(y * width + x) * 4 + 1] << endl;
	cout << (int)_data[(y * width + x) * 4 + 2] << endl;
	cout << (int)_data[(y * width + x) * 4 + 3] << endl;

	IWICFormatConverter* _wicBitmapConverter;
	_wicImagingFactory->CreateFormatConverter(&_wicBitmapConverter);
	_wicBitmapConverter->Initialize(_wicBitmapFrameDecode, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherType(0), 0, 0, WICBitmapPaletteType(0));
	WICPixelFormatGUID format2;
	_wicBitmapConverter->GetPixelFormat(&format2);

	ID2D1Bitmap* _d2dBitmap;
	hr = _d2dDeviceContext->CreateBitmapFromWicBitmap(_wicBitmapConverter, &_d2dBitmap);
}