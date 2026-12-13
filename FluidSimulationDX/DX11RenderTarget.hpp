#pragma once

#include <d3d11.h>
#include <wrl/client.h>

struct DX11RenderTarget {
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> rtv;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv;
    int width = 0;
    int height = 0;
    float texelSizeX = 0.0f;
    float texelSizeY = 0.0f;

    bool create(ID3D11Device* device, int w, int h, DXGI_FORMAT format);
    void reset();
};

struct DoubleRenderTarget {
    int width = 0;
    int height = 0;
    float texelSizeX = 0.0f;
    float texelSizeY = 0.0f;
    DX11RenderTarget read;
    DX11RenderTarget write;

    bool create(ID3D11Device* device, int w, int h, DXGI_FORMAT format);
    void swap();
    void reset();
};
