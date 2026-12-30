#include <cuda_runtime_api.h>

#include <cmath>
#include <cstddef>
#include <cstdint>

#include "Particle.hpp"
#include "WaveCudaBoundary.hpp"

namespace
{
__global__ void applyWave(Particle* particles, std::uint32_t count, float phase)
{
    const auto index = (blockIdx.x * blockDim.x) + threadIdx.x;
    if (index >= count)
    {
        return;
    }

    auto& particle = particles[index];
    const auto yIndex = (index / 8U) % 8U;
    const auto baseY = 0.30F * (static_cast<float>(yIndex) - 3.5F);
    particle.positionRadius.y = baseY + (0.20F * sinf(3.14159265358979323846F * particle.positionRadius.x - phase));
}
}

auto enqueueWave(cudaStream_t stream, std::byte* deviceBuffer, std::uint64_t size, float phase) noexcept -> std::int32_t
{
    if (deviceBuffer == nullptr || size != sizeof(Particle) * particleCount || size % sizeof(Particle) != 0U ||
        reinterpret_cast<std::uintptr_t>(deviceBuffer) % alignof(Particle) != 0U || !std::isfinite(phase))
    {
        return static_cast<std::int32_t>(cudaErrorInvalidValue);
    }

    const auto count = static_cast<std::uint32_t>(size / sizeof(Particle));
    constexpr auto threadsPerBlock = 64U;
    const auto blockCount = (count + threadsPerBlock - 1U) / threadsPerBlock;
    auto* particles = reinterpret_cast<Particle*>(deviceBuffer);
    applyWave<<<blockCount, threadsPerBlock, 0, stream>>>(particles, count, phase);
    return static_cast<std::int32_t>(cudaGetLastError());
}
