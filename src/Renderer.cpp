#define STB_TRUETYPE_IMPLEMENTATION
#include "Renderer.h"
#include "FoodIcons.h"
#include "HudIcons.h"
#include "TycoonUI.h"
#include "TycoonSave.h"
#include "EmbeddedAssets.h"
#include "CharacterRaster.h"
#include <stb/stb_image.h>

#include "Iso.h"

#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

namespace {

const char* kVertexShader = R"GLSL(
#version 330 core
layout (location = 0) in vec2 aPosition;
layout (location = 1) in vec2 aUV;
layout (location = 2) in vec4 aColor;

uniform mat4 uProjection;

out vec2 vUV;
out vec4 vColor;

void main() {
    gl_Position = uProjection * vec4(aPosition, 0.0, 1.0);
    vUV = aUV;
    vColor = aColor;
}
)GLSL";

const char* kFragmentShader = R"GLSL(
#version 330 core
in vec2 vUV;
in vec4 vColor;

uniform sampler2D uTexture;
uniform vec2 uPixelSize;
uniform int uPixelate;

out vec4 FragColor;

void main() {
    vec2 uv = vUV;
    if (uPixelate != 0) {
        uv = (floor(uv * uPixelSize) + 0.5) / uPixelSize;
    }
    FragColor = texture(uTexture, uv) * vColor;
}
)GLSL";

constexpr int kAtlasWidth = 256;
constexpr int kAtlasHeight = 128;
constexpr int kFontAtlasSize = 512;
constexpr float kFontBakeSize = 48.0f;
constexpr float kFontScale = 10.0f / kFontBakeSize;
constexpr int kSceneWidth = 1280;
constexpr int kSceneHeight = 720;
constexpr int kPixelBlock = 1;
constexpr float kPi = 3.14159265f;

std::string formatRupiah(int amount) {
    std::string digits = std::to_string(amount);
    for (std::size_t split = digits.size(); split > 3;) {
        split -= 3;
        digits.insert(split, 1, '.');
    }
    return "Rp" + digits;
}

struct RGB {
    unsigned char r = 255;
    unsigned char g = 255;
    unsigned char b = 255;
};

struct Canvas {
    int width = 0;
    int height = 0;
    std::vector<unsigned char> pixels;

    Canvas(int w, int h)
        : width(w), height(h),
          pixels(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4, 0) {}

    void put(int x, int y, const RGB& color, int alpha = 255) {
        if (x < 0 || y < 0 || x >= width || y >= height) return;
        const std::size_t index =
            (static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
             static_cast<std::size_t>(x)) * 4;
        pixels[index + 0] = color.r;
        pixels[index + 1] = color.g;
        pixels[index + 2] = color.b;
        pixels[index + 3] = static_cast<unsigned char>(alpha);
    }

    void rect(int x0, int y0, int x1, int y1, const RGB& color, int alpha = 255) {
        for (int y = y0; y < y1; ++y) {
            for (int x = x0; x < x1; ++x) {
                put(x, y, color, alpha);
            }
        }
    }
};

struct Outfit {
    RGB skin{};
    RGB hair{};
    RGB shirt{};
    RGB shirtShade{};
    RGB pants{};
    RGB shoes{};
    RGB accent{};
    RGB hijab{};
    RGB apron{};
    bool useHijab = false;
    bool peci = false;
    bool useApron = false;
    bool batik = false;
    bool curly = false;
    bool bag = false;
};

void drawCharacterSprite(Canvas& canvas, int ox, int oy, const Outfit& outfit,
                         int frame) {
    const RGB outline{30, 22, 18};
    const RGB eye{35, 28, 24};
    const RGB mouth{150, 90, 70};

    auto rect = [&](int x0, int y0, int x1, int y1, const RGB& color) {
        canvas.rect(ox + x0, oy + y0, ox + x1, oy + y1, color);
    };

    const int liftLeft = frame == 0 ? 2 : 0;
    const int liftRight = frame == 0 ? 0 : 2;

    // Legs and sandals.
    rect(10, 35, 15, 46 - liftLeft, outline);
    rect(17, 35, 22, 46 - liftRight, outline);
    rect(11, 36, 14, 45 - liftLeft, outfit.pants);
    rect(18, 36, 21, 45 - liftRight, outfit.pants);
    rect(9, 44 - liftLeft, 15, 47 - liftLeft, outfit.shoes);
    rect(17, 44 - liftRight, 22, 47 - liftRight, outfit.shoes);

    // Torso.
    rect(9, 21, 23, 37, outline);
    rect(10, 22, 22, 36, outfit.shirt);
    rect(19, 23, 22, 35, outfit.shirtShade);

    // Arms and hands.
    rect(6, 23, 10, 35, outline);
    rect(22, 23, 26, 35, outline);
    rect(7, 24, 9, 32, outfit.shirt);
    rect(23, 24, 25, 32, outfit.shirt);
    rect(7, 32, 9, 35, outfit.skin);
    rect(23, 32, 25, 35, outfit.skin);

    // Neck.
    rect(14, 19, 18, 23, outfit.skin);

    if (outfit.useHijab) {
        rect(8, 4, 24, 24, outline);
        rect(9, 5, 23, 23, outfit.hijab);
        rect(12, 9, 20, 20, outfit.skin);
        rect(13, 13, 15, 15, eye);
        rect(17, 13, 19, 15, eye);
        rect(13, 12, 15, 13, RGB{78, 60, 48});
        rect(17, 12, 19, 13, RGB{78, 60, 48});
        rect(15, 17, 18, 18, mouth);
        rect(7, 19, 12, 31, outline);
        rect(20, 19, 25, 31, outline);
        rect(8, 20, 12, 30, outfit.hijab);
        rect(20, 20, 24, 30, outfit.hijab);
        rect(11, 21, 13, 23, outfit.accent);
    } else {
        rect(9, 5, 23, 21, outline);
        rect(10, 6, 22, 20, outfit.skin);
        rect(9, 5, 23, 11, outfit.hair);
        rect(9, 9, 10, 15, outfit.hair);
        rect(22, 9, 23, 15, outfit.hair);
        if (outfit.curly) {
            rect(8, 4, 11, 8, outfit.hair);
            rect(13, 3, 17, 6, outfit.hair);
            rect(19, 4, 24, 8, outfit.hair);
        }
        rect(13, 13, 15, 15, eye);
        rect(17, 13, 19, 15, eye);
        rect(13, 12, 15, 13, outfit.hair);
        rect(17, 12, 19, 13, outfit.hair);
        rect(15, 17, 18, 18, mouth);
        if (outfit.peci) {
            rect(9, 3, 23, 10, outline);
            rect(10, 4, 22, 9, RGB{38, 34, 34});
            rect(10, 8, 22, 9, RGB{126, 96, 52});
        }
    }

    if (outfit.useApron) {
        rect(12, 24, 20, 35, outfit.apron);
        rect(12, 22, 14, 25, outfit.apron);
        rect(18, 22, 20, 25, outfit.apron);
        rect(13, 28, 19, 29, RGB{190, 178, 150});
        rect(10, 34, 22, 36, outfit.accent);
    }

    if (outfit.batik) {
        rect(12, 26, 13, 27, outfit.accent);
        rect(17, 24, 18, 25, outfit.accent);
        rect(19, 29, 20, 30, outfit.accent);
        rect(14, 32, 15, 33, outfit.accent);
        rect(11, 30, 12, 31, outfit.accent);
    }

    if (outfit.bag) {
        rect(22, 26, 27, 34, outline);
        rect(23, 27, 26, 33, outfit.accent);
        rect(23, 28, 26, 29, RGB{240, 220, 190});
    }
}

} // namespace

namespace warva {

Renderer::~Renderer() {
    shutdown();
}

bool Renderer::init(std::string& error) {
    if (!shader_.build(kVertexShader, kFragmentShader, error)) return false;

    projection_ = glm::ortho(0.0f, kVirtualWidth, kVirtualHeight, 0.0f, -1.0f, 1.0f);
    projectionLocation_ = shader_.uniformLocation("uProjection");
    textureLocation_ = shader_.uniformLocation("uTexture");
    pixelSizeLocation_ = shader_.uniformLocation("uPixelSize");
    pixelateLocation_ = shader_.uniformLocation("uPixelate");
    if (projectionLocation_ < 0 || textureLocation_ < 0 ||
        pixelSizeLocation_ < 0 || pixelateLocation_ < 0) {
        error = "shader is missing a required uniform";
        return false;
    }

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, uv)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, color)));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    if (!createAtlas(error)) return false;
    if (!createSceneTarget(error)) return false;
    if (!scene3d_.init(error)) return false;
    if (!createUiAssets(error)) return false;

    vertices_.reserve(16384);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    return true;
}

void Renderer::shutdown() {
    scene3d_.shutdown();
    if (sceneDepth_ != 0) {
        glDeleteRenderbuffers(1, &sceneDepth_);
        sceneDepth_ = 0;
    }
    characterTexture_.destroy();
    dialoguePortraits_.destroy();
    if (sceneFbo_ != 0) {
        glDeleteFramebuffers(1, &sceneFbo_);
        sceneFbo_ = 0;
    }
    if (sceneTexture_ != 0) {
        glDeleteTextures(1, &sceneTexture_);
        sceneTexture_ = 0;
    }
    if (vbo_ != 0) {
        glDeleteBuffers(1, &vbo_);
        vbo_ = 0;
    }
    if (vao_ != 0) {
        glDeleteVertexArrays(1, &vao_);
        vao_ = 0;
    }
    atlas_.destroy();
    titleFrame_.destroy();
    stbi_image_free(titleFrames_);
    stbi_image_free(titleDelays_);
    titleFrames_ = nullptr;
    titleDelays_ = nullptr;
    titleFrameCount_ = 0;
    titleFrameIndex_ = -1;
    titleDurationMs_ = 0;
    uiFont_.atlas.destroy();
    shader_.destroy();
}

bool Renderer::createAtlas(std::string& error) {
    Canvas canvas(kAtlasWidth, kAtlasHeight);

    // Solid white block used by colored quads. It sits in the gap between the
    // sprite row and the font glyphs.
    canvas.rect(0, 48, 8, 56, RGB{255, 255, 255});
    whiteUV_ = {4.5f / kAtlasWidth, 52.5f / kAtlasHeight};

    Outfit outfits[4];

    outfits[0].skin = RGB{214, 160, 120};
    outfits[0].hair = RGB{38, 28, 24};
    // WARVA staff silhouette follows the project brief: cream shirt,
    // deep-green apron, and a brick-red waist cloth.
    outfits[0].shirt = RGB{221, 205, 166};
    outfits[0].shirtShade = RGB{187, 167, 130};
    outfits[0].pants = RGB{67, 73, 62};
    outfits[0].shoes = RGB{58, 40, 28};
    outfits[0].accent = RGB{181, 70, 48};
    outfits[0].apron = RGB{50, 91, 65};
    outfits[0].useApron = true;

    outfits[1].skin = RGB{226, 178, 138};
    outfits[1].hair = RGB{30, 24, 22};
    outfits[1].shirt = RGB{178, 96, 112};
    outfits[1].shirtShade = RGB{150, 74, 90};
    outfits[1].pants = RGB{66, 48, 62};
    outfits[1].shoes = RGB{90, 62, 50};
    outfits[1].accent = RGB{236, 210, 170};
    outfits[1].hijab = RGB{232, 218, 190};
    outfits[1].useHijab = true;
    outfits[1].bag = true;

    outfits[2].skin = RGB{200, 148, 108};
    outfits[2].hair = RGB{30, 24, 22};
    outfits[2].shirt = RGB{112, 78, 46};
    outfits[2].shirtShade = RGB{90, 60, 35};
    outfits[2].pants = RGB{52, 42, 34};
    outfits[2].shoes = RGB{45, 35, 28};
    outfits[2].accent = RGB{226, 210, 170};
    outfits[2].apron = RGB{228, 216, 190};
    outfits[2].peci = true;
    outfits[2].useApron = true;
    outfits[2].batik = true;

    outfits[3].skin = RGB{190, 135, 95};
    outfits[3].hair = RGB{28, 22, 20};
    outfits[3].shirt = RGB{58, 92, 72};
    outfits[3].shirtShade = RGB{44, 72, 56};
    outfits[3].pants = RGB{54, 66, 88};
    outfits[3].shoes = RGB{40, 30, 24};
    outfits[3].accent = RGB{200, 180, 120};
    outfits[3].curly = true;

    for (int variant = 0; variant < 4; ++variant) {
        for (int frame = 0; frame < 2; ++frame) {
            const int ox = variant * 64 + frame * 32;
            drawCharacterSprite(canvas, ox, 0, outfits[variant], frame);
            characterUV_[variant][frame].topLeft = {
                static_cast<float>(ox) / kAtlasWidth,
                0.0f,
            };
            characterUV_[variant][frame].bottomRight = {
                static_cast<float>(ox + 32) / kAtlasWidth,
                48.0f / kAtlasHeight,
            };
        }
    }

    return atlas_.createRGBA(canvas.width, canvas.height, canvas.pixels.data(),
                             error);
}

bool Renderer::createUiAssets(std::string& error) {
    stbi_set_flip_vertically_on_load(0);
    int channels = 0;
    titleFrames_ = stbi_load_gif_from_memory(
        assets::titleLoop, static_cast<int>(assets::titleLoopSize),
        &titleDelays_, &titleWidth_, &titleHeight_, &titleFrameCount_,
        &channels, 4);
    if (!titleFrames_ || !titleDelays_ || titleFrameCount_ <= 0) {
        error = "Could not decode embedded start-screen animation";
        return false;
    }
    for (int i = 0; i < titleFrameCount_; ++i)
        titleDurationMs_ += std::max(1, titleDelays_[i]);
    if (!titleFrame_.createRGBA(titleWidth_, titleHeight_, titleFrames_, error))
        return false;
    titleFrameIndex_ = 0;
    int portraitWidth = 0;
    int portraitHeight = 0;
    unsigned char* portraits = stbi_load_from_memory(
        assets::dialoguePortraits, static_cast<int>(assets::dialoguePortraitsSize),
        &portraitWidth, &portraitHeight, &channels, 4);
    if (!portraits) {
        error = "Could not decode embedded dialogue portraits";
        return false;
    }
    const bool portraitsLoaded = dialoguePortraits_.createRGBA(
        portraitWidth, portraitHeight, portraits, error);
    stbi_image_free(portraits);
    if (!portraitsLoaded) return false;

    std::vector<unsigned char> coverage(kFontAtlasSize * kFontAtlasSize);
    if (stbtt_BakeFontBitmap(assets::uiFont, 0, kFontBakeSize, coverage.data(),
                           kFontAtlasSize, kFontAtlasSize, 32, 95, uiFont_.glyphs) <= 0) {
        error = "Could not bake embedded Pixelify Sans font";
        return false;
    }
    uiFont_.capHeight = -uiFont_.glyphs['H' - 32].yoff;
    std::vector<unsigned char> rgba(coverage.size() * 4, 255);
    for (std::size_t i = 0; i < coverage.size(); ++i)
        rgba[i * 4 + 3] = coverage[i];
    if (!uiFont_.atlas.createRGBA(kFontAtlasSize, kFontAtlasSize, rgba.data(), error)) return false;
    uiFont_.atlas.bind();
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D,0);
    return true;
}

bool Renderer::createSceneTarget(std::string& error) {
    glGenTextures(1, &sceneTexture_);
    if (sceneTexture_ == 0) {
        error = "glGenTextures failed for the scene target";
        return false;
    }

    glBindTexture(GL_TEXTURE_2D, sceneTexture_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kSceneWidth, kSceneHeight, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    // The 3D scene needs a real depth buffer; the texture alone only stores
    // colour. A renderbuffer keeps the extra allocation cheap and private.
    glGenRenderbuffers(1, &sceneDepth_);
    if (sceneDepth_ == 0) {
        error = "glGenRenderbuffers failed for the scene depth target";
        return false;
    }
    glBindRenderbuffer(GL_RENDERBUFFER, sceneDepth_);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, kSceneWidth,
                          kSceneHeight);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);

    glGenFramebuffers(1, &sceneFbo_);
    if (sceneFbo_ == 0) {
        error = "glGenFramebuffers failed";
        return false;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           sceneTexture_, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                              GL_RENDERBUFFER, sceneDepth_);
    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        error = "scene framebuffer is incomplete";
        return false;
    }
    return true;
}

