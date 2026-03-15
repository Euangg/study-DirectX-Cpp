#include<d3d11.h>
#pragma comment(lib,"d3d11.lib")
#include<DirectXColors.h>
#include<DirectXTex.h>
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
	D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, nullptr, 0,
		D3D11_SDK_VERSION, &swapChainDesc, &_dxgiSwapChain, &_d3d11Device, nullptr, &_d3d11DeviceContext);

	D3D11_VIEWPORT viewPort{ 0,0,800,600,0,1 };
	_d3d11DeviceContext->RSSetViewports(1, &viewPort);

	ID3D11Texture2D* _d3d11Texture;
	_dxgiSwapChain->GetBuffer(0, IID_PPV_ARGS(&_d3d11Texture));
	_d3d11Device->CreateRenderTargetView(_d3d11Texture, nullptr, &_renderTargetView);
}

void ReadCso(const wchar_t* filepath,char** pbuffer, DWORD& size) {
	std::ifstream file(filepath, std::ios::binary | std::ios::ate);
	if (file.is_open()) {
		size = file.tellg();
		*pbuffer = new char[size];
		file.seekg(std::ios::beg);
		file.read(*pbuffer, size);
		file.close();
	}
}

int main() {
	WNDCLASSW wndCls{};
	wndCls.lpszClassName = L"MyWindow";
	wndCls.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {return DefWindowProc(hwnd, msg, wp, lp); };
	RegisterClassW(&wndCls);
	hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 800 + 16, 600 + 39, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	DirectXInit();

	//加载纹理
	DirectX::TexMetadata metaData;
	DirectX::ScratchImage image;
	DirectX::LoadFromWICFile(L"test.png", DirectX::WIC_FLAGS_NONE, &metaData, image);
	ID3D11Texture2D* _texture;
	DirectX::CreateTexture(_d3d11Device, image.GetImages(), image.GetImageCount(), metaData, (ID3D11Resource**)&_texture);

	ID3D11ShaderResourceView* _shaderResourceView;
	_d3d11Device->CreateShaderResourceView(_texture, nullptr, &_shaderResourceView);
	_d3d11DeviceContext->PSSetShaderResources(0, 1, &_shaderResourceView);

	//创建采样器
	D3D11_SAMPLER_DESC samplerDesc{};
	samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	ID3D11SamplerState* _samplerState;
	_d3d11Device->CreateSamplerState(&samplerDesc, &_samplerState);
	_d3d11DeviceContext->PSSetSamplers(0, 1, &_samplerState);

	//创建混合状态
	D3D11_BLEND_DESC blendDesc{};
	blendDesc.RenderTarget[0].BlendEnable = TRUE;
	blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
	blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
	blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
	blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
	blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
	blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
	blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
	ID3D11BlendState* _blendState;
	_d3d11Device->CreateBlendState(&blendDesc, &_blendState);
	float blendFactor[4]{ 0.f,0.f,0.f,0.f };
	_d3d11DeviceContext->OMSetBlendState(_blendState, blendFactor, 0xFFFFFFFF);

	//创建顶点缓冲区
	float vertex[][4] = {//顶点x(窗口像素),顶点y(窗口像素),纹理x(uv),纹理y(uv)
		{ 100, 100 ,0,0},//左上
		{ 700, 100,1,0 },//右上
		{ 100, 500,0,1 },//左下
		{ 700, 500,1,1 },//右下
	};
	D3D11_SUBRESOURCE_DATA subresourceData{ vertex };
	D3D11_BUFFER_DESC bufferDesc{ sizeof(vertex) };
	ID3D11Buffer* _d3d11BufferVertex;
	_d3d11Device->CreateBuffer(&bufferDesc, &subresourceData, &_d3d11BufferVertex);
	//设置顶点缓冲区
	UINT stride{ sizeof(float) * 4 }, offset{ 0 };
	_d3d11DeviceContext->IASetVertexBuffers(0, 1, &_d3d11BufferVertex, &stride, &offset);

	//创建索引缓冲区
	WORD index[] = { 0,1,2,3 };
	subresourceData.pSysMem = index;
	bufferDesc.ByteWidth = sizeof(index);
	bufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;//重要！！
	ID3D11Buffer* _d3d11BufferIndex;
	_d3d11Device->CreateBuffer(&bufferDesc, &subresourceData, &_d3d11BufferIndex);
	//设置索引缓冲区
	stride = sizeof(WORD);
	_d3d11DeviceContext->IASetIndexBuffer(_d3d11BufferIndex, DXGI_FORMAT_R16_UINT, 0);

	//顶点着色器
	char* bufferCso{ nullptr };
	DWORD sizeBufferCso;
	ReadCso(L"../Debug/VertexShader.cso", &bufferCso, sizeBufferCso);
	ID3D11VertexShader* _vertexShader{ nullptr };
	_d3d11Device->CreateVertexShader(bufferCso, sizeBufferCso, nullptr, &_vertexShader);
	_d3d11DeviceContext->VSSetShader(_vertexShader, nullptr, 0);
	//创建并设置输入布局
	D3D11_INPUT_ELEMENT_DESC inputElementDesc{ "POSITION" ,0,DXGI_FORMAT_R32G32B32A32_FLOAT };
	ID3D11InputLayout* _inputLayout;
	_d3d11Device->CreateInputLayout(&inputElementDesc, 1, bufferCso, sizeBufferCso, &_inputLayout);
	_d3d11DeviceContext->IASetInputLayout(_inputLayout);
	delete[] bufferCso;

	//像素着色器
	ReadCso(L"../Debug/PixelShader.cso", &bufferCso, sizeBufferCso);
	ID3D11PixelShader* _pixelShader{ nullptr };
	_d3d11Device->CreatePixelShader(bufferCso, sizeBufferCso, nullptr, &_pixelShader);
	_d3d11DeviceContext->PSSetShader(_pixelShader, nullptr, 0);
	delete[] bufferCso;

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		_d3d11DeviceContext->ClearRenderTargetView(_renderTargetView, DirectX::Colors::AntiqueWhite);
		_d3d11DeviceContext->OMSetRenderTargets(1, &_renderTargetView, nullptr);
		_d3d11DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
		_d3d11DeviceContext->DrawIndexed(4, 0, 0);

		_dxgiSwapChain->Present(0, 0);
	}
}