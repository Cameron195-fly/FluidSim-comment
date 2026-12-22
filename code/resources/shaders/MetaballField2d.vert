#version 330 core

layout(location = 0) in vec2 pointPosition;
layout(location = 1) in float density;

uniform float scale;
uniform float pointSize;

void main()
{
    gl_PointSize = pointSize;
    gl_Position = vec4(pointPosition / scale, 0.0, 1.0);
}
