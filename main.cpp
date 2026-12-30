#include <imgui.h>

#include <array>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <drip/probe/ShaderResources.hpp>
#include <exception>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/ext/vector_float4.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <iostream>
#include <panda/Engine.hpp>
#include <panda/Error.hpp>
#include <panda/math/Transform.hpp>
#include <panda/rendering/Camera.hpp>
#include <panda/rendering/FrameResult.hpp>
#include <panda/rendering/GraphicsProgram.hpp>
#include <panda/rendering/RenderView.hpp>
#include <panda/rendering/ShaderResources.hpp>
#include <panda/resources/Buffer.hpp>
#include <panda/resources/BufferRange.hpp>
#include <panda/submission/CompletionPoint.hpp>
#include <panda/submission/UploadBatch.hpp>
#include <panda/tools/camera/Navigation.hpp>
#include <panda/window/Window.hpp>
#include <span>
#include <utility>
#include <vector>

namespace
{
struct alignas(16) Particle
{
    glm::vec4 positionRadius;
    glm::vec4 color;
};

struct alignas(16) CameraParameters
{
    glm::mat4 viewProjection;
    glm::mat4 inverseViewProjection;
    glm::vec4 cameraPosition;
};

static_assert(offsetof(Particle, positionRadius) == 0U);
static_assert(offsetof(Particle, color) == 16U);
static_assert(sizeof(Particle) == 32U);
static_assert(offsetof(CameraParameters, viewProjection) == 0U);
static_assert(offsetof(CameraParameters, inverseViewProjection) == 64U);
static_assert(offsetof(CameraParameters, cameraPosition) == 128U);
static_assert(sizeof(CameraParameters) == 144U);

auto createParticles() -> std::array<Particle, 512>
{
    auto particles = std::array<Particle, 512> {};
    for (auto z = std::uint32_t {}; z < 8U; ++z)
    {
        for (auto y = std::uint32_t {}; y < 8U; ++y)
        {
            for (auto x = std::uint32_t {}; x < 8U; ++x)
            {
                const auto index = static_cast<std::size_t>(x + (8U * y) + (64U * z));
                particles[index] = {
                    .positionRadius = {0.30F * (static_cast<float>(x) - 3.5F),
                                       0.30F * (static_cast<float>(y) - 3.5F),
                                       0.30F * (static_cast<float>(z) - 3.5F),
                                       0.10F},
                    .color = {0.2F + (0.8F * static_cast<float>(x) / 7.0F),
                                       0.2F + (0.8F * static_cast<float>(y) / 7.0F),
                                       0.2F + (0.8F * static_cast<float>(z) / 7.0F),
                                       1.0F }
                };
            }
        }
    }
    assert(particles[7].positionRadius.x == 0.30F * (7.0F - 3.5F));
    assert(particles[56].positionRadius.y == 0.30F * (7.0F - 3.5F));
    assert(particles[448].positionRadius.z == 0.30F * (7.0F - 3.5F));
    assert(particles[7].color.x == 0.2F + (0.8F * 7.0F / 7.0F));
    assert(particles[56].color.y == 0.2F + (0.8F * 7.0F / 7.0F));
    assert(particles[448].color.z == 0.2F + (0.8F * 7.0F / 7.0F));
    assert(particles.back().color.w == 1.0F);
    return particles;
}

void reportError(const char* operation, const panda::Error& error)
{
    std::cerr << operation << ": " << error.message << '\n';
    if (error.native)
    {
        std::cerr << error.native->api << " error code " << error.native->code << '\n';
    }
}
}

