#ifndef APP_UI_H
#define APP_UI_H

#include "Camera3D.h"
#include "Config.h"
#include "PipelineRenderer.h"
#include "Scene.h"

namespace AppUI {
void init();
void shutdown();

void render(AppConfig& config, PointLightState& light, PipelineRenderer& renderer, Camera3D& camera, float fps,
            float frameTimeMs, const float* frameTimeHistory, int frameTimeOffset, void (*toggleFullscreenCallback)());
}  // namespace AppUI

#endif  // APP_UI_H
