#include "App.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>
#include <string>

namespace {

constexpr double kFixedStep = 1.0 / 60.0;
constexpr double kMaxFrameTime = 0.25;

void glfwErrorCallback(int code, const char* description) {
    std::fprintf(stderr, "GLFW error %d: %s\n", code, description);
}

} // namespace

namespace warva {

App::~App() {
    shutdown();
}

int App::run() {
    glfwSetErrorCallback(glfwErrorCallback);
    if (glfwInit() != GLFW_TRUE) {
        std::fprintf(stderr, "Failed to initialize GLFW\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    window_ = glfwCreateWindow(1280, 720, "WARVA", nullptr, nullptr);
    if (window_ == nullptr) {
        std::fprintf(stderr, "Failed to create the GLFW window\n");
        glfwTerminate();
        return 1;
    }

    glfwSetWindowSizeLimits(window_, 640, 360, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);

    if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) == 0) {
        std::fprintf(stderr, "Failed to load OpenGL functions with GLAD\n");
        shutdown();
        return 1;
    }

    std::printf("OpenGL %s | %s\n",
                reinterpret_cast<const char*>(glGetString(GL_VERSION)),
                reinterpret_cast<const char*>(glGetString(GL_RENDERER)));

    input_.attach(window_);
    profile_.load();
    glfwSetWindowUserPointer(window_, this);
    glfwSetCharCallback(window_, [](GLFWwindow* window, unsigned int character) {
        static_cast<App*>(glfwGetWindowUserPointer(window))->appendNameCharacter(character);
    });
    glfwSetKeyCallback(window_, [](GLFWwindow* window, int key, int, int action, int mods) {
        auto& app = *static_cast<App*>(glfwGetWindowUserPointer(window));
        if (app.page_ != Page::Introduction ||
            app.introduction_.beat != Introduction::Beat::Name) return;

        if (key == GLFW_KEY_BACKSPACE && (action == GLFW_PRESS || action == GLFW_REPEAT) &&
            !app.introduction_.name.empty()) {
            app.introduction_.name.pop_back();
            app.introduction_.nameRequired = false;
        }
        if (key == GLFW_KEY_V && action == GLFW_PRESS && (mods & (GLFW_MOD_CONTROL | GLFW_MOD_SUPER))) {
            if (const char* clipboard = glfwGetClipboardString(window)) {
                for (; *clipboard && app.introduction_.name.size() < PlayerProfile::maxNameLength;
                     ++clipboard) {
                    app.appendNameCharacter(static_cast<unsigned char>(*clipboard));
                }
            }
        }
    });

    std::string error;
    if (!renderer_.init(error)) {
        std::fprintf(stderr, "Renderer initialization failed: %s\n", error.c_str());
        shutdown();
        return 1;
    }

    // Opt-in render capture for checking the real OpenGL character-selection page.
    const char* capturePath=std::getenv("WARVA_PREVIEW_CAPTURE");
    if (capturePath && *capturePath) {
        page_ = Page::CharacterSelect;
        animatedBackground_ = false;
    }
    double lastTime = glfwGetTime();
    double accumulator = 0.0;
    double titleTimer = 0.0;
    int frames = 0;
    float backgroundTime = 0.0f;

    while (glfwWindowShouldClose(window_) == 0) {
        glfwPollEvents();

        const bool escape = glfwGetKey(window_, GLFW_KEY_ESCAPE) == GLFW_PRESS;
        const bool enter = glfwGetKey(window_, GLFW_KEY_ENTER) == GLFW_PRESS ||
                           glfwGetKey(window_, GLFW_KEY_KP_ENTER) == GLFW_PRESS;
        const bool creditsKey = glfwGetKey(window_, GLFW_KEY_C) == GLFW_PRESS;
        const bool helpKey = glfwGetKey(window_, GLFW_KEY_S) == GLFW_PRESS;
        if (escape && !escapeDown_) {
            if (page_ == Page::Shift) page_ = Page::Pause;
            else if (page_ == Page::Pause) page_ = Page::Shift;
            else if (page_ == Page::Title) glfwSetWindowShouldClose(window_, GLFW_TRUE);
            else if (page_ == Page::Introduction) page_ = Page::CharacterSelect;
            else page_ = Page::Title;
        }
        escapeDown_ = escape;
        const bool f11Now = glfwGetKey(window_, GLFW_KEY_F11) == GLFW_PRESS;
        if (f11Now && !f11Down_) toggleFullscreen();
        f11Down_ = f11Now;

        // After a finished shift the R key starts a fresh run without a detour
        // through the title screen.
        const bool restartNow = glfwGetKey(window_, GLFW_KEY_R) == GLFW_PRESS;
        if (restartNow && !restartDown_ && page_ == Page::Shift &&
            world_.result() != ShiftResult::Playing) {
            world_.restart();
            accumulator = 0.0;
        }
        restartDown_ = restartNow;
        auto edge = [&](int key, bool& previous) {
            const bool down = glfwGetKey(window_, key) == GLFW_PRESS;
            const bool fired = down && !previous; previous = down; return fired;
        };
        static bool pDown=false,wDown=false,tabDown=false,hDown=false;
        const bool buyP=edge(GLFW_KEY_P,pDown), buyW=edge(GLFW_KEY_W,wDown),
                   tab=edge(GLFW_KEY_TAB,tabDown), guide=edge(GLFW_KEY_H,hDown);
        if (page_ == Page::Shift) {
            if (buyP) world_.expand(true);
            if (buyW) world_.expand(false);
            if (tab) world_.toggleCamera();
        } else if (page_ == Page::Title && guide) page_ = Page::Guide;

        input_.beginFrame();

        const bool focused = glfwGetWindowAttrib(window_, GLFW_FOCUSED) == GLFW_TRUE;
        const double now = glfwGetTime();
        double frameTime = now - lastTime;
        lastTime = now;
        if (frameTime > kMaxFrameTime) frameTime = kMaxFrameTime;

        if (focused && animatedBackground_) backgroundTime += static_cast<float>(frameTime);
        if (focused) {
            if (page_ == Page::Shift) {
                world_.handleInput(input_);
            } else {
                const ScreenPoint mouse = input_.mouseVirtual();
                const auto inside = [&](float x,float y,float w,float h) {
                    return mouse.x>=x && mouse.x<=x+w && mouse.y>=y && mouse.y<=y+h;
                };
                const bool clicked = input_.consumeClick();
                const bool enterPressed = enter && !enterDown_;
                const Page currentPage = page_;
                if (clicked) {
                    if (currentPage == Page::Title) {
                        if (inside(310,633,660,38)) page_ = Page::Guide;
                        else if (inside(490,321,300,58)) page_ = Page::CharacterSelect;
                        else if (inside(490,397,300,58)) page_ = Page::Settings;
                        else if (inside(490,473,300,58)) page_ = Page::Credits;
                        else if (inside(490,549,300,58))
                            glfwSetWindowShouldClose(window_,GLFW_TRUE);
                    } else if (currentPage == Page::CharacterSelect) {
                        if (inside(260,155,340,406)) world_.selectPlayer(0);
                        else if (inside(680,155,340,406)) world_.selectPlayer(1);
                    } else if (currentPage == Page::Pause) {
                        if (inside(480,398,320,58)) page_ = Page::Shift;
                        else if (inside(480,478,320,58)) page_ = Page::Title;
                    } else if (currentPage == Page::Guide) {
                        if (inside(530,633,220,48)) page_ = Page::Title;
                    } else if (currentPage == Page::Settings || currentPage == Page::Credits) {
                        if (inside(530,633,220,48)) page_ = Page::Title;
                        else if (currentPage == Page::Settings && inside(408,393,464,58)) toggleFullscreen();
                        else if (currentPage == Page::Settings && inside(408,474,464,58))
                            animatedBackground_ = !animatedBackground_;
                    }
                }
                if (currentPage == Page::CharacterSelect) {
                    if (glfwGetKey(window_,GLFW_KEY_LEFT)==GLFW_PRESS || glfwGetKey(window_,GLFW_KEY_A)==GLFW_PRESS) world_.selectPlayer(0);
                    if (glfwGetKey(window_,GLFW_KEY_RIGHT)==GLFW_PRESS || glfwGetKey(window_,GLFW_KEY_D)==GLFW_PRESS) world_.selectPlayer(1);
                    if (enterPressed || (clicked && inside(480,590,320,60))) beginIntroduction();
                } else if (currentPage == Page::Introduction) {
                    introduction_.elapsed += static_cast<float>(frameTime);
                    introduction_.buttonHovered = inside(
                        Introduction::buttonX, Introduction::buttonY,
                        Introduction::buttonWidth, Introduction::buttonHeight);
                    if (enterPressed || (clicked && introduction_.buttonHovered)) advanceIntroduction();
                } else if (currentPage == Page::Pause && enterPressed) {
                    page_ = Page::Shift;
                } else if (page_ == Page::Title) {
                    if (enterPressed) page_ = Page::CharacterSelect;
                    else if (creditsKey) page_ = Page::Credits;
                    else if (helpKey) page_ = Page::Settings;
                }
            }
            if (page_ == Page::Shift) accumulator += frameTime;
            else accumulator = 0.0;
            const int previousServed = world_.served();
            const bool shiftWasPlaying = world_.result() == ShiftResult::Playing;
            while (page_ == Page::Shift && accumulator >= kFixedStep) {
                world_.update(static_cast<float>(kFixedStep));
                accumulator -= kFixedStep;
            }
            int earnedExp = (world_.served() - previousServed) * PlayerProfile::expPerOrder;
            if (shiftWasPlaying && world_.result() == ShiftResult::Won)
                earnedExp += PlayerProfile::expPerWin;
            if (earnedExp > 0) {
                profile_.addExp(earnedExp);
                profile_.save();
            }
        } else {
            // Pause the simulation when the window loses focus.
            accumulator = 0.0;
        }
        enterDown_ = enter;
        input_.endFrame();

        int framebufferWidth = 0;
        int framebufferHeight = 0;
        glfwGetFramebufferSize(window_, &framebufferWidth, &framebufferHeight);
        if (framebufferWidth > 0 && framebufferHeight > 0) {
            int menuHover = -1;
            const ScreenPoint mouse=input_.mouseVirtual();
            const auto inside=[&](float x,float y,float w,float h) {
                return mouse.x>=x && mouse.x<=x+w && mouse.y>=y && mouse.y<=y+h;
            };
            if (page_ == Page::Title) {
                if (inside(490,321,300,58)) menuHover=0;
                for (int i=0;i<3;++i)
                    if (inside(490,397+i*76.0f,300,58)) menuHover=i+1;
            } else if (page_ == Page::Settings) {
                if (inside(408,393,464,58)) menuHover=4;
                if (inside(408,474,464,58)) menuHover=5;
            }
            if (page_ != Page::Title && inside(530,633,220,48)) menuHover=6;
            renderer_.render(world_, profile_, introduction_, framebufferWidth,
                             framebufferHeight, page_, backgroundTime, menuHover,
                             fullscreen_, animatedBackground_);
        }
        if (capturePath && *capturePath && frames>=4 && framebufferWidth>0 && framebufferHeight>0) {
            std::vector<unsigned char> rgb(framebufferWidth*framebufferHeight*3);
            glPixelStorei(GL_PACK_ALIGNMENT,1);
            glReadPixels(0,0,framebufferWidth,framebufferHeight,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
            std::ofstream capture(capturePath,std::ios::binary);
            capture << "P6\n" << framebufferWidth << " " << framebufferHeight << "\n255\n";
            for (int y=framebufferHeight-1;y>=0;--y)
                capture.write(reinterpret_cast<const char*>(rgb.data()+y*framebufferWidth*3),framebufferWidth*3);
            if (!capture) std::fprintf(stderr,"Could not write preview capture\n");
            glfwSetWindowShouldClose(window_,GLFW_TRUE);
        }
        glfwSwapBuffers(window_);

        ++frames;
        titleTimer += frameTime;
        if (titleTimer >= 0.5) {
            updateTitle(static_cast<double>(frames) / titleTimer);
            frames = 0;
            titleTimer = 0.0;
        }
    }

    shutdown();
    return 0;
}

void App::beginIntroduction() {
    world_.newGame();
    introduction_ = {};
    introduction_.name = profile_.name;
    page_ = Page::Introduction;
}

void App::advanceIntroduction() {
    using Beat = Introduction::Beat;
    switch (introduction_.beat) {
    case Beat::Welcome:
        introduction_.beat = Beat::Name;
        break;
    case Beat::Name: {
        const std::string name = PlayerProfile::trimName(introduction_.name);
        if (name.empty()) {
            introduction_.nameRequired = true;
            return;
        }
        introduction_.name = name;
        introduction_.beat = Beat::Assignment;
        break;
    }
    case Beat::Assignment:
        introduction_.beat = Beat::Ready;
        break;
    case Beat::Ready:
        profile_.name = introduction_.name;
        profile_.save();
        page_ = Page::Shift;
        break;
    }
    introduction_.elapsed = 0.0f;
}

void App::appendNameCharacter(unsigned int character) {
    if (page_ != Page::Introduction || introduction_.beat != Introduction::Beat::Name ||
        introduction_.name.size() >= PlayerProfile::maxNameLength ||
        !PlayerProfile::acceptsNameCharacter(character)) return;
    introduction_.name.push_back(static_cast<char>(character));
    introduction_.nameRequired = false;
}

void App::shutdown() {
    if (window_ == nullptr) return;
    renderer_.shutdown();
    glfwDestroyWindow(window_);
    window_ = nullptr;
    glfwTerminate();
}

void App::updateTitle(double fps) {
    char title[128];
    std::snprintf(title, sizeof(title), "WARVA | Warung Java | %.0f FPS", fps);
    glfwSetWindowTitle(window_, title);
}

void App::toggleFullscreen() {
    if (window_ == nullptr) return;

    if (!fullscreen_) {
        GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        if (monitor == nullptr) return;
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        if (mode == nullptr) return;
        glfwSetWindowMonitor(window_, monitor, 0, 0, mode->width, mode->height,
                             mode->refreshRate);
        fullscreen_ = true;
    } else {
        glfwSetWindowMonitor(window_, nullptr, 100, 100, 1280, 720, 0);
        fullscreen_ = false;
    }
    glfwSwapInterval(1);
}

} // namespace warva
