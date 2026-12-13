#pragma once

// Exact DirectX 11 HLSL (Shader Model 5.0) ports of PavelDoGreat's Navier-Stokes Fluid Shaders

namespace FluidHLSL {

// Fullscreen triangle via SV_VertexID (no vertex buffer required!)
inline constexpr const char* BaseVS = R"HLSL(
cbuffer SimParams : register(b0) {
    float2 texelSize;
    float2 extraVec2;
    float4 color4;
    float4 params0;
    float4 params1;
};

struct VSOut {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
    float2 vL  : TEXCOORD1;
    float2 vR  : TEXCOORD2;
    float2 vT  : TEXCOORD3;
    float2 vB  : TEXCOORD4;
};

VSOut main(uint vid : SV_VertexID) {
    VSOut o;
    float2 uv = float2((vid << 1) & 2, vid & 2);
    o.pos = float4(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, 0.0, 1.0);
    o.uv  = uv;
    o.vL  = uv - float2(texelSize.x, 0.0);
    o.vR  = uv + float2(texelSize.x, 0.0);
    o.vT  = uv + float2(0.0, texelSize.y);
    o.vB  = uv - float2(0.0, texelSize.y);
    return o;
}
)HLSL";

inline constexpr const char* BlurVS = R"HLSL(
cbuffer SimParams : register(b0) {
    float2 texelSize;
    float2 extraVec2;
    float4 color4;
    float4 params0;
    float4 params1;
};

struct VSOut {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
    float2 vL  : TEXCOORD1;
    float2 vR  : TEXCOORD2;
};

VSOut main(uint vid : SV_VertexID) {
    VSOut o;
    float2 uv = float2((vid << 1) & 2, vid & 2);
    o.pos = float4(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, 0.0, 1.0);
    float offset = 1.33333333;
    o.uv = uv;
    o.vL = uv - texelSize * offset;
    o.vR = uv + texelSize * offset;
    return o;
}
)HLSL";

inline constexpr const char* CommonHeader = R"HLSL(
cbuffer SimParams : register(b0) {
    float2 texelSize;
    float2 extraVec2; // point.xy for splat, etc.
    float4 color4;    // rgb + alpha
    float4 params0;   // x: dt / value / threshold, y: dissipation / radius / intensity, z: aspectRatio / curl / weight
    float4 params1;   // xyz: bloom curve
};

struct PSIn {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
    float2 vL  : TEXCOORD1;
    float2 vR  : TEXCOORD2;
    float2 vT  : TEXCOORD3;
    float2 vB  : TEXCOORD4;
};

SamplerState LinearClamp  : register(s0);
SamplerState PointClamp   : register(s1);
Texture2D Tex0 : register(t0);
Texture2D Tex1 : register(t1);
Texture2D Tex2 : register(t2);
)HLSL";

inline constexpr const char* BlurPS = R"HLSL(
struct BlurPSIn {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
    float2 vL  : TEXCOORD1;
    float2 vR  : TEXCOORD2;
};
SamplerState LinearClamp : register(s0);
Texture2D Tex0 : register(t0);

float4 main(BlurPSIn i) : SV_Target {
    float4 sum = Tex0.Sample(LinearClamp, i.uv) * 0.29411764;
    sum += Tex0.Sample(LinearClamp, i.vL) * 0.35294117;
    sum += Tex0.Sample(LinearClamp, i.vR) * 0.35294117;
    return sum;
}
)HLSL";

inline constexpr const char* CopyPS = R"HLSL(
float4 main(PSIn i) : SV_Target {
    return Tex0.Sample(LinearClamp, i.uv);
}
)HLSL";

inline constexpr const char* ClearPS = R"HLSL(
float4 main(PSIn i) : SV_Target {
    return params0.x * Tex0.Sample(PointClamp, i.uv);
}
)HLSL";

inline constexpr const char* ColorPS = R"HLSL(
float4 main(PSIn i) : SV_Target {
    return color4;
}
)HLSL";

