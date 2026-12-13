#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "DX11RenderTarget.hpp"

#include <algorithm>
#include <utility>

bool DX11RenderTarget::create(ID3D11Device* device, int w, int h, DXGI_FORMAT format) {
    reset();
    width = std::max(1, w);
    height = std::max(1, h);
    texelSizeX = 1.0f / static_cast<float>(width);
    texelSizeY = 1.0f / static_cast<float>(height);

    D3D11_TEXTURE2D_DESC texDesc{};
    texDesc.Width = static_cast<UINT>(width);
    texDesc.Height = static_cast<UINT>(height);
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = format;
    texDesc.SampleDesc.Count = 1;
    texDesc.Usage = D3D11_USAGE_DEFAULT;
    texDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

    if (FAILED(device->CreateTexture2D(&texDesc, nullptr, texture.GetAddressOf()))) {
        return false;
    }
    if (FAILED(device->CreateRenderTargetView(texture.Get(), nullptr, rtv.GetAddressOf()))) {
        return false;
    }
    if (FAILED(device->CreateShaderResourceView(texture.Get(), nullptr, srv.GetAddressOf()))) {
        return false;
    }
    return true;
}

void DX11RenderTarget::reset() {
    srv.Reset();
    rtv.Reset();
    texture.Reset();
    width = 0;
    height = 0;
}

bool DoubleRenderTarget::create(ID3D11Device* device, int w, int h, DXGI_FORMAT format) {
    if (!read.create(device, w, h, format)) return false;
    if (!write.create(device, w, h, format)) return false;
    width = read.width;
    height = read.height;
    texelSizeX = read.texelSizeX;
    texelSizeY = read.texelSizeY;
    return true;
}

void DoubleRenderTarget::swap() {
    std::swap(read, write);
}

void DoubleRenderTarget::reset() {
    read.reset();
    write.reset();
}
