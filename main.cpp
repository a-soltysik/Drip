#include <chrono>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <panda/Engine.hpp>
#include <panda/Error.hpp>
#include <panda/rendering/FrameResult.hpp>
#include <panda/rendering/RenderView.hpp>
#include <panda/submission/CompletionPoint.hpp>
#include <panda/window/Window.hpp>
#include <utility>

namespace
{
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

        auto engineResult = panda::Engine::createWithSurface(window, {.applicationName = "Drip Panda Probe"});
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
        const auto loopResult =
            window.runLoop([&](panda::window::Window::FrameInfo) -> panda::Result<panda::window::Window::LoopAction> {
                auto scope = renderer.beginFrame();
                if (!scope)
                {
                    return fail("Begin frame", scope.error());
                }

                const auto frame = scope->render(panda::rendering::RenderView {});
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
                        return failMessage("Validate frame completion",
                                           "presented frame has an invalid completion point");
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