inline constexpr const char* SplatPS = R"HLSL(
float4 main(PSIn i) : SV_Target {
    float2 p = i.uv - extraVec2;
    p.x *= params0.z; // aspectRatio
    float3 splat = exp(-dot(p, p) / params0.y) * color4.rgb;
    float3 base = Tex0.Sample(LinearClamp, i.uv).rgb;
    return float4(base + splat, 1.0);
}
)HLSL";

inline constexpr const char* AdvectionPS = R"HLSL(
float4 main(PSIn i) : SV_Target {
    float2 coord = i.uv - params0.x * Tex0.Sample(LinearClamp, i.uv).xy * texelSize;
    float4 result = Tex1.Sample(LinearClamp, coord);
    float decay = 1.0 + params0.y * params0.x;
    return result / decay;
}
)HLSL";

inline constexpr const char* DivergencePS = R"HLSL(
float4 main(PSIn i) : SV_Target {
    float L = Tex0.Sample(PointClamp, i.vL).x;
    float R = Tex0.Sample(PointClamp, i.vR).x;
    float T = Tex0.Sample(PointClamp, i.vT).y;
    float B = Tex0.Sample(PointClamp, i.vB).y;

    float2 C = Tex0.Sample(PointClamp, i.uv).xy;
    if (i.vL.x < 0.0) L = -C.x;
    if (i.vR.x > 1.0) R = -C.x;
    if (i.vT.y > 1.0) T = -C.y;
    if (i.vB.y < 0.0) B = -C.y;

    float div = 0.5 * (R - L + T - B);
    return float4(div, 0.0, 0.0, 1.0);
}
)HLSL";

inline constexpr const char* CurlPS = R"HLSL(
float4 main(PSIn i) : SV_Target {
    float L = Tex0.Sample(PointClamp, i.vL).y;
    float R = Tex0.Sample(PointClamp, i.vR).y;
    float T = Tex0.Sample(PointClamp, i.vT).x;
    float B = Tex0.Sample(PointClamp, i.vB).x;
    float vorticity = R - L - T + B;
    return float4(0.5 * vorticity, 0.0, 0.0, 1.0);
}
)HLSL";

inline constexpr const char* VorticityPS = R"HLSL(
float4 main(PSIn i) : SV_Target {
    float L = Tex1.Sample(PointClamp, i.vL).x;
    float R = Tex1.Sample(PointClamp, i.vR).x;
    float T = Tex1.Sample(PointClamp, i.vT).x;
    float B = Tex1.Sample(PointClamp, i.vB).x;
    float C = Tex1.Sample(PointClamp, i.uv).x;

    float2 force = 0.5 * float2(abs(T) - abs(B), abs(R) - abs(L));
    force /= length(force) + 0.0001;
    force *= params0.z * C; // curl * C
    force.y *= -1.0;

    float2 velocity = Tex0.Sample(PointClamp, i.uv).xy;
    velocity += force * params0.x; // dt
    velocity = clamp(velocity, -1000.0, 1000.0);
    return float4(velocity, 0.0, 1.0);
}
)HLSL";

inline constexpr const char* PressurePS = R"HLSL(
float4 main(PSIn i) : SV_Target {
    float L = Tex1.Sample(PointClamp, i.vL).x;
    float R = Tex1.Sample(PointClamp, i.vR).x;
    float T = Tex1.Sample(PointClamp, i.vT).x;
    float B = Tex1.Sample(PointClamp, i.vB).x;
    float divergence = Tex0.Sample(PointClamp, i.uv).x;
    float pressure = (L + R + B + T - divergence) * 0.25;
    return float4(pressure, 0.0, 0.0, 1.0);
}
)HLSL";

inline constexpr const char* GradientSubtractPS = R"HLSL(
float4 main(PSIn i) : SV_Target {
    float L = Tex0.Sample(PointClamp, i.vL).x;
    float R = Tex0.Sample(PointClamp, i.vR).x;
    float T = Tex0.Sample(PointClamp, i.vT).x;
    float B = Tex0.Sample(PointClamp, i.vB).x;
    float2 velocity = Tex1.Sample(PointClamp, i.uv).xy;
    velocity -= float2(R - L, T - B);
    return float4(velocity, 0.0, 1.0);
}
)HLSL";

