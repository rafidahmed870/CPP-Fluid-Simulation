#pragma once

#include "gl_core.hpp"
#include <string>
#include <unordered_map>
#include <vector>

class GLProgram {
public:
    GLProgram() = default;
    GLProgram(GLuint vertexShader, GLuint fragmentShader);
    ~GLProgram();

    GLProgram(const GLProgram&) = delete;
    GLProgram& operator=(const GLProgram&) = delete;
    GLProgram(GLProgram&& other) noexcept;
    GLProgram& operator=(GLProgram&& other) noexcept;

    void bind() const;
    GLint uniform(const std::string& name) const;

    static GLuint compileShader(GLenum type, const std::string& source, const std::vector<std::string>& keywords = {});

private:
    GLuint program_ = 0;
    std::unordered_map<std::string, GLint> uniforms_;
};

class Material {
public:
    Material(GLuint vertexShader, const std::string& fragmentSource);
    void setKeywords(const std::vector<std::string>& keywords);
    void bind() const;
    GLint uniform(const std::string& name) const;

private:
    GLuint vertexShader_ = 0;
    std::string fragmentSource_;
    std::unordered_map<std::size_t, GLProgram> programs_;
    const GLProgram* activeProgram_ = nullptr;
};
