#version 450
#extension GL_GOOGLE_include_directive : require

#include "lighting.glsl"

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

layout(set = 2, binding = 1, std140) uniform CameraParameters
{
    mat4 viewProjection;
    mat4 inverseViewProjection;
    vec4 cameraPosition;
}
cameraParameters;

layout(location = 0) flat in uint instanceIndex;
layout(location = 1) in vec2 ndcPosition;
layout(location = 0) out vec4 fragmentColor;

void main()
{
    const Particle particle = particleBuffer.particles[instanceIndex];
    const vec4 farPoint = cameraParameters.inverseViewProjection * vec4(ndcPosition, 1.0, 1.0);
    const vec3 rayDirection = normalize(farPoint.xyz / farPoint.w - cameraParameters.cameraPosition.xyz);
    const vec3 originToCenter = cameraParameters.cameraPosition.xyz - particle.positionRadius.xyz;
    const float halfB = dot(originToCenter, rayDirection);
    const float constantTerm = dot(originToCenter, originToCenter) -
                               (particle.positionRadius.w * particle.positionRadius.w);
    const float discriminant = (halfB * halfB) - constantTerm;
    if (discriminant < 0.0)
    {
        discard;
    }

    const float root = sqrt(discriminant);
    const float nearDistance = -halfB - root;
    const float farDistance = -halfB + root;
    const float hitDistance = nearDistance > 0.0 ? nearDistance : farDistance;
    if (hitDistance <= 0.0)
    {
        discard;
    }

    const vec3 hitPosition = cameraParameters.cameraPosition.xyz + (rayDirection * hitDistance);
    const vec4 hitClip = cameraParameters.viewProjection * vec4(hitPosition, 1.0);
    if (hitClip.w <= 0.0 || hitClip.z < 0.0 || hitClip.z > hitClip.w)
    {
        discard;
    }

    const vec3 normal = normalize(hitPosition - particle.positionRadius.xyz);
    fragmentColor = vec4(shadeSphere(particle.color.rgb, normal), 1.0);
    gl_FragDepth = hitClip.z / hitClip.w;
}
