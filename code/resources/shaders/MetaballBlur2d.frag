#version 330 core

uniform sampler2D field;
uniform vec2 direction;     // (1,0) 或 (0,1)

in vec2 uv;
out vec4 FragColor;

void main()
{
    vec2 texel = 1.0 / vec2(textureSize(field, 0));
    float sum = texture(field, uv).r * 0.227027;
    sum += texture(field, uv + direction * texel * 1.0).r * 0.1945946;
    sum += texture(field, uv - direction * texel * 1.0).r * 0.1945946;
    sum += texture(field, uv + direction * texel * 2.0).r * 0.1216216;
    sum += texture(field, uv - direction * texel * 2.0).r * 0.1216216;
    sum += texture(field, uv + direction * texel * 3.0).r * 0.054054;
    sum += texture(field, uv - direction * texel * 3.0).r * 0.054054;
    sum += texture(field, uv + direction * texel * 4.0).r * 0.016216;
    sum += texture(field, uv - direction * texel * 4.0).r * 0.016216;
    FragColor = vec4(sum, sum, sum, 1.0);
}
