#include"pch.h"
#include"StarField.h"

HWND hwnd;
IDirect3DDevice9* _d3dDevice = nullptr;

void Update();
void Render();

LRESULT __stdcall GameWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
	switch (msg){
	case WM_CLOSE:
	case WM_DESTROY:
	case WM_QUIT:PostQuitMessage(0); break;
	}
	return DefWindowProcW(hwnd, msg, wp, lp);
}
bool CreateGameWindow() {
	WNDCLASS wc = { 0 };
	wc.lpszClassName = L"XD3D";
	wc.lpfnWndProc = GameWndProc;
	wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
	ATOM hr=RegisterClassW(&wc);

	hwnd = CreateWindowW(L"XD3D", L"Test", WS_SYSMENU, 0, 0,
		800, 600, 0, 0, 0, 0);
	if (!hwnd)return false;

	ShowWindow(hwnd, SW_SHOWDEFAULT);
	return true;
}
bool InitD3D9() {
	IDirect3D9* _d3d = Direct3DCreate9(D3D_SDK_VERSION);

	D3DDISPLAYMODE displayMode;
	_d3d->GetAdapterDisplayMode(0, &displayMode);

	D3DPRESENT_PARAMETERS d3dpp = {0};
	d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	d3dpp.Windowed = TRUE;
	d3dpp.BackBufferFormat = displayMode.Format;				//非关键参数？
	d3dpp.hDeviceWindow = hwnd;									//非关键参数?
	d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;	//非关键参数?
	d3dpp.BackBufferCount = 1;									//非关键参数?
	d3dpp.EnableAutoDepthStencil = TRUE;						//非关键参数?
	d3dpp.AutoDepthStencilFormat = D3DFMT_D16;					//非关键参数?
	

	_d3d->CreateDevice(0, D3DDEVTYPE_HAL, hwnd, D3DCREATE_HARDWARE_VERTEXPROCESSING, &d3dpp, &_d3dDevice);
	if(!_d3dDevice)
		_d3d->CreateDevice(0, D3DDEVTYPE_HAL, hwnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &d3dpp, &_d3dDevice);
	if (!_d3dDevice)return false;

	

	return true;
}
int __stdcall WinMain(HINSTANCE hinstance, HINSTANCE, LPSTR, int nCmdShow) {
	if (!CreateGameWindow())return -1;
	if (!InitD3D9())return -1;
	nStarField::Create();
	nStarField::Init();

	MSG msg = { 0 };
	while (msg.message != WM_QUIT) {
		if (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) {
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
		else {
			Update();
			_d3dDevice->BeginScene();
			Render();
			_d3dDevice->EndScene();
			_d3dDevice->Present(0,0,0,0);
		}
	}

	return 0;
}

void Update(){

}
void Render(){
	_d3dDevice->Clear(0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0x000000, 1, 0);
	nStarField::Render();
}