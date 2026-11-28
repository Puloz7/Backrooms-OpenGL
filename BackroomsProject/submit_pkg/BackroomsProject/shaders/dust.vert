#version 330 core
// 尘埃粒子顶点着色器：缓慢漂浮，随距离缩小、淡出
layout(location = 0) in vec3 aPos;
uniform mat4 uView;
uniform mat4 uProjection;
uniform float uTime;
out float vAlpha;
void main()
{
    vec3 p = aPos;
    p.y += sin(uTime * 0.40 + aPos.x * 1.7 + aPos.z * 1.3) * 0.12;
    p.x += cos(uTime * 0.23 + aPos.z * 0.8) * 0.08;
    vec4 vp = uView * vec4(p, 1.0);
    float d = length(vp.xyz);
    gl_PointSize = clamp(30.0 / max(d, 0.5), 1.0, 6.0);
    vAlpha = clamp(1.0 - d / 15.0, 0.0, 1.0) * 0.35;
    gl_Position = uProjection * vp;
}
