//
//  main.cpp
//
//  Created by Sébastien Hillaire
//

#include <algorithm>
#include <chrono>
#include <iostream>
#include <math.h>
#include <time.h>

#ifdef __linux__
#include <GL/glew.h>

#include <GL/freeglut.h>
#include <GL/glut.h>
#include <GL/glx.h>
#else
#include <glew/glew.h>

#include <glut/glut.h>
#endif

#include "Camera3D.h"
#include "CubeBufferObject.h"
#include "FrameBufferObject.h"
#include "Frustum.h"
#include "GPUProgramManager.h"
#include "GpuTimerQuery.h"
#include "ImageBMP.h"
#include "OGLShapes.h"
#include "TextureManager.h"
#include "imgui.h"
#include "imgui_impl_glut.h"
#include "imgui_impl_opengl2.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

// Native high-performance PNG frame capture
static bool captureAndSavePNG(const char* filepath, int width, int height) {
    std::vector<unsigned char> pixels(size_t(width) * size_t(height) * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    stbi_flip_vertically_on_write(1);
    int success = stbi_write_png(filepath, width, height, 3, pixels.data(), width * 3);
    return success != 0;
}

static bool dumpTexturePNG(const char* filepath, GLuint texId, int width, int height) {
    if (!texId || width <= 0 || height <= 0) return false;
    std::vector<unsigned char> pixels(size_t(width) * size_t(height) * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glBindTexture(GL_TEXTURE_2D, texId);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_flip_vertically_on_write(1);
    int success = stbi_write_png(filepath, width, height, 3, pixels.data(), width * 3);
    return success != 0;
}

// #define D_GPU_PERF

static const bool depthAsRGBA = false;

// UI State & Options
static bool gShowUI = true;
static bool gShowHUD = true;
static bool gIsFullscreen = false;
static bool gStartFullscreen = false;
static bool gHistoryReset = true;
static std::string gDumpFramePath = "";
static int gSavedWindowWidth = 1280;
static int gSavedWindowHeight = 720;
static int gSavedWindowPosX = 100;
static int gSavedWindowPosY = 100;
static bool gResizePending = false;
static int gPendingWidth = 1280;
static int gPendingHeight = 720;
static int gShadowTimeSliceMode = 0;  // 0: 6 faces, 1: 3 faces, 2: 2 faces, 3: 1 face
enum KeyboardLayout { LAYOUT_AZERTY_FR = 0, LAYOUT_QWERTY_US = 1 };
static int gKeyboardLayout = 0;  // 0 = AZERTY (FR: ZQSD + A/E), 1 = QWERTY (US: WASD + Q/E)

Camera3D gCamera;

static void handleCameraMovementKey(unsigned char key, bool pressed) {
    if (gKeyboardLayout == LAYOUT_AZERTY_FR) {
        switch (key) {
            case 'z':
            case 'Z':
                gCamera.setForward(pressed);
                break;
            case 's':
            case 'S':
                gCamera.setBackward(pressed);
                break;
            case 'q':
            case 'Q':
                gCamera.setLeft(pressed);
                break;
            case 'd':
            case 'D':
                gCamera.setRight(pressed);
                break;
            case 'a':
            case 'A':
                gCamera.setUp(pressed);
                break;  // A = Up in AZERTY (opposé de E)
            case 'e':
            case 'E':
                gCamera.setDown(pressed);
                break;  // E = Down in AZERTY (opposé de A)
            case ' ':
                gCamera.setUp(pressed);
                break;  // Space = Up
        }
    } else {
        switch (key) {
            case 'w':
            case 'W':
                gCamera.setForward(pressed);
                break;
            case 's':
            case 'S':
                gCamera.setBackward(pressed);
                break;
            case 'a':
            case 'A':
                gCamera.setLeft(pressed);
                break;
            case 'd':
            case 'D':
                gCamera.setRight(pressed);
                break;
            case 'q':
            case 'Q':
                gCamera.setUp(pressed);
                break;  // Q = Up in QWERTY (opposé de E)
            case 'e':
            case 'E':
                gCamera.setDown(pressed);
                break;  // E = Down in QWERTY (opposé de Q)
            case ' ':
                gCamera.setUp(pressed);
                break;  // Space = Up
        }
    }
}

// Dynamic Light parameters
struct PointLightState {
    float colorRGB[3] = {4.0f * 0.7f, 2.0f * 0.7f, 1.0f * 0.7f};
    float position[3] = {2.7f, 1.5f, 3.0f};
    float radius = 7.0f;
    float moveSpeed = 2.0f;
    bool isAnimated = false;
    bool isDirty = true;

    void setAnimated(bool animated) {
        if (isAnimated != animated) {
            isAnimated = animated;
            isDirty = true;
        }
    }

    void toggleAnimated() {
        isAnimated = !isAnimated;
        isDirty = true;
    }

    Vector4 getPositionAndRadius(float time) const {
        float x = position[0];
        if (isAnimated) {
            x += 3.0f * sinf(time * moveSpeed);
        }
        return Vector4(x, position[1], position[2], radius);
    }

    Vector4 getColor() const { return Vector4(colorRGB[0], colorRGB[1], colorRGB[2], 0.0f); }
};

static PointLightState gPointLight;
static int gCubeShadowResIndex = 2;  // 256x256

// Optimization & Quality settings
static int gVolumetricResDiv = 2;  // 1=Full, 2=Half (default), 4=Quarter
static bool gShadowCache = true;   // Skip 6-face shadow map when light/scene is static

// Benchmark harness
static int gBenchFrames = 0;
static std::vector<double> gBenchFrameTimes;

// Frametime graph
static float gFrameTimeHistory[120] = {0};
static int gFrameTimeOffset = 0;

// FPS Counter and Timing
static float gCurrentFPS = 0.0f;
static float gCurrentFrameTimeMs = 0.0f;
static int gFrameCount = 0;
static double gAccumTime = 0.0;
static auto gLastTime = std::chrono::high_resolution_clock::now();

void idle() {
    glutPostRedisplay();
}

void disableVSync() {
#if defined(__linux__)
    typedef int (*PFNGLXSWAPINTERVALSGIPROC)(int);
    typedef int (*PFNGLXSWAPINTERVALMESAPROC)(int);
    typedef void (*PFNGLXSWAPINTERVALEXTPROC)(Display*, GLXDrawable, int);

    PFNGLXSWAPINTERVALEXTPROC glXSwapIntervalEXT_func = reinterpret_cast<PFNGLXSWAPINTERVALEXTPROC>(
        glXGetProcAddressARB(reinterpret_cast<const GLubyte*>("glXSwapIntervalEXT")));
    if (glXSwapIntervalEXT_func) {
        Display* dpy = glXGetCurrentDisplay();
        GLXDrawable drawable = glXGetCurrentDrawable();
        if (dpy && drawable) {
            glXSwapIntervalEXT_func(dpy, drawable, 0);
        }
    }

    PFNGLXSWAPINTERVALMESAPROC glXSwapIntervalMESA_func = reinterpret_cast<PFNGLXSWAPINTERVALMESAPROC>(
        glXGetProcAddressARB(reinterpret_cast<const GLubyte*>("glXSwapIntervalMESA")));
    if (glXSwapIntervalMESA_func) {
        glXSwapIntervalMESA_func(0);
    }

    PFNGLXSWAPINTERVALSGIPROC glXSwapIntervalSGI_func = reinterpret_cast<PFNGLXSWAPINTERVALSGIPROC>(
        glXGetProcAddressARB(reinterpret_cast<const GLubyte*>("glXSwapIntervalSGI")));
    if (glXSwapIntervalSGI_func) {
        glXSwapIntervalSGI_func(0);
    }
#endif
}

void toggleFullscreen() {
    glFinish();  // Drain GPU pipeline before monitor mode / window state switch

    gIsFullscreen = !gIsFullscreen;
    if (gIsFullscreen) {
        int curW = glutGet(GLUT_WINDOW_WIDTH);
        int curH = glutGet(GLUT_WINDOW_HEIGHT);
        int screenW = glutGet(GLUT_SCREEN_WIDTH);
        int screenH = glutGet(GLUT_SCREEN_HEIGHT);
        if (curW > 100 && curH > 100 && (curW != screenW || curH != screenH)) {
            gSavedWindowWidth = curW;
            gSavedWindowHeight = curH;
            gSavedWindowPosX = glutGet(GLUT_WINDOW_X);
            gSavedWindowPosY = glutGet(GLUT_WINDOW_Y);
        }
        glutFullScreen();
        printf("Switched to fullscreen (%dx%d)\n", screenW, screenH);
    } else {
        glutLeaveFullScreen();
        if (gSavedWindowWidth <= 0) gSavedWindowWidth = 1280;
        if (gSavedWindowHeight <= 0) gSavedWindowHeight = 720;
        glutReshapeWindow(gSavedWindowWidth, gSavedWindowHeight);
        glutPositionWindow(gSavedWindowPosX, gSavedWindowPosY);
        printf("Switched to windowed\n");
    }
    fflush(stdout);
    disableVSync();
}

Frustum gFrustum;
bool gbUp;
bool gbDown;
bool gbLeft;
bool gbRight;

/**
int             giWindowViewPortWidth=640;
int             giWindowViewPortHeight=480;
float           gfWindowViewPortWidth=640.0f;
float           gfWindowViewPortHeight=480.0f;
/**/
/**/
int giWindowViewPortWidth = 1280;
int giWindowViewPortHeight = 720;
float gfWindowViewPortWidth = 1280.0f;
float gfWindowViewPortHeight = 720.0f;
/**/
/**
int             giWindowViewPortWidth=1920;
int             giWindowViewPortHeight=1080;
float           gfWindowViewPortWidth=1920.0f;
float           gfWindowViewPortHeight=1080.0f;
/**/

float gfElapsedTime;

bool useBilateralUpsampling = true;
bool useTemporalNoise = true;
int useTemporalUpsampling = 2;  // Full temporal TAA upsampling by default
float maxCurrentFrameContribution = 0.3f;

// forward declarations
void releaseData();
void updateView();

Matrix4 gProjectionMatrix;
Matrix4 gPrevVPMatrix;
Matrix4 gPrevInvVP;
Vector3 gPrevViewPos;

const GPUProgram* gpupSurface = NULL;
GLuint gpupSurface_lightPosRad = 0;
GLuint gpupSurface_lightColor = 0;
GLuint gpupSurface_objectMat = 0;

const GPUProgram* gpupVolumetricPointLight = NULL;
GLuint gpupVolumetricPointLight_viewDepthTex = 0;
GLuint gpupVolumetricPointLight_shadowCubeMapIndirectionTex = 0;
GLuint gpupVolumetricPointLight_virtualShadowCubeMapTex = 0;
GLuint gpupVolumetricPointLight_halfDepthTex = 0;
GLuint gpupVolumetricPointLight_noise3dTex = 0;
GLuint gpupVolumetricPointLight_noise2dTex = 0;
GLuint gpupVolumetricPointLight_invVP = 0;
GLuint gpupVolumetricPointLight_viewPos = 0;
GLuint gpupVolumetricPointLight_linearDepthParam = 0;
GLuint gpupVolumetricPointLight_lightPosRad = 0;
GLuint gpupVolumetricPointLight_lightColor = 0;
GLuint gpupVolumetricPointLight_cubeShadowProjParam = 0;
GLuint gpupVolumetricPointLight_noiseTexturesSize = 0;
GLuint gpupVolumetricPointLight_noiseOffset = 0;
GLuint gpupVolumetricPointLight_rtResolutionAndInv = 0;

const GPUProgram* gpupBilatDirBlur = NULL;
GLuint gpupBilatDirBlur_blurDirStep = 0;
GLuint gpupBilatDirBlur_textureSrc = 0;

const GPUProgram* gpupTemporalBlend = NULL;
GLuint gpupTemporalBlend_texVolumetricPrevFrame = 0;

const GPUProgram* gpupTemporalUpsample = NULL;
GLuint gpupTemporalUpsample_texVolumetricPrevFrame = 0;
GLuint gpupTemporalUpsample_texVolumDepthPrevFrame = 0;
GLuint gpupTemporalUpsample_texVolumDepthCurrFrame = 0;
GLuint gpupTemporalUpsample_viewPos = 0;
GLuint gpupTemporalUpsample_prevViewPos = 0;
GLuint gpupTemporalUpsample_linearDepthParam = 0;
GLuint gpupTemporalUpsample_invVP = 0;
GLuint gpupTemporalUpsample_prevInvVP = 0;
GLuint gpupTemporalUpsample_prevFrameVP = 0;
GLuint gpupTemporalUpsample_timeBasedMaxContribution = 0;

const GPUProgram* gpupBilatDirBlur2 = NULL;
GLuint gpupBilatDirBlur2_blurDirStep = 0;
GLuint gpupBilatDirBlur2_textureSrc = 0;
GLuint gpupBilatDirBlur2_textureDepth = 0;

const GPUProgram* gpupDepthDownSample = NULL;
GLuint gpupDepthDownSample_hiResDepthTex = 0;
GLuint gpupDepthDownSample_offsets = 0;

const GPUProgram* gpupComposite = NULL;
GLuint gpupComposite_hdrLinTex = 0;
GLuint gpupComposite_hdrVolTex = 0;

GLuint giRenderedTexture;
GLuint giRedTexture;
GLuint giDensityNoiseTexture;
GLuint giRaymarchNoiseTexture;
unsigned int gu2dNoiseTextureSize;
unsigned int gu3dNoiseTextureSize;

FrameBufferObject* lpMainFBO = NULL;
FrameBufferObject* lpVolumetricFBO[2] = {NULL, NULL};
FrameBufferObject* lpHalfResDepthFBO[2] = {NULL, NULL};
FrameBufferObject* lpTempHalfResColorFBO = NULL;

CubeBufferObject* cubeShadow = NULL;

int currentVolumetricFboId = 0;

int volumetricBlur = 2;  // 9-tap Bilateral Blur by default

void rebuildCubeShadow(unsigned int res) {
    if (cubeShadow) {
        delete cubeShadow;
    }
    cubeShadow = new CubeBufferObject(res, res, false, GL_RGBA8);
}

void releaseFBOs() {
    if (lpMainFBO) {
        delete lpMainFBO;
        lpMainFBO = NULL;
    }
    for (int i = 0; i < 2; ++i) {
        if (lpVolumetricFBO[i]) {
            delete lpVolumetricFBO[i];
            lpVolumetricFBO[i] = NULL;
        }
        if (lpHalfResDepthFBO[i]) {
            delete lpHalfResDepthFBO[i];
            lpHalfResDepthFBO[i] = NULL;
        }
    }
    if (lpTempHalfResColorFBO) {
        delete lpTempHalfResColorFBO;
        lpTempHalfResColorFBO = NULL;
    }
}

void createFBOs(int w, int h) {
    releaseFBOs();

    const unsigned int colorBufferInternalFormat16F = GL_RGBA16F_ARB;
    const unsigned int colorBufferInternalFormatRGBA8 = GL_RGBA8;
    const unsigned int colorBufferSWRAP = GL_CLAMP_TO_EDGE;
    const unsigned int colorBufferTWRAP = GL_CLAMP_TO_EDGE;
    const unsigned int colorBufferFilterLinear = GL_LINEAR;
    const unsigned int colorBufferFilterNearest = GL_NEAREST;
    const unsigned int halfResDepthFormat = depthAsRGBA ? colorBufferInternalFormatRGBA8 : colorBufferInternalFormat16F;

    lpMainFBO = new FrameBufferObject(w, h, 1, &colorBufferInternalFormat16F, &colorBufferSWRAP, &colorBufferTWRAP,
                                      &colorBufferFilterNearest, &colorBufferFilterNearest, FBO_DepthBufferType_TEXTURE,
                                      GL_NEAREST, GL_NEAREST);
    int resolutionDiv = gVolumetricResDiv;
    if (resolutionDiv < 1) resolutionDiv = 1;
    int volW = std::max(1, w / resolutionDiv);
    int volH = std::max(1, h / resolutionDiv);

    for (int i = 0; i < 2; ++i) {
        lpVolumetricFBO[i] =
            new FrameBufferObject(volW, volH, 1, &colorBufferInternalFormat16F, &colorBufferSWRAP, &colorBufferTWRAP,
                                  &colorBufferFilterLinear, &colorBufferFilterLinear, FBO_DepthBufferType_NONE);
        lpHalfResDepthFBO[i] = new FrameBufferObject(
            volW, volH, 1, &halfResDepthFormat, &colorBufferSWRAP, &colorBufferTWRAP, &colorBufferFilterNearest,
            &colorBufferFilterNearest, FBO_DepthBufferType_NONE, GL_NEAREST, GL_NEAREST);

        lpVolumetricFBO[i]->enableRenderToColorAndDepth(0);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        lpHalfResDepthFBO[i]->enableRenderToColorAndDepth(0);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    lpTempHalfResColorFBO =
        new FrameBufferObject(volW, volH, 1, &colorBufferInternalFormat16F, &colorBufferSWRAP, &colorBufferTWRAP,
                              &colorBufferFilterLinear, &colorBufferFilterNearest, FBO_DepthBufferType_NONE);
    lpTempHalfResColorFBO->enableRenderToColorAndDepth(0);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    FrameBufferObject::disableRenderToColorDepth();
    gHistoryReset = true;
}

void setVolumetricResolutionDiv(int div) {
    if (div < 1) div = 1;
    if (gVolumetricResDiv != div) {
        gVolumetricResDiv = div;
        gPendingWidth = giWindowViewPortWidth;
        gPendingHeight = giWindowViewPortHeight;
        gResizePending = true;
    }
}

void renderHUDOverlay() {
    if (!gShowHUD) return;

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

    if (ImGui::Begin("##HUDOverlay", &gShowHUD, windowFlags)) {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.2f, 1.0f), "FPS: %.1f (%.2f ms) | GPU: Intel Iris Xe (VSync: OFF)",
                           gCurrentFPS, gCurrentFrameTimeMs);

        const char* tempStr[] = {"OFF", "Blend", "TAA Upsampling"};
        const char* blurStr[] = {"OFF", "5-tap Bilateral", "9-tap Bilateral"};
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 1.0f, 1.0f), "[T] Temporal: %s | [B] Blur: %s",
                           tempStr[useTemporalUpsampling % 3], blurStr[volumetricBlur % 3]);

        ImGui::TextColored(ImVec4(1.0f, 0.9f, 0.3f, 1.0f),
                           "[N] Noise: %s | [L] Light: %s | [F1/H] GUI | [F11] Fullscreen",
                           useTemporalNoise ? "ON" : "OFF", gPointLight.isAnimated ? "ON" : "OFF");
    }
    ImGui::End();
}

