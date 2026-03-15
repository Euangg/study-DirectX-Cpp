#include<Windows.h>
#include<string>
#include<d2d1.h>
#pragma comment(lib,"d2d1.lib")
#include<dwrite.h>
#pragma comment(lib,"dwrite.lib")

LRESULT __stdcall MessageProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
	switch (msg) {
	case WM_QUIT:
	case WM_CLOSE:
	case WM_DESTROY:
		//SteamAPI_Shutdown();
		PostQuitMessage(0);
		break;
	}
	return DefWindowProcW(hwnd, msg, wp, lp);
}

void Update();
void Render();

D2D1_COLOR_F cCrimson = D2D1::ColorF(D2D1::ColorF::Crimson);
D2D1_COLOR_F cChartreuse = D2D1::ColorF(D2D1::ColorF::Chartreuse);
D2D1_COLOR_F cBlack = D2D1::ColorF(D2D1::ColorF::Black);
D2D1_COLOR_F cWhite = D2D1::ColorF(D2D1::ColorF::White);
D2D1_COLOR_F cRed = D2D1::ColorF(D2D1::ColorF::Red);

HWND hwnd_;

ID2D1Factory* _D2DFactory_ = nullptr;//D2D工厂
ID2D1HwndRenderTarget* _hwndRenderTarget_ = nullptr;//渲染目标（指定窗口DC和区域）

ID2D1BitmapRenderTarget* _bitmapRenderTarget_ = nullptr;
ID2D1SolidColorBrush* _solidColorBrush_ = nullptr;//颜色画刷

IDWriteFactory* _DWriteFactory_ = nullptr;//文字工厂


int __stdcall WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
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

		RECT rect = { 0,0,1600,1080 };//准备生成窗口尺寸，预设定绘图区尺寸（单位像素）
		AdjustWindowRectEx(&rect, WS_OVERLAPPEDWINDOW, FALSE, WS_EX_OVERLAPPEDWINDOW);//根据绘图区尺寸生成窗口尺寸

		hwnd_ = CreateWindowEx(WS_EX_OVERLAPPEDWINDOW, L"XClass", L"窗口程序", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
			rect.right - rect.left, rect.bottom - rect.top, NULL, NULL, hInstance, 0);

		if (!hwnd_) {
			MessageBox(NULL, L"create window failed", L"err", MB_OK);
			return 0;
		};

		ShowWindow(hwnd_, SW_SHOW);//显示窗口
		UpdateWindow(hwnd_);//刷新窗口
		SetFocus(hwnd_);//聚焦窗口
	}

	//初始化D2D工厂
	HRESULT res = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &_D2DFactory_);
	if (res != S_OK) {
		MessageBox(NULL, L"D2D1CreateFactory失败！", L"Err", 0);
		return 0;
	}

	//初始化文字工厂
	res = DWriteCreateFactory(DWRITE_FACTORY_TYPE::DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&_DWriteFactory_));
	if (res != S_OK) {
		MessageBox(NULL, L"DWriteCreateFactory失败！", L"Err", 0);
		return 0;
	}

	//初始化渲染目标
	res = _D2DFactory_->CreateHwndRenderTarget(D2D1::RenderTargetProperties(),
		D2D1::HwndRenderTargetProperties(hwnd_, D2D1::SizeU(1600, 1080)),
		&_hwndRenderTarget_);
	if (res != S_OK) {
		MessageBox(NULL, L"CreateHwndRenderTarget失败！", L"Err", 0);
		return 0;
	}

	//创建渲染图层
	_hwndRenderTarget_->CreateCompatibleRenderTarget(&_bitmapRenderTarget_);

	//初始化图层画刷
	res = _bitmapRenderTarget_->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 0), &_solidColorBrush_);
	if (res != S_OK) {
		MessageBox(NULL, L"CreateSolidColorBrush失败！", L"Err", 0);
		return 0;
	}

	MSG msg = { 0 };//准备接收消息
	msg.message = WM_NULL;//清空消息内容
	while (msg.message != WM_QUIT) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {//从消息队列中获取消息（非阻塞式）
			TranslateMessage(&msg);//转换消息
			DispatchMessage(&msg);//分发消息到窗口过程（把消息传递给Windows，由Windows调用窗口过程，窗口过程处理消息）
		}
		else {/////////////////////////////////////////////////////////////主程序循环
			Update();
			Render();
		}
	}

	return 0;
}

void Update() {

}

std::wstring testWstr = L"Hello World, This's a little STUDIO.熙来攘往，目之所及。1234567890";
double hdis = 58;
void Render() {
	_bitmapRenderTarget_->BeginDraw();
	D2D_POINT_2F pos = { 5,5 };
	DWRITE_GLYPH_RUN glyphRun;
	//glyphRun.bidiLevel
	glyphRun.fontEmSize = 50;

	IDWriteFontFace* _fontFace;
	_DWriteFactory_->CreateFontFace(DWRITE_FONT_FACE_TYPE::DWRITE_FONT_FACE_TYPE_BITMAP,0)
	glyphRun.fontFace;
	_solidColorBrush_->SetColor(cChartreuse);
	_bitmapRenderTarget_->DrawGlyphRun(pos,&glyphRun,_solidColorBrush_);
	_bitmapRenderTarget_->EndDraw();

	_hwndRenderTarget_->BeginDraw();
	ID2D1Bitmap* _bitmap = nullptr;
	_bitmapRenderTarget_->GetBitmap(&_bitmap);
	_hwndRenderTarget_->DrawBitmap(_bitmap);
	_bitmap->Release();
	_hwndRenderTarget_->EndDraw();
}