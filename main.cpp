//
//  main.cpp
//  Volumetric Dynamic Lights - Modernized & Modular Architecture
//

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <numeric>
#include <vector>

#ifdef __linux__
#include <GL/glew.h>

#include <GL/freeglut.h>
#include <GL/glut.h>
#include <GL/glx.h>
#else
#include <glew/glew.h>

#include <glut/glut.h>
#endif

#include "AppUI.h"
#include "Camera3D.h"
#include "Config.h"
#include "PipelineRenderer.h"
#include "Scene.h"
#include "imgui.h"
#include "imgui_impl_glut.h"

// Camera
Camera3D gCamera;

// FPS & Timing
static float gCurrentFPS = 0.0f;
static float gCurrentFrameTimeMs = 0.0f;
static int gFrameCount = 0;
static double gAccumTime = 0.0;
static float gFrameTimeHistory[120] = {0};
static int gFrameTimeOffset = 0;
static auto gLastTime = std::chrono::high_resolution_clock::now();
static float gTotalTime = 0.0f;
static bool gHistoryReset = true;

static void disableVSync() {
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

static void toggleFullscreen() {
    glFinish();

    gConfig.isFullscreen = !gConfig.isFullscreen;
    if (gConfig.isFullscreen) {
        int curW = glutGet(GLUT_WINDOW_WIDTH);
        int curH = glutGet(GLUT_WINDOW_HEIGHT);
        int screenW = glutGet(GLUT_SCREEN_WIDTH);
        int screenH = glutGet(GLUT_SCREEN_HEIGHT);
        if (curW > 100 && curH > 100 && (curW != screenW || curH != screenH)) {
            gConfig.savedWindowWidth = curW;
            gConfig.savedWindowHeight = curH;
            gConfig.savedWindowPosX = glutGet(GLUT_WINDOW_X);
            gConfig.savedWindowPosY = glutGet(GLUT_WINDOW_Y);
        }
        glutFullScreen();
        printf("Switched to fullscreen (%dx%d)\n", screenW, screenH);
    } else {
        glutLeaveFullScreen();
        if (gConfig.savedWindowWidth <= 0) gConfig.savedWindowWidth = 1280;
        if (gConfig.savedWindowHeight <= 0) gConfig.savedWindowHeight = 720;
        glutReshapeWindow(gConfig.savedWindowWidth, gConfig.savedWindowHeight);
        glutPositionWindow(gConfig.savedWindowPosX, gConfig.savedWindowPosY);
        printf("Switched to windowed\n");
    }
    fflush(stdout);
    disableVSync();
}

static void handleCameraMovementKey(unsigned char key, bool pressed) {
    if (gConfig.keyboardLayout == LAYOUT_AZERTY_FR) {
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
                break;
            case 'e':
            case 'E':
                gCamera.setDown(pressed);
                break;
            case ' ':
                gCamera.setUp(pressed);
                break;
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
                break;
            case 'e':
            case 'E':
                gCamera.setDown(pressed);
                break;
            case ' ':
                gCamera.setUp(pressed);
                break;
        }
    }
}

void idle() {
    glutPostRedisplay();
}

void reshape(int w, int h) {
    if (w <= 0) w = 1;
    if (h <= 0) h = 1;

    gConfig.pendingWidth = w;
    gConfig.pendingHeight = h;
    gConfig.resizePending = true;

    ImGui_ImplGLUT_ReshapeFunc(w, h);
    glViewport(0, 0, (GLsizei)w, (GLsizei)h);
    disableVSync();
}

