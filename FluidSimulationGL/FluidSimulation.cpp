#include "FluidSimulation.hpp"
#include "Shaders.hpp"
#include <algorithm>
#include <cmath>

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

FluidSimulation::FluidSimulation(int width, int height, const FluidConfig& config)
    : width_(std::max(1, width)), height_(std::max(1, height)), config_(config) {
    initQuad();
    initPrograms();
    updateKeywords();
    initFramebuffers();
    multipleSplats(12);
}

FluidSimulation::~FluidSimulation() {
    if (baseVS_) glDeleteShader(baseVS_);
    if (blurVS_) glDeleteShader(blurVS_);
    if (quadEBO_) glDeleteBuffers(1, &quadEBO_);
    if (quadVBO_) glDeleteBuffers(1, &quadVBO_);
    if (quadVAO_) glDeleteVertexArrays(1, &quadVAO_);
}

void FluidSimulation::initQuad() {
    const float vertices[] = {
        -1.0f, -1.0f,
        -1.0f,  1.0f,
         1.0f,  1.0f,
         1.0f, -1.0f
    };
    const unsigned short indices[] = {0, 1, 2, 0, 2, 3};

    glGenVertexArrays(1, &quadVAO_);
    glBindVertexArray(quadVAO_);

    glGenBuffers(1, &quadVBO_);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glGenBuffers(1, &quadEBO_);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadEBO_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glBindVertexArray(0);
}

void FluidSimulation::initPrograms() {
    baseVS_ = GLProgram::compileShader(GL_VERTEX_SHADER, FluidShaders::BaseVertex);
    blurVS_ = GLProgram::compileShader(GL_VERTEX_SHADER, FluidShaders::BlurVertex);

    auto makeProg = [&](GLuint vs, const char* fsSrc) {
        GLuint fs = GLProgram::compileShader(GL_FRAGMENT_SHADER, fsSrc);
        auto prog = std::make_unique<GLProgram>(vs, fs);
        glDeleteShader(fs);
        return prog;
    };

    blurProgram_ = makeProg(blurVS_, FluidShaders::Blur);
    copyProgram_ = makeProg(baseVS_, FluidShaders::Copy);
    clearProgram_ = makeProg(baseVS_, FluidShaders::Clear);
    colorProgram_ = makeProg(baseVS_, FluidShaders::Color);
    bloomPrefilterProgram_ = makeProg(baseVS_, FluidShaders::BloomPrefilter);
    bloomBlurProgram_ = makeProg(baseVS_, FluidShaders::BloomBlur);
    bloomFinalProgram_ = makeProg(baseVS_, FluidShaders::BloomFinal);
    sunraysMaskProgram_ = makeProg(baseVS_, FluidShaders::SunraysMask);
    sunraysProgram_ = makeProg(baseVS_, FluidShaders::Sunrays);
    splatProgram_ = makeProg(baseVS_, FluidShaders::Splat);
    advectionProgram_ = makeProg(baseVS_, FluidShaders::Advection);
    divergenceProgram_ = makeProg(baseVS_, FluidShaders::Divergence);
    curlProgram_ = makeProg(baseVS_, FluidShaders::Curl);
    vorticityProgram_ = makeProg(baseVS_, FluidShaders::Vorticity);
    pressureProgram_ = makeProg(baseVS_, FluidShaders::Pressure);
    gradientSubtractProgram_ = makeProg(baseVS_, FluidShaders::GradientSubtract);
    displayMaterial_ = std::make_unique<Material>(baseVS_, FluidShaders::Display);
}

std::pair<int, int> FluidSimulation::getResolution(int resolution) const {
    float aspectRatio = static_cast<float>(width_) / static_cast<float>(std::max(1, height_));
    if (aspectRatio < 1.0f) aspectRatio = 1.0f / aspectRatio;
    int minRes = resolution;
    int maxRes = static_cast<int>(std::round(static_cast<float>(resolution) * aspectRatio));
    if (width_ > height_) return {maxRes, minRes};
    return {minRes, maxRes};
}

