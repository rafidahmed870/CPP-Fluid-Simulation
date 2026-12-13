#pragma once

#include "DX11RenderTarget.hpp"
#include "FluidConfig.hpp"
#include <d3d11.h>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>
#include <wrl/client.h>

struct SimConstantBuffer {
    float texelSize[2];
    float extraVec2[2];
    float color4[4];
    float params0[4];
    float params1[4];
};

struct DX11PointerState {
    float texcoordX = 0.0f;
    float texcoordY = 0.0f;
    float prevTexcoordX = 0.0f;
    float prevTexcoordY = 0.0f;
    float deltaX = 0.0f;
    float deltaY = 0.0f;
    bool down = false;
    bool moved = false;
    ColorRGB color{0.12f, 0.0f, 1.0f};
};

class FluidSimulationDX11 {
public:
    FluidSimulationDX11(ID3D11Device* device, ID3D11DeviceContext* context, int width, int height, const FluidConfig& cfg = FluidConfig{});

    void resize(int width, int height);
    void reinitSimTextures();
    void update(float dt);
    void render();

    // Blit the composited output texture straight onto an external RTV
    // (e.g. the DXGI swap-chain backbuffer).
    void blitToBackbuffer(ID3D11RenderTargetView* rtv, int w, int h);

    void onPointerDown(float normX, float normY);
    void onPointerMove(float normX, float normY);
    void onPointerUp();

    void multipleSplats(int amount);
    void clear();
    void togglePause();

    FluidConfig& config() { return config_; }
    ID3D11ShaderResourceView* outputSRV() const { return output_.srv.Get(); }
    int width() const { return width_; }
    int height() const { return height_; }

private:
    void initPipelineStates();
    void initFramebuffers();
    void initBloomFramebuffers();
    void initSunraysFramebuffers();

    Microsoft::WRL::ComPtr<ID3D11VertexShader> compileVS(const char* src);
    Microsoft::WRL::ComPtr<ID3D11PixelShader> compilePS(const std::string& src, const std::vector<std::string>& defines = {});
    ID3D11PixelShader* getDisplayShader();

    void updateCBuffer(const SimConstantBuffer& data);
    // Low-level draw helper that can target any RTV (used by blitToBackbuffer).
    void drawQuadToRTV(ID3D11VertexShader* vs, ID3D11PixelShader* ps,
                       ID3D11RenderTargetView* rtv, int w, int h,
                       ID3D11ShaderResourceView* srv0 = nullptr,
                       ID3D11BlendState* blend = nullptr);
    void drawQuad(ID3D11VertexShader* vs, ID3D11PixelShader* ps, const DX11RenderTarget* target,
                  ID3D11ShaderResourceView* srv0 = nullptr,
                  ID3D11ShaderResourceView* srv1 = nullptr,
                  ID3D11ShaderResourceView* srv2 = nullptr,
                  ID3D11BlendState* blend = nullptr);

    void step(float dt);
    void splat(float x, float y, float dx, float dy, const ColorRGB& color);
    void splatPointer(const DX11PointerState& pointer);
    void applyBloom(const DX11RenderTarget& source, DX11RenderTarget& destination);
    void applySunrays(const DX11RenderTarget& source, DX11RenderTarget& mask, DX11RenderTarget& destination);
    void blur(DX11RenderTarget& target, DX11RenderTarget& temp, int iterations);

    std::pair<int, int> getResolution(int resolution) const;
    float correctDeltaX(float delta) const;
    float correctDeltaY(float delta) const;
    float correctRadius(float radius) const;
    ColorRGB generateColor();
    float random01();

    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* context_ = nullptr;
    int width_ = 960;
    int height_ = 640;
    FluidConfig config_;
    DX11PointerState pointer_;
    float colorUpdateTimer_ = 0.0f;
    std::mt19937 rng_{std::random_device{}()};

    Microsoft::WRL::ComPtr<ID3D11Buffer> cbuffer_;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> linearClamp_;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> pointClamp_;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizer_;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthDisabled_;
    Microsoft::WRL::ComPtr<ID3D11BlendState> blendAdditive_;
    Microsoft::WRL::ComPtr<ID3D11BlendState> blendAlpha_;

    Microsoft::WRL::ComPtr<ID3D11VertexShader> baseVS_;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> blurVS_;

    Microsoft::WRL::ComPtr<ID3D11PixelShader> blurPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> copyPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> clearPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> colorPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> splatPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> advectionPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> divergencePS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> curlPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> vorticityPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> pressurePS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> gradientSubtractPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> bloomPrefilterPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> bloomBlurPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> bloomFinalPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> sunraysMaskPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> sunraysPS_;
    std::unordered_map<std::size_t, Microsoft::WRL::ComPtr<ID3D11PixelShader>> displayVariants_;

    DoubleRenderTarget dye_;
    DoubleRenderTarget velocity_;
    DX11RenderTarget divergence_;
    DX11RenderTarget curl_;
    DoubleRenderTarget pressure_;
    DX11RenderTarget bloom_;
    std::vector<DX11RenderTarget> bloomTargets_;
    DX11RenderTarget sunrays_;
    DX11RenderTarget sunraysTemp_;
    DX11RenderTarget output_;
};
