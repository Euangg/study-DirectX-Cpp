//获取音频输出设备
//1初始化com组件
// CoInitialize		告诉Windows以单线程的方式运行
// CoInitializeEx	告诉Windows可以以多线程的方式运行（初始化使用COINIT_MULTITHREADED）
//2创建XAudio2引擎
//3获取输出设备个数
//4释放资源

#include<xaudio2.h>
#include<iostream>
using namespace std;

#pragma comment(lib,"winmm.lib")

int main(int argc, char* argv[]) {
	//1.初始化COM组件
	HRESULT hr = CoInitialize(0);
	if (FAILED(hr))return -1;

	//2.创建一个IXAudio2对象
	IXAudio2* _engine = nullptr;
	hr = XAudio2Create(&_engine);
	if (FAILED(hr))return -1;
	//参数:
	//	1表示返回一个IXAudio2对象
	//	2表示IXAudio2的行为，必须为0
	//	3表示指定用哪一个CPU，缺省值为XAUDIO2_DEFAULT_PROCESSOR

	//3获取音频输出设备个数
	UINT uPlayer = 0;
	//hr = _engine->GetDeviceCount(&uPlayer);//目前已不好用，改用标准Windows音频API获取
	uPlayer = waveOutGetNumDevs();//#pragma comment(lib,"winmm.lib")
	cout << "Device Num:" << uPlayer << endl;

	_engine->Release();//释放资源
	CoUninitialize();

	return 0;
}