auto main() -> int
{
    try
    {
        auto windowResult = panda::window::Window::create({1280, 720}, "Drip Panda Probe");
        if (!windowResult)
        {
            reportError("Create window", windowResult.error());
            return EXIT_FAILURE;
        }
        auto window = std::move(*windowResult);

        auto engineResult =
            panda::Engine::createWithSurface(window, {.applicationName = "Drip Panda Probe", .enableImGui = true});
        if (!engineResult)
        {
            reportError("Create engine", engineResult.error());
            return EXIT_FAILURE;
        }
        auto engine = std::move(*engineResult);
        if (!engine.getFeatures().windowRenderingEnabled)
        {
            std::cerr << "Create engine: window rendering is not enabled\n";
            return EXIT_FAILURE;
        }
        if (!engine.getFeatures().imguiEnabled)
        {
            std::cerr << "Create engine: ImGui is not enabled\n";
            return EXIT_FAILURE;
        }

        const auto vertexShader = drip::probe::findShader("particles.vert");
        const auto fragmentShader = drip::probe::findShader("particles.frag");
        if (!vertexShader || !fragmentShader)
        {
            std::cerr << "Find shaders: embedded particle shader is missing\n";
            return EXIT_FAILURE;
        }
        auto programResult = engine.getResourceManager().createGraphicsProgram({
            .vertex = {.words = vertexShader->words,   .label = vertexShader->key  },
            .fragment = {.words = fragmentShader->words, .label = fragmentShader->key},
            .vertexInput = panda::rendering::ShaderVertexInput::Procedural,
            .shadow = panda::rendering::ShaderShadowMode::None
        });
        if (!programResult)
        {
            reportError("Create particle program", programResult.error());
            return EXIT_FAILURE;
        }
        auto program = std::move(*programResult);

        const auto particles = createParticles();
        const auto particleCount = static_cast<std::uint32_t>(particles.size());
        auto bufferResult = engine.getResourceManager().createBuffer(
            {.sizeBytes = sizeof(particles),
             .usage = panda::resources::BufferUsage::Storage | panda::resources::BufferUsage::TransferDestination});
        if (!bufferResult)
        {
            reportError("Create particle buffer", bufferResult.error());
            return EXIT_FAILURE;
        }
        auto particleBuffer = std::move(*bufferResult);
        auto upload = engine.getSubmissionManager().createUploadBatch();
        const auto writeResult = upload.write(particleBuffer, 0, std::as_bytes(std::span {particles}));
        if (!writeResult)
        {
            reportError("Upload particle buffer", writeResult.error());
            return EXIT_FAILURE;
        }
        const auto uploadResult = upload.submit();
        if (!uploadResult)
        {
            reportError("Submit particle upload", uploadResult.error());
            return EXIT_FAILURE;
        }

        auto pose = panda::math::Transform {};
        pose.position = {0.0F, 0.0F, 4.0F};
        auto firstFramePresented = false;
        auto failed = false;
        const auto fail = [&](const char* operation, const panda::Error& error) {
            reportError(operation, error);
            failed = true;
            return panda::window::Window::LoopAction::Stop;
        };
        const auto failMessage = [&](const char* operation, const char* message) {
            std::cerr << operation << ": " << message << '\n';
            failed = true;
            return panda::window::Window::LoopAction::Stop;
        };

        const auto& renderer = engine.getWindowRenderer();
        const auto loopResult = window.runLoop([&](panda::window::Window::FrameInfo frameInfo)
                                                   -> panda::Result<panda::window::Window::LoopAction> {
            if (frameInfo.framebufferExtent.x == 0U || frameInfo.framebufferExtent.y == 0U)
            {
                return panda::window::Window::LoopAction::WaitForEvents;
            }

            auto scope = renderer.beginFrame();
            if (!scope)
            {
                return fail("Begin frame", scope.error());
            }

            ImGui::SetCurrentContext(&scope->getImGuiContext());
            if (ImGui::Begin("Statistics"))
            {
                ImGui::Text("Particles: %u", particleCount);
                ImGui::Text("FPS: %.1f", static_cast<double>(ImGui::GetIO().Framerate));
            }
            ImGui::End();

            const auto nextPose = panda::tools::camera::navigate(pose,
                                                                 panda::tools::camera::NavigationBindings {},
                                                                 frameInfo.deltaSeconds);
            if (!nextPose)
            {
                return fail("Navigate camera", nextPose.error());
            }
            pose = *nextPose;

            const auto forward = pose.rotation * glm::vec3 {0.0F, 0.0F, -1.0F};
            const auto up = pose.rotation * glm::vec3 {0.0F, 1.0F, 0.0F};
            const auto aspectRatio =
                static_cast<float>(frameInfo.framebufferExtent.x) / static_cast<float>(frameInfo.framebufferExtent.y);
            auto cameraResult = panda::rendering::createRenderCamera({.position = pose.position,
                                                                      .target = pose.position + forward,
                                                                      .up = up,
                                                                      .aspectRatio = aspectRatio,
                                                                      .lens = panda::rendering::PerspectiveLens {}});
            if (!cameraResult)
            {
                return fail("Create camera", cameraResult.error());
            }
            const auto camera = *cameraResult;
            const auto cameraParameters = CameraParameters {
                .viewProjection = camera.viewProjection,
                .inverseViewProjection = glm::inverse(camera.viewProjection),
                .cameraPosition = glm::vec4 {camera.position, 1.0F}
            };
            const auto cameraBytes = std::as_bytes(std::span {&cameraParameters, std::size_t {1}});
            auto view = panda::rendering::RenderView {
                .camera = camera,
                .proceduralDraws = {
                    {.shaderProgram = program,
                     .shaderResources = panda::rendering::ShaderResources {std::vector {
                         panda::rendering::ShaderResourceBinding {
                             .name = "particleBuffer",
                             .resource = panda::resources::BufferRange {.buffer = particleBuffer,
                                                                        .sizeBytes = particleBuffer.getSizeBytes()}},
                         panda::rendering::ShaderResourceBinding {
                             .name = "cameraParameters",
                             .resource =
                                 panda::rendering::ShaderUniformBlock {
                                     .bytes = std::vector(cameraBytes.begin(), cameraBytes.end())}}}},
                     .vertexCount = 6U,
                     .instanceCount = particleCount}}};

            const auto frame = scope->render(view);
            if (!frame)
            {
                return fail("Render frame", frame.error());
            }
            if (!frame->presentation)
            {
                return fail("Present frame", frame->presentation.error());
            }

            switch (*frame->presentation)
            {
            case panda::rendering::PresentationStatus::Presented:
                if (!frame->submission)
                {
                    return failMessage("Validate frame submission", "presented frame has no submission");
                }
                if (!frame->submission->completion.isValid())
                {
                    return failMessage("Validate frame completion", "presented frame has an invalid completion point");
                }
                if (!firstFramePresented)
                {
                    const auto waited = engine.getSubmissionManager().waitCompletion(frame->submission->completion,
                                                                                     std::chrono::seconds {10});
                    if (!waited)
                    {
                        return fail("Wait for first frame completion", waited.error());
                    }
                    if (*waited != panda::submission::WaitStatus::Completed)
                    {
                        return failMessage("Wait for first frame completion", "timed out after 10 seconds");
                    }
                    std::cout << "FIRST_FRAME_PRESENTED\n" << std::flush;
                    firstFramePresented = true;
                }
                return panda::window::Window::LoopAction::Continue;
            case panda::rendering::PresentationStatus::Skipped:
            case panda::rendering::PresentationStatus::Suspended:
            case panda::rendering::PresentationStatus::RecreatePending:
                return panda::window::Window::LoopAction::Continue;
            case panda::rendering::PresentationStatus::NotApplicable:
                return failMessage("Present frame", "window presentation is not applicable");
            }
            return failMessage("Present frame", "unknown presentation status");
        });
        if (!loopResult)
        {
            reportError("Run window loop", loopResult.error());
            return EXIT_FAILURE;
        }
        if (failed)
        {
            return EXIT_FAILURE;
        }
        if (!firstFramePresented)
        {
            std::cerr << "Run window loop: window closed before the first successful presentation\n";
            return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Unhandled exception: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