inline constexpr const char* BloomPrefilterPS = R"HLSL(
float4 main(PSIn i) : SV_Target {
    float3 c = Tex0.Sample(LinearClamp, i.uv).rgb;
    float br = max(c.r, max(c.g, c.b));
    float rq = clamp(br - params1.x, 0.0, params1.y);
    rq = params1.z * rq * rq;
    c *= max(rq, br - params0.x) / max(br, 0.0001);
    return float4(c, 0.0);
}
)HLSL";

inline constexpr const char* BloomBlurPS = R"HLSL(
float4 main(PSIn i) : SV_Target {
    float4 sum = 0.0;
    sum += Tex0.Sample(LinearClamp, i.vL);
    sum += Tex0.Sample(LinearClamp, i.vR);
    sum += Tex0.Sample(LinearClamp, i.vT);
    sum += Tex0.Sample(LinearClamp, i.vB);
    return sum * 0.25;
}
)HLSL";

inline constexpr const char* BloomFinalPS = R"HLSL(
float4 main(PSIn i) : SV_Target {
    float4 sum = 0.0;
    sum += Tex0.Sample(LinearClamp, i.vL);
    sum += Tex0.Sample(LinearClamp, i.vR);
    sum += Tex0.Sample(LinearClamp, i.vT);
    sum += Tex0.Sample(LinearClamp, i.vB);
    return (sum * 0.25) * params0.y; // intensity
}
)HLSL";

inline constexpr const char* SunraysMaskPS = R"HLSL(
float4 main(PSIn i) : SV_Target {
    float4 c = Tex0.Sample(LinearClamp, i.uv);
    float br = max(c.r, max(c.g, c.b));
    c.a = 1.0 - min(max(br * 20.0, 0.0), 0.8);
    return c;
}
)HLSL";

inline constexpr const char* SunraysPS = R"HLSL(
#define ITERATIONS 16
float4 main(PSIn i) : SV_Target {
    float Density = 0.3;
    float Decay = 0.95;
    float Exposure = 0.7;

    float2 coord = i.uv;
    float2 dir = i.uv - 0.5;
    dir *= 1.0 / float(ITERATIONS) * Density;
    float illuminationDecay = 1.0;

    float color = Tex0.Sample(LinearClamp, i.uv).a;
    [unroll]
    for (int k = 0; k < ITERATIONS; k++) {
        coord -= dir;
        float col = Tex0.Sample(LinearClamp, coord).a;
        color += col * illuminationDecay * params0.z; // weight
        illuminationDecay *= Decay;
    }
    return float4(color * Exposure, 0.0, 0.0, 1.0);
}
)HLSL";

inline constexpr const char* DisplayPS = R"HLSL(
float3 linearToGamma(float3 color) {
    color = max(color, float3(0.0, 0.0, 0.0));
    return max(1.055 * pow(color, float3(0.416666667, 0.416666667, 0.416666667)) - 0.055, float3(0.0, 0.0, 0.0));
}

float4 main(PSIn i) : SV_Target {
    float3 c = Tex0.Sample(LinearClamp, i.uv).rgb;

#ifdef SHADING
    float3 lc = Tex0.Sample(LinearClamp, i.vL).rgb;
    float3 rc = Tex0.Sample(LinearClamp, i.vR).rgb;
    float3 tc = Tex0.Sample(LinearClamp, i.vT).rgb;
    float3 bc = Tex0.Sample(LinearClamp, i.vB).rgb;

    float dx = length(rc) - length(lc);
    float dy = length(tc) - length(bc);

    float3 n = normalize(float3(dx, dy, length(texelSize)));
    float3 l = float3(0.0, 0.0, 1.0);
    float diffuse = clamp(dot(n, l) + 0.7, 0.7, 1.0);
    c *= diffuse;
#endif

#ifdef BLOOM
    float3 bloom = Tex1.Sample(LinearClamp, i.uv).rgb;
#endif

#ifdef SUNRAYS
    float sunrays = Tex2.Sample(LinearClamp, i.uv).r;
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
    return float4(c, a);
}
)HLSL";

} // namespace FluidHLSL
