#pragma once

// Live-synced from FluidGL C++ Studio parameters

struct ColorRGB {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
};

struct FluidConfig {
    int simResolution = 128;
    int dyeResolution = 1024;
    float densityDissipation = 1.00f;
    float velocityDissipation = 0.20f;
    float pressure = 0.80f;
    int pressureIterations = 20;
    float curl = 30.0f;
    float splatRadius = 0.250f;
    float splatForce = 6000.0f;

    bool shading = true;
    bool colorful = true;
    float colorUpdateSpeed = 10.0f;
    bool paused = false;
    ColorRGB backColor = {0.000f, 0.000f, 0.000f};

    bool bloom = true;
    int bloomIterations = 8;
    int bloomResolution = 256;
    float bloomIntensity = 0.80f;
    float bloomThreshold = 0.60f;
    float bloomSoftKnee = 0.70f;

    bool sunrays = true;
    int sunraysResolution = 196;
    float sunraysWeight = 1.00f;
};