void Renderer::render(const World& world, const PlayerProfile& profile,
                      const Introduction& introduction, int framebufferWidth,
                      int framebufferHeight, Page page, float uiTime,
                      int menuHover, bool fullscreen, bool animated, bool canContinue) {
    if (framebufferWidth <= 0 || framebufferHeight <= 0) return;
    beginFrame();
    vertices_.clear();
    uiFont_.vertices.clear();
    if (page == Page::Shift || page == Page::Introduction || page == Page::Build) {
        // The playable scene is a real perspective 3D render into the same
        // low-resolution target, so the pixel-art presentation is preserved.
        scene3d_.render(world, world.aspect());
        glDisable(GL_DEPTH_TEST);
    } else {
        const int moment = static_cast<int>(uiTime * 1000.0f) % titleDurationMs_;
        int frame = 0;
        int boundary = 0;
        for (; frame < titleFrameCount_ - 1; ++frame) {
            boundary += std::max(1, titleDelays_[frame]);
            if (moment < boundary) break;
        }
        if (frame != titleFrameIndex_) {
            const std::size_t frameBytes = static_cast<std::size_t>(titleWidth_) *
                                           titleHeight_ * 4;
            glBindTexture(GL_TEXTURE_2D, titleFrame_.id());
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, titleWidth_, titleHeight_,
                            GL_RGBA, GL_UNSIGNED_BYTE,
                            titleFrames_ + frameBytes * static_cast<std::size_t>(frame));
            titleFrameIndex_ = frame;
        }
        // GIF frame memory has its first row at v=0. The FBO presentation
        // quad alone needs v=1 at the top.
        pushQuadTL(0, 0, kVirtualWidth, kVirtualHeight, {1,1,1,1}, {0,0}, {1,1});
        flush(titleFrame_.id());
    }
    presentFrame(framebufferWidth, framebufferHeight);
    vertices_.clear();
    // UI is composed after scene pixelation at the actual window resolution.
    if (page == Page::Shift) {
        for (const Character& character : world.characters()) {
            if (!character.player) continue;
            const glm::mat4 viewProjection =
                world.camera().projection(world.aspect()) * world.camera().view();
            const glm::vec4 clip =
                viewProjection * glm::vec4(tileToWorld(character.position), 1.0f);
            if (clip.w > 0.001f) {
                const glm::vec3 ndc = glm::vec3(clip) / clip.w;
                const float screenX = (ndc.x * 0.5f + 0.5f) * kVirtualWidth;
                const float screenY = (1.0f - (ndc.y * 0.5f + 0.5f)) * kVirtualHeight;
                drawCharacterModel(world.playerChoice(), screenX, screenY, 35.0f,
                                   0.45f + character.heading, world.elapsed(),
                                   character.moving);
            }
            break;
        }
        // A screen-space atmosphere pass makes the time-of-day change readable
        // even on displays where the 3D lighting is subtle. Labels and HUD are
        // drawn after this veil so gameplay information stays crisp.
        const float phase = world.dayPhase();
        const float sunset = std::clamp((phase - 0.40f) / 0.22f, 0.0f, 1.0f) *
                             (1.0f - std::clamp((phase - 0.62f) / 0.18f, 0.0f, 1.0f));
        const float night = std::clamp((phase - 0.66f) / 0.18f, 0.0f, 1.0f);
        if (sunset > 0.0f)
            pushRect(0, 0, kVirtualWidth, kVirtualHeight,
                     {0.95f, 0.30f, 0.08f, 0.10f * sunset});
        if (night > 0.0f)
            pushRect(0, 0, kVirtualWidth, kVirtualHeight,
                     {0.025f, 0.055f, 0.18f, 0.46f * night});
        if (world.weather() == progression::Weather::Hujan)
            pushRect(0, 0, kVirtualWidth, kVirtualHeight,
                     {0.18f, 0.30f, 0.42f, 0.08f * world.rainIntensity()});
        else if (world.weather() == progression::Weather::Panas)
            pushRect(0, 0, kVirtualWidth, kVirtualHeight,
                     {1.0f, 0.52f, 0.12f, 0.045f * world.heatIntensity()});
        // Weather effects stay visible even while a short business event is active.
        if(world.weather()==progression::Weather::Hujan){
            const float alpha=0.18f+0.22f*world.rainIntensity();
            for(int i=0;i<65;++i){float x=std::fmod(float(i*173)+world.elapsed()*82.f,1280.f);float y=std::fmod(float(i*97)+world.elapsed()*270.f,720.f);pushLine(x,y,x-9,y+22,1.2f,{.70f,.84f,.94f,alpha});}
        } else if(world.weather()==progression::Weather::Panas){
            const float alpha=0.05f+0.06f*world.heatIntensity();
            for(int i=0;i<9;++i){float x=80.f+float(i)*143.f+std::sin(world.elapsed()+i)*18.f;float y=150.f+std::fmod(float(i*71)+world.elapsed()*18.f,420.f);pushLine(x,y,x+10.f,y-18.f,2.0f,{1.0f,.76f,.28f,alpha});}
        }
        drawWorldLabels(world);
        drawHud(world, profile);
    } else if (page == Page::Build) {
        drawBuild(world);
    } else if (page == Page::Introduction) {
        drawIntroduction(world.playerChoice(), introduction);
    } else if (page == Page::CharacterSelect) {
        drawCharacterSelect(world.playerChoice(), uiTime, animated);
    } else {
        drawTitlePage(page, uiTime, menuHover, fullscreen, animated, canContinue);
    }
    flushUi();
}



void Renderer::drawBuild(const World& world){
    using namespace build_ui;
    const glm::vec4 bg{.075f,.115f,.135f,1}, card{.105f,.166f,.18f,1}, cream{.99f,.94f,.80f,1}, muted{.67f,.77f,.73f,1}, edge{.31f,.44f,.42f,1}, gold{.98f,.73f,.38f,1}, green{.26f,.49f,.36f,1}, red{.93f,.42f,.34f,1}, disabled{.16f,.21f,.23f,1};

    if(world.managementOpen()){
        const auto& p=world.progress();
        pushRect(0,0,1280,720,bg);pushPanel(128,24,1152,696,card,edge);
        pushText(160,40,3.2f,cream,"MANAJEMEN USAHA",false);
        const auto balance="SALDO "+std::to_string(world.wallet())+" K";
        pushText(1100-textWidth(balance,2.5f),45,2.5f,gold,balance,false);
        pushText(160,86,2.1f,gold,"LEVEL USAHA "+std::to_string(p.level())+"  |  TOTAL DILAYANI "+std::to_string(p.served),false);
        pushText(160,115,1.8f,muted,p.special()?"MENU SPESIAL: KOPI GULA JAWA TERBUKA":"8 PESANAN UNTUK MEMBUKA MENU SPESIAL",false);
        for(int i=0;i<4;++i){float y=154+i*88.f;
            pushPanel(160,y,1100,y+65,bg,edge);pushText(178,y+8,2.2f,cream,progression::State::names[i],false);
            pushText(178,y+36,1.7f,muted,progression::State::desc[i],false);
            bool available=!p.owned(i)&&p.level()>=progression::State::requirements[i]&&world.wallet()>=progression::State::prices[i];
            pushPanel(805,y,1100,y+58,available?green:disabled,edge);
            auto label=p.owned(i)?std::string("DIMILIKI"):p.level()<progression::State::requirements[i]?"BUTUH LV "+std::to_string(progression::State::requirements[i]):"BELI "+std::to_string(progression::State::prices[i])+" K";
            pushText(825,y+18,2.1f,available?cream:muted,label,false);
        }
        pushText(160,474,1.8f,gold,"KARYAWAN",false);
        for(int role=0;role<3;++role){
            const float y=480.f+role*40.f;
            pushText(160,y+8,1.7f,cream,progression::State::staffNames[role],false);
            pushText(160,y+27,1.35f,muted,progression::State::staffDesc[role],false);
            const bool available=!p.staffOwned(role)&&world.wallet()>=progression::State::staffPrices[role];
            pushPanel(805,y,1100,y+38,available?green:disabled,edge);
            const std::string label=p.staffOwned(role)?"DIMILIKI":"HIRE "+std::to_string(progression::State::staffPrices[role])+" K";
            pushText(825,y+10,1.7f,available?cream:muted,label,false);
        }
        int regular=0;for(int i=1;i<12;++i)regular+=p.regular(i);
        pushText(160,620,1.35f,muted,"LOYAL "+std::to_string(regular)+"/11  |  TARGET "+std::to_string(world.coinTarget())+" K",false);
        pushText(160,630,1.9f,gold,world.buildMessage(),false);
        pushPanel(930,604,1100,650,green,edge);pushText(954,616,2.3f,cream,"KEMBALI",false);return;
    }

    if(world.supplierOpen()){
        const auto& e=world.inventory();
        pushRect(0,0,1280,720,bg);pushPanel(128,24,1152,696,card,edge);
        pushText(160,42,3.4f,cream,"SUPPLIER WARVA",false);
        auto cash="SALDO "+std::to_string(world.wallet())+" KOIN";
        pushText(1100-textWidth(cash,2.8f),48,2.8f,gold,cash,false);
        pushText(160,90,1.9f,muted,"Stok dibayar saat dibeli. Bahan dipakai saat mulai memasak.",false);
        pushText(175,125,1.8f,muted,"BAHAN",false);pushText(460,125,1.8f,muted,"STOK",false);pushText(615,125,1.8f,muted,"HARGA",false);
        for(int i=0;i<economy::count;++i){
            const float y=158+i*54.f;pushRect(160,y-2,1120,y+45,i%2?bg:card);
            pushText(175,y+11,2.5f,cream,economy::names[i],false);
            pushText(460,y+11,2.5f,e.stock[i]?cream:red,std::to_string(e.stock[i]),false);
            pushText(615,y+11,2.1f,gold,std::to_string(economy::prices[i])+" K",false);
            auto purchase=[&](float x,float x1,int q){bool ok=e.canBuy(i,q,world.wallet());pushPanel(x,y,x1,y+42,ok?green:disabled,edge);auto t="+"+std::to_string(q)+" / "+std::to_string(q*economy::prices[i])+" K";pushText((x+x1-textWidth(t,2.1f))*.5f,y+11,2.1f,ok?cream:muted,t,false);};
            purchase(765,910,1);purchase(930,1100,5);
        }
        std::string menu="MENU TERSEDIA "+std::to_string(e.availableMenus())+"/"+std::to_string(e.menuCount())+"  |  BELANJA "+std::to_string(e.prepPurchases)+" K";
        pushText(175,550,2.0f,gold,menu,false);
        if(e.last.day>0){auto t="HARI "+std::to_string(e.last.day)+"  LABA "+std::to_string(e.last.profit())+" K  |  BAHAN "+std::to_string(e.last.ingredients)+" K";pushText(175,579,1.9f,muted,t,false);}
        if(e.aidRecipe(world.wallet())>=0){pushPanel(930,550,1100,592,green,edge);pushText(946,563,1.9f,cream,"BANTUAN",false);}
        pushText(175,632,1.9f,cream,world.buildMessage(),false);
        pushPanel(930,604,1100,650,green,edge);pushText(954,616,2.3f,cream,"KEMBALI",false);
        return;
    }

    // The scene remains visible behind the left-hand workspace.
    pushRect(0,0,1280,70,bg);pushRect(0,68,1280,71,gold);
    pushText(24,13,3.0f,cream,"PERSIAPAN WARUNG",false);
    pushText(26,45,1.7f,muted,"BUILD 3D  /  HARI "+std::to_string(world.day()),false);
    auto balance="SALDO "+std::to_string(world.wallet())+" KOIN";
    pushText(1254-textWidth(balance,2.65f),22,2.65f,gold,balance,false);
    pushRect(900,70,1280,662,bg);pushRect(900,70,903,662,edge);
    const auto& l=world.layout();
    pushPanel(panelX,88,panelRight,196,card,edge);
    pushText(panelX+16,100,2.6f,cream,"FURNITUR",false);
    pushText(panelX+16,137,2.1f,muted,"MEJA "+std::to_string(l.tableCount())+" / "+std::to_string(l.tableCapacity()),false);
    for(int i=0;i<l.tableCapacity();++i)pushRect(panelX+16+i*31,170,panelX+39+i*31,181,i<l.tableCount()?gold:disabled);
    auto buttonDraw=[&](float y,const std::string& text,glm::vec4 fill,bool enabled){pushPanel(panelX,y,panelRight,y+buttonH,enabled?fill:disabled,edge);pushText(panelX+15,y+13,2.25f,enabled?cream:muted,text,false);};
    buttonDraw(buyY,"BELI MEJA  -25 KOIN",green,l.tableCount()<l.tableCapacity()&&world.wallet()>=tycoon::buyPrice);
    buttonDraw(sellY,"JUAL MEJA  +12 KOIN",{.48f,.29f,.23f,1},world.buildSelection()>=0&&l.tableCount()>1);
    buttonDraw(cancelY,"BATAL PILIHAN",card,world.buildSelection()!=-1);
    buttonDraw(394,"SUPPLIER / STOK  >",green,true);
    pushPanel(panelX,446,panelRight,474,card,edge);pushText(panelX+12,450,1.8f,gold,"PEGAWAI / UPGRADE  >",false);
    auto rateButton=[&](float y,bool car){pushPanel(panelX,y,panelRight,y+36,card,edge);auto t=std::string(car?"TARIF MOBIL ":"TARIF MOTOR ")+std::to_string(world.parkingRate(car))+" K  >";pushText(panelX+12,y+9,2.f,gold,t,false);};
    rateButton(478,false);rateButton(520,true);
    buttonDraw(openY,"BUKA WARUNG  >",green,world.canOpenBusiness());
    pushText(panelX+8,628,1.6f,muted,"ENTER: BUKA  |  ESC: MENU",false);
    pushRect(0,662,1280,720,bg);pushRect(0,662,1280,664,edge);
    const bool preview=world.buildPreviewShown();
    const auto status=preview?(world.buildPreviewError().empty()?std::string("POSISI VALID - KLIK / LEPAS UNTUK MEMINDAH"):world.buildPreviewError()):world.buildMessage();
    pushText(24,682,2.0f,preview?(world.buildPreviewError().empty()?glm::vec4{.48f,.91f,.65f,1}:red):gold,status,false);
    // Selected tabletop label uses the same camera as picking.
    int i=world.buildSelection();if(i>=0&&i<l.tableCount()){
        auto p=l.furniture[i];auto q=world.camera().project(tileToWorld({p.x,p.z},1.32f),world.aspect());
        if(onMap(q.x,q.y)&&q.y>96&&q.x>70&&q.x<830){
            const auto text="MEJA "+std::to_string(i+1);float w=textWidth(text,1.8f)+20;
            pushPanel(q.x-w*.5f,q.y-29,q.x+w*.5f,q.y-4,bg,gold);pushText(q.x-w*.5f+10,q.y-24,1.8f,gold,text,false);
        }
    }
}

void Renderer::drawCharacterModel(int choice, float cx, float footY, float scale,
                                  float yaw, float time, bool walking) {
    constexpr int width=128,height=192;
    const auto pixels=rasterCharacter(choice,width,height,yaw,time,walking);
    flush(atlas_.id());
    vertices_.clear(); // flush draws but does not consume the batch.
    if (!characterTexture_.id()) {
        std::string error;
        if (!characterTexture_.createRGBA(width,height,pixels.data(),error)) return;
    } else {
        glBindTexture(GL_TEXTURE_2D,characterTexture_.id());
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    }
    const float displayHeight=scale*2.65f;
    const float displayWidth=displayHeight*width/height;
    pushQuadTL(cx-displayWidth/2,footY-displayHeight+displayHeight*18/height,
               displayWidth,displayHeight,{1,1,1,1},{0,0},{1,1});
    flush(characterTexture_.id());
    vertices_.clear(); // Never redraw the character quad with the sprite atlas.

}