void renderImGui() {
    ImGui_ImplOpenGL2_NewFrame();
    ImGui_ImplGLUT_NewFrame();
    ImGui::NewFrame();

    renderHUDOverlay();

    if (gShowUI) {
        ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(440, 600), ImGuiCond_FirstUseEver);

        if (ImGui::Begin("Volumetric Dynamic Lights - Suckless Controls", &gShowUI, ImGuiWindowFlags_MenuBar)) {
            if (ImGui::BeginMenuBar()) {
                if (ImGui::BeginMenu("Window")) {
                    if (ImGui::MenuItem("Toggle Fullscreen (F11)", NULL, gIsFullscreen)) toggleFullscreen();
                    if (ImGui::MenuItem("Show HUD Overlay", NULL, gShowHUD)) gShowHUD = !gShowHUD;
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
                ImGui::Text("Resolution: %dx%d", giWindowViewPortWidth, giWindowViewPortHeight);
                ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.2f, 1.0f), "FPS: %.1f (%.2f ms)", gCurrentFPS,
                                   gCurrentFrameTimeMs);
                ImGui::PlotLines("Frame Time (ms)", gFrameTimeHistory, 120, gFrameTimeOffset, NULL, 0.0f, 20.0f,
                                 ImVec2(0, 50));

                if (ImGui::Button(gIsFullscreen ? "Exit Fullscreen (F11)" : "Enter Fullscreen (F11)")) {
                    toggleFullscreen();
                }
                ImGui::SameLine();
                ImGui::Checkbox("HUD Overlay", &gShowHUD);
            }

            // 2. Volumetric Scattering & Filtering
            if (ImGui::CollapsingHeader("Volumetric Scattering & Filtering", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Text("Temporal Upsampling (TAA):");
                ImGui::RadioButton("Off", &useTemporalUpsampling, 0);
                ImGui::SameLine();
                ImGui::RadioButton("Blend", &useTemporalUpsampling, 1);
                ImGui::SameLine();
                ImGui::RadioButton("TAA Reprojection", &useTemporalUpsampling, 2);

                ImGui::Text("Bilateral Edge-Aware Blur:");
                ImGui::RadioButton("None", &volumetricBlur, 0);
                ImGui::SameLine();
                ImGui::RadioButton("5-tap", &volumetricBlur, 1);
                ImGui::SameLine();
                ImGui::RadioButton("9-tap (Smooth)", &volumetricBlur, 2);

                ImGui::Text("Volumetric Buffer Resolution:");
                int resDiv = gVolumetricResDiv;
                if (ImGui::RadioButton("1/1 (Full)", resDiv == 1)) setVolumetricResolutionDiv(1);
                ImGui::SameLine();
                if (ImGui::RadioButton("1/2 (Half)", resDiv == 2)) setVolumetricResolutionDiv(2);
                ImGui::SameLine();
                if (ImGui::RadioButton("1/4 (Quarter - Max FPS)", resDiv == 4)) setVolumetricResolutionDiv(4);

                ImGui::Checkbox("Temporal Jitter Noise [N]", &useTemporalNoise);
                ImGui::SliderFloat("TAA Max Contribution", &maxCurrentFrameContribution, 0.05f, 0.50f, "%.2f");

                const char* shadowResNames[] = {"64x64", "128x128", "256x256 (Default)", "512x512 (Ultra HD)"};
                const unsigned int shadowResVals[] = {64, 128, 256, 512};
                if (ImGui::Combo("Cube Shadow Map Res", &gCubeShadowResIndex, shadowResNames, 4)) {
                    rebuildCubeShadow(shadowResVals[gCubeShadowResIndex]);
                    gPointLight.isDirty = true;
                }
                ImGui::Checkbox("Shadow Map Dirty Caching", &gShadowCache);
                const char* shadowTimeSliceNames[] = {
                    "All 6 faces (Realtime / Max Quality)", "3 faces / frame (2-frame cycle)",
                    "2 faces / frame (3-frame cycle)", "1 face / frame (Max Performance)"};
                ImGui::Combo("Shadow Time-Slicing", &gShadowTimeSliceMode, shadowTimeSliceNames, 4);
            }

            // 3. Dynamic Light Settings
            if (ImGui::CollapsingHeader("Point Light & Atmosphere", ImGuiTreeNodeFlags_DefaultOpen)) {
                bool bMoveLight = gPointLight.isAnimated;
                if (ImGui::Checkbox("Animate Light Movement [L]", &bMoveLight)) {
                    gPointLight.setAnimated(bMoveLight);
                }
                ImGui::SliderFloat("Move Speed", &gPointLight.moveSpeed, 0.1f, 10.0f, "%.1f");
                if (ImGui::SliderFloat3("Light Position", gPointLight.position, -10.0f, 10.0f, "%.2f") ||
                    ImGui::SliderFloat("Light Radius", &gPointLight.radius, 1.0f, 25.0f, "%.1f")) {
                    gPointLight.isDirty = true;
                }
                ImGui::ColorEdit3("Light Color", gPointLight.colorRGB);
            }

            // 4. Physical Camera Settings
            if (ImGui::CollapsingHeader("Physical Camera & Physics", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Text("Keyboard Layout:");
                ImGui::SameLine();
                ImGui::RadioButton("AZERTY (FR)", &gKeyboardLayout, 0);
                ImGui::SameLine();
                ImGui::RadioButton("QWERTY (US)", &gKeyboardLayout, 1);
                gCamera.renderImGuiControls();
            }

            // 5. Help / Shortcuts
            if (ImGui::CollapsingHeader("Controls & Shortcuts")) {
                if (gKeyboardLayout == 0) {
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

void reshape(int w, int h) {
    if (w <= 0) w = 1;
    if (h <= 0) h = 1;

    gPendingWidth = w;
    gPendingHeight = h;
    gResizePending = true;

    ImGui_ImplGLUT_ReshapeFunc(w, h);
    glViewport(0, 0, (GLsizei)w, (GLsizei)h);
    disableVSync();
}

void renderScene() {
    Matrix4 mat;

    // Shitty way to send opbject and matrix but anyway...

#if 1
    //
    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glTranslatef(1.0, 0.0, 1.0);
    {
        Matrix4 matT;
        matT.setTranslation(Vector3(1.0, 0.0, 1.0));
        glUniformMatrix4fv(gpupSurface_objectMat, 1, false, matT.toFloatPtr());
    }
    glutSolidSphere(1, 20, 20);
    glPopMatrix();

    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glTranslatef(3.0, 0.0, 3.0);
    {
        Matrix4 matT;
        matT.setTranslation(Vector3(3.0, 0.0, 3.0));
        glUniformMatrix4fv(gpupSurface_objectMat, 1, false, matT.toFloatPtr());
    }
    glutSolidTeapot(1.0);
    glPopMatrix();

    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glTranslatef(6.0, 0.0, 5.0);
    {
        Matrix4 matT;
        matT.setTranslation(Vector3(6.0, 0.0, 5.0));
        glUniformMatrix4fv(gpupSurface_objectMat, 1, false, matT.toFloatPtr());
    }
    glutSolidTorus(0.5, 2.0, 20.0, 20.0);
    glPopMatrix();
#endif

#if 1
    glColor3f(1.0f, 1.0f, 1.0f);
    for (int i = 0; i < 16; ++i) {
        //
        glPushMatrix();
        glTranslatef(-1.0 + float(i) * 0.4, 5.0, 5.0);  //
        glRotatef(90.0f, 1.0, 0.0, 0.0);
        {
            Matrix4 matT;
            matT.setTranslation(Vector3(-1.0 + float(i) * 0.4, 5.0, 5.0));
            Matrix4 matR;
            matR.setXRotation(90.0f * DEG2RAD);
            mat = matT * matR;
            glUniformMatrix4fv(gpupSurface_objectMat, 1, false, mat.toFloatPtr());
        }
        glutSolidCone(0.1, 10.0, 10, 10);
        glPopMatrix();
    }
#endif

    glColor3f(0.9f, 0.9f, 0.9f);
    mat.identity();
    glUniformMatrix4fv(gpupSurface_objectMat, 1, false, mat.toFloatPtr());
    glBegin(GL_QUADS);
    {
        const float edgem = -100.0f;
        const float edgep = 100.0f;
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(edgem, -2.0f, edgem);
        glVertex3f(edgem, -2.0f, edgep);
        glVertex3f(edgep, -2.0f, edgep);
        glVertex3f(edgep, -2.0f, edgem);
    }
    glEnd();
}

void renderMainScenePass(const Vector4& lightPosRad, const Vector4& lightColor) {
    lpMainFBO->enableRenderToColorAndDepth(0);
    lpMainFBO->saveAndSetViewPort();
    glClearColor(0.15f, 0.15f, 0.15f, 0.0f);
    glClearDepth(1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    gpupSurface->bindGPUProgram();
    glUniform4fv(gpupSurface_lightPosRad, 1, lightPosRad.toFloatPtr());
    glUniform4fv(gpupSurface_lightColor, 1, lightColor.toFloatPtr());

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDisable(GL_CULL_FACE);

    renderScene();

    GPUProgram::unbindGPUProgram();
    lpMainFBO->restoreViewPort();
    FrameBufferObject::disableRenderToColorDepth();
}

void renderShadowMapPass(const Vector4& lightPosRad) {
    bool updateShadow = true;
    if (gShadowCache && !gPointLight.isDirty && !gPointLight.isAnimated) {
        updateShadow = false;
    }

    if (updateShadow) {
        Vector3 lightPos = Vector3(lightPosRad.x, lightPosRad.y, lightPosRad.z);
        cubeShadow->setCenterPosition(lightPos);
        cubeShadow->setClipPlanes(0.01f, lightPosRad.w);
        cubeShadow->updateFrustums();

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClearDepth(1.0f);

        static int sShadowFaceOffset = 0;
        int facesToRender[6];
        int numFaces = 6;

        if (gPointLight.isDirty || !gPointLight.isAnimated || gShadowTimeSliceMode == 0) {
            numFaces = 6;
            for (int i = 0; i < 6; ++i) {
                facesToRender[i] = i;
            }
            sShadowFaceOffset = 0;
        } else {
            if (gShadowTimeSliceMode == 1) {
                numFaces = 3;
            } else if (gShadowTimeSliceMode == 2) {
                numFaces = 2;
            } else {
                numFaces = 1;
            }

            for (int i = 0; i < numFaces; ++i) {
                facesToRender[i] = (sShadowFaceOffset + i) % 6;
            }
            sShadowFaceOffset = (sShadowFaceOffset + numFaces) % 6;
        }

        cubeShadow->enableRenderToColorAndDepth();
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        cubeShadow->saveAndSetProjectionMatrix();
        gpupSurface->bindGPUProgram();

        for (int i = 0; i < numFaces; i++) {
            int f = facesToRender[i];
            CBO_Frustum cubeFace = CBO_Frustum(f);

            cubeShadow->clearFaceBuffer(cubeFace, true, true);
            cubeShadow->saveAndSetViewPort(cubeFace);
            Frustum& cubeFaceFrustum = cubeShadow->getFrustum(cubeFace);
            glMatrixMode(GL_MODELVIEW);
            glLoadMatrixf(cubeFaceFrustum.getModelViewMat());

            renderScene();

            cubeShadow->restoreViewPort();
        }

        GPUProgram::unbindGPUProgram();
        cubeShadow->restoreProjectionMatrix();
        glMatrixMode(GL_MODELVIEW);
        glPopMatrix();
        FrameBufferObject::disableRenderToColorDepth();
        gPointLight.isDirty = false;
    }
}

void renderDepthDownsamplePass(const FrameBufferObject* curVolumDepthFBO) {
    curVolumDepthFBO->enableRenderToColorAndDepth(0);
    curVolumDepthFBO->saveAndSetViewPort();
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    glActiveTextureARB(GL_TEXTURE0);
    lpMainFBO->bindDepthTexture();
    gpupDepthDownSample->bindGPUProgram();
    gpupDepthDownSample->setTextureToUniform(gpupDepthDownSample_hiResDepthTex, 0);
    const float depthDownSampleOffsetX = 0.5f / float(lpMainFBO->getWidth());
    const float depthDownSampleOffsetY = 0.5f / float(lpMainFBO->getHeight());
    Vector4 depthDownSampleOffsets =
        Vector4(depthDownSampleOffsetX, depthDownSampleOffsetY, -depthDownSampleOffsetX, -depthDownSampleOffsetY);
    glUniform4fv(gpupDepthDownSample_offsets, 1, depthDownSampleOffsets.toFloatPtr());
    renderScreenQuad();

    curVolumDepthFBO->restoreViewPort();
    FrameBufferObject::disableRenderToColorDepth();
}

void renderVolumetricLightPass(const FrameBufferObject* curVolumetricFBO, const FrameBufferObject* curVolumDepthFBO,
                               const Matrix4& invVP, const Vector3& cameraPos, const Vector4& lightPosRad,
                               const Vector4& lightColor, const Vector2& cubeShadowProjParam,
                               float linearDepthProjectionA, float linearDepthProjectionB) {
    curVolumetricFBO->enableRenderToColorAndDepth(0);
    curVolumetricFBO->saveAndSetViewPort();
    glClearColor(0.0f, 0.25f, 0.0f, 0.0f);
    glClearDepth(1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glActiveTextureARB(GL_TEXTURE5);
    glBindTexture(GL_TEXTURE_2D, giRaymarchNoiseTexture);
    glActiveTextureARB(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_3D, giDensityNoiseTexture);
    glActiveTextureARB(GL_TEXTURE3);
    curVolumDepthFBO->bindColorTexture(0);
    glActiveTextureARB(GL_TEXTURE2);
    cubeShadow->bindIndirectionCubeMap();
    glActiveTextureARB(GL_TEXTURE1);
    cubeShadow->bindVirtualDepthMap();
    glActiveTextureARB(GL_TEXTURE0);
    lpMainFBO->bindDepthTexture();

    gpupVolumetricPointLight->bindGPUProgram();
    gpupVolumetricPointLight->setTextureToUniform(gpupVolumetricPointLight_viewDepthTex, 0);
    gpupVolumetricPointLight->setTextureToUniform(gpupVolumetricPointLight_virtualShadowCubeMapTex, 1);
    gpupVolumetricPointLight->setTextureToUniform(gpupVolumetricPointLight_shadowCubeMapIndirectionTex, 2);
    gpupVolumetricPointLight->setTextureToUniform(gpupVolumetricPointLight_halfDepthTex, 3);
    gpupVolumetricPointLight->setTextureToUniform(gpupVolumetricPointLight_noise3dTex, 4);
    gpupVolumetricPointLight->setTextureToUniform(gpupVolumetricPointLight_noise2dTex, 5);
    glUniformMatrix4fv(gpupVolumetricPointLight_invVP, 1, false, invVP.toFloatPtr());
    glUniform3fv(gpupVolumetricPointLight_viewPos, 1, cameraPos.toFloatPtr());
    Vector4 volRtSizeAndInv(float(curVolumetricFBO->getWidth()), float(curVolumetricFBO->getHeight()),
                            1.0f / float(curVolumetricFBO->getWidth()), 1.0f / float(curVolumetricFBO->getHeight()));
    glUniform4fv(gpupVolumetricPointLight_rtResolutionAndInv, 1, volRtSizeAndInv.toFloatPtr());
    glUniform2f(gpupVolumetricPointLight_linearDepthParam, linearDepthProjectionA, linearDepthProjectionB);
    glUniform4fv(gpupVolumetricPointLight_lightPosRad, 1, lightPosRad.toFloatPtr());
    glUniform4fv(gpupVolumetricPointLight_lightColor, 1, lightColor.toFloatPtr());
    glUniform2fv(gpupVolumetricPointLight_cubeShadowProjParam, 1, cubeShadowProjParam.toFloatPtr());
    Vector4 noiseTexturesSize(gu2dNoiseTextureSize, gu3dNoiseTextureSize, 0.0f, 0.0f);
    glUniform4fv(gpupVolumetricPointLight_noiseTexturesSize, 1, noiseTexturesSize.toFloatPtr());
    unsigned int intNoiseOffsetX = rand01() * 128.0f * float(useTemporalNoise);
    unsigned int intNoiseOffsetY = rand01() * 128.0f * float(useTemporalNoise);
    Vector2 noiseOffset = Vector2(intNoiseOffsetX, intNoiseOffsetY);
    glUniform2fv(gpupVolumetricPointLight_noiseOffset, 1, noiseOffset.toFloatPtr());
    renderScreenQuad();
    GPUProgram::unbindGPUProgram();
    curVolumetricFBO->restoreViewPort();
    FrameBufferObject::disableRenderToColorDepth();
}

void renderTemporalUpsamplingPass(const FrameBufferObject* curVolumetricFBO, const FrameBufferObject* curVolumDepthFBO,
                                  const Matrix4& invVP, const Vector3& cameraPos, float linearDepthProjectionA,
                                  float linearDepthProjectionB) {
    if (useTemporalUpsampling <= 0 || gHistoryReset) return;

    int prevVolumetricFboId = 1 - currentVolumetricFboId;
    const FrameBufferObject* prevVolumetricFBO = lpVolumetricFBO[prevVolumetricFboId];
    const FrameBufferObject* prevVolumDepthFBO = lpHalfResDepthFBO[prevVolumetricFboId];

    if (useTemporalUpsampling == 1) {
        glActiveTextureARB(GL_TEXTURE0);
        prevVolumetricFBO->bindColorTexture(0);

        gpupTemporalBlend->bindGPUProgram();
        gpupTemporalBlend->setTextureToUniform(gpupTemporalBlend_texVolumetricPrevFrame, 0);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        curVolumetricFBO->enableRenderToColorAndDepth(0);
        curVolumetricFBO->saveAndSetViewPort();
        renderScreenQuad();
        curVolumetricFBO->restoreViewPort();
        glDisable(GL_BLEND);
        FrameBufferObject::disableRenderToColorDepth();
    } else {
        glActiveTextureARB(GL_TEXTURE2);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTextureARB(GL_TEXTURE1);
        prevVolumDepthFBO->bindColorTexture(0);
        glActiveTextureARB(GL_TEXTURE0);
        prevVolumetricFBO->bindColorTexture(0);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

        gpupTemporalUpsample->bindGPUProgram();
        gpupTemporalUpsample->setTextureToUniform(gpupTemporalUpsample_texVolumetricPrevFrame, 0);
        gpupTemporalUpsample->setTextureToUniform(gpupTemporalUpsample_texVolumDepthPrevFrame, 1);
        gpupTemporalUpsample->setTextureToUniform(gpupTemporalUpsample_texVolumDepthCurrFrame, 2);

        glUniformMatrix4fv(gpupTemporalUpsample_invVP, 1, false, invVP.toFloatPtr());
        glUniformMatrix4fv(gpupTemporalUpsample_prevInvVP, 1, false, gPrevInvVP.toFloatPtr());
        glUniform3fv(gpupTemporalUpsample_viewPos, 1, cameraPos.toFloatPtr());
        glUniform3fv(gpupTemporalUpsample_prevViewPos, 1, gPrevViewPos.toFloatPtr());
        glUniform2f(gpupTemporalUpsample_linearDepthParam, linearDepthProjectionA, linearDepthProjectionB);
        glUniformMatrix4fv(gpupTemporalUpsample_prevFrameVP, 1, false, gPrevVPMatrix.toFloatPtr());

        const float temporalUpSamplingBaseFrameTime = 1 / 30.0f;
        const float timeBasedMaxContribution =
            std::max(maxCurrentFrameContribution * (std::max(0.001f, gfElapsedTime) / temporalUpSamplingBaseFrameTime),
                     maxCurrentFrameContribution);
        glUniform1f(gpupTemporalUpsample_timeBasedMaxContribution, timeBasedMaxContribution);

        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_SRC_ALPHA);
        curVolumetricFBO->enableRenderToColorAndDepth(0);
        curVolumetricFBO->saveAndSetViewPort();
        renderScreenQuad();
        curVolumetricFBO->restoreViewPort();
        FrameBufferObject::disableRenderToColorDepth();
        glDisable(GL_BLEND);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

        glActiveTextureARB(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTextureARB(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTextureARB(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}

void renderBilateralBlurPass(const FrameBufferObject* curVolumetricFBO, const FrameBufferObject* curVolumDepthFBO) {
    if (volumetricBlur == 1) {
        lpTempHalfResColorFBO->enableRenderToColorAndDepth(0);
        lpTempHalfResColorFBO->saveAndSetViewPort();
        glActiveTextureARB(GL_TEXTURE1);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTextureARB(GL_TEXTURE0);
        curVolumetricFBO->bindColorTexture(0);
        gpupBilatDirBlur->bindGPUProgram();
        {
            Vector4 blurDirStep = Vector4(1.0f / float(curVolumetricFBO->getWidth()), 0.0f, 0.0f, 0.0f);
            glUniform4fv(gpupBilatDirBlur_blurDirStep, 1, blurDirStep.toFloatPtr());
            gpupBilatDirBlur->setTextureToUniform(gpupBilatDirBlur_textureSrc, 0);
        }
        renderScreenQuad();
        lpTempHalfResColorFBO->restoreViewPort();
        FrameBufferObject::disableRenderToColorDepth();

        curVolumetricFBO->enableRenderToColorAndDepth(0);
        curVolumetricFBO->saveAndSetViewPort();
        glActiveTextureARB(GL_TEXTURE1);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTextureARB(GL_TEXTURE0);
        lpTempHalfResColorFBO->bindColorTexture(0);
        gpupBilatDirBlur->bindGPUProgram();
        {
            Vector4 blurDirStep = Vector4(0.0f, 1.0f / float(curVolumetricFBO->getHeight()), 0.0f, 0.0f);
            glUniform4fv(gpupBilatDirBlur_blurDirStep, 1, blurDirStep.toFloatPtr());
            gpupBilatDirBlur->setTextureToUniform(gpupBilatDirBlur_textureSrc, 0);
        }
        renderScreenQuad();
        curVolumetricFBO->restoreViewPort();
        FrameBufferObject::disableRenderToColorDepth();
    } else if (volumetricBlur == 2) {
        lpTempHalfResColorFBO->enableRenderToColorAndDepth(0);
        lpTempHalfResColorFBO->saveAndSetViewPort();
        glActiveTextureARB(GL_TEXTURE1);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTextureARB(GL_TEXTURE0);
        curVolumetricFBO->bindColorTexture(0);
        gpupBilatDirBlur2->bindGPUProgram();
        {
            Vector4 blurDirStep = Vector4(1.0f / float(curVolumetricFBO->getWidth()), 0.0f, 0.0f, 0.0f);
            glUniform4fv(gpupBilatDirBlur2_blurDirStep, 1, blurDirStep.toFloatPtr());
            gpupBilatDirBlur2->setTextureToUniform(gpupBilatDirBlur2_textureSrc, 0);
            gpupBilatDirBlur2->setTextureToUniform(gpupBilatDirBlur2_textureDepth, 1);
        }
        renderScreenQuad();
        lpTempHalfResColorFBO->restoreViewPort();
        FrameBufferObject::disableRenderToColorDepth();

        curVolumetricFBO->enableRenderToColorAndDepth(0);
        curVolumetricFBO->saveAndSetViewPort();
        glActiveTextureARB(GL_TEXTURE1);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTextureARB(GL_TEXTURE0);
        lpTempHalfResColorFBO->bindColorTexture(0);
        gpupBilatDirBlur2->bindGPUProgram();
        {
            Vector4 blurDirStep = Vector4(0.0f, 1.0f / float(curVolumetricFBO->getHeight()), 0.0f, 0.0f);
            glUniform4fv(gpupBilatDirBlur2_blurDirStep, 1, blurDirStep.toFloatPtr());
            gpupBilatDirBlur2->setTextureToUniform(gpupBilatDirBlur2_textureSrc, 0);
            gpupBilatDirBlur2->setTextureToUniform(gpupBilatDirBlur2_textureDepth, 1);
        }
        renderScreenQuad();
        curVolumetricFBO->restoreViewPort();
        FrameBufferObject::disableRenderToColorDepth();
    }
}

void renderCompositePass(const FrameBufferObject* curVolumetricFBO) {
    glDepthMask(GL_FALSE);
    glDepthFunc(GL_ALWAYS);

    glDrawBuffer(GL_BACK);
    glReadBuffer(GL_BACK);
    glViewport(0, 0, (GLsizei)giWindowViewPortWidth, (GLsizei)giWindowViewPortHeight);
    glActiveTextureARB(GL_TEXTURE1);
    curVolumetricFBO->bindColorTexture(0);
    glActiveTextureARB(GL_TEXTURE0);
    lpMainFBO->bindColorTexture(0);
    gpupComposite->bindGPUProgram();
    gpupComposite->setTextureToUniform(gpupComposite_hdrLinTex, 0);
    gpupComposite->setTextureToUniform(gpupComposite_hdrVolTex, 1);
    renderScreenQuad();
    GPUProgram::unbindGPUProgram();

    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
}

void display() {
    if (gResizePending) {
        giWindowViewPortWidth = gPendingWidth;
        giWindowViewPortHeight = gPendingHeight;
        gfWindowViewPortWidth = float(gPendingWidth);
        gfWindowViewPortHeight = float(gPendingHeight);

        if (lpMainFBO != NULL) {
            createFBOs(giWindowViewPortWidth, giWindowViewPortHeight);
        }
        gPointLight.isDirty = true;
        gResizePending = false;
    }

    static float lfGlobalTime = 0;
    static bool sFirstFrame = true;
    if (sFirstFrame) {
        disableVSync();
        if (gStartFullscreen) {
            toggleFullscreen();
            gStartFullscreen = false;
        }
        sFirstFrame = false;
    }
    auto now = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> delta = now - gLastTime;
    gLastTime = now;
    gfElapsedTime = (float)delta.count();
    lfGlobalTime += gfElapsedTime;

    gFrameTimeHistory[gFrameTimeOffset] = (float)(delta.count() * 1000.0);
    gFrameTimeOffset = (gFrameTimeOffset + 1) % 120;

    gFrameCount++;
    gAccumTime += delta.count();
    if (gAccumTime >= 0.25) {
        gCurrentFPS = (float)(gFrameCount / gAccumTime);
        gCurrentFrameTimeMs = (float)((gAccumTime / gFrameCount) * 1000.0);
        gFrameCount = 0;
        gAccumTime = 0.0;

        char title[128];
        snprintf(title, sizeof(title), "Volumetric Dynamic Lights | FPS: %.1f (%.2f ms) | %dx%d | %s", gCurrentFPS,
                 gCurrentFrameTimeMs, giWindowViewPortWidth, giWindowViewPortHeight,
                 gIsFullscreen ? "Fullscreen" : "Windowed");
        glutSetWindowTitle(title);
    }

    gCamera.update(gfElapsedTime);

    const float mainViewNearDepth = 0.1f;
    const float mainViewFarDepth = 100.0f;
    const float linearDepthProjectionA = mainViewFarDepth / (mainViewFarDepth - mainViewNearDepth);
    const float linearDepthProjectionB =
        (-mainViewFarDepth * mainViewNearDepth) / (mainViewFarDepth - mainViewNearDepth);

    Matrix4 lViewMatrix;
    gCamera.getViewMatrix(lViewMatrix);
    gProjectionMatrix.setPerspective(gCamera.fov, gfWindowViewPortWidth / gfWindowViewPortHeight, mainViewNearDepth,
                                     mainViewFarDepth);
    Matrix4 lViewProjectionMatrix = gProjectionMatrix * lViewMatrix;
    Matrix4 invVP = lViewProjectionMatrix;
    invVP.inverse();

    Vector4 lightPosRad = gPointLight.getPositionAndRadius(lfGlobalTime);
    Vector4 lightColor = gPointLight.getColor();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(lViewProjectionMatrix.toFloatPtr());

    Vector3 lCameraPosition;
    gCamera.getPosition(lCameraPosition);

    // 1. Render Main Scene
    renderMainScenePass(lightPosRad, lightColor);

    // 2. Render Cube Shadow Map
    renderShadowMapPass(lightPosRad);

    Vector2 cubeShadowProjParam;
    {
        const float Near = 0.01f;
        const float Far = lightPosRad.w;
        cubeShadowProjParam.y = Far / (Far - Near);
        cubeShadowProjParam.x = Near * cubeShadowProjParam.y;
    }

    if (useTemporalUpsampling > 0) {
        currentVolumetricFboId = 1 - currentVolumetricFboId;
    }
    const FrameBufferObject* curVolumetricFBO = lpVolumetricFBO[currentVolumetricFboId];
    const FrameBufferObject* curVolumDepthFBO = lpHalfResDepthFBO[currentVolumetricFboId];

    // 3. Depth Downsample Pass
    renderDepthDownsamplePass(curVolumDepthFBO);

    // 4. Volumetric Light Raymarching Pass
    renderVolumetricLightPass(curVolumetricFBO, curVolumDepthFBO, invVP, lCameraPosition, lightPosRad, lightColor,
                              cubeShadowProjParam, linearDepthProjectionA, linearDepthProjectionB);

    // 5. Temporal Upsampling Pass
    renderTemporalUpsamplingPass(curVolumetricFBO, curVolumDepthFBO, invVP, lCameraPosition, linearDepthProjectionA,
                                 linearDepthProjectionB);

    // 6. Bilateral Edge-Aware Blur Pass
    renderBilateralBlurPass(curVolumetricFBO, curVolumDepthFBO);

    // 7. Composite Pass to Back Buffer
    renderCompositePass(curVolumetricFBO);

#if 0
    // Texture debug
    glPushAttrib(GL_VIEWPORT_BIT);
    glViewport(0, 0, 256, 256);
    
    glActiveTextureARB(GL_TEXTURE0);
    glEnable(GL_TEXTURE_2D);
    Texture::textureEnvMode(GL_REPLACE);
    //cubeShadow->bindVirtualColorMap();
    //cubeShadow->bindVirtualDepthMap();
    //lpVolumetricFBO[0]->bindColorTexture(0);
    //lpHalfResDepthFBO[0]->bindColorTexture(0);
    //lpTempHalfResColorFBO->bindColorTexture(0);
    renderScreenQuad();
    glPopAttrib();
#endif

    GLenum lGlError = glGetError();
    if (lGlError != GL_NO_ERROR) {
        printf("OpenGL error %d.\n", lGlError);
    }

#ifdef D_GPU_PERF
    glFinish();
#endif  // D_GPU_PERF

    // Render ImGui Interface & HUD Overlay
    renderImGui();

    glFlush();
    glutSwapBuffers();

    if (gBenchFrames > 0) {
        static int warmup = 30;
        if (warmup > 0) {
            warmup--;
        } else {
            gBenchFrameTimes.push_back(delta.count() * 1000.0);
            if ((int)gBenchFrameTimes.size() >= gBenchFrames) {
                double totalMs = 0.0;
                double minMs = 1e9;
                double maxMs = 0.0;
                for (double t : gBenchFrameTimes) {
                    totalMs += t;
                    if (t < minMs) minMs = t;
                    if (t > maxMs) maxMs = t;
                }
                double avgMs = totalMs / double(gBenchFrameTimes.size());
                double avgFps = 1000.0 / avgMs;
                printf(
                    "[BENCHMARK_RESULT] frames=%d res=%dx%d res_div=%d shadow_cache=%d avg_fps=%.2f avg_ms=%.2f "
                    "min_ms=%.2f max_ms=%.2f\n",
                    gBenchFrames, giWindowViewPortWidth, giWindowViewPortHeight, gVolumetricResDiv, (int)gShadowCache,
                    avgFps, avgMs, minMs, maxMs);
                if (!gDumpFramePath.empty()) {
                    if (gDumpFramePath.size() >= 4 && gDumpFramePath.substr(gDumpFramePath.size() - 4) == ".bmp") {
                        ImageBMP::captureAndSaveToDisk(gDumpFramePath.c_str(), 0, 0, giWindowViewPortWidth,
                                                       giWindowViewPortHeight);
                    } else {
                        captureAndSavePNG(gDumpFramePath.c_str(), giWindowViewPortWidth, giWindowViewPortHeight);
                    }
                    printf("[FRAME_DUMP] Saved frame to %s (%dx%d)\n", gDumpFramePath.c_str(), giWindowViewPortWidth,
                           giWindowViewPortHeight);
                }
                fflush(stdout);
                releaseData();
                exit(0);
            }
        }
    }

    glutPostRedisplay();

    // if(useTemporalNoise) // test reprojection
    {
        gPrevVPMatrix = lViewProjectionMatrix;
        gPrevInvVP = invVP;
        gPrevViewPos = lCameraPosition;
        gHistoryReset = false;
    }
}

void mouseMotion(int x, int y) {
    ImGui_ImplGLUT_MotionFunc(x, y);
    const ImGuiIO& io = ImGui::GetIO();
    if (gCamera.isGrabbed) {
        int centerX = giWindowViewPortWidth / 2;
        int centerY = giWindowViewPortHeight / 2;
        if (x == centerX && y == centerY) return;
        float dx = float(x - centerX);
        float dy = float(y - centerY);
        gCamera.processMouseDelta(dx, dy);
        glutWarpPointer(centerX, centerY);
    } else if (!io.WantCaptureMouse) {
        gCamera.onMouseMove(x, y);
    }
}

void mousePassiveMotion(int x, int y) {
    ImGui_ImplGLUT_MotionFunc(x, y);
    if (gCamera.isGrabbed) {
        int centerX = giWindowViewPortWidth / 2;
        int centerY = giWindowViewPortHeight / 2;
        if (x == centerX && y == centerY) return;
        float dx = float(x - centerX);
        float dy = float(y - centerY);
        gCamera.processMouseDelta(dx, dy);
        glutWarpPointer(centerX, centerY);
    }
}

void mouseButton(int button, int state, int x, int y) {
    ImGui_ImplGLUT_MouseFunc(button, state, x, y);
    const ImGuiIO& io = ImGui::GetIO();
    if (!io.WantCaptureMouse) {
        gCamera.onMouseButton(button, state, x, y);
    } else if (state == GLUT_UP) {
        gCamera.isDragging = false;
    }
}

void mouseWheel(int button, int dir, int x, int y) {
    ImGui_ImplGLUT_MouseWheelFunc(button, dir, x, y);
    const ImGuiIO& io = ImGui::GetIO();
    if (!io.WantCaptureMouse) {
        gCamera.onMouseWheel(dir);
    }
}

void keyboardSpecial(int key, int x, int y) {
    ImGui_ImplGLUT_SpecialFunc(key, x, y);
    if (key == GLUT_KEY_F11) {
        toggleFullscreen();
        return;
    }
    if (key == GLUT_KEY_F1) {
        gShowUI = !gShowUI;
        return;
    }
    if (glutGetModifiers() & GLUT_ACTIVE_SHIFT) {
        gCamera.setSprint(true);
    }
    switch (key) {
        case GLUT_KEY_UP:
            gCamera.setForward(true);
            break;
        case GLUT_KEY_DOWN:
            gCamera.setBackward(true);
            break;
        case GLUT_KEY_LEFT:
            gCamera.setLeft(true);
            break;
        case GLUT_KEY_RIGHT:
            gCamera.setRight(true);
            break;
    }
}

void keyboardSpecialUp(int key, int x, int y) {
    ImGui_ImplGLUT_SpecialUpFunc(key, x, y);
    if (!(glutGetModifiers() & GLUT_ACTIVE_SHIFT)) {
        gCamera.setSprint(false);
    }
    switch (key) {
        case GLUT_KEY_UP:
            gCamera.setForward(false);
            break;
        case GLUT_KEY_DOWN:
            gCamera.setBackward(false);
            break;
        case GLUT_KEY_LEFT:
            gCamera.setLeft(false);
            break;
        case GLUT_KEY_RIGHT:
            gCamera.setRight(false);
            break;
    }
}

void keyboardDown(unsigned char key, int x, int y) {
    ImGui_ImplGLUT_KeyboardFunc(key, x, y);
    const ImGuiIO& io = ImGui::GetIO();
    if (io.WantTextInput) return;

    if (key == 27) {  // ESC
        releaseData();
        exit(0);
    }
    if (key == 'f' || key == 'F') {
        toggleFullscreen();
        return;
    }
    if (key == 'h' || key == 'H') {
        gShowUI = !gShowUI;
        return;
    }
    if (key == 'p' || key == 'P') {
        static int sShotNum = 0;
        sShotNum++;
        char fnBack[64];
        snprintf(fnBack, sizeof(fnBack), "screenshot_%03d.png", sShotNum);
        captureAndSavePNG(fnBack, giWindowViewPortWidth, giWindowViewPortHeight);
        if (lpMainFBO) {
            char fnMain[64];
            snprintf(fnMain, sizeof(fnMain), "screenshot_%03d_mainfbo.png", sShotNum);
            dumpTexturePNG(fnMain, lpMainFBO->getColorTexture(0), lpMainFBO->getWidth(), lpMainFBO->getHeight());
        }
        if (lpVolumetricFBO[currentVolumetricFboId]) {
            char fnVol[64];
            snprintf(fnVol, sizeof(fnVol), "screenshot_%03d_volfbo.png", sShotNum);
            dumpTexturePNG(fnVol, lpVolumetricFBO[currentVolumetricFboId]->getColorTexture(0),
                           lpVolumetricFBO[currentVolumetricFboId]->getWidth(),
                           lpVolumetricFBO[currentVolumetricFboId]->getHeight());
        }
        int mainW = lpMainFBO ? (int)lpMainFBO->getWidth() : 0;
        int mainH = lpMainFBO ? (int)lpMainFBO->getHeight() : 0;
        const FrameBufferObject* curVol = lpVolumetricFBO[currentVolumetricFboId];
        int volW = curVol ? (int)curVol->getWidth() : 0;
        int volH = curVol ? (int)curVol->getHeight() : 0;
        printf("[SCREENSHOT %03d] Back=%dx%d, Main=%dx%d, Vol=%dx%d\n", sShotNum, (int)giWindowViewPortWidth,
               (int)giWindowViewPortHeight, mainW, mainH, volW, volH);
        fflush(stdout);
        return;
    }

    handleCameraMovementKey(key, true);

    switch (key) {
        case 'c':
        case 'C':
            gCamera.toggleGrab();
            break;
        case 't':
        case 'T':
            useTemporalUpsampling = (useTemporalUpsampling + 1) % 3;
            break;
        case 'b':
        case 'B':
            volumetricBlur = (volumetricBlur + 1) % 3;
            break;
        case 'n':
        case 'N':
            useTemporalNoise = !useTemporalNoise;
            break;
        case 'l':
        case 'L':
            gPointLight.toggleAnimated();
            break;
        case 'h':
        case 'H':
            gShowUI = !gShowUI;
            break;
        case 'f':
        case 'F':
            toggleFullscreen();
            break;
        case 'p':
        case 'P': {
            static int sShotNum = 0;
            char filename[64];
            snprintf(filename, sizeof(filename), "screenshot_%03d.png", ++sShotNum);
            captureAndSavePNG(filename, giWindowViewPortWidth, giWindowViewPortHeight);
            printf("Saved screenshot: %s (%dx%d)\n", filename, giWindowViewPortWidth, giWindowViewPortHeight);
            break;
        }
        case '-':
            maxCurrentFrameContribution = std::min(0.5f, maxCurrentFrameContribution + 0.05f);
            break;
        case '+':
            maxCurrentFrameContribution = std::max(0.05f, maxCurrentFrameContribution - 0.05f);
            break;
    }
}

void keyboardUp(unsigned char key, int x, int y) {
    ImGui_ImplGLUT_KeyboardUpFunc(key, x, y);
    handleCameraMovementKey(key, false);
}

void releaseData() {
    glDeleteTextures(1, &giRenderedTexture);
    glDeleteTextures(1, &giRedTexture);
    glDeleteTextures(1, &giDensityNoiseTexture);
    delete lpMainFBO;
    delete lpVolumetricFBO[0];
    delete lpVolumetricFBO[1];
    delete lpHalfResDepthFBO[0];
    delete lpHalfResDepthFBO[1];
    delete lpTempHalfResColorFBO;
    delete cubeShadow;
}

void initializeOpenGL() {
    glClearColor(0, 0, 0, 0);
    glClearDepth(1.0);
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CCW);
    glEnable(GL_DEPTH_TEST);

    glClientActiveTexture(GL_TEXTURE0);
    glGenTextures(1, &giRenderedTexture);
    glBindTexture(GL_TEXTURE_2D, giRenderedTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    std::vector<GLubyte> gTexture(8 * 8 * 3);
    for (int s = 0; s < 8; s++) {
        for (int t = 0; t < 8; t++) {
            int addr = (t * 8 + s) * 3;
            if (s % 2) {
                gTexture[addr] = 255 * (t % 5);
                gTexture[addr + 1] = 255 * (t % 5);
                gTexture[addr + 2] = 255 * (t % 5);
            } else {
                gTexture[addr] = 155 * (1 - t % 2) + 100;
                gTexture[addr + 1] = 155 * (1 - t % 2) + 100;
                gTexture[addr + 2] = 155 * (1 - t % 2) + 100;
            }
        }
    }
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 8, 8, 0, GL_RGB, GL_UNSIGNED_BYTE, gTexture.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    glGenTextures(1, &giRedTexture);
    glBindTexture(GL_TEXTURE_2D, giRedTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    std::vector<GLubyte> gRedTexture(3, 0);
    gRedTexture[1] = 255;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, gRedTexture.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    glClientActiveTexture(GL_TEXTURE0);
    glGenTextures(1, &giDensityNoiseTexture);
    glBindTexture(GL_TEXTURE_3D, giDensityNoiseTexture);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_REPEAT);
    gu3dNoiseTextureSize = 16;
    std::vector<GLubyte> densityNoiseTexture(gu3dNoiseTextureSize * gu3dNoiseTextureSize * gu3dNoiseTextureSize);
    for (unsigned int s = 0; s < gu3dNoiseTextureSize; s++) {
        for (unsigned int t = 0; t < gu3dNoiseTextureSize; t++) {
            for (unsigned int r = 0; r < gu3dNoiseTextureSize; r++) {
                int addr = r * gu3dNoiseTextureSize * gu3dNoiseTextureSize + t * gu3dNoiseTextureSize + s;
                float noise = rand01() * 0.9f + 0.1f;
                GLubyte ubNoise = GLubyte(noise * 255.0f);
                densityNoiseTexture[addr] = ubNoise;
            }
        }
    }
    glTexImage3D(GL_TEXTURE_3D, 0, GL_LUMINANCE8, gu3dNoiseTextureSize, gu3dNoiseTextureSize, gu3dNoiseTextureSize, 0,
                 GL_LUMINANCE, GL_UNSIGNED_BYTE, densityNoiseTexture.data());
    glBindTexture(GL_TEXTURE_3D, 0);

    glClientActiveTexture(GL_TEXTURE0);
    glGenTextures(1, &giRaymarchNoiseTexture);
    glBindTexture(GL_TEXTURE_2D, giRaymarchNoiseTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    gu2dNoiseTextureSize = 8;
    std::vector<GLubyte> gRayMarchNoiseTex(gu2dNoiseTextureSize * gu2dNoiseTextureSize);
    for (unsigned int s = 0; s < gu2dNoiseTextureSize; s++) {
        for (unsigned int t = 0; t < gu2dNoiseTextureSize; t++) {
            int addr = t * gu2dNoiseTextureSize + s;
            float noise = rand01();
            GLubyte ubNoise = GLubyte(noise * 255.0f);
            gRayMarchNoiseTex[addr] = ubNoise;
        }
    }
    glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE8, gu2dNoiseTextureSize, gu2dNoiseTextureSize, 0, GL_LUMINANCE,
                 GL_UNSIGNED_BYTE, gRayMarchNoiseTex.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    // Add
    std::vector<std::string> glslIncludedHeaders;
    glslIncludedHeaders.push_back(std::string("./Resources/Shaders/defines.glsl"));
    glslIncludedHeaders.push_back(std::string("./Resources/Shaders/depthFunc.glsl"));

    std::vector<std::string> glslDefines;
    if (depthAsRGBA) glslDefines.push_back(std::string("D_DEPTH_PACKED_AS_RGBA"));

    GPUProgramManager& gpupMan = GPUProgramManager::getInstance();
    gpupMan.setIncludedHeaderFiles(glslIncludedHeaders);
    gpupMan.setDefines(glslDefines);

    if (!gpupMan.loadGPUProgramFromDisk("Shader1", "./Resources/Shaders/Shader.vp", "./Resources/Shaders/Shader.fp")) {
        printf("Gpu program not found!");
    } else {
        gpupSurface = GPUProgramManager::getInstance().getGPUProgram("Shader1");
        gpupSurface_lightPosRad = gpupSurface->getUniformLocation("lightPosRad");
        gpupSurface_lightColor = gpupSurface->getUniformLocation("lightColor");
        gpupSurface_objectMat = gpupSurface->getUniformLocation("objectMat");
    }

    if (!gpupMan.loadGPUProgramFromDisk("VolPL", "./Resources/Shaders/VolumetricPointLight.vp",
                                        "./Resources/Shaders/VolumetricPointLight.fp")) {
        printf("Gpu program not found!");
    } else {
        gpupVolumetricPointLight = GPUProgramManager::getInstance().getGPUProgram("VolPL");
        gpupVolumetricPointLight_viewDepthTex = gpupVolumetricPointLight->getUniformLocation("viewDepthTex");
        gpupVolumetricPointLight_shadowCubeMapIndirectionTex =
            gpupVolumetricPointLight->getUniformLocation("shadowCubeMapIndirectionTex");
        gpupVolumetricPointLight_virtualShadowCubeMapTex =
            gpupVolumetricPointLight->getUniformLocation("virtualShadowCubeMapTex");
        gpupVolumetricPointLight_halfDepthTex = gpupVolumetricPointLight->getUniformLocation("halfDepthTex");
        gpupVolumetricPointLight_noise3dTex = gpupVolumetricPointLight->getUniformLocation("noise3dTex");
        gpupVolumetricPointLight_noise2dTex = gpupVolumetricPointLight->getUniformLocation("noise2dTex");
        gpupVolumetricPointLight_invVP = gpupVolumetricPointLight->getUniformLocation("invVP");
        gpupVolumetricPointLight_viewPos = gpupVolumetricPointLight->getUniformLocation("viewPos");
        gpupVolumetricPointLight_linearDepthParam = gpupVolumetricPointLight->getUniformLocation("linearDepthParam");
        gpupVolumetricPointLight_lightPosRad = gpupVolumetricPointLight->getUniformLocation("lightPosRad");
        gpupVolumetricPointLight_lightColor = gpupVolumetricPointLight->getUniformLocation("lightColor");
        gpupVolumetricPointLight_cubeShadowProjParam =
            gpupVolumetricPointLight->getUniformLocation("cubeShadowProjParam");
        gpupVolumetricPointLight_noiseTexturesSize = gpupVolumetricPointLight->getUniformLocation("noiseTexturesSize");
        gpupVolumetricPointLight_noiseOffset = gpupVolumetricPointLight->getUniformLocation("noiseOffset");
        gpupVolumetricPointLight_rtResolutionAndInv =
            gpupVolumetricPointLight->getUniformLocation("rtResolutionAndInv");
    }

    if (!gpupMan.loadGPUProgramFromDisk("Comp", "./Resources/Shaders/composite.vp",
                                        "./Resources/Shaders/composite.fp")) {
        printf("Gpu program not found!");
    } else {
        gpupComposite = GPUProgramManager::getInstance().getGPUProgram("Comp");
        gpupComposite_hdrLinTex = gpupComposite->getUniformLocation("hdrLinTex");
        gpupComposite_hdrVolTex = gpupComposite->getUniformLocation("hdrVolTex");
    }

    if (!gpupMan.loadGPUProgramFromDisk("dds", "./Resources/Shaders/depthDownSample.vp",
                                        "./Resources/Shaders/depthDownSample.fp")) {
        printf("Gpu program not found!");
    } else {
        gpupDepthDownSample = GPUProgramManager::getInstance().getGPUProgram("dds");
        gpupDepthDownSample_hiResDepthTex = gpupDepthDownSample->getUniformLocation("hiResDepthTex");
        gpupDepthDownSample_offsets = gpupDepthDownSample->getUniformLocation("offsets");
    }

    if (!gpupMan.loadGPUProgramFromDisk("bdb", "./Resources/Shaders/bilatDirBlur.vp",
                                        "./Resources/Shaders/bilatDirBlur.fp")) {
        printf("Gpu program not found!");
    } else {
        gpupBilatDirBlur = GPUProgramManager::getInstance().getGPUProgram("bdb");
        gpupBilatDirBlur_blurDirStep = gpupBilatDirBlur->getUniformLocation("blurDirStep");
        gpupBilatDirBlur_textureSrc = gpupBilatDirBlur->getUniformLocation("textureSrc");
    }

    if (!gpupMan.loadGPUProgramFromDisk("bdb2", "./Resources/Shaders/bilatDirBlur2.vp",
                                        "./Resources/Shaders/bilatDirBlur2.fp")) {
        printf("Gpu program not found!");
    } else {
        gpupBilatDirBlur2 = GPUProgramManager::getInstance().getGPUProgram("bdb2");
        gpupBilatDirBlur2_blurDirStep = gpupBilatDirBlur2->getUniformLocation("blurDirStep");
        gpupBilatDirBlur2_textureSrc = gpupBilatDirBlur2->getUniformLocation("textureSrc");
        gpupBilatDirBlur2_textureDepth = gpupBilatDirBlur2->getUniformLocation("textureDepth");
    }

    if (!gpupMan.loadGPUProgramFromDisk("tempBlnd", "./Resources/Shaders/temporalBlend.vp",
                                        "./Resources/Shaders/temporalBlend.fp")) {
        printf("Gpu program not found!");
    } else {
        gpupTemporalBlend = GPUProgramManager::getInstance().getGPUProgram("tempBlnd");
        gpupTemporalBlend_texVolumetricPrevFrame = gpupTemporalBlend->getUniformLocation("texVolumetricPrevFrame");
    }
    if (!gpupMan.loadGPUProgramFromDisk("tempUps", "./Resources/Shaders/temporalUpsampling.vp",
                                        "./Resources/Shaders/temporalUpsampling.fp")) {
        printf("Gpu program not found!");
    } else {
        gpupTemporalUpsample = GPUProgramManager::getInstance().getGPUProgram("tempUps");
        gpupTemporalUpsample_texVolumetricPrevFrame =
            gpupTemporalUpsample->getUniformLocation("texVolumetricPrevFrame");
        gpupTemporalUpsample_texVolumDepthPrevFrame =
            gpupTemporalUpsample->getUniformLocation("texVolumDepthPrevFrame");
        gpupTemporalUpsample_texVolumDepthCurrFrame =
            gpupTemporalUpsample->getUniformLocation("texVolumDepthCurrFrame");

        gpupTemporalUpsample_viewPos = gpupTemporalUpsample->getUniformLocation("viewPos");
        gpupTemporalUpsample_prevViewPos = gpupTemporalUpsample->getUniformLocation("prevViewPos");
        gpupTemporalUpsample_linearDepthParam = gpupTemporalUpsample->getUniformLocation("linearDepthParam");
        gpupTemporalUpsample_invVP = gpupTemporalUpsample->getUniformLocation("invVP");
        gpupTemporalUpsample_prevInvVP = gpupTemporalUpsample->getUniformLocation("prevInvVP");
        gpupTemporalUpsample_prevFrameVP = gpupTemporalUpsample->getUniformLocation("prevFrameVP");

        gpupTemporalUpsample_timeBasedMaxContribution =
            gpupTemporalUpsample->getUniformLocation("timeBasedMaxContribution");
    }

    createFBOs(giWindowViewPortWidth, giWindowViewPortHeight);

    const unsigned int cubeShadowRes = 256;
    rebuildCubeShadow(cubeShadowRes);
}

int main(int argc, char* argv[]) {
    bool startFullscreen = false;

    // Parse benchmark and configuration arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--fullscreen") == 0 || strcmp(argv[i], "-f") == 0) {
            startFullscreen = true;
        } else if (strcmp(argv[i], "--bench") == 0 && i + 1 < argc) {
            gBenchFrames = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) {
            giWindowViewPortWidth = atoi(argv[++i]);
            gfWindowViewPortWidth = float(giWindowViewPortWidth);
        } else if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) {
            giWindowViewPortHeight = atoi(argv[++i]);
            gfWindowViewPortHeight = float(giWindowViewPortHeight);
        } else if (strcmp(argv[i], "--res-div") == 0 && i + 1 < argc) {
            gVolumetricResDiv = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--shadow-cache") == 0 && i + 1 < argc) {
            gShadowCache = (atoi(argv[++i]) != 0);
        } else if (strcmp(argv[i], "--moving-light") == 0 && i + 1 < argc) {
            gPointLight.setAnimated(atoi(argv[++i]) != 0);
        } else if (strcmp(argv[i], "--taa") == 0 && i + 1 < argc) {
            useTemporalUpsampling = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--blur") == 0 && i + 1 < argc) {
            volumetricBlur = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--dump-frame") == 0 && i + 1 < argc) {
            gDumpFramePath = argv[++i];
        }
    }

    // Disable VSync and enable GPU performance enhancements
    setenv("vblank_mode", "0", 1);
    setenv("__GL_SYNC_TO_VBLANK", "0", 1);
    setenv("mesa_glthread", "true", 1);

    glutInit(&argc, argv);

    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(giWindowViewPortWidth, giWindowViewPortHeight);
    glutCreateWindow("Volumetric Dynamic Lights");

    gStartFullscreen = startFullscreen;

    GLenum err = glewInit();
    if (err != GLEW_OK) {
        printf("Error: %s\n", glewGetErrorString(err));
    }

    disableVSync();

    // Initialize Dear ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();

    ImGui_ImplGLUT_Init();
    ImGui_ImplOpenGL2_Init();

    // Register Callbacks
    glutReshapeFunc(reshape);
    glutDisplayFunc(display);
    glutIdleFunc(idle);
    glutSpecialFunc(keyboardSpecial);
    glutSpecialUpFunc(keyboardSpecialUp);
    glutKeyboardFunc(keyboardDown);
    glutKeyboardUpFunc(keyboardUp);
    glutMotionFunc(mouseMotion);
    glutPassiveMotionFunc(mousePassiveMotion);
    glutMouseFunc(mouseButton);
    glutMouseWheelFunc(mouseWheel);

    printf("%s\n", argv[0]);

    printf("Shading language version: %s\n", glGetString(GL_SHADING_LANGUAGE_VERSION));

    printf("GL_VENDOR    : %s\n", glGetString(GL_VENDOR));
    printf("GL_RENDERER  : %s\n", glGetString(GL_RENDERER));
    printf("GL_VERSION   : %s\n", glGetString(GL_VERSION));
    printf("GL_EXTENSIONS: %s\n", glGetString(GL_EXTENSIONS));

    gfElapsedTime = 0.0f;
    gPrevVPMatrix.identity();

    initializeOpenGL();

    gCamera.reset(Vector3(-4.0f, 1.0f, 3.0f), 0.0f, 0.0f);
    gLastTime = std::chrono::high_resolution_clock::now();
    glutMainLoop();

    // ImGui cleanup
    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplGLUT_Shutdown();
    ImGui::DestroyContext();

    return 0;
}

/*
 INTEL HD 3000 Extensions

 GL_ARB_transpose_matrix
 GL_ARB_vertex_program
 GL_ARB_vertex_blend
 GL_ARB_window_pos
 GL_ARB_shader_objects
 GL_ARB_vertex_shader
 GL_ARB_shading_language_100
 GL_EXT_multi_draw_arrays
 GL_EXT_clip_volume_hint
 GL_EXT_rescale_normal
 GL_EXT_draw_range_elements
 GL_EXT_fog_coord
 GL_EXT_gpu_program_parameters
 GL_EXT_geometry_shader4
 GL_EXT_transform_feedback
 GL_APPLE_client_storage
 GL_APPLE_specular_vector
 GL_APPLE_transform_hint
 GL_APPLE_packed_pixels
 GL_APPLE_fence
 GL_APPLE_vertex_array_object
 GL_APPLE_vertex_program_evaluators
 GL_APPLE_element_array
 GL_APPLE_flush_render
 GL_APPLE_aux_depth_stencil
 GL_NV_texgen_reflection
 GL_NV_light_max_exponent
 GL_IBM_rasterpos_clip
 GL_SGIS_generate_mipmap
 GL_ARB_point_parameters
 GL_ARB_texture_env_crossbar
 GL_ARB_texture_border_clamp
 GL_ARB_multitexture
 GL_ARB_texture_env_add
 GL_ARB_texture_cube_map
 GL_ARB_texture_env_dot3
 GL_ARB_multisample
 GL_ARB_texture_env_combine
 GL_ARB_texture_compression
 GL_ARB_texture_mirrored_repeat
 GL_ARB_shadow
 GL_ARB_depth_texture
 GL_ARB_fragment_program
 GL_ARB_fragment_program_shadow
 GL_ARB_fragment_shader
 GL_ARB_occlusion_query
 GL_ARB_point_sprite
 GL_ARB_texture_non_power_of_two
 GL_ARB_vertex_buffer_object
 GL_ARB_pixel_buffer_object
 GL_ARB_draw_buffers
 GL_ARB_color_buffer_float
 GL_ARB_half_float_vertex
 GL_ARB_texture_rg
 GL_ARB_texture_compression_rgtc
 GL_ARB_framebuffer_object
 GL_EXT_draw_buffers2
 GL_EXT_framebuffer_object
 GL_EXT_framebuffer_blit
 GL_EXT_framebuffer_multisample
 GL_EXT_texture_rectangle
 GL_ARB_texture_rectangle
 GL_EXT_texture_env_add
 GL_EXT_blend_color
 GL_EXT_blend_minmax
 GL_EXT_blend_subtract
 GL_EXT_texture_lod_bias
 GL_EXT_abgr
 GL_EXT_bgra
 GL_EXT_stencil_wrap
 GL_EXT_texture_filter_anisotropic
 GL_EXT_separate_specular_color
 GL_EXT_secondary_color
 GL_EXT_blend_func_separate
 GL_EXT_shadow_funcs
 GL_EXT_stencil_two_side
 GL_EXT_texture_compression_s3tc
 GL_EXT_texture_compression_dxt1
 GL_EXT_texture_sRGB
 GL_EXT_blend_equation_separate
 GL_EXT_packed_depth_stencil
 GL_EXT_framebuffer_sRGB
 GL_EXT_provoking_vertex
 GL_APPLE_flush_buffer_range
 GL_APPLE_ycbcr_422
 GL_APPLE_rgb_422
 GL_APPLE_vertex_array_range
 GL_APPLE_texture_range
 GL_APPLE_float_pixels
 GL_ATI_texture_float
 GL_ARB_texture_float
 GL_ARB_half_float_pixel
 GL_APPLE_pixel_buffer
 GL_APPLE_object_purgeable
 GL_NV_blend_square
 GL_NV_fog_distance
 GL_NV_conditional_render
 GL_ATI_texture_env_combine3 GL_ATI_separate_stencil
 GL_SGIS_texture_edge_clamp
 GL_SGIS_texture_lod
 GL_EXT_texture_array
 GL_EXT_vertex_array_bgra
 GL_ARB_instanced_arrays
 GL_ARB_depth_buffer_float
 */
