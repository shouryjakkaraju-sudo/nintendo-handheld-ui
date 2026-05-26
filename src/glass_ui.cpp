#include "glass_ui.h"
#include <algorithm>

namespace {
constexpr float kPi = 3.14159265f;

float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}

float easeOutBack(float t) {
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.f;
    return 1.f + c3 * std::pow(t - 1.f, 3.f) + c1 * std::pow(t - 1.f, 2.f);
}

SDL_Color toSdl(const Color& c) {
    return SDL_Color{c.r, c.g, c.b, c.a};
}

void setBlend(SDL_Renderer* r) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
}
} // namespace

bool GlassUI::init(SDL_Renderer* renderer, TTF_Font* titleFont, TTF_Font* bodyFont) {
    renderer_ = renderer;
    titleFont_ = titleFont;
    bodyFont_ = bodyFont;

    tiles_ = {
        {"Games", "🎮", {230, 0, 18, 255}},
        {"Album", "📷", {0, 160, 220, 255}},
        {"Settings", "⚙️", {120, 120, 130, 255}},
        {"Store", "🛒", {255, 140, 0, 255}},
        {"Controllers", "🕹️", {80, 200, 120, 255}},
        {"Profile", "👤", {160, 90, 255, 255}},
    };

    dock_ = {
        {"Home", {230, 0, 18, 255}, {}, true},
        {"Apps", {0, 160, 220, 255}, {}, false},
        {"Sleep", {90, 90, 100, 255}, {}, false},
    };

    pageSpring_.snap(1.f);
    statusPulse_.snap(0.f);
    shimmerPhase_.snap(0.f);
    layout();
    return true;
}

void GlassUI::layout() {
    const float margin = screenW * 0.04f;
    const float topH = screenH * 0.14f;
    const float dockH = screenH * 0.16f;
    const float gridTop = topH + margin * 0.5f;
    const float gridBottom = screenH - dockH - margin;
    const float availH = gridBottom - gridTop;

    const int cols = 3;
    const int rows = 2;
    const float gap = margin * 0.55f;
    const float tileW = (screenW - margin * 2.f - gap * (cols - 1)) / cols;
    const float tileH = (availH - gap * (rows - 1)) / rows;

    for (int i = 0; i < static_cast<int>(tiles_.size()); ++i) {
        const int col = i % cols;
        const int row = i / cols;
        auto& t = tiles_[i];
        t.w = tileW;
        t.h = tileH;
        t.x = margin + col * (tileW + gap);
        t.y = gridTop + row * (tileH + gap);
        t.pressSpring.snap(0.f);
        t.hoverSpring.snap(0.f);
        t.wobbleSpring.snap(0.f);
    }
}

void GlassUI::handleEvent(const SDL_Event& e) {
    if (e.type == SDL_MOUSEMOTION) {
        for (auto& tile : tiles_) {
            tile.hovered = pointInRect(
                static_cast<float>(e.motion.x),
                static_cast<float>(e.motion.y),
                tile.x, tile.y, tile.w, tile.h);
            tile.hoverSpring.setTarget(tile.hovered ? 1.f : 0.f);
        }
    } else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
        for (int i = 0; i < static_cast<int>(tiles_.size()); ++i) {
            auto& tile = tiles_[i];
            if (pointInRect(
                    static_cast<float>(e.button.x),
                    static_cast<float>(e.button.y),
                    tile.x, tile.y, tile.w, tile.h)) {
                tile.pressed = true;
                tile.pressSpring.setTarget(1.f);
                tile.wobbleSpring.velocity = 6.f;
                focusedTile_ = i;
            }
        }

        const float dockY = screenH * 0.84f;
        const float dockH = screenH * 0.12f;
        const float itemW = screenW / static_cast<float>(dock_.size());
        for (int i = 0; i < static_cast<int>(dock_.size()); ++i) {
            if (pointInRect(
                    static_cast<float>(e.button.x),
                    static_cast<float>(e.button.y),
                    i * itemW, dockY, itemW, dockH)) {
                selectedDock_ = i;
                for (int j = 0; j < static_cast<int>(dock_.size()); ++j) {
                    dock_[j].selected = (j == i);
                    dock_[j].scaleSpring.setTarget(j == i ? 1.f : 0.f);
                }
            }
        }
    } else if (e.type == SDL_MOUSEBUTTONUP && e.button.button == SDL_BUTTON_LEFT) {
        for (auto& tile : tiles_) {
            tile.pressed = false;
            tile.pressSpring.setTarget(0.f);
        }
    } else if (e.type == SDL_KEYDOWN) {
        if (e.key.keysym.sym == SDLK_RIGHT)
            focusedTile_ = std::min(focusedTile_ + 1, static_cast<int>(tiles_.size()) - 1);
        if (e.key.keysym.sym == SDLK_LEFT)
            focusedTile_ = std::max(focusedTile_ - 1, 0);
        if (e.key.keysym.sym == SDLK_RETURN) {
            auto& tile = tiles_[focusedTile_];
            tile.pressSpring.setTarget(1.f);
            tile.wobbleSpring.velocity = 8.f;
        }
    } else if (e.type == SDL_KEYUP && e.key.keysym.sym == SDLK_RETURN) {
        tiles_[focusedTile_].pressSpring.setTarget(0.f);
    }
}

