#pragma once

// Exact OpenGL 3.3 Core (#version 330 core) ports of all PavelDoGreat WebGL Fluid shaders

namespace FluidShaders {

inline constexpr const char* BaseVertex = R"GLSL(#version 330 core
layout(location = 0) in vec2 aPosition;
out vec2 vUv;
out vec2 vL;
out vec2 vR;
out vec2 vT;
out vec2 vB;
uniform vec2 texelSize;

void main() {
    vUv = aPosition * 0.5 + 0.5;
    vL = vUv - vec2(texelSize.x, 0.0);
    vR = vUv + vec2(texelSize.x, 0.0);
    vT = vUv + vec2(0.0, texelSize.y);
    vB = vUv - vec2(0.0, texelSize.y);
    gl_Position = vec4(aPosition, 0.0, 1.0);
}
)GLSL";

inline constexpr const char* BlurVertex = R"GLSL(#version 330 core
layout(location = 0) in vec2 aPosition;
out vec2 vUv;
out vec2 vL;
out vec2 vR;
uniform vec2 texelSize;

void main() {
    vUv = aPosition * 0.5 + 0.5;
    float offset = 1.33333333;
    vL = vUv - texelSize * offset;
    vR = vUv + texelSize * offset;
    gl_Position = vec4(aPosition, 0.0, 1.0);
}
)GLSL";

inline constexpr const char* Blur = R"GLSL(#version 330 core
in vec2 vUv;
in vec2 vL;
in vec2 vR;
uniform sampler2D uTexture;
out vec4 FragColor;

void main() {
    vec4 sum = texture(uTexture, vUv) * 0.29411764;
    sum += texture(uTexture, vL) * 0.35294117;
    sum += texture(uTexture, vR) * 0.35294117;
    FragColor = sum;
}
)GLSL";

inline constexpr const char* Copy = R"GLSL(#version 330 core
in vec2 vUv;
uniform sampler2D uTexture;
out vec4 FragColor;

void main() {
    FragColor = texture(uTexture, vUv);
}
)GLSL";

inline constexpr const char* Clear = R"GLSL(#version 330 core
in vec2 vUv;
uniform sampler2D uTexture;
uniform float value;
out vec4 FragColor;

void main() {
    FragColor = value * texture(uTexture, vUv);
}
)GLSL";

inline constexpr const char* Color = R"GLSL(#version 330 core
uniform vec4 color;
out vec4 FragColor;

void main() {
    FragColor = color;
}
)GLSL";

inline constexpr const char* Display = R"GLSL(#version 330 core
in vec2 vUv;
in vec2 vL;
in vec2 vR;
in vec2 vT;
in vec2 vB;
uniform sampler2D uTexture;
uniform sampler2D uBloom;
uniform sampler2D uSunrays;
uniform vec2 texelSize;
out vec4 FragColor;

vec3 linearToGamma(vec3 color) {
    color = max(color, vec3(0.0));
    return max(1.055 * pow(color, vec3(0.416666667)) - 0.055, vec3(0.0));
}

void main() {
    vec3 c = texture(uTexture, vUv).rgb;

#ifdef SHADING
    vec3 lc = texture(uTexture, vL).rgb;
    vec3 rc = texture(uTexture, vR).rgb;
    vec3 tc = texture(uTexture, vT).rgb;
    vec3 bc = texture(uTexture, vB).rgb;

    float dx = length(rc) - length(lc);
    float dy = length(tc) - length(bc);

    vec3 n = normalize(vec3(dx, dy, length(texelSize)));
    vec3 l = vec3(0.0, 0.0, 1.0);

    float diffuse = clamp(dot(n, l) + 0.7, 0.7, 1.0);
    c *= diffuse;
#endif

#ifdef BLOOM
    vec3 bloom = texture(uBloom, vUv).rgb;
#endif

#ifdef SUNRAYS
    float sunrays = texture(uSunrays, vUv).r;
    c *= sunrays;
    #ifdef BLOOM
        bloom *= sunrays;
    #endif
#endif

#ifdef BLOOM
    bloom = linearToGamma(bloom);
    c += bloom;
#endif

    float a = max(c.r, max(c.g, c.b));
    FragColor = vec4(c, a);
}
)GLSL";

