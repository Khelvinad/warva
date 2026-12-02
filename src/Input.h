#pragma once

#include "Iso.h"

#include <GLFW/glfw3.h>

namespace warva {

// Polls GLFW input once per rendered frame. Clicks are edge-triggered and are
// consumed by gameplay; hold duration is exposed for future hold-to-clean
// interactions (WV-020).
class Input {
public:
    void attach(GLFWwindow* window);

    void beginFrame();
    void endFrame();

    bool consumeClick();
    bool consumeInteract(){bool v=interact_;interact_=false;return v;}
    bool consumeReturn(){bool v=return_;return_=false;return v;}
    int consumeSlot(){int v=slot_;slot_=-1;return v;}
    bool mouseDown() const;
    double holdDuration() const;

    // Mouse position mapped from window coordinates into the 1280x720 virtual
    // space, including letterbox offsets.
    ScreenPoint mouseVirtual() const;

    // Screen-space movement axis from WASD/arrow keys: x right, y down.
    ScreenPoint moveAxis() const { return moveAxis_; }
    bool sprint() const { return sprint_; }

private:
    GLFWwindow* window_ = nullptr;
    double mouseX_ = 0.0;
    double mouseY_ = 0.0;
    int windowWidth_ = 1280;
    int windowHeight_ = 720;
    bool down_ = false;
    bool clicked_ = false;
    double pressTime_ = 0.0;
    ScreenPoint moveAxis_{0.0f, 0.0f};
    bool sprint_ = false;
    bool interact_=false,return_=false,eDown_=false,qDown_=false;
    int slot_=-1; bool slotDown_[4]{};
};

} // namespace warva