void GlassUI::update(float dt) {
    dt = clampf(dt, 0.f, 0.05f);
    time_ += dt;

    pageSpring_.setTarget(1.f);
    pageSpring_.update(dt);
    statusPulse_.setTarget(0.5f + 0.5f * std::sin(time_ * 2.2f));
    statusPulse_.update(dt);
    shimmerPhase_.setTarget(std::fmod(time_ * 0.35f, 1.f));
    shimmerPhase_.update(dt);

    dockSlide_ += (selectedDock_ - dockSlide_) * dt * 8.f;

    for (auto& tile : tiles_) {
        tile.pressSpring.update(dt);
        tile.hoverSpring.update(dt);
        tile.wobbleSpring.setTarget(0.f);
        tile.wobbleSpring.update(dt);
    }
    for (auto& item : dock_) {
        item.scaleSpring.setTarget(item.selected ? 1.f : 0.f);
        item.scaleSpring.update(dt);
    }
}

bool GlassUI::pointInRect(float px, float py, float x, float y, float w, float h) const {
    return px >= x && px <= x + w && py >= y && py <= y + h;
}

Color GlassUI::lerpColor(const Color& a, const Color& b, float t) const {
    t = clampf(t, 0.f, 1.f);
    return {
        static_cast<Uint8>(a.r + (b.r - a.r) * t),
        static_cast<Uint8>(a.g + (b.g - a.g) * t),
        static_cast<Uint8>(a.b + (b.b - a.b) * t),
        static_cast<Uint8>(a.a + (b.a - a.a) * t),
    };
}

void GlassUI::drawHandheldBezel() {
    setBlend(renderer_);
    SDL_SetRenderDrawColor(renderer_, 18, 18, 22, 255);
    SDL_RenderClear(renderer_);

    // Outer shell
    const SDL_Rect shell{0, 0, screenW, screenH};
    SDL_SetRenderDrawColor(renderer_, 32, 32, 38, 255);
    SDL_RenderFillRect(renderer_, &shell);

    // Screen inset
    const int inset = static_cast<int>(screenW * 0.02f);
    SDL_Rect screen{inset, inset, screenW - inset * 2, screenH - inset * 2};
    SDL_SetRenderDrawColor(renderer_, 12, 14, 20, 255);
    SDL_RenderFillRect(renderer_, &screen);
}

void GlassUI::drawAmbientOrbs() {
    setBlend(renderer_);
    const float pulse = statusPulse_.value;

    auto drawOrb = [&](float cx, float cy, float r, Color c) {
        for (int i = 8; i >= 1; --i) {
            const float t = static_cast<float>(i) / 8.f;
            const float rr = r * t;
            SDL_SetRenderDrawColor(
                renderer_, c.r, c.g, c.b,
                static_cast<Uint8>(c.a * (1.f - t) * 0.35f * pulse));
            for (int a = 0; a < 360; a += 12) {
                const float rad = a * kPi / 180.f;
                const int x = static_cast<int>(cx + std::cos(rad) * rr);
                const int y = static_cast<int>(cy + std::sin(rad) * rr);
                SDL_RenderDrawPoint(renderer_, x, y);
            }
        }
    };

    drawOrb(screenW * 0.15f, screenH * 0.2f, screenW * 0.22f, {230, 0, 18, 90});
    drawOrb(screenW * 0.85f, screenH * 0.75f, screenW * 0.18f, {0, 160, 220, 80});
}

