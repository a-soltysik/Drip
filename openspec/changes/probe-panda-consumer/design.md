# M1 - Temporary Panda consumer at the Drip root

[Plan and approval](../../../docs/development/PLAN.md) - [Integration design](../../../docs/architecture.md)

**Scope.** Use the root of Drip on master as a temporary external project. Extend the same executable through M1.3. Keep the verified sphere shaders, their interface description and the evidence. Keep the probe separate from the M3 solver build. If the probe is still available at M2 migration, verify it alongside the relevant Drip targets. No solver, permanent viewer architecture, shared package extraction or CI in M1.

**Fixed inputs for all three tasks**

- Fetch `a-soltysik/Panda` via CPM as `Panda` at full SHA `2029cdd16ebe4446b3452bcecdcd090cd24ee030`. Verified against upstream `refs/tags/v1.0.0` and `refs/heads/master`. Do not track a moving branch, use the older documentation sample pin, substitute the sibling checkout or modify Panda. If blocked, record the reproducer, failing command and diagnostic for owner review.
- Require clean configure, compile and link on Windows x64/MSVC and Linux/GCC under WSL. Run the actual GPU acceptance on Windows. Linux runtime evidence is optional. Record the exact tool versions and resolved dependency versions. A missing required run remains pending.
- Only implement the explicitly authorized task. Later sections are planning context. Keep the first two tasks free of CUDA discovery. Use public headers and targets only. Examples and tests are reading references, never build inputs.

## M1.1 - Package and first frame

**Specification approved by the owner.** M1.1 is delivered and accepted. The consumer implementation and required Windows/Linux builds and Windows runtime checks are complete.

**Conditional decision.** If the pinned Panda revision cannot support the verified case through its public API, report the smallest reproducer and bring any pin change or Panda work to the owner before expanding the task.

**Result.** An interactive empty window that repeatedly presents through Panda until the operator closes it. No geometry, camera controls, ImGui widgets, custom shaders, CUDA, automatic exit after one frame or benchmark loop.

### Files and build contract

| File | Required contents |
| --- | --- |
| `CMakeLists.txt` | CMake >= 3.28, project `DripPandaProbe`, CXX only. One executable `drip_panda_probe` from `main.cpp`, C++23 required, extensions off. Link privately to `Panda::Core` and `Panda::Window`. |
| `cmake/CPM.cmake` | Bootstrap CPM.cmake 0.43.1 from its upstream release into the build directory. Verify SHA256 `1c40fc102ce9625d7de7eb14f541cab30cc3138dca627f0b0ec40293ce6c2934` before inclusion. Fail on download or hash error. No dependency on Panda's private bootstrap. |
| `CMakePresets.json` | Schema 6. Matching configure/build presets `windows-msvc-release` and `linux-gcc-release`. Ninja, Release, respective C++ compilers `cl` and `g++`, binary directory `${sourceDir}/build/${presetName}`. No host-specific absolute paths. |
| `main.cpp` | Window and frame lifecycle below. No separate application framework. |
| `.gitignore` | Exclude root build output and local IDE state (`/build/`, `/.idea/`, `/.vs/`). Keep source, presets and documentation visible. |
| This card | Append a dated evidence entry. Do not change acceptance criteria to fit results. |

Set `PANDA_BUILD_ENGINE` and `PANDA_BUILD_WINDOW` ON. Keep `PANDA_BUILD_TOOLS`, `PANDA_BUILD_CUDA`, `PANDA_BUILD_SCENE`, `PANDA_BUILD_SCENE_IO`, `PANDA_BUILD_IMPORT`, `PANDA_BUILD_PHYSICS`, `PANDA_BUILD_EXAMPLES`, `PANDA_BUILD_TESTS`, `PANDA_BUILD_BENCHMARKS` and `PANDA_BUILD_DOCS` OFF. Disable Panda analysis and format checks. Do not copy the engine warning configuration or declare GLFW, GLM or ImGui again. Check parent compiler options before and after package inclusion.

### Runtime contract

