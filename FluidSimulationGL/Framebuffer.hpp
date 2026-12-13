#pragma once

#include "gl_core.hpp"

struct FBO {
    GLuint texture = 0;
    GLuint fbo = 0;
    int width = 0;
    int height = 0;
    float texelSizeX = 0.0f;
    float texelSizeY = 0.0f;

    FBO() = default;
    FBO(int w, int h, GLint internalFormat, GLenum format, GLenum type, GLint filter);
    ~FBO();

    FBO(const FBO&) = delete;
    FBO& operator=(const FBO&) = delete;
    FBO(FBO&& other) noexcept;
    FBO& operator=(FBO&& other) noexcept;

    int attach(int unit) const;
    void destroy();
};

struct DoubleFBO {
    int width = 0;
    int height = 0;
    float texelSizeX = 0.0f;
    float texelSizeY = 0.0f;
    FBO read;
    FBO write;

    DoubleFBO() = default;
    DoubleFBO(int w, int h, GLint internalFormat, GLenum format, GLenum type, GLint filter);

    void swap();
};
