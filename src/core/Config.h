#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <vector>

enum KeyboardLayout { LAYOUT_AZERTY_FR = 0, LAYOUT_QWERTY_US = 1 };

struct AppConfig {
    // Window & Viewport
    int windowWidth = 1280;
    int windowHeight = 720;
    int viewportWidth = 1280;
    int viewportHeight = 720;
    float fViewportWidth = 1280.0f;
    float fViewportHeight = 720.0f;
    int savedWindowWidth = 1280;
    int savedWindowHeight = 720;
    int savedWindowPosX = 100;
    int savedWindowPosY = 100;
    bool isFullscreen = false;
    bool startFullscreen = false;
    bool resizePending = false;
    int pendingWidth = 1280;
    int pendingHeight = 720;

    // Quality & Performance
    int resolutionDivider = 2;  // 1=Full, 2=Half, 4=Quarter
    bool shadowCache = true;
    int shadowTimeSliceMode = 0;  // 0: 6 faces, 1: 3 faces, 2: 2 faces, 3: 1 face
    int cubeShadowResIndex = 2;   // 0: 64, 1: 128, 2: 256, 3: 512, 4: 1024
    bool useVolumetric = true;
    bool useBlur = true;
    bool useTAA = false;
    bool useTemporalNoise = true;
    bool movingLight = false;
    bool enableEarlyOut = true;
    bool depthAsRGBA = false;

    // UI & Controls
    bool showUI = true;
    bool showHUD = true;
    bool historyReset = true;
    int keyboardLayout = LAYOUT_AZERTY_FR;

    // Headless / Benchmark / Golden Test
    int benchFrames = 0;
    std::string dumpFramePath = "";
    std::vector<double> benchFrameTimes;

    // Methods
    bool parseCommandLine(int argc, const char* const argv[]);
};

extern AppConfig gConfig;

#endif  // CONFIG_H
