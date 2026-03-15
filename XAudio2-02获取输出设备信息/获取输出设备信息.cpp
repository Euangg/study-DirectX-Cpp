#include<xaudio2.h>
#include<iostream>
using namespace std;

#pragma comment(lib,"winmm.lib")

int main(int argc, char* argv[]) {
	HRESULT hr = CoInitialize(0);
	if (FAILED(hr))return -1;

	IXAudio2* _engine = nullptr;
	hr = XAudio2Create(&_engine);
	if (FAILED(hr))return -1;

	UINT uPlayer = waveOutGetNumDevs();
	cout << "音频输出设备数量:" << uPlayer << endl;

	wcout.imbue(locale("zh_CN"));  //设置语言环境,否则下面wcout的输出不能正常进行
	WAVEOUTCAPSW waveOutCaps;
	for (int i = 0; i < uPlayer; i++) {
		int errCode = waveOutGetDevCapsW(i, &waveOutCaps, sizeof(WAVEOUTCAPS));
		//MMSYSERR_NOERROR	0	无错误

		if (errCode == MMSYSERR_NOERROR) {
			//返回值为0表示设备不存在或者发生了错误
			wcout << i << L":" << waveOutCaps.szPname << endl;
			//信息全在waveOutCaps里
		}
	}

	_engine->Release();
	CoUninitialize();

	return 0;
}