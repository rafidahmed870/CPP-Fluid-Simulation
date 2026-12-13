#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "FluidSimulationDX11.hpp"
#include "HLSLShaders.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <d3dcompiler.h>
#include <stdexcept>

namespace {

ColorRGB hsvToRgb(float h, float s, float v) {
    float r = 0, g = 0, b = 0;
    int i = static_cast<int>(std::floor(h * 6.0f));
    float f = h * 6.0f - static_cast<float>(i);
    float p = v * (1.0f - s);
    float q = v * (1.0f - f * s);
    float t = v * (1.0f - (1.0f - f) * s);

    switch (i % 6) {
        case 0: r = v; g = t; b = p; break;
        case 1: r = q; g = v; b = p; break;
        case 2: r = p; g = v; b = t; break;
        case 3: r = p; g = q; b = v; break;
        case 4: r = t; g = p; b = v; break;
        case 5: r = v; g = p; b = q; break;
    }
    return {r, g, b};
}

} // namespace

FluidSimulationDX11::FluidSimulationDX11(ID3D11Device* device, ID3D11DeviceContext* context,
                                         int width, int height, const FluidConfig& cfg)
    : device_(device), context_(context), width_(std::max(1, width)), height_(std::max(1, height)), config_(cfg) {
    initPipelineStates();
    initFramebuffers();
    multipleSplats(12);
}

Microsoft::WRL::ComPtr<ID3D11VertexShader> FluidSimulationDX11::compileVS(const char* src) {
    Microsoft::WRL::ComPtr<ID3DBlob> blob, err;
    HRESULT hr = D3DCompile(src, std::strlen(src), nullptr, nullptr, nullptr, "main", "vs_5_0", 0, 0,
                            blob.GetAddressOf(), err.GetAddressOf());
    if (FAILED(hr)) {
        std::string msg = err ? std::string(static_cast<const char*>(err->GetBufferPointer()), err->GetBufferSize()) : "VS compile error";
        throw std::runtime_error(msg);
    }
    Microsoft::WRL::ComPtr<ID3D11VertexShader> vs;
    device_->CreateVertexShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, vs.GetAddressOf());
    return vs;
}

Microsoft::WRL::ComPtr<ID3D11PixelShader> FluidSimulationDX11::compilePS(const std::string& src, const std::vector<std::string>& defines) {
    std::string fullSrc = std::string(FluidHLSL::CommonHeader) + src;
    std::vector<D3D_SHADER_MACRO> macros;
    macros.reserve(defines.size() + 1);
    for (const auto& d : defines) {
        macros.push_back({d.c_str(), "1"});
    }
    macros.push_back({nullptr, nullptr});

    Microsoft::WRL::ComPtr<ID3DBlob> blob, err;
    HRESULT hr = D3DCompile(fullSrc.c_str(), fullSrc.size(), nullptr, macros.data(), nullptr, "main", "ps_5_0", 0, 0,
                            blob.GetAddressOf(), err.GetAddressOf());
    if (FAILED(hr)) {
        std::string msg = err ? std::string(static_cast<const char*>(err->GetBufferPointer()), err->GetBufferSize()) : "PS compile error";
        throw std::runtime_error(msg);
    }
    Microsoft::WRL::ComPtr<ID3D11PixelShader> ps;
    device_->CreatePixelShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, ps.GetAddressOf());
    return ps;
}

