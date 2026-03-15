#include<Windows.h>//里面#define WM_USER，必须在Mouse.h之前
#include<Mouse.h>
#include<iostream>
using namespace std;

DirectX::Mouse mouse;
int main() {
	WNDCLASSW wndCls{};
	wndCls.lpszClassName = L"MyWindow";
	wndCls.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {
		switch (msg) {
		case WM_MOUSEWHEEL:
		case WM_MOUSEMOVE:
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

		auto ms = mouse.GetState();

		system("cls");
		//显示鼠标的位置（相对于窗口，鼠标在窗口左上为0,0）、滚轮位置
		cout << "mouse position:" << ms.x << "," << ms.y << "," << ms.scrollWheelValue << endl;
		Sleep(10);
	}
}