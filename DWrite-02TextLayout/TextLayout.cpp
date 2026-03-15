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
	IDWriteTextFormat* _textFormat;
	_dwriteFactory->CreateTextFormat(L"", 0, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
		DWRITE_FONT_STRETCH_NORMAL, 50, L"", &_textFormat);
	
	while (1) {
		MSG msg{};//准备接收消息
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))DispatchMessageW(&msg);
		_d2dDeviceContext->BeginDraw();

		std::wstring testWstr = L"Hello World, this is \na little studio阿巴阿巴";
		D2D1_RECT_F rect{ 500,50,600,150 };
		_solidColorBrush->SetColor(D2D1::ColorF(D2D1::ColorF::Crimson));
		_d2dDeviceContext->DrawRectangle(rect, _solidColorBrush);

		IDWriteTextLayout* _textLayout;
		_dwriteFactory->CreateTextLayout(testWstr.c_str(), testWstr.length(), _textFormat,
			rect.right - rect.left, rect.bottom - rect.top, &_textLayout);
		_textLayout->SetFontSize(20, DWRITE_TEXT_RANGE{ 0,testWstr.length() });
		_textLayout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
		_textLayout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

		_solidColorBrush->SetColor(D2D1::ColorF(D2D1::ColorF::White));
		_d2dDeviceContext->DrawTextLayout({ rect.left,rect.top }, _textLayout, _solidColorBrush);

		//测量文本实际占用矩形区域
		DWRITE_TEXT_METRICS textMetrics;
		_textLayout->GetMetrics(&textMetrics);
		//D2D1_RECT_F rectMetrics = { rect.left,rect.top,rect.left + textMetrics.widthIncludingTrailingWhitespace,rect.top + textMetrics.height };
		//D2D1_RECT_F rectMetrics = { rect.left,rect.top,rect.left + textMetrics.layoutWidth,rect.top + textMetrics.layoutHeight };//原尺寸矩形
		D2D1_RECT_F rectMetrics = { rect.left,rect.top,rect.left + textMetrics.width,rect.top + textMetrics.height };
		_solidColorBrush->SetColor(D2D1::ColorF(D2D1::ColorF::Blue, 0.5f));
		_d2dDeviceContext->DrawRectangle(rectMetrics, _solidColorBrush);

		_textLayout->Release();

		_d2dDeviceContext->EndDraw();
		_dxgiSwapChain->Present(1, 0);
	}
	
}
