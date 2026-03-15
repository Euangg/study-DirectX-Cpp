#include<d3d11.h>
#pragma comment(lib,"d3d11.lib")
#include<DirectXColors.h>
#include<wincodec.h>
#pragma comment(lib,"windowscodecs.lib")
#include<fstream>

HWND hwnd;
IWICImagingFactory* _wicImagingFactory;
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

int main() {
	WNDCLASSW wndCls{};
	wndCls.lpszClassName = L"MyWindow";
	wndCls.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)->LRESULT {return DefWindowProc(hwnd, msg, wp, lp); };
	RegisterClassW(&wndCls);
	hwnd = CreateWindowExW(0, L"MyWindow", L"", WS_OVERLAPPEDWINDOW, 0, 0, 800 + 16, 600 + 39, 0, 0, 0, 0);
	ShowWindow(hwnd, SW_SHOW);

	//WIC
	CoInitialize(nullptr);
	CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&_wicImagingFactory));

	DirectXInit();

	//加载图片为纹理
	IWICBitmapDecoder* _wicBitmapDecoder;
	_wicImagingFactory->CreateDecoderFromFilename(L"test.png", nullptr, GENERIC_READ,
		WICDecodeOptions::WICDecodeMetadataCacheOnLoad, &_wicBitmapDecoder);
	IWICBitmapFrameDecode* _wicBitmapFrameDecode;
	_wicBitmapDecoder->GetFrame(0, &_wicBitmapFrameDecode);
	IWICFormatConverter* _wicFormatConverter;
	_wicImagingFactory->CreateFormatConverter(&_wicFormatConverter);
	_wicFormatConverter->Initialize(_wicBitmapFrameDecode, GUID_WICPixelFormat32bppPRGBA,
		WICBitmapDitherType::WICBitmapDitherTypeNone, nullptr, 0., WICBitmapPaletteType::WICBitmapPaletteTypeCustom);

	UINT textureWidth, textureHeight;
	_wicFormatConverter->GetSize(&textureWidth, &textureHeight);
	BYTE* pixels = new BYTE[textureWidth * textureHeight * 4];
	_wicFormatConverter->CopyPixels(nullptr, textureWidth * 4, textureWidth * textureHeight * 4, pixels);

	D3D11_SUBRESOURCE_DATA subresourceDataTexture{ pixels,textureWidth * 4 };
	D3D11_TEXTURE2D_DESC textureDesc{};
	textureDesc.Width = textureWidth;
	textureDesc.Height = textureHeight;
	textureDesc.MipLevels = 1;
	textureDesc.ArraySize = 1;
	textureDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	textureDesc.SampleDesc.Count = 1;
	textureDesc.Usage = D3D11_USAGE_DEFAULT;
	textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

	ID3D11Texture2D* _texture;
	_d3d11Device->CreateTexture2D(&textureDesc, &subresourceDataTexture, &_texture);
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

	//创建顶点缓冲区
	float vertex[][4] = {//顶点x(窗口像素),顶点y(窗口像素),纹理x(uv),纹理y(uv)
		{ 0, 0 ,0,0},//左上
		{ 600, 200,1,0 },//右上
		{ 100, 400,0,1 },//左下
		{ 800, 600,1,1 },//右下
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
	ID3D11VertexShader* _vertexShader{ nullptr };
	std::ifstream file(L"../Debug/VertexShader.cso", std::ios::binary | std::ios::ate);
	if (file.is_open()) {
		DWORD size = file.tellg();
		char* buffer = new char[size];
		file.seekg(std::ios::beg);
		file.read(buffer, size);
		file.close();
		_d3d11Device->CreateVertexShader(buffer, size, nullptr, &_vertexShader);
		//创建并设置输入布局
		D3D11_INPUT_ELEMENT_DESC inputElementDesc{};
		inputElementDesc.SemanticName = "POSITION";//HLSL语义名
		inputElementDesc.SemanticIndex = 0;
		inputElementDesc.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;//格式：4个float
		inputElementDesc.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
		ID3D11InputLayout* _inputLayout;
		_d3d11Device->CreateInputLayout(&inputElementDesc, 1, buffer, size, &_inputLayout);
		_d3d11DeviceContext->IASetInputLayout(_inputLayout);

		delete[] buffer;
		_d3d11DeviceContext->VSSetShader(_vertexShader, nullptr, 0);
	}
	//像素着色器
	ID3D11PixelShader* _pixelShader{ nullptr };
	file.open(L"../Debug/PixelShader.cso", std::ios::binary | std::ios::ate);
	if (file.is_open()) {
		DWORD size = file.tellg();
		char* buffer = new char[size];
		file.seekg(std::ios::beg);
		file.read(buffer, size);
		file.close();
		_d3d11Device->CreatePixelShader(buffer, size, nullptr, &_pixelShader);
		delete[] buffer;
		_d3d11DeviceContext->PSSetShader(_pixelShader, nullptr, 0);
	}

	MSG msg{};
	while (1) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);

		_d3d11DeviceContext->ClearRenderTargetView(_renderTargetView, DirectX::Colors::Chartreuse);
		_d3d11DeviceContext->OMSetRenderTargets(1, &_renderTargetView, nullptr);
		_d3d11DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
		_d3d11DeviceContext->DrawIndexed(4, 0, 0);

		_dxgiSwapChain->Present(0, 0);
	}
}