void FluidSimulation::initFramebuffers() {
    auto [simW, simH] = getResolution(config_.simResolution);
    auto [dyeW, dyeH] = getResolution(config_.dyeResolution);

    glDisable(GL_BLEND);

    dye_ = DoubleFBO(dyeW, dyeH, GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, GL_LINEAR);
    velocity_ = DoubleFBO(simW, simH, GL_RG16F, GL_RG, GL_HALF_FLOAT, GL_LINEAR);
    divergence_ = FBO(simW, simH, GL_R16F, GL_RED, GL_HALF_FLOAT, GL_NEAREST);
    curl_ = FBO(simW, simH, GL_R16F, GL_RED, GL_HALF_FLOAT, GL_NEAREST);
    pressure_ = DoubleFBO(simW, simH, GL_R16F, GL_RED, GL_HALF_FLOAT, GL_NEAREST);

    initBloomFramebuffers();
    initSunraysFramebuffers();
}

void FluidSimulation::initBloomFramebuffers() {
    auto [w, h] = getResolution(config_.bloomResolution);
    bloom_ = FBO(w, h, GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, GL_LINEAR);
    bloomFramebuffers_.clear();

    for (int i = 0; i < config_.bloomIterations; ++i) {
        int bw = w >> (i + 1);
        int bh = h >> (i + 1);
        if (bw < 2 || bh < 2) break;
        bloomFramebuffers_.emplace_back(bw, bh, GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, GL_LINEAR);
    }
}

void FluidSimulation::initSunraysFramebuffers() {
    auto [w, h] = getResolution(config_.sunraysResolution);
    sunrays_ = FBO(w, h, GL_R16F, GL_RED, GL_HALF_FLOAT, GL_LINEAR);
    sunraysTemp_ = FBO(w, h, GL_R16F, GL_RED, GL_HALF_FLOAT, GL_LINEAR);
}

void FluidSimulation::updateKeywords() {
    std::vector<std::string> keywords;
    if (config_.shading) keywords.emplace_back("SHADING");
    if (config_.bloom) keywords.emplace_back("BLOOM");
    if (config_.sunrays) keywords.emplace_back("SUNRAYS");
    displayMaterial_->setKeywords(keywords);
}

void FluidSimulation::resize(int width, int height) {
    width = std::max(1, width);
    height = std::max(1, height);
    if (width_ == width && height_ == height) return;
    width_ = width;
    height_ = height;
    initFramebuffers();
}

void FluidSimulation::blit(const FBO* target, bool clearBuffer) const {
    if (target == nullptr) {
        glViewport(0, 0, width_, height_);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    } else {
        glViewport(0, 0, target->width, target->height);
        glBindFramebuffer(GL_FRAMEBUFFER, target->fbo);
    }
    if (clearBuffer) {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    glBindVertexArray(quadVAO_);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr);
}

float FluidSimulation::random01() {
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    return dist(rng_);
}

ColorRGB FluidSimulation::generateColor() {
    ColorRGB c = hsvToRgb(random01(), 1.0f, 1.0f);
    c.r *= 0.15f;
    c.g *= 0.15f;
    c.b *= 0.15f;
    return c;
}

float FluidSimulation::correctDeltaX(float delta) const {
    float aspect = static_cast<float>(width_) / static_cast<float>(std::max(1, height_));
    if (aspect < 1.0f) delta *= aspect;
    return delta;
}

float FluidSimulation::correctDeltaY(float delta) const {
    float aspect = static_cast<float>(width_) / static_cast<float>(std::max(1, height_));
    if (aspect > 1.0f) delta /= aspect;
    return delta;
}

float FluidSimulation::correctRadius(float radius) const {
    float aspect = static_cast<float>(width_) / static_cast<float>(std::max(1, height_));
    if (aspect > 1.0f) radius *= aspect;
    return radius;
}