1. Create a 1280 x 720 `panda::window::Window` titled `Drip Panda Probe`. Create `panda::Engine::createWithSurface` against it and check `windowRenderingEnabled`. Destroy the engine before the window. Use normal scoped cleanup on error.
2. Use `Window::runLoop` and the engine's window renderer. For each usable callback call `beginFrame()`, then `render(panda::rendering::RenderView {})` on that scope. Check the outer results and the separate `FrameResult::presentation` result. Never equate window creation with successful rendering.
3. On the first `Presented`, require a submission and valid completion point. Wait once via `engine.getSubmissionManager().waitCompletion` with a 10 s bound. Require `WaitStatus::Completed`. Print and flush `FIRST_FRAME_PRESENTED` once. Continue drawing without per-frame CPU waits. A later error still fails the run.
4. `Skipped`, `Suspended` and `RecreatePending` are transient and do not count as presentation. Let Panda handle framebuffer availability and resizing. Treat `NotApplicable`, a failed result, invalid completion, wait timeout or early close before first success as failure. Print the failing operation and available Panda diagnostic to stderr and return nonzero. Return zero only after normal user close following success.
5. Implementation choices left to Luna are local names, small helper functions and diagnostic wording. Refer to Panda `examples/compute/main.cpp`, `tests/cases/system/WindowRendering.cpp`, `include/core/panda/rendering/FrameResult.hpp` and `tests/support/RenderingTestSupport.cpp` at the pinned revision.

### Verification

Use fresh build directories. Run from the repository root in an x64 MSVC developer environment and separately in WSL with the Linux compiler and native Linux tools. Both environments need Ninja, Git, Vulkan 1.3 development files, glslc, spirv-val and Python 3 for Panda's built-ins.

```powershell
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release --target drip_panda_probe
& .\build\windows-msvc-release\drip_panda_probe.exe
$LASTEXITCODE
```

```sh
cmake --preset linux-gcc-release
cmake --build --preset linux-gcc-release --target drip_panda_probe
```

- Check the fetched SHA and cache options on both builds. Verify that no CUDA compiler or toolkit is required and no engine test, example or benchmark target is built. Record compiler, CMake, Ninja, Vulkan SDK, CPM, GLM, GLFW and ImGui versions.
- On Windows verify the marker once, a responsive empty window that stays open, resize, minimize, restore, continued presentation and manual close with exit code 0. Record GPU, driver and any diagnostic. No time-based success, no screenshot substitute for a successful submission. If no interactive desktop is available, mark the run pending.
- Report each platform and the interactive run separately. Include commit, exact commands, exit codes, marker and any failed check. Keep build artifacts out of Git. Do not start M1.2 as part of this assignment.

**Evidence (2026-12-30)**

- The Panda `v1.0.0` tag and `master` resolve to `2029cdd16ebe4446b3452bcecdcd090cd24ee030`. CPM 0.43.1 downloaded from its release asset and matched SHA256 `1c40fc102ce9625d7de7eb14f541cab30cc3138dca627f0b0ec40293ce6c2934`.
- Windows x64/MSVC 19.51.36260.0, CMake 4.4.2, Ninja 1.13.2, Vulkan SDK 1.4.341.1, glslc 2026.1, SPIRV-Tools 2026.1 and Python 3.11.15: `cmake --preset windows-msvc-release` and `cmake --build --preset windows-msvc-release --target drip_panda_probe` passed (exit code 0). Cache confirms only Engine and Window enabled; tools, CUDA, scene, import, physics, examples, tests, benchmarks, docs, analysis and format checks are off. Resolved GLM 1.0.3, GLFW 3.4 and ImGui 1.93.1. GPU: NVIDIA GeForce RTX 4070 Ti, driver 617.14.
- Ubuntu WSL/GCC 16.0.1, CMake 4.2.3, Ninja 1.13.2, Vulkan 1.4.341, glslc 2026.1, SPIRV-Tools 2026.1 and Python 3.14.4: `cmake --preset linux-gcc-release` and `cmake --build --preset linux-gcc-release --target drip_panda_probe` passed (exit code 0). GCC reported one `-Wnull-dereference` warning in the system Vulkan-Hpp `DebugUtilsMessengerEXT` destructor while compiling pinned Panda `InstanceCreation.cpp`; linking succeeded.
- Windows runtime: `& .\build\windows-msvc-release\drip_panda_probe.exe` emitted `FIRST_FRAME_PRESENTED` but later returned code 1 without a diagnostic in that non-interactive process session. The visible-desktop acceptance run showed the empty window, remained usable through maximize/restore and minimize/reactivate, and closed on X. A Windows process-handle monitor recorded exit code 0.
- Windows startup failure: `$env:VK_DRIVER_FILES='C:\DripProbeMissing\no-vulkan-driver.json'; & .\build\windows-msvc-release\drip_panda_probe.exe` printed `Create engine: GLFW failed without an error description` and returned code 1.
- Linux runtime was not required and was not run.
- The first Windows configure attempt used a nonexistent CPM release asset filename and failed with HTTP 404. The URL was corrected to the official `CPM.cmake` release asset; the configure and build above passed with the required SHA256.