void display() {
    if (gConfig.resizePending) {
        gConfig.viewportWidth = gConfig.pendingWidth;
        gConfig.viewportHeight = gConfig.pendingHeight;
        gConfig.fViewportWidth = float(gConfig.pendingWidth);
        gConfig.fViewportHeight = float(gConfig.pendingHeight);

        gPipelineRenderer.createFBOs(gConfig.viewportWidth, gConfig.viewportHeight, gConfig.resolutionDivider);
        gPointLight.isDirty = true;
        gConfig.resizePending = false;
    }

    auto currentTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<float> elapsed = currentTime - gLastTime;
    gLastTime = currentTime;
    float dt = std::min(elapsed.count(), 0.1f);
    gTotalTime += dt;

    gCamera.update(dt);

    gAccumTime += dt;
    gFrameCount++;
    if (gAccumTime >= 0.25) {
        gCurrentFPS = float(gFrameCount / gAccumTime);
        gCurrentFrameTimeMs = float((gAccumTime / gFrameCount) * 1000.0);
        gFrameTimeHistory[gFrameTimeOffset] = gCurrentFrameTimeMs;
        gFrameTimeOffset = (gFrameTimeOffset + 1) % 120;
        gAccumTime = 0.0;
        gFrameCount = 0;
    }

    if (gConfig.benchFrames > 0) {
        gConfig.benchFrameTimes.push_back(double(dt * 1000.0f));
    }

    // Pipeline rendering
    gPipelineRenderer.renderPipeline(gCamera, gPointLight, gTotalTime, dt, gConfig.viewportWidth,
                                     gConfig.viewportHeight, gHistoryReset, gConfig.shadowCache,
                                     gConfig.shadowTimeSliceMode);

    // Dear ImGui UI rendering
    AppUI::render(gConfig, gPointLight, gPipelineRenderer, gCamera, gCurrentFPS, gCurrentFrameTimeMs, gFrameTimeHistory,
                  gFrameTimeOffset, toggleFullscreen);

    // Single-frame Dump for Golden Verification
    if (!gConfig.dumpFramePath.empty() && gConfig.benchFrames > 0 &&
        gConfig.benchFrameTimes.size() == size_t(gConfig.benchFrames)) {
        PipelineRenderer::captureScreenshotPNG(gConfig.dumpFramePath.c_str(), gConfig.viewportWidth,
                                               gConfig.viewportHeight);
        printf("Saved golden test frame to %s (%dx%d)\n", gConfig.dumpFramePath.c_str(), gConfig.viewportWidth,
               gConfig.viewportHeight);
        fflush(stdout);
    }

    glutSwapBuffers();

    // Benchmark completion
    if (gConfig.benchFrames > 0 && gConfig.benchFrameTimes.size() >= size_t(gConfig.benchFrames)) {
        double sum = std::accumulate(gConfig.benchFrameTimes.begin(), gConfig.benchFrameTimes.end(), 0.0);
        double avgMs = sum / double(gConfig.benchFrameTimes.size());
        double fps = 1000.0 / avgMs;
        printf("\n=== Benchmark Results (%zu frames) ===\n", gConfig.benchFrameTimes.size());
        printf("Average Frame Time: %.2f ms\n", avgMs);
        printf("Average Framerate : %.1f FPS\n", fps);
        printf("Resolution        : %dx%d (div=%d)\n", gConfig.viewportWidth, gConfig.viewportHeight,
               gConfig.resolutionDivider);
        printf("=======================================\n");
        fflush(stdout);
        exit(0);
    }
}

void mouseMotion(int x, int y) {
    ImGui_ImplGLUT_MotionFunc(x, y);
    const ImGuiIO& io = ImGui::GetIO();
    if (gCamera.isGrabbed) {
        int centerX = gConfig.viewportWidth / 2;
        int centerY = gConfig.viewportHeight / 2;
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
        int centerX = gConfig.viewportWidth / 2;
        int centerY = gConfig.viewportHeight / 2;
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
    }
}

void mouseWheel(int button, int dir, int x, int y) {
    (void)button;
    (void)x;
    (void)y;
    const ImGuiIO& io = ImGui::GetIO();
    if (!io.WantCaptureMouse) {
        gCamera.onMouseWheel(dir);
    }
}

void keyboardSpecial(int key, int x, int y) {
    ImGui_ImplGLUT_SpecialFunc(key, x, y);
    switch (key) {
        case GLUT_KEY_F11:
            toggleFullscreen();
            break;
        case GLUT_KEY_F1:
            gConfig.showUI = !gConfig.showUI;
            break;
    }
}

void keyboardSpecialUp(int key, int x, int y) {
    ImGui_ImplGLUT_SpecialUpFunc(key, x, y);
}

