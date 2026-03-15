#include<Windows.h>
#include<string>
#include<d2d1.h>
#pragma comment(lib,"d2d1.lib")
#include<wincodec.h>
#pragma comment(lib,"windowscodecs.lib")

LRESULT __stdcall MessageProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
	switch (msg) {
	case WM_QUIT:
	case WM_CLOSE:
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	}
	return DefWindowProcW(hwnd, msg, wp, lp);
}

void Update();
void RenderBitmap();


HWND hwnd_;
HDC dc_;

ID2D1Factory* _D2DFactory_ = nullptr;//D2D工厂
ID2D1HwndRenderTarget* _hwndRenderTarget_ = nullptr;//渲染目标（指定窗口DC和区域）

ID2D1SolidColorBrush* _solidColorBrush_ = nullptr;//颜色画刷
ID2D1BitmapBrush* _bitmapBrush_bitmapRenderTarget_ = nullptr;

ID2D1StrokeStyle* _strokeStyle_ = nullptr;

ID2D1Bitmap* _bitmap_ = nullptr;

IWICImagingFactory* _imagingFactory_ = nullptr;
IWICBitmapDecoder* _bitmapDecoder_ = nullptr;
IWICBitmapFrameDecode* _bitmapFrameDecode_ = nullptr;
IWICFormatConverter* _formatConverter_ = nullptr;


D2D1_COLOR_F cCrimson = D2D1::ColorF(D2D1::ColorF::Crimson);
D2D1_COLOR_F cBlack = D2D1::ColorF(D2D1::ColorF::Black);
D2D1_COLOR_F cWhite = D2D1::ColorF(D2D1::ColorF::White);
D2D1_COLOR_F cRed = D2D1::ColorF(D2D1::ColorF::Red);
D2D1_COLOR_F cBlue = D2D1::ColorF(D2D1::ColorF::Blue);
D2D1_COLOR_F cChartreuse = D2D1::ColorF(D2D1::ColorF::Chartreuse);


void Init() {
	//初始化D2D工厂
	HRESULT res = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &_D2DFactory_);
	if (res != S_OK) {
		MessageBox(NULL, L"D2D1CreateFactory失败！", L"Err", 0);
		return;
	}

	//初始化渲染目标
	res = _D2DFactory_->CreateHwndRenderTarget(D2D1::RenderTargetProperties(),
		D2D1::HwndRenderTargetProperties(hwnd_, D2D1::SizeU(320, 180)),//不管给多大都会画满
		&_hwndRenderTarget_);
	if (res != S_OK) {
		MessageBox(NULL, L"CreateHwndRenderTarget失败！", L"Err", 0);
		return;
	}
	_hwndRenderTarget_->SetAntialiasMode(D2D1_ANTIALIAS_MODE::D2D1_ANTIALIAS_MODE_ALIASED);

	//初始化画刷
	res = _hwndRenderTarget_->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 1), &_solidColorBrush_);
	if (res != S_OK) {
		MessageBox(NULL, L"CreateSolidColorBrush失败！", L"Err", 0);
		return;
	}

	D2D1_STROKE_STYLE_PROPERTIES strokeStylePro = D2D1::StrokeStyleProperties(
		D2D1_CAP_STYLE::D2D1_CAP_STYLE_ROUND,
		D2D1_CAP_STYLE::D2D1_CAP_STYLE_ROUND,
		D2D1_CAP_STYLE::D2D1_CAP_STYLE_ROUND,
		D2D1_LINE_JOIN::D2D1_LINE_JOIN_BEVEL,
		10.0f,
		D2D1_DASH_STYLE::D2D1_DASH_STYLE_CUSTOM,
		0.0f
	);
	float dashes[] = { 100.0f, 200.0f, 50.0f, 3.0f, 2.0f, 2.0f };
	_D2DFactory_->CreateStrokeStyle(strokeStylePro, dashes, 6, &_strokeStyle_);

	//初始化WIC工厂
	res = CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, (LPVOID*)&_imagingFactory_);
	if (res != S_OK) {
		MessageBox(NULL, L"CoCreateInstance失败！", L"Err", 0);
		return;
	}

	res = _imagingFactory_->CreateFormatConverter(&_formatConverter_);
	if (res != S_OK) {
		MessageBox(NULL, L"CreateFormatConverter失败！", L"Err", 0);
		return;
	}

	res=_imagingFactory_->CreateDecoderFromFilename(L"res/3.jpeg", nullptr,//指定特定解码器
		GENERIC_READ, WICDecodeOptions::WICDecodeMetadataCacheOnLoad, &_bitmapDecoder_);
	if (res != S_OK) {
		MessageBox(NULL, L"CreateDecoderFromFilename失败！", L"Err", 0);
		return;
	}
	res = _bitmapDecoder_->GetFrame(0,&_bitmapFrameDecode_);
	if (res != S_OK) {
		MessageBox(NULL, L"GetFrame失败！", L"Err", 0);
		return;
	}

	_formatConverter_->Initialize(_bitmapFrameDecode_, GUID_WICPixelFormat32bppPBGRA,
		WICBitmapDitherType::WICBitmapDitherTypeNone, nullptr, 0.0,
		WICBitmapPaletteType::WICBitmapPaletteTypeCustom);
	
	//res = _bitmapRenderTarget_->CreateBitmapFromWicBitmap(_formatConverter_, &_bitmap_);
	res = _hwndRenderTarget_->CreateBitmapFromWicBitmap(_formatConverter_, &_bitmap_);
	if (res != S_OK) {
		MessageBox(NULL, L"CreateBitmapFromWicBitmap失败！", L"Err", 0);
		return;
	}
}