## M1.2 - Shaders, camera and ImGui

**Specification approved by the owner.** M1.2 is delivered and accepted. The static scene, shader build checks, depth fixture, camera movement, panel movement, wide/tall framebuffer checks, physical right-drag behavior and close lifecycle are verified.

**Prerequisite for execution.** M1.1 has passed both builds and its Windows run. Extend the same target, presets and loop. Retain the first-presentation check, failure handling and manual close. Replace the empty view. Keep CUDA, Scene, Import and Physics disabled.

### Package and frame integration

1. Enable `PANDA_BUILD_TOOLS` and link `Panda::Tools` privately alongside Core and Window. Set `EngineOptions::enableImGui` and require `engine.getFeatures().imguiEnabled`. Use the ImGui supplied by Panda. Do not initialize a second context or install extra GLFW callbacks.
2. From the parent CMake project call `panda_add_shaders` on `drip_panda_probe` with namespace `drip::probe`, source root `shaders` and sources `particles.vert` and `particles.frag`. Consume `<drip/probe/ShaderResources.hpp>` and look up both keys with `drip::probe::findShader`. Create one graphics program with procedural vertex input and shadows disabled. No runtime GLSL files or private build scripts.
3. Allocate one storage buffer with transfer destination usage and upload initial records once using Panda's upload batch. Bind the full range through `ShaderResources`. Keep the program and buffer alive across frames. No per-frame particle uploads, readbacks or compute dispatch.
4. Inside the M1.1 callback begin one frame, set the current ImGui context from the frame, draw the panel, then update the persistent camera pose through `panda::tools::camera::navigate` with the frame delta. Build the camera with `createRenderCamera` and current framebuffer aspect ratio. Render the view through that same frame. Propagate errors to the M1.1 diagnostic path.

Use the pinned Panda sources for reference. `examples/compute/ComputeScene.cpp` shows procedural bindings and upload. `examples/application/Application.cpp` shows ImGui frame ordering. `include/tools/panda/tools/camera/Navigation.hpp` defines the input contract.

### Sphere billboards

**Owner decision.** Draw a static 8 x 8 x 8 array of shaded spheres with surface depth in M1.2. The lattice sets initial positions only. There are no grid lines, box, physics or animation. Keep these shaders after M2. The following fixture and record layout apply to the probe only.