void FluidSimulation::splat(float x, float y, float dx, float dy, const ColorRGB& color) {
    splatProgram_->bind();
    glUniform1i(splatProgram_->uniform("uTarget"), velocity_.read.attach(0));
    glUniform1f(splatProgram_->uniform("aspectRatio"), static_cast<float>(width_) / static_cast<float>(height_));
    glUniform2f(splatProgram_->uniform("point"), x, y);
    glUniform3f(splatProgram_->uniform("color"), dx, dy, 0.0f);
    glUniform1f(splatProgram_->uniform("radius"), correctRadius(config_.splatRadius / 100.0f));
    blit(&velocity_.write);
    velocity_.swap();

    glUniform1i(splatProgram_->uniform("uTarget"), dye_.read.attach(0));
    glUniform3f(splatProgram_->uniform("color"), color.r, color.g, color.b);
    blit(&dye_.write);
    dye_.swap();
}

void FluidSimulation::splatPointer(const PointerState& pointer) {
    float dx = pointer.deltaX * config_.splatForce;
    float dy = pointer.deltaY * config_.splatForce;
    splat(pointer.texcoordX, pointer.texcoordY, dx, dy, pointer.color);
}

void FluidSimulation::multipleSplats(int amount) {
    for (int i = 0; i < amount; ++i) {
        ColorRGB c = generateColor();
        c.r *= 10.0f;
        c.g *= 10.0f;
        c.b *= 10.0f;
        float x = random01();
        float y = random01();
        float dx = 1000.0f * (random01() - 0.5f);
        float dy = 1000.0f * (random01() - 0.5f);
        splat(x, y, dx, dy, c);
    }
}

void FluidSimulation::clear() {
    clearProgram_->bind();
    glUniform1f(clearProgram_->uniform("value"), 0.0f);

    glUniform1i(clearProgram_->uniform("uTexture"), dye_.read.attach(0));
    blit(&dye_.write);
    dye_.swap();

    glUniform1i(clearProgram_->uniform("uTexture"), velocity_.read.attach(0));
    blit(&velocity_.write);
    velocity_.swap();
}

void FluidSimulation::togglePause() {
    config_.paused = !config_.paused;
}

void FluidSimulation::onPointerDown(double x, double y) {
    pointer_.down = true;
    pointer_.moved = false;
    pointer_.texcoordX = static_cast<float>(x) / static_cast<float>(width_);
    pointer_.texcoordY = 1.0f - static_cast<float>(y) / static_cast<float>(height_);
    pointer_.prevTexcoordX = pointer_.texcoordX;
    pointer_.prevTexcoordY = pointer_.texcoordY;
    pointer_.deltaX = 0.0f;
    pointer_.deltaY = 0.0f;
    pointer_.color = generateColor();
}

void FluidSimulation::onPointerMove(double x, double y) {
    if (!pointer_.down) return;
    pointer_.prevTexcoordX = pointer_.texcoordX;
    pointer_.prevTexcoordY = pointer_.texcoordY;
    pointer_.texcoordX = static_cast<float>(x) / static_cast<float>(width_);
    pointer_.texcoordY = 1.0f - static_cast<float>(y) / static_cast<float>(height_);
    pointer_.deltaX = correctDeltaX(pointer_.texcoordX - pointer_.prevTexcoordX);
    pointer_.deltaY = correctDeltaY(pointer_.texcoordY - pointer_.prevTexcoordY);
    pointer_.moved = std::abs(pointer_.deltaX) > 0.0f || std::abs(pointer_.deltaY) > 0.0f;
}

void FluidSimulation::onPointerUp() {
    pointer_.down = false;
}

