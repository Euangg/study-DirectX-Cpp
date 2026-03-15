#include<Windows.h>
#include<string>
#include<d2d1.h>
#pragma comment(lib,"d2d1.lib")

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
void RenderHwnd();
void RenderDc();
void RenderBitmap();


HWND hwnd_;
HDC dc_;

ID2D1Factory* _D2DFactory_ = nullptr;//D2D工厂
ID2D1RenderTarget* _renderTarget_ = nullptr;
ID2D1HwndRenderTarget* _hwndRenderTarget_ = nullptr;//渲染目标（指定窗口DC和区域）
ID2D1BitmapRenderTarget* _bitmapRenderTarget_ = nullptr;
ID2D1DCRenderTarget* _dcRenderTarget_ = nullptr;

ID2D1GdiInteropRenderTarget* _gdiInteropRenderTarget_ = nullptr;


ID2D1SolidColorBrush* _solidColorBrush_hwndRenderTarget_ = nullptr;//颜色画刷
ID2D1SolidColorBrush* _solidColorBrush_dcRenderTarget_ = nullptr;//颜色画刷
ID2D1SolidColorBrush* _solidColorBrush_bitmapRenderTarget_ = nullptr;//颜色画刷

D2D1_COLOR_F cCrimson = D2D1::ColorF(D2D1::ColorF::Crimson);
D2D1_COLOR_F cBlack = D2D1::ColorF(D2D1::ColorF::Black);
D2D1_COLOR_F cWhite = D2D1::ColorF(D2D1::ColorF::White);
D2D1_COLOR_F cRed = D2D1::ColorF(D2D1::ColorF::Red);
D2D1_COLOR_F cBlue = D2D1::ColorF(D2D1::ColorF::Blue);
D2D1_COLOR_F cChartreuse = D2D1::ColorF(D2D1::ColorF::Chartreuse);

D2D1_COLOR_F backC;

int __stdcall WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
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

	//初始化D2D工厂
	HRESULT res = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &_D2DFactory_);
	if (res != S_OK) {
		MessageBox(NULL, L"D2D1CreateFactory失败！", L"Err", 0);
		return 0;
	}

	//初始化渲染目标
	res = _D2DFactory_->CreateHwndRenderTarget(D2D1::RenderTargetProperties(),
		D2D1::HwndRenderTargetProperties(hwnd_, D2D1::SizeU(1600, 900)),//不管给多大都会画满
		&_hwndRenderTarget_);
	if (res != S_OK) {
		MessageBox(NULL, L"CreateHwndRenderTarget失败！", L"Err", 0);
		return 0;
	}
	//_hwndRenderTarget_->SetAntialiasMode(D2D1_ANTIALIAS_MODE::D2D1_ANTIALIAS_MODE_ALIASED);

	D2D1_RENDER_TARGET_PROPERTIES renderTargetProperties = D2D1::RenderTargetProperties(
		D2D1_RENDER_TARGET_TYPE_DEFAULT,
		D2D1::PixelFormat(
			DXGI_FORMAT_B8G8R8A8_UNORM,
			D2D1_ALPHA_MODE_IGNORE),
		0,
		0,
		D2D1_RENDER_TARGET_USAGE_NONE,
		D2D1_FEATURE_LEVEL_DEFAULT
	);
	res = _D2DFactory_->CreateDCRenderTarget(&renderTargetProperties, &_dcRenderTarget_);
	if (res != S_OK) {
		MessageBox(NULL, L"CreateDCRenderTarget失败！", L"Err", 0);
		return 0;
	}
	RECT crect = { 10,10,1280,720 };
	//GetClientRect(hwnd_, &crect);
	_dcRenderTarget_->BindDC(dc_, &crect);

	res = _hwndRenderTarget_->CreateCompatibleRenderTarget({ 10,10 }, &_bitmapRenderTarget_);
	if (res != S_OK) {
		MessageBox(NULL, L"CreateCompatibleRenderTarget失败！", L"Err", 0);
		return 0;
	}
	//_bitmapRenderTarget_->SetAntialiasMode(D2D1_ANTIALIAS_MODE::D2D1_ANTIALIAS_MODE_ALIASED);

	//初始化画刷
	res = _hwndRenderTarget_->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 0), &_solidColorBrush_hwndRenderTarget_);
	if (res != S_OK) {
		MessageBox(NULL, L"CreateSolidColorBrush失败！", L"Err", 0);
		return 0;
	}

	res = _dcRenderTarget_->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 0), &_solidColorBrush_dcRenderTarget_);
	if (res != S_OK) {
		MessageBox(NULL, L"CreateSolidColorBrush失败！", L"Err", 0);
		return 0;
	}

	res = _bitmapRenderTarget_->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 0), &_solidColorBrush_bitmapRenderTarget_);
	if (res != S_OK) {
		MessageBox(NULL, L"CreateSolidColorBrush失败！", L"Err", 0);
		return 0;
	}

	backC = cRed;

	MSG msg = { 0 };//准备接收消息
	msg.message = WM_NULL;//清空消息内容
	while (msg.message != WM_QUIT) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {//从消息队列中获取消息（非阻塞式）
			TranslateMessage(&msg);//转换消息
			DispatchMessage(&msg);//分发消息到窗口过程（把消息传递给Windows，由Windows调用窗口过程，窗口过程处理消息）
		}
		else {/////////////////////////////////////////////////////////////主程序循环
			Update();
			//RenderHwnd();
			//RenderDc();
			RenderBitmap();
		}
	}

	return 0;
}