void Renderer::drawCharacterSelect(int selected, float time, bool animated) {
    const glm::vec4 cream{1,.95f,.78f,1};
    pushRect(0,0,1280,720,{.025f,.10f,.09f,.78f});
    auto label=[&](float cx,float y,float scale,const char* text) {
        pushText(cx-textWidth(text,scale)/2,y,scale,cream,text,false);
    };
    label(640,40,4.2f,"PILIH KARAKTER");
    label(640,100,2.0f,"Siapa yang jaga warung hari ini?");
    for (int i=0;i<2;++i) {
        const float x=260+i*420.0f;
        pushRect(x-4,151,x+344,565,i==selected?glm::vec4{.91f,.65f,.30f,1}:glm::vec4{.24f,.45f,.37f,1});
        pushRect(x,155,x+340,561,{.10f,.22f,.20f,1});
        pushDiamond(x+170,475,90,17,{.04f,.10f,.09f,1});
        drawCharacterModel(i,x+170,472,123,0.45f+(animated?std::sin(time*.6f)*.55f:0),time,false);
        label(x+170,495,3.5f,i==0?"BAPAK":"EMAK");
        label(x+170,535,1.8f,i==0?"Peci, kumis & sarung":"Jilbab, daster & apron");
    }
    pushRect(480,590,800,650,{.65f,.29f,.17f,1});
    label(640,605,3.0f,"LANJUT");
    label(640,677,1.8f,"A/D atau panah: pilih    Enter: lanjut    Esc: kembali");
}

void Renderer::drawIntroduction(int choice, const Introduction& introduction) {
    using Beat = Introduction::Beat;
    const glm::vec4 ink{.17f, .11f, .09f, 1};
    const glm::vec4 paper{.99f, .92f, .78f, 1};
    const glm::vec4 amber{.90f, .58f, .29f, 1};
    const glm::vec4 teal{.14f, .30f, .25f, 1};
    const glm::vec4 muted{.41f, .30f, .22f, 1};
    const glm::vec4 shadow{.08f, .06f, .05f, .75f};
    const bool isEmak = choice == 1;
    const bool askingName = introduction.beat == Beat::Name;
    const std::string speaker = isEmak ? "Emak Sri" : "Pak Darno";

    pushGradientRect(0, 0, kVirtualWidth, kVirtualHeight,
                     {.08f, .14f, .12f, .26f}, {.08f, .14f, .12f, .19f},
                     {.06f, .08f, .08f, .82f}, {.06f, .08f, .08f, .84f});
    flush(atlas_.id());
    vertices_.clear();

    // Each half of the portrait sheet is a transparent 2D bust.
    const float portraitU = isEmak ? .5f : 0.0f;
    pushQuadTL(72, 47, 438, 438, {1,1,1,1},
               {portraitU, 0}, {portraitU + .5f, 1});
    flush(dialoguePortraits_.id());
    vertices_.clear();

    pushRect(825, 48, 1152, 111, shadow);
    pushRect(825, 48, 829, 111, amber);
    pushText(847, 57, 2.0f, amber, "WARVA");
    pushText(847, 76, 3.0f, paper, "Sebelum warung buka");

    pushRect(111, 479, 1175, 675, shadow);
    pushRect(104, 473, 1168, 668, ink);
    pushRect(109, 477, 1163, 664, amber);
    pushRect(114, 482, 1158, 659, paper);
    pushRect(132, 432, 430, 484, ink);
    pushRect(136, 436, 426, 480, teal);
    pushRect(136, 436, 426, 439, amber);
    pushText(150, 445, 3.0f, paper, speaker, false);
    pushText(309, 450, 1.7f, amber, "PEMILIK WARVA", false);

    std::string firstLine;
    std::string secondLine;
    std::string button = "LANJUT";
    switch (introduction.beat) {
    case Beat::Welcome:
        firstLine = "Monggo, masuk! Kenalin, aku " + speaker + ".";
        secondLine = isEmak ? "Aku yang punya WARVA. Pas banget, nasinya baru matang."
                            : "Aku yang punya WARVA. Dulu warung ini cuma punya satu meja.";
        break;
    case Beat::Name:
        firstLine = "Kalau kamu, enaknya kupanggil siapa?";
        secondLine = "Kutulis namamu di papan staf, ya.";
        button = "PAKAI NAMA";
        break;
    case Beat::Assignment:
        firstLine = "Senang kenal kamu, " + introduction.name + "!";
        secondLine = "Bantu aku urus warung: awasi meja dan layani pelanggan.";
        break;
    case Beat::Ready:
        firstLine = "Saat muncul 'PESANAN!', klik pelanggannya untuk mengantar.";
        secondLine = "Jaga reputasi, kejar 100 koin. Yuk, buka warungnya!";
        button = "BUKA WARUNG";
        break;
    }
    pushText(148, 505, 3.2f, ink, firstLine, false);
    pushText(148, 538, 3.2f, ink, secondLine, false);
    pushLine(148, 585, 1129, 585, 1, {.68f, .47f, .31f, 1});

    if (askingName) {
        const float fieldX = 148;
        const bool showCaret = std::fmod(introduction.elapsed, 1.0f) < .65f;
        const glm::vec4 fieldBorder = introduction.nameRequired ? glm::vec4{.71f,.24f,.14f,1} : teal;
        pushRect(fieldX, 599, 691, 649, fieldBorder);
        pushRect(fieldX + 2, 601, 689, 647, {1,.97f,.88f,1});
        const std::string fieldText = introduction.name.empty() ? "Ketik nama kamu" : introduction.name;
        pushText(fieldX + 18, 613, 3.0f, introduction.name.empty() ? muted : ink,
                 fieldText, false);
        if (showCaret && !introduction.name.empty()) {
            const float caretX = fieldX + 20 + textWidth(introduction.name, 3.0f);
            pushRect(caretX, 610, caretX + 2, 637, teal);
        }
        const std::string hint = introduction.nameRequired ? "Isi nama dulu, ya."
            : std::to_string(introduction.name.size()) + "/" +
              std::to_string(PlayerProfile::maxNameLength) + " karakter";
        pushText(710, 616, 2.0f, introduction.nameRequired ? fieldBorder : muted, hint, false);
    } else {
        for (int i = 0; i < 4; ++i) {
            const float x = 148.0f + 24.0f * i;
            pushRect(x, 618, x + 16, 623,
                     i <= static_cast<int>(introduction.beat) ? teal : glm::vec4{.78f,.66f,.51f,1});
        }
        pushText(265, 613, 2.0f, muted, "Enter: lanjut    Esc: pilih karakter", false);
    }

    const float x = Introduction::buttonX;
    const float y = Introduction::buttonY;
    const float width = Introduction::buttonWidth;
    const float height = Introduction::buttonHeight;
    pushRect(x, y + 4, x + width, y + height, ink);
    pushRect(x, y, x + width, y + height - 4,
             introduction.buttonHovered ? glm::vec4{.22f,.41f,.32f,1} : teal);
    pushText(x + (width - textWidth(button, 3.0f)) * .5f,
             y + 10, 3.0f, paper, button, false);
}

void Renderer::drawTitlePage(Page page, float time, int hovered, bool fullscreen,
                             bool animated, bool canContinue) {
    const glm::vec4 cream{1.0f,0.96f,0.77f,1};
    const glm::vec4 ink{0.12f,0.20f,0.19f,1};
    const glm::vec4 mint{0.39f,0.69f,0.59f,1};
    const glm::vec4 gold{0.87f,0.62f,0.31f,1};
    auto centered = [&](float cx,float y,float size,const glm::vec4& color,
                        const std::string& text) {
        const float x=std::round(cx-textWidth(text,size)*0.5f);
        pushText(x,y,size,color,text,false);
        // A single glyph pass preserves the counters and spacing.
    };
    auto kawung = [&](float x,float y,float scale,const glm::vec4& color) {
        for (const glm::vec2& p : {glm::vec2{-3,-3},glm::vec2{3,-3},
                                  glm::vec2{-3,3},glm::vec2{3,3}}) {
            pushDiamond(x+p.x*scale,y+p.y*scale,3*scale,2*scale,color);
        }
        pushRect(x-scale,y-scale,x+scale,y+scale,cream);
    };
    auto board = [&](float x,float y,float w,float h,bool active) {
        auto capsule = [&](float bx,float by,float bw,float bh,
                           const glm::vec4& color) {
            // Six-pixel stairs instead of diagonal vector edges.
            pushRect(bx+18,by,bx+bw-18,by+bh,color);
            pushRect(bx+12,by+6,bx+bw-12,by+bh-6,color);
            pushRect(bx+6,by+12,bx+bw-6,by+bh-12,color);
            pushRect(bx,by+18,bx+bw,by+bh-18,color);
        };
        capsule(x-5,y+2,w+10,h+10,ink);
        capsule(x-2,y-3,w+4,h+6,cream);
        capsule(x+4,y+3,w-8,h-6,mint);
        capsule(x+8,y+7,w-16,h-14,
                active ? glm::vec4{0.63f,0.28f,0.19f,1}
                       : glm::vec4{0.13f,0.39f,0.35f,1});
        pushRect(x+22,y+5,x+w-22,y+8,{0.73f,0.89f,0.69f,1});
        pushRect(x+22,y+h-9,x+w-22,y+h-5,{0.07f,0.27f,0.26f,1});
        // Large woven end panels keep the label area clear.
        if (w <= 320) {
            for (float cx : {x+34,x+w-34}) {
                pushRect(cx-16,y+10,cx+16,y+h-10,ink);
                kawung(cx,y+h/2,2.0f,gold);
                pushRect(cx-18,y+12,cx-16,y+h-12,cream);
                pushRect(cx+16,y+12,cx+18,y+h-12,cream);
            }
        }
    };

    const auto logoStart = vertices_.size();
    const auto logoTextStart = uiFont_.vertices.size();
    // Original block-letter logo, with stepped outline and terracotta depth.
    // The letter pixels are geometry, so the mark is independent of UI fonts.
    const unsigned char letters[5][7]={
        {17,17,17,21,21,27,17}, // W
        {14,17,17,31,17,17,17}, // A
        {30,17,17,30,20,18,17}, // R
        {17,17,17,17,17,10,4},  // V
        {14,17,17,31,17,17,17}
    };
    auto logoLayer = [&](float dx,float dy,const glm::vec4& color) {
        for (int letter=0;letter<5;++letter)
            for (int row=0;row<7;++row)
                for (int col=0;col<5;++col)
                    if (letters[letter][row] & (1<<(4-col))) {
                        const float x=436+letter*84.0f+col*14.0f+dx;
                        const float y=104+row*14.0f+dy;
                        pushRect(x,y,x+14,y+14,color);
                    }
    };
    // Curved batik wings tuck behind the letters. Four-pixel strips keep
    // the flowing silhouette on the same pixel grid as the wordmark.
    auto clothTop = [](float t) {
        return std::round((150.0f-16.0f*t+20.0f*std::sin(t*6.28318f))/4)*4;
    };
    auto clothBottom = [&](float t) {
        return clothTop(t)+std::round((70.0f-12.0f*t+8.0f*std::sin(t*6.28318f))/4)*4;
    };
    // One continuous cloth spans behind the wordmark and joins both ends.
    // Its shallow drape meets the wings at their exact top and bottom edges.
    for (int x=448;x<832;x+=4) {
        const float t=(x-448)/384.0f;
        const float drape=std::round(8.0f*std::sin(t*3.14159f)/4)*4;
        const float top=clothTop(0)+drape;
        const float bottom=clothBottom(0)+drape;
        pushRect(x,top-4,x+4,bottom+8,ink);
        pushRect(x,top,x+4,bottom,cream);
        pushRect(x,top+4,x+4,bottom-4,gold);
        pushRect(x,top+8,x+4,bottom-8,{0.39f,0.16f,0.12f,1});
        pushRect(x,bottom-16,x+4,bottom-8,{0.24f,0.10f,0.10f,1});
    }
    for (int x=462;x<832;x+=24) {
        const float t=(x-448)/384.0f;
        const float drape=std::round(8.0f*std::sin(t*3.14159f)/4)*4;
        kawung(x,187+drape,1.5f,gold);
        kawung(x,203+drape,1.0f,cream);
    }
    for (int side : {-1,1}) {
        const float root=side<0?448.0f:832.0f;
        auto strip = [&](float d,float top,float bottom,const glm::vec4& color) {
            const float x=root+side*d;
            pushRect(side<0?x-4:x,top,side<0?x:x+4,bottom,color);
        };
        for (int d=0;d<144;d+=4) {
            const float t=d/144.0f;
            const float curl=d>120?(d-120)*0.5f:0.0f;
            strip(d,clothTop(t)+curl-4,clothBottom(t)-curl+8,ink);
        }
        for (int d=0;d<140;d+=4) {
            const float t=d/144.0f;
            const float curl=d>120?(d-120)*0.5f:0.0f;
            const float top=clothTop(t)+curl,bottom=clothBottom(t)-curl;
            strip(d,top,bottom,cream);
            strip(d,top+4,bottom-4,gold);
            strip(d,top+8,bottom-8,{0.39f,0.16f,0.12f,1});
            // The outer end rolls back, exposing the darker reverse of the cloth.
            if (d>108) {
                strip(d,top+8,top+18,{0.22f,0.10f,0.09f,1});
                strip(d,top+18,top+22,gold);
            }
            // A curved dark fold gives the cloth volume near its lower hem.
            strip(d,bottom-16,bottom-8,{0.24f,0.10f,0.10f,1});
        }
        for (int d=18;d<124;d+=24) {
            const float t=d/144.0f;
            const float mid=(clothTop(t)+clothBottom(t))*0.5f;
            kawung(root+side*d,mid+2,1.5f,gold);
            if (d<66) kawung(root+side*d,mid+18,1.0f,cream);
        }

    }
    for (int y=-5;y<=5;y+=5)
        for (int x=-5;x<=5;x+=5) logoLayer(x,y+10,ink);
    logoLayer(0,12,{0.40f,0.17f,0.16f,1});
    for (int y=-3;y<=3;y+=3)
        for (int x=-3;x<=3;x+=3) logoLayer(x,y,cream);
    logoLayer(0,0,{0.76f,0.39f,0.23f,1});
    // Top faces of the pixel letters catch the same warm light as the roof.
    for (int letter=0;letter<5;++letter)
        for (int col=0;col<5;++col)
            if (letters[letter][0] & (1<<(4-col)))
                pushRect(436+letter*84.0f+col*14,104,
                         450+letter*84.0f+col*14,108,gold);
    // Folded name ribbon connects the cloth wings beneath the wordmark.
    for (int side : {-1,1}) {
        const float x=side<0?477.0f:803.0f;
        pushPoly4({x-side*30,239},{x+side*34,247},
                  {x+side*26,285},{x-side*30,275},ink);
        pushPoly4({x-side*26,244},{x+side*28,251},
                  {x+side*20,279},{x-side*26,271},{0.54f,0.23f,0.16f,1});
        kawung(x+side*8,260,1.2f,gold);
    }
    pushRect(499,227,781,278,ink);
    pushRect(503,231,777,274,gold);
    pushRect(507,235,773,270,{0.18f,0.29f,0.24f,1});
    centered(640,237,3.5f,cream,"WARUNG JAVA");
    // Move geometry and text together, leaving menu hit targets stationary.
    const float floatY=animated?std::round(6.0f*std::sin(time*1.35f)):0.0f;
    for (auto i=logoStart;i<vertices_.size();++i)
        vertices_[i].position.y+=floatY;
    for (auto i = logoTextStart; i < uiFont_.vertices.size(); ++i)
        uiFont_.vertices[i].position.y += floatY;
    if(page == Page::Guide||page == Page::Pause){
        board(367,316,546,293,false);
        centered(640,335,3.3f,cream,page == Page::Guide?"PANDUAN WARVA":"PAUSE");
        if(page == Page::Guide){
            centered(640,384,1.8f,cream,"KLIK IKON PESAN, LALU ANTAR");
            centered(640,410,1.8f,cream,"TAB: PINDAH FOKUS WARUNG / PARKIR");
            centered(640,436,1.8f,cream,"NASI GORENG 20 | MIE GORENG 16");
            centered(640,462,1.8f,cream,"SATE AYAM 25 | KOPI 10 KOIN");
            centered(640,488,1.8f,cream,"AKHIR SHIFT: P / W BELI LAHAN");
            centered(640,514,1.8f,cream,"R: PERSIAPAN BESOK");
            centered(640,540,1.6f,cream,"KLIK PANEL PARKIR: ATUR KEBIJAKAN");
            centered(640,566,1.6f,cream,"F5: SIMPAN | KLIK TOMBOL LAHAN SETELAH SHIFT");
            board(530,633,220,48,hovered==6);centered(640,645,2.4f,cream,"KEMBALI");
        }else{
            board(480,398,320,58,false);centered(640,412,2.7f,cream,"LANJUTKAN");
            board(480,478,320,58,false);centered(640,492,2.7f,cream,"MENU UTAMA");
            centered(640,560,1.7f,cream,"ESC / ENTER: LANJUTKAN");
        }
        return;
    }
    if (page == Page::Title) {
        // A compact, central menu leaves the illustrated warung visible.
        const char* labels[]={canContinue?"CONTINUE":"CONTINUE - NO SAVE","NEW GAME","SETTING","KREDIT","KELUAR"};
        for(int i=0;i<5;++i){
            const float y=build_ui::menuY+i*build_ui::menuStep;
            const bool enabled=i!=0||canContinue;
            board(build_ui::menuX,y,build_ui::menuW,build_ui::menuH,enabled&&hovered==i);
            if(!enabled)pushRect(510,y+10,770,y+44,{.12f,.20f,.19f,.78f});
            centered(640,y+11,enabled?3.2f:2.0f,enabled?cream:glm::vec4{.65f,.71f,.66f,1},labels[i]);
        }
        pushRect(310,633,970,671,{0.10f,0.13f,0.12f,0.93f});
        centered(640,641,2.4f,{0.96f,0.96f,0.84f,1},
                 "ENTER: LANJUT / MULAI   H: PANDUAN");
    } else {
        board(367,316,546,293,false);
        centered(640,335,3.7f,cream,page == Page::Credits ? "Kredit" : "Setting");
        if (page == Page::Credits) {
            centered(640,394,2.2f,cream,"Tim pembuat");
            centered(640,435,2.1f,cream,"Nama dan NIM belum diisi");
            centered(640,489,1.7f,cream,"Font: Pixelify Sans");
            centered(640,518,1.7f,cream,"Animasi latar: aset proyek WARVA");
        } else {
            board(408,393,464,58,hovered==4);
            pushText(430,410,2.4f,cream,"Layar penuh",false);
            pushText(754,410,2.4f,cream,fullscreen?"Aktif":"Mati",false);
            board(408,474,464,58,hovered==5);
            pushText(430,491,2.4f,cream,"Animasi latar",false);
            pushText(754,491,2.4f,cream,animated?"Aktif":"Mati",false);
            centered(640,565,1.7f,cream,"Klik untuk mengubah pengaturan");
        }
        board(530,633,220,48,hovered==6);
        centered(640,643,2.5f,cream,"Kembali");
    }
}

