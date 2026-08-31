#include "pipeline/AppUI.h"

#include "imgui.h"
#include "imgui_impl_glut.h"
#include "imgui_impl_opengl2.h"

namespace AppUI {

void init() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();

    ImGui_ImplGLUT_Init();
    ImGui_ImplOpenGL2_Init();
}

void shutdown() {
    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplGLUT_Shutdown();
    ImGui::DestroyContext();
}

static void renderHUDOverlay(const AppConfig& config, const PointLightState& light, const PipelineRenderer& renderer,
                             float fps, float frameTimeMs) {
    if (!config.showHUD) return;

    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                                   ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove;
    const float pad = 10.0f;
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImVec2 workPos = viewport->WorkPos;
    ImVec2 windowPos;
    windowPos.x = workPos.x + pad;
    windowPos.y = workPos.y + pad;
    ImGui::SetNextWindowPos(windowPos, ImGuiCond_Always, ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowBgAlpha(0.65f);

    bool pOpen = true;
    if (ImGui::Begin("##HUDOverlay", &pOpen, windowFlags)) {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.2f, 1.0f), "FPS: %.1f (%.2f ms) | GPU: Intel Iris Xe (VSync: OFF)", fps,
                           frameTimeMs);

        const char* tempStr[] = {"OFF", "Blend", "TAA Upsampling"};
        const char* blurStr[] = {"OFF", "5-tap Bilateral", "9-tap Bilateral"};
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 1.0f, 1.0f), "[T] Temporal: %s | [B] Blur: %s",
                           tempStr[renderer.useTemporalUpsampling % 3], blurStr[renderer.volumetricBlur % 3]);

        ImGui::TextColored(ImVec4(1.0f, 0.9f, 0.3f, 1.0f),
                           "[N] Noise: %s | [L] Light: %s | [F1/H] GUI | [F11] Fullscreen",
                           renderer.useTemporalNoise ? "ON" : "OFF", light.isAnimated ? "ON" : "OFF");
    }
    ImGui::End();
}