void FluidSimulationDX11::initPipelineStates() {
    D3D11_BUFFER_DESC cbDesc{};
    cbDesc.ByteWidth = sizeof(SimConstantBuffer);
    cbDesc.Usage = D3D11_USAGE_DYNAMIC;
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    device_->CreateBuffer(&cbDesc, nullptr, cbuffer_.GetAddressOf());

    D3D11_SAMPLER_DESC sampDesc{};
    sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    device_->CreateSamplerState(&sampDesc, linearClamp_.GetAddressOf());

    sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    device_->CreateSamplerState(&sampDesc, pointClamp_.GetAddressOf());

    D3D11_RASTERIZER_DESC rastDesc{};
    rastDesc.FillMode = D3D11_FILL_SOLID;
    rastDesc.CullMode = D3D11_CULL_NONE;
    device_->CreateRasterizerState(&rastDesc, rasterizer_.GetAddressOf());

    D3D11_DEPTH_STENCIL_DESC dsDesc{};
    dsDesc.DepthEnable = FALSE;
    device_->CreateDepthStencilState(&dsDesc, depthDisabled_.GetAddressOf());

    D3D11_BLEND_DESC addDesc{};
    addDesc.RenderTarget[0].BlendEnable = TRUE;
    addDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    addDesc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
    addDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    addDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    addDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    addDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    addDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    device_->CreateBlendState(&addDesc, blendAdditive_.GetAddressOf());

    D3D11_BLEND_DESC alphaDesc{};
    alphaDesc.RenderTarget[0].BlendEnable = TRUE;
    alphaDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    alphaDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    alphaDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    alphaDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    alphaDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    alphaDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    alphaDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    device_->CreateBlendState(&alphaDesc, blendAlpha_.GetAddressOf());

    baseVS_ = compileVS(FluidHLSL::BaseVS);
    blurVS_ = compileVS(FluidHLSL::BlurVS);

    // BlurPS uses BlurPSIn directly without CommonHeader
    {
        Microsoft::WRL::ComPtr<ID3DBlob> blob;
        D3DCompile(FluidHLSL::BlurPS, std::strlen(FluidHLSL::BlurPS), nullptr, nullptr, nullptr, "main", "ps_5_0", 0, 0, blob.GetAddressOf(), nullptr);
        device_->CreatePixelShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, blurPS_.GetAddressOf());
    }

    copyPS_ = compilePS(FluidHLSL::CopyPS);
    clearPS_ = compilePS(FluidHLSL::ClearPS);
    colorPS_ = compilePS(FluidHLSL::ColorPS);
    splatPS_ = compilePS(FluidHLSL::SplatPS);
    advectionPS_ = compilePS(FluidHLSL::AdvectionPS);
    divergencePS_ = compilePS(FluidHLSL::DivergencePS);
    curlPS_ = compilePS(FluidHLSL::CurlPS);
    vorticityPS_ = compilePS(FluidHLSL::VorticityPS);
    pressurePS_ = compilePS(FluidHLSL::PressurePS);
    gradientSubtractPS_ = compilePS(FluidHLSL::GradientSubtractPS);
    bloomPrefilterPS_ = compilePS(FluidHLSL::BloomPrefilterPS);
    bloomBlurPS_ = compilePS(FluidHLSL::BloomBlurPS);
    bloomFinalPS_ = compilePS(FluidHLSL::BloomFinalPS);
    sunraysMaskPS_ = compilePS(FluidHLSL::SunraysMaskPS);
    sunraysPS_ = compilePS(FluidHLSL::SunraysPS);
}

ID3D11PixelShader* FluidSimulationDX11::getDisplayShader() {
    std::vector<std::string> defs;
    if (config_.shading) defs.emplace_back("SHADING");
    if (config_.bloom) defs.emplace_back("BLOOM");
    if (config_.sunrays) defs.emplace_back("SUNRAYS");

    std::size_t key = (config_.shading ? 1u : 0u) | (config_.bloom ? 2u : 0u) | (config_.sunrays ? 4u : 0u);
    auto it = displayVariants_.find(key);
    if (it == displayVariants_.end()) {
        auto [ins, _] = displayVariants_.emplace(key, compilePS(FluidHLSL::DisplayPS, defs));
        return ins->second.Get();
    }
    return it->second.Get();
}

std::pair<int, int> FluidSimulationDX11::getResolution(int resolution) const {
    float aspectRatio = static_cast<float>(width_) / static_cast<float>(std::max(1, height_));
    if (aspectRatio < 1.0f) aspectRatio = 1.0f / aspectRatio;
    int minRes = resolution;
    int maxRes = static_cast<int>(std::round(static_cast<float>(resolution) * aspectRatio));
    if (width_ > height_) return {maxRes, minRes};
    return {minRes, maxRes};
}

void FluidSimulationDX11::initFramebuffers() {
    auto [simW, simH] = getResolution(config_.simResolution);
    auto [dyeW, dyeH] = getResolution(config_.dyeResolution);

    dye_.create(device_, dyeW, dyeH, DXGI_FORMAT_R16G16B16A16_FLOAT);
    velocity_.create(device_, simW, simH, DXGI_FORMAT_R16G16_FLOAT);
    divergence_.create(device_, simW, simH, DXGI_FORMAT_R16_FLOAT);
    curl_.create(device_, simW, simH, DXGI_FORMAT_R16_FLOAT);
    pressure_.create(device_, simW, simH, DXGI_FORMAT_R16_FLOAT);
    output_.create(device_, width_, height_, DXGI_FORMAT_R8G8B8A8_UNORM);

    initBloomFramebuffers();
    initSunraysFramebuffers();
}

