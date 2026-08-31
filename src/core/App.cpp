#include "core/App.h"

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

#include "imgui.h"
#include "imgui_impl_glut.h"

static void glutDisplayWrapper() {
    App::getInstance().display();
}
static void glutReshapeWrapper(int w, int h) {
    App::getInstance().reshape(w, h);
}
static void glutIdleWrapper() {
    App::getInstance().idle();
}
static void glutKeyboardDownWrapper(unsigned char key, int x, int y) {
    App::getInstance().keyboardDown(key, x, y);
}
static void glutKeyboardUpWrapper(unsigned char key, int x, int y) {
    App::getInstance().keyboardUp(key, x, y);
}
static void glutSpecialWrapper(int key, int x, int y) {
    App::getInstance().keyboardSpecial(key, x, y);
}
static void glutSpecialUpWrapper(int key, int x, int y) {
    App::getInstance().keyboardSpecialUp(key, x, y);
}
static void glutMouseButtonWrapper(int button, int state, int x, int y) {
    App::getInstance().mouseButton(button, state, x, y);
}
static void glutMouseMotionWrapper(int x, int y) {
    App::getInstance().mouseMotion(x, y);
}
static void glutMousePassiveMotionWrapper(int x, int y) {
    App::getInstance().mousePassiveMotion(x, y);
}
static void glutMouseWheelWrapper(int button, int dir, int x, int y) {
    App::getInstance().mouseWheel(button, dir, x, y);
}
static void toggleFullscreenWrapper() {
    App::getInstance().toggleFullscreen();
}

App::App() = default;
App::~App() = default;

