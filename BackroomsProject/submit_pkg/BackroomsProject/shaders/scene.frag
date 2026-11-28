#version 330 core
// 场景主片元着色器：
//  - 墙纸 / 地毯 / 天花板 / 荧光灯 全部由算法程序化生成，无任何贴图文件
//  - 多光源按距离衰减，带轻微荧光灯闪烁
//  - 指数平方雾
#define MAX_LIGHTS 24

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vUV;
flat in int vType;

out vec4 FragColor;

uniform vec3 uLightPos[MAX_LIGHTS];
uniform vec3 uLightColor[MAX_LIGHTS];
uniform int  uLightCount;
uniform vec3 uCamPos;
uniform float uTime;
uniform vec3 uFogColor;
uniform float uFogDensity;

// ---------- 程序化噪声 ----------
float hash21(vec2 p)
{
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}
float noise(vec2 p)
{
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = hash21(i);
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}
float fbm(vec2 p)
{
    float v = 0.0, a = 0.5;
    for (int i = 0; i < 4; ++i) { v += a * noise(p); p *= 2.03; a *= 0.5; }
    return v;
}

void main()
{
    vec3 N = normalize(vNormal);
    vec3 albedo;

    if (vType == 0) {
        // 泛黄墙纸：细密竖条纹 + 噪点 + 潮湿污渍
        float n = fbm(vUV * 1.6);
        float stripe = 0.5 + 0.5 * sin(vUV.x * 11.0 + sin(vUV.y * 2.0) * 0.35);
        albedo = mix(vec3(0.40, 0.35, 0.17), vec3(0.55, 0.48, 0.24), n);
        albedo *= 0.88 + 0.12 * stripe;
        float stain = smoothstep(0.55, 0.78, fbm(vUV * 0.55 + 7.3));
        albedo = mix(albedo, vec3(0.20, 0.16, 0.08), stain * 0.55);
        float damp = smoothstep(0.62, 0.88, fbm(vUV * 0.24 + 31.0));
        albedo = mix(albedo, vec3(0.15, 0.14, 0.07), damp * 0.30);
    } else if (vType == 1) {
        // 棕色地毯：高频绒毛噪点 + 接缝网格
        float n = fbm(vUV * 7.0);
        float fine = hash21(floor(vUV * 90.0));
        albedo = mix(vec3(0.26, 0.17, 0.10), vec3(0.36, 0.25, 0.15), n);
        albedo *= 0.90 + 0.10 * fine;
        vec2 g = abs(fract(vUV * 0.5) - 0.5);
        float seam = smoothstep(0.47, 0.5, max(g.x, g.y));
        albedo *= 1.0 - 0.22 * seam;
    } else if (vType == 2) {
        // 吊顶天花板：方格接缝 + 水渍
        vec2 g = abs(fract(vUV * 0.5) - 0.5);
        float line = smoothstep(0.45, 0.5, max(g.x, g.y));
        float n = fbm(vUV * 0.8 + 3.0);
        albedo = mix(vec3(0.42, 0.43, 0.40), vec3(0.51, 0.51, 0.47), n);
        albedo *= 1.0 - 0.38 * line;
        float water = smoothstep(0.58, 0.80, fbm(vUV * 0.35 + 19.0));
        albedo = mix(albedo, vec3(0.22, 0.23, 0.20), water * 0.45);
    } else {
        // 荧光灯：自发光，轻微闪烁（幅度很小，绝无突然强闪）
        float flick = 0.94 + 0.06 * sin(uTime * 8.0 + vWorldPos.x * 2.0) * sin(uTime * 3.1 + vWorldPos.z);
        vec3 lamp = vec3(1.0, 0.96, 0.82) * flick;
        float d = length(uCamPos - vWorldPos);
        float fog = 1.0 - exp(-pow(d * uFogDensity, 2.0));
        FragColor = vec4(mix(lamp, uFogColor, clamp(fog, 0.0, 0.85)), 1.0);
        return;
    }

    // ---------- 多光源光照 ----------
    vec3 lightSum = vec3(0.0);
    for (int i = 0; i < MAX_LIGHTS; ++i) {
        if (i >= uLightCount) break;
        vec3 L = uLightPos[i] - vWorldPos;
        float dist = length(L);
        vec3 dir = L / max(dist, 0.0001);
        float diff = max(dot(N, dir), 0.0);
        float atten = 1.0 / (1.0 + 0.10 * dist + 0.030 * dist * dist);
        float flick = 0.92 + 0.08 * sin(uTime * 7.0 + float(i) * 2.1);
        lightSum += uLightColor[i] * diff * atten * flick;
    }
    vec3 color = albedo * (lightSum + vec3(0.055, 0.052, 0.040));

    // ---------- 指数平方雾 ----------
    float dist = length(uCamPos - vWorldPos);
    float fog = 1.0 - exp(-pow(dist * uFogDensity, 2.0));
    color = mix(color, uFogColor, clamp(fog, 0.0, 1.0));

    FragColor = vec4(color, 1.0);
}
