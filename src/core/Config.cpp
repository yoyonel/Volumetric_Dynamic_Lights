#include "core/Config.h"

#include <cstdlib>
#include <cstring>

AppConfig gConfig;

bool AppConfig::parseCommandLine(int argc, const char* const argv[]) {
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--fullscreen") == 0 || strcmp(argv[i], "-f") == 0) {
            startFullscreen = true;
        } else if (strcmp(argv[i], "--bench") == 0 && i + 1 < argc) {
            benchFrames = static_cast<int>(std::strtol(argv[++i], nullptr, 10));
        } else if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) {
            viewportWidth = static_cast<int>(std::strtol(argv[++i], nullptr, 10));
            fViewportWidth = static_cast<float>(viewportWidth);
            windowWidth = viewportWidth;
            savedWindowWidth = viewportWidth;
        } else if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) {
            viewportHeight = static_cast<int>(std::strtol(argv[++i], nullptr, 10));
            fViewportHeight = static_cast<float>(viewportHeight);
            windowHeight = viewportHeight;
            savedWindowHeight = viewportHeight;
        } else if (strcmp(argv[i], "--res-div") == 0 && i + 1 < argc) {
            resolutionDivider = static_cast<int>(std::strtol(argv[++i], nullptr, 10));
        } else if (strcmp(argv[i], "--shadow-cache") == 0 && i + 1 < argc) {
            shadowCache = (std::strtol(argv[++i], nullptr, 10) != 0);
        } else if (strcmp(argv[i], "--taa") == 0 && i + 1 < argc) {
            useTAA = (std::strtol(argv[++i], nullptr, 10) != 0);
        } else if (strcmp(argv[i], "--blur") == 0 && i + 1 < argc) {
            useBlur = (std::strtol(argv[++i], nullptr, 10) != 0);
        } else if (strcmp(argv[i], "--volumetric") == 0 && i + 1 < argc) {
            useVolumetric = (std::strtol(argv[++i], nullptr, 10) != 0);
        } else if ((strcmp(argv[i], "--noise") == 0 || strcmp(argv[i], "--temporal-noise") == 0) && i + 1 < argc) {
            useTemporalNoise = (std::strtol(argv[++i], nullptr, 10) != 0);
        } else if (strcmp(argv[i], "--moving-light") == 0 && i + 1 < argc) {
            movingLight = (std::strtol(argv[++i], nullptr, 10) != 0);
        } else if (strcmp(argv[i], "--no-ui") == 0) {
            showUI = false;
        } else if (strcmp(argv[i], "--ui") == 0 && i + 1 < argc) {
            showUI = (std::strtol(argv[++i], nullptr, 10) != 0);
        } else if (strcmp(argv[i], "--no-hud") == 0) {
            showHUD = false;
        } else if (strcmp(argv[i], "--hud") == 0 && i + 1 < argc) {
            showHUD = (std::strtol(argv[++i], nullptr, 10) != 0);
        } else if (strcmp(argv[i], "--dump-frame") == 0 && i + 1 < argc) {
            dumpFramePath = argv[++i];
        }
    }
    return true;
}
