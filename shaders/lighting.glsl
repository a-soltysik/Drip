vec3 shadeSphere(vec3 baseColor, vec3 normal)
{
    const vec3 lightDirection = normalize(vec3(-0.45, 0.75, 0.50));
    const float ambient = 0.20;
    const float diffuse = max(dot(normal, lightDirection), 0.0);
    return baseColor * (ambient + (0.80 * diffuse));
}
