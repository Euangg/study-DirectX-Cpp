#include<d3d9.h>
#pragma comment(lib,"d3d9.lib")
#include<d3dx9.h>
#pragma comment(lib,"d3dx9.lib")
#pragma comment(lib,"Winmm.lib")
#include<tchar.h>

#define SAFE_RELEASE(p){if(p){(p)->Release();(p)=nullptr;}}

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void Direct3D_Init(HWND);
void Objects_Init(HWND);
void Direct3D_Render(HWND);
void Direct3D_CleanUp();

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nShowCmd) {
	WNDCLASSEX wndClass = { 0 };
	wndClass.cbSize = sizeof(WNDCLASSEX);
	wndClass.style = CS_HREDRAW | CS_VREDRAW;
	wndClass.lpfnWndProc = WndProc;
	wndClass.cbClsExtra = 0;
	wndClass.cbWndExtra = 0;
	wndClass.hInstance = hInstance;
	wndClass.hIcon = (HICON)::LoadImageW(NULL, L"icon.ico", IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_LOADFROMFILE);
	wndClass.hCursor = LoadCursor(NULL, IDC_ARROW);
	wndClass.hbrBackground = (HBRUSH)GetStockObject(GRAY_BRUSH);
	wndClass.lpszMenuName = NULL;
	wndClass.lpszClassName = L"XWindow";

	if (!RegisterClassExW(&wndClass))return -1;

	HWND hwnd = CreateWindowW(L"XWindow", L"XD3D", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
		800, 600, NULL, NULL, hInstance, NULL);

	//D3D资源初始化
	Direct3D_Init(hwnd);


	ShowWindow(hwnd, nShowCmd);
	UpdateWindow(hwnd);

	MSG msg = { 0 };
	while (msg.message != WM_QUIT) {
		if (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) {
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
		else {
			Direct3D_Render(hwnd);
		}
	}

	UnregisterClassW(L"XWindow", hInstance);
}


LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
	switch (message) {
	case WM_PAINT:
		Direct3D_Render(hwnd);
		ValidateRect(hwnd, NULL);
		break;
	case WM_KEYDOWN:
		if (wParam == VK_ESCAPE)DestroyWindow(hwnd);
		break;
	case WM_DESTROY:
		Direct3D_CleanUp();
		PostQuitMessage(0);
		break;
	default:
		return DefWindowProcW(hwnd, message, wParam, lParam);
		break;
	}
	return 0;
}

IDirect3DDevice9* _d3dDevice;
void Direct3D_Init(HWND hwnd) {
	//1.创接口
	LPDIRECT3D9 _d3d = Direct3DCreate9(D3D_SDK_VERSION);
	if (_d3d == nullptr)return;
	//2.取设备
	D3DCAPS9 caps;
	_d3d->GetDeviceCaps(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &caps);
	int vp = 0;
	if (caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT)vp = D3DCREATE_HARDWARE_VERTEXPROCESSING;
	else vp = D3DCREATE_SOFTWARE_VERTEXPROCESSING;
	//3.填内容
	D3DPRESENT_PARAMETERS d3dpp;
	ZeroMemory(&d3dpp, sizeof(d3dpp));
	d3dpp.BackBufferWidth = 800;
	d3dpp.BackBufferHeight = 600;
	d3dpp.BackBufferFormat = D3DFMT_A8R8G8B8;
	d3dpp.BackBufferCount = 1;
	d3dpp.MultiSampleType = D3DMULTISAMPLE_NONE;
	d3dpp.MultiSampleQuality = 0;
	d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	d3dpp.hDeviceWindow = hwnd;
	d3dpp.Windowed = true;
	d3dpp.EnableAutoDepthStencil = true;
	d3dpp.AutoDepthStencilFormat = D3DFMT_D24S8;
	d3dpp.Flags = 0;
	d3dpp.FullScreen_RefreshRateInHz = 0;
	d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
	//4.创设备	
	_d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd, vp, &d3dpp, &_d3dDevice);

	SAFE_RELEASE(_d3d);

	Objects_Init(hwnd);
};

float Get_FPS() {
	static float fps = 0;
	static int frameCount = 0;
	static float currentTime = 0.f;
	static float lastTime = 0.f;

	frameCount++;
	currentTime = timeGetTime() * 0.001f;

	if (currentTime - lastTime > 1.0f) {
		fps = (float)frameCount / (currentTime - lastTime);
		lastTime = currentTime;
		frameCount = 0;
	}
	return fps;
}
float fps = 0.f;
wchar_t strFps[50];

