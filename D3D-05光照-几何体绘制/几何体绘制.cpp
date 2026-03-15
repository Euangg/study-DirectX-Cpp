#include<d3d9.h>
#include<d3dx9.h>
#include<tchar.h>

#pragma comment(lib,"winmm.lib")
#pragma comment(lib,"d3d9.lib")
#pragma comment(lib,"d3dx9.lib")

#define WINDOW_WIDTH	800
#define WINDOW_HEIGHT	600
#define SAFE_RELEASE(p){if(p){(p)->Release();(p)=nullptr;}}

//
LPDIRECT3DDEVICE9 _d3dDevice = nullptr;

LPD3DXMESH _teapot = nullptr;
LPD3DXMESH _cube = nullptr;
LPD3DXMESH _sphere = nullptr;
LPD3DXMESH _torus = nullptr;
D3DXMATRIX worldMatrix[4], R;

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
void Direct3D_Init(HWND hwnd);
void Direct3D_Render(HWND hwnd);
void Direct3D_CleanUp();
int __stdcall WinMain(HINSTANCE hInstance,HINSTANCE,LPSTR,int nShowCmd) {
	WNDCLASSEX wndClass = { 0 };						
	wndClass.cbSize = sizeof(WNDCLASSEX);			
	wndClass.style = CS_HREDRAW | CS_VREDRAW;	
	wndClass.lpfnWndProc = WndProc;					
	wndClass.cbClsExtra = 0;		
	wndClass.cbWndExtra = 0;		
	wndClass.hInstance = hInstance;
	wndClass.hIcon = (HICON)::LoadImage(NULL, L"icon.ico", IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_LOADFROMFILE);
	wndClass.hCursor = LoadCursor(NULL, IDC_ARROW);
	wndClass.hbrBackground = (HBRUSH)GetStockObject(GRAY_BRUSH);
	wndClass.lpszMenuName = NULL;
	wndClass.lpszClassName = L"XD3D";

	RegisterClassEx(&wndClass);

	HWND hwnd = CreateWindowW(L"XD3D", L"TEst",
		WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, WINDOW_WIDTH,
		WINDOW_HEIGHT, NULL, NULL, hInstance, NULL);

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

	UnregisterClass(L"XD3D", hInstance);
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
	}
	return 0;
}
void Light_Set(LPDIRECT3DDEVICE9 pd3dDevice, UINT nType) {
	//定义一个光照类型并初始化
	static D3DLIGHT9 light;
	::ZeroMemory(&light, sizeof(light));

	switch (nType){
	case 1://点光源
		light.Type = D3DLIGHT_POINT;
		light.Ambient= D3DXCOLOR(0.6f, 0.6f, 0.6f, 1.0f);
		light.Diffuse= D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f);
		light.Specular = D3DXCOLOR(0.3f, 0.3f, 0.3f, 1.0f);
		light.Position = D3DXVECTOR3(0.0f, 200.0f, 0.0f);
		light.Attenuation0 = 1.0f;
		light.Attenuation1 = 0.0f;
		light.Attenuation2 = 0.0f;
		light.Range = 300.f;
		break;
	case 2:
		light.Type = D3DLIGHT_DIRECTIONAL;
		light.Ambient = D3DXCOLOR(0.5f, 0.5f, 0.5f, 1.0f);
		light.Diffuse = D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f);
		light.Specular = D3DXCOLOR(0.3f, 0.3f, 0.3f, 1.0f);
		light.Direction = D3DXVECTOR3(1.0f, 0.0f, 0.0f);
		break;
	case 3:
		light.Type = D3DLIGHT_SPOT;
		light.Position = D3DXVECTOR3(100.0f, 100.0f, 100.0f);
		light.Direction= D3DXVECTOR3(-1.0f, -1.0f, -1.0f);
		light.Ambient = D3DXCOLOR(0.3f, 0.3f, 0.3f, 1.0f);
		light.Diffuse = D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f);
		light.Specular = D3DXCOLOR(0.3f, 0.3f, 0.3f, 0.3f);
		light.Attenuation0 = 1.0f;
		light.Attenuation1 = 0.0f;
		light.Attenuation2 = 0.0f;
		light.Range = 300.0f;
		light.Falloff = 0.1f;
		light.Phi = D3DX_PI / 3.0f;
		light.Theta = D3DX_PI / 6.0f;
		break;
	}

	_d3dDevice->SetLight(0, &light); //设置光源
	_d3dDevice->LightEnable(0, true);//启用光照
	_d3dDevice->SetRenderState(D3DRS_AMBIENT, D3DCOLOR_XRGB(36, 36, 36)); //设置一下环境光
}
void Matrix_Set() {
	D3DXMATRIX matView;
	D3DXVECTOR3 vEye(0.0f, 0.0f, -15.f);
	D3DXVECTOR3 vAt(0.0f, 0.0f, 0.f);
	D3DXVECTOR3 vUp(0.0f, 1.0f, 0.f);
	D3DXMatrixLookAtLH(&matView, &vEye, &vAt, &vUp);
	_d3dDevice->SetTransform(D3DTS_VIEW, &matView);

	D3DXMATRIX matProj;
	D3DXMatrixPerspectiveFovLH(&matProj, D3DX_PI / 4.f, 1.f, 1.f, 1000.f);
	_d3dDevice->SetTransform(D3DTS_PROJECTION, &matProj);

	D3DVIEWPORT9 vp;
	vp.X = 0;
	vp.Y = 0;
	vp.Width = WINDOW_WIDTH;
	vp.Height = WINDOW_HEIGHT;
	vp.MinZ = 0.f;
	vp.MaxZ = 1.f;
	_d3dDevice->SetViewport(&vp);
}

