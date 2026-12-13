#include "Framebuffer.hpp"
#include <utility>

FBO::FBO(int w, int h, GLint internalFormat, GLenum format, GLenum type, GLint filter)
    : width(w), height(h), texelSizeX(1.0f / static_cast<float>(w)), texelSizeY(1.0f / static_cast<float>(h)) {
    glActiveTexture(GL_TEXTURE0);
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, w, h, 0, format, type, nullptr);

    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    glViewport(0, 0, w, h);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

FBO::~FBO() {
    destroy();
}

void FBO::destroy() {
    if (fbo != 0) {
        glDeleteFramebuffers(1, &fbo);
        fbo = 0;
    }
    if (texture != 0) {
        glDeleteTextures(1, &texture);
        texture = 0;
    }
}

FBO::FBO(FBO&& other) noexcept
    : texture(other.texture),
      fbo(other.fbo),
      width(other.width),
      height(other.height),
      texelSizeX(other.texelSizeX),
      texelSizeY(other.texelSizeY) {
    other.texture = 0;
    other.fbo = 0;
}

FBO& FBO::operator=(FBO&& other) noexcept {
    if (this != &other) {
        destroy();
        texture = other.texture;
        fbo = other.fbo;
        width = other.width;
        height = other.height;
        texelSizeX = other.texelSizeX;
        texelSizeY = other.texelSizeY;
        other.texture = 0;
        other.fbo = 0;
    }
    return *this;
}

int FBO::attach(int unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, texture);
    return unit;
}

DoubleFBO::DoubleFBO(int w, int h, GLint internalFormat, GLenum format, GLenum type, GLint filter)
    : width(w),
      height(h),
      texelSizeX(1.0f / static_cast<float>(w)),
      texelSizeY(1.0f / static_cast<float>(h)),
      read(w, h, internalFormat, format, type, filter),
      write(w, h, internalFormat, format, type, filter) {}

void DoubleFBO::swap() {
    std::swap(read, write);
}