void Update() {
	if (GetAsyncKeyState('A')) {
		RECT crect = { 100,100,1110,700 };
		//GetClientRect(hwnd_, &crect);
		_dcRenderTarget_->BindDC(dc_, &crect);//可以重设位置
		backC = cBlue;

		_hwndRenderTarget_->Resize(D2D1::SizeU(160, 90));
	}
};



std::wstring testWstr = L"Hello World, this is a little studio";
void RenderHwnd() {
	_hwndRenderTarget_->BeginDraw();
	_hwndRenderTarget_->Clear(backC);
	_solidColorBrush_hwndRenderTarget_->SetColor(cBlack);
	D2D1_RECT_F rect = { 10,10,150,150 };
	_hwndRenderTarget_->DrawRectangle(rect, _solidColorBrush_hwndRenderTarget_);

	//_hwndRenderTarget_->CreateLinearGradientBrush(,)

	_hwndRenderTarget_->EndDraw();
}

void RenderDc() {
	_dcRenderTarget_->BeginDraw();
	_dcRenderTarget_->Clear(backC);

	D2D1_RECT_F rect = { 10,10,10000,100000 };
	_solidColorBrush_dcRenderTarget_->SetColor(cBlack);
	_dcRenderTarget_->DrawRectangle(rect, _solidColorBrush_dcRenderTarget_);

	_dcRenderTarget_->EndDraw();
}

void RenderBitmap() {
	_bitmapRenderTarget_->BeginDraw();
	_bitmapRenderTarget_->Clear(cRed);
	_solidColorBrush_bitmapRenderTarget_->SetColor(cChartreuse);
	_bitmapRenderTarget_->FillRectangle(D2D1::RectF(0.0f, 0.0f, 10.0f, 1.0f), _solidColorBrush_bitmapRenderTarget_);
	_bitmapRenderTarget_->FillRectangle(D2D1::RectF(0.0f, 0.1f, 1.0f, 10.0f), _solidColorBrush_bitmapRenderTarget_);
	_bitmapRenderTarget_->EndDraw();

	ID2D1Bitmap* _bitmap = nullptr;
	_bitmapRenderTarget_->GetBitmap(&_bitmap);
	
	/*D2D1_BITMAP_BRUSH_PROPERTIES brushProperties =
		D2D1::BitmapBrushProperties(D2D1_EXTEND_MODE_WRAP, D2D1_EXTEND_MODE_WRAP);
	_hwndRenderTarget_->CreateBitmapBrush(_bitmap, brushProperties, ppBitmapBrush);*/

	_hwndRenderTarget_->BeginDraw();
	_hwndRenderTarget_->Clear(cBlack);
	D2D1_RECT_F destrect = { 10,10,100,1000 };
	_hwndRenderTarget_->DrawBitmap(_bitmap, destrect, 1, D2D1_BITMAP_INTERPOLATION_MODE::D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
	_hwndRenderTarget_->EndDraw();

}