//顶点、索引缓存1/4.设计顶点格式
struct sVertex {
	float x, y, z, rhw;
	DWORD color;
};
#define D3DFVF_CUSTOMVERTEX (D3DFVF_XYZRHW|D3DFVF_DIFFUSE)

ID3DXFont* _font = nullptr;
LPDIRECT3DVERTEXBUFFER9 _vertexBuffer = nullptr;
LPDIRECT3DINDEXBUFFER9 _indexBuffer = nullptr;

void Objects_Init(HWND hwnd) {
	D3DXCreateFontW(_d3dDevice, 36, 0, 0, 1, false, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
		DEFAULT_QUALITY, 0, L"微软雅黑", &_font);
	srand(timeGetTime());

	//顶点、索引缓存2/4.创建顶点和索引缓存
	_d3dDevice->CreateVertexBuffer(18 * sizeof(sVertex), 0, D3DFVF_CUSTOMVERTEX,
		D3DPOOL_DEFAULT, &_vertexBuffer, NULL);

	_d3dDevice->CreateIndexBuffer(48 * sizeof(WORD), 0, D3DFMT_INDEX16,
		D3DPOOL_DEFAULT, &_indexBuffer, NULL);

	//顶点、索引缓存3/4.访问顶点缓存和索引缓存
	sVertex vertices[17];
	vertices[0].x = 400;
	vertices[0].y = 10;
	vertices[0].z = 0.0f;
	vertices[0].rhw = 1.0f;
	vertices[0].color = 0x8b00ff;
	for (int i = 0; i < 16; i++) {
		vertices[i + 1].x = 250 * sin(i * 3.14159 / 8.0) + 400;
		vertices[i + 1].y = -250 * cos(i * 3.14159 / 8.0) + 300;
		vertices[i + 1].z = 0.0f;
		vertices[i + 1].rhw = 1.0;
		vertices[i + 1].color = 0xffd91c;
	}
	//填充顶点缓冲区
	void* _vertices;
	_vertexBuffer->Lock(0, sizeof(vertices), &_vertices, 0);
	memcpy(_vertices, vertices, sizeof(vertices));
	_vertexBuffer->Unlock();
	//索引数组设置
	WORD indices[] = { 0,1,2,0,2,3,0,3,4,0,4,5,0,5,6,0,6,7,0,7,8,0,8,9,0,9,10,
		0,10,11,0,11,12,0,12,13,0,13,14,0,14,15,0,15,16,0,16,1 };
	//填充索引数据
	void* _indices = nullptr;
	_indexBuffer->Lock(0, 0, &_indices, 0);
	memcpy(_indices, indices, sizeof(indices));
	_indexBuffer->Unlock();
};



void Direct3D_Render(HWND hwnd) {
	//1.清屏
	_d3dDevice->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 0, 0), 1.0f, 0);
	//2.声明开始绘制
	_d3dDevice->BeginScene();
	//3.绘制
	_d3dDevice->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);

	//顶点、索引缓存4/4.绘制
	_d3dDevice->SetStreamSource(0, _vertexBuffer, 0, sizeof(sVertex));
	_d3dDevice->SetFVF(D3DFVF_CUSTOMVERTEX);
	_d3dDevice->SetIndices(_indexBuffer);
	//_d3dDevice->DrawPrimitive(D3DPT_TRIANGLELIST, 0, 2);
	_d3dDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, 17, 0, 16);

	RECT formatRect;
	GetClientRect(hwnd, &formatRect);
	int charCount = swprintf_s(strFps, 20, L"FPS:%0.3f", Get_FPS());
	_font->DrawTextW(NULL, strFps, charCount, &formatRect, DT_TOP | DT_RIGHT, D3DCOLOR_XRGB(255, 39, 136));

	//4.声明结束绘制
	_d3dDevice->EndScene();
	//5.翻转显示
	_d3dDevice->Present(NULL, NULL, NULL, NULL);
};
void Direct3D_CleanUp() {
	SAFE_RELEASE(_indexBuffer);
	SAFE_RELEASE(_vertexBuffer);
	SAFE_RELEASE(_font);
	SAFE_RELEASE(_d3dDevice);
};