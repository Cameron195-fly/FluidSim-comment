#version 450

in vec3 vColor;
out vec4 FragColor;

// 用 gl_PointCoord 构造球面法线，近似球体 impostor 的漫反射与高光。
void main()
{
    vec2 c = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(c, c);
    if (r2 > 1.0)
        discard;

    vec3 n = normalize(vec3(c.x, -c.y, sqrt(max(0.0, 1.0 - r2))));
    vec3 lightDir = normalize(vec3(-0.45, 0.60, 0.75));
    float diffuse = max(dot(n, lightDir), 0.0);
    vec3 viewDir = vec3(0.0, 0.0, 1.0);
    float specular = pow(max(dot(reflect(-lightDir, n), viewDir), 0.0), 40.0);

    vec3 color = vColor * (0.34 + 0.78 * diffuse);
    color += vec3(0.92, 0.98, 1.0) * specular * 0.42;
    FragColor = vec4(color, 1.0);
}
