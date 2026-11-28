#version 330 core
// 小地图片元着色器（纯色）
in vec3 vColor;
out vec4 FragColor;
void main()
{
    FragColor = vec4(vColor, 1.0);
}