void Renderer::beginFrame() {
    glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo_);
    glViewport(0, 0, kSceneWidth, kSceneHeight);
    glClearColor(0.055f, 0.042f, 0.035f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::presentFrame(int framebufferWidth, int framebufferHeight) {
    const float targetAspect = kVirtualWidth / kVirtualHeight;
    int viewWidth = 0;
    int viewHeight = 0;
    int offsetX = 0;
    int offsetY = 0;

    if (static_cast<float>(framebufferWidth) / framebufferHeight > targetAspect) {
        viewHeight = framebufferHeight;
        viewWidth = static_cast<int>(static_cast<float>(viewHeight) * targetAspect);
        offsetX = (framebufferWidth - viewWidth) / 2;
    } else {
        viewWidth = framebufferWidth;
        viewHeight = static_cast<int>(static_cast<float>(viewWidth) / targetAspect);
        offsetY = (framebufferHeight - viewHeight) / 2;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, framebufferWidth, framebufferHeight);
    glClearColor(0.015f, 0.012f, 0.010f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glViewport(offsetX, offsetY, viewWidth, viewHeight);
    vertices_.clear();
    pushQuadTL(0.0f, 0.0f, kVirtualWidth, kVirtualHeight,
               {1.0f, 1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}, {1.0f, 0.0f});
    flush(sceneTexture_, true);
}

void Renderer::drawBackground(const World& world) {
    const glm::vec4 top{0.035f, 0.075f, 0.16f, 1.0f};
    const glm::vec4 bottom{0.11f, 0.15f, 0.23f, 1.0f};
    pushGradientRect(0.0f, 0.0f, kVirtualWidth, kVirtualHeight, top, top,
                     bottom, bottom);

    // Rooftop city backdrop: stepped silhouettes and crisp lit windows keep
    // the horizon legible without competing with the playable floor.
    const glm::vec4 farCity{0.055f, 0.12f, 0.23f, 1.0f};
    const glm::vec4 nearCity{0.075f, 0.14f, 0.25f, 1.0f};
    const glm::vec4 windowCool{0.48f, 0.72f, 0.91f, 0.78f};
    const glm::vec4 windowWarm{0.98f, 0.72f, 0.39f, 0.82f};
    for (int i = 0; i < 18; ++i) {
        const float x = static_cast<float>(i) * 76.0f - 12.0f;
        const float width = 42.0f + static_cast<float>((i * 7) % 5) * 7.0f;
        const float height = 68.0f + static_cast<float>((i * 37) % 105);
        const float base = 245.0f;
        const glm::vec4 building = (i % 3 == 0) ? nearCity : farCity;
        pushRect(x - 4.0f, base - height - 5.0f, x + width + 4.0f,
                 base + 2.0f, {0.035f, 0.075f, 0.14f, 1.0f});
        pushRect(x, base - height, x + width, base,
                 building);
        pushRect(x + 4.0f, base - height + 5.0f, x + width - 4.0f,
                 base - height + 8.0f, {0.16f, 0.25f, 0.38f, 1.0f});
        const int columns = std::max(1, static_cast<int>((width - 12.0f) / 11.0f));
        const int rows = std::max(1, static_cast<int>((height - 18.0f) / 17.0f));
        for (int row = 0; row < rows; ++row) {
            for (int column = 0; column < columns; ++column) {
                const int seed = i * 17 + row * 11 + column * 7;
                if (seed % 5 == 0) continue;
                const float wx = x + 6.0f + static_cast<float>(column) * 11.0f;
                const float wy = base - height + 15.0f + static_cast<float>(row) * 17.0f;
                const glm::vec4 light = seed % 4 == 0 ? windowWarm : windowCool;
                pushRect(wx, wy, wx + 4.0f, wy + 7.0f, light);
            }
        }
    }
    // A stepped moon and a few hard-edged stars complete the night-sky layer.
    pushRect(1048.0f, 52.0f, 1084.0f, 88.0f, {0.96f, 0.82f, 0.56f, 0.95f});
    pushRect(1054.0f, 46.0f, 1084.0f, 82.0f, {0.96f, 0.82f, 0.56f, 0.95f});
    pushRect(1070.0f, 44.0f, 1088.0f, 78.0f, top);
    const glm::vec4 star{0.90f, 0.89f, 0.72f, 0.78f};
    for (int i = 0; i < 24; ++i) {
        const float sx = 24.0f + std::fmod(i * 173.0f, 1220.0f);
        const float sy = 18.0f + std::fmod(i * 47.0f, 115.0f);
        const float size = i % 4 == 0 ? 3.0f : 2.0f;
        pushRect(sx, sy, sx + size, sy + size, star);
    }
    // Rooftop guard rail sits at the skyline edge, like the reference scene.
    pushRect(0.0f, 246.0f, kVirtualWidth, 253.0f,
             {0.22f, 0.12f, 0.11f, 1.0f});
    pushRect(0.0f, 249.0f, kVirtualWidth, 252.0f,
             {0.72f, 0.32f, 0.20f, 1.0f});

    // Warm light pooling behind the dining floor.
    pushCircle(640.0f, 370.0f, 390.0f, {1.0f, 0.58f, 0.26f, 0.020f}, 28);
    pushCircle(640.0f, 370.0f, 300.0f, {1.0f, 0.62f, 0.28f, 0.028f}, 24);
    pushCircle(640.0f, 360.0f, 210.0f, {1.0f, 0.68f, 0.34f, 0.036f}, 20);

    auto lightString = [&](float x0, float y0, float x1, float y1, float sag,
                           int bulbCount) {
        auto point = [&](float t) {
            const float mt = 1.0f - t;
            const float controlX = (x0 + x1) * 0.5f;
            const float controlY = (y0 + y1) * 0.5f + sag;
            return glm::vec2{
                mt * mt * x0 + 2.0f * mt * t * controlX + t * t * x1,
                mt * mt * y0 + 2.0f * mt * t * controlY + t * t * y1,
            };
        };

        constexpr int kSegments = 30;
        glm::vec2 previous = point(0.0f);
        for (int i = 1; i <= kSegments; ++i) {
            const glm::vec2 current =
                point(static_cast<float>(i) / static_cast<float>(kSegments));
            pushLine(previous.x, previous.y, current.x, current.y, 1.5f,
                     {0.16f, 0.12f, 0.09f, 0.9f});
            previous = current;
        }

        for (int bulb = 1; bulb < bulbCount; ++bulb) {
            const float t = static_cast<float>(bulb) / static_cast<float>(bulbCount);
            const glm::vec2 p = point(t);
            const float flicker =
                0.85f + 0.15f * std::sin(world.elapsed() * 2.6f + bulb * 1.7f);
            pushCircle(p.x, p.y, 14.0f,
                       {1.0f, 0.72f, 0.30f, 0.022f * flicker}, 12);
            pushCircle(p.x, p.y, 8.0f,
                       {1.0f, 0.78f, 0.38f, 0.055f * flicker}, 10);
            pushCircle(p.x, p.y, 3.4f,
                       {1.0f, 0.88f, 0.55f, 0.9f * flicker}, 8);
            pushCircle(p.x - 0.8f, p.y - 1.0f, 1.2f,
                       {1.0f, 0.98f, 0.80f, 0.9f}, 6);
        }
    };

    lightString(40.0f, 64.0f, 660.0f, 88.0f, 44.0f, 9);
    lightString(610.0f, 84.0f, 1240.0f, 54.0f, 52.0f, 10);

    // Slow warm dust motes.
    for (int i = 0; i < 30; ++i) {
        const float baseX = 50.0f + std::fmod(static_cast<float>(i) * 173.0f, 1180.0f);
        const float baseY = 150.0f + std::fmod(static_cast<float>(i) * 97.0f, 430.0f);
        const float rise =
            std::fmod(world.elapsed() * 9.0f + static_cast<float>(i) * 31.0f, 90.0f);
        const float x =
            baseX + std::sin(world.elapsed() * 0.45f + static_cast<float>(i) * 0.8f) * 14.0f;
        const float y = baseY - rise;
        const float alpha =
            0.045f + 0.045f * (0.5f + 0.5f * std::sin(world.elapsed() * 1.7f + i));
        pushCircle(x, y, 1.4f + static_cast<float>(i % 3) * 0.5f,
                   {1.0f, 0.82f, 0.52f, alpha}, 6);
    }
}

void Renderer::drawFloor(const World& world) {
    const int width = world.gridWidth();
    const int height = world.gridHeight();
    const float halfWidth = static_cast<float>(width) * (kTileWidth * 0.5f);
    const float halfHeight = static_cast<float>(height) * (kTileHeight * 0.5f);
    const ScreenPoint center = tileToScreen(
        (static_cast<float>(width) - 1.0f) * 0.5f,
        (static_cast<float>(height) - 1.0f) * 0.5f);

    pushDiamond(center.x, center.y + 8.0f, halfWidth + 18.0f,
                halfHeight + 12.0f, {0.06f, 0.04f, 0.03f, 0.55f});
    pushDiamond(center.x, center.y, halfWidth + 10.0f, halfHeight + 7.0f,
                {0.17f, 0.11f, 0.075f, 1.0f});
    pushDiamond(center.x, center.y, halfWidth + 4.0f, halfHeight + 2.0f,
                {0.27f, 0.18f, 0.115f, 1.0f});

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const ScreenPoint tile =
                tileToScreen(static_cast<float>(x), static_cast<float>(y));
            const float hash =
                std::fmod((static_cast<float>(x) * 37.0f +
                           static_cast<float>(y) * 71.0f) *
                              0.618034f,
                          1.0f);

            glm::vec4 plank = ((x + y) & 1) != 0
                                  ? glm::vec4{0.47f, 0.33f, 0.21f, 1.0f}
                                  : glm::vec4{0.43f, 0.30f, 0.19f, 1.0f};
            plank.r += hash * 0.03f;
            plank.g += hash * 0.02f;
            plank.b += hash * 0.01f;

            pushDiamond(tile.x, tile.y, 32.4f, 16.4f,
                        {0.19f, 0.125f, 0.085f, 1.0f});
            pushDiamond(tile.x, tile.y, 31.2f, 15.5f, plank);

            if (((x * 3 + y * 5) % 4) == 0) {
                pushLine(tile.x - 18.0f, tile.y - 3.0f, tile.x + 5.0f,
                         tile.y + 5.0f, 1.2f,
                         {0.20f, 0.13f, 0.08f, 0.18f});
            } else if (((x * 5 + y * 3) % 5) == 0) {
                pushLine(tile.x - 4.0f, tile.y - 8.0f, tile.x + 14.0f,
                         tile.y + 1.0f, 1.2f,
                         {0.72f, 0.56f, 0.36f, 0.10f});
            }

            if (((x + y) & 1) == 0) {
                pushLine(tile.x - 31.0f, tile.y, tile.x, tile.y - 15.0f, 1.0f,
                         {0.78f, 0.62f, 0.40f, 0.10f});
            }
        }
    }

    // Batik rugs under two of the tables.
    auto drawRug = [&](float cx, float cy, float rugHalfWidth,
                       float rugHalfHeight, const glm::vec4& outer,
                       const glm::vec4& inner, const glm::vec4& border) {
        pushDiamond(cx, cy + 2.0f, rugHalfWidth + 4.0f, rugHalfHeight + 2.0f,
                    {0.06f, 0.03f, 0.02f, 0.35f});
        pushDiamond(cx, cy, rugHalfWidth, rugHalfHeight, border);
        pushDiamond(cx, cy, rugHalfWidth - 5.0f, rugHalfHeight - 3.0f, outer);
        pushDiamond(cx, cy, rugHalfWidth - 10.0f, rugHalfHeight - 6.0f, inner);
        pushDiamond(cx, cy, rugHalfWidth - 14.0f, rugHalfHeight - 8.0f,
                    {border.r, border.g, border.b, 0.9f});
        pushDiamond(cx, cy, rugHalfWidth - 17.0f, rugHalfHeight - 10.0f, inner);

        const float offsetX = rugHalfWidth * 0.58f;
        const float offsetY = rugHalfHeight * 0.50f;
        const glm::vec2 motifOffsets[] = {
            {-offsetX, 0.0f},          {offsetX, 0.0f},
            {0.0f, -offsetY},          {0.0f, offsetY},
            {-offsetX * 0.5f, -offsetY * 0.5f},
            {offsetX * 0.5f, offsetY * 0.5f},
            {-offsetX * 0.5f, offsetY * 0.5f},
            {offsetX * 0.5f, -offsetY * 0.5f},
        };
        for (const glm::vec2& offset : motifOffsets) {
            pushDiamond(cx + offset.x, cy + offset.y, 4.0f, 2.0f,
                        {border.r, border.g, border.b, 0.9f});
        }
        pushDiamond(cx, cy, 18.0f, 9.0f, {border.r, border.g, border.b, 0.9f});
        pushDiamond(cx, cy, 14.0f, 7.0f, inner);

        for (int i = -4; i <= 4; ++i) {
            const float fy = cy + static_cast<float>(i) * (rugHalfHeight / 5.0f);
            pushLine(cx - rugHalfWidth, fy, cx - rugHalfWidth - 6.0f, fy + 3.0f,
                     1.4f, {border.r, border.g, border.b, 0.85f});
            pushLine(cx + rugHalfWidth, fy, cx + rugHalfWidth + 6.0f, fy + 3.0f,
                     1.4f, {border.r, border.g, border.b, 0.85f});
        }
    };

    const ScreenPoint redRug = tileToScreen(8.0f, 8.0f);
    drawRug(redRug.x, redRug.y, 104.0f, 52.0f, {0.50f, 0.13f, 0.12f, 1.0f},
            {0.58f, 0.17f, 0.15f, 1.0f}, {0.84f, 0.72f, 0.47f, 1.0f});

    const ScreenPoint tealRug = tileToScreen(2.0f, 5.0f);
    drawRug(tealRug.x, tealRug.y, 82.0f, 41.0f, {0.13f, 0.34f, 0.32f, 1.0f},
            {0.17f, 0.42f, 0.38f, 1.0f}, {0.85f, 0.70f, 0.42f, 1.0f});

    const glm::vec2 top{center.x, center.y - halfHeight};
    const glm::vec2 right{center.x + halfWidth, center.y};
    const glm::vec2 bottom{center.x, center.y + halfHeight};
    const glm::vec2 left{center.x - halfWidth, center.y};
    const glm::vec4 trim{0.56f, 0.40f, 0.25f, 0.85f};
    pushLine(top.x, top.y, right.x, right.y, 5.0f, trim);
    pushLine(right.x, right.y, bottom.x, bottom.y, 5.0f, trim);
    pushLine(bottom.x, bottom.y, left.x, left.y, 5.0f, trim);
    pushLine(left.x, left.y, top.x, top.y, 5.0f, trim);

    // Low bamboo fence along the two back edges of the dining floor.
    auto fenceEdge = [&](const glm::vec2& from, const glm::vec2& to) {
        constexpr int kPosts = 8;
        for (int i = 0; i < kPosts; ++i) {
            const float t0 = static_cast<float>(i) / kPosts;
            const float t1 = static_cast<float>(i + 1) / kPosts;
            const glm::vec2 a{from.x + (to.x - from.x) * t0,
                              from.y + (to.y - from.y) * t0};
            const glm::vec2 b{from.x + (to.x - from.x) * t1,
                              from.y + (to.y - from.y) * t1};
            pushLine(a.x, a.y - 20.0f, b.x, b.y - 20.0f, 3.0f,
                     {0.52f, 0.37f, 0.22f, 1.0f});
            pushLine(a.x, a.y - 10.0f, b.x, b.y - 10.0f, 2.5f,
                     {0.44f, 0.30f, 0.18f, 1.0f});
        }
        for (int i = 0; i <= kPosts; ++i) {
            const float t = static_cast<float>(i) / kPosts;
            const glm::vec2 p{from.x + (to.x - from.x) * t,
                              from.y + (to.y - from.y) * t};
            pushRect(p.x - 2.5f, p.y - 28.0f, p.x + 2.5f, p.y + 3.0f,
                     {0.34f, 0.22f, 0.13f, 1.0f});
            pushRect(p.x - 1.5f, p.y - 27.0f, p.x + 1.5f, p.y + 2.0f,
                     {0.58f, 0.41f, 0.24f, 1.0f});
            pushDiamond(p.x, p.y - 29.0f, 4.5f, 2.5f,
                        {0.68f, 0.50f, 0.30f, 1.0f});
        }
    };
    fenceEdge(top, left);
    fenceEdge(top, right);

    auto tuft = [&](float x, float y) {
        pushLine(x, y, x - 5.0f, y - 12.0f, 2.0f, {0.24f, 0.42f, 0.22f, 0.9f});
        pushLine(x, y, x + 1.0f, y - 15.0f, 2.0f, {0.30f, 0.50f, 0.26f, 0.9f});
        pushLine(x, y, x + 7.0f, y - 10.0f, 2.0f, {0.20f, 0.36f, 0.18f, 0.9f});
    };
    tuft(left.x - 6.0f, left.y + 6.0f);
    tuft(right.x + 6.0f, right.y + 6.0f);
    tuft(top.x + 8.0f, top.y - 6.0f);
    tuft(bottom.x - 10.0f, bottom.y + 8.0f);
}