void App::disableVSync() {
#ifdef __linux__
    using PFNGLXSWAPINTERVALSGIPROC = int (*)(int);
    using PFNGLXSWAPINTERVALMESAPROC = int (*)(int);
    using PFNGLXSWAPINTERVALEXTPROC = void (*)(Display*, GLXDrawable, int);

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

void App::toggleFullscreen() {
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

void App::handleCameraMovementKey(unsigned char key, bool pressed) {
    if (gConfig.keyboardLayout == LAYOUT_AZERTY_FR) {
        switch (key) {
            case 'z':
            case 'Z':
                m_camera.setForward(pressed);
                break;
            case 's':
            case 'S':
                m_camera.setBackward(pressed);
                break;
            case 'q':
            case 'Q':
                m_camera.setLeft(pressed);
                break;
            case 'd':
            case 'D':
                m_camera.setRight(pressed);
                break;
            case 'a':
            case 'A':
                m_camera.setUp(pressed);
                break;
            case 'e':
            case 'E':
                m_camera.setDown(pressed);
                break;
            case ' ':
                m_camera.setUp(pressed);
                break;
            default:
                break;
        }
    } else {
        switch (key) {
            case 'w':
            case 'W':
                m_camera.setForward(pressed);
                break;
            case 's':
            case 'S':
                m_camera.setBackward(pressed);
                break;
            case 'a':
            case 'A':
                m_camera.setLeft(pressed);
                break;
            case 'd':
            case 'D':
                m_camera.setRight(pressed);
                break;
            case 'q':
            case 'Q':
                m_camera.setUp(pressed);
                break;
            case 'e':
            case 'E':
                m_camera.setDown(pressed);
                break;
            case ' ':
                m_camera.setUp(pressed);
                break;
            default:
                break;
        }
    }
}

void App::idle() {
    glutPostRedisplay();
}

void App::reshape(int w, int h) {
    if (w <= 0) w = 1;
    if (h <= 0) h = 1;

    gConfig.pendingWidth = w;
    gConfig.pendingHeight = h;
    gConfig.resizePending = true;

    ImGui_ImplGLUT_ReshapeFunc(w, h);
    glViewport(0, 0, static_cast<GLsizei>(w), static_cast<GLsizei>(h));
    disableVSync();
}

void App::display() {
    if (gConfig.resizePending) {
        gConfig.viewportWidth = gConfig.pendingWidth;
        gConfig.viewportHeight = gConfig.pendingHeight;
        gConfig.fViewportWidth = static_cast<float>(gConfig.pendingWidth);
        gConfig.fViewportHeight = static_cast<float>(gConfig.pendingHeight);

        gPipelineRenderer.createFBOs(gConfig.viewportWidth, gConfig.viewportHeight, gConfig.resolutionDivider);
        gPointLight.isDirty = true;
        gConfig.resizePending = false;
    }

    static auto sLastTime = std::chrono::high_resolution_clock::now();
    auto currentTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<float> elapsed = currentTime - sLastTime;
    sLastTime = currentTime;
    float dt = std::min(elapsed.count(), 0.1f);
    if (gConfig.benchFrames > 0 && !gConfig.dumpFramePath.empty()) {
        dt = 1.0f / 60.0f;  // Deterministic 60Hz step for golden reference validation
    }
    m_totalTime += dt;

    m_camera.update(dt);

    m_accumTime += dt;
    m_frameCount++;
    if (m_accumTime >= 0.25) {
        m_currentFPS = static_cast<float>(m_frameCount / m_accumTime);
        m_currentFrameTimeMs = static_cast<float>((m_accumTime / m_frameCount) * 1000.0);
        m_frameTimeHistory[m_frameTimeOffset] = m_currentFrameTimeMs;
        m_frameTimeOffset = (m_frameTimeOffset + 1) % 120;
        m_accumTime = 0.0;
        m_frameCount = 0;
    }

    if (gConfig.benchFrames > 0) {
        gConfig.benchFrameTimes.push_back(static_cast<double>(dt * 1000.0f));
    }

    // Pipeline rendering
    FrameRenderParams renderParams{m_camera,
                                   gPointLights,
                                   MAX_SCENE_LIGHTS,
                                   m_totalTime,
                                   dt,
                                   {gConfig.viewportWidth, gConfig.viewportHeight},
                                   m_historyReset,
                                   gConfig.shadowCache,
                                   gConfig.shadowTimeSliceMode};
    gPipelineRenderer.renderPipeline(renderParams);

    // Ensure full viewport and default backbuffer before overlay / swap
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, gConfig.viewportWidth, gConfig.viewportHeight);

    // Dear ImGui UI rendering
    if (gConfig.showUI || gConfig.showHUD) {
        AppUI::render(gConfig, gPointLight, gPipelineRenderer, m_camera, m_currentFPS, m_currentFrameTimeMs,
                      m_frameTimeHistory, m_frameTimeOffset, toggleFullscreenWrapper);
    }

    // Single-frame Dump for Golden Verification
    if (!gConfig.dumpFramePath.empty() && gConfig.benchFrames > 0 &&
        gConfig.benchFrameTimes.size() == static_cast<size_t>(gConfig.benchFrames)) {
        PipelineRenderer::captureScreenshotPNG(gConfig.dumpFramePath.c_str(), gConfig.viewportWidth,
                                               gConfig.viewportHeight);
        printf("Saved golden test frame to %s (%dx%d)\n", gConfig.dumpFramePath.c_str(), gConfig.viewportWidth,
               gConfig.viewportHeight);
        fflush(stdout);
    }

    glutSwapBuffers();

    // Benchmark completion
    if (gConfig.benchFrames > 0 && gConfig.benchFrameTimes.size() >= static_cast<size_t>(gConfig.benchFrames)) {
        double sum = std::accumulate(gConfig.benchFrameTimes.begin(), gConfig.benchFrameTimes.end(), 0.0);
        double avgMs = sum / static_cast<double>(gConfig.benchFrameTimes.size());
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

void App::mouseMotion(int x, int y) {
    ImGui_ImplGLUT_MotionFunc(x, y);
    const ImGuiIO& io = ImGui::GetIO();
    if (m_camera.isGrabbed) {
        int centerX = gConfig.viewportWidth / 2;
        int centerY = gConfig.viewportHeight / 2;
        if (x == centerX && y == centerY) return;
        float dx = static_cast<float>(x - centerX);
        float dy = static_cast<float>(y - centerY);
        m_camera.processMouseDelta(dx, dy);
        glutWarpPointer(centerX, centerY);
    } else if (!io.WantCaptureMouse) {
        m_camera.onMouseMove(x, y);
    }
}

void App::mousePassiveMotion(int x, int y) {
    ImGui_ImplGLUT_MotionFunc(x, y);
    if (m_camera.isGrabbed) {
        int centerX = gConfig.viewportWidth / 2;
        int centerY = gConfig.viewportHeight / 2;
        if (x == centerX && y == centerY) return;
        float dx = static_cast<float>(x - centerX);
        float dy = static_cast<float>(y - centerY);
        m_camera.processMouseDelta(dx, dy);
        glutWarpPointer(centerX, centerY);
    }
}

void App::mouseButton(int button, int state, int x, int y) {
    ImGui_ImplGLUT_MouseFunc(button, state, x, y);
    const ImGuiIO& io = ImGui::GetIO();
    if (!io.WantCaptureMouse) {
        m_camera.onMouseButton(button, state, x, y);
    }
}

void App::mouseWheel(int button, int dir, int x, int y) {
    ImGui_ImplGLUT_MouseWheelFunc(button, dir, x, y);
    const ImGuiIO& io = ImGui::GetIO();
    if (!io.WantCaptureMouse) {
        m_camera.onMouseWheel(dir);
    }
}

void App::keyboardSpecial(int key, int x, int y) {
    ImGui_ImplGLUT_SpecialFunc(key, x, y);
    switch (key) {
        case GLUT_KEY_F11:
            toggleFullscreen();
            break;
        case GLUT_KEY_F1:
            gConfig.showUI = !gConfig.showUI;
            break;
        default:
            break;
    }
}

void App::keyboardSpecialUp(int key, int x, int y) {
    ImGui_ImplGLUT_SpecialUpFunc(key, x, y);
}

void App::keyboardDown(unsigned char key, int x, int y) {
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
            m_camera.toggleGrab();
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
        default:
            break;
    }
}

void App::keyboardUp(unsigned char key, int x, int y) {
    ImGui_ImplGLUT_KeyboardUpFunc(key, x, y);
    handleCameraMovementKey(key, false);
}

int App::run(int argc, char* argv[]) {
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
    glutReshapeFunc(glutReshapeWrapper);
    glutDisplayFunc(glutDisplayWrapper);
    glutIdleFunc(glutIdleWrapper);
    glutSpecialFunc(glutSpecialWrapper);
    glutSpecialUpFunc(glutSpecialUpWrapper);
    glutKeyboardFunc(glutKeyboardDownWrapper);
    glutKeyboardUpFunc(glutKeyboardUpWrapper);
    glutMotionFunc(glutMouseMotionWrapper);
    glutPassiveMotionFunc(glutMousePassiveMotionWrapper);
    glutMouseFunc(glutMouseButtonWrapper);
    glutMouseWheelFunc(glutMouseWheelWrapper);

    gPipelineRenderer.init();
    gPipelineRenderer.useTemporalUpsampling = gConfig.useTAA ? 2 : 0;
    gPipelineRenderer.volumetricBlur = gConfig.useBlur ? 2 : 0;
    gPipelineRenderer.useTemporalNoise = gConfig.useTemporalNoise;
    gPointLight.setAnimated(gConfig.movingLight);
    gPipelineRenderer.createFBOs(gConfig.viewportWidth, gConfig.viewportHeight, gConfig.resolutionDivider);
    gPipelineRenderer.rebuildCubeShadow(256);

    m_camera.reset(Vector3(-4.0f, 1.0f, 3.0f), 0.0f, 0.0f);

    if (gConfig.startFullscreen) {
        toggleFullscreen();
    }

    glutMainLoop();

    AppUI::shutdown();
    gPipelineRenderer.shutdown();

    return 0;
}
