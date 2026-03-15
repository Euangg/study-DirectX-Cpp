#include<xaudio2.h>

class VoiceCallback : public IXAudio2VoiceCallback
{
public:
    HANDLE hBufferEndEvent;
    VoiceCallback() : hBufferEndEvent(CreateEvent(NULL, FALSE, FALSE, NULL)) {}
    ~VoiceCallback() { CloseHandle(hBufferEndEvent); }

    //Called when the voice has just finished playing a contiguous audio stream.
    void OnStreamEnd() { SetEvent(hBufferEndEvent); }

    //Unused methods are stubs
    void OnVoiceProcessingPassEnd() { }
    void OnVoiceProcessingPassStart(UINT32 SamplesRequired) {    }
    void OnBufferEnd(void* pBufferContext) { /*SetEvent(hBufferEndEvent);*/ }
    void OnBufferStart(void* pBufferContext) {    }
    void OnLoopEnd(void* pBufferContext) { /*SetEvent(hBufferEndEvent);*/ }
    void OnVoiceError(void* pBufferContext, HRESULT Error) { }
};

int main(int argc, char* argv[]){
    HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);;//com初始化
    if (FAILED(hr))return 0;

    IXAudio2* pEngine = NULL;
    hr = XAudio2Create(&pEngine);//创建引擎
    if (FAILED(hr))return 0;

    IXAudio2MasteringVoice* pMasterVoice = NULL;
    hr = pEngine->CreateMasteringVoice(&pMasterVoice);//创建主声音，默认是输出当前扬声器
    if (FAILED(hr))return 0;

    CWaveFile waveFile;
    hr = waveFile.Open(L"F:\\桌面\\TestSong.wav", NULL, WAVEFILE_READ);//加载文件
    if (FAILED(hr))
        return 0;

    WAVEFORMATEX* waveFormat = waveFile.GetFormat();//获取文件格式

    VoiceCallback pCallBack;
    IXAudio2SourceVoice* pSourceVoice = NULL;
    hr = pEngine->CreateSourceVoice(&pSourceVoice, waveFormat, 0, 1.0f, &pCallBack);//创建源声音，用来提交数据
    if (FAILED(hr))
        return 0;

    DWORD size = waveFile.GetSize();//获取文件的大小
    BYTE* pData = new BYTE[size];//申请内存空间，用于保存数据
    hr = waveFile.Read(pData, size, &size);//读取文件内容
    if (FAILED(hr))
        return 0;

    XAUDIO2_BUFFER buffer = { 0 };//将读取的文件数据，赋值XAUDIO2_BUFFER
    buffer.AudioBytes = size;
    buffer.pAudioData = pData;
    buffer.LoopBegin = 0;
    buffer.LoopCount = 3;
    buffer.LoopLength = (double)size / waveFormat->nBlockAlign;//块对齐，数据的最小原子单位
    buffer.PlayBegin = 0;
    buffer.PlayLength = (double)size / waveFormat->nBlockAlign;
    buffer.pContext = &pCallBack;
    buffer.Flags = XAUDIO2_END_OF_STREAM;

    hr = pSourceVoice->SubmitSourceBuffer(&buffer);//提交内存数据
    if (FAILED(hr))
        return 0;

    hr = pSourceVoice->Start(0);//启动源声音
    if (FAILED(hr))
        return 0;

    XAUDIO2_VOICE_STATE state;
    pSourceVoice->GetState(&state);//获取状态
    while (state.BuffersQueued > /*XAUDIO2_MAX_QUEUED_BUFFERS - 1*/0)
    {
        WaitForSingleObject(pCallBack.hBufferEndEvent, INFINITE);
        pSourceVoice->GetState(&state);
    }

    pMasterVoice->DestroyVoice();//释放资源
    pSourceVoice->DestroyVoice();//释放资源
    pEngine->Release();//释放资源
    CoUninitialize();//释放资源

    delete[]pData;//释放资源
    pData = NULL;

    return 0;
}
