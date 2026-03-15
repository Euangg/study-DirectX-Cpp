#include<d2d1.h>
#pragma comment(lib,"d2d1.lib")
#include<wincodec.h>
#pragma comment(lib,"windowscodecs.lib")

HWND hwnd;
ID2D1HwndRenderTarget* _hwndRenderTarget;
ID2D1Bitmap* _d2dBitmapTest;
void Init() {
	WNDCLASSW wndCls{};
	wndCls.lpszClassName = L"MyWindow";
	wndCls.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {return DefWindowProc(hwnd, msg, wp, lp); };

	RegisterClassW(&wndCls);

	hwnd = CreateWindowExW(0, L"MyWindow", L"Èü²©Ö®»ê", WS_OVERLAPPEDWINDOW, 0, 0, 400, 400, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	ID2D1Factory* _d2dFactory;
	D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &_d2dFactory);

	_d2dFactory->CreateHwndRenderTarget(
		D2D1::RenderTargetProperties(),
		D2D1::HwndRenderTargetProperties(hwnd, D2D1::SizeU(400, 400)),
		&_hwndRenderTarget);

	IWICImagingFactory* _wicImagingFactory;

	CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, (LPVOID*)&_wicImagingFactory);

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

	_hwndRenderTarget->CreateBitmapFromWicBitmap(_wicFormatConverter, &_d2dBitmapTest);
}

int main() {
	Init();

	ID2D1BitmapRenderTarget* _bitmapRenderTargetBuffer;
	_hwndRenderTarget->CreateCompatibleRenderTarget(D2D1::SizeF(400, 400), &_bitmapRenderTargetBuffer);

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		_bitmapRenderTargetBuffer->BeginDraw();
		_bitmapRenderTargetBuffer->DrawBitmap(_d2dBitmapTest, { 0,0,400,400 }, 1, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
		_bitmapRenderTargetBuffer->EndDraw();
		
		ID2D1Bitmap* _d2dBitmapBufferContent;
		_bitmapRenderTargetBuffer->GetBitmap(&_d2dBitmapBufferContent);
		
		RECT wndRect;
		GetClientRect(hwnd, &wndRect);
		_hwndRenderTarget->Resize(D2D1::SizeU(wndRect.right, wndRect.bottom));
		
		_hwndRenderTarget->BeginDraw();
		_hwndRenderTarget->DrawBitmap(_d2dBitmapBufferContent, D2D1::RectF(0, 0, wndRect.right, wndRect.bottom), 1, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
		_hwndRenderTarget->EndDraw();
	};
}