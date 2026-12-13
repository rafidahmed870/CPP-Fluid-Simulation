#include "Shader.hpp"
#include <iostream>
#include <stdexcept>

static std::string injectKeywords(const std::string& source, const std::vector<std::string>& keywords) {
    if (keywords.empty()) return source;
    const std::string versionLine = "#version 330 core\n";
    std::string defines;
    for (const auto& kw : keywords) {
        defines += "#define " + kw + "\n";
    }
    if (source.rfind("#version 330 core", 0) == 0) {
        auto nl = source.find('\n');
        return source.substr(0, nl + 1) + defines + source.substr(nl + 1);
    }
    return versionLine + defines + source;
}

GLuint GLProgram::compileShader(GLenum type, const std::string& source, const std::vector<std::string>& keywords) {
    std::string fullSource = injectKeywords(source, keywords);
    const char* srcPtr = fullSource.c_str();

    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &srcPtr, nullptr);
    glCompileShader(shader);

    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLint logLen = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLen);
        std::string infoLog(static_cast<std::size_t>(logLen > 0 ? logLen : 1), '\0');
        glGetShaderInfoLog(shader, logLen, nullptr, infoLog.data());
        std::cerr << "GLSL Compile Error:\n" << infoLog << std::endl;
        glDeleteShader(shader);
        throw std::runtime_error("Failed to compile GLSL shader");
    }
    return shader;
}

GLProgram::GLProgram(GLuint vertexShader, GLuint fragmentShader) {
    program_ = glCreateProgram();
    glAttachShader(program_, vertexShader);
    glAttachShader(program_, fragmentShader);
    glLinkProgram(program_);

    GLint linked = 0;
    glGetProgramiv(program_, GL_LINK_STATUS, &linked);
    if (!linked) {
        GLint logLen = 0;
        glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &logLen);
        std::string infoLog(static_cast<std::size_t>(logLen > 0 ? logLen : 1), '\0');
        glGetProgramInfoLog(program_, logLen, nullptr, infoLog.data());
        std::cerr << "Program Link Error:\n" << infoLog << std::endl;
        throw std::runtime_error("Failed to link OpenGL program");
    }

    GLint uniformCount = 0;
    glGetProgramiv(program_, GL_ACTIVE_UNIFORMS, &uniformCount);
    for (GLint i = 0; i < uniformCount; ++i) {
        char nameBuf[256];
        GLsizei length = 0;
        GLint size = 0;
        GLenum type = 0;
        glGetActiveUniform(program_, static_cast<GLuint>(i), sizeof(nameBuf), &length, &size, &type, nameBuf);
        std::string name(nameBuf, static_cast<std::size_t>(length));
        uniforms_[name] = glGetUniformLocation(program_, name.c_str());
    }
}

GLProgram::~GLProgram() {
    if (program_ != 0) {
        glDeleteProgram(program_);
    }
}

GLProgram::GLProgram(GLProgram&& other) noexcept
    : program_(other.program_), uniforms_(std::move(other.uniforms_)) {
    other.program_ = 0;
}

GLProgram& GLProgram::operator=(GLProgram&& other) noexcept {
    if (this != &other) {
        if (program_ != 0) glDeleteProgram(program_);
        program_ = other.program_;
        uniforms_ = std::move(other.uniforms_);
        other.program_ = 0;
    }
    return *this;
}

void GLProgram::bind() const {
    glUseProgram(program_);
}

GLint GLProgram::uniform(const std::string& name) const {
    auto it = uniforms_.find(name);
    return it != uniforms_.end() ? it->second : -1;
}

Material::Material(GLuint vertexShader, const std::string& fragmentSource)
    : vertexShader_(vertexShader), fragmentSource_(fragmentSource) {}

void Material::setKeywords(const std::vector<std::string>& keywords) {
    std::size_t hash = 0;
    for (const auto& kw : keywords) {
        hash ^= std::hash<std::string>{}(kw) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
    }
    auto it = programs_.find(hash);
    if (it == programs_.end()) {
        GLuint frag = GLProgram::compileShader(GL_FRAGMENT_SHADER, fragmentSource_, keywords);
        auto [inserted, _] = programs_.emplace(hash, GLProgram(vertexShader_, frag));
        glDeleteShader(frag);
        activeProgram_ = &inserted->second;
    } else {
        activeProgram_ = &it->second;
    }
}

void Material::bind() const {
    if (activeProgram_) activeProgram_->bind();
}

GLint Material::uniform(const std::string& name) const {
    return activeProgram_ ? activeProgram_->uniform(name) : -1;
}
