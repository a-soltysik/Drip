#pragma once

#include <cstddef>
#include <glm/ext/vector_float4.hpp>

struct alignas(16) Particle
{
    glm::vec4 positionRadius;
    glm::vec4 color;
};

inline constexpr auto particleCount = std::size_t {512};

static_assert(offsetof(Particle, positionRadius) == 0U);
static_assert(offsetof(Particle, color) == 16U);
static_assert(sizeof(Particle) == 32U);