void FluidSimulationDX11::initBloomFramebuffers() {
    auto [w, h] = getResolution(config_.bloomResolution);
    bloom_.create(device_, w, h, DXGI_FORMAT_R16G16B16A16_FLOAT);
    bloomTargets_.clear();
    bloomTargets_.resize(static_cast<std::size_t>(config_.bloomIterations));

    int count = 0;
    for (int i = 0; i < config_.bloomIterations; ++i) {
        int bw = w >> (i + 1);
        int bh = h >> (i + 1);
        if (bw < 2 || bh < 2) break;
        bloomTargets_[static_cast<std::size_t>(i)].create(device_, bw, bh, DXGI_FORMAT_R16G16B16A16_FLOAT);
        ++count;
    }
    bloomTargets_.resize(static_cast<std::size_t>(count));
}

void FluidSimulationDX11::initSunraysFramebuffers() {
    auto [w, h] = getResolution(config_.sunraysResolution);
    sunrays_.create(device_, w, h, DXGI_FORMAT_R16_FLOAT);
    sunraysTemp_.create(device_, w, h, DXGI_FORMAT_R16_FLOAT);
}

void FluidSimulationDX11::resize(int width, int height) {
    width = std::max(1, width);
    height = std::max(1, height);
    if (width_ == width && height_ == height) return;
    width_ = width;
    height_ = height;
    initFramebuffers();
}

void FluidSimulationDX11::reinitSimTextures() {
    initFramebuffers();
}