void Renderer::drawHover(const World& world) {
    if (!world.hoverValid()) return;

    const ScreenPoint center = tileToScreen(
        static_cast<float>(world.hoverX()), static_cast<float>(world.hoverY()));
    const glm::vec4 color = world.hoverBlocked()
                                ? glm::vec4{0.90f, 0.28f, 0.22f, 1.0f}
                                : glm::vec4{0.96f, 0.78f, 0.34f, 1.0f};
    const float pulse =
        0.5f + 0.5f * std::sin(world.elapsed() * 4.0f + static_cast<float>(world.hoverX()));
    const float alpha = 0.55f + 0.25f * pulse;

    pushDiamond(center.x, center.y, 30.0f, 15.0f,
                {color.r, color.g, color.b, 0.10f});
    pushDiamond(center.x, center.y, 28.0f, 14.0f,
                {color.r, color.g, color.b, 0.08f + 0.04f * pulse});

    const glm::vec4 edge{color.r, color.g, color.b, alpha};
    pushLine(center.x, center.y - 14.0f, center.x + 28.0f, center.y, 2.5f, edge);
    pushLine(center.x + 28.0f, center.y, center.x, center.y + 14.0f, 2.5f, edge);
    pushLine(center.x, center.y + 14.0f, center.x - 28.0f, center.y, 2.5f, edge);
    pushLine(center.x - 28.0f, center.y, center.x, center.y - 14.0f, 2.5f, edge);
}

void Renderer::drawShadows(const World& world) {
    for (const Character& character : world.characters()) {
        const ScreenPoint foot =
            tileToScreen(character.position.x, character.position.y);
        pushDiamond(foot.x, foot.y + 3.0f, 22.0f, 9.0f,
                    {0.0f, 0.0f, 0.0f, 0.30f});
        if (character.player) {
            pushDiamond(foot.x, foot.y + 3.0f, 25.0f, 10.5f,
                        {0.95f, 0.75f, 0.32f, 0.12f});
        }
    }

    for (const Table& table : world.tables()) {
        const ScreenPoint foot = tileToScreen(table.position.x, table.position.y);
        pushDiamond(foot.x, foot.y + 3.0f, 48.0f, 21.0f,
                    {0.0f, 0.0f, 0.0f, 0.32f});
    }

    for (const Prop& prop : world.props()) {
        const ScreenPoint foot = tileToScreen(prop.position.x, prop.position.y);
        switch (prop.kind) {
        case PropKind::Counter:
            pushDiamond(foot.x, foot.y + 8.0f, 118.0f, 52.0f,
                        {0.0f, 0.0f, 0.0f, 0.35f});
            break;
        case PropKind::Plant:
            pushDiamond(foot.x, foot.y + 2.0f, 18.0f, 8.0f,
                        {0.0f, 0.0f, 0.0f, 0.28f});
            break;
        case PropKind::Barrel:
            pushDiamond(foot.x, foot.y + 2.0f, 15.0f, 7.0f,
                        {0.0f, 0.0f, 0.0f, 0.28f});
            break;
        case PropKind::Crate:
            pushDiamond(foot.x, foot.y + 2.0f, 24.0f, 10.0f,
                        {0.0f, 0.0f, 0.0f, 0.28f});
            break;
        case PropKind::Motorcycle:
        case PropKind::Car:
            pushDiamond(foot.x, foot.y + 2.0f, 42.0f, 16.0f,
                        {0.0f, 0.0f, 0.0f, 0.30f});
            break;
        }
    }
}

void Renderer::drawEntities(const World& world) {
    for (const Renderable& item : world.renderables()) {
        const ScreenPoint anchor = tileToScreen(item.foot.x, item.foot.y);
        const glm::vec2 foot{anchor.x, anchor.y};

        if (item.kind == Renderable::Kind::Character) {
            const Character& character = world.characters()[item.id];
            if (character.player) {
                drawCharacterModel(world.playerChoice(),foot.x,foot.y,39,
                                   character.facing<0?-0.55f:0.55f,world.elapsed(),character.moving);
                continue;
            }
            const float bob =
                character.moving
                    ? std::sin(world.elapsed() * 11.0f +
                               static_cast<float>(character.id) * 1.3f) *
                          1.8f
                    : std::sin(world.elapsed() * 1.8f +
                               static_cast<float>(character.id)) *
                          0.6f;
            const float sway =
                character.moving
                    ? std::sin(world.elapsed() * 5.5f +
                               static_cast<float>(character.id)) *
                          1.2f
                    : 0.0f;
            const int frame =
                character.moving
                    ? (static_cast<int>(world.elapsed() * 9.0f) & 1)
                    : 0;
            const CharacterUV& uv =
                characterUV_[character.variant % 4][frame];

            glm::vec2 uv0 = uv.topLeft;
            glm::vec2 uv1 = uv.bottomRight;
            if (character.facing < 0) std::swap(uv0.x, uv1.x);

            pushQuad(foot.x + sway, foot.y + bob, 64.0f, 96.0f,
                     {1.0f, 1.0f, 1.0f, 1.0f}, uv0, uv1);
        } else if (item.kind == Renderable::Kind::Table) {
            drawTable(world, foot, item.id % 3);
        } else {
            switch (item.propKind) {
            case PropKind::Counter:
                drawCounter(world, foot);
                break;
            case PropKind::Plant:
                drawPlant(world, foot, item.variant);
                break;
            case PropKind::Barrel:
                drawBarrel(foot);
                break;
            case PropKind::Crate:
                drawCrate(foot, item.variant);
                break;
            case PropKind::Motorcycle:
            case PropKind::Car:
                // Vehicles only exist in the 3D scene.
                break;
            }
        }
    }
}

void Renderer::drawTable(const World& world, const glm::vec2& foot, int variant) {
    const glm::vec4 cloth[3] = {
        {0.71f, 0.56f, 0.35f, 1.0f},
        {0.53f, 0.27f, 0.18f, 1.0f},
        {0.22f, 0.39f, 0.32f, 1.0f},
    };
    const glm::vec4 clothDark[3] = {
        {0.44f, 0.30f, 0.17f, 1.0f},
        {0.34f, 0.14f, 0.10f, 1.0f},
        {0.12f, 0.25f, 0.20f, 1.0f},
    };
    const int index = ((variant % 3) + 3) % 3;
    const glm::vec4 border{0.90f, 0.79f, 0.56f, 1.0f};
    const float topY = foot.y - 40.0f;

    drawStool(foot.x - 44.0f, foot.y - 2.0f, index);
    drawStool(foot.x + 44.0f, foot.y - 2.0f, index);

    pushPoly4({foot.x - 44.0f, topY}, {foot.x, topY + 22.0f},
              {foot.x, topY + 40.0f}, {foot.x - 44.0f, topY + 18.0f},
              clothDark[index]);
    pushPoly4({foot.x, topY + 22.0f}, {foot.x + 44.0f, topY},
              {foot.x + 44.0f, topY + 18.0f}, {foot.x, topY + 40.0f},
              cloth[index]);

    pushDiamond(foot.x, topY, 47.0f, 23.5f, border);
    pushDiamond(foot.x, topY, 43.0f, 21.5f, cloth[index]);

    // Small kawung-inspired repeats read as woven fabric at gameplay scale.
    for (int row = -1; row <= 1; ++row) {
        for (int column = -2; column <= 2; ++column) {
            const float px = foot.x + static_cast<float>(column) * 13.0f;
            const float py = topY + static_cast<float>(row) * 7.0f;
            const glm::vec4 motif = index == 1
                                        ? glm::vec4{0.91f, 0.70f, 0.47f, 0.82f}
                                        : glm::vec4{0.91f, 0.77f, 0.53f, 0.78f};
            pushDiamond(px, py, 3.2f, 1.8f, motif);
            pushDiamond(px - 2.0f, py, 1.2f, 1.0f, motif);
            pushDiamond(px + 2.0f, py, 1.2f, 1.0f, motif);
        }
    }

    for (int i = 0; i <= 5; ++i) {
        const float t = static_cast<float>(i) / 5.0f;
        const float leftX = foot.x - 44.0f + t * 44.0f;
        const float leftY = topY + 18.0f + t * 22.0f;
        pushLine(leftX, leftY, leftX, leftY + 4.0f, 1.5f,
                 {0.92f, 0.82f, 0.60f, 0.9f});
        const float rightX = foot.x + t * 44.0f;
        const float rightY = topY + 40.0f - t * 22.0f;
        pushLine(rightX, rightY, rightX, rightY + 4.0f, 1.5f,
                 {0.92f, 0.82f, 0.60f, 0.9f});
    }

    auto plate = [&](float px, float py, const glm::vec4& food) {
        pushDiamond(px, py, 9.0f, 4.5f, {0.96f, 0.92f, 0.82f, 1.0f});
        pushDiamond(px, py, 7.0f, 3.5f, {0.88f, 0.83f, 0.72f, 1.0f});
        pushCircle(px, py - 1.0f, 2.8f, food, 8);
    };
    plate(foot.x - 14.0f, topY + 3.0f, {0.82f, 0.48f, 0.20f, 1.0f});
    plate(foot.x + 14.0f, topY - 2.0f, {0.55f, 0.28f, 0.14f, 1.0f});

    pushRect(foot.x + 1.0f, topY - 16.0f, foot.x + 6.0f, topY - 7.0f,
             {0.62f, 0.82f, 0.84f, 0.9f});
    pushLine(foot.x + 1.0f, topY - 16.0f, foot.x + 6.0f, topY - 16.0f, 1.2f,
             {0.92f, 0.98f, 0.96f, 0.9f});

    for (int i = 0; i < 2; ++i) {
        const float t = std::fmod(world.elapsed() * 0.8f + static_cast<float>(i) * 0.5f,
                                  1.0f);
        const float rise = t * 18.0f;
        const float alpha = (1.0f - t) * 0.22f;
        pushCircle(foot.x - 14.0f + static_cast<float>(i) * 28.0f,
                   topY - 4.0f - rise, 2.5f + rise * 0.08f,
                   {0.95f, 0.90f, 0.82f, alpha}, 8);
    }
}

void Renderer::drawStool(float x, float y, int variant) {
    const float tint = variant == 1 ? 0.03f : (variant == 2 ? -0.02f : 0.0f);
    const glm::vec4 wood{0.50f + tint, 0.34f + tint, 0.20f + tint, 1.0f};
    const glm::vec4 dark{0.30f, 0.20f, 0.12f, 1.0f};

    pushLine(x - 7.0f, y - 10.0f, x - 8.0f, y, 2.0f, dark);
    pushLine(x + 7.0f, y - 10.0f, x + 8.0f, y, 2.0f, dark);
    pushDiamond(x, y - 13.0f, 12.0f, 6.0f, dark);
    pushDiamond(x, y - 14.0f, 10.0f, 5.0f, wood);
}