void render(AppConfig& config, PointLightState& light, PipelineRenderer& renderer, Camera3D& camera, float fps,
            float frameTimeMs, const float* frameTimeHistory, int frameTimeOffset, void (*toggleFullscreenCallback)()) {
    ImGui_ImplOpenGL2_NewFrame();
    ImGui_ImplGLUT_NewFrame();
    ImGui::NewFrame();

    renderHUDOverlay(config, light, renderer, fps, frameTimeMs);

    if (config.showUI) {
        ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(440, 600), ImGuiCond_FirstUseEver);

        if (ImGui::Begin("Volumetric Dynamic Lights - Suckless Controls", &config.showUI, ImGuiWindowFlags_MenuBar)) {
            if (ImGui::BeginMenuBar()) {
                if (ImGui::BeginMenu("Window")) {
                    if (ImGui::MenuItem("Toggle Fullscreen (F11)", nullptr, config.isFullscreen) &&
                        toggleFullscreenCallback) {
                        toggleFullscreenCallback();
                    }
                    if (ImGui::MenuItem("Show HUD Overlay", nullptr, config.showHUD)) {
                        config.showHUD = !config.showHUD;
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Theme")) {
                    if (ImGui::MenuItem("Dark Theme")) ImGui::StyleColorsDark();
                    if (ImGui::MenuItem("Classic Theme")) ImGui::StyleColorsClassic();
                    if (ImGui::MenuItem("Light Theme")) ImGui::StyleColorsLight();
                    ImGui::EndMenu();
                }
                ImGui::EndMenuBar();
            }

            // 1. Performance & GPU
            if (ImGui::CollapsingHeader("Performance & GPU Metrics", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Text("GPU: Intel Iris Xe (Compatibility Profile)");
                ImGui::Text("Resolution: %dx%d", config.viewportWidth, config.viewportHeight);
                ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.2f, 1.0f), "FPS: %.1f (%.2f ms)", fps, frameTimeMs);
                ImGui::PlotLines("Frame Time (ms)", frameTimeHistory, 120, frameTimeOffset, nullptr, 0.0f, 20.0f,
                                 ImVec2(0, 50));

                if (ImGui::Button(config.isFullscreen ? "Exit Fullscreen (F11)" : "Enter Fullscreen (F11)") &&
                    toggleFullscreenCallback) {
                    toggleFullscreenCallback();
                }
                ImGui::SameLine();
                ImGui::Checkbox("HUD Overlay", &config.showHUD);
            }

            // 2. Volumetric Scattering & Filtering
            if (ImGui::CollapsingHeader("Volumetric Scattering & Filtering", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Text("Temporal Upsampling (TAA):");
                ImGui::RadioButton("Off", &renderer.useTemporalUpsampling, 0);
                ImGui::SameLine();
                ImGui::RadioButton("Blend", &renderer.useTemporalUpsampling, 1);
                ImGui::SameLine();
                ImGui::RadioButton("TAA Reprojection", &renderer.useTemporalUpsampling, 2);

                ImGui::Text("Bilateral Edge-Aware Blur:");
                ImGui::RadioButton("None", &renderer.volumetricBlur, 0);
                ImGui::SameLine();
                ImGui::RadioButton("5-tap", &renderer.volumetricBlur, 1);
                ImGui::SameLine();
                ImGui::RadioButton("9-tap (Smooth)", &renderer.volumetricBlur, 2);

                ImGui::Text("Volumetric Buffer Resolution:");
                int resDiv = config.resolutionDivider;
                if (ImGui::RadioButton("1/1 (Full)", resDiv == 1)) {
                    config.resolutionDivider = 1;
                    config.resizePending = true;
                }
                ImGui::SameLine();
                if (ImGui::RadioButton("1/2 (Half)", resDiv == 2)) {
                    config.resolutionDivider = 2;
                    config.resizePending = true;
                }
                ImGui::SameLine();
                if (ImGui::RadioButton("1/4 (Quarter - Max FPS)", resDiv == 4)) {
                    config.resolutionDivider = 4;
                    config.resizePending = true;
                }

                ImGui::Checkbox("Temporal Jitter Noise [N]", &renderer.useTemporalNoise);
                ImGui::Separator();
                ImGui::Text("Atmosphere Scattering & Phase Function:");
                ImGui::SliderFloat("Mie Anisotropy (g)", &renderer.phaseAnisotropy, -0.90f, 0.90f, "%.2f");

                ImGui::Text("Cinematic & Physical Presets:");
                if (ImGui::Button("Isotropic (g=0.0)")) {
                    renderer.phaseAnisotropy = 0.0f;
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("Uniform spherical dispersion (Rayleigh / Pure air)");

                ImGui::SameLine();
                if (ImGui::Button("Dust / Sand (g=0.35)")) {
                    renderer.phaseAnisotropy = 0.35f;
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("Coarse dust, sandstorm, industrial haze");

                ImGui::SameLine();
                if (ImGui::Button("Morning Fog (g=0.55)")) {
                    renderer.phaseAnisotropy = 0.55f;
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("Dense atmospheric mist, London smog");

                if (ImGui::Button("God Rays (g=0.70)")) {
                    renderer.phaseAnisotropy = 0.70f;
                }
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("Dramatic crepuscular light shafts through windows/trees");

                ImGui::SameLine();
                if (ImGui::Button("Alan Wake Torch (g=0.80)")) {
                    renderer.phaseAnisotropy = 0.80f;
                }
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("Cutting flashlight beam in dark fog (Alan Wake / Silent Hill)");

                ImGui::SameLine();
                if (ImGui::Button("Car Headlights (g=0.88)")) {
                    renderer.phaseAnisotropy = 0.88f;
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("Ultra-directional blinding beam in heavy rain");

                if (ImGui::Button("Backscatter (g=-0.35)")) {
                    renderer.phaseAnisotropy = -0.35f;
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("Retro-reflective cosmic/lunar dust");

                ImGui::Separator();
                ImGui::SliderFloat("TAA Max Contribution", &renderer.maxCurrentFrameContribution, 0.05f, 1.00f, "%.2f");
                ImGui::SliderInt("Raymarch Steps", &renderer.numRaymarchSteps, 4, 48);

                const char* shadowResNames[] = {"64x64", "128x128", "256x256 (Default)", "512x512 (Ultra HD)"};
                const unsigned int shadowResVals[] = {64, 128, 256, 512};
                if (ImGui::Combo("Cube Shadow Map Res", &config.cubeShadowResIndex, shadowResNames, 4)) {
                    renderer.rebuildCubeShadow(shadowResVals[config.cubeShadowResIndex]);
                    light.isDirty = true;
                }
                ImGui::Checkbox("Shadow Map Dirty Caching", &config.shadowCache);
                const char* shadowTimeSliceNames[] = {
                    "All 6 faces (Realtime / Max Quality)", "3 faces / frame (2-frame cycle)",
                    "2 faces / frame (3-frame cycle)", "1 face / frame (Max Performance)"};
                ImGui::Combo("Shadow Time-Slicing", &config.shadowTimeSliceMode, shadowTimeSliceNames, 4);
            }

            // 3. Dynamic Light Settings
            if (ImGui::CollapsingHeader("Point Lights & Atmosphere", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Text("Quick Scene Presets:");
                if (ImGui::Button("1 Light (Key)")) {
                    gPointLights[0].enabled = true;
                    gPointLights[1].enabled = false;
                    gPointLights[2].enabled = false;
                    gPointLights[3].enabled = false;
                }
                ImGui::SameLine();
                if (ImGui::Button("2 Lights (Key+Fill)")) {
                    gPointLights[0].enabled = true;
                    gPointLights[1].enabled = true;
                    gPointLights[2].enabled = false;
                    gPointLights[3].enabled = false;
                }
                ImGui::SameLine();
                if (ImGui::Button("3 Lights (Studio)")) {
                    gPointLights[0].enabled = true;
                    gPointLights[1].enabled = true;
                    gPointLights[2].enabled = true;
                    gPointLights[3].enabled = false;
                }
                ImGui::SameLine();
                if (ImGui::Button("4 Lights (Max)")) {
                    for (auto& ptLight : gPointLights) {
                        ptLight.enabled = true;
                    }
                }

                static int selectedLightIdx = 0;
                ImGui::Separator();
                ImGui::Text("Configure Light:");
                const char* lightNames[] = {"1: Warm Key", "2: Cyan Fill", "3: Magenta Rim", "4: Green Accent"};
                for (int i = 0; i < MAX_SCENE_LIGHTS; ++i) {
                    if (i > 0) ImGui::SameLine();
                    ImGui::RadioButton(lightNames[i], &selectedLightIdx, i);
                }

                PointLightState& curLight = gPointLights[selectedLightIdx];

                ImGui::Checkbox("Light Enabled", &curLight.enabled);
                if (curLight.enabled) {
                    ImGui::SliderFloat("Power / Intensity", &curLight.intensity, 0.0f, 3.0f, "%.2f");
                    ImGui::ColorEdit3("Color Tint", curLight.colorRGB);

                    bool bMoveLight = curLight.isAnimated;
                    if (ImGui::Checkbox("Animate Movement [L]", &bMoveLight)) {
                        curLight.setAnimated(bMoveLight);
                    }
                    ImGui::SameLine();
                    ImGui::RadioButton("Sine X", &curLight.animMode, 0);
                    ImGui::SameLine();
                    ImGui::RadioButton("Orbit XZ", &curLight.animMode, 1);

                    ImGui::SliderFloat("Move Speed", &curLight.moveSpeed, 0.1f, 10.0f, "%.1f");
                    if (ImGui::SliderFloat3("Position", curLight.position, -10.0f, 10.0f, "%.2f") ||
                        ImGui::SliderFloat("Radius / Range", &curLight.radius, 1.0f, 25.0f, "%.1f")) {
                        curLight.isDirty = true;
                    }
                }
            }

            // 4. Physical Camera Settings
            if (ImGui::CollapsingHeader("Physical Camera & Physics", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Text("Keyboard Layout:");
                ImGui::SameLine();
                ImGui::RadioButton("AZERTY (FR)", &config.keyboardLayout, 0);
                ImGui::SameLine();
                ImGui::RadioButton("QWERTY (US)", &config.keyboardLayout, 1);
                camera.renderImGuiControls();
            }

            // 5. 3D Geometry Profiling & Mesh Tracking
            if (ImGui::CollapsingHeader("3D Geometry Profiling & Mesh Tracking", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "Frame Draw Calls : %d",
                                   gSceneGeometryStats.frameDrawCalls);
                ImGui::SameLine(200);
                ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Total Triangles  : %d",
                                   gSceneGeometryStats.frameTotalTriangles);

                if (ImGui::BeginTable("MeshProfilingTable", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
                    ImGui::TableSetupColumn("Mesh Name");
                    ImGui::TableSetupColumn("Instances");
                    ImGui::TableSetupColumn("Tris/Inst");
                    ImGui::TableSetupColumn("Total Tris");
                    ImGui::TableHeadersRow();

                    for (const auto& m : gSceneGeometryStats.meshes) {
                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0);
                        ImGui::Text("%s", m.name.c_str());
                        ImGui::TableSetColumnIndex(1);
                        ImGui::Text("%d", m.instanceCount);
                        ImGui::TableSetColumnIndex(2);
                        ImGui::Text("%d", m.trianglesPerInstance);
                        ImGui::TableSetColumnIndex(3);
                        ImGui::Text("%d", m.totalTriangles);
                    }
                    ImGui::EndTable();
                }

                ImGui::Separator();
                ImGui::Text("Live Mesh Tessellation Tuning:");
                ImGui::SliderInt("Cylinder Slices", &gSceneTessConfig.cylinderSlices, 8, 64);
                ImGui::SliderInt("Sphere Subdivisions", &gSceneTessConfig.sphereSlices, 8, 64);
                gSceneTessConfig.sphereStacks = gSceneTessConfig.sphereSlices;
                ImGui::SliderInt("Torus Subdivisions", &gSceneTessConfig.torusSides, 8, 64);
                gSceneTessConfig.torusRings = gSceneTessConfig.torusSides;
                ImGui::SliderInt("Teapot/Knot Grid", &gSceneTessConfig.teapotGrid, 4, 16);
            }

            // 6. Help / Shortcuts
            if (ImGui::CollapsingHeader("Controls & Shortcuts")) {
                if (config.keyboardLayout == 0) {
                    ImGui::BulletText("ZQSD                   : Forward / Left / Backward / Right (AZERTY)");
                    ImGui::BulletText("A / E                  : Up / Down (Opposites)");
                } else {
                    ImGui::BulletText("WASD                   : Forward / Left / Backward / Right (QWERTY)");
                    ImGui::BulletText("Q / E                  : Up / Down (Opposites)");
                }
                ImGui::BulletText("Space                  : Move Up / Reset Origin");
                ImGui::BulletText("C                      : Grab / Release Camera Cursor (suckless-ogl)");
                ImGui::BulletText("Mouse / Drag           : Smooth Camera Look (Active when grabbed or dragging)");
                ImGui::BulletText("Mouse Wheel            : Camera Thrust Impulse / Speed");
                ImGui::BulletText("Left Shift             : Sprint / Turbo Speed");
                ImGui::BulletText("F11                    : Window <-> Fullscreen");
                ImGui::BulletText("F1 / H                 : Hide / Show this ImGui Window");
                ImGui::BulletText("T                      : Cycle Temporal Modes (Off/Blend/TAA)");
                ImGui::BulletText("B                      : Cycle Blur Modes (None/5-tap/9-tap)");
                ImGui::BulletText("N                      : Toggle Temporal Jitter Noise");
                ImGui::BulletText("L                      : Toggle Animated Light");
                ImGui::BulletText("ESC                    : Quit Application");
            }
        }
        ImGui::End();
    }

    ImGui::Render();
    ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
}

}  // namespace AppUI
