#include<iostream>
using namespace std;
#include<xaudio2.h>
#define SAFE_DELETE(p)       { if (p) { delete (p);     (p)=NULL; } }
#define SAFE_DELETE_ARRAY(p) { if (p) { delete[] (p);   (p)=NULL; } }
#define SAFE_RELEASE(p)      { if (p) { (p)->Release(); (p)=NULL; } }

struct sSoundData {
    WAVEFORMATEXTENSIBLE waveFormatEx_ = { 0 };
    XAUDIO2_BUFFER buffer_ = { 0 };
};
#define fourccRIFF 'FFIR'
#define fourccDATA 'atad'
#define fourccFMT ' tmf'
#define fourccWAVE 'EVAW'
#define fourccXWMA 'AMWX'
#define fourccDPDS 'sdpd'
HRESULT FindChunk(HANDLE hFile, DWORD fourcc, DWORD& dwChunkSize, DWORD& dwChunkDataPosition) {
    HRESULT hr = S_OK;
    //文件指针置开头
    if (INVALID_SET_FILE_POINTER == SetFilePointer(hFile, 0, NULL, FILE_BEGIN))return HRESULT_FROM_WIN32(GetLastError());

    DWORD dwChunkType;
    DWORD dwChunkDataSize;
    DWORD dwRIFFDataSize = 0;
    DWORD dwFileType;
    DWORD bytestRead = 0;
    DWORD dwOffset = 0;

    while (hr == S_OK) {
        DWORD dwRead;
        if (0 == ReadFile(hFile, &dwChunkType, 4, &dwRead, NULL))hr = HRESULT_FROM_WIN32(GetLastError());
        if (0 == ReadFile(hFile, &dwChunkDataSize, 4, &dwRead, NULL))hr = HRESULT_FROM_WIN32(GetLastError());
        switch (dwChunkType) {
        case fourccRIFF:
            dwRIFFDataSize = dwChunkDataSize;
            dwChunkDataSize = 4;
            if (0 == ReadFile(hFile, &dwFileType, 4, &dwRead, NULL))hr = HRESULT_FROM_WIN32(GetLastError());
            break;
        default:
            if (INVALID_SET_FILE_POINTER == SetFilePointer(hFile, dwChunkDataSize, NULL, FILE_CURRENT))return HRESULT_FROM_WIN32(GetLastError());
        }
        dwOffset += sizeof(DWORD) * 2;

        if (dwChunkType == fourcc) {
            dwChunkSize = dwChunkDataSize;
            dwChunkDataPosition = dwOffset;
            return S_OK;
        }

        dwOffset += dwChunkDataSize;

        if (bytestRead >= dwRIFFDataSize)return S_FALSE;
    }

    return S_OK;
}
HRESULT ReadChunkData(HANDLE hFile, void* buffer, DWORD buffersize, DWORD bufferoffset) {
    HRESULT hr = S_OK;
    if (INVALID_SET_FILE_POINTER == SetFilePointer(hFile, bufferoffset, NULL, FILE_BEGIN))
        return HRESULT_FROM_WIN32(GetLastError());
    DWORD dwRead;
    if (0 == ReadFile(hFile, buffer, buffersize, &dwRead, NULL))
        hr = HRESULT_FROM_WIN32(GetLastError());
    return hr;
}
void LoadSoundData(wchar_t* filepath, sSoundData& xsounddata) {
    WAVEFORMATEXTENSIBLE& wfx = xsounddata.waveFormatEx_;
    wfx = { 0 };
    //打开音频文件
    HANDLE hFile = CreateFileW(filepath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (hFile == INVALID_HANDLE_VALUE)return;
    if (INVALID_SET_FILE_POINTER == SetFilePointer(hFile, 0, NULL, FILE_BEGIN))return;
    DWORD dwChunkSize;
    DWORD dwChunkPosition;
    //在音频文件中找到RIFF区块，并检查文件类型应为fourccWAVE或'XWMA'
    FindChunk(hFile, fourccRIFF, dwChunkSize, dwChunkPosition);
    DWORD filetype;
    ReadChunkData(hFile, &filetype, sizeof(DWORD), dwChunkPosition);
    if (filetype != fourccWAVE)return;
    //MessageBox(NULL, L"找到RIFF", L"Tip", MB_OK);

    //找到fmt区块
    FindChunk(hFile, fourccFMT, dwChunkSize, dwChunkPosition);
    ReadChunkData(hFile, &wfx, dwChunkSize, dwChunkPosition);

    //找到“数据”区块，并将其内容读入缓冲区。
    FindChunk(hFile, fourccDATA, dwChunkSize, dwChunkPosition);
    BYTE* pDataBuffer = new BYTE[dwChunkSize];
    ReadChunkData(hFile, pDataBuffer, dwChunkSize, dwChunkPosition);
    //填充 XAUDIO2_BUFFER 结构。
    xsounddata.buffer_.AudioBytes = dwChunkSize;//音频buffer的大小（bytes）
    xsounddata.buffer_.pAudioData = pDataBuffer;//包含音频数据的buffer
    xsounddata.buffer_.Flags = XAUDIO2_END_OF_STREAM;//告诉源语音在此缓冲区之后不要期待任何数据
}

int main() {
	//初始化COM组件
	CoInitializeEx(NULL, COINIT_MULTITHREADED);

	IXAudio2* _XAudio2{ nullptr };
	if (FAILED(XAudio2Create(&_XAudio2)))return 0;

    IXAudio2MasteringVoice* _masterVoice{ nullptr };
    _XAudio2->CreateMasteringVoice(&_masterVoice);

    sSoundData sound;
    LoadSoundData(L"theme.wav", sound);
    sound.buffer_.LoopCount = XAUDIO2_LOOP_INFINITE;//设置循环


    IXAudio2SourceVoice* _sourceVoice{ nullptr };
    _XAudio2->CreateSourceVoice(&_sourceVoice, &sound.waveFormatEx_.Format);
    _sourceVoice->SubmitSourceBuffer(&sound.buffer_);
    _sourceVoice->Start();
    

    bool isRunning = true;
    while (isRunning){
        XAUDIO2_VOICE_STATE state;
        _sourceVoice->GetState(&state);
        cout << state.BuffersQueued << ",processed:" << state.SamplesPlayed << endl;
        isRunning = (state.BuffersQueued > 0);
        Sleep(100);
    }

    _sourceVoice->DestroyVoice();//是否有必要？必要的，否则有内存泄露
}