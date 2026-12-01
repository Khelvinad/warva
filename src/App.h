#pragma once

#include "Input.h"
#include "Renderer.h"
#include "World.h"

struct GLFWwindow;

namespace warva {

class App {
public:
    App() = default;
    ~App();

    App(const App&) = delete;
    App& operator=(const App&) = delete;

    int run();

private:
    void shutdown();
    void updateTitle(double fps);
    void toggleFullscreen();

    GLFWwindow* window_ = nullptr;
    Input input_;
    World world_;
    Renderer renderer_;
    bool fullscreen_ = false;
    bool f11Down_ = false;
    bool escapeDown_ = false;
    bool restartDown_ = false;
    bool enterDown_ = false;
    bool animatedBackground_ = true;
    int menuPage_ = 1; // 0: gameplay, 1: title, 2: credits, 3: settings, 4: character select
};

} // namespace warva
