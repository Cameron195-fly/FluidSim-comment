#version 330 core

uniform sampler2D field;
uniform float texelSize;

in vec2 uv;
out vec4 FragColor;

// 密度等值面 + 由密度梯度构造的法线 + Phong 高光（Stage 3 白底 metaball 版本）。
void main()
{
    float f = texture(field, uv).r;
    float fL = texture(field, uv - vec2(texelSize, 0.0)).r;
    float fR = texture(field, uv + vec2(texelSize, 0.0)).r;
    float fB = texture(field, uv - vec2(0.0, texelSize)).r;
    float fT = texture(field, uv + vec2(0.0, texelSize)).r;

    // 平滑等值面：阈值略低于体相密度，让表面圆润
    float alpha = smoothstep(0.28, 0.62, f);

    // 深度感：等值面附近偏亮，内部偏深
    float depthTone = clamp((f - 0.35) / 1.1, 0.0, 1.0);
    vec3 deepColor = vec3(0.035, 0.24, 0.62);
    vec3 shallowColor = vec3(0.22, 0.68, 0.96);
    vec3 base = mix(deepColor, shallowColor, depthTone);

    // 由密度场梯度估计表面法线（屏幕空间）
    vec2 grad = vec2(fR - fL, fT - fB);
    vec3 normal = normalize(vec3(-grad.x * 2.4, -grad.y * 2.4, 0.35));

    vec3 lightDir = normalize(vec3(-0.45, 0.65, 0.80));
    float diffuse = max(dot(normal, lightDir), 0.0);
    vec3 viewDir = vec3(0.0, 0.0, 1.0);
    float specular = pow(max(dot(reflect(-lightDir, normal), viewDir), 0.0), 48.0);

    vec3 color = base * (0.62 + 0.58 * diffuse);
    color += vec3(0.85, 0.96, 1.0) * specular * 0.32;

    // 背景用白色，避免干扰 UI；alpha 负责水体的柔边
    FragColor = vec4(mix(vec3(1.0), color, alpha), 1.0);
}