void FluidSimulationDX11::updateCBuffer(const SimConstantBuffer& data) {
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (SUCCEEDED(context_->Map(cbuffer_.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        std::memcpy(mapped.pData, &data, sizeof(SimConstantBuffer));
        context_->Unmap(cbuffer_.Get(), 0);
    }
}

void FluidSimulationDX11::drawQuad(ID3D11VertexShader* vs, ID3D11PixelShader* ps, const DX11RenderTarget* target,
                                   ID3D11ShaderResourceView* srv0,
                                   ID3D11ShaderResourceView* srv1,
                                   ID3D11ShaderResourceView* srv2,
                                   ID3D11BlendState* blend) {
    if (!target) return;

    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(target->width);
    vp.Height = static_cast<float>(target->height);
    vp.MaxDepth = 1.0f;
    context_->RSSetViewports(1, &vp);
    context_->RSSetState(rasterizer_.Get());
    context_->OMSetDepthStencilState(depthDisabled_.Get(), 0);

    float blendFactor[4] = {0, 0, 0, 0};
    context_->OMSetBlendState(blend, blendFactor, 0xffffffff);

    ID3D11RenderTargetView* rtvs[] = {target->rtv.Get()};
    context_->OMSetRenderTargets(1, rtvs, nullptr);

    context_->IASetInputLayout(nullptr);
    context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    context_->VSSetShader(vs, nullptr, 0);
    context_->VSSetConstantBuffers(0, 1, cbuffer_.GetAddressOf());
    context_->PSSetShader(ps, nullptr, 0);
    context_->PSSetConstantBuffers(0, 1, cbuffer_.GetAddressOf());

    ID3D11SamplerState* samplers[] = {linearClamp_.Get(), pointClamp_.Get()};
    context_->PSSetSamplers(0, 2, samplers);

    ID3D11ShaderResourceView* srvs[] = {srv0, srv1, srv2};
    context_->PSSetShaderResources(0, 3, srvs);

    context_->Draw(3, 0);

    ID3D11ShaderResourceView* nullSrvs[3] = {nullptr, nullptr, nullptr};
    context_->PSSetShaderResources(0, 3, nullSrvs);
}

float FluidSimulationDX11::random01() {
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    return dist(rng_);
}

ColorRGB FluidSimulationDX11::generateColor() {
    ColorRGB c = hsvToRgb(random01(), 1.0f, 1.0f);
    c.r *= 0.15f;
    c.g *= 0.15f;
    c.b *= 0.15f;
    return c;
}

float FluidSimulationDX11::correctDeltaX(float delta) const {
    float aspect = static_cast<float>(width_) / static_cast<float>(std::max(1, height_));
    if (aspect < 1.0f) delta *= aspect;
    return delta;
}

float FluidSimulationDX11::correctDeltaY(float delta) const {
    float aspect = static_cast<float>(width_) / static_cast<float>(std::max(1, height_));
    if (aspect > 1.0f) delta /= aspect;
    return delta;
}

float FluidSimulationDX11::correctRadius(float radius) const {
    float aspect = static_cast<float>(width_) / static_cast<float>(std::max(1, height_));
    if (aspect > 1.0f) radius *= aspect;
    return radius;
}

void FluidSimulationDX11::onPointerDown(float normX, float normY) {
    pointer_.down = true;
    pointer_.moved = false;
    pointer_.texcoordX = std::clamp(normX, 0.0f, 1.0f);
    pointer_.texcoordY = std::clamp(normY, 0.0f, 1.0f);
    pointer_.prevTexcoordX = pointer_.texcoordX;
    pointer_.prevTexcoordY = pointer_.texcoordY;
    pointer_.deltaX = 0.0f;
    pointer_.deltaY = 0.0f;
    pointer_.color = generateColor();
}

void FluidSimulationDX11::onPointerMove(float normX, float normY) {
    if (!pointer_.down) return;
    pointer_.prevTexcoordX = pointer_.texcoordX;
    pointer_.prevTexcoordY = pointer_.texcoordY;
    pointer_.texcoordX = std::clamp(normX, 0.0f, 1.0f);
    pointer_.texcoordY = std::clamp(normY, 0.0f, 1.0f);
    pointer_.deltaX = correctDeltaX(pointer_.texcoordX - pointer_.prevTexcoordX);
    pointer_.deltaY = correctDeltaY(pointer_.texcoordY - pointer_.prevTexcoordY);
    pointer_.moved = std::abs(pointer_.deltaX) > 0.0f || std::abs(pointer_.deltaY) > 0.0f;
}

void FluidSimulationDX11::onPointerUp() {
    pointer_.down = false;
}

void FluidSimulationDX11::splat(float x, float y, float dx, float dy, const ColorRGB& color) {
    SimConstantBuffer cb{};
    cb.extraVec2[0] = x;
    cb.extraVec2[1] = y;
    cb.color4[0] = dx;
    cb.color4[1] = dy;
    cb.color4[2] = 0.0f;
    cb.color4[3] = 1.0f;
    cb.params0[1] = correctRadius(config_.splatRadius / 100.0f);
    cb.params0[2] = static_cast<float>(width_) / static_cast<float>(std::max(1, height_));
    updateCBuffer(cb);

    drawQuad(baseVS_.Get(), splatPS_.Get(), &velocity_.write, velocity_.read.srv.Get());
    velocity_.swap();

    cb.color4[0] = color.r;
    cb.color4[1] = color.g;
    cb.color4[2] = color.b;
    updateCBuffer(cb);

    drawQuad(baseVS_.Get(), splatPS_.Get(), &dye_.write, dye_.read.srv.Get());
    dye_.swap();
}

void FluidSimulationDX11::splatPointer(const DX11PointerState& pointer) {
    splat(pointer.texcoordX, pointer.texcoordY,
          pointer.deltaX * config_.splatForce,
          pointer.deltaY * config_.splatForce,
          pointer.color);
}

void FluidSimulationDX11::multipleSplats(int amount) {
    for (int i = 0; i < amount; ++i) {
        ColorRGB c = generateColor();
        c.r *= 10.0f;
        c.g *= 10.0f;
        c.b *= 10.0f;
        splat(random01(), random01(), 1000.0f * (random01() - 0.5f), 1000.0f * (random01() - 0.5f), c);
    }
}

void FluidSimulationDX11::clear() {
    SimConstantBuffer cb{};
    cb.params0[0] = 0.0f;
    updateCBuffer(cb);

    drawQuad(baseVS_.Get(), clearPS_.Get(), &dye_.write, dye_.read.srv.Get());
    dye_.swap();

    drawQuad(baseVS_.Get(), clearPS_.Get(), &velocity_.write, velocity_.read.srv.Get());
    velocity_.swap();
}

void FluidSimulationDX11::togglePause() {
    config_.paused = !config_.paused;
}

void FluidSimulationDX11::update(float dt) {
    dt = std::min(dt, 0.016666f);
    if (config_.colorful) {
        colorUpdateTimer_ += dt * config_.colorUpdateSpeed;
        if (colorUpdateTimer_ >= 1.0f) {
            colorUpdateTimer_ = std::fmod(colorUpdateTimer_, 1.0f);
            pointer_.color = generateColor();
        }
    }
    if (pointer_.moved) {
        pointer_.moved = false;
        splatPointer(pointer_);
    }
    if (!config_.paused) {
        step(dt);
    }
}

void FluidSimulationDX11::step(float dt) {
    SimConstantBuffer cb{};
    cb.texelSize[0] = velocity_.texelSizeX;
    cb.texelSize[1] = velocity_.texelSizeY;
    cb.params0[0] = dt;
    cb.params0[2] = config_.curl;

    // 1. Curl
    updateCBuffer(cb);
    drawQuad(baseVS_.Get(), curlPS_.Get(), &curl_, velocity_.read.srv.Get());

    // 2. Vorticity
    drawQuad(baseVS_.Get(), vorticityPS_.Get(), &velocity_.write, velocity_.read.srv.Get(), curl_.srv.Get());
    velocity_.swap();

    // 3. Divergence
    drawQuad(baseVS_.Get(), divergencePS_.Get(), &divergence_, velocity_.read.srv.Get());

    // 4. Pressure Clear
    cb.params0[0] = config_.pressure;
    updateCBuffer(cb);
    drawQuad(baseVS_.Get(), clearPS_.Get(), &pressure_.write, pressure_.read.srv.Get());
    pressure_.swap();

    // 5. Jacobi Pressure Iterations
    updateCBuffer(cb);
    for (int i = 0; i < config_.pressureIterations; ++i) {
        drawQuad(baseVS_.Get(), pressurePS_.Get(), &pressure_.write, divergence_.srv.Get(), pressure_.read.srv.Get());
        pressure_.swap();
    }

    // 6. Gradient Subtract
    drawQuad(baseVS_.Get(), gradientSubtractPS_.Get(), &velocity_.write, pressure_.read.srv.Get(), velocity_.read.srv.Get());
    velocity_.swap();

    // 7. Velocity Advection
    cb.params0[0] = dt;
    cb.params0[1] = config_.velocityDissipation;
    updateCBuffer(cb);
    drawQuad(baseVS_.Get(), advectionPS_.Get(), &velocity_.write, velocity_.read.srv.Get(), velocity_.read.srv.Get());
    velocity_.swap();

    // 8. Dye Advection
    cb.params0[1] = config_.densityDissipation;
    updateCBuffer(cb);
    drawQuad(baseVS_.Get(), advectionPS_.Get(), &dye_.write, velocity_.read.srv.Get(), dye_.read.srv.Get());
    dye_.swap();
}

void FluidSimulationDX11::applyBloom(const DX11RenderTarget& source, DX11RenderTarget& destination) {
    if (bloomTargets_.size() < 2) return;
    const DX11RenderTarget* last = &destination;

    SimConstantBuffer cb{};
    float knee = config_.bloomThreshold * config_.bloomSoftKnee + 0.0001f;
    cb.params0[0] = config_.bloomThreshold;
    cb.params1[0] = config_.bloomThreshold - knee;
    cb.params1[1] = knee * 2.0f;
    cb.params1[2] = 0.25f / knee;
    updateCBuffer(cb);
    drawQuad(baseVS_.Get(), bloomPrefilterPS_.Get(), last, source.srv.Get());

    for (auto& dest : bloomTargets_) {
        cb.texelSize[0] = last->texelSizeX;
        cb.texelSize[1] = last->texelSizeY;
        updateCBuffer(cb);
        drawQuad(baseVS_.Get(), bloomBlurPS_.Get(), &dest, last->srv.Get());
        last = &dest;
    }

    for (int i = static_cast<int>(bloomTargets_.size()) - 2; i >= 0; --i) {
        DX11RenderTarget& baseTex = bloomTargets_[static_cast<std::size_t>(i)];
        cb.texelSize[0] = last->texelSizeX;
        cb.texelSize[1] = last->texelSizeY;
        updateCBuffer(cb);
        drawQuad(baseVS_.Get(), bloomBlurPS_.Get(), &baseTex, last->srv.Get(), nullptr, nullptr, blendAdditive_.Get());
        last = &baseTex;
    }

    cb.texelSize[0] = last->texelSizeX;
    cb.texelSize[1] = last->texelSizeY;
    cb.params0[1] = config_.bloomIntensity;
    updateCBuffer(cb);
    drawQuad(baseVS_.Get(), bloomFinalPS_.Get(), &destination, last->srv.Get());
}

void FluidSimulationDX11::applySunrays(const DX11RenderTarget& source, DX11RenderTarget& mask, DX11RenderTarget& destination) {
    SimConstantBuffer cb{};
    updateCBuffer(cb);
    drawQuad(baseVS_.Get(), sunraysMaskPS_.Get(), &mask, source.srv.Get());

    cb.params0[2] = config_.sunraysWeight;
    updateCBuffer(cb);
    drawQuad(baseVS_.Get(), sunraysPS_.Get(), &destination, mask.srv.Get());
}

void FluidSimulationDX11::blur(DX11RenderTarget& target, DX11RenderTarget& temp, int iterations) {
    SimConstantBuffer cb{};
    for (int i = 0; i < iterations; ++i) {
        cb.texelSize[0] = target.texelSizeX;
        cb.texelSize[1] = 0.0f;
        updateCBuffer(cb);
        drawQuad(blurVS_.Get(), blurPS_.Get(), &temp, target.srv.Get());

        cb.texelSize[0] = 0.0f;
        cb.texelSize[1] = target.texelSizeY;
        updateCBuffer(cb);
        drawQuad(blurVS_.Get(), blurPS_.Get(), &target, temp.srv.Get());
    }
}

void FluidSimulationDX11::render() {
    if (config_.bloom) {
        applyBloom(dye_.read, bloom_);
    }
    if (config_.sunrays) {
        applySunrays(dye_.read, dye_.write, sunrays_);
        blur(sunrays_, sunraysTemp_, 1);
    }

    SimConstantBuffer cb{};
    cb.color4[0] = config_.backColor.r;
    cb.color4[1] = config_.backColor.g;
    cb.color4[2] = config_.backColor.b;
    cb.color4[3] = 1.0f;
    updateCBuffer(cb);
    drawQuad(baseVS_.Get(), colorPS_.Get(), &output_);

    cb.texelSize[0] = output_.texelSizeX;
    cb.texelSize[1] = output_.texelSizeY;
    updateCBuffer(cb);
    drawQuad(baseVS_.Get(), getDisplayShader(), &output_,
             dye_.read.srv.Get(),
             config_.bloom ? bloom_.srv.Get() : nullptr,
             config_.sunrays ? sunrays_.srv.Get() : nullptr,
             blendAlpha_.Get());
}

void FluidSimulationDX11::drawQuadToRTV(ID3D11VertexShader* vs, ID3D11PixelShader* ps,
                                        ID3D11RenderTargetView* rtv, int w, int h,
                                        ID3D11ShaderResourceView* srv0,
                                        ID3D11BlendState* blend) {
    if (!rtv || w < 1 || h < 1) return;

    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(w); vp.Height = static_cast<float>(h); vp.MaxDepth = 1.0f;
    context_->RSSetViewports(1, &vp);
    context_->RSSetState(rasterizer_.Get());
    context_->OMSetDepthStencilState(depthDisabled_.Get(), 0);
    float bf[4]{};
    context_->OMSetBlendState(blend, bf, 0xffffffff);

    ID3D11RenderTargetView* rtvs[] = {rtv};
    context_->OMSetRenderTargets(1, rtvs, nullptr);
    context_->IASetInputLayout(nullptr);
    context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context_->VSSetShader(vs, nullptr, 0);
    context_->VSSetConstantBuffers(0, 1, cbuffer_.GetAddressOf());
    context_->PSSetShader(ps, nullptr, 0);
    context_->PSSetConstantBuffers(0, 1, cbuffer_.GetAddressOf());

    ID3D11SamplerState* samplers[] = {linearClamp_.Get(), pointClamp_.Get()};
    context_->PSSetSamplers(0, 2, samplers);

    ID3D11ShaderResourceView* srvs[] = {srv0, nullptr, nullptr};
    context_->PSSetShaderResources(0, 3, srvs);
    context_->Draw(3, 0);

    ID3D11ShaderResourceView* nulls[3]{};
    context_->PSSetShaderResources(0, 3, nulls);
}

void FluidSimulationDX11::blitToBackbuffer(ID3D11RenderTargetView* rtv, int w, int h) {
    SimConstantBuffer cb{};
    updateCBuffer(cb);
    drawQuadToRTV(baseVS_.Get(), copyPS_.Get(), rtv, w, h, output_.srv.Get());
}