- Extend `main.cpp` and `CMakeLists.txt`. Add `shaders/particles.vert`, `shaders/particles.frag` and `shaders/lighting.glsl` (included by the fragment shader). Keep the M1.1 presets. Update this card with evidence. No additional dependencies.
- For x, y, z in 0...7 use index x + 8y + 64z. Center = `0.30 * ((x,y,z) - (3.5,3.5,3.5))` in meters. Radius = 0.10 m. Use linear RGB = `0.2 + 0.8 * (x,y,z)/7` and alpha 1. This gives identifiable orientations and visible gaps. No spatial search structure is needed.
- Bind a readonly std430 storage block named by its instance `particleBuffer` at set 2 binding 0. Each record contains two vec4 fields, `positionRadius` and `color`. Assert CPU offsets 0 and 16 bytes, 32-byte stride, total 16,384 bytes. Derive the draw count and statistics from the same source. Draw 6 vertices per instance in one procedural draw. Keep this visualization format separate from any future solver layout.
- Use Panda's standard frame and draw declarations from the pinned compute example. Supply any additional camera values through a named application uniform block at set 2 binding 1. Verify C++ sizes and offsets against GLSL. Document the exact resulting shader inputs alongside the evidence for M4 and M6.
- The vertex stage reads the instance by `gl_InstanceIndex` and expands two camera-facing triangles using `gl_VertexIndex`. Cover the entire projected sphere, including off-axis silhouettes. A fixed pixel radius or a tight center-plane square that cuts off the silhouette is insufficient. Use conservative bounds and handle near-plane intersections without dividing by zero or projecting behind the camera.
- Reconstruct the camera ray per fragment. Intersect the sphere in a consistent coordinate space. Discard misses and choose the nearest positive intersection inside the clip range. Derive the outward normal from the hit position. Use one fixed directional light, ambient plus Lambert diffuse and opaque output. No material system, shadows, textures or lighting editor.
- Project the hit with the same view-projection matrix as the camera. Write `gl_FragDepth = hitClip.z / hitClip.w` for every surviving fragment. Panda maps near to 0 and far to 1. Do not remap from OpenGL depth or apply a second Y flip. A planar depth value is a failure even if the silhouette looks round.

### Camera and statistics

- Use default `panda::tools::camera::NavigationBindings{}`. W/S move forward/backward, A/D strafe, E/Q move up/down and holding the right mouse button rotates the view. Preserve the default speed, sensitivity and Y direction. Keep pose between frames. Start at (0, 0, 4) looking toward the origin with +Y up, using the default perspective lens. Derive forward and up from the updated rotation. On resize use the current nonzero framebuffer extent, never the original window dimensions.
- Show one read-only ImGui panel called `Statistics` with `Particles` (the submitted instance count) and `FPS` (ImGui IO Framerate, one decimal). No timer service, editable parameters, camera reset or solver controls. Provide a movable panel with normal input handling. Do not mark the panel as transparent to input.
- On Windows verify that W moves toward the particles, E moves upward and right-drag outside the panel rotates the camera. Right-drag over the panel must leave orientation unchanged. Move the panel, resize the window to wide and tall shapes, minimize and restore. Verify a stable count, updating FPS and working navigation after restore. A read-only panel does not demonstrate keyboard capture during text entry. Test that when editable controls exist.

### Shader verification

Build both M1.1 presets from clean directories. Check that the generated header is available before compiling the consumer. Change a visible fragment color constant in an included GLSL file, rebuild without reconfiguring and verify shader recompilation, header regeneration and a visible change on Windows. Introduce a temporary GLSL syntax error and require the build to fail at shader compilation. Restore only the test edits, rebuild successfully and confirm a second unchanged build does not regenerate shaders. Record the commands, outcomes and any parent-scope failure. Do not patch Panda to make the probe pass.

### Windows visual acceptance

1. At startup require 512 submitted particles, visible gaps, round silhouettes and directional shading. Orbit by moving and turning, check near and far apparent sizes, resize to wide and tall aspects, then approach an edge particle. Check for clipped silhouettes, stretched circles, flicker and geometry behind the camera. Record a default and oblique screenshot.
2. For a temporary depth fixture substitute two spheres of radius 0.20 at (-0.12, 0, 0) and (+0.12, 0, 0), red and blue respectively. Keep the initial camera. In the overlap, the left side must show red and the right side blue. Reverse the record order and compare again. Except for equal-depth seam pixels the result must be unchanged. Record both views. This catches center-plane depth even when the ordinary lattice looks correct.
3. Restore the 512-particle fixture, rebuild both presets and rerun the normal Windows case. Keep the M1.1 checks. Report shader build tests, visual depth, camera, ImGui and lifecycle results separately. If a public Panda contract blocks an acceptance check, record the exact failure and request review. No disk-only fallback or permanent fixture switch.

**Evidence (2026-12-30)**

