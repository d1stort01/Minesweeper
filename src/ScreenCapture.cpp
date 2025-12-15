#include "ScreenCapture.hpp"
#include <iostream>

bool ScreenCapture::Initialize()
{
    constexpr D3D_FEATURE_LEVEL deviceFeatureLevel = D3D_FEATURE_LEVEL::D3D_FEATURE_LEVEL_11_0;
    if (FAILED(D3D11CreateDevice(
        nullptr,
        D3D_DRIVER_TYPE::D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0,
        &deviceFeatureLevel,
        1,
        D3D11_SDK_VERSION,
        &_device,
        nullptr,
        &_deviceContext)))
    {
        return false;
    }

    ComPtr<IDXGIDevice>  dxgi_device;
    ComPtr<IDXGIAdapter> dxgi_adapter;
    ComPtr<IDXGIOutput>  dxgi_output;
    ComPtr<IDXGIOutput1> dxgi_output1;

    // Get the DXGI device interface from the D3D11 device.
    HRESULT hr = _device.As(&dxgi_device);
    if (FAILED(hr)) return false;

    // Get the parent DXGI adapter that owns this device.
    hr = dxgi_device->GetAdapter(dxgi_adapter.GetAddressOf());
    if (FAILED(hr)) return false;

    // Enumerate the first output (primary monitor) attached to the adapter.
    hr = dxgi_adapter->EnumOutputs(0, dxgi_output.GetAddressOf());
    if (FAILED(hr)) return false;

    // Upgrade the output interface to IDXGIOutput1 (requires DXGI 1.2+).
    hr = dxgi_output.As(&dxgi_output1);
    if (FAILED(hr)) return false;

    // Acquire duplication
    hr = dxgi_output1->DuplicateOutput(_device.Get(), &_duplication);
    if (FAILED(hr)) return false;

    return true;
}

Mat ScreenCapture::GetScreen()
{
    static Mat screen_mat;
    static Mat bgr_mat;

    ComPtr<IDXGIResource> desktop_res = nullptr;
    DXGI_OUTDUPL_FRAME_INFO frame_info;

    // Try to grab the next desktop frame (non-blocking call)
    HRESULT hr = _duplication->AcquireNextFrame(1000, &frame_info, &desktop_res);
    if (FAILED(hr)) {
        std::cout << "Failed to acquire frame from output duplication!\n";
        return bgr_mat;
    }

    // Get the underlying ID3D11Texture2D interface
    ComPtr<ID3D11Texture2D> desktop_texture;
    hr = desktop_res.As(&desktop_texture);
    if (FAILED(hr))
    {
        // Must release frame lock before exit
        _duplication->ReleaseFrame();
        return bgr_mat;
    }

    // Retrieve texture description and resize OpenCV buffers if resolution changed
    D3D11_TEXTURE2D_DESC desc;
    desktop_texture->GetDesc(&desc);
    if (screen_mat.empty() ||
        screen_mat.size() != cv::Size(desc.Width, desc.Height))
    {
        screen_mat.create(desc.Height, desc.Width, CV_8UC4);
        bgr_mat.create(desc.Height, desc.Width, CV_8UC3);
    }

    // Create a CPU-readable staging texture
    D3D11_TEXTURE2D_DESC cpu_desc = desc;
    cpu_desc.Usage = D3D11_USAGE_STAGING;
    cpu_desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    cpu_desc.BindFlags = 0;
    cpu_desc.MiscFlags = 0;

    ComPtr<ID3D11Texture2D> cpu_texture;
    hr = _device->CreateTexture2D(&cpu_desc, nullptr, &cpu_texture);
    if (FAILED(hr))
    {
        _duplication->ReleaseFrame();
        return bgr_mat;
    }

    // Copy GPU texture ¡ú CPU staging texture
    _deviceContext->CopyResource(cpu_texture.Get(), desktop_texture.Get());

    // Map staging texture into CPU address space
    D3D11_MAPPED_SUBRESOURCE mapped{};
    hr = _deviceContext->Map(cpu_texture.Get(), 0, D3D11_MAP_READ, 0, &mapped);
    if (SUCCEEDED(hr))
    {
        const UINT src_pitch = mapped.RowPitch; // GPU row size (may include padding)
        const UINT dst_pitch = desc.Width * 4;  // OpenCV row size (BGRA = 4 bytes per pixel)
        BYTE* src = reinterpret_cast<BYTE*>(mapped.pData);
        BYTE* dst = screen_mat.ptr<BYTE>(0);

        // Copy each row separately to handle potential pitch mismatch
        for (UINT y = 0; y < desc.Height; ++y)
            memcpy(dst + y * dst_pitch, src + y * src_pitch, dst_pitch);

        // Release CPU access immediately to free GPU memory
        _deviceContext->Unmap(cpu_texture.Get(), 0);

        // BGRA ¡ú BGR
        cvtColor(screen_mat, bgr_mat, COLOR_BGRA2BGR);
    }

    // Release frame lock immediately to unblock DWM
    _duplication->ReleaseFrame();

    return bgr_mat;
}