void FluidSimulation::update(float dt) {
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

void FluidSimulation::step(float dt) {
    glDisable(GL_BLEND);

    // 1. Curl
    curlProgram_->bind();
    glUniform2f(curlProgram_->uniform("texelSize"), velocity_.texelSizeX, velocity_.texelSizeY);
    glUniform1i(curlProgram_->uniform("uVelocity"), velocity_.read.attach(0));
    blit(&curl_);

    // 2. Vorticity Confinement
    vorticityProgram_->bind();
    glUniform2f(vorticityProgram_->uniform("texelSize"), velocity_.texelSizeX, velocity_.texelSizeY);
    glUniform1i(vorticityProgram_->uniform("uVelocity"), velocity_.read.attach(0));
    glUniform1i(vorticityProgram_->uniform("uCurl"), curl_.attach(1));
    glUniform1f(vorticityProgram_->uniform("curl"), config_.curl);
    glUniform1f(vorticityProgram_->uniform("dt"), dt);
    blit(&velocity_.write);
    velocity_.swap();

    // 3. Divergence
    divergenceProgram_->bind();
    glUniform2f(divergenceProgram_->uniform("texelSize"), velocity_.texelSizeX, velocity_.texelSizeY);
    glUniform1i(divergenceProgram_->uniform("uVelocity"), velocity_.read.attach(0));
    blit(&divergence_);

    // 4. Pressure Clear (warm start)
    clearProgram_->bind();
    glUniform1i(clearProgram_->uniform("uTexture"), pressure_.read.attach(0));
    glUniform1f(clearProgram_->uniform("value"), config_.pressure);
    blit(&pressure_.write);
    pressure_.swap();

    // 5. Jacobi Pressure Solver
    pressureProgram_->bind();
    glUniform2f(pressureProgram_->uniform("texelSize"), velocity_.texelSizeX, velocity_.texelSizeY);
    glUniform1i(pressureProgram_->uniform("uDivergence"), divergence_.attach(0));
    for (int i = 0; i < config_.pressureIterations; ++i) {
        glUniform1i(pressureProgram_->uniform("uPressure"), pressure_.read.attach(1));
        blit(&pressure_.write);
        pressure_.swap();
    }

    // 6. Gradient Subtract
    gradientSubtractProgram_->bind();
    glUniform2f(gradientSubtractProgram_->uniform("texelSize"), velocity_.texelSizeX, velocity_.texelSizeY);
    glUniform1i(gradientSubtractProgram_->uniform("uPressure"), pressure_.read.attach(0));
    glUniform1i(gradientSubtractProgram_->uniform("uVelocity"), velocity_.read.attach(1));
    blit(&velocity_.write);
    velocity_.swap();

    // 7. Velocity Advection
    advectionProgram_->bind();
    glUniform2f(advectionProgram_->uniform("texelSize"), velocity_.texelSizeX, velocity_.texelSizeY);
    int velId = velocity_.read.attach(0);
    glUniform1i(advectionProgram_->uniform("uVelocity"), velId);
    glUniform1i(advectionProgram_->uniform("uSource"), velId);
    glUniform1f(advectionProgram_->uniform("dt"), dt);
    glUniform1f(advectionProgram_->uniform("dissipation"), config_.velocityDissipation);
    blit(&velocity_.write);
    velocity_.swap();

    // 8. Dye Advection
    glUniform1i(advectionProgram_->uniform("uVelocity"), velocity_.read.attach(0));
    glUniform1i(advectionProgram_->uniform("uSource"), dye_.read.attach(1));
    glUniform1f(advectionProgram_->uniform("dissipation"), config_.densityDissipation);
    blit(&dye_.write);
    dye_.swap();
}

void FluidSimulation::applyBloom(const FBO& source, FBO& destination) {
    if (bloomFramebuffers_.size() < 2) return;
    const FBO* last = &destination;

    glDisable(GL_BLEND);
    bloomPrefilterProgram_->bind();
    float knee = config_.bloomThreshold * config_.bloomSoftKnee + 0.0001f;
    float curve0 = config_.bloomThreshold - knee;
    float curve1 = knee * 2.0f;
    float curve2 = 0.25f / knee;
    glUniform3f(bloomPrefilterProgram_->uniform("curve"), curve0, curve1, curve2);
    glUniform1f(bloomPrefilterProgram_->uniform("threshold"), config_.bloomThreshold);
    glUniform1i(bloomPrefilterProgram_->uniform("uTexture"), source.attach(0));
    blit(last);

    bloomBlurProgram_->bind();
    for (auto& dest : bloomFramebuffers_) {
        glUniform2f(bloomBlurProgram_->uniform("texelSize"), last->texelSizeX, last->texelSizeY);
        glUniform1i(bloomBlurProgram_->uniform("uTexture"), last->attach(0));
        blit(&dest);
        last = &dest;
    }

    glBlendFunc(GL_ONE, GL_ONE);
    glEnable(GL_BLEND);

    for (int i = static_cast<int>(bloomFramebuffers_.size()) - 2; i >= 0; --i) {
        FBO& baseTex = bloomFramebuffers_[static_cast<std::size_t>(i)];
        glUniform2f(bloomBlurProgram_->uniform("texelSize"), last->texelSizeX, last->texelSizeY);
        glUniform1i(bloomBlurProgram_->uniform("uTexture"), last->attach(0));
        blit(&baseTex);
        last = &baseTex;
    }

    glDisable(GL_BLEND);
    bloomFinalProgram_->bind();
    glUniform2f(bloomFinalProgram_->uniform("texelSize"), last->texelSizeX, last->texelSizeY);
    glUniform1i(bloomFinalProgram_->uniform("uTexture"), last->attach(0));
    glUniform1f(bloomFinalProgram_->uniform("intensity"), config_.bloomIntensity);
    blit(&destination);
}

void FluidSimulation::applySunrays(const FBO& source, FBO& mask, FBO& destination) {
    glDisable(GL_BLEND);
    sunraysMaskProgram_->bind();
    glUniform1i(sunraysMaskProgram_->uniform("uTexture"), source.attach(0));
    blit(&mask);

    sunraysProgram_->bind();
    glUniform1f(sunraysProgram_->uniform("weight"), config_.sunraysWeight);
    glUniform1i(sunraysProgram_->uniform("uTexture"), mask.attach(0));
    blit(&destination);
}

void FluidSimulation::blur(FBO& target, FBO& temp, int iterations) {
    blurProgram_->bind();
    for (int i = 0; i < iterations; ++i) {
        glUniform2f(blurProgram_->uniform("texelSize"), target.texelSizeX, 0.0f);
        glUniform1i(blurProgram_->uniform("uTexture"), target.attach(0));
        blit(&temp);

        glUniform2f(blurProgram_->uniform("texelSize"), 0.0f, target.texelSizeY);
        glUniform1i(blurProgram_->uniform("uTexture"), temp.attach(0));
        blit(&target);
    }
}

void FluidSimulation::drawColor(const FBO* target, const ColorRGB& color) {
    colorProgram_->bind();
    glUniform4f(colorProgram_->uniform("color"), color.r, color.g, color.b, 1.0f);
    blit(target);
}

void FluidSimulation::drawDisplay(const FBO* target) {
    int w = target == nullptr ? width_ : target->width;
    int h = target == nullptr ? height_ : target->height;

    displayMaterial_->bind();
    if (config_.shading) {
        glUniform2f(displayMaterial_->uniform("texelSize"), 1.0f / static_cast<float>(w), 1.0f / static_cast<float>(h));
    }
    glUniform1i(displayMaterial_->uniform("uTexture"), dye_.read.attach(0));
    if (config_.bloom) {
        glUniform1i(displayMaterial_->uniform("uBloom"), bloom_.attach(1));
    }
    if (config_.sunrays) {
        glUniform1i(displayMaterial_->uniform("uSunrays"), sunrays_.attach(2));
    }
    blit(target);
}

void FluidSimulation::render() {
    if (config_.bloom) {
        applyBloom(dye_.read, bloom_);
    }
    if (config_.sunrays) {
        applySunrays(dye_.read, dye_.write, sunrays_);
        blur(sunrays_, sunraysTemp_, 1);
    }

    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_BLEND);
    drawColor(nullptr, config_.backColor);
    drawDisplay(nullptr);
}