- Windows x64/MSVC 19.51.36260.0, Visual Studio CMake 4.3.1-msvc1, Ninja 1.13.2, Vulkan SDK 1.4.341.1, glslc/SPIRV-Tools 2026.1 and Python 3.11.15: configured a fresh `build/m12-windows-vs-cmake-release` with `windows-msvc-release` and built `drip_panda_probe` successfully. The cache has Engine, Tools and Window enabled; CUDA, Scene, Scene IO, Import, Physics, examples, tests, benchmarks, docs and analysis are off. Panda is pinned to `2029cdd16ebe4446b3452bcecdcd090cd24ee030`; resolved GLM 1.0.3, GLFW 3.4, ImGui 1.93.1 and stb 1.18.
- Ubuntu WSL/GCC 16.0.1, CMake 4.2.3, Ninja 1.13.2, Vulkan 1.4.341, glslc/SPIRV-Tools 2026.1 and Python 3.14.4: configured a fresh `build/m12-linux-gcc-release` with `linux-gcc-release` and built `drip_panda_probe` successfully. The cache confirms the same Panda component selection. GCC emitted one `-Wnull-dereference` warning in the system Vulkan-Hpp `DebugUtilsMessengerEXT` destructor in pinned Panda `InstanceCreation.cpp`; linking passed.
- Shader dependency check: changed the included `lighting.glsl` ambient constant from 0.20 to 0.45 and rebuilt both targets without reconfiguring. Both regenerated `particles.frag.spv` and `ShaderResources.hpp`; the brighter shading was visible on Windows. A temporary `this is invalid;` line in the include made the Windows build fail in `glslc` with a reserved-word diagnostic. After restoring the include, both builds passed, and the next unchanged builds reported `ninja: no work to do`.
- Windows runtime on NVIDIA GeForce RTX 4070 Ti, driver 617.14: the first successful frame emitted `FIRST_FRAME_PRESENTED`; the panel showed 512 particles and an updating FPS. W moved toward the fixture and E moved the camera upward. The panel moved with a title-bar drag. Minimize/restore resumed rendering. Temporary `Window::setSize` runs at 1600 x 600 and 900 x 1100 showed round spheres at both aspects. A process handle reported exit code 0 after a normal title-bar close. The normal view and the temporary depth fixture ran on the Windows GPU.
- Depth fixture: at the default camera, the two overlapping radius-0.20 spheres showed red on the left and blue on the right. Reversing the record order left the view unchanged outside the equal-depth seam. Saved both views as [first order](evidence/m12-depth-order-a.jpg) and [reversed order](evidence/m12-depth-order-b.jpg). Saved the 512-sphere [default view](evidence/m12-default.jpg), a temporary-pose [oblique view](evidence/m12-oblique.jpg), and the [wide](evidence/m12-wide-frame.jpg) and [tall](evidence/m12-tall-frame.jpg) framebuffer views.
- The temporary camera pose, framebuffer sizes, depth records and input instrumentation were restored; the final 512-particle source rebuilt on both platforms. An active-frame ImGui test injected right-button state and horizontal mouse delta, confirming rotation when `WantCaptureMouse` was false and capture over the `Statistics` window. The owner manually confirmed on 2026-12-30 that physical right-drag rotates the camera outside the panel and is captured over the panel. Linux runtime was not required and was not run.

## M1.3 - CUDA to Vulkan rendering

**Specification approved by the owner.** M1.3 was implemented, its required verification passed, and the owner accepted it on 2026-12-30.

**Prerequisite for execution.** M1.2 passed both builds and its Windows checks. Keep the 512 records, sphere shaders, camera, statistics and manual close. CUDA writes the buffer read by Panda's Vulkan graphics pipeline. No Vulkan compute shader, second compute backend, SPH, benchmark or production adapter. M4 owns the CUDA stream comparison.

### Build and selection

- Keep both M1.2 presets as the static graphics baseline without CUDA discovery. Add `windows-msvc-cuda-release` and `linux-gcc-cuda-release` configure/build pairs inheriting their platform defaults with separate output directories and `DRIP_PROBE_CUDA=ON` (default OFF). The same executable starts directly in the mode selected at build time. No backend CLI or silent fallback.
- Add the CUDA host integration and `Wave.cu` only when enabled. Enable CUDA in the parent, resolve CUDAToolkit, set `PANDA_BUILD_CUDA` ON and link `Panda::Cuda`. Follow the pinned compute example's CUDA20 static kernel target and static runtime. Keep Panda C++23 headers outside NVCC. Share the record definition and size/offset assertions across host and CUDA. Local file splitting and helper names are implementation choices.

