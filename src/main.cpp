#include "glass_ui.h"

#include <SDL.h>
#include <SDL_ttf.h>

#include <iostream>
#include <string>
#include <vector>

namespace {
constexpr int kDefaultW = 800;
constexpr int kDefaultH = 480;

TTF_Font* tryOpenFont(int size) {
    const std::vector<std::string> paths = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/segoeuib.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
    };

    for (const auto& path : paths) {
        if (TTF_Font* font = TTF_OpenFont(path.c_str(), size)) {
            return font;
        }
    }
    return nullptr;
}
} // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    int width = kDefaultW;
    int height = kDefaultH;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << '\n';
        return 1;
    }

    if (TTF_Init() != 0) {
        std::cerr << "TTF_Init failed: " << TTF_GetError() << '\n';
        SDL_Quit();
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Nintendo Handheld UI",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width,
        height,
        SDL_WINDOW_SHOWN);

    if (!window) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << '\n';
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    if (!renderer) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer) {
        std::cerr << "SDL_CreateRenderer failed: " << SDL_GetError() << '\n';
        SDL_DestroyWindow(window);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    TTF_Font* titleFont = tryOpenFont(26);
    TTF_Font* bodyFont = tryOpenFont(18);
    if (!titleFont || !bodyFont) {
        std::cerr << "Could not load a system font. Install DejaVu or use Windows fonts.\n";
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    GlassUI ui;
    ui.setScreenSize(width, height);
    if (!ui.init(renderer, titleFont, bodyFont)) {
        std::cerr << "UI init failed\n";
        TTF_CloseFont(titleFont);
        TTF_CloseFont(bodyFont);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    bool running = true;
    Uint64 lastTicks = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = false;
            } else if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) {
                running = false;
            } else if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_RESIZED) {
                width = e.window.data1;
                height = e.window.data2;
                ui.setScreenSize(width, height);
            } else {
                ui.handleEvent(e);
            }
        }

        const Uint64 now = SDL_GetPerformanceCounter();
        const float dt = static_cast<float>((now - lastTicks) / freq);
        lastTicks = now;

        ui.update(dt);
        ui.render(renderer);
        SDL_RenderPresent(renderer);
    }

    TTF_CloseFont(titleFont);
    TTF_CloseFont(bodyFont);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
    return 0;
}
