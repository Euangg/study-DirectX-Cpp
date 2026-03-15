#include<Windows.h>//里面有#define WM_USER，必须在Keyboard.h和Mouse.h之前
#include<Keyboard.h>
#include<Mouse.h>
#include<iostream>
using namespace std;

DirectX::Keyboard keyboard;
DirectX::Keyboard::KeyboardStateTracker trackerKeyboard;
DirectX::Mouse mouse;
DirectX::Mouse::ButtonStateTracker trackerMouse;
int main(){
	WNDCLASSW wndCls{};
	wndCls.lpszClassName = L"MyWindow";
	wndCls.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {
		switch (msg){
		case WM_KEYDOWN:
		case WM_KEYUP:
			DirectX::Keyboard::ProcessMessage(msg, wp, lp);
			break;
		case WM_LBUTTONDOWN:
		case WM_LBUTTONUP:
		case WM_RBUTTONDOWN:
		case WM_RBUTTONUP:
		case WM_MBUTTONDOWN:
		case WM_MBUTTONUP:
		case WM_XBUTTONDOWN:
		case WM_XBUTTONUP:
			DirectX::Mouse::ProcessMessage(msg, wp, lp);
			break;
		}
		return DefWindowProcW(hwnd, msg, wp, lp);
	};
	RegisterClassW(&wndCls);
	HWND hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 1000, 1000, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	while (1) {
		MSG msg{};
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
		auto ks = keyboard.GetState();
		trackerKeyboard.Update(ks);
		auto ms = mouse.GetState();
		trackerMouse.Update(ms);
		//W是否按住
		if (ks.W)cout << "W down" << endl;
		//S按下和释放的瞬间
		if (trackerKeyboard.pressed.S)cout << "S pressed" << endl;
		if (trackerKeyboard.released.S)cout << "S released" << endl;
		//鼠标左键是否按住
		if (ms.leftButton)cout << "Mouse Left down" << endl;
		//鼠标右键按下和释放的瞬间
		if(trackerMouse.rightButton==DirectX::Mouse::ButtonStateTracker::PRESSED)cout << "Mouse Right pressed" << endl;
		if(trackerMouse.rightButton==DirectX::Mouse::ButtonStateTracker::RELEASED)cout << "Mouse Right released" << endl;
		//按空格，清空控制台输出
		if (GetAsyncKeyState(VK_SPACE))system("cls");
	}
}