void keyboardDown(unsigned char key, int x, int y) {
    ImGui_ImplGLUT_KeyboardFunc(key, x, y);
    const ImGuiIO& io = ImGui::GetIO();

    if (key == 27) {  // ESC
        exit(0);
    }

    if (key == 'p' || key == 'P') {
        static int sShotNum = 0;
        char fnBack[64];
        snprintf(fnBack, sizeof(fnBack), "screenshot_%03d.png", ++sShotNum);
        PipelineRenderer::captureScreenshotPNG(fnBack, gConfig.viewportWidth, gConfig.viewportHeight);
        if (gPipelineRenderer.getMainFBO()) {
            char fnMain[64];
            snprintf(fnMain, sizeof(fnMain), "screenshot_%03d_mainfbo.png", sShotNum);
            PipelineRenderer::dumpTexturePNG(fnMain, gPipelineRenderer.getMainFBO()->getColorTexture(0),
                                             gPipelineRenderer.getMainFBO()->getWidth(),
                                             gPipelineRenderer.getMainFBO()->getHeight());
        }
        int curVolFboId = gPipelineRenderer.getCurrentVolumetricFboId();
        if (gPipelineRenderer.getVolumetricFBO(curVolFboId)) {
            char fnVol[64];
            snprintf(fnVol, sizeof(fnVol), "screenshot_%03d_volfbo.png", sShotNum);
            PipelineRenderer::dumpTexturePNG(fnVol, gPipelineRenderer.getVolumetricFBO(curVolFboId)->getColorTexture(0),
                                             gPipelineRenderer.getVolumetricFBO(curVolFboId)->getWidth(),
                                             gPipelineRenderer.getVolumetricFBO(curVolFboId)->getHeight());
        }
        printf("Saved screenshot %03d (Backbuffer, MainFBO, VolumetricFBO)\n", sShotNum);
        return;
    }

    if (io.WantCaptureKeyboard) return;

    handleCameraMovementKey(key, true);

    switch (key) {
        case 'c':
        case 'C':
            gCamera.toggleGrab();
            break;
        case 't':
        case 'T':
            gPipelineRenderer.useTemporalUpsampling = (gPipelineRenderer.useTemporalUpsampling + 1) % 3;
            break;
        case 'b':
        case 'B':
            gPipelineRenderer.volumetricBlur = (gPipelineRenderer.volumetricBlur + 1) % 3;
            break;
        case 'n':
        case 'N':
            gPipelineRenderer.useTemporalNoise = !gPipelineRenderer.useTemporalNoise;
            break;
        case 'l':
        case 'L':
            gPointLight.toggleAnimated();
            break;
        case 'h':
        case 'H':
            gConfig.showUI = !gConfig.showUI;
            break;
    }
}

void keyboardUp(unsigned char key, int x, int y) {
    ImGui_ImplGLUT_KeyboardUpFunc(key, x, y);
    handleCameraMovementKey(key, false);
}

int main(int argc, char* argv[]) {
    gConfig.parseCommandLine(argc, argv);

    // Disable VSync and enable GPU performance enhancements
    setenv("vblank_mode", "0", 1);
    setenv("__GL_SYNC_TO_VBLANK", "0", 1);
    setenv("mesa_glthread", "true", 1);

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(gConfig.viewportWidth, gConfig.viewportHeight);
    glutCreateWindow("Volumetric Dynamic Lights");

    GLenum err = glewInit();
    if (err != GLEW_OK) {
        printf("Error: %s\n", glewGetErrorString(err));
    }

    disableVSync();

    // Initialize Dear ImGui
    AppUI::init();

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

    gPipelineRenderer.init();
    gPipelineRenderer.useTemporalUpsampling = gConfig.useTAA ? 2 : 0;
    gPipelineRenderer.volumetricBlur = gConfig.useBlur ? 2 : 0;
    gPipelineRenderer.useTemporalNoise = gConfig.useTemporalNoise;
    gPointLight.setAnimated(gConfig.movingLight);
    gPipelineRenderer.createFBOs(gConfig.viewportWidth, gConfig.viewportHeight, gConfig.resolutionDivider);
    gPipelineRenderer.rebuildCubeShadow(256);

    gCamera.reset(Vector3(-4.0f, 1.0f, 3.0f), 0.0f, 0.0f);
    gLastTime = std::chrono::high_resolution_clock::now();

    if (gConfig.startFullscreen) {
        toggleFullscreen();
    }

    glutMainLoop();

    AppUI::shutdown();
    gPipelineRenderer.shutdown();

    return 0;
}
