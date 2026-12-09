#version 460
// [KHG] Final-pass FXAA (luma edge + directional blend) at native resolution.
// Deliberately mild defaults: it smooths geometry aliasing without heavily
// softening the HUD/font atlas. Quality is chosen by FXAAQuality (0/1/2) via
// the subpixel/edge-threshold push constants.
layout(push_constant) uniform FXAAPushConstants
{
    vec2  TexelSize;
    float Subpix;
    float EdgeThreshold;
};

layout(binding = 0) uniform sampler2D texSampler;
layout(location = 0) in vec2 texCoord;
layout(location = 0) out vec4 outColor;

float luma(vec3 c)
{
    return dot(c, vec3(0.299, 0.587, 0.114));
}

vec3 fetch(vec2 offset)
{
    return texture(texSampler, texCoord + offset * TexelSize).rgb;
}

void main()
{
    vec3 rgbM  = fetch(vec2(0.0, 0.0));
    float lM   = luma(rgbM);
    float lNW  = luma(fetch(vec2(-1.0, -1.0)));
    float lN   = luma(fetch(vec2( 0.0, -1.0)));
    float lNE  = luma(fetch(vec2( 1.0, -1.0)));
    float lW   = luma(fetch(vec2(-1.0,  0.0)));
    float lE   = luma(fetch(vec2( 1.0,  0.0)));
    float lSW  = luma(fetch(vec2(-1.0,  1.0)));
    float lS   = luma(fetch(vec2( 0.0,  1.0)));
    float lSE  = luma(fetch(vec2( 1.0,  1.0)));

    float lMin = min(lM, min(min(lNW, lN), min(min(lNE, lW), min(min(lE, lSW), min(lS, lSE)))));
    float lMax = max(lM, max(max(lNW, lN), max(max(lNE, lW), max(max(lE, lSW), max(lS, lSE)))));
    float contrast = lMax - lMin;

    // Low-contrast pixels are left untouched: this is what protects text and UI.
    if (contrast < max(EdgeThreshold, lMax * 0.125))
    {
        outColor = vec4(rgbM, 1.0);
        return;
    }

    float gradH = abs(lN + lS - 2.0 * lM);
    float gradV = abs(lE + lW - 2.0 * lM);
    vec2 dir = (gradH > gradV) ? vec2(0.0, 1.0) : vec2(1.0, 0.0);

    vec3 rgbA = 0.5 * (fetch( dir) + fetch(-dir));
    vec3 rgbB = 0.25 * (fetch( 2.0 * dir) + fetch(-2.0 * dir)) + 0.5 * rgbA;

    float lB = luma(rgbB);
    vec3 result = (lB < lMin || lB > lMax) ? rgbA : rgbB;

    // Subpixel term keeps a little of the original edge for readability.
    result = mix(result, rgbM, clamp(Subpix * 0.5, 0.0, 0.5));
    outColor = vec4(result, 1.0);
}
