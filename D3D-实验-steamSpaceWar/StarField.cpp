#include"pch.h"
#include"StarField.h"
extern IDirect3DDevice9* _d3dDevice;

struct VertexPoint {
	float x, y, z, rhw;
	DWORD color;
};

struct VertexStar {
	float x, y;
	DWORD color;
};

IDirect3DVertexBuffer9* _vertexBufferStar = nullptr;
std::vector<VertexStar>vecStar;

void nStarField::Create() {
	_d3dDevice->CreateVertexBuffer(sizeof(VertexPoint) * 3600, D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, D3DFVF_XYZRHW | D3DFVF_DIFFUSE, D3DPOOL_DEFAULT, &_vertexBufferStar, 0);
}

void nStarField::Init() {
	vecStar.clear();
	VertexStar sampleStar;
	for (int i = 0; i < 600; ++i) {
		sampleStar.x = rand() % 800;
		sampleStar.y = rand() % 600;
		sampleStar.color = D3DCOLOR_XRGB(rand(), rand(), rand());
		vecStar.push_back(sampleStar);
	}
}

void nStarField::Render() {
	static int callCounter;
	callCounter++;

	VertexPoint* _vpoint = nullptr;
	_vertexBufferStar->Lock(0, 0, (void**)&_vpoint, 0);
	int offset = 0;
	for (auto& s : vecStar) {
		float scoot = callCounter * (s.color & 0xFF) / (4.f * 255.f);
		float newy = s.y - scoot;
		while (newy < 0)newy += 600;
		VertexPoint& vs = *(_vpoint + offset);
		vs.x = s.x;
		vs.y = newy;
		vs.z = 1;
		vs.rhw = 1;
		vs.color = s.color;

		offset++;
	}
	_vertexBufferStar->Unlock();
	_d3dDevice->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
	_d3dDevice->SetStreamSource(0, _vertexBufferStar, 0, sizeof(VertexPoint));
	_d3dDevice->DrawPrimitive(D3DPT_POINTLIST, 0, vecStar.size());
}