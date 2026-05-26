#!/usr/bin/env python3
"""Nintendo-style glass-gel UI for Raspberry Pi Zero 2 W + 5\" display."""

import os
import sys

import pygame

from config import FPS, FULLSCREEN, SCREEN_H, SCREEN_W
from glass_ui import GlassUI


def main() -> int:
    os.environ.setdefault("SDL_VIDEODRIVER", "x11")

    pygame.init()
    pygame.display.set_caption("Nintendo Handheld")

    flags = pygame.FULLSCREEN if FULLSCREEN else pygame.SHOWN
    screen = pygame.display.set_mode((SCREEN_W, SCREEN_H), flags)
    clock = pygame.time.Clock()

    ui = GlassUI(screen)
    ui.load_fonts()
    ui.layout()

    running = True
    while running:
        dt = clock.tick(FPS) / 1000.0

        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                running = False
            elif event.type == pygame.KEYDOWN and event.key == pygame.K_ESCAPE:
                running = False
            elif event.type == pygame.VIDEORESIZE and not FULLSCREEN:
                screen = pygame.display.set_mode(event.size, pygame.RESIZABLE)
                ui.screen = screen
                ui.resize(*event.size)
            else:
                ui.handle_event(event)

        ui.update(dt)
        ui.draw()
        pygame.display.flip()

    pygame.quit()
    return 0


if __name__ == "__main__":
    sys.exit(main())
