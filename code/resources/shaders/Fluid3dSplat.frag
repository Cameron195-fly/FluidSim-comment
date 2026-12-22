#version 330 core

out vec4 FragColor;

// R = 屏幕空间密度；GBA = 视角空间法线 * 密度权重。
// 视空间相机朝 -z，因此球面朝向相机的法线 z 分量为正。
void main()
{
    vec2 c = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(c, c);
    if (r2 > 1.0)
        discard;

    vec3 n = normalize(vec3(c.x, -c.y, sqrt(max(0.0, 1.0 - r2))));
    float w = exp(-3.5 * r2);
    FragColor = vec4(w, n * w);
}
