#ifndef APP_H
#define APP_H

#include "core/Config.h"
#include "pipeline/AppUI.h"
#include "pipeline/PipelineRenderer.h"
#include "scene/Camera3D.h"
#include "scene/Scene.h"

class App {
   public:
    static App& getInstance() {
        static App instance;
        return instance;
    }

    int run(int argc, char* argv[]);

    void display();
    void reshape(int w, int h);
    void idle();
    void keyboardDown(unsigned char key, int x, int y);
    void keyboardUp(unsigned char key, int x, int y);
    void keyboardSpecial(int key, int x, int y);
    void keyboardSpecialUp(int key, int x, int y);
    void mouseButton(int button, int state, int x, int y);
    void mouseMotion(int x, int y);
    void mousePassiveMotion(int x, int y);
    void mouseWheel(int button, int dir, int x, int y);

    void toggleFullscreen();

   private:
    App();
    ~App();

    void disableVSync();
    void handleCameraMovementKey(unsigned char key, bool pressed);

    Camera3D m_camera;
    float m_currentFPS = 0.0f;
    float m_currentFrameTimeMs = 0.0f;
    int m_frameCount = 0;
    double m_accumTime = 0.0;
    float m_frameTimeHistory[120] = {0};
    int m_frameTimeOffset = 0;
    float m_totalTime = 0.0f;
    bool m_historyReset = true;
};

#endif  // APP_H
