#pragma once

#include "Introduction.h"
#include "Scene3D.h"
#include "Shader.h"
#include "Texture.h"
#include "World.h"
#include <stb/stb_truetype.h>

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace warva {

class Renderer {
public:
    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool init(std::string& error);
    void shutdown();

    void render(const World& world, const PlayerProfile& profile,
                const Introduction& introduction, int framebufferWidth,
                int framebufferHeight, Page page, float uiTime, int menuHover,
                bool fullscreen, bool animated, bool canContinue, int volume = 65);

private:
    void drawFoodIcon(Dish dish, float x, float y, float pixel);
    struct Vertex {
        glm::vec2 position;
        glm::vec2 uv;
        glm::vec4 color;
    };

    struct Font {
        Texture atlas;
        stbtt_bakedchar glyphs[95]{};
        float capHeight = 0.0f;
        std::vector<Vertex> vertices;
    };

    struct CharacterUV {
        glm::vec2 topLeft;
        glm::vec2 bottomRight;
    };

    bool createAtlas(std::string& error);
    bool createUiAssets(std::string& error);
    bool createSceneTarget(std::string& error);

    void beginFrame();
    void presentFrame(int framebufferWidth, int framebufferHeight);
    void drawBackground(const World& world);
    void drawFloor(const World& world);
    void drawHover(const World& world);
    void drawShadows(const World& world);
    void drawEntities(const World& world);
    void drawWorldLabels(const World& world);
    void drawHud(const World& world, const PlayerProfile& profile);
    void drawIntroduction(int choice, const Introduction& introduction);
    void drawBuild(const World& world);
    void drawCharacterModel(int choice, float cx, float footY, float scale,
                            float yaw, float time, bool walking);
    void drawCharacterSelect(int selected, float time, bool animated);
    void drawTitlePage(Page page, float time, int hovered, bool fullscreen,
                       bool animated, bool canContinue, int volume);

    void drawTable(const World& world, const glm::vec2& foot, int variant);
    void drawCounter(const World& world, const glm::vec2& foot);
    void drawPlant(const World& world, const glm::vec2& foot, int variant);
    void drawBarrel(const glm::vec2& foot);
    void drawCrate(const glm::vec2& foot, int variant);
    void drawStool(float x, float y, int variant);

    void pushQuad(float centerX, float bottomY, float width, float height,
                  const glm::vec4& color, const glm::vec2& uv0,
                  const glm::vec2& uv1);
    void pushQuadTL(float x, float y, float width, float height,
                    const glm::vec4& color, const glm::vec2& uv0,
                    const glm::vec2& uv1);
    void pushRect(float x0, float y0, float x1, float y1,
                  const glm::vec4& color);
    void pushGradientRect(float x0, float y0, float x1, float y1,
                          const glm::vec4& topLeft, const glm::vec4& topRight,
                          const glm::vec4& bottomRight,
                          const glm::vec4& bottomLeft);
    void pushDiamond(float centerX, float centerY, float halfWidth,
                     float halfHeight, const glm::vec4& color);
    void pushPoly4(const glm::vec2& a, const glm::vec2& b, const glm::vec2& c,
                   const glm::vec2& d, const glm::vec4& color);
    void pushLine(float x0, float y0, float x1, float y1, float thickness,
                  const glm::vec4& color);
    void pushCircle(float centerX, float centerY, float radius,
                    const glm::vec4& color, int segments = 10);
    void pushPanel(float x0, float y0, float x1, float y1,
                   const glm::vec4& fill, const glm::vec4& border);
    void pushText(float x, float y, float scale, const glm::vec4& color,
                  const std::string& text, bool shadow = true);
    void pushKeycap(float x, float y, const std::string& label);
    float textWidth(const std::string& text, float scale) const;

    void flushUi();
    void flush(GLuint texture, bool pixelate = false);

    Shader shader_;
    Texture atlas_;
    Texture characterTexture_;
    Texture dialoguePortraits_;
    Texture titleFrame_;
    unsigned char* titleFrames_ = nullptr;
    int* titleDelays_ = nullptr;
    int titleFrameCount_ = 0;
    int titleFrameIndex_ = -1;
    int titleDurationMs_ = 0;
    int titleWidth_ = 0;
    int titleHeight_ = 0;
    Font uiFont_;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint sceneFbo_ = 0;
    GLuint sceneTexture_ = 0;
    GLuint sceneDepth_ = 0;
    Scene3D scene3d_;
    GLint projectionLocation_ = -1;
    GLint textureLocation_ = -1;
    GLint pixelSizeLocation_ = -1;
    GLint pixelateLocation_ = -1;
    glm::mat4 projection_{1.0f};
    glm::vec2 whiteUV_{0.0f};
    CharacterUV characterUV_[4][2];
    std::vector<Vertex> vertices_;
};

} // namespace warva
