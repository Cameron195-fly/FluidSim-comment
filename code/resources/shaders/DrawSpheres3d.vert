#version 450

layout(location = 0) in vec3 position;
layout(location = 1) in float density;

uniform mat4 view;
uniform mat4 projection;
uniform float scale;
uniform float pointSize;

out vec3 vColor;

// 密度映射到“水体蓝”：低密度偏深蓝，高密度偏青蓝。
vec3 WaterColor(float d)
{
    float t = clamp((d - 700.0) / 900.0, 0.0, 1.0);
    return mix(vec3(0.035, 0.24, 0.66), vec3(0.28, 0.72, 0.96), t);
}

void main()
{
    gl_PointSize = pointSize;
    gl_Position = projection * view * vec4(position / scale, 1.0);
    vColor = WaterColor(density);
}
