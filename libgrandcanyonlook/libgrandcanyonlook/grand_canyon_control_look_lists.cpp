// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgrandcanyonlook/private/grand_canyon_colors.hpp>
#include <libgrandcanyonlook/private/grand_canyon_control_look.hpp>
#include <libgrandcanyonlook/private/grand_canyon_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cmath>

// The look Grand Canyon's menus and lists. All sizes and colors:
// docs/looks/grand-canyon-look.md.

namespace grandcanyonlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus: the line of the text between the edges of an item ---
constexpr float menu_item_room = 3;
// the mark of an item, and the label after it; from the left side of the item
constexpr float menu_mark_left = 7;
constexpr float menu_mark_size = 13;
constexpr float menu_label_left = 22;

// --- Lists ---

}  // namespace

// --- Menus ---

void GrandCanyonControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    fill(context.canvas, rect, theme.paper);
    // the relief of the original above and below
    gfx::Rect edge = rect;
    draw_lines(context.canvas, edge, theme.light, Border::top);
    draw_lines(context.canvas, edge, theme.edge, Border::bottom);
    draw_lines(context.canvas, edge, theme.shade, Border::bottom);
  }
}

void GrandCanyonControlLook::draw_menu_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // the outermost line around it is NewGUI's
    const Theme theme = theme_of(context.palette);
    fill(context.canvas, rect, theme.paper);
    gfx::Rect edge = rect;
    draw_lines(context.canvas, edge, theme.shade,
               BorderFlags(Border::right) | Border::bottom);
    edge = rect;
    draw_lines(context.canvas, edge, theme.light,
               BorderFlags(Border::left) | Border::top);
  }
}

void GrandCanyonControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_shell(context.canvas, rect, rose_shell(theme_of(context.palette)));
  }
}

void GrandCanyonControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_shell(context.canvas, rect, rose_shell(theme_of(context.palette)));
  }
}

Insets GrandCanyonControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = flat_look().menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void GrandCanyonControlLook::draw_menu_item_mark(
    DrawContext& context, const gfx::Rect& margin, const gfx::Color& color,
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
  // the check box of the look, and its tick in the color of the label
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  if (disabled) {
    draw_outline(context.canvas, mark, theme, theme.paper);
  } else {
    draw_shell(context.canvas, mark, rose_shell(theme));
  }
  draw_tick(context.canvas, mark, disabled ? theme.gray : color,
            size / menu_mark_size);
}

// --- Lists ---

gfx::Color GrandCanyonControlLook::list_item_text_color(
    const Palette& palette, ControlStateFlags flags, ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void GrandCanyonControlLook::draw_list_latch(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    bool expanded, ControlStateFlags flags, ListKind /*kind*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    draw_latch(context.canvas, rect, expanded, text_color_of(theme, flags),
               theme.field, scale_of(context.text));
  }
}

// --- Column lists ---

void GrandCanyonControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a button, up to the next one
  const Theme theme = theme_of(context.palette);
  const bool marked =
      flags.has_any(ControlState::hover | ControlState::clicked);
  // no line of the frame below shows at its round corners
  fill(context.canvas, rect, theme.paper);
  draw_shell(context.canvas, rect,
             marked ? rose_shell(theme) : sand_shell(theme));
}

void GrandCanyonControlLook::draw_column_title_separator(
    DrawContext& /*context*/, gfx::Rect /*rect*/, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation /*orientation*/) const {
  // each title has its own line
}

void GrandCanyonControlLook::draw_sort_indicator(DrawContext& context,
                                                 gfx::Rect rect,
                                                 const gfx::Color& /*base*/,
                                                 bool ascending,
                                                 bool primary) const {
  // it points to where the values get larger
  const Theme theme = theme_of(context.palette);
  draw_wide_arrow(context.canvas, rect, !ascending,
                  primary ? theme.ink : theme.gray, scale_of(context.text));
}

gfx::Color GrandCanyonControlLook::column_title_text_color(
    const Palette& palette) const {
  return theme_of(palette).ink;
}

}  // namespace grandcanyonlook::details
