#include<xaudio2.h>
#include<iostream>
using namespace std;
int main() {
	//初始化xaudio2
	IXAudio2* _xaudio2;
	XAudio2Create(&_xaudio2);
	CoInitialize(0);
	IXAudio2MasteringVoice* _masteringVoice;
	_xaudio2->CreateMasteringVoice(&_masteringVoice);
	//解析wav
	HANDLE hFile = CreateFileW(L"atk.wav", GENERIC_READ, 0, 0, OPEN_EXISTING, 0, 0);
	DWORD dwTag;
	ReadFile(hFile, &dwTag, 4, 0, 0);//1.标识RIFF，读取并验证
	if (dwTag != 'FFIR')return 0;
	SetFilePointer(hFile, 4, NULL, FILE_CURRENT);//2.不需要的4字节，直接跳过
	ReadFile(hFile, &dwTag, 4, 0, 0);//3.标识WAVE，读取并验证
	if (dwTag != 'EVAW')return 0;
	WAVEFORMATEX waveFormatEx;//4.一直读，找fmt和data
	XAUDIO2_BUFFER xaudioBuffer{};
	while (1) {
		DWORD dwSize;
		ReadFile(hFile, &dwTag, 4, 0, 0);
		ReadFile(hFile, &dwSize, 4, 0, 0);
		switch (dwTag){
		case ' tmf'://5.标识fmt，读取
			ReadFile(hFile, &waveFormatEx, dwSize, 0, 0);
			break;
		case 'atad': {//6.标识data，读取
			BYTE* pData = new BYTE[dwSize];
			ReadFile(hFile, pData, dwSize, 0, 0);
			xaudioBuffer.pAudioData = pData;
			xaudioBuffer.AudioBytes = dwSize;
			goto read_finish;
		}
		default:SetFilePointer(hFile, dwSize, NULL, FILE_CURRENT);//其他意义不明的块，直接跳过
		}
	}
read_finish:CloseHandle(hFile);
	//播放wav
	IXAudio2SourceVoice* _sourceVoice;
	_xaudio2->CreateSourceVoice(&_sourceVoice, &waveFormatEx);
	_sourceVoice->SubmitSourceBuffer(&xaudioBuffer);
	_sourceVoice->Start();
	//主循环
	while (1) {
		XAUDIO2_VOICE_STATE state;
		_sourceVoice->GetState(&state);

		system("cls");
		cout << state.BuffersQueued << "-" << state.SamplesPlayed << endl;
		Sleep(100);
	};
}