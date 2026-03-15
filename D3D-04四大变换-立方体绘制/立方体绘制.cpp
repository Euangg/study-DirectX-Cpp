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
	//设置渲染状态
	_d3dDevice->SetRenderState(D3DRS_LIGHTING, false);//关闭光照
	_d3dDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);//开启背面消隐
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
	float x, y, z;
	DWORD color;
};
#define D3DFVF_CUSTOMVERTEX (D3DFVF_XYZ|D3DFVF_DIFFUSE)

ID3DXFont* _font = nullptr;
LPDIRECT3DVERTEXBUFFER9 _vertexBuffer = nullptr;
LPDIRECT3DINDEXBUFFER9 _indexBuffer = nullptr;

void Objects_Init(HWND hwnd) {
	D3DXCreateFontW(_d3dDevice, 36, 0, 0, 1, false, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
		DEFAULT_QUALITY, 0, L"微软雅黑", &_font);
	srand(timeGetTime());

	//顶点、索引缓存2/4.创建顶点和索引缓存
	_d3dDevice->CreateVertexBuffer(8 * sizeof(sVertex), 0, D3DFVF_CUSTOMVERTEX,
		D3DPOOL_DEFAULT, &_vertexBuffer, NULL);

	_d3dDevice->CreateIndexBuffer(36 * sizeof(WORD), 0, D3DFMT_INDEX16,
		D3DPOOL_DEFAULT, &_indexBuffer, NULL);

	//顶点、索引缓存3/4.访问顶点缓存和索引缓存
	sVertex vertices[] = {
		
		{-20.f,20.f,-20.f,0xFF0000},
		{-20.f,20.f,20.f,0xff8c00},
		{20.f,20.f,20.f,0xffff00},
		{20.f,20.f,-20.f,0x36bf36},
		{-20.f,-20.f,-20.f,0xafeeee},
		{-20.f,-20.f,20.f,0x0033ff},
		{20.f,-20.f,20.f,0x8b00ff},
		{20.f,-20.f,-20.f,0xFFFFFF},
	};
	//填充顶点缓冲区
	void* _vertices;
	_vertexBuffer->Lock(0, sizeof(vertices), &_vertices, 0);
	memcpy(_vertices, vertices, sizeof(vertices));
	_vertexBuffer->Unlock();	
	//填充索引数据
	WORD* _indices = nullptr;
	_indexBuffer->Lock(0, 0, (void**)&_indices, 0);
	
	//顶面
	_indices[0] = 0, _indices[1] = 1, _indices[2] = 2;
	_indices[3] = 0, _indices[4] = 2, _indices[5] = 3;
	//正面
	_indices[6] = 0, _indices[7] = 3, _indices[8] = 7;
	_indices[9] = 0, _indices[10] = 7, _indices[11] = 4;
	//左侧
	_indices[12] = 0, _indices[13] = 4, _indices[14] = 5;
	_indices[15] = 0, _indices[16] = 5, _indices[17] = 1;
	//右侧
	_indices[18] = 2, _indices[19] = 6, _indices[20] = 7;
	_indices[21] = 2, _indices[22] = 7, _indices[23] = 3;
	//背面
	_indices[24] = 2, _indices[25] = 5, _indices[26] = 6;
	_indices[27] = 2, _indices[28] = 1, _indices[29] = 5;
	//底面
	_indices[30] = 4, _indices[31] = 6, _indices[32] = 5;
	_indices[33] = 4, _indices[34] = 7, _indices[35] = 6;
	
	_indexBuffer->Unlock();

	
};

void Matrix_Set() {
	//四大变换1.世界变换
	D3DXMATRIX matWorld, Rx, Ry, Rz;
	D3DXMatrixIdentity(&matWorld);//单位化世界矩阵
	D3DXMatrixRotationX(&Rx, D3DX_PI * (::timeGetTime() / 1000.f));//绕x轴旋转
	D3DXMatrixRotationY(&Ry, D3DX_PI * (::timeGetTime() / 1000.f / 2));//绕y轴旋转
	D3DXMatrixRotationZ(&Rz, D3DX_PI * (::timeGetTime() / 1000.f / 3));//绕z轴旋转
	matWorld = Rx * Ry * Rz * matWorld;//得到最终的组合矩阵
	_d3dDevice->SetTransform(D3DTS_WORLD, &matWorld);//设置世界变换矩阵

	//四大变化2.取景变换
	D3DXMATRIX matView;
	D3DXVECTOR3 vEye(0.f, 0.f, -200.f);//摄像机位置
	D3DXVECTOR3 vAt(0.f, 0.f, 0.f);//观察点位置
	D3DXVECTOR3 vUp(0.f, 1.f, 0.f);//向上的向量
	D3DXMatrixLookAtLH(&matView, &vEye, &vAt, &vUp);//计算出取景变换矩阵
	_d3dDevice->SetTransform(D3DTS_VIEW, &matView);//应用取景变换矩阵

	//四大变换3.投影变换
	D3DXMATRIX matProj;
	D3DXMatrixPerspectiveFovLH(&matProj, D3DX_PI / 4.f, 1.f, 1.f, 1000.f);
	_d3dDevice->SetTransform(D3DTS_PROJECTION, &matProj);

	//四大变换4.视口变换
	D3DVIEWPORT9 vp;
	vp.X = 0;//表示视口相对于窗口的X坐标
	vp.Y = 0;//表示视口相对于窗口的Y坐标
	vp.Width = 800;
	vp.Height = 600;
	vp.MinZ = 0.f;
	vp.MaxZ = 1.f;
	_d3dDevice->SetViewport(&vp);
}


void Direct3D_Render(HWND hwnd) {
	
	//1.清屏
	_d3dDevice->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, (D3DCOLOR)0xb399ff, 1.0f, 0);
	//2.声明开始绘制
	_d3dDevice->BeginScene();
	//3.绘制
	//_d3dDevice->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
	Matrix_Set();

	//根据按键设置填充模式
	if (GetAsyncKeyState(0x31) & 0x8000f)
		_d3dDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
	if (GetAsyncKeyState(0x32) & 0x8000f)
		_d3dDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);

	//顶点、索引缓存4/4.绘制
	_d3dDevice->SetStreamSource(0, _vertexBuffer, 0, sizeof(sVertex));
	_d3dDevice->SetFVF(D3DFVF_CUSTOMVERTEX);
	_d3dDevice->SetIndices(_indexBuffer);
	//_d3dDevice->DrawPrimitive(D3DPT_TRIANGLELIST, 0, 2);
	_d3dDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, 8, 0, 12);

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