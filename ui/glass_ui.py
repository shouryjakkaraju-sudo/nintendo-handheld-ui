"""Nintendo Switch–style glass-gel home screen for pygame."""

from __future__ import annotations

import math
from dataclasses import dataclass, field

import pygame

from config import (
    COLOR_BG_BOTTOM,
    COLOR_BG_TOP,
    COLOR_NINTENDO_RED,
    COLOR_SHELL,
    COLOR_TEXT,
    COLOR_TEXT_DIM,
    SCREEN_H,
    SCREEN_W,
)
from spring import Spring


def clamp(v: float, lo: float, hi: float) -> float:
    return max(lo, min(hi, v))


def lerp(a: float, b: float, t: float) -> float:
    return a + (b - a) * t


def lerp_color(c1: tuple[int, ...], c2: tuple[int, ...], t: float) -> tuple[int, int, int]:
    t = clamp(t, 0.0, 1.0)
    return (
        int(c1[0] + (c2[0] - c1[0]) * t),
        int(c1[1] + (c2[1] - c1[1]) * t),
        int(c1[2] + (c2[2] - c1[2]) * t),
    )


@dataclass
class Tile:
    label: str
    icon: str
    accent: tuple[int, int, int]
    rect: pygame.Rect = field(default_factory=pygame.Rect)
    press: Spring = field(default_factory=Spring)
    hover: Spring = field(default_factory=Spring)
    wobble: Spring = field(default_factory=Spring)
    hovered: bool = False
    pressed: bool = False


@dataclass
class DockTab:
    label: str
    selected: bool = False
    scale: Spring = field(default_factory=Spring)


