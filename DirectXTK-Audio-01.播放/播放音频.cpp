#include<Audio.h>
int main() {
	CoInitializeEx(nullptr, COINIT_MULTITHREADED);

	DirectX::AudioEngine audioEngine;
	DirectX::SoundEffect sound(&audioEngine, L"tkjq.wav");
	sound.Play();//火并忘

	while (true){
		Sleep(1000);
		sound.Play();//每play一下就放一次
	}
}