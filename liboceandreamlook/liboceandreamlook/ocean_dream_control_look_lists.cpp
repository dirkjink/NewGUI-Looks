// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboceandreamlook/private/ocean_dream_colors.hpp>
#include <liboceandreamlook/private/ocean_dream_control_look.hpp>
#include <liboceandreamlook/private/ocean_dream_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cmath>

// The look Ocean Dream's menus and lists. All sizes and colors:
// docs/looks/ocean-dream-look.md.

namespace oceandreamlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus: the line of the text between the edges of an item ---
constexpr float menu_item_room = 3;
// the mark of an item, and the label after it; from the left side of the item
constexpr float menu_mark_left = 8;
constexpr float menu_mark_size = 8;
constexpr float menu_label_left = 21;

// --- Lists ---

}  // namespace

// --- Menus ---

void OceanDreamControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // two lines part it from what is below
    const Theme theme = theme_of(context.palette);
    fill(context.canvas, rect, theme.paper);
    gfx::Rect edge = rect;
    draw_lines(context.canvas, edge, theme.bar_light, Border::bottom);
    draw_lines(context.canvas, edge, theme.shade, Border::bottom);
  }
}

void OceanDreamControlLook::draw_menu_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // the line around it is NewGUI's
    const Theme theme = theme_of(context.palette);
    draw_face(
        context.canvas, rect,
        {.color = theme.paper, .light = theme.light, .shade = theme.shade});
  }
}

void OceanDreamControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    fill_rounded(context.canvas, rect, theme_of(context.palette).accent);
  }
}

void OceanDreamControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    fill_rounded(context.canvas, rect, theme_of(context.palette).accent);
  }
}

Insets OceanDreamControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = flat_look().menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void OceanDreamControlLook::draw_menu_item_mark(DrawContext& context,
                                                const gfx::Rect& margin,
                                                const gfx::Color& color,
                                                ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  const float size = scaled(menu_mark_size, context.text);
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float top = margin.y0 + std::floor((margin.height() - size) / 2);
  const gfx::Rect mark{left, top, left + size, top + size};
  if (!(top >= margin.y0) || !(mark.x1 <= margin.x1)) {
    return;
  }
  // a tick in the color of the label
  draw_tick(context.canvas, mark,
            flags.has(ControlState::disabled) ? theme_of(context.palette).gray
                                              : color,
            size / menu_mark_size);
}

// --- Lists ---

gfx::Color OceanDreamControlLook::list_item_text_color(
    const Palette& palette, ControlStateFlags flags, ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void OceanDreamControlLook::draw_list_latch(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    bool expanded, ControlStateFlags flags, ListKind /*kind*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    draw_latch(context.canvas, rect, expanded, text_color_of(theme, flags),
               theme.field, scale_of(context.text));
  }
}

// --- Column lists ---

void OceanDreamControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a button, up to the next one
  const State hovered =
      flags.has(ControlState::hover) ? State::hover : State::rest;
  draw_box(
      context.canvas, rect,
      button_face(theme_of(context.palette),
                  flags.has(ControlState::clicked) ? State::pressed : hovered));
}

void OceanDreamControlLook::draw_column_title_separator(
    DrawContext& /*context*/, gfx::Rect /*rect*/, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation /*orientation*/) const {
  // each title has its own line
}

void OceanDreamControlLook::draw_sort_indicator(DrawContext& context,
                                                gfx::Rect rect,
                                                const gfx::Color& /*base*/,
                                                bool ascending,
                                                bool primary) const {
  // it points to where the values get larger
  const Theme theme = theme_of(context.palette);
  draw_scaled_arrow(context.canvas, rect,
                    ascending ? ArrowDirection::down : ArrowDirection::up,
                    primary ? theme.ink : theme.gray, scale_of(context.text),
                    5);
}

gfx::Color OceanDreamControlLook::column_title_text_color(
    const Palette& palette) const {
  return theme_of(palette).ink;
}

}  // namespace oceandreamlook::details
