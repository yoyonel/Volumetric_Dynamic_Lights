#include "core/Config.h"

#include <cstdlib>
#include <cstring>

AppConfig gConfig;

bool AppConfig::parseCommandLine(int argc, const char* const argv[]) {
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--fullscreen") == 0 || strcmp(argv[i], "-f") == 0) {
            startFullscreen = true;
        } else if (strcmp(argv[i], "--bench") == 0 && i + 1 < argc) {
            benchFrames = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) {
            viewportWidth = atoi(argv[++i]);
            fViewportWidth = float(viewportWidth);
            windowWidth = viewportWidth;
            savedWindowWidth = viewportWidth;
        } else if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) {
            viewportHeight = atoi(argv[++i]);
            fViewportHeight = float(viewportHeight);
            windowHeight = viewportHeight;
            savedWindowHeight = viewportHeight;
        } else if (strcmp(argv[i], "--res-div") == 0 && i + 1 < argc) {
            resolutionDivider = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--shadow-cache") == 0 && i + 1 < argc) {
            shadowCache = (atoi(argv[++i]) != 0);
        } else if (strcmp(argv[i], "--taa") == 0 && i + 1 < argc) {
            useTAA = (atoi(argv[++i]) != 0);
        } else if (strcmp(argv[i], "--blur") == 0 && i + 1 < argc) {
            useBlur = (atoi(argv[++i]) != 0);
        } else if (strcmp(argv[i], "--volumetric") == 0 && i + 1 < argc) {
            useVolumetric = (atoi(argv[++i]) != 0);
        } else if ((strcmp(argv[i], "--noise") == 0 || strcmp(argv[i], "--temporal-noise") == 0) && i + 1 < argc) {
            useTemporalNoise = (atoi(argv[++i]) != 0);
        } else if (strcmp(argv[i], "--moving-light") == 0 && i + 1 < argc) {
            movingLight = (atoi(argv[++i]) != 0);
        } else if (strcmp(argv[i], "--no-ui") == 0) {
            showUI = false;
        } else if (strcmp(argv[i], "--ui") == 0 && i + 1 < argc) {
            showUI = (atoi(argv[++i]) != 0);
        } else if (strcmp(argv[i], "--no-hud") == 0) {
            showHUD = false;
        } else if (strcmp(argv[i], "--hud") == 0 && i + 1 < argc) {
            showHUD = (atoi(argv[++i]) != 0);
        } else if (strcmp(argv[i], "--dump-frame") == 0 && i + 1 < argc) {
            dumpFramePath = argv[++i];
        }
    }
    return true;
}
