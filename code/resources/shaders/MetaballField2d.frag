#version 330 core

out vec4 FragColor;

// 每个粒子贡献一个平滑的径向核；之后由混合和模糊叠加成密度场。
void main()
{
    vec2 d = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(d, d);
    if (r2 > 1.0)
        discard;

    float w = exp(-4.0 * r2);
    FragColor = vec4(w, 0.0, 0.0, 1.0);
}
