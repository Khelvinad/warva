#pragma once

#include "Input.h"
#include "Audio.h"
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
    void beginIntroduction();
    void advanceIntroduction();
    void appendNameCharacter(unsigned int character);

    GLFWwindow* window_ = nullptr;
    Input input_;
    World world_;
    Renderer renderer_;
    PlayerProfile profile_;
    Introduction introduction_;
    bool fullscreen_ = false;
    bool f11Down_ = false;
    bool escapeDown_ = false;
    bool restartDown_ = false;
    bool enterDown_ = false;
    bool saveDown_ = false;
    bool animatedBackground_ = true;
    int volume_ = 65;
    Page page_ = Page::Title;
};

} // namespace warva
