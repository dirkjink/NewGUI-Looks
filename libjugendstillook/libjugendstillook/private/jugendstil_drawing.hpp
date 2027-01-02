// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libjugendstillook/private/jugendstil_colors.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/text/text_system.hpp>

namespace jugendstillook::details {

using ngui::look::BorderFlags;
using ngui::look::ControlStateFlags;
using ngui::look::DrawContext;

[[nodiscard]] float scaled(float length, const ngui::text::TextSystem& text);

[[nodiscard]] gfx::Point center(const gfx::Rect& rect);
[[nodiscard]] gfx::Rect disk(gfx::Point point, float radius);

[[nodiscard]] gfx::Color edge_color(const Palette& palette,
                                    ControlStateFlags flags);

// Each line follows just the exposed sides, so joined controls can share an
// edge.
void inlay(gfx::Canvas& canvas, gfx::RRect shape, gfx::Color edge,
           gfx::Color trim, gfx::Color face,
           BorderFlags borders = ngui::look::all_borders);

void diamond(gfx::Canvas& canvas, gfx::Point point, float half_width,
             float half_height, gfx::Color color);
void jewel(gfx::Canvas& canvas, gfx::Point point, float half_width,
           gfx::Color trim, gfx::Color inset);
void check(gfx::Canvas& canvas, gfx::Rect square, gfx::Color color);
void arrow(gfx::Canvas& canvas, gfx::Rect box,
           ngui::look::ArrowDirection direction, gfx::Color color);

void dragonfly(gfx::Canvas& canvas, gfx::Point origin, bool active);
void blossom(gfx::Canvas& canvas, gfx::Point point, float radius);
void medallion(gfx::Canvas& canvas, gfx::Rect square, bool flowering,
               gfx::Color edge);
// Mirroring a spray about its flower fits the same design to the two
// ends of a button, the title and either direction of a scroll bar.
struct Spray {
  gfx::Point origin{};
  float length = 0;
  float height = 0;
  bool reverse = false;
  bool vertical = false;
};
void sprig(gfx::Canvas& canvas, const Spray& spray, gfx::Color stem,
           gfx::Color foliage);
void button_spray(gfx::Canvas& canvas, const Spray& spray, gfx::Color stem,
                  gfx::Color foliage);
void flourish(gfx::Canvas& canvas, const Spray& spray, bool active);

}  // namespace jugendstillook::details
