#version 330 core

uniform sampler2D fluid;
uniform sampler2D background;
uniform float texelSize;

in vec2 uv;
out vec4 FragColor;

// 屏幕空间密度场 → 水体等值面；用密度梯度构造法线，背景折射 + 菲涅尔/高光。
void main()
{
    float d = texture(fluid, uv).r;
    float dL = texture(fluid, uv - vec2(texelSize, 0.0)).r;
    float dR = texture(fluid, uv + vec2(texelSize, 0.0)).r;
    float dB = texture(fluid, uv - vec2(0.0, texelSize)).r;
    float dT = texture(fluid, uv + vec2(0.0, texelSize)).r;

    vec3 bg = texture(background, uv).rgb;
    float alpha = smoothstep(0.20, 0.62, d);
    if (alpha < 0.001)
    {
        FragColor = vec4(bg, 1.0);
        return;
    }

    vec2 grad = vec2(dR - dL, dT - dB);
    vec3 n = normalize(vec3(-grad.x * 3.2, -grad.y * 3.2, 0.32));

    // 背景折射
    vec2 refractUV = uv + n.xy * 0.014;
    vec3 refracted = texture(background, refractUV).rgb;

    vec3 deepColor = vec3(0.015, 0.20, 0.56);
    vec3 shallowColor = vec3(0.12, 0.58, 0.90);
    vec3 waterColor = mix(deepColor, shallowColor, clamp((d - 0.3) * 0.35, 0.0, 1.0));

    float fresnel = pow(1.0 - clamp(n.z, 0.0, 1.0), 3.0);
    vec3 col = mix(refracted, waterColor, alpha);

    // 用简单天空渐变模拟环境反射，比纯色高光更像真实水面
    vec3 viewDir = vec3(0.0, 0.0, 1.0);
    vec3 refl = reflect(-viewDir, n);
    float sky = clamp(refl.y * 0.5 + 0.5, 0.0, 1.0);
    vec3 envColor = mix(vec3(0.025, 0.09, 0.19), vec3(0.60, 0.80, 0.96), sky);
    col = mix(col, envColor, fresnel * 0.42);

    vec3 lightDir = normalize(vec3(-0.45, 0.65, 0.80));
    float diffuse = max(dot(n, lightDir), 0.0);
    float specular = pow(max(dot(reflect(-lightDir, n), vec3(0.0, 0.0, 1.0)), 0.0), 48.0);
    col += vec3(0.90, 0.98, 1.0) * specular * 0.32 * alpha;
    col *= (0.80 + 0.28 * diffuse);

    FragColor = vec4(col, 1.0);
}
