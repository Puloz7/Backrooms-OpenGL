#version 330 core
// 小地图顶点着色器（2D 俯视）
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec3 aColor;
uniform mat4 uProj;
out vec3 vColor;
void main()
{
    gl_Position = uProj * vec4(aPos, 0.0, 1.0);
    vColor = aColor;
}
