// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libjugendstillook/jugendstil_tree.hpp>
#include <libjugendstillook/private/jugendstil_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>

namespace jugendstillook::details::tree {

inline constexpr auto enamel = hex(0x154838);
inline constexpr auto trim = hex(0xDCAE59);
inline constexpr auto twig = hex(0x9B8043);
inline constexpr auto focus = hex(0x087965);

enum class Motif : std::uint8_t {
  left_cap,
  right_cap,
  clear,
  spray,
  divider,
  home,
  folder_open,
  folder_closed,
  vine,
  arrow,
  feather,
  red_seal,
  violet_seal
};

// The local axes are the original SVG axes. The scroll bars can rotate
// the same curves by a quarter turn.
struct Placement {
  gfx::Point at{};
  float x = 1;
  float y = 1;
  bool vertical = false;
  float opacity = 1;
};

void motif(gfx::Canvas& canvas, Motif part, Placement place);
void flower(gfx::Canvas& canvas, TreeFlower part, gfx::Point at, float scale);

[[nodiscard]] gfx::Color paper(const Palette& palette);
[[nodiscard]] gfx::Color selection(const Palette& palette);
[[nodiscard]] gfx::Color lettering(const Palette& palette, bool selected);
void row_background(DrawContext& ctx, gfx::Rect row, ControlStateFlags flags);
void latch(gfx::Canvas& canvas, gfx::Rect rect, bool expanded,
           ControlStateFlags flags);
void track(DrawContext& ctx, gfx::Rect box, bool vertical,
           ControlStateFlags flags);
void scroll_button(DrawContext& ctx, gfx::Rect box,
                   ngui::look::ArrowDirection direction,
                   ControlStateFlags flags, bool down);
void scroll_thumb(DrawContext& ctx, gfx::Rect box, bool vertical,
                  ControlStateFlags flags);

void guide(gfx::Canvas& canvas, gfx::Point origin, float y, float end,
           gfx::Color color, bool terminal, float scale);

}  // namespace jugendstillook::details::tree
