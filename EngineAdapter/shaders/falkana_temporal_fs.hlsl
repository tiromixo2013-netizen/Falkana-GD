#include "base.hlsli"

// Writes either packed screen-space motion or packed linear view depth.
// Motion: RG = uint16 X (low/high), BA = uint16 Y (low/high).
// Depth: RGB = uint24 normalized linear depth, A = validity.
struct PS_IN {
    float4 currentClip : TEXCOORD0;
    float4 previousClip : TEXCOORD1;
    float viewDepth : TEXCOORD2;
    float historyValid : TEXCOORD3;
    float2 texCoord : TEXCOORD4;
    float4 color : COLOR0;
};

Texture2D u_tex0;

cbuffer fs_ub {
    float u_OutputMode; // 0 = motion, 1 = depth
    float u_MaxAbsNdc;
    float u_NearPlane;
    float u_FarPlane;
    float u_AlphaThreshold;
};

float2 encodeUNorm16(float value, float range) {
    float normalized = saturate(value / (2.0 * range) + 0.5);
    float q = floor(normalized * 65535.0 + 0.5);
    float highByte = floor(q / 256.0);
    float lowByte = q - highByte * 256.0;
    return float2(lowByte, highByte) / 255.0;
}

float4 encodeMotion(float2 motion) {
    float2 x = encodeUNorm16(motion.x, u_MaxAbsNdc);
    float2 y = encodeUNorm16(motion.y, u_MaxAbsNdc);
    return float4(x, y);
}

float4 encodeDepth(float depth) {
    if (depth <= 0.0 || u_FarPlane <= u_NearPlane || u_NearPlane < 0.0)
        return float4(0.0, 0.0, 0.0, 0.0);

    float normalized = saturate((depth - u_NearPlane) / (u_FarPlane - u_NearPlane));
    float q = floor(normalized * 16777215.0 + 0.5);
    float r = floor(q / 65536.0);
    float remainder = q - r * 65536.0;
    float g = floor(remainder / 256.0);
    float b = remainder - g * 256.0;
    return float4(r, g, b, 255.0) / 255.0;
}

float4 main(PS_IN input) : SV_Target0 {
    float textureAlpha = u_tex0.Sample(LinearClamp, input.texCoord).a;
    if (textureAlpha * input.color.a < u_AlphaThreshold)
        discard;

    if (u_OutputMode < 0.5) {
        if (input.historyValid < 0.5 || input.currentClip.w <= 0.0 || input.previousClip.w <= 0.0)
            return float4(0.0, 0.0, 0.0, 0.0);

        float2 currentNdc = input.currentClip.xy / input.currentClip.w;
        float2 previousNdc = input.previousClip.xy / input.previousClip.w;
        return encodeMotion(currentNdc - previousNdc);
    }

    return encodeDepth(input.viewDepth);
}
