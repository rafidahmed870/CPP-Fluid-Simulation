#pragma once

#include "FluidConfig.hpp"
#include "Framebuffer.hpp"
#include "Shader.hpp"
#include <memory>
#include <random>
#include <vector>

struct PointerState {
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

class FluidSimulation {
public:
    FluidSimulation(int width, int height, const FluidConfig& config = FluidConfig{});
    ~FluidSimulation();

    void resize(int width, int height);
    void update(float dt);
    void render();

    void onPointerDown(double x, double y);
    void onPointerMove(double x, double y);
    void onPointerUp();

    void multipleSplats(int amount);
    void clear();
    void togglePause();

    FluidConfig& config() { return config_; }

private:
    void initQuad();
    void initPrograms();
    void initFramebuffers();
    void initBloomFramebuffers();
    void initSunraysFramebuffers();
    void updateKeywords();

    void blit(const FBO* target, bool clearBuffer = false) const;
    void step(float dt);
    void splat(float x, float y, float dx, float dy, const ColorRGB& color);
    void splatPointer(const PointerState& pointer);
    void applyBloom(const FBO& source, FBO& destination);
    void applySunrays(const FBO& source, FBO& mask, FBO& destination);
    void blur(FBO& target, FBO& temp, int iterations);
    void drawColor(const FBO* target, const ColorRGB& color);
    void drawDisplay(const FBO* target);

    std::pair<int, int> getResolution(int resolution) const;
    float correctDeltaX(float delta) const;
    float correctDeltaY(float delta) const;
    float correctRadius(float radius) const;
    ColorRGB generateColor();
    float random01();

    int width_ = 1280;
    int height_ = 720;
    FluidConfig config_;
    PointerState pointer_;
    float colorUpdateTimer_ = 0.0f;
    std::mt19937 rng_{std::random_device{}()};

    GLuint quadVAO_ = 0;
    GLuint quadVBO_ = 0;
    GLuint quadEBO_ = 0;
    GLuint baseVS_ = 0;
    GLuint blurVS_ = 0;

    DoubleFBO dye_;
    DoubleFBO velocity_;
    FBO divergence_;
    FBO curl_;
    DoubleFBO pressure_;
    FBO bloom_;
    std::vector<FBO> bloomFramebuffers_;
    FBO sunrays_;
    FBO sunraysTemp_;

    std::unique_ptr<GLProgram> blurProgram_;
    std::unique_ptr<GLProgram> copyProgram_;
    std::unique_ptr<GLProgram> clearProgram_;
    std::unique_ptr<GLProgram> colorProgram_;
    std::unique_ptr<GLProgram> bloomPrefilterProgram_;
    std::unique_ptr<GLProgram> bloomBlurProgram_;
    std::unique_ptr<GLProgram> bloomFinalProgram_;
    std::unique_ptr<GLProgram> sunraysMaskProgram_;
    std::unique_ptr<GLProgram> sunraysProgram_;
    std::unique_ptr<GLProgram> splatProgram_;
    std::unique_ptr<GLProgram> advectionProgram_;
    std::unique_ptr<GLProgram> divergenceProgram_;
    std::unique_ptr<GLProgram> curlProgram_;
    std::unique_ptr<GLProgram> vorticityProgram_;
    std::unique_ptr<GLProgram> pressureProgram_;
    std::unique_ptr<GLProgram> gradientSubtractProgram_;
    std::unique_ptr<Material> displayMaterial_;
};
