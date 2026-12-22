#version 330 core

layout(location = 0) in vec3 position;

uniform mat4 view;
uniform mat4 projection;
uniform float scale;
uniform float pointSize;

void main()
{
    gl_PointSize = pointSize;
    gl_Position = projection * view * vec4(position / scale, 1.0);
}
