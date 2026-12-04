// Falkana temporal auxiliary capture vertex shader.
// Sprite2D layout: float2 position, float2 UV, normalized UBYTE4 color.
struct VS_IN {
    float2 a_position : POSITION;
};

struct VS_OUT {
    float4 position : SV_Position;
    float4 currentClip : TEXCOORD0;
    float4 previousClip : TEXCOORD1;
    float viewDepth : TEXCOORD2;
    float historyValid : TEXCOORD3;
};

cbuffer vs_ub {
    float4x4 u_CurrentMVP;
    float4x4 u_PreviousMVP;
    float4x4 u_ModelView;
    float u_HistoryValid;
};

VS_OUT main(VS_IN input) {
    VS_OUT output;
    float4 localPosition = float4(input.a_position, 0.0, 1.0);
    output.currentClip = mul(u_CurrentMVP, localPosition);
    output.previousClip = mul(u_PreviousMVP, localPosition);
    float4 viewPosition = mul(u_ModelView, localPosition);
    output.viewDepth = -viewPosition.z;
    output.historyValid = u_HistoryValid;
    output.position = output.currentClip;
    return output;
}
