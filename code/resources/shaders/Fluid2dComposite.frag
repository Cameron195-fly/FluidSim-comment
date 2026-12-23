#version 330 core

uniform sampler2D field;
uniform sampler2D background;
uniform float texelSize;

in vec2 uv;
out vec4 FragColor;

// 密度等值面 + 密度梯度法线 + 背景折射 + 菲涅尔/环境反射 + 高光。
void main()
{
    float f = texture(field, uv).r;
    float fL = texture(field, uv - vec2(texelSize, 0.0)).r;
    float fR = texture(field, uv + vec2(texelSize, 0.0)).r;
    float fB = texture(field, uv - vec2(0.0, texelSize)).r;
    float fT = texture(field, uv + vec2(0.0, texelSize)).r;

    vec3 bg = texture(background, uv).rgb;
    float alpha = smoothstep(0.20, 0.62, f);
    if (alpha < 0.001)
    {
        FragColor = vec4(bg, 1.0);
        return;
    }

    // 由密度场梯度估计水面法线（屏幕空间）
    vec2 grad = vec2(fR - fL, fT - fB);
    vec3 normal = normalize(vec3(-grad.x * 3.2, -grad.y * 3.2, 0.32));

    // 背景折射：水面法线扰动背景采样
    vec2 refractUV = uv + normal.xy * 0.014;
    vec3 refracted = texture(background, refractUV).rgb;

    // 水体颜色：厚处深蓝、薄处亮蓝
    vec3 deepColor = vec3(0.015, 0.20, 0.56);
    vec3 shallowColor = vec3(0.12, 0.58, 0.90);
    vec3 waterColor = mix(deepColor, shallowColor, clamp((f - 0.30) * 0.35, 0.0, 1.0));

    float fresnel = pow(1.0 - clamp(normal.z, 0.0, 1.0), 3.0);
    vec3 color = mix(refracted, waterColor, alpha);

    // 天空渐变环境反射
    vec3 viewDir = vec3(0.0, 0.0, 1.0);
    vec3 refl = reflect(-viewDir, normal);
    float sky = clamp(refl.y * 0.5 + 0.5, 0.0, 1.0);
    vec3 envColor = mix(vec3(0.025, 0.09, 0.19), vec3(0.60, 0.80, 0.96), sky);
    color = mix(color, envColor, fresnel * 0.42);

    // 光照：漫反射 + 窄高光
    vec3 lightDir = normalize(vec3(-0.45, 0.65, 0.80));
    float diffuse = max(dot(normal, lightDir), 0.0);
    float specular = pow(max(dot(reflect(-lightDir, normal), viewDir), 0.0), 48.0);
    color += vec3(0.90, 0.98, 1.0) * specular * 0.32 * alpha;
    color *= (0.80 + 0.28 * diffuse);

    FragColor = vec4(color, 1.0);
}
