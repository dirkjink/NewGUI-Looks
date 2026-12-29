// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde2look/private/kde2_colors.hpp>
#include <libkde2look/private/kde2_control_look.hpp>
#include <libkde2look/private/kde2_drawing.hpp>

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

// The look KDE 2's menus and lists. All sizes and colors:
// docs/kde2-look.md.

namespace kde2look::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// above and below the text of an item: one more than measured, for the text of
// drop-downs, which NewGUI places in the same way
constexpr float menu_item_room = 3;
// how wide the box of a mark is, the mark, and where the label begins
constexpr float menu_mark_box = 20;
constexpr float menu_mark_left = 8;
constexpr gfx::Size menu_mark_size{7, 7};
constexpr float menu_label_left = 24;

// The mark of an item, as measured
constexpr auto menu_mark =
    std::to_array<std::string_view>({"......#", ".....##", "#...###", "##.###.",
                                     "#####..", ".###...", "..#...."});

// --- Lists ---
constexpr float list_text_inset = 3;
constexpr float title_height = 21;
constexpr float latch_size = 9;

// The triangle in the title of the sorted column, which points down when the
// smallest value is at the top: its dark and its light line
constexpr auto sort_down = std::to_array<std::string_view>(
    {"ddddddddddd", "d.........l", ".d.......l.", ".d.......l.", "..d.....l..",
     "..d.....l..", "...d...l...", "...d...l...", "....d.l....", "....d.l....",
     ".....d.....", ".....d....."});
constexpr auto sort_up = std::to_array<std::string_view>(
    {".....d.....", ".....d.....", "....d.l....", "....d.l....", "...d...l...",
     "...d...l...", "..d.....l..", "..d.....l..", ".d.......l.", ".d.......l.",
     "d.........l", "lllllllllll"});

}  // namespace

// --- Menus ---

void Kde2ControlLook::draw_menu_bar_background(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    fill_gradient(context.canvas, rect, theme,
                  gradient_length(rect.height() - (2 * line_width)), 0);
    draw_edge(context.canvas, rect, theme.light, theme.edge);
  }
}

void Kde2ControlLook::draw_menu_background(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const gfx::Color paper = context.palette.get(ColorRole::menu_background);
    const Theme theme = theme_of(context.palette);
    fill(context.canvas, rect, paper);
    draw_edge(context.canvas, rect, theme.midlight, line_color);
    draw_edge(context.canvas, rect.inset_by_copy(line_width, line_width),
              theme.light, theme.edge);
    rect = rect.inset_by_copy(field_inset, field_inset);
  }
}

void Kde2ControlLook::draw_menu_item_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_hollow(context.canvas, rect, theme_of(context.palette));
  }
}

void Kde2ControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_hollow(context.canvas, rect, theme_of(context.palette));
  }
}

gfx::Color Kde2ControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float Kde2ControlLook::menu_corner_radius() const { return 0; }

Insets Kde2ControlLook::menu_shadow_insets() const { return {}; }

void Kde2ControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                       gfx::Rect /*menu*/) const {
  // KDE 2 has none
}

Insets Kde2ControlLook::menu_item_margins(const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = base_->menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void Kde2ControlLook::draw_menu_item_mark(DrawContext& context,
                                          const gfx::Rect& margin,
                                          const gfx::Color& color,
                                          ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // a hollow with the mark in it
  gfx::Rect hollow = margin;
  hollow.x1 =
      std::min(margin.x1, margin.x0 + scaled(menu_mark_box, context.text));
  const Theme theme = theme_of(context.palette);
  draw_hollow(context.canvas, hollow, theme);
  const gfx::Size size{scaled(menu_mark_size.w, context.text),
                       scaled(menu_mark_size.h, context.text)};
  // right of the middle and a pixel below it
  const float left = hollow.x0 + scaled(menu_mark_left, context.text);
  const float top =
      std::floor((hollow.y0 + hollow.y1 - size.h) / 2) + line_width;
  draw_pattern(context.canvas, {left, top, left + size.w, top + size.h},
               menu_mark, '#',
               flags.has(ControlState::disabled) ? theme.pale : color);
}

bool Kde2ControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool Kde2ControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> Kde2ControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void Kde2ControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags,
                                    ListKind /*kind*/) const {
  // from side to side; KDE does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float Kde2ControlLook::list_row_text_inset(const text::TextSystem& text,
                                           ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color Kde2ControlLook::list_item_text_color(const Palette& palette,
                                                 ControlStateFlags flags,
                                                 ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).pale;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void Kde2ControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                      const gfx::Color& /*base*/, bool expanded,
                                      ControlStateFlags flags,
                                      ListKind /*kind*/) const {
  // a box with a minus when it is open and a plus when it is not
  if (!has_area(rect)) {
    return;
  }
  const float side = scaled(latch_size, context.text);
  const gfx::Rect box = box_in(rect, {side, side});
  const Theme theme = theme_of(context.palette);
  const gfx::Color line =
      flags.has(ControlState::disabled) ? theme.mid : theme.ink;
  gfx::Rect inside = box;
  draw_lines(context.canvas, inside, line);
  fill(context.canvas, inside, theme.field);
  const gfx::Rect cross = inside.inset_by_copy(line_width, line_width);
  if (!has_area(cross)) {
    return;
  }
  fill(context.canvas,
       band_of(cross, line_width, layout::Orientation::horizontal), line);
  if (!expanded) {
    fill(context.canvas,
         band_of(cross, line_width, layout::Orientation::vertical), line);
  }
}

// --- Column lists ---

float Kde2ControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void Kde2ControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  // boxes in a row; draw_column_title_separator() draws their sides
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  fill_gradient(context.canvas, rect.inset_by_copy(field_inset, field_inset),
                theme, gradient_length(rect.height() - (2 * field_inset)));
  draw_raised_edge(context.canvas, rect, theme,
                   flags.has(ControlState::clicked));
}

void Kde2ControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  // each title has two lines at both sides
  if (has_area(rect) && orientation == layout::Orientation::vertical) {
    draw_raised_edge(context.canvas, rect, theme_of(context.palette), false,
                     BorderFlags(Border::left) | Border::right);
  }
}

void Kde2ControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                          const gfx::Color& /*base*/,
                                          bool ascending, bool primary) const {
  // it points to where the values get larger
  const std::span<const std::string_view> rows =
      ascending ? std::span<const std::string_view>(sort_down) : sort_up;
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect place = box_in(
      rect, {scaled(static_cast<float>(rows.front().size()), context.text),
             scaled(static_cast<float>(rows.size()), context.text)});
  const Theme theme = theme_of(context.palette);
  draw_pattern(context.canvas, place, rows, 'd',
               primary ? theme.edge : theme.mid);
  draw_pattern(context.canvas, place, rows, 'l', theme.light);
}

bool Kde2ControlLook::bold_sorted_column_title() const { return false; }

text::FontRole Kde2ControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color Kde2ControlLook::column_title_text_color(
    const Palette& palette) const {
  // KDE writes them in the color of the lines, which cannot be read on dark
  // windows
  const Theme theme = theme_of(palette);
  return theme.dark ? theme.ink : theme.edge;
}

bool Kde2ControlLook::column_row_dividers() const { return false; }

}  // namespace kde2look::details
