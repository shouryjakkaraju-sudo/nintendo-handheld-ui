#pragma once

#include <SDL.h>
#include <SDL_ttf.h>
#include <cmath>
#include <string>
#include <vector>

struct Color {
    Uint8 r, g, b, a;
};

struct Vec2 {
    float x = 0.f;
    float y = 0.f;
};

// Smooth spring for gel squish
class Spring {
public:
    float value = 0.f;
    float velocity = 0.f;
    float target = 0.f;
    float stiffness = 180.f;
    float damping = 14.f;

    void setTarget(float t) { target = t; }
    void snap(float v) { value = target = v; velocity = 0.f; }

    void update(float dt) {
        const float force = stiffness * (target - value) - damping * velocity;
        velocity += force * dt;
        value += velocity * dt;
    }
};

struct GelButton {
    std::string label;
    std::string emoji;
    Color accent{};
    float x = 0.f, y = 0.f, w = 0.f, h = 0.f;
    Spring pressSpring;
    Spring hoverSpring;
    Spring wobbleSpring;
    bool pressed = false;
    bool hovered = false;
};

struct DockItem {
    std::string label;
    Color color{};
    Spring scaleSpring;
    bool selected = false;
};

class GlassUI {
public:
    int screenW = 800;
    int screenH = 480;

    bool init(SDL_Renderer* renderer, TTF_Font* titleFont, TTF_Font* bodyFont);
    void handleEvent(const SDL_Event& e);
    void update(float dt);
    void render(SDL_Renderer* renderer);

    void setScreenSize(int w, int h) {
        screenW = w;
        screenH = h;
        layout();
    }

private:
    SDL_Renderer* renderer_ = nullptr;
    TTF_Font* titleFont_ = nullptr;
    TTF_Font* bodyFont_ = nullptr;

    std::vector<GelButton> tiles_;
    std::vector<DockItem> dock_;
    int selectedDock_ = 0;
    int focusedTile_ = 0;

    Spring pageSpring_;
    Spring statusPulse_;
    Spring shimmerPhase_;
    float time_ = 0.f;
    float dockSlide_ = 0.f;

    void layout();
    void drawGlassPanel(float x, float y, float w, float h, float radius, float alpha, float shimmer);
    void drawGelTile(const GelButton& tile, float globalAlpha);
    void drawDock();
    void drawTopBar();
    void drawAmbientOrbs();
    void drawHandheldBezel();

    bool pointInRect(float px, float py, float x, float y, float w, float h) const;
    Color lerpColor(const Color& a, const Color& b, float t) const;
};
