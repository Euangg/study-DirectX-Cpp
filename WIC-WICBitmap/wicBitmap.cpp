#include<wincodec.h>
#include<iostream>
using namespace std;
int main() {
	CoInitialize(0);
	IWICImagingFactory* _wicImagingFactory;
	CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&_wicImagingFactory));
	IWICBitmapDecoder* _wicBitmapDecoder;
	_wicImagingFactory->CreateDecoderFromFilename(L"test.png", 0, GENERIC_READ, WICDecodeOptions(0), &_wicBitmapDecoder);
	IWICBitmapFrameDecode* _wicBitmapFrameDecode;
	_wicBitmapDecoder->GetFrame(0, &_wicBitmapFrameDecode);
	WICPixelFormatGUID format;
	_wicBitmapFrameDecode->GetPixelFormat(&format);
	UINT width, height;
	_wicBitmapFrameDecode->GetSize(&width, &height);
	BYTE* _data = new BYTE[width * height * 4];
	HRESULT hr=_wicBitmapFrameDecode->CopyPixels(0, width * 4, width * height * 4, _data);
	int x{ 583 }, y{ 773 };
	cout << (int)_data[(y * width + x) * 4 + 0] << endl;
	cout << (int)_data[(y * width + x) * 4 + 1] << endl;
	cout << (int)_data[(y * width + x) * 4 + 2] << endl;
	cout << (int)_data[(y * width + x) * 4 + 3] << endl;

	//IWICFormatConverter* _wicBitmapConverter;
	//_wicImagingFactory->CreateFormatConverter(&_wicBitmapConverter); 
	//_wicBitmapConverter->Initialize(_wicBitmapFrameDecode, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom);

	//IWICBitmap* _wicBitmap;
	//_wicImagingFactory->CreateBitmapFromSource(_wicBitmapConverter, WICBitmapCreateCacheOption::WICBitmapCacheOnLoad, &_wicBitmap);
	//IWICBitmapLock* _wicBitmapLock;
	//_wicBitmap->Lock(0, WICBitmapLockFlags::WICBitmapLockRead, &_wicBitmapLock);
	//UINT bufferSize;
	//BYTE* _data;
	//HRESULT hr=_wicBitmapLock->GetDataPointer(&bufferSize, &_data);//BGRA
	//UINT stride;
	//_wicBitmapLock->GetStride(&stride);
 }