void GlassUI::drawGlassPanel(float x, float y, float w, float h, float radius, float alpha, float shimmer) {
    setBlend(renderer_);

    // Shadow
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, static_cast<Uint8>(55 * alpha));
    SDL_Rect shadow{
        static_cast<int>(x + 4), static_cast<int>(y + 6),
        static_cast<int>(w), static_cast<int>(h)};
    SDL_RenderFillRect(renderer_, &shadow);

    // Frosted base (layered rects simulate blur)
    for (int layer = 0; layer < 4; ++layer) {
        const float t = layer / 3.f;
        const Uint8 base = static_cast<Uint8>(40 + t * 25);
        SDL_SetRenderDrawColor(
            renderer_, base + 20, base + 24, base + 35,
            static_cast<Uint8>((70 + t * 35) * alpha));
        SDL_Rect r{
            static_cast<int>(x + layer), static_cast<int>(y + layer),
            static_cast<int>(w - layer * 2), static_cast<int>(h - layer * 2)};
        SDL_RenderFillRect(renderer_, &r);
    }

    // Top gloss strip (gel highlight)
    const float glossH = h * 0.38f;
    for (int i = 0; i < static_cast<int>(glossH); ++i) {
        const float t = static_cast<float>(i) / glossH;
        SDL_SetRenderDrawColor(
            renderer_, 255, 255, 255,
            static_cast<Uint8>((45 - t * 40) * alpha));
        SDL_RenderDrawLine(
            renderer_,
            static_cast<int>(x + radius * 0.3f), static_cast<int>(y + i),
            static_cast<int>(x + w - radius * 0.3f), static_cast<int>(y + i));
    }

    // Shimmer sweep
    const float sweepX = x + (w + 120.f) * shimmer - 60.f;
    for (int i = 0; i < 40; ++i) {
        SDL_SetRenderDrawColor(renderer_, 255, 255, 255, static_cast<Uint8>(12 * alpha));
        SDL_RenderDrawLine(
            renderer_,
            static_cast<int>(sweepX + i), static_cast<int>(y),
            static_cast<int>(sweepX + i - 30), static_cast<int>(y + h));
    }

    // Border
    SDL_SetRenderDrawColor(renderer_, 255, 255, 255, static_cast<Uint8>(35 * alpha));
    SDL_Rect border{
        static_cast<int>(x), static_cast<int>(y),
        static_cast<int>(w), static_cast<int>(h)};
    SDL_RenderDrawRect(renderer_, &border);
}

void GlassUI::drawTopBar() {
    const float margin = screenW * 0.05f;
    const float barH = screenH * 0.11f;
    drawGlassPanel(margin, screenH * 0.03f, screenW - margin * 2.f, barH, 18.f, 0.92f, shimmerPhase_.value);

    if (!titleFont_) return;

    SDL_Surface* title = TTF_RenderUTF8_Blended(titleFont_, "Nintendo Handheld", toSdl({255, 255, 255, 255}));
    if (title) {
        SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, title);
        SDL_Rect dst{
            static_cast<int>(margin * 1.4f), static_cast<int>(screenH * 0.045f),
            title->w, title->h};
        SDL_RenderCopy(renderer_, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
        SDL_FreeSurface(title);
    }

    if (bodyFont_) {
        const std::string status = "● Online  |  Pi Zero 2 W  |  72%";
        SDL_Surface* sub = TTF_RenderUTF8_Blended(bodyFont_, status.c_str(), toSdl({200, 205, 220, 255}));
        if (sub) {
            SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, sub);
            SDL_Rect dst{
                static_cast<int>(screenW - margin * 1.4f - sub->w),
                static_cast<int>(screenH * 0.055f),
                sub->w, sub->h};
            SDL_RenderCopy(renderer_, tex, nullptr, &dst);
            SDL_DestroyTexture(tex);
            SDL_FreeSurface(sub);
        }
    }
}