inline constexpr const char* BloomPrefilter = R"GLSL(#version 330 core
in vec2 vUv;
uniform sampler2D uTexture;
uniform vec3 curve;
uniform float threshold;
out vec4 FragColor;

void main() {
    vec3 c = texture(uTexture, vUv).rgb;
    float br = max(c.r, max(c.g, c.b));
    float rq = clamp(br - curve.x, 0.0, curve.y);
    rq = curve.z * rq * rq;
    c *= max(rq, br - threshold) / max(br, 0.0001);
    FragColor = vec4(c, 0.0);
}
)GLSL";

inline constexpr const char* BloomBlur = R"GLSL(#version 330 core
in vec2 vL;
in vec2 vR;
in vec2 vT;
in vec2 vB;
uniform sampler2D uTexture;
out vec4 FragColor;

void main() {
    vec4 sum = vec4(0.0);
    sum += texture(uTexture, vL);
    sum += texture(uTexture, vR);
    sum += texture(uTexture, vT);
    sum += texture(uTexture, vB);
    sum *= 0.25;
    FragColor = sum;
}
)GLSL";

inline constexpr const char* BloomFinal = R"GLSL(#version 330 core
in vec2 vL;
in vec2 vR;
in vec2 vT;
in vec2 vB;
uniform sampler2D uTexture;
uniform float intensity;
out vec4 FragColor;

void main() {
    vec4 sum = vec4(0.0);
    sum += texture(uTexture, vL);
    sum += texture(uTexture, vR);
    sum += texture(uTexture, vT);
    sum += texture(uTexture, vB);
    sum *= 0.25;
    FragColor = sum * intensity;
}
)GLSL";

inline constexpr const char* SunraysMask = R"GLSL(#version 330 core
in vec2 vUv;
uniform sampler2D uTexture;
out vec4 FragColor;

void main() {
    vec4 c = texture(uTexture, vUv);
    float br = max(c.r, max(c.g, c.b));
    c.a = 1.0 - min(max(br * 20.0, 0.0), 0.8);
    FragColor = c;
}
)GLSL";

inline constexpr const char* Sunrays = R"GLSL(#version 330 core
in vec2 vUv;
uniform sampler2D uTexture;
uniform float weight;
out vec4 FragColor;

#define ITERATIONS 16

void main() {
    float Density = 0.3;
    float Decay = 0.95;
    float Exposure = 0.7;

    vec2 coord = vUv;
    vec2 dir = vUv - 0.5;

    dir *= 1.0 / float(ITERATIONS) * Density;
    float illuminationDecay = 1.0;

    float color = texture(uTexture, vUv).a;

    for (int i = 0; i < ITERATIONS; i++) {
        coord -= dir;
        float col = texture(uTexture, coord).a;
        color += col * illuminationDecay * weight;
        illuminationDecay *= Decay;
    }

    FragColor = vec4(color * Exposure, 0.0, 0.0, 1.0);
}
)GLSL";

inline constexpr const char* Splat = R"GLSL(#version 330 core
in vec2 vUv;
uniform sampler2D uTarget;
uniform float aspectRatio;
uniform vec3 color;
uniform vec2 point;
uniform float radius;
out vec4 FragColor;

void main() {
    vec2 p = vUv - point.xy;
    p.x *= aspectRatio;
    vec3 splat = exp(-dot(p, p) / radius) * color;
    vec3 base = texture(uTarget, vUv).xyz;
    FragColor = vec4(base + splat, 1.0);
}
)GLSL";

inline constexpr const char* Advection = R"GLSL(#version 330 core
in vec2 vUv;
uniform sampler2D uVelocity;
uniform sampler2D uSource;
uniform vec2 texelSize;
uniform float dt;
uniform float dissipation;
out vec4 FragColor;

void main() {
    vec2 coord = vUv - dt * texture(uVelocity, vUv).xy * texelSize;
    vec4 result = texture(uSource, coord);
    float decay = 1.0 + dissipation * dt;
    FragColor = result / decay;
}
)GLSL";