void Renderer::drawCounter(const World& world, const glm::vec2& foot) {
    const float cx = foot.x;
    const float baseY = foot.y;
    const float counterY = baseY - 56.0f;
    const float counterHalfWidth = 95.0f;
    const float counterHalfHeight = 40.0f;
    const float roofY = baseY - 118.0f;
    const float roofHalfWidth = 112.0f;
    const float roofHalfHeight = 48.0f;

    const glm::vec4 wood{0.48f, 0.32f, 0.19f, 1.0f};
    const glm::vec4 woodDark{0.30f, 0.19f, 0.11f, 1.0f};
    const glm::vec4 woodLight{0.60f, 0.42f, 0.25f, 1.0f};
    const glm::vec4 red{0.64f, 0.17f, 0.14f, 1.0f};
    const glm::vec4 redDark{0.42f, 0.09f, 0.08f, 1.0f};

    // Roof posts.
    pushLine(cx - roofHalfWidth + 12.0f, roofY + 12.0f,
             cx - counterHalfWidth + 8.0f, counterY, 6.0f, woodDark);
    pushLine(cx + roofHalfWidth - 12.0f, roofY + 12.0f,
             cx + counterHalfWidth - 8.0f, counterY, 6.0f, woodDark);

    // Counter body.
    pushPoly4({cx - counterHalfWidth, counterY},
              {cx, counterY + counterHalfHeight},
              {cx, baseY + 8.0f},
              {cx - counterHalfWidth, counterY + 34.0f}, woodDark);
    pushPoly4({cx, counterY + counterHalfHeight}, {cx + counterHalfWidth, counterY},
              {cx + counterHalfWidth, counterY + 34.0f}, {cx, baseY + 8.0f},
              wood);
    pushDiamond(cx, counterY, counterHalfWidth, counterHalfHeight, woodLight);
    pushLine(cx - counterHalfWidth + 14.0f, counterY - 6.0f,
             cx + counterHalfWidth - 14.0f, counterY + 6.0f, 1.5f,
             {0.36f, 0.23f, 0.13f, 0.35f});
    pushLine(cx - counterHalfWidth + 20.0f, counterY + 8.0f,
             cx + counterHalfWidth - 20.0f, counterY + 20.0f, 1.2f,
             {0.78f, 0.60f, 0.38f, 0.18f});

    // Food trays.
    pushDiamond(cx - 32.0f, counterY + 2.0f, 30.0f, 14.0f,
                {0.22f, 0.14f, 0.09f, 1.0f});
    pushDiamond(cx - 32.0f, counterY + 1.0f, 27.0f, 12.0f,
                {0.72f, 0.68f, 0.58f, 1.0f});
    pushCircle(cx - 38.0f, counterY - 1.0f, 5.0f, {0.86f, 0.58f, 0.22f, 1.0f}, 8);
    pushCircle(cx - 27.0f, counterY + 2.0f, 4.0f, {0.62f, 0.32f, 0.16f, 1.0f}, 8);
    pushCircle(cx - 22.0f, counterY - 2.0f, 3.0f, {0.35f, 0.55f, 0.24f, 1.0f}, 8);

    pushDiamond(cx + 34.0f, counterY + 2.0f, 26.0f, 12.0f,
                {0.22f, 0.14f, 0.09f, 1.0f});
    pushDiamond(cx + 34.0f, counterY + 1.0f, 23.0f, 10.0f,
                {0.72f, 0.68f, 0.58f, 1.0f});
    pushCircle(cx + 27.0f, counterY, 4.0f, {0.80f, 0.74f, 0.62f, 1.0f}, 8);
    pushCircle(cx + 40.0f, counterY + 2.0f, 4.5f, {0.70f, 0.38f, 0.16f, 1.0f}, 8);

    // Steam, drawn before the roof so the roof naturally occludes it.
    for (int i = 0; i < 3; ++i) {
        const float t = std::fmod(
            world.elapsed() * 0.6f + static_cast<float>(i) * 0.33f, 1.0f);
        const float rise = t * 16.0f;
        const float alpha = (1.0f - t) * 0.20f;
        pushCircle(cx - 32.0f + static_cast<float>(i) * 32.0f,
                   counterY - 8.0f - rise, 3.0f + rise * 0.10f,
                   {0.95f, 0.92f, 0.86f, alpha}, 8);
    }

    // Roof.
    pushDiamond(cx, roofY + 12.0f, roofHalfWidth, roofHalfHeight, redDark);
    pushPoly4({cx - roofHalfWidth, roofY}, {cx, roofY + roofHalfHeight},
              {cx, roofY + roofHalfHeight + 12.0f},
              {cx - roofHalfWidth, roofY + 12.0f}, redDark);
    pushPoly4({cx, roofY + roofHalfHeight}, {cx + roofHalfWidth, roofY},
              {cx + roofHalfWidth, roofY + 12.0f},
              {cx, roofY + roofHalfHeight + 12.0f}, red);
    pushDiamond(cx, roofY, roofHalfWidth, roofHalfHeight, red);
    pushLine(cx, roofY - roofHalfHeight + 4.0f, cx,
             roofY + roofHalfHeight - 4.0f, 2.5f,
             {0.78f, 0.30f, 0.22f, 0.65f});

    for (int i = 0; i <= 6; ++i) {
        const float t = static_cast<float>(i) / 6.0f;
        pushCircle(cx - roofHalfWidth + t * roofHalfWidth,
                   roofY + t * roofHalfHeight, 2.6f,
                   {0.94f, 0.80f, 0.55f, 0.9f}, 6);
        pushCircle(cx + t * roofHalfWidth,
                   roofY + roofHalfHeight - t * roofHalfHeight, 2.6f,
                   {0.94f, 0.80f, 0.55f, 0.9f}, 6);
    }

    // Red-and-cream awning fringe along the two front roof edges.
    auto valance = [&](const glm::vec2& a, const glm::vec2& b) {
        constexpr int kStripes = 12;
        for (int i = 0; i < kStripes; ++i) {
            const float t0 = static_cast<float>(i) / kStripes;
            const float t1 = static_cast<float>(i + 1) / kStripes;
            const glm::vec2 p0{a.x + (b.x - a.x) * t0,
                               a.y + (b.y - a.y) * t0};
            const glm::vec2 p1{a.x + (b.x - a.x) * t1,
                               a.y + (b.y - a.y) * t1};
            const glm::vec4 stripe =
                (i & 1) != 0 ? glm::vec4{0.93f, 0.85f, 0.65f, 1.0f} : red;
            pushPoly4(p0, p1, {p1.x, p1.y + 8.0f}, {p0.x, p0.y + 8.0f},
                      stripe);
        }
    };
    valance({cx - roofHalfWidth, roofY}, {cx, roofY + roofHalfHeight});
    valance({cx, roofY + roofHalfHeight}, {cx + roofHalfWidth, roofY});

    // Painted warung menu board on the front of the counter.
    pushRect(cx - 64.0f, baseY - 52.0f, cx + 64.0f, baseY - 10.0f,
             {0.30f, 0.08f, 0.07f, 1.0f});
    pushRect(cx - 60.0f, baseY - 48.0f, cx + 60.0f, baseY - 14.0f,
             {0.62f, 0.17f, 0.14f, 1.0f});
    const glm::vec4 signCream{0.96f, 0.87f, 0.66f, 1.0f};
    pushText(cx - textWidth("WARUNG", 2.0f) * 0.5f, baseY - 42.0f, 2.0f,
             signCream, "WARUNG");
    pushText(cx - textWidth("MIE AYAM 15K", 1.5f) * 0.5f, baseY - 25.0f,
             1.5f, {0.98f, 0.92f, 0.76f, 1.0f}, "MIE AYAM 15K");
}

void Renderer::drawPlant(const World& world, const glm::vec2& foot, int variant) {
    const float x = foot.x;
    const float y = foot.y;
    const glm::vec4 pot{0.62f, 0.30f, 0.18f, 1.0f};
    const glm::vec4 potDark{0.45f, 0.20f, 0.12f, 1.0f};
    const glm::vec4 potLight{0.72f, 0.38f, 0.22f, 1.0f};

    pushPoly4({x - 13.0f, y - 22.0f}, {x + 13.0f, y - 22.0f},
              {x + 9.0f, y}, {x - 9.0f, y}, pot);
    pushRect(x - 14.0f, y - 25.0f, x + 14.0f, y - 20.0f, potDark);
    pushRect(x - 12.0f, y - 24.0f, x + 12.0f, y - 21.0f, potLight);
    pushDiamond(x, y - 24.0f, 11.0f, 4.0f, {0.24f, 0.16f, 0.10f, 1.0f});

    const float sway =
        std::sin(world.elapsed() * 1.4f + static_cast<float>(variant) * 1.7f) *
        1.5f;
    const glm::vec4 greens[3] = {
        {0.24f, 0.48f, 0.24f, 1.0f},
        {0.32f, 0.58f, 0.28f, 1.0f},
        {0.18f, 0.38f, 0.20f, 1.0f},
    };
    const glm::vec4 stem{0.20f, 0.34f, 0.17f, 1.0f};

    struct Leaf {
        float dx;
        float dy;
        float radius;
        int shade;
    };
    const Leaf leaves[7] = {
        {-18.0f, -38.0f, 9.0f, 0}, {-7.0f, -52.0f, 10.0f, 1},
        {8.0f, -49.0f, 9.0f, 2},   {19.0f, -35.0f, 8.0f, 1},
        {-13.0f, -27.0f, 7.0f, 2}, {13.0f, -27.0f, 7.0f, 0},
        {0.0f, -39.0f, 6.0f, 1},
    };

    for (const Leaf& leaf : leaves) {
        const float lx = x + leaf.dx + sway;
        const float ly = y + leaf.dy;
        pushLine(x, y - 24.0f, lx, ly, 2.0f, stem);
    }
    for (const Leaf& leaf : leaves) {
        const float lx = x + leaf.dx + sway;
        const float ly = y + leaf.dy;
        const float half = leaf.radius;
        pushPoly4({lx - half, ly}, {lx - half * 0.35f, ly - half * 0.65f},
                  {lx + half, ly - half * 0.15f},
                  {lx + half * 0.20f, ly + half * 0.45f},
                  greens[leaf.shade]);
        pushLine(lx - half * 0.55f, ly + half * 0.12f,
                 lx + half * 0.55f, ly - half * 0.10f, 1.2f,
                 {0.62f, 0.75f, 0.39f, 0.62f});
    }
}

void Renderer::drawBarrel(const glm::vec2& foot) {
    const float x = foot.x;
    const float y = foot.y;
    const glm::vec4 wood{0.46f, 0.30f, 0.17f, 1.0f};
    const glm::vec4 woodLight{0.60f, 0.41f, 0.23f, 1.0f};
    const glm::vec4 band{0.22f, 0.22f, 0.24f, 1.0f};

    pushRect(x - 12.0f, y - 38.0f, x + 12.0f, y - 2.0f, wood);
    pushCircle(x, y - 38.0f, 12.0f, woodLight, 10);
    pushCircle(x, y - 38.0f, 9.0f, {0.30f, 0.19f, 0.11f, 1.0f}, 10);
    pushRect(x - 13.0f, y - 31.0f, x + 13.0f, y - 28.0f, band);
    pushRect(x - 13.0f, y - 13.0f, x + 13.0f, y - 10.0f, band);
    pushLine(x - 8.0f, y - 36.0f, x - 8.0f, y - 4.0f, 2.0f,
             {0.68f, 0.48f, 0.28f, 0.45f});
}

void Renderer::drawCrate(const glm::vec2& foot, int variant) {
    const float x = foot.x;
    const float y = foot.y;
    const glm::vec4 wood{0.52f, 0.36f, 0.21f, 1.0f};
    const glm::vec4 dark{0.34f, 0.22f, 0.13f, 1.0f};
    const glm::vec4 light{0.62f, 0.45f, 0.27f, 1.0f};

    pushDiamond(x, y - 26.0f, 22.0f, 11.0f, light);
    pushPoly4({x - 22.0f, y - 26.0f}, {x, y - 15.0f}, {x, y + 4.0f},
              {x - 22.0f, y - 15.0f}, wood);
    pushPoly4({x, y - 15.0f}, {x + 22.0f, y - 26.0f}, {x + 22.0f, y - 15.0f},
              {x, y + 4.0f}, dark);
    pushLine(x - 18.0f, y - 23.0f, x - 4.0f, y - 13.0f, 1.5f,
             {0.32f, 0.20f, 0.12f, 0.8f});
    pushLine(x + 4.0f, y - 13.0f, x + 18.0f, y - 23.0f, 1.5f,
             {0.26f, 0.16f, 0.10f, 0.8f});
    pushLine(x - 22.0f, y - 15.0f, x, y - 4.0f, 1.5f,
             {0.30f, 0.18f, 0.11f, 0.7f});

    if (variant == 1) {
        drawCrate({x, y - 24.0f}, 0);
    }
}

void Renderer::drawFoodIcon(Dish dish, float x, float y, float pixel) {
    const int index=std::clamp(static_cast<int>(dish),0,4);
    for (int row=0; row<food_icons::size; ++row)
        for (int col=0; col<food_icons::size; ++col) {
            const char value=food_icons::pixels[index][row][col];
            if (value=='.') continue;
            const auto rgb=food_icons::color(value);
            pushRect(x+col*pixel,y+row*pixel,x+(col+1)*pixel,y+(row+1)*pixel,
                     {rgb.r,rgb.g,rgb.b,1});
        }
}