void GlassUI::drawGelTile(const GelButton& tile, float globalAlpha) {
    const float press = tile.pressSpring.value;
    const float hover = tile.hoverSpring.value;
    const float wobble = tile.wobbleSpring.value;

    // Gel squash: press down = wider + shorter
    const float squashY = 1.f - press * 0.08f + hover * 0.02f;
    const float squashX = 1.f + press * 0.06f - wobble * 0.02f;
    const float lift = hover * 6.f - press * 4.f;
    const float scalePop = 1.f + easeOutBack(hover * 0.08f) * 0.04f;

    float drawW = tile.w * squashX * scalePop;
    float drawH = tile.h * squashY * scalePop;
    float drawX = tile.x + (tile.w - drawW) * 0.5f;
    float drawY = tile.y + (tile.h - drawH) * 0.5f - lift;

    const float alpha = globalAlpha * (0.85f + hover * 0.15f);
    drawGlassPanel(drawX, drawY, drawW, drawH, 22.f, alpha, shimmerPhase_.value + tile.x * 0.0003f);

    // Accent glow bar
    const int barH = static_cast<int>(drawH * 0.07f);
    SDL_SetRenderDrawColor(renderer_, tile.accent.r, tile.accent.g, tile.accent.b, static_cast<Uint8>(200 * alpha));
    SDL_Rect accentBar{
        static_cast<int>(drawX + 12), static_cast<int>(drawY + 12),
        static_cast<int>(drawW - 24), barH};
    SDL_RenderFillRect(renderer_, &accentBar);

    if (!bodyFont_) return;

    // Emoji as large icon
    SDL_Surface* icon = TTF_RenderUTF8_Blended(bodyFont_, tile.emoji.c_str(), toSdl({255, 255, 255, 255}));
    if (icon) {
        SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, icon);
        SDL_Rect dst{
            static_cast<int>(drawX + drawW * 0.5f - icon->w * 0.7f),
            static_cast<int>(drawY + drawH * 0.28f),
            static_cast<int>(icon->w * 1.4f), static_cast<int>(icon->h * 1.4f)};
        SDL_SetRenderDrawColor(renderer_, 255, 255, 255, static_cast<Uint8>(255 * alpha));
        SDL_RenderCopy(renderer_, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
        SDL_FreeSurface(icon);
    }

    SDL_Surface* label = TTF_RenderUTF8_Blended(bodyFont_, tile.label.c_str(), toSdl({245, 247, 255, 255}));
    if (label) {
        SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, label);
        SDL_Rect dst{
            static_cast<int>(drawX + 16), static_cast<int>(drawY + drawH - label->h - 16),
            label->w, label->h};
        SDL_RenderCopy(renderer_, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
        SDL_FreeSurface(label);
    }

    // Focus ring (keyboard / d-pad)
    if (&tile == &tiles_[focusedTile_]) {
        SDL_SetRenderDrawColor(renderer_, 255, 255, 255, static_cast<Uint8>(80 + hover * 80));
        SDL_Rect focus{
            static_cast<int>(drawX - 3), static_cast<int>(drawY - 3),
            static_cast<int>(drawW + 6), static_cast<int>(drawH + 6)};
        SDL_RenderDrawRect(renderer_, &focus);
    }
}

void GlassUI::drawDock() {
    const float margin = screenW * 0.04f;
    const float dockY = screenH * 0.84f;
    const float dockH = screenH * 0.12f;
    drawGlassPanel(margin, dockY, screenW - margin * 2.f, dockH, 20.f, 0.95f, shimmerPhase_.value);

    const float itemW = (screenW - margin * 2.f) / static_cast<float>(dock_.size());
    const float pillX = margin + dockSlide_ * itemW + itemW * 0.18f;
    const float pillW = itemW * 0.64f;
    const float pillY = dockY + dockH * 0.18f;
    const float pillH = dockH * 0.64f;

    // Sliding gel selection pill
    drawGlassPanel(pillX, pillY, pillW, pillH, 16.f, 0.55f, shimmerPhase_.value);
    SDL_SetRenderDrawColor(renderer_, 230, 0, 18, 40);
    SDL_Rect pillTint{
        static_cast<int>(pillX), static_cast<int>(pillY),
        static_cast<int>(pillW), static_cast<int>(pillH)};
    SDL_RenderFillRect(renderer_, &pillTint);

    for (int i = 0; i < static_cast<int>(dock_.size()); ++i) {
        const auto& item = dock_[i];
        const float scale = 1.f + item.scaleSpring.value * 0.12f;
        const float cx = margin + (i + 0.5f) * itemW;
        const float cy = dockY + dockH * 0.5f;

        if (bodyFont_) {
            SDL_Surface* txt = TTF_RenderUTF8_Blended(
                bodyFont_, item.label.c_str(),
                toSdl(lerpColor({180, 185, 200, 255}, {255, 255, 255, 255}, item.scaleSpring.value)));
            if (txt) {
                SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, txt);
                SDL_Rect dst{
                    static_cast<int>(cx - txt->w * 0.5f * scale),
                    static_cast<int>(cy - txt->h * 0.5f * scale),
                    static_cast<int>(txt->w * scale), static_cast<int>(txt->h * scale)};
                SDL_RenderCopy(renderer_, tex, nullptr, &dst);
                SDL_DestroyTexture(tex);
                SDL_FreeSurface(txt);
            }
        }
    }
}

void GlassUI::render(SDL_Renderer* renderer) {
    renderer_ = renderer;
    drawHandheldBezel();
    drawAmbientOrbs();
    drawTopBar();

    const float pageAlpha = clampf(pageSpring_.value, 0.f, 1.f);
    for (const auto& tile : tiles_) {
        drawGelTile(tile, pageAlpha);
    }
    drawDock();
}
