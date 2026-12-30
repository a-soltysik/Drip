#pragma once

#include <cuda_runtime_api.h>

#include <cstddef>
#include <cstdint>

[[nodiscard]] auto enqueueWave(cudaStream_t stream, std::byte* deviceBuffer, std::uint64_t size, float phase) noexcept
    -> std::int32_t;
