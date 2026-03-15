#include<Audio.h>
#include<iostream>
using namespace std;

int main() {
	CoInitializeEx(nullptr, COINIT_MULTITHREADED);

	DirectX::AudioEngine audioEngine;
	DirectX::SoundEffect sound(&audioEngine, L"potion.wav");

	auto s = sound.CreateInstance();
	s->Play(true);


	while (true) {
		Sleep(1000);
		cout << s->IsLooped() << endl;
	}
}