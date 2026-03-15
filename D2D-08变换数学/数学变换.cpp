#include<iostream>
using namespace std;

#include<d2d1.h>

#pragma comment(lib,"d2d1.lib")

void PrintMatrix(D2D1_MATRIX_3X2_F& m) {
	cout << m._11 << "," << m._12 << endl;
	cout << m._21 << "," << m._22 << endl;
	cout << m._31 << "," << m._32 << endl;
}
int main() {
	cout << "д╛хо:" << endl;
	D2D1_MATRIX_3X2_F matrix{};
	PrintMatrix(matrix);

	cout << "Identity:" << endl;
	matrix = D2D1::Matrix3x2F::Identity();
	PrintMatrix(matrix);

	cout << "Translation:" << endl;
	matrix = D2D1::Matrix3x2F::Translation(4, 5);
	PrintMatrix(matrix);

	cout << "Scale:" << endl;
	matrix = D2D1::Matrix3x2F::Scale(5, 2, { 6,6 });
	PrintMatrix(matrix);
	
	cout << "Rotation:" << endl;
	matrix = D2D1::Matrix3x2F::Rotation(2, { 0,0 });
	PrintMatrix(matrix);

	cout << "Skew:" << endl;
	matrix = D2D1::Matrix3x2F::Skew(5, 2, { 3,5 });
	PrintMatrix(matrix);
}