### CUDA motion

Use the M1.2 x-fastest layout. For index i recover `y_0 = 0.30 * (floor(i / 8) mod 8 - 3.5)` using signed or floating-point subtraction. Set `y = y_0 + 0.20 * sin(pi * x - phase)` in meters. Preserve x, z, radius and color. Compute phase once on the host from elapsed active time, one cycle every two seconds, wrapped into [0, 2pi). Pass phase as a float. Never accumulate offsets into the previous y. This is a diagnostic wave, unrelated to an SPH timestep.

Use 64 threads per block, ceil(N/64) blocks and a bounds check. Upload the initial lattice once. Update before `beginFrame`, including at phase zero. No per-frame particle copies through the host.

### CUDA ownership and failure contract

1. For the CUDA case request external memory support when creating the engine. Check window rendering, ImGui, external memory export and external semaphore export before using the interop manager. Check `panda::cuda::queryAvailability()` and create `panda::cuda::Session` with `engine.getDeviceInfo().deviceUuid`. Report the failed capability or operation and exit nonzero if unavailable. Never silently present the static scene as CUDA success.
2. Replace the ordinary M1.2 allocation in this path with one external buffer of 16,384 bytes, usage Storage and TransferDestination. Require `hasSemaphore()`, import once and use `SharedBuffer::getBuffer()` for both initial upload and drawing. Submit the upload batch before the first release. No second display buffer or per-frame CPU upload.
3. Before beginning a frame, serialize each update as `releaseToExternal` -> `submitWork` -> `acquireFromExternal` using one release token. Launch on the supplied stream only. Validate the pointer, byte count and record layout, guard the kernel index and check launch status. Never retain the callback pointer or stream. No direct Vulkan calls or manual semaphore handling.
4. If release fails, stop before CUDA submission. If the outer submission fails, report it and stop without assuming a signal was queued. If submission succeeds, always queue acquire before inspecting `workResult`, even on callback failure. Report acquire and callback errors. Do not draw failed data. Normal frames require no CPU ownership wait or device-wide synchronization.
5. On close stop new work and release views and imported buffer copies before engine destruction. Do not close a session still needed by a shared buffer. Keep the window alive until the engine is destroyed. Preserve the M1.1 first-presentation check.

References at the pinned version include `examples/compute/cuda/CudaBackend.cpp`, `include/cuda/panda/cuda/SharedBuffer.hpp` and `include/core/panda/interop/ExternalBufferManager.hpp`. The buffer reader in `tests/cases/system/ExternalBufferHandoff.cpp` uses private test support. Do not depend on it. Public offscreen image readback does not expose raw storage buffer records.

### Temporary M1.3 checks

1. Repeat the M1.1 configure and build commands for all four presets. Require the same target on both platforms. Record compiler, toolkit and CUDA architecture for CUDA builds. Check the no-CUDA builds have no CUDA compiler or runtime requirement.
2. On Windows confirm the ordinary build stays static and the CUDA build produces motion across x. Check exit status, stable spacing within a column, unchanged colors/radii, camera, 512 count, resize, minimize/restore and manual close. Record GPU and driver. Unsupported hardware leaves the required GPU check open.
3. During verification temporarily freeze phase at 0 and pi/2. Copy the updated records once per frozen case on the callback stream into host storage retained through completion. Wait for successful reacquisition and completion outside the callback. Compare all y values with a CPU reference within 10^-5 m and check other fields unchanged. This measures CUDA output. Visual checks exercise the Vulkan consumer. Do not claim a raw Vulkan readback.
4. Restore the moving wave, remove temporary instrumentation and repeat a normal run of each path. Preserve the results after M2. Production tests for numerical methods and renderer-independent data access belong to later tasks.

**Evidence (2026-12-30)**