class GlassUI:
    def __init__(self, screen: pygame.Surface):
        self.screen = screen
        self.w, self.h = screen.get_size()
        self.font_title: pygame.font.Font | None = None
        self.font_body: pygame.font.Font | None = None
        self.font_icon: pygame.font.Font | None = None

        self.tiles = [
            Tile("Games", "🎮", (230, 0, 18)),
            Tile("Album", "📷", (0, 160, 220)),
            Tile("Settings", "⚙", (120, 120, 130)),
            Tile("Store", "🛒", (255, 140, 0)),
            Tile("Controllers", "🕹", (80, 200, 120)),
            Tile("Profile", "👤", (160, 90, 255)),
        ]
        self.dock = [
            DockTab("Home", selected=True),
            DockTab("Apps"),
            DockTab("Sleep"),
        ]
        self.selected_dock = 0
        self.focused_tile = 0
        self.time = 0.0
        self.shimmer = Spring(0.0, stiffness=4.0, damping=8.0)
        self.pulse = Spring(0.0, stiffness=8.0, damping=6.0)
        self.dock_slide = 0.0

        for tab in self.dock:
            tab.scale.snap(1.0 if tab.selected else 0.0)

    def load_fonts(self) -> None:
        names = ["segoeui", "segoeuib", "arial", "dejavusans", "freesans"]
        for name in names:
            try:
                self.font_title = pygame.font.SysFont(name, 24, bold=True)
                self.font_body = pygame.font.SysFont(name, 16)
                self.font_icon = pygame.font.SysFont(name, 36)
                return
            except Exception:
                continue
        self.font_title = pygame.font.Font(None, 28)
        self.font_body = pygame.font.Font(None, 18)
        self.font_icon = pygame.font.Font(None, 40)

    def layout(self) -> None:
        margin = self.w * 0.04
        top_h = self.h * 0.14
        dock_h = self.h * 0.16
        grid_top = top_h + margin * 0.5
        grid_bottom = self.h - dock_h - margin
        cols, rows = 3, 2
        gap = margin * 0.55
        tile_w = (self.w - margin * 2 - gap * (cols - 1)) / cols
        tile_h = (grid_bottom - grid_top - gap * (rows - 1)) / rows

        for i, tile in enumerate(self.tiles):
            col, row = i % cols, i // cols
            tile.rect = pygame.Rect(
                int(margin + col * (tile_w + gap)),
                int(grid_top + row * (tile_h + gap)),
                int(tile_w),
                int(tile_h),
            )
            tile.press.snap(0.0)
            tile.hover.snap(0.0)
            tile.wobble.snap(0.0)

    def resize(self, w: int, h: int) -> None:
        self.w, self.h = w, h
        self.layout()

    def handle_event(self, event: pygame.event.Event) -> None:
        if event.type == pygame.MOUSEMOTION:
            for tile in self.tiles:
                tile.hovered = tile.rect.collidepoint(event.pos)
                tile.hover.set_target(1.0 if tile.hovered else 0.0)

        elif event.type == pygame.MOUSEBUTTONDOWN and event.button == 1:
            for i, tile in enumerate(self.tiles):
                if tile.rect.collidepoint(event.pos):
                    tile.pressed = True
                    tile.press.set_target(1.0)
                    tile.wobble.velocity = 6.0
                    self.focused_tile = i

            dock_rect = self._dock_rect()
            item_w = dock_rect.w / len(self.dock)
            for i, tab in enumerate(self.dock):
                tab_rect = pygame.Rect(
                    dock_rect.x + int(i * item_w),
                    dock_rect.y,
                    int(item_w),
                    dock_rect.h,
                )
                if tab_rect.collidepoint(event.pos):
                    self._select_dock(i)

        elif event.type == pygame.MOUSEBUTTONUP and event.button == 1:
            for tile in self.tiles:
                tile.pressed = False
                tile.press.set_target(0.0)

        elif event.type == pygame.KEYDOWN:
            if event.key == pygame.K_RIGHT:
                self.focused_tile = min(self.focused_tile + 1, len(self.tiles) - 1)
            elif event.key == pygame.K_LEFT:
                self.focused_tile = max(self.focused_tile - 1, 0)
            elif event.key in (pygame.K_RETURN, pygame.K_SPACE):
                t = self.tiles[self.focused_tile]
                t.press.set_target(1.0)
                t.wobble.velocity = 8.0
            elif event.key == pygame.K_TAB:
                self._select_dock((self.selected_dock + 1) % len(self.dock))

        elif event.type == pygame.KEYUP and event.key in (pygame.K_RETURN, pygame.K_SPACE):
            self.tiles[self.focused_tile].press.set_target(0.0)

    def _select_dock(self, index: int) -> None:
        self.selected_dock = index
        for i, tab in enumerate(self.dock):
            tab.selected = i == index
            tab.scale.set_target(1.0 if tab.selected else 0.0)

    def _dock_rect(self) -> pygame.Rect:
        margin = int(self.w * 0.04)
        y = int(self.h * 0.84)
        h = int(self.h * 0.12)
        return pygame.Rect(margin, y, self.w - margin * 2, h)

    def update(self, dt: float) -> None:
        dt = clamp(dt, 0.0, 0.05)
        self.time += dt
        self.shimmer.set_target((self.time * 0.35) % 1.0)
        self.shimmer.update(dt)
        self.pulse.set_target(0.5 + 0.5 * math.sin(self.time * 2.2))
        self.pulse.update(dt)
        self.dock_slide += (self.selected_dock - self.dock_slide) * dt * 8.0

        for tile in self.tiles:
            tile.press.update(dt)
            tile.hover.update(dt)
            tile.wobble.set_target(0.0)
            tile.wobble.update(dt)
        for tab in self.dock:
            tab.scale.update(dt)

    def draw(self) -> None:
        self._draw_background()
        self._draw_orbs()
        self._draw_top_bar()
        for i, tile in enumerate(self.tiles):
            self._draw_tile(tile, focused=(i == self.focused_tile))
        self._draw_dock()

    def _draw_background(self) -> None:
        self.screen.fill(COLOR_SHELL)
        inset = int(self.w * 0.02)
        inner = pygame.Rect(inset, inset, self.w - inset * 2, self.h - inset * 2)
        for y in range(inner.h):
            t = y / max(inner.h - 1, 1)
            color = lerp_color(COLOR_BG_TOP, COLOR_BG_BOTTOM, t)
            pygame.draw.line(
                self.screen,
                color,
                (inner.x, inner.y + y),
                (inner.x + inner.w, inner.y + y),
            )

    def _draw_orbs(self) -> None:
        pulse = self.pulse.value
        for cx, cy, radius, color in (
            (self.w * 0.15, self.h * 0.2, self.w * 0.22, (230, 0, 18)),
            (self.w * 0.85, self.h * 0.75, self.w * 0.18, (0, 160, 220)),
        ):
            surf = pygame.Surface((int(radius * 2), int(radius * 2)), pygame.SRCALPHA)
            for i in range(8, 0, -1):
                t = i / 8
                alpha = int(90 * (1 - t) * pulse * 0.35)
                pygame.draw.circle(
                    surf,
                    (*color, alpha),
                    (int(radius), int(radius)),
                    int(radius * t),
                )
            self.screen.blit(surf, (int(cx - radius), int(cy - radius)))

    def _glass_panel(
        self,
        rect: pygame.Rect,
        alpha: float = 0.9,
        shimmer_offset: float = 0.0,
        radius: int = 16,
    ) -> None:
        a = int(255 * clamp(alpha, 0.0, 1.0))
        shadow = rect.move(4, 6)
        pygame.draw.rect(self.screen, (0, 0, 0, 55), shadow, border_radius=radius)

        glass = pygame.Surface((rect.w, rect.h), pygame.SRCALPHA)
        for layer in range(4):
            t = layer / 3
            base = int(40 + t * 25)
            inset = layer
            r = pygame.Rect(inset, inset, rect.w - inset * 2, rect.h - inset * 2)
            pygame.draw.rect(
                glass,
                (base + 20, base + 24, base + 35, int((70 + t * 35) * alpha)),
                r,
                border_radius=max(4, radius - layer),
            )

        gloss_h = int(rect.h * 0.38)
        for i in range(gloss_h):
            t = i / max(gloss_h, 1)
            pygame.draw.line(
                glass,
                (255, 255, 255, int((45 - t * 40) * alpha)),
                (int(radius * 0.3), i),
                (rect.w - int(radius * 0.3), i),
            )

        sweep_x = int((rect.w + 120) * shimmer_offset - 60)
        for i in range(40):
            pygame.draw.line(
                glass,
                (255, 255, 255, int(12 * alpha)),
                (sweep_x + i, 0),
                (sweep_x + i - 30, rect.h),
            )

        pygame.draw.rect(glass, (255, 255, 255, int(35 * alpha)), glass.get_rect(), 2, border_radius=radius)
        self.screen.blit(glass, rect.topleft)

    def _draw_top_bar(self) -> None:
        margin = int(self.w * 0.04)
        bar = pygame.Rect(margin, int(self.h * 0.03), self.w - margin * 2, int(self.h * 0.11))
        self._glass_panel(bar, shimmer_offset=self.shimmer.value)

        if self.font_title:
            title = self.font_title.render("Nintendo Handheld", True, COLOR_TEXT)
            self.screen.blit(title, (bar.x + 14, bar.y + 10))
        if self.font_body:
            status = self.font_body.render("● Online  |  Pi Zero 2 W  |  72%", True, COLOR_TEXT_DIM)
            self.screen.blit(status, (bar.right - status.get_width() - 14, bar.y + 14))

    def _draw_tile(self, tile: Tile, focused: bool) -> None:
        press = tile.press.value
        hover = tile.hover.value
        wobble = tile.wobble.value

        squash_y = 1.0 - press * 0.08 + hover * 0.02
        squash_x = 1.0 + press * 0.06 - wobble * 0.02
        lift = hover * 6 - press * 4
        pop = 1.0 + hover * 0.04

        draw_w = int(tile.rect.w * squash_x * pop)
        draw_h = int(tile.rect.h * squash_y * pop)
        draw_x = tile.rect.centerx - draw_w // 2
        draw_y = int(tile.rect.centery - draw_h // 2 - lift)
        draw_rect = pygame.Rect(draw_x, draw_y, draw_w, draw_h)

        alpha = 0.85 + hover * 0.15
        self._glass_panel(
            draw_rect,
            alpha=alpha,
            shimmer_offset=(self.shimmer.value + tile.rect.x * 0.0003) % 1.0,
        )

        accent = pygame.Rect(draw_rect.x + 12, draw_rect.y + 12, draw_rect.w - 24, max(6, draw_rect.h // 14))
        pygame.draw.rect(self.screen, tile.accent, accent, border_radius=4)

        if self.font_icon:
            icon = self.font_icon.render(tile.icon, True, COLOR_TEXT)
            self.screen.blit(
                icon,
                icon.get_rect(center=(draw_rect.centerx, draw_rect.centery - 8)),
            )
        if self.font_body:
            label = self.font_body.render(tile.label, True, COLOR_TEXT)
            self.screen.blit(label, (draw_rect.x + 16, draw_rect.bottom - label.get_height() - 14))

        if focused:
            pygame.draw.rect(self.screen, (255, 255, 255, 80 + int(hover * 80)), draw_rect.inflate(6, 6), 2, border_radius=18)

    def _draw_dock(self) -> None:
        dock = self._dock_rect()
        self._glass_panel(dock, shimmer_offset=self.shimmer.value, radius=18)

        item_w = dock.w / len(self.dock)
        pill_w = item_w * 0.64
        pill_x = dock.x + self.dock_slide * item_w + item_w * 0.18
        pill = pygame.Rect(int(pill_x), dock.y + int(dock.h * 0.18), int(pill_w), int(dock.h * 0.64))
        self._glass_panel(pill, alpha=0.55, radius=14)
        tint = pygame.Surface(pill.size, pygame.SRCALPHA)
        tint.fill((*COLOR_NINTENDO_RED, 40))
        self.screen.blit(tint, pill.topleft)

        if not self.font_body:
            return
        for i, tab in enumerate(self.dock):
            cx = dock.x + (i + 0.5) * item_w
            cy = dock.centery
            color = lerp_color(COLOR_TEXT_DIM, COLOR_TEXT, tab.scale.value)
            scale = 1.0 + tab.scale.value * 0.12
            text = self.font_body.render(tab.label, True, color)
            tw, th = int(text.get_width() * scale), int(text.get_height() * scale)
            scaled = pygame.transform.smoothscale(text, (max(1, tw), max(1, th)))
            self.screen.blit(scaled, scaled.get_rect(center=(int(cx), cy)))
