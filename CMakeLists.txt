cmake_minimum_required(VERSION 3.28)

project(DripPandaProbe LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DRIP_PROBE_CUDA "Enable CUDA particle motion and Vulkan interop" OFF)
if(DRIP_PROBE_CUDA)
    enable_language(CUDA)
    find_package(CUDAToolkit REQUIRED)
endif()

include(cmake/CPM.cmake)

set(_parent_cxx_flags
    "${CMAKE_CXX_FLAGS};${CMAKE_CXX_FLAGS_DEBUG};${CMAKE_CXX_FLAGS_RELEASE};${CMAKE_CXX_FLAGS_RELWITHDEBINFO};${CMAKE_CXX_FLAGS_MINSIZEREL}"
)
get_directory_property(_parent_compile_options COMPILE_OPTIONS)

set(PANDA_BUILD_ENGINE ON CACHE BOOL "" FORCE)
set(PANDA_BUILD_WINDOW ON CACHE BOOL "" FORCE)
set(PANDA_BUILD_TOOLS ON CACHE BOOL "" FORCE)
set(PANDA_BUILD_CUDA "${DRIP_PROBE_CUDA}" CACHE BOOL "" FORCE)
set(PANDA_BUILD_SCENE OFF CACHE BOOL "" FORCE)
set(PANDA_BUILD_SCENE_IO OFF CACHE BOOL "" FORCE)
set(PANDA_BUILD_IMPORT OFF CACHE BOOL "" FORCE)
set(PANDA_BUILD_PHYSICS OFF CACHE BOOL "" FORCE)
set(PANDA_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(PANDA_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(PANDA_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
set(PANDA_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(PANDA_BUILD_DOC_CHECKS OFF CACHE BOOL "" FORCE)
set(PANDA_ENABLE_CLANG_TIDY OFF CACHE BOOL "" FORCE)
set(PANDA_ENABLE_CPPCHECK OFF CACHE BOOL "" FORCE)
set(PANDA_ENABLE_CLANG_FORMAT OFF CACHE BOOL "" FORCE)

CPMAddPackage(
    NAME Panda
    GITHUB_REPOSITORY a-soltysik/Panda
    GIT_TAG 2029cdd16ebe4446b3452bcecdcd090cd24ee030
    GIT_SHALLOW FALSE
)

set(_current_cxx_flags
    "${CMAKE_CXX_FLAGS};${CMAKE_CXX_FLAGS_DEBUG};${CMAKE_CXX_FLAGS_RELEASE};${CMAKE_CXX_FLAGS_RELWITHDEBINFO};${CMAKE_CXX_FLAGS_MINSIZEREL}"
)
get_directory_property(_current_compile_options COMPILE_OPTIONS)
if(NOT "${_current_cxx_flags}" STREQUAL "${_parent_cxx_flags}" OR
   NOT "${_current_compile_options}" STREQUAL "${_parent_compile_options}")
    message(FATAL_ERROR "Panda changed the parent C++ compiler options")
endif()

add_executable(drip_panda_probe main.cpp Particle.hpp)
target_link_libraries(drip_panda_probe PRIVATE Panda::Core Panda::Tools Panda::Window)
target_compile_definitions(drip_panda_probe PRIVATE DRIP_PROBE_CUDA=$<BOOL:${DRIP_PROBE_CUDA}>)
panda_add_shaders(drip_panda_probe
    NAMESPACE drip::probe
    SOURCE_ROOT shaders
    SOURCES particles.vert particles.frag)

if(DRIP_PROBE_CUDA)
    add_library(drip_probe_cuda_kernel STATIC cuda/Wave.cu cuda/WaveCudaBoundary.hpp Particle.hpp)
    set_target_properties(drip_probe_cuda_kernel PROPERTIES
        CUDA_STANDARD 20 CUDA_STANDARD_REQUIRED ON CUDA_EXTENSIONS OFF
        CUDA_RUNTIME_LIBRARY Static)
    target_include_directories(drip_probe_cuda_kernel PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(drip_probe_cuda_kernel PRIVATE CUDA::cudart_static glm::glm)
    if(CMAKE_CUDA_COMPILER_ID STREQUAL "NVIDIA")
        target_compile_options(drip_probe_cuda_kernel PRIVATE -diag-suppress 445)
    endif()
    target_link_libraries(drip_panda_probe PRIVATE Panda::Cuda drip_probe_cuda_kernel)
endif()
