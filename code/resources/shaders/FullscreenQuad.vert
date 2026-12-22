#version 330 core

out vec2 uv;

// 用 gl_VertexID 生成一个覆盖屏幕的大三角形，不需要顶点缓冲。
void main()
{
    vec2 pos = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    uv = pos;
    gl_Position = vec4(pos * 2.0 - 1.0, 0.0, 1.0);
}