inline constexpr const char* Divergence = R"GLSL(#version 330 core
in vec2 vUv;
in vec2 vL;
in vec2 vR;
in vec2 vT;
in vec2 vB;
uniform sampler2D uVelocity;
out vec4 FragColor;

void main() {
    float L = texture(uVelocity, vL).x;
    float R = texture(uVelocity, vR).x;
    float T = texture(uVelocity, vT).y;
    float B = texture(uVelocity, vB).y;

    vec2 C = texture(uVelocity, vUv).xy;
    if (vL.x < 0.0) { L = -C.x; }
    if (vR.x > 1.0) { R = -C.x; }
    if (vT.y > 1.0) { T = -C.y; }
    if (vB.y < 0.0) { B = -C.y; }

    float div = 0.5 * (R - L + T - B);
    FragColor = vec4(div, 0.0, 0.0, 1.0);
}
)GLSL";

inline constexpr const char* Curl = R"GLSL(#version 330 core
in vec2 vUv;
in vec2 vL;
in vec2 vR;
in vec2 vT;
in vec2 vB;
uniform sampler2D uVelocity;
out vec4 FragColor;

void main() {
    float L = texture(uVelocity, vL).y;
    float R = texture(uVelocity, vR).y;
    float T = texture(uVelocity, vT).x;
    float B = texture(uVelocity, vB).x;
    float vorticity = R - L - T + B;
    FragColor = vec4(0.5 * vorticity, 0.0, 0.0, 1.0);
}
)GLSL";

inline constexpr const char* Vorticity = R"GLSL(#version 330 core
in vec2 vUv;
in vec2 vL;
in vec2 vR;
in vec2 vT;
in vec2 vB;
uniform sampler2D uVelocity;
uniform sampler2D uCurl;
uniform float curl;
uniform float dt;
out vec4 FragColor;

void main() {
    float L = texture(uCurl, vL).x;
    float R = texture(uCurl, vR).x;
    float T = texture(uCurl, vT).x;
    float B = texture(uCurl, vB).x;
    float C = texture(uCurl, vUv).x;

    vec2 force = 0.5 * vec2(abs(T) - abs(B), abs(R) - abs(L));
    force /= length(force) + 0.0001;
    force *= curl * C;
    force.y *= -1.0;

    vec2 velocity = texture(uVelocity, vUv).xy;
    velocity += force * dt;
    velocity = min(max(velocity, -1000.0), 1000.0);
    FragColor = vec4(velocity, 0.0, 1.0);
}
)GLSL";

inline constexpr const char* Pressure = R"GLSL(#version 330 core
in vec2 vUv;
in vec2 vL;
in vec2 vR;
in vec2 vT;
in vec2 vB;
uniform sampler2D uPressure;
uniform sampler2D uDivergence;
out vec4 FragColor;

void main() {
    float L = texture(uPressure, vL).x;
    float R = texture(uPressure, vR).x;
    float T = texture(uPressure, vT).x;
    float B = texture(uPressure, vB).x;
    float divergence = texture(uDivergence, vUv).x;
    float pressure = (L + R + B + T - divergence) * 0.25;
    FragColor = vec4(pressure, 0.0, 0.0, 1.0);
}
)GLSL";

inline constexpr const char* GradientSubtract = R"GLSL(#version 330 core
in vec2 vUv;
in vec2 vL;
in vec2 vR;
in vec2 vT;
in vec2 vB;
uniform sampler2D uPressure;
uniform sampler2D uVelocity;
out vec4 FragColor;

void main() {
    float L = texture(uPressure, vL).x;
    float R = texture(uPressure, vR).x;
    float T = texture(uPressure, vT).x;
    float B = texture(uPressure, vB).x;
    vec2 velocity = texture(uVelocity, vUv).xy;
    velocity.xy -= vec2(R - L, T - B);
    FragColor = vec4(velocity, 0.0, 1.0);
}
)GLSL";

} // namespace FluidShaders
