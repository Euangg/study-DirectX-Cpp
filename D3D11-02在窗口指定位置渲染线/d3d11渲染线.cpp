#include<d3d11.h>
#pragma comment(lib,"d3d11.lib")
#include<fstream>

HWND hwnd;
ID3D11Device* _d3d11Device;
IDXGISwapChain* _dxgiSwapChain;
ID3D11DeviceContext* _d3d11DeviceContext;
ID3D11RenderTargetView* _renderTargetView;
void DirectXInit() {
	DXGI_SWAP_CHAIN_DESC swapChainDesc = {};
	swapChainDesc.OutputWindow = hwnd;
	swapChainDesc.Windowed = TRUE;
	swapChainDesc.BufferCount = 1;
	swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.SampleDesc.Count = 1;
	HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, nullptr, 0,
		D3D11_SDK_VERSION, &swapChainDesc, &_dxgiSwapChain, &_d3d11Device, nullptr, &_d3d11DeviceContext);

	D3D11_VIEWPORT viewPort{ 0,0,800,600,0,1 };
	_d3d11DeviceContext->RSSetViewports(1, &viewPort);

	ID3D11Texture2D* _d3d11Texture;
	hr = _dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_d3d11Texture));
	hr = _d3d11Device->CreateRenderTargetView(_d3d11Texture, nullptr, &_renderTargetView);
}

int main() {
	WNDCLASSW wndCls{};
	wndCls.lpszClassName = L"MyWindow";
	wndCls.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {return DefWindowProc(hwnd, msg, wp, lp); };
	RegisterClassW(&wndCls);
	hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 800 + 16, 600 + 39, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	DirectXInit();

	//加载预编译的顶点着色器
	ID3D11VertexShader* _vertexShader{nullptr};
	std::ifstream file(L"../Debug/VertexShader.cso", std::ios::binary|std::ios::ate);
	if (file.is_open()) {
		DWORD size = file.tellg();
		char* buffer = new char[size];
		file.seekg(std::ios::beg);
		file.read(buffer, size);
		file.close();
		_d3d11Device->CreateVertexShader(buffer, size, nullptr, &_vertexShader);
		delete[] buffer;
	}
	//加载预编译的像素着色器
	ID3D11PixelShader* _pixelShader{nullptr};
	file.open(L"../Debug/PixelShader.cso", std::ios::binary | std::ios::ate);
	if (file.is_open()) {
		DWORD size = file.tellg();
		char* buffer = new char[size];
		file.seekg(std::ios::beg);
		file.read(buffer, size);
		file.close();
		_d3d11Device->CreatePixelShader(buffer, size, nullptr, &_pixelShader);
		delete[] buffer;
	}
	//设置顶点和像素着色器
	_d3d11DeviceContext->VSSetShader(_vertexShader, nullptr, 0);
	_d3d11DeviceContext->PSSetShader(_pixelShader, nullptr, 0);

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		float clearColor[4] = { 0.0f,0.0f,0.0f,1.0f };
		_d3d11DeviceContext->ClearRenderTargetView(_renderTargetView, clearColor);
		_d3d11DeviceContext->OMSetRenderTargets(1, &_renderTargetView, nullptr);
		_d3d11DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
		_d3d11DeviceContext->Draw(2, 0);

		_dxgiSwapChain->Present(0, 0);
	}
}