void Renderer::drawWorldLabels(const World& world) {
    const Camera& camera = world.camera();
    const float aspect = world.aspect();

    const glm::vec4 labelFill{0.16f, 0.11f, 0.08f, 0.94f};
    const glm::vec4 labelBorder{0.72f, 0.52f, 0.26f, 0.92f};
    const glm::vec4 cream{0.96f, 0.89f, 0.72f, 1.0f};
    const glm::vec4 gold{0.99f, 0.76f, 0.32f, 1.0f};
    const glm::vec4 red{0.92f, 0.35f, 0.28f, 1.0f};

    const std::vector<Character>& actors = world.characters();
    if (actors.empty()) return;

    auto projectActor = [&](const Character& c, float headHeight) {
        return camera.project(tileToWorld(c.position, headHeight), aspect);
    };
    auto onScreen = [](const glm::vec2& p) {
        return p.x > -80.0f && p.x < kVirtualWidth + 80.0f &&
               p.y > -80.0f && p.y < kVirtualHeight + 120.0f;
    };

    // Staff marker so the player can pick their avatar out of the crowd.
    {
        const Character& staff = actors.front();
        const glm::vec2 head = projectActor(staff, 2.50f);
        if (onScreen(head) && world.servingCustomer() < 0 && world.cleaningTable() < 0) {
            const float width = textWidth("PELAYAN", 1.7f) + 18.0f;
            const float x = std::clamp(head.x - width * 0.5f, 8.0f,
                                       kVirtualWidth - width - 8.0f);
            const float y = head.y - 30.0f;
            pushRect(x - 2.0f, y - 2.0f, x + width + 2.0f, y + 22.0f,
                     {0.06f, 0.045f, 0.035f, 0.72f});
            pushRect(x, y, x + width, y + 20.0f, labelBorder);
            pushRect(x + 2.0f, y + 2.0f, x + width - 2.0f, y + 18.0f,
                     labelFill);
            pushText(x + 9.0f, y + 3.0f, 1.7f, cream, "PELAYAN");
            pushDiamond(head.x, y + 24.0f, 5.0f, 3.5f, labelBorder);
        }
    }

    // Parking attendant: a small name tag, plus "MAS 2 RIBU MAS" whenever a
    // customer has just walked over from the warung.
    {
        const glm::vec2 head = camera.project(
            tileToWorld(world.parkingAttendant(), 2.55f), aspect);
        if (onScreen(head)) {
            const std::string tag = std::string("PARKIR: ")+world.parkingWorkerStatus();
            const float tagWidth = textWidth(tag, 1.4f) + 14.0f;
            const float tx = std::clamp(head.x - tagWidth * 0.5f, 8.0f,
                                        kVirtualWidth - tagWidth - 8.0f);
            const float ty = head.y - 26.0f;
            if (world.parkingDialogTimer() > 0.0f) {
                const std::string line = "MAS "+std::to_string(world.parkingDialogFee())+" RIBU MAS";
                const float width = textWidth(line, 1.7f) + 24.0f;
                const float x = std::clamp(head.x + 18.0f - width * 0.5f, 8.0f,
                                           kVirtualWidth - width - 8.0f);
                const float y = ty - 48.0f;
                pushRect(x - 3.0f, y - 3.0f, x + width + 3.0f, y + 35.0f,
                         {0.08f, 0.05f, 0.02f, 0.9f});
                pushPanel(x, y, x + width, y + 32.0f,
                          {0.12f, 0.27f, 0.15f, 0.97f}, cream);
                pushText(x + 12.0f, y + 8.0f, 1.7f, cream, line);
                pushDiamond(head.x, y + 37.0f, 7.0f, 5.0f, cream);
                pushDiamond(head.x, y + 36.0f, 4.0f, 3.0f,
                            {0.10f, 0.22f, 0.12f, 1.0f});
            } else {
                pushRect(tx - 2.0f, ty - 2.0f, tx + tagWidth + 2.0f, ty + 18.0f,
                         {0.06f, 0.045f, 0.035f, 0.72f});
                pushRect(tx, ty, tx + tagWidth, ty + 16.0f, labelBorder);
                pushRect(tx + 2.0f, ty + 2.0f, tx + tagWidth - 2.0f, ty + 14.0f,
                         labelFill);
                pushText(tx + 7.0f, ty + 3.0f, 1.4f, cream, tag);
            }
        }
    }

    for (std::size_t i = 1; i < actors.size(); ++i) {
        const Character& c = actors[i];
        const bool seated = sittingAtTable(c.state);
        if (!seated && c.state != CustomerState::WaitingTable &&
            c.state != CustomerState::ParkingHandoff) continue;
        const bool tall = !seated || c.npcStyle == NpcStyle::Pocong ||
                          c.npcStyle == NpcStyle::Kuntilanak;
        const float headHeight = tall ? 2.65f : 2.40f;
        const glm::vec2 head = projectActor(c, headHeight);
        if (!onScreen(head)) continue;

        const bool hovered = world.hoveredCustomer() == c.id;
        if (c.state == CustomerState::OrderReady) {
            // Ready bubble: hard pulse keeps it readable over the dusk scene.
            const float pulse = 0.5f + 0.5f * std::sin(world.elapsed() * 6.0f);
            const bool queued = world.deliveryQueued(c.id);
            const std::string text = std::string(c.id == world.servingCustomer() ? "DIANTAR: " :
                                                   queued ? "ANTRE ANTAR: " : "SIAP: ") + dishName(c.dish);
            const float width = textWidth(text, 2.0f) + 70.0f;
            const float x = std::clamp(head.x - width * 0.5f, 8.0f,
                                       kVirtualWidth - width - 8.0f);
            const float y = head.y - 64.0f;

            pushRect(x - 3.0f, y - 3.0f, x + width + 3.0f, y + 55.0f,
                     {0.08f, 0.05f, 0.02f, 0.9f});
            pushPanel(x, y, x + width, y + 52.0f,
                      queued ? glm::vec4{.12f,.27f,.21f,.97f}
                             : glm::vec4{0.30f + 0.14f * pulse, 0.17f, 0.06f, 0.97f},
                      hovered ? cream : gold);
            drawFoodIcon(c.dish,x+7,y+7,1.5f);
            pushText(x + 54.0f, y + 18.0f, 2.0f, gold, text);
            // Speech tail pointing at the customer.
            pushDiamond(head.x, y + 57.0f, 7.0f, 5.0f, gold);
            pushDiamond(head.x, y + 56.0f, 4.0f, 3.0f, {0.24f, 0.14f, 0.05f, 1.0f});
        } else {
            std::string label;
            float progress=0.f;
            if (c.state == CustomerState::Ordering) label = "PESAN MENU";
            else if(c.state==CustomerState::Seated){
                if(c.cookStarted){label=isDrink(c.dish)?"SEDUH KOPI":"DIMASAK";progress=std::clamp(1.f-c.cookLeft/dishCook(c.dish),0.f,1.f);}
                else label="ANTRE MASAK";
            }else if(c.state==CustomerState::Eating){label=isDrink(c.dish)?"MINUM":"MAKAN";}
            else if(c.state==CustomerState::PayingBill)label="BAYAR PESANAN";
            else if(c.state==CustomerState::WaitingTable)label="TUNGGU MEJA";
            else label="TUNGGU PARKIR";
            if (c.specialRequest && c.state == CustomerState::Ordering) label = "ADA REQUEST!";
            const bool showFood=seated;
            const float width=textWidth(label,1.45f)+(showFood?48.f:18.f);
            const float x=std::clamp(head.x-width*.5f,8.f,kVirtualWidth-width-8.f),y=head.y-46.f;
            pushRect(x,y,x+width,y+34,labelFill);
            if (showFood) drawFoodIcon(c.dish,x+5,y+3,1.f);
            pushText(x+(showFood?36.f:9.f),y+10,1.45f,cream,label,false);
            if(c.state==CustomerState::Seated && c.cookStarted){pushRect(x+5,y+31,x+width-5,y+33,{.21f,.22f,.20f,1.f});pushRect(x+5,y+31,x+5+(width-10)*progress,y+33,{.42f,.83f,.54f,1.f});}
            if (c.state == CustomerState::Seated || c.state == CustomerState::Ordering) {
                const glm::vec4 moodColor = c.mood == CustomerMood::Happy ? glm::vec4{.45f,.90f,.62f,1} :
                    c.mood == CustomerMood::Impatient ? glm::vec4{.94f,.35f,.28f,1} : gold;
                pushCircle(x + width - 7.f, y + 7.f, 3.2f, moodColor, 8);
            }
        }
    }
    for (int i = 0; i < static_cast<int>(world.tables().size()); ++i) {
        const auto& table = world.tables()[i];
        if (table.dirty == Tableware::None) continue;
        const glm::vec2 point = camera.project(tileToWorld(table.position, .9f), aspect);
        const bool wiping = world.cleaningTable() == i && world.wipingTable();
        const std::string label = wiping ? "DIBERSIHKAN" :
            table.dirty == Tableware::Cup ? "GELAS KOTOR" : "PIRING KOTOR";
        const float width = textWidth(label, 1.5f) + 18.f;
        const float x = std::clamp(point.x - width * .5f, 8.f, kVirtualWidth - width - 8.f);
        const float y = point.y + 12.f;
        pushRect(x, y, x + width, y + 23.f, labelFill);
        pushText(x + 9.f, y + 4.f, 1.5f, wiping ? cream : gold, label, false);
        if (wiping) pushRect(x + 3.f, y + 19.f, x + 3.f + (width - 6.f) * world.cleaningProgress(),
                             y + 21.f, {.42f,.83f,.54f,1});
    }
}


void Renderer::drawHud(const World& world, const PlayerProfile& profile) {
    const glm::vec4 cream{0.96f, 0.89f, 0.72f, 1.0f};
    const glm::vec4 gold{0.98f, 0.72f, 0.36f, 1.0f};
    const glm::vec4 muted{0.66f, 0.75f, 0.80f, 1.0f};
    const glm::vec4 panelFill{0.055f, 0.085f, 0.115f, 0.95f};
    const glm::vec4 panelBorder{0.30f, 0.46f, 0.50f, 1.0f};
    const glm::vec4 red{0.90f, 0.33f, 0.26f, 1.0f};

    using namespace shift_ui;
    const glm::vec4 green{.54f,.85f,.66f,1};
    const auto panel = [&](const Rect& rect, const glm::vec4& fill) {
        pushPanel(rect.x, rect.y, rect.right, rect.bottom, fill, panelBorder);
    };

    panel(top, panelFill);
    const auto weather = world.weather();
    const glm::vec4 weatherColor = weather == progression::Weather::Hujan
        ? glm::vec4{.55f,.80f,.98f,1} : weather == progression::Weather::Panas
        ? glm::vec4{1.0f,.72f,.28f,1} : glm::vec4{.62f,.90f,.70f,1};
    pushText(30, 67, 1.25f, weatherColor,
             std::string("CUACA ") + progression::weatherName(weather) +
             "  |  " + world.dayPeriod(), false);
    if (world.bannerTimer() > 0.0f) {
        const std::string banner = world.banner();
        // Keep the notification centered and let the font scale down before
        // the panel reaches the screen edges. The old expression placed the
        // text at `center + halfWidth`, which clipped long messages.
        const float bannerScale = std::min(2.8f, 2.8f * 1060.0f /
                                           std::max(1.0f, textWidth(banner, 2.8f)));
        const float bannerWidth = std::min(1140.0f, textWidth(banner, bannerScale) + 60.0f);
        const float bannerX = (kVirtualWidth - bannerWidth) * 0.5f;
        const float fade = std::clamp(world.bannerTimer() / 0.7f, 0.0f, 1.0f);
        pushPanel(bannerX, 94.0f, bannerX + bannerWidth, 138.0f,
                  {0.05f,0.10f,0.14f,0.94f * fade}, weatherColor);
        pushText((kVirtualWidth - textWidth(banner, bannerScale)) * 0.5f, 103.0f,
                 bannerScale, {weatherColor.r, weatherColor.g, weatherColor.b, fade}, banner, false);
    }
    const auto column = [&](float x, const std::string& label, const std::string& value,
                            const glm::vec4& color, float scale = 2.4f) {
        pushText(x, 22, 1.45f, muted, label, false);
        pushText(x, 41, scale, color, value, false);
    };
    const auto divider = [&](float x) {
        pushLine(x, 22, x, 59, 1, {.30f,.46f,.50f,.6f});
    };
    column(30, "WARVA", "HARI " + std::to_string(world.day()), cream);
    divider(158);
    column(174, "TARGET PENJUALAN", std::to_string(world.coins()) + " / " +
           std::to_string(world.coinTarget()) + " K", gold);
    const float coinRatio = std::clamp(float(world.coins()) / std::max(1, world.coinTarget()), 0.f, 1.f);
    pushRect(174, 61, 379, 64, {.15f,.22f,.26f,1});
    if (coinRatio > 0.f) pushRect(174, 61, 174 + 205 * coinRatio, 64, gold);
    divider(395);
    column(411, "SALDO", std::to_string(world.wallet()) + " K", cream);
    divider(600);
    const int seconds = std::max(0, static_cast<int>(std::ceil(world.timeLeft())));
    char clock[8];
    std::snprintf(clock, sizeof(clock), "%d:%02d", seconds / 60, seconds % 60);
    column(616, world.closing() ? "TUTUP" : "WAKTU", clock,
           world.timeLeft() < 15.f ? red : cream);
    divider(725);
    pushText(741, 22, 1.45f, muted, "REPUTASI", false);
    for (int i = 0; i < world.maxReputation(); ++i)
        pushDiamond(749.f + i * 22.f, 49.f, 7.5f, 7.5f,
                    i < world.reputation() ? red : glm::vec4{.25f,.26f,.27f,1});

    divider(905);
    const std::string playerName = profile.name.empty() ? "PEMAIN" : profile.name;
    const float nameScale = std::min(2.2f, 2.2f * 325.f / std::max(1.f, textWidth(playerName, 2.2f)));
    pushText(921, 22, nameScale, cream, playerName, false);
    pushText(921, 46, 1.55f, gold, "LV " + std::to_string(profile.level()) + "  EXP " +
             std::to_string(profile.levelExp()) + "/" + std::to_string(PlayerProfile::expPerLevel), false);
    if (world.combo() > 1) {
        const std::string combo = "COMBO X" + std::to_string(world.combo());
        pushPanel(1030, 70, 1238, 101, {.30f,.16f,.06f,.96f}, gold);
        pushText(1052, 77, 1.65f, gold, combo, false);
    }

    panel(bottom, panelFill);
    const auto button = [&](const Rect& rect, const std::string& label, bool selected) {
        panel(rect, selected ? glm::vec4{.15f,.31f,.26f,1} : glm::vec4{.09f,.15f,.17f,1});
        constexpr float scale = 1.55f;
        pushText(rect.x + (rect.right - rect.x - textWidth(label, scale)) * .5f, rect.y + 9,
                 scale, selected ? cream : muted, label, false);
    };
    const auto selected = world.shiftPanel();
    const auto& progress = world.progress();
    button(kitchen, "DAPUR " + std::to_string(world.cookingCount()) + "/" +
           std::to_string(progress.stoves()), selected == Panel::Kitchen);
    button(parkingTab, "PARKIR " + std::to_string(world.parkingUsed()) + "/" +
           std::to_string(world.parkingCapacity()), selected == Panel::Parking);
    const auto event = world.currentEvent();
    button(shift, event == progression::Event::None ? "SHIFT" : "SHIFT *", selected == Panel::Shift);
    std::string status = "KLIK PESANAN SIAP UNTUK ANTAR";
    glm::vec4 statusColor = muted;
    if (world.closing()) {
        status = "TUTUP - SELESAIKAN LAYANAN & RAPIKAN MEJA";
        statusColor = gold;
    } else if (world.toastTimer() > 0.f && !world.toast().empty()) {
        status = world.toast();
        statusColor = gold;
    } else if (world.cleaningTable() >= 0) {
        status = "PELAYAN: BERSIHKAN MEJA " + std::to_string(world.cleaningTable() + 1);
        statusColor = green;
    } else {
        status = world.objective();
        statusColor = world.day() == 1 ? gold : muted;
    }
    const float statusScale = std::min(1.7f, 1.7f * 475.f / std::max(1.f, textWidth(status, 1.7f)));
    pushText(516, 678, statusScale, statusColor, status, false);
    pushText(1010, 678, 1.5f, muted, world.parkingFocus() ? "TAB WARUNG" : "TAB PARKIR", false);
    pushText(1143, 678, 1.5f, muted, "ESC JEDA", false);

    if (selected != Panel::None && world.result() == ShiftResult::Playing) {
        panel(drawer, panelFill);
        button(dismiss, "X", false);
        const auto line = [&](float y, const std::string& label, const glm::vec4& color) {
            const float scale = std::min(1.65f, 1.65f * 296.f / std::max(1.f, textWidth(label, 1.65f)));
            pushText(28, y, scale, color, label, false);
        };
        if (selected == Panel::Kitchen) {
            const auto& inventory = world.inventory();
            pushText(28, 481, 2.f, gold, "DAPUR", false);
            line(509, "ANTRE " + std::to_string(world.kitchenWaiting()) + "  |  MENU " +
                 std::to_string(inventory.availableMenus()) + "/" + std::to_string(inventory.menuCount()), muted);
            if (const auto* order = world.cookingOrder()) {
                // Keep the local food artwork in the new upstream kitchen drawer.
                const int dish = std::clamp(static_cast<int>(order->dish), 0, 4);
                for (int row=0; row<food_icons::size; ++row)
                    for (int col=0; col<food_icons::size; ++col) {
                        const char pixel=food_icons::pixels[dish][row][col];
                        if (pixel=='.') continue;
                        const auto rgb=food_icons::color(pixel);
                        pushRect(142+col*1.5f,478+row*1.5f,143.5f+col*1.5f,479.5f+row*1.5f,
                                 {rgb.r,rgb.g,rgb.b,1});
                    }
                line(536, std::string(dishName(order->dish)) + "  " +
                     std::to_string(static_cast<int>(std::ceil(order->cookLeft))) + " D", cream);
                const float ratio = std::clamp(1.f - order->cookLeft / dishCook(order->dish), 0.f, 1.f);
                pushRect(28, 559, 328, 563, {.16f,.23f,.26f,1});
                if (ratio > 0.f) pushRect(28, 559, 28 + 300 * ratio, 563, green);
            } else {
                line(536, "KOMPOR KOSONG", muted);
            }
            for (int i = 0; i < economy::count; ++i) {
                const float x = 28.f + (i % 4) * 75.f;
                const float y = 580.f + (i / 4) * 23.f;
                const int stock = inventory.stock[i];
                pushText(x, y, 1.35f, stock == 0 ? red : stock <= 2 ? gold : cream,
                         std::string(economy::names[i]) + " " + std::to_string(stock), false);
            }
        } else if (selected == Panel::Parking) {
            pushText(28, 481, 2.f, gold, "PARKIR", false);
            line(509, "MOTOR " + std::to_string(world.parkingMotors()) + "/" + std::to_string(world.motorCapacity()) +
                 (world.layout().moreParking ? "  |  MOBIL " + std::to_string(world.parkingCars()) + "/1" : ""), cream);
            line(532, "ANTRE " + std::to_string(world.parkingWaiting()) + "/3  |  BATAL " +
                 std::to_string(world.parkingLost()), muted);
            line(554, "BAYAR " + std::to_string(world.parkingPaid()) + "  |  " +
                 formatRupiah(world.parkingIncome()), green);
            if (world.parkingWaiting() > 0)
                line(576, "SISA ANTRE TERDEPAN " + std::to_string(world.parkingWaitLeft()) + " D", gold);
            button(parkingPolicy, world.parkingQueueEnabled() ? "ANTRE DIIZINKAN  >" : "TOLAK JIKA PENUH  >", true);
        } else {
            pushText(28, 481, 2.f, gold, "RINGKASAN SHIFT", false);
            line(509, "USAHA LV " + std::to_string(progress.level()) + "  |  TIP " +
                 std::to_string(world.todayTips()) + " K", cream);
            line(532, "DILAYANI " + std::to_string(world.served()) + "  |  HILANG " +
                 std::to_string(world.lostCustomers()), muted);
            line(554, "MEJA PERLU DIBERSIHKAN " + std::to_string(world.dirtyTables()), green);
            line(576, std::string("CUACA ") + progression::weatherName(world.weather()) +
                 "  |  " + world.dayPeriod(), gold);
            line(597, progression::weatherDescription(world.weather()), muted);
            line(621, event == progression::Event::None
                 ? (progress.autoServe ? "ASISTEN AKTIF (2 K / PESANAN)" : "LAYANAN MANUAL")
                 : std::string("EVENT: ") + progression::name(event), muted);
        }
    }

    // --- Result overlay -----------------------------------------------------
    if (world.result() != ShiftResult::Playing) {
        flushUi();
        const bool won = world.result() == ShiftResult::Won;
        pushRect(0.0f, 0.0f, kVirtualWidth, kVirtualHeight,
                 {0.02f, 0.02f, 0.03f, 0.55f});
        pushPanel(340.0f, 214.0f, 940.0f, 610.0f, panelFill, panelBorder);
        pushRect(340.0f, 214.0f, 940.0f, 224.0f, won ? gold : red);

        const std::string title = won ? "SHIFT BERHASIL!" : "SHIFT GAGAL!";
        const float titleScale = 4.2f;
        pushText(640.0f - textWidth(title, titleScale) * 0.5f, 246.0f,
                 titleScale, won ? gold : red, title);
        pushText(640.0f - textWidth("WARUNG JAVA", 2.0f) * 0.5f, 300.0f, 2.0f,
                 muted, "WARUNG JAVA");

        const std::string coinsText =
            "KOIN " + std::to_string(world.coins()) + " / " +
            std::to_string(world.coinTarget());
        pushText(390.0f, 344.0f, 2.2f, cream, coinsText);
        pushText(390.0f, 374.0f, 2.2f, cream,
                 "DILAYANI " + std::to_string(world.served()));
        pushText(390.0f, 404.0f, 2.2f, cream,
                 "HILANG " + std::to_string(world.lostCustomers()));
        const auto report=world.dailyReport();
        const auto profit=report.profit();
        pushText(680,344,1.8f,muted,"PARKIR +"+std::to_string(report.parking)+" K");
        pushText(680,366,1.8f,muted,"BAHAN -"+std::to_string(report.ingredients)+" K");
        pushText(680,388,1.8f,muted,"OPERASI -"+std::to_string(report.overhead)+" K");
        pushText(680,410,2.0f,profit>=0?glm::vec4{.48f,.91f,.65f,1}:red,"LABA "+std::to_string(profit)+" K");
        pushText(680,432,1.5f,muted,"BELANJA "+std::to_string(report.purchases)+" K");
        if(world.toastTimer()>0.f && (world.toast().find("LAHAN")!=std::string::npos || world.toast().find("GAGAL SIMPAN")!=std::string::npos))
            pushText(390,426,1.5f,gold,world.toast());
        else if(world.toastTimer()>0.f && world.toast()=="SALDO BELUM CUKUP")
            pushText(390,426,1.5f,red,world.toast());
        else pushText(390,426,1.5f,muted,"PARKIR BATAL "+std::to_string(world.parkingLost())+"  BAYAR "+std::to_string(world.parkingPaid()));
        pushText(390,445,1.7f,cream,"SALDO "+std::to_string(world.wallet()));
        pushText(680,449,1.4f,muted,"TIP +"+std::to_string(world.todayTips())+" K | BATAL "+std::to_string(report.stockLost));
        const bool canP=!world.layout().moreParking&&world.wallet()>=map::parkingPrice;
        const bool canW=!world.layout().moreDining&&world.wallet()>=map::diningPrice;
        pushPanel(380,465,900,492,canP?glm::vec4{.14f,.33f,.26f,1.f}:glm::vec4{.16f,.18f,.19f,1.f},panelBorder);
        pushPanel(380,495,900,522,canW?glm::vec4{.14f,.33f,.26f,1.f}:glm::vec4{.16f,.18f,.19f,1.f},panelBorder);
        pushText(390,472,1.6f,canP?gold:muted,world.layout().moreParking?"PARKIR DIMILIKI (3 MOTOR + 1 MOBIL)":"P: +1 MOTOR +1 MOBIL  |  40 KOIN");
        pushText(390,502,1.6f,canW?gold:muted,world.layout().moreDining?"WARUNG DIMILIKI (KAPASITAS 5)":"W: KAPASITAS +2 MEJA | 60 KOIN");
        pushPanel(480,535,800,570,{.15f,.36f,.27f,1.f},panelBorder);
        const std::string again = "R: PERSIAPAN BESOK";
        pushText(640.0f - textWidth(again, 2.0f) * 0.5f, 540.0f, 2.0f, gold,
                 again);
        const std::string menu = "ESC: PAUSE / MENU";
        pushText(640.0f - textWidth(menu, 1.8f) * 0.5f, 575.0f, 1.8f, muted,
                 menu);
    }
}

