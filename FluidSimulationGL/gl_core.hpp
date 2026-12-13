#pragma once

// Self-contained OpenGL 3.3 Core loader using GLFW3.
// Eliminates external GLAD/GLEW Python codegen dependencies across Windows, macOS, and Linux.

#ifdef __APPLE__
    #define GLFW_INCLUDE_GLCOREARB
    #include <GLFW/glfw3.h>
    inline bool initOpenGL33() { return true; }
#else
    #include <GLFW/glfw3.h>
    #include <cstddef>
    #include <cstdint>

    #ifndef APIENTRY
        #ifdef _WIN32
            #define APIENTRY __stdcall
        #else
            #define APIENTRY
        #endif
    #endif

    // OpenGL 1.3 - 3.3 Core constants
    #ifndef GL_TEXTURE0
        #define GL_TEXTURE0 0x84C0
    #endif
    #ifndef GL_CLAMP_TO_EDGE
        #define GL_CLAMP_TO_EDGE 0x812F
    #endif
    #ifndef GL_ARRAY_BUFFER
        #define GL_ARRAY_BUFFER 0x8892
    #endif
    #ifndef GL_ELEMENT_ARRAY_BUFFER
        #define GL_ELEMENT_ARRAY_BUFFER 0x8893
    #endif
    #ifndef GL_STATIC_DRAW
        #define GL_STATIC_DRAW 0x88E4
    #endif
    #ifndef GL_FRAGMENT_SHADER
        #define GL_FRAGMENT_SHADER 0x8B30
    #endif
    #ifndef GL_VERTEX_SHADER
        #define GL_VERTEX_SHADER 0x8B31
    #endif
    #ifndef GL_COMPILE_STATUS
        #define GL_COMPILE_STATUS 0x8B81
    #endif
    #ifndef GL_LINK_STATUS
        #define GL_LINK_STATUS 0x8B82
    #endif
    #ifndef GL_INFO_LOG_LENGTH
        #define GL_INFO_LOG_LENGTH 0x8B84
    #endif
    #ifndef GL_ACTIVE_UNIFORMS
        #define GL_ACTIVE_UNIFORMS 0x8B86
    #endif
    #ifndef GL_FRAMEBUFFER
        #define GL_FRAMEBUFFER 0x8D40
    #endif
    #ifndef GL_COLOR_ATTACHMENT0
        #define GL_COLOR_ATTACHMENT0 0x8CE0
    #endif
    #ifndef GL_FRAMEBUFFER_COMPLETE
        #define GL_FRAMEBUFFER_COMPLETE 0x8CD5
    #endif
    #ifndef GL_RGBA16F
        #define GL_RGBA16F 0x881A
    #endif
    #ifndef GL_RG16F
        #define GL_RG16F 0x822F
    #endif
    #ifndef GL_R16F
        #define GL_R16F 0x822D
    #endif
    #ifndef GL_RG
        #define GL_RG 0x8227
    #endif
    #ifndef GL_HALF_FLOAT
        #define GL_HALF_FLOAT 0x140B
    #endif

    using GLchar       = char;
    using GLintptr     = std::ptrdiff_t;
    using GLsizeiptr   = std::ptrdiff_t;

    using PFNGLACTIVETEXTUREPROC = void (APIENTRY*)(GLenum);
    using PFNGLCREATESHADERPROC = GLuint (APIENTRY*)(GLenum);
    using PFNGLSHADERSOURCEPROC = void (APIENTRY*)(GLuint, GLsizei, const GLchar* const*, const GLint*);
    using PFNGLCOMPILESHADERPROC = void (APIENTRY*)(GLuint);
    using PFNGLGETSHADERIVPROC = void (APIENTRY*)(GLuint, GLenum, GLint*);
    using PFNGLGETSHADERINFOLOGPROC = void (APIENTRY*)(GLuint, GLsizei, GLsizei*, GLchar*);
    using PFNGLDELETESHADERPROC = void (APIENTRY*)(GLuint);
    using PFNGLCREATEPROGRAMPROC = GLuint (APIENTRY*)();
    using PFNGLATTACHSHADERPROC = void (APIENTRY*)(GLuint, GLuint);
    using PFNGLLINKPROGRAMPROC = void (APIENTRY*)(GLuint);
    using PFNGLGETPROGRAMIVPROC = void (APIENTRY*)(GLuint, GLenum, GLint*);
    using PFNGLGETPROGRAMINFOLOGPROC = void (APIENTRY*)(GLuint, GLsizei, GLsizei*, GLchar*);
    using PFNGLUSEPROGRAMPROC = void (APIENTRY*)(GLuint);
    using PFNGLDELETEPROGRAMPROC = void (APIENTRY*)(GLuint);
    using PFNGLGETUNIFORMLOCATIONPROC = GLint (APIENTRY*)(GLuint, const GLchar*);
    using PFNGLGETACTIVEUNIFORMPROC = void (APIENTRY*)(GLuint, GLuint, GLsizei, GLsizei*, GLint*, GLenum*, GLchar*);
    using PFNGLUNIFORM1IPROC = void (APIENTRY*)(GLint, GLint);
    using PFNGLUNIFORM1FPROC = void (APIENTRY*)(GLint, GLfloat);
    using PFNGLUNIFORM2FPROC = void (APIENTRY*)(GLint, GLfloat, GLfloat);
    using PFNGLUNIFORM3FPROC = void (APIENTRY*)(GLint, GLfloat, GLfloat, GLfloat);
    using PFNGLUNIFORM4FPROC = void (APIENTRY*)(GLint, GLfloat, GLfloat, GLfloat, GLfloat);
    using PFNGLGENFRAMEBUFFERSPROC = void (APIENTRY*)(GLsizei, GLuint*);
    using PFNGLBINDFRAMEBUFFERPROC = void (APIENTRY*)(GLenum, GLuint);
    using PFNGLDELETEFRAMEBUFFERSPROC = void (APIENTRY*)(GLsizei, const GLuint*);
    using PFNGLFRAMEBUFFERTEXTURE2DPROC = void (APIENTRY*)(GLenum, GLenum, GLenum, GLuint, GLint);
    using PFNGLCHECKFRAMEBUFFERSTATUSPROC = GLenum (APIENTRY*)(GLenum);
    using PFNGLGENVERTEXARRAYSPROC = void (APIENTRY*)(GLsizei, GLuint*);
    using PFNGLBINDVERTEXARRAYPROC = void (APIENTRY*)(GLuint);
    using PFNGLDELETEVERTEXARRAYSPROC = void (APIENTRY*)(GLsizei, const GLuint*);
    using PFNGLGENBUFFERSPROC = void (APIENTRY*)(GLsizei, GLuint*);
    using PFNGLBINDBUFFERPROC = void (APIENTRY*)(GLenum, GLuint);
    using PFNGLDELETEBUFFERSPROC = void (APIENTRY*)(GLsizei, const GLuint*);
    using PFNGLBUFFERDATAPROC = void (APIENTRY*)(GLenum, GLsizeiptr, const void*, GLenum);
    using PFNGLENABLEVERTEXATTRIBARRAYPROC = void (APIENTRY*)(GLuint);
    using PFNGLVERTEXATTRIBPOINTERPROC = void (APIENTRY*)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);

    inline PFNGLACTIVETEXTUREPROC glActiveTexture = nullptr;
    inline PFNGLCREATESHADERPROC glCreateShader = nullptr;
    inline PFNGLSHADERSOURCEPROC glShaderSource = nullptr;
    inline PFNGLCOMPILESHADERPROC glCompileShader = nullptr;
    inline PFNGLGETSHADERIVPROC glGetShaderiv = nullptr;
    inline PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog = nullptr;
    inline PFNGLDELETESHADERPROC glDeleteShader = nullptr;
    inline PFNGLCREATEPROGRAMPROC glCreateProgram = nullptr;
    inline PFNGLATTACHSHADERPROC glAttachShader = nullptr;
    inline PFNGLLINKPROGRAMPROC glLinkProgram = nullptr;
    inline PFNGLGETPROGRAMIVPROC glGetProgramiv = nullptr;
    inline PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog = nullptr;
    inline PFNGLUSEPROGRAMPROC glUseProgram = nullptr;
    inline PFNGLDELETEPROGRAMPROC glDeleteProgram = nullptr;
    inline PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation = nullptr;
    inline PFNGLGETACTIVEUNIFORMPROC glGetActiveUniform = nullptr;
    inline PFNGLUNIFORM1IPROC glUniform1i = nullptr;
    inline PFNGLUNIFORM1FPROC glUniform1f = nullptr;
    inline PFNGLUNIFORM2FPROC glUniform2f = nullptr;
    inline PFNGLUNIFORM3FPROC glUniform3f = nullptr;
    inline PFNGLUNIFORM4FPROC glUniform4f = nullptr;
    inline PFNGLGENFRAMEBUFFERSPROC glGenFramebuffers = nullptr;
    inline PFNGLBINDFRAMEBUFFERPROC glBindFramebuffer = nullptr;
    inline PFNGLDELETEFRAMEBUFFERSPROC glDeleteFramebuffers = nullptr;
    inline PFNGLFRAMEBUFFERTEXTURE2DPROC glFramebufferTexture2D = nullptr;
    inline PFNGLCHECKFRAMEBUFFERSTATUSPROC glCheckFramebufferStatus = nullptr;
    inline PFNGLGENVERTEXARRAYSPROC glGenVertexArrays = nullptr;
    inline PFNGLBINDVERTEXARRAYPROC glBindVertexArray = nullptr;
    inline PFNGLDELETEVERTEXARRAYSPROC glDeleteVertexArrays = nullptr;
    inline PFNGLGENBUFFERSPROC glGenBuffers = nullptr;
    inline PFNGLBINDBUFFERPROC glBindBuffer = nullptr;
    inline PFNGLDELETEBUFFERSPROC glDeleteBuffers = nullptr;
    inline PFNGLBUFFERDATAPROC glBufferData = nullptr;
    inline PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray = nullptr;
    inline PFNGLVERTEXATTRIBPOINTERPROC glVertexAttribPointer = nullptr;

    template <typename T>
    inline bool loadGLFunc(T& fn, const char* name) {
        fn = reinterpret_cast<T>(glfwGetProcAddress(name));
        return fn != nullptr;
    }

    inline bool initOpenGL33() {
        bool ok = true;
        ok &= loadGLFunc(glActiveTexture, "glActiveTexture");
        ok &= loadGLFunc(glCreateShader, "glCreateShader");
        ok &= loadGLFunc(glShaderSource, "glShaderSource");
        ok &= loadGLFunc(glCompileShader, "glCompileShader");
        ok &= loadGLFunc(glGetShaderiv, "glGetShaderiv");
        ok &= loadGLFunc(glGetShaderInfoLog, "glGetShaderInfoLog");
        ok &= loadGLFunc(glDeleteShader, "glDeleteShader");
        ok &= loadGLFunc(glCreateProgram, "glCreateProgram");
        ok &= loadGLFunc(glAttachShader, "glAttachShader");
        ok &= loadGLFunc(glLinkProgram, "glLinkProgram");
        ok &= loadGLFunc(glGetProgramiv, "glGetProgramiv");
        ok &= loadGLFunc(glGetProgramInfoLog, "glGetProgramInfoLog");
        ok &= loadGLFunc(glUseProgram, "glUseProgram");
        ok &= loadGLFunc(glDeleteProgram, "glDeleteProgram");
        ok &= loadGLFunc(glGetUniformLocation, "glGetUniformLocation");
        ok &= loadGLFunc(glGetActiveUniform, "glGetActiveUniform");
        ok &= loadGLFunc(glUniform1i, "glUniform1i");
        ok &= loadGLFunc(glUniform1f, "glUniform1f");
        ok &= loadGLFunc(glUniform2f, "glUniform2f");
        ok &= loadGLFunc(glUniform3f, "glUniform3f");
        ok &= loadGLFunc(glUniform4f, "glUniform4f");
        ok &= loadGLFunc(glGenFramebuffers, "glGenFramebuffers");
        ok &= loadGLFunc(glBindFramebuffer, "glBindFramebuffer");
        ok &= loadGLFunc(glDeleteFramebuffers, "glDeleteFramebuffers");
        ok &= loadGLFunc(glFramebufferTexture2D, "glFramebufferTexture2D");
        ok &= loadGLFunc(glCheckFramebufferStatus, "glCheckFramebufferStatus");
        ok &= loadGLFunc(glGenVertexArrays, "glGenVertexArrays");
        ok &= loadGLFunc(glBindVertexArray, "glBindVertexArray");
        ok &= loadGLFunc(glDeleteVertexArrays, "glDeleteVertexArrays");
        ok &= loadGLFunc(glGenBuffers, "glGenBuffers");
        ok &= loadGLFunc(glBindBuffer, "glBindBuffer");
        ok &= loadGLFunc(glDeleteBuffers, "glDeleteBuffers");
        ok &= loadGLFunc(glBufferData, "glBufferData");
        ok &= loadGLFunc(glEnableVertexAttribArray, "glEnableVertexAttribArray");
        ok &= loadGLFunc(glVertexAttribPointer, "glVertexAttribPointer");
        return ok;
    }
#endif
