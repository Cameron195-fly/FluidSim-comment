#version 330 core

in vec2 uv;
out vec4 FragColor;

// 2D 背景：深灰底色 + 细网格 + 容器边框，供水面折射采样（对应 3D 的容器线框背景）。
void main()
{
    vec3 base = vec3(0.18, 0.20, 0.23);

    vec2 coord = uv * 10.0;
    vec2 grid = abs(fract(coord - 0.5) - 0.5) / fwidth(coord);
    float line = min(grid.x, grid.y);
    float gridMask = 1.0 - min(line, 1.0);
    vec3 col = mix(base, vec3(0.34, 0.40, 0.48), gridMask * 0.45);

    // 2D 计算域边界（视口四边）用亮线标出
    vec2 edge = min(uv, 1.0 - uv);
    float frame = 1.0 - smoothstep(0.0, 0.006, min(edge.x, edge.y));
    col = mix(col, vec3(0.72, 0.78, 0.86), frame * 0.85);

    FragColor = vec4(col, 1.0);
}
