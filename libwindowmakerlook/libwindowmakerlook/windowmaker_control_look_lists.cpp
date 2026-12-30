// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowmakerlook/private/windowmaker_colors.hpp>
#include <libwindowmakerlook/private/windowmaker_control_look.hpp>
#include <libwindowmakerlook/private/windowmaker_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <span>
#include <string_view>

// The look Window Maker's menus and lists. All sizes and colors:
// docs/windowmaker-look.md.

namespace windowmakerlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_item_room = 2;
// from the edges of the menu to its items: at the left and above, and at the
// right and below, where it has two lines beside the black one around it
constexpr float menu_before = 1;
constexpr float menu_after = 1;
// the mark of an item, that of a check box, and the label after it; from the
// left side of the item
constexpr float menu_mark_left = 5;
constexpr gfx::Size menu_mark{9, 10};
constexpr float menu_label_left = 19;
constexpr auto menu_mark_rows = std::to_array<std::string_view>(
    {"........W", ".......W#", "......W#a", ".....W#a.", "W#..W#a..",
     "W#aW#a...", "WaW#a....", "WW#a.....", "W#a......", "#a......."});

// --- Lists ---
constexpr float list_text_inset = 2;
constexpr float title_height = 20;

// The right end of a menu, which gets lighter from its left one.
gfx::Color menu_end_of(const Theme& theme, const gfx::Color& menu) {
  constexpr float part = 0.2F;
  return mix(menu, hex(0xFFFFFF), theme.dark ? part : 1.0F);
}

// The color of a column's title, which has white text.
gfx::Color title_color_of(const Theme& theme, bool held) {
  constexpr float part = 0.4F;
  const gfx::Color color = theme.dark ? hex(0x545754) : theme.shadow;
  return held ? mix(color, line_color, part) : color;
}

}  // namespace

// --- Menus ---

void WindowMakerControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    draw_box(context.canvas, rect, theme, Relief::raised, theme.paper);
  }
}

void WindowMakerControlLook::draw_menu_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // the black line around it is NewGUI's
    const gfx::Color menu = context.palette.get(ColorRole::menu_background);
    const gfx::Color end = menu_end_of(theme_of(context.palette), menu);
    fill(context.canvas, rect, gradient(rect, menu, end));
    constexpr BorderFlags upper = BorderFlags(Border::left) | Border::top;
    gfx::Rect line = rect;
    draw_lines(context.canvas, line, shift(menu, lighter), upper);
    const gfx::Rect lower{rect.x0, rect.y1 - line_width, rect.x1, rect.y1};
    fill(context.canvas, lower,
         gradient(lower, shift(menu, darker), shift(end, darker)));
    fill(context.canvas, {rect.x1 - line_width, rect.y0, rect.x1, rect.y1},
         shift(end, darker));
    rect = {rect.x0 + menu_before, rect.y0 + menu_before, rect.x1 - menu_after,
            rect.y1 - menu_after};
  }
}

void WindowMakerControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, rect,
         context.palette.get(ColorRole::menu_selected_background));
  }
}

void WindowMakerControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, rect,
         context.palette.get(ColorRole::menu_selected_background));
  }
}

gfx::Color WindowMakerControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float WindowMakerControlLook::menu_corner_radius() const { return 0; }

Insets WindowMakerControlLook::menu_shadow_insets() const { return {}; }

void WindowMakerControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                              gfx::Rect /*menu*/) const {
  // Window Maker has none
}

Insets WindowMakerControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = base_->menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void WindowMakerControlLook::draw_menu_item_mark(
    DrawContext& context, const gfx::Rect& margin, const gfx::Color& color,
    ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  const gfx::Size size{scaled(menu_mark.w, context.text),
                       scaled(menu_mark.h, context.text)};
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float top = margin.y0 + std::floor((margin.height() - size.h) / 2);
  const gfx::Rect mark{left, top, left + size.w, top + size.h};
  if (!has_area(mark) || !(top >= margin.y0)) {
    return;
  }
  // an item that cannot be chosen has its mark in one color
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Canvas& canvas = context.canvas;
  draw_pattern(canvas, mark, menu_mark_rows, 'W', theme.light);
  draw_pattern(canvas, mark, menu_mark_rows, 'a',
               disabled ? theme.gray : theme.shadow);
  draw_pattern(canvas, mark, menu_mark_rows, '#',
               disabled ? theme.gray : color);
}

bool WindowMakerControlLook::highlights_menu_field_label() const {
  return false;
}

// --- Lists ---

bool WindowMakerControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> WindowMakerControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void WindowMakerControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags,
                                           ListKind /*kind*/) const {
  // from side to side; the one under the mouse is not marked
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float WindowMakerControlLook::list_row_text_inset(const text::TextSystem& text,
                                                  ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color WindowMakerControlLook::list_item_text_color(
    const Palette& palette, ControlStateFlags flags, ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void WindowMakerControlLook::draw_list_latch(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    bool expanded, ControlStateFlags flags, ListKind /*kind*/) const {
  if (has_area(rect)) {
    draw_triangle(context.canvas, rect, theme_of(context.palette),
                  expanded ? ArrowDirection::down : ArrowDirection::right,
                  flags.has(ControlState::disabled), scale_of(context.text));
  }
}

// --- Column lists ---

float WindowMakerControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void WindowMakerControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  // sunk boxes in a row; draw_column_title_separator() draws their sides. One
  // that is held gets darker
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  draw_box(context.canvas, rect, theme, Relief::sunk,
           title_color_of(theme, flags.has(ControlState::clicked)),
           BorderFlags(Border::top) | Border::bottom);
}

void WindowMakerControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  // each title has an edge at both sides
  constexpr BorderFlags sides = BorderFlags(Border::left) | Border::right;
  if (!has_area(rect) || orientation != layout::Orientation::vertical) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  gfx::Rect edge = rect;
  draw_edge(canvas, edge, theme, Relief::sunk, sides);
  // the lines above and below go on over the inner ones
  fill(canvas, {rect.x0, rect.y0, rect.x1 - line_width, rect.y0 + line_width},
       theme.shadow);
  fill(canvas, {rect.x0, rect.y1 - line_width, rect.x1, rect.y1}, theme.light);
}

void WindowMakerControlLook::draw_sort_indicator(DrawContext& context,
                                                 gfx::Rect rect,
                                                 const gfx::Color& /*base*/,
                                                 bool ascending,
                                                 bool primary) const {
  // it points to where the values get larger
  constexpr float list_arrow = 7;
  constexpr float pale = 0.5F;
  const Palette& palette = context.palette;
  const gfx::Color ink = column_title_text_color(palette);
  draw_arrow(
      context.canvas, rect,
      ascending ? ArrowDirection::down : ArrowDirection::up,
      primary ? ink : mix(ink, title_color_of(theme_of(palette), false), pale),
      scaled(list_arrow, context.text));
}

bool WindowMakerControlLook::bold_sorted_column_title() const { return true; }

text::FontRole WindowMakerControlLook::column_title_font_role() const {
  return text::FontRole::bold;
}

gfx::Color WindowMakerControlLook::column_title_text_color(
    const Palette& /*palette*/) const {
  return hex(0xFFFFFF);
}

bool WindowMakerControlLook::column_row_dividers() const { return false; }

}  // namespace windowmakerlook::details
