#version 450

struct Particle
{
    vec4 positionRadius;
    vec4 color;
};

layout(set = 2, binding = 0, std430) readonly buffer ParticleBuffer
{
    Particle particles[];
}
particleBuffer;

layout(set = 0, binding = 0) uniform FrameData
{
    mat4 viewProjection;
}
frameData;

layout(location = 0) flat out uint instanceIndex;
layout(location = 1) out vec2 ndcPosition;

const vec2 corners[6] =
    vec2[6](vec2(0.0, 0.0), vec2(1.0, 0.0), vec2(1.0, 1.0), vec2(0.0, 0.0), vec2(1.0, 1.0), vec2(0.0, 1.0));

void main()
{
    const Particle particle = particleBuffer.particles[gl_InstanceIndex];
    const vec3 center = particle.positionRadius.xyz;
    const float radius = particle.positionRadius.w;
    const vec4 centerClip = frameData.viewProjection * vec4(center, 1.0);
    vec2 minimumNdc = vec2(-1.0);
    vec2 maximumNdc = vec2(1.0);

    if (centerClip.w > (radius * 1.7320508 + 0.05))
    {
        minimumNdc = vec2(1.0);
        maximumNdc = vec2(-1.0);
        for (uint cornerIndex = 0U; cornerIndex < 8U; ++cornerIndex)
        {
            const vec3 cornerDirection = vec3(float(cornerIndex & 1U),
                                              float((cornerIndex >> 1U) & 1U),
                                              float((cornerIndex >> 2U) & 1U)) * 2.0 - 1.0;
            const vec4 cornerClip = frameData.viewProjection * vec4(center + (radius * cornerDirection), 1.0);
            const vec2 cornerNdc = cornerClip.xy / cornerClip.w;
            minimumNdc = min(minimumNdc, cornerNdc);
            maximumNdc = max(maximumNdc, cornerNdc);
        }
        const vec2 margin = ((maximumNdc - minimumNdc) * 0.02) + vec2(0.002);
        minimumNdc = max(minimumNdc - margin, vec2(-1.0));
        maximumNdc = min(maximumNdc + margin, vec2(1.0));
    }

    ndcPosition = mix(minimumNdc, maximumNdc, corners[gl_VertexIndex]);
    gl_Position = vec4(ndcPosition, 0.5, 1.0);
    instanceIndex = uint(gl_InstanceIndex);
}