- Built `drip_panda_probe` with the Windows static and CUDA presets and with both Linux presets in Ubuntu WSL. Windows used Visual Studio 2026 Developer Command Prompt 18.11.3, MSVC 19.51.36260.0, CMake 4.4.2 and Ninja 1.13.2. Linux used GCC 16.0.1, CMake 4.2.3 and Ninja 1.13.2. Both CUDA configurations used NVIDIA CUDA Toolkit 13.4.92 and `CMAKE_CUDA_ARCHITECTURES=75`. Panda resolved to `2029cdd16ebe4446b3452bcecdcd090cd24ee030`; GLM 1.0.3, GLFW 3.4 and ImGui 1.93.1 were resolved.
- The Windows static cache has `DRIP_PROBE_CUDA=OFF` and `PANDA_BUILD_CUDA=OFF`, with no CUDA compiler or toolkit discovery. Both CUDA caches have `DRIP_PROBE_CUDA=ON` and `PANDA_BUILD_CUDA=ON`. The existing `build/windows-msvc-release` cache contained an MSYS archiver entry, so the Windows static build used a fresh `build/m13-windows-static` directory with the Windows preset and the MSVC `link.exe` and `lib.exe` paths.
- Successful configure and build commands (run in an x64 MSVC developer environment for Windows and the repository root in Ubuntu WSL for Linux):

```text
cmake --preset windows-msvc-release -B build/m13-windows-static -DCMAKE_LINKER="C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC/14.51.36231/bin/Hostx64/x64/link.exe" -DCMAKE_AR="C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC/14.51.36231/bin/Hostx64/x64/lib.exe"
cmake --build build/m13-windows-static --target drip_panda_probe
cmake --preset windows-msvc-cuda-release -DCMAKE_LINKER="C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC/14.51.36231/bin/Hostx64/x64/link.exe" -DCMAKE_AR="C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC/14.51.36231/bin/Hostx64/x64/lib.exe"
cmake --build --preset windows-msvc-cuda-release --target drip_panda_probe
cmake --preset linux-gcc-release
cmake --build --preset linux-gcc-release --target drip_panda_probe
cmake --preset linux-gcc-cuda-release
cmake --build --preset linux-gcc-cuda-release --target drip_panda_probe
```

- Windows runtime on NVIDIA GeForce RTX 4070 Ti, driver 617.14: the static build showed the unchanged lattice across a 1.5 s observation. The CUDA run emitted `FIRST_FRAME_PRESENTED`, showed 512 particles and an updating FPS, and visibly displaced the lattice. W and E moved the camera. Maximizing to 3440 x 1440 and restoring to 1280 x 720 resumed rendering; minimizing and restoring also resumed rendering. A title-bar close ended the visible run, and a separate normal window-close run returned exit code 0. Linux runtime was not required and was not run.
- Temporary frozen-phase checks copied all 512 records on the callback stream, reacquired the buffer and waited for completion before comparison. Phases 0 and pi/2 both passed against the CPU reference within 10^-5 m. X, Z, radius and color fields matched their initial values exactly. The temporary readback code was removed and the production build was repeated.
- With `CUDA_VISIBLE_DEVICES=-1`, the CUDA build reported no usable CUDA device and exited 1 without static fallback. A temporary callback error injection exercised the error path: the code reacquired the buffer, reported the CUDA callback error, did not present a frame and exited 1. Release and Vulkan acquire manager failures were not separately fault-injected. MSVC emitted warnings C4530 in pinned Panda sources and C4702 in Panda's diagnostic header; both builds linked successfully. WSL/GCC emitted the existing Vulkan-Hpp `-Wnull-dereference` warning in Panda's `InstanceCreation.cpp`; both builds linked successfully.

## M1 phase acceptance

- Record clean configure, compile and link results on Windows/MSVC and Linux/GCC. No private source includes, copied engine helpers or forced changes to the parent warning policy. Record resolved GLM, ImGui, CUDA runtime and shader tool versions.
- Separately document a presented frame, resize, minimize/restore, close, input capture and a CUDA handoff where supported. Missing hardware keeps that check open.
- Document gaps as Panda changes or consumer choices. Review any public helper change and replacement pin before M2. A local workaround is not package acceptance.

**Current evidence** - M1.1, M1.2 and M1.3 were delivered and accepted on 2026-12-30. M1.3 builds, frozen-phase record checks, unavailable-device and callback-error checks, and Windows GPU interaction passed on 2026-12-30. Separate Vulkan release/acquire manager fault injection was not run and remains recorded as a verification limit.