void Renderer::pushQuad(float centerX, float bottomY, float width, float height,
                        const glm::vec4& color, const glm::vec2& uv0,
                        const glm::vec2& uv1) {
    const float left = centerX - width * 0.5f;
    const float right = centerX + width * 0.5f;
    const float top = bottomY - height;
    const float bottom = bottomY;

    vertices_.push_back({{left, top}, {uv0.x, uv0.y}, color});
    vertices_.push_back({{right, top}, {uv1.x, uv0.y}, color});
    vertices_.push_back({{right, bottom}, {uv1.x, uv1.y}, color});

    vertices_.push_back({{left, top}, {uv0.x, uv0.y}, color});
    vertices_.push_back({{right, bottom}, {uv1.x, uv1.y}, color});
    vertices_.push_back({{left, bottom}, {uv0.x, uv1.y}, color});
}

void Renderer::pushQuadTL(float x, float y, float width, float height,
                          const glm::vec4& color, const glm::vec2& uv0,
                          const glm::vec2& uv1) {
    const float right = x + width;
    const float bottom = y + height;

    vertices_.push_back({{x, y}, {uv0.x, uv0.y}, color});
    vertices_.push_back({{right, y}, {uv1.x, uv0.y}, color});
    vertices_.push_back({{right, bottom}, {uv1.x, uv1.y}, color});

    vertices_.push_back({{x, y}, {uv0.x, uv0.y}, color});
    vertices_.push_back({{right, bottom}, {uv1.x, uv1.y}, color});
    vertices_.push_back({{x, bottom}, {uv0.x, uv1.y}, color});
}

void Renderer::pushRect(float x0, float y0, float x1, float y1,
                        const glm::vec4& color) {
    pushQuadTL(x0, y0, x1 - x0, y1 - y0, color, whiteUV_, whiteUV_);
}

void Renderer::pushGradientRect(float x0, float y0, float x1, float y1,
                                const glm::vec4& topLeft,
                                const glm::vec4& topRight,
                                const glm::vec4& bottomRight,
                                const glm::vec4& bottomLeft) {
    vertices_.push_back({{x0, y0}, whiteUV_, topLeft});
    vertices_.push_back({{x1, y0}, whiteUV_, topRight});
    vertices_.push_back({{x1, y1}, whiteUV_, bottomRight});

    vertices_.push_back({{x0, y0}, whiteUV_, topLeft});
    vertices_.push_back({{x1, y1}, whiteUV_, bottomRight});
    vertices_.push_back({{x0, y1}, whiteUV_, bottomLeft});
}

void Renderer::pushDiamond(float centerX, float centerY, float halfWidth,
                           float halfHeight, const glm::vec4& color) {
    const glm::vec2 uv = whiteUV_;
    const glm::vec2 top{centerX, centerY - halfHeight};
    const glm::vec2 right{centerX + halfWidth, centerY};
    const glm::vec2 bottom{centerX, centerY + halfHeight};
    const glm::vec2 left{centerX - halfWidth, centerY};

    vertices_.push_back({top, uv, color});
    vertices_.push_back({right, uv, color});
    vertices_.push_back({bottom, uv, color});

    vertices_.push_back({top, uv, color});
    vertices_.push_back({bottom, uv, color});
    vertices_.push_back({left, uv, color});
}

void Renderer::pushPoly4(const glm::vec2& a, const glm::vec2& b,
                         const glm::vec2& c, const glm::vec2& d,
                         const glm::vec4& color) {
    const glm::vec2 uv = whiteUV_;
    vertices_.push_back({a, uv, color});
    vertices_.push_back({b, uv, color});
    vertices_.push_back({c, uv, color});

    vertices_.push_back({a, uv, color});
    vertices_.push_back({c, uv, color});
    vertices_.push_back({d, uv, color});
}

void Renderer::pushLine(float x0, float y0, float x1, float y1,
                        float thickness, const glm::vec4& color) {
    const glm::vec2 a{x0, y0};
    const glm::vec2 b{x1, y1};
    const glm::vec2 delta = b - a;
    const float length = glm::length(delta);
    if (length < 0.001f) return;

    const glm::vec2 normal{-delta.y / length * thickness * 0.5f,
                           delta.x / length * thickness * 0.5f};
    pushPoly4(a + normal, b + normal, b - normal, a - normal, color);
}

void Renderer::pushCircle(float centerX, float centerY, float radius,
                          const glm::vec4& color, int segments) {
    if (segments < 3) segments = 3;
    const glm::vec2 uv = whiteUV_;
    const glm::vec2 center{centerX, centerY};

    for (int i = 0; i < segments; ++i) {
        const float angle0 =
            (static_cast<float>(i) / static_cast<float>(segments)) * 2.0f * kPi;
        const float angle1 =
            (static_cast<float>(i + 1) / static_cast<float>(segments)) * 2.0f *
            kPi;
        const glm::vec2 p0{centerX + std::cos(angle0) * radius,
                           centerY + std::sin(angle0) * radius};
        const glm::vec2 p1{centerX + std::cos(angle1) * radius,
                           centerY + std::sin(angle1) * radius};

        vertices_.push_back({center, uv, color});
        vertices_.push_back({p0, uv, color});
        vertices_.push_back({p1, uv, color});
    }
}

void Renderer::pushPanel(float x0, float y0, float x1, float y1,
                         const glm::vec4& fill, const glm::vec4& border) {
    const glm::vec4 ink{0.035f, 0.055f, 0.10f, 0.96f};
    pushRect(x0 - 4.0f, y0 - 4.0f, x1 + 4.0f, y1 + 4.0f, ink);
    pushRect(x0 - 1.0f, y0 - 1.0f, x1 + 1.0f, y1 + 1.0f, border);
    pushRect(x0 + 2.0f, y0 + 2.0f, x1 - 2.0f, y1 - 2.0f, fill);
    pushLine(x0 + 6.0f, y0 + 5.0f, x1 - 6.0f, y0 + 5.0f, 2.0f,
             {0.94f, 0.84f, 0.64f, 0.16f});
    // Corner notches give panels a crisp pixel-frame silhouette.
    const glm::vec4 notch{0.98f, 0.75f, 0.39f, 0.82f};
    pushRect(x0 + 7.0f, y0 + 7.0f, x0 + 13.0f, y0 + 9.0f, notch);
    pushRect(x1 - 13.0f, y1 - 9.0f, x1 - 7.0f, y1 - 7.0f, notch);
}

void Renderer::pushText(float x, float y, float scale, const glm::vec4& color,
                        const std::string& text, bool shadow) {
    const float factor = scale * kFontScale;
    if (shadow) pushText(x+1,y+1,scale,{0,0,0,color.a*0.35f},text,false);
    float penX=0, penY=0;
    vertices_.swap(uiFont_.vertices);
    for (unsigned char c : text) {
        if (c<32 || c>126) c='?';
        stbtt_aligned_quad q{};
        stbtt_GetBakedQuad(uiFont_.glyphs, kFontAtlasSize, kFontAtlasSize,
                          c - 32, &penX, &penY, &q, 1);
        pushQuadTL(x + q.x0 * factor, y + (q.y0 + uiFont_.capHeight) * factor,
                   (q.x1-q.x0)*factor,(q.y1-q.y0)*factor,
                   color,{q.s0,q.t0},{q.s1,q.t1});
    }
    vertices_.swap(uiFont_.vertices);
}

float Renderer::textWidth(const std::string& text, float scale) const {
    float width=0;
    for (unsigned char c : text) {
        if (c<32 || c>126) c='?';
        width += uiFont_.glyphs[c-32].xadvance;
    }
    return width * scale * kFontScale;
}

void Renderer::pushKeycap(float x, float y, const std::string& label) {
    const float width = textWidth(label, 2.0f) + 14.0f;
    pushRect(x + 1.0f, y + 3.0f, x + width + 1.0f, y + 25.0f,
             {0.10f, 0.07f, 0.05f, 0.6f});
    pushRect(x, y, x + width, y + 22.0f, {0.92f, 0.84f, 0.68f, 1.0f});
    pushRect(x, y + 19.0f, x + width, y + 22.0f,
             {0.52f, 0.36f, 0.20f, 1.0f});
    pushText(x + 7.0f, y + 4.0f, 2.0f, {0.16f, 0.11f, 0.08f, 1.0f}, label,
             false);
}

void Renderer::flushUi() {
    flush(atlas_.id());
    vertices_.clear();
    vertices_.swap(uiFont_.vertices);
    flush(uiFont_.atlas.id());
    vertices_.clear();
}

void Renderer::flush(GLuint texture, bool pixelate) {
    if (vertices_.empty() || vao_ == 0) return;

    shader_.use();
    glUniformMatrix4fv(projectionLocation_, 1, GL_FALSE,
                       glm::value_ptr(projection_));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(textureLocation_, 0);
    glUniform2f(pixelSizeLocation_,
                static_cast<float>(kVirtualWidth) / static_cast<float>(kPixelBlock),
                static_cast<float>(kVirtualHeight) / static_cast<float>(kPixelBlock));
    glUniform1i(pixelateLocation_, pixelate ? 1 : 0);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices_.size() * sizeof(Vertex)),
                 vertices_.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices_.size()));
    glBindVertexArray(0);
}

} // namespace warva