void Direct3D_Init(HWND hwnd) {
	//1.创接口
	LPDIRECT3D9 _d3d = Direct3DCreate9(D3D_SDK_VERSION);
	//2.取信息
	D3DCAPS9 caps; int vp = 0;
	_d3d->GetDeviceCaps(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &caps);
	if (caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT)vp = D3DCREATE_HARDWARE_VERTEXPROCESSING;
	else vp = D3DCREATE_SOFTWARE_VERTEXPROCESSING;
	//3.填内容
	D3DPRESENT_PARAMETERS d3dpp;
	ZeroMemory(&d3dpp, sizeof(d3dpp));
	d3dpp.BackBufferWidth = WINDOW_WIDTH;
	d3dpp.BackBufferHeight = WINDOW_HEIGHT;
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
	HRESULT res = _d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd, vp, &d3dpp, &_d3dDevice);
	//0x8876086c

	//内容初始化
	//创建物体
	D3DXCreateBox(_d3dDevice, 2, 2, 2, &_cube, nullptr);
	D3DXCreateTeapot(_d3dDevice, &_teapot, nullptr);
	D3DXCreateSphere(_d3dDevice, 1.5, 25, 25, &_sphere, nullptr);
	D3DXCreateTorus(_d3dDevice, 0.5f, 1.2f, 25, 25, &_torus, nullptr);
	//设置材质
	D3DMATERIAL9 material;
	::ZeroMemory(&material, sizeof(material));
	material.Ambient = D3DXCOLOR(0.5f, 0.5f, 0.7f, 1.0f);
	material.Diffuse = D3DXCOLOR(0.6f, 0.6f, 0.6f, 1.0f);
	material.Specular = D3DXCOLOR(0.3f, 0.3f, 0.3f, 0.3f);
	material.Emissive = D3DXCOLOR(0.3f, 0.0f, 0.1f, 1.0f);
	_d3dDevice->SetMaterial(&material);
	//设置光照
	
	Light_Set(_d3dDevice, 1);
	_d3dDevice->SetRenderState(D3DRS_LIGHTING, true);
	_d3dDevice->SetRenderState(D3DRS_NORMALIZENORMALS, true);
	_d3dDevice->SetRenderState(D3DRS_SPECULARENABLE, true);
	_d3dDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);   //开启背面消隐
}

void Direct3D_Render(HWND hwnd) {
	_d3dDevice->BeginScene();
	_d3dDevice->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_XRGB(0, 0, 0), 1.0f, 0);
	Matrix_Set();
	if (::GetAsyncKeyState('1') & 0x8000f)_d3dDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
	if (::GetAsyncKeyState('2') & 0x8000f)_d3dDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
	if (::GetAsyncKeyState('Q') & 0x8000f)Light_Set(_d3dDevice, 1);
	if (::GetAsyncKeyState('W') & 0x8000f)Light_Set(_d3dDevice, 2);
	if (::GetAsyncKeyState('E') & 0x8000f)Light_Set(_d3dDevice, 3);

	D3DXMatrixRotationY(&R, ::timeGetTime() / 1440.f);

	//绘制立方体
	D3DXMatrixTranslation(&worldMatrix[0], 3.0f, -3.0f, 0.0f);
	worldMatrix[0] *= R;
	_d3dDevice->SetTransform(D3DTS_WORLD, &worldMatrix[0]);
	_cube->DrawSubset(0);

	D3DXMatrixTranslation(&worldMatrix[1], -3.0f, -3.0f, 0.0f);
	worldMatrix[1] *= R;
	_d3dDevice->SetTransform(D3DTS_WORLD, &worldMatrix[1]);
	_teapot->DrawSubset(0);;

	D3DXMatrixTranslation(&worldMatrix[2], 3.0f, 3.0f, 0.0f);
	worldMatrix[2] *= R;
	_d3dDevice->SetTransform(D3DTS_WORLD, &worldMatrix[2]);
	_torus->DrawSubset(0);

	D3DXMatrixTranslation(&worldMatrix[3], -3.0f, 3.0f, 0.0f);
	worldMatrix[3] *= R;
	_d3dDevice->SetTransform(D3DTS_WORLD, &worldMatrix[3]);
	_sphere->DrawSubset(0);

	_d3dDevice->EndScene();
	_d3dDevice->Present(NULL, NULL, NULL, NULL);
}

void Direct3D_CleanUp() {
	SAFE_RELEASE(_torus)
	SAFE_RELEASE(_sphere)
	SAFE_RELEASE(_cube)
	SAFE_RELEASE(_teapot)
	SAFE_RELEASE(_d3dDevice)
}