int __stdcall WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
	//创建窗口部分
	{
		WNDCLASSEX wnd;//准备WNDCLASSEX
		ZeroMemory(&wnd, sizeof(WNDCLASSEX));//清空WNDCLASS内存空间，准备填写
		wnd.cbSize = sizeof(WNDCLASSEX);
		wnd.hCursor = LoadCursor(NULL, IDC_ARROW);
		wnd.cbClsExtra = 0;
		wnd.cbWndExtra = 0;
		wnd.hInstance = hInstance;
		wnd.lpszClassName = L"XClass";//窗口类名
		wnd.style = CS_HREDRAW | CS_VREDRAW;
		wnd.hbrBackground = (HBRUSH)COLOR_WINDOW;
		wnd.lpfnWndProc = MessageProc;//回调过程

		if (!RegisterClassExW(&wnd)) {
			MessageBox(NULL, L"register window class failed", L"err", MB_OK);
		}

		RECT rect = { 0,0,1600,900 };//准备生成窗口尺寸，预设定绘图区尺寸（单位像素）
		AdjustWindowRectEx(&rect, WS_OVERLAPPEDWINDOW, FALSE, WS_EX_OVERLAPPEDWINDOW);//根据绘图区尺寸生成窗口尺寸

		hwnd_ = CreateWindowEx(WS_EX_OVERLAPPEDWINDOW, L"XClass", L"窗口程序", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
			rect.right - rect.left, rect.bottom - rect.top, NULL, NULL, hInstance, 0);
		dc_ = GetDC(hwnd_);

		if (!hwnd_) {
			MessageBox(NULL, L"create window failed", L"err", MB_OK);
			return 0;
		};

		ShowWindow(hwnd_, SW_SHOW);//显示窗口
		UpdateWindow(hwnd_);//刷新窗口
		SetFocus(hwnd_);//聚焦窗口
	};
	Init();
	MSG msg = { 0 };//准备接收消息
	msg.message = WM_NULL;//清空消息内容
	while (msg.message != WM_QUIT) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {//从消息队列中获取消息（非阻塞式）
			TranslateMessage(&msg);//转换消息
			DispatchMessage(&msg);//分发消息到窗口过程（把消息传递给Windows，由Windows调用窗口过程，窗口过程处理消息）
		}
		else {/////////////////////////////////////////////////////////////主程序循环
			Update();
			RenderBitmap();
		}
	}
	return 0;
}


void Update() {
	
};

std::wstring testWstr = L"Hello World, this is a little studio";

void RenderBitmap() {
	{
		_hwndRenderTarget_->BeginDraw();
		_hwndRenderTarget_->Clear(cRed);
		D2D1_RECT_F destrect = { 0,0,300,150 };
		_hwndRenderTarget_->DrawBitmap(_bitmap_, destrect, 1,
			D2D1_BITMAP_INTERPOLATION_MODE::D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR); 
		_hwndRenderTarget_->EndDraw();
	}
}