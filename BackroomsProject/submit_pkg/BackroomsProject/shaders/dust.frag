#version 330 core
// 尘埃粒片元着色器：柔和圆点
out vec4 FragColor;
in float vAlpha;
void main()
{
    vec2 c = gl_PointCoord - vec2(0.5);
    float r = length(c);
    float a = smoothstep(0.5, 0.08, r) * vAlpha;
    FragColor = vec4(0.95, 0.90, 0.70, a);
}
