#include<d3d11.h>
#pragma comment(lib,"d3d11.lib")
#include<d3dcompiler.h>
#pragma comment(lib,"d3dcompiler.lib")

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
	D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, nullptr, 0,
		D3D11_SDK_VERSION, &swapChainDesc, &_dxgiSwapChain, &_d3d11Device, nullptr, &_d3d11DeviceContext);

	D3D11_VIEWPORT viewPort{0,0,800,600,0,1};
	_d3d11DeviceContext->RSSetViewports(1, &viewPort);

	ID3D11Texture2D* _d3d11Texture;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_d3d11Texture));
	_d3d11Device->CreateRenderTargetView(_d3d11Texture, nullptr, &_renderTargetView);
}

int main() {
	WNDCLASSW wndCls{};
	wndCls.lpszClassName = L"MyWindow";
	wndCls.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {return DefWindowProc(hwnd, msg, wp, lp); };
	RegisterClassW(&wndCls);
	hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 800 + 16, 600 + 39, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	DirectXInit();

	//创建顶点缓冲区
	struct CustomPoint {//自定义顶点结构
		float position[2];//x,y坐标
		float padding[2];//对齐填充（HLSL常量缓冲区要求16byte对齐）
	};
	ID3D11Buffer* _d3d11Buffer;
	D3D11_BUFFER_DESC bufferDesc{};
	bufferDesc.ByteWidth = sizeof(CustomPoint);
	bufferDesc.Usage = D3D11_USAGE_DEFAULT;
	bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	bufferDesc.CPUAccessFlags = 0;
	_d3d11Device->CreateBuffer(&bufferDesc, nullptr, &_d3d11Buffer);

	//创建顶点，设置顶点缓冲区
	CustomPoint tempCustomPoint;
	tempCustomPoint.position[0] = 500;
	tempCustomPoint.position[1] = 300;
	_d3d11DeviceContext->UpdateSubresource(_d3d11Buffer, 0, nullptr, &tempCustomPoint, 0, 0);
	_d3d11DeviceContext->VSSetConstantBuffers(0, 1, &_d3d11Buffer);

	//编写顶点着色器
	const char* pointVS = R"(
cbuffer PositionBuffer:register(b0){
	float2 PointPosition;//点的屏幕坐标
};
float4 main(float3 pos:POSITION):SV_POSITION{
	float2 ndcPos;
	//将窗口像素坐标转换为NDC坐标[-1,1]
	ndcPos.x=(2.f*PointPosition.x/800.f)-1.f;
	ndcPos.y=1.f-(2.f*PointPosition.y/600.f);
	return float4(ndcPos,0.5f,1.0f);
}
)";
	//编写像素着色器
	const char* pointPS = R"(float4 main():SV_Target{return float4(1.0f,0.0f,0.0f,1.0f);})";
	//编译顶点着色器
	ID3DBlob* _errBlob;//用于接收编译错误信息
	ID3DBlob* _vsBlob;
	D3DCompile(pointVS, strlen(pointVS), nullptr, nullptr, nullptr, "main", "vs_4_0", 0, 0, &_vsBlob, &_errBlob);
	ID3D11VertexShader* _vertexShader;
	_d3d11Device->CreateVertexShader(_vsBlob->GetBufferPointer(), _vsBlob->GetBufferSize(), nullptr, &_vertexShader);
	//编译像素着色器
	ID3DBlob* _psBlob;
	D3DCompile(pointPS, strlen(pointPS), nullptr, nullptr, nullptr, "main", "ps_4_0", 0, 0, &_psBlob, &_errBlob);
	ID3D11PixelShader* _pixelShader;
	_d3d11Device->CreatePixelShader(_psBlob->GetBufferPointer(), _psBlob->GetBufferSize(), nullptr, &_pixelShader);
	//设置着色器
	_d3d11DeviceContext->VSSetShader(_vertexShader, nullptr, 0);
	_d3d11DeviceContext->PSSetShader(_pixelShader, nullptr, 0);

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		float clearColor[4] = { 0.0f,0.0f,0.0f,1.0f };
		_d3d11DeviceContext->ClearRenderTargetView(_renderTargetView, clearColor);
		_d3d11DeviceContext->OMSetRenderTargets(1, &_renderTargetView, nullptr);
		_d3d11DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
		_d3d11DeviceContext->Draw(1, 0);

		_dxgiSwapChain->Present(0, 0);
	}
}