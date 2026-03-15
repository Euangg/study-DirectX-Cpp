#include<string>
#include<d2d1_3.h>
#include<dwrite_3.h>
#pragma comment(lib,"d3d10_1.lib")
#pragma comment(lib,"d2d1.lib")
#pragma comment(lib,"dwrite.lib")

int main(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
	WNDCLASSW wndCls{ {}, [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {return DefWindowProc(hwnd, msg, wp, lp); } };
	wndCls.lpszClassName = L"MyWindow";
	RegisterClassW(&wndCls);
	HWND hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 1000 + 16, 600 + 39, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	//DirectX
	ID3D10Device1* _d3dDevice;
	IDXGISwapChain* _dxgiSwapChain;
	DXGI_SWAP_CHAIN_DESC scd{ {0,0,{},DXGI_FORMAT_B8G8R8A8_UNORM},{1},DXGI_USAGE_RENDER_TARGET_OUTPUT,1,hwnd,true };
	D3D10CreateDeviceAndSwapChain1(0, D3D10_DRIVER_TYPE_HARDWARE, 0, D3D10_CREATE_DEVICE_BGRA_SUPPORT,
		D3D10_FEATURE_LEVEL_10_1, D3D10_1_SDK_VERSION, &scd, &_dxgiSwapChain, &_d3dDevice);
	//D2D
	IDXGISurface* _dxgiSurface;
	ID2D1DeviceContext* _d2dDeviceContext;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_dxgiSurface));
	D2D1CreateDeviceContext(_dxgiSurface, D2D1_CREATION_PROPERTIES(), &_d2dDeviceContext);
	ID2D1SolidColorBrush* _solidColorBrush;//颜色画刷
	_d2dDeviceContext->CreateSolidColorBrush({}, &_solidColorBrush);
	//DirectWrite
	IDWriteFactory* _dwriteFactory;
	DWriteCreateFactory(DWRITE_FACTORY_TYPE::DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown**)&_dwriteFactory);

	while (1) {
		MSG msg{};
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))DispatchMessageW(&msg);

		_d2dDeviceContext->BeginDraw();

		D2D1_RECT_F rect{ 10,10,280,110 };
		_solidColorBrush->SetColor(D2D1::ColorF(D2D1::ColorF::Red));
		_d2dDeviceContext->DrawRectangle(rect, _solidColorBrush);

		IDWriteTextFormat* _textFormat;
		_dwriteFactory->CreateTextFormat(L"Cambria", 0, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
			DWRITE_FONT_STRETCH_NORMAL, 20, L"", &_textFormat);
		//_textFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);//设置水平对齐-中心//默认左
		//_textFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);//设置垂直对齐-中心//默认上
		//_textFormat->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);//设置自动换行-不自动换行//默认自动换行

		std::wstring str = L"Hello World, this is a little studio";
		_solidColorBrush->SetColor(D2D1::ColorF(D2D1::ColorF::Red));
		_d2dDeviceContext->DrawTextW(str.c_str(), str.length(), _textFormat, rect, _solidColorBrush);
		_textFormat->Release();

		_d2dDeviceContext->EndDraw();
		_dxgiSwapChain->Present(1, 0);
	}
}

//DWRITE_WORD_WRAPPING_CHARACTER		换行，单词会断
//DWRITE_WORD_WRAPPING_EMERGENCY_BREAK	换行，不断单词
//DWRITE_WORD_WRAPPING_NO_WRAP			单行
//DWRITE_WORD_WRAPPING_WHOLE_WORD		换行，不断单词
//DWRITE_WORD_WRAPPING_WRAP				换行，不断单词