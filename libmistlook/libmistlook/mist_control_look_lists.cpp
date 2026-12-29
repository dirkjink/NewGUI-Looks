// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmistlook/private/mist_colors.hpp>
#include <libmistlook/private/mist_control_look.hpp>
#include <libmistlook/private/mist_drawing.hpp>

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

// The look Mist's menus and lists. All sizes and colors:
// docs/mist-look.md.

namespace mistlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_item_room = 2;
// from the edge of the menu to its items: beside them and above and below them
constexpr float menu_side = 2;
constexpr float menu_room = 3;
// the mark of an item, a box with a square in it, and the label after it; from
// the left side of the item
constexpr float menu_mark_left = 7;
constexpr float menu_mark_size = 9;
constexpr float menu_label_left = 21;

// --- Lists ---
constexpr float list_text_inset = 2;
constexpr float list_arrow = 9;
constexpr float title_height = 23;

// The triangle of a row that is open and of one that is closed, as measured:
// their lines, and what is inside
constexpr auto open_latch = std::to_array<std::string_view>(
    {"#########", ".#ooooo#.", "..#ooo#..", "...#o#...", "....#...."});
constexpr auto closed_latch = std::to_array<std::string_view>(
    {"#....", "##...", "#o#..", "#oo#.", "#ooo#", "#oo#.", "#o#..", "##...",
     "#...."});

}  // namespace

// --- Menus ---

void MistControlLook::draw_menu_bar_background(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // a line below it
    const Theme theme = theme_of(context.palette);
    fill(context.canvas, rect, theme.paper);
    gfx::Rect line = rect;
    draw_lines(context.canvas, line, surface_of(theme.paper).dark,
               Border::bottom);
  }
}

void MistControlLook::draw_menu_background(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const gfx::Color paper = context.palette.get(ColorRole::menu_background);
    draw_box(context.canvas, rect, surface_of(paper), Relief::flat);
    rect = rect.inset_by_copy(menu_side, menu_room);
  }
}

void MistControlLook::draw_menu_item_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, rect,
         context.palette.get(ColorRole::menu_selected_background));
  }
}

void MistControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, rect,
         context.palette.get(ColorRole::menu_selected_background));
  }
}

gfx::Color MistControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float MistControlLook::menu_corner_radius() const { return 0; }

Insets MistControlLook::menu_shadow_insets() const { return {}; }

void MistControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                       gfx::Rect /*menu*/) const {
  // GTK 2 has none
}

Insets MistControlLook::menu_item_margins(const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = base_->menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void MistControlLook::draw_menu_item_mark(DrawContext& context,
                                          const gfx::Rect& margin,
                                          const gfx::Color& /*color*/,
                                          ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  const float top =
      margin.y0 + std::floor((margin.height() - side - line_width) / 2);
  const gfx::Rect box{left, top, left + side, top + side};
  if (!has_area(box) || !(top >= margin.y0)) {
    return;
  }
  // the same on a chosen item, whose text is white: \a color is not used
  const Theme theme = theme_of(context.palette);
  draw_check(context.canvas, box, theme,
             flags.has(ControlState::disabled) ? theme.gray : theme.chosen);
}

bool MistControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool MistControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> MistControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void MistControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags,
                                    ListKind /*kind*/) const {
  // from side to side; GTK does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float MistControlLook::list_row_text_inset(const text::TextSystem& text,
                                           ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color MistControlLook::list_item_text_color(const Palette& palette,
                                                 ControlStateFlags flags,
                                                 ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void MistControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                      const gfx::Color& /*base*/, bool expanded,
                                      ControlStateFlags flags,
                                      ListKind /*kind*/) const {
  // an outlined triangle in the color of the list
  if (!has_area(rect)) {
    return;
  }
  constexpr gfx::Size open{9, 5};
  const auto size = [&](float length) { return scaled(length, context.text); };
  const gfx::Rect box =
      box_in(rect, expanded ? gfx::Size{size(open.w), size(open.h)}
                            : gfx::Size{size(open.h), size(open.w)});
  const std::span<const std::string_view> rows =
      expanded ? std::span<const std::string_view>(open_latch) : closed_latch;
  const Theme theme = theme_of(context.palette);
  draw_pattern(context.canvas, box, rows, 'o', theme.field);
  draw_pattern(context.canvas, box, rows, '#', text_color_of(theme, flags));
}

// --- Column lists ---

float MistControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void MistControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  // buttons in a row; draw_column_title_separator() draws their sides
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const bool pressed = flags.has(ControlState::clicked);
  draw_box(context.canvas, rect,
           surface_of(pressed ? theme.pressed : theme.paper),
           pressed ? Relief::sunk : Relief::raised);
}

void MistControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  // each title has an edge at both sides
  constexpr BorderFlags sides = BorderFlags(Border::left) | Border::right;
  if (!has_area(rect) || orientation != layout::Orientation::vertical) {
    return;
  }
  const Surface surface = surface_of(theme_of(context.palette).paper);
  draw_edge(context.canvas, rect, surface.light, surface.dark, sides);
  fill(context.canvas, {rect.x0, rect.y1 - line_width, rect.x1, rect.y1},
       surface.dark);
}

void MistControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                          const gfx::Color& /*base*/,
                                          bool ascending, bool primary) const {
  // it points to where the values get larger
  const Theme theme = theme_of(context.palette);
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::down : ArrowDirection::up,
             primary ? theme.ink : theme.gray,
             scaled(list_arrow, context.text));
}

bool MistControlLook::bold_sorted_column_title() const { return false; }

text::FontRole MistControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color MistControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

bool MistControlLook::column_row_dividers() const { return false; }

}  // namespace mistlook::details
