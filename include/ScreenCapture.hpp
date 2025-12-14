#pragma once

#include <d3d11.h>
#include <dxgi1_3.h>
#include <wrl.h>
#include <windows.h>
#include <string>
#include <opencv2/opencv.hpp>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

using Microsoft::WRL::ComPtr;
using namespace cv;
using std::string;

class ScreenCapture
{
public:
    bool Initialize();
    Mat GetScreen();


private:
    ComPtr<ID3D11Device> _device = nullptr;
    ComPtr<ID3D11DeviceContext> _deviceContext = nullptr;
    ComPtr<IDXGIOutputDuplication> _duplication = nullptr;

    Mat screen_mat;
    Mat bgr_mat;
};

