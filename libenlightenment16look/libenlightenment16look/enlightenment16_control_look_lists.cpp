// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenment16look/private/enlightenment16_colors.hpp>
#include <libenlightenment16look/private/enlightenment16_control_look.hpp>
#include <libenlightenment16look/private/enlightenment16_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string_view>

// The look Enlightenment 0.16's menus and lists. All sizes and colors:
// docs/enlightenment16-look.md.

namespace enlightenment16look::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus: the line of the text, and those of a chosen item ---
constexpr float menu_item_room = 1;
constexpr float menu_radius = 5;
// the mark of an item, and the label after it; from the left side of the item
constexpr float menu_mark_left = 5;
constexpr float menu_mark_size = 8;
constexpr float menu_label_left = 18;

// A chosen item: a surface between two lines, from side to side.
void draw_chosen_item(DrawContext& context, const gfx::Rect& rect) {
  const Theme theme = theme_of(context.palette);
  constexpr BorderFlags ends = BorderFlags(Border::top) | Border::bottom;
  const gfx::Paint paint =
      gradient(inset_sides(rect, line_width, ends),
               {.top = theme.item_top, .bottom = theme.item_bottom});
  draw_shape(context.canvas, rect, {.corner = {}, .borders = ends}, theme.edge,
             &paint);
}

constexpr auto mark_rows = std::to_array<std::string_view>(
    {"##....##", "###..###", ".######.", "..####..", "..####..", ".######.",
     "###..###", "##....##"});

// --- Lists ---
constexpr float list_text_inset = 4;
constexpr float title_height = 18;

}  // namespace

// --- Menus ---

void Enlightenment16ControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    draw_box(context.canvas, rect, {.corner = {}, .borders = Border::bottom},
             theme, face_of(theme));
  }
}

void Enlightenment16ControlLook::draw_menu_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // where a look rounds menus, it draws their line itself
    const Theme theme = theme_of(context.palette);
    const gfx::Paint paint{.color = theme.paper};
    draw_shape(context.canvas, rect, {.corner = window_corner}, theme.line,
               &paint);
    rect = rect.inset_by_copy(line_width, line_width);
  }
}

void Enlightenment16ControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen_item(context, rect);
  }
}

void Enlightenment16ControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen_item(context, rect);
  }
}

gfx::Color Enlightenment16ControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float Enlightenment16ControlLook::menu_corner_radius() const {
  return menu_radius;
}

Insets Enlightenment16ControlLook::menu_shadow_insets() const { return {}; }

void Enlightenment16ControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                                  gfx::Rect /*menu*/) const {
  // Enlightenment has none
}

Insets Enlightenment16ControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = base_->menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void Enlightenment16ControlLook::draw_menu_item_mark(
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
  // that of a check box
  draw_pattern(context.canvas, mark, mark_rows, '#',
               flags.has(ControlState::disabled)
                   ? theme_of(context.palette).gray
                   : color);
}

bool Enlightenment16ControlLook::highlights_menu_field_label() const {
  return false;
}

// --- Lists ---

bool Enlightenment16ControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> Enlightenment16ControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void Enlightenment16ControlLook::draw_list_row(DrawContext& context,
                                               gfx::Rect row,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               ListKind /*kind*/) const {
  // from side to side; the one under the mouse is not marked
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float Enlightenment16ControlLook::list_row_text_inset(
    const text::TextSystem& text, ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color Enlightenment16ControlLook::list_item_text_color(
    const Palette& palette, ControlStateFlags flags, ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void Enlightenment16ControlLook::draw_list_latch(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    bool expanded, ControlStateFlags flags, ListKind /*kind*/) const {
  if (has_area(rect)) {
    draw_arrow(context.canvas, rect,
               expanded ? ArrowDirection::down : ArrowDirection::right,
               text_color_of(theme_of(context.palette), flags),
               scale_of(context.text));
  }
}

// --- Column lists ---

float Enlightenment16ControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void Enlightenment16ControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  // draw_column_title_separator() draws the lines between them; one that is
  // held is lit from below
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const Ends face = face_of(theme);
  draw_box(context.canvas, rect, {.corner = {}, .borders = Border::bottom},
           theme, flags.has(ControlState::clicked) ? turned(face) : face);
}

void Enlightenment16ControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  // \a rect is the whole title
  if (has_area(rect) && orientation == layout::Orientation::vertical) {
    gfx::Rect edge = rect;
    draw_lines(context.canvas, edge, theme_of(context.palette).line,
               Border::right);
  }
}

void Enlightenment16ControlLook::draw_sort_indicator(DrawContext& context,
                                                     gfx::Rect rect,
                                                     const gfx::Color& /*base*/,
                                                     bool ascending,
                                                     bool primary) const {
  // it points to where the values get larger
  const Theme theme = theme_of(context.palette);
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::down : ArrowDirection::up,
             primary ? theme.ink : theme.gray, scale_of(context.text));
}

bool Enlightenment16ControlLook::bold_sorted_column_title() const {
  return false;
}

text::FontRole Enlightenment16ControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color Enlightenment16ControlLook::column_title_text_color(
    const Palette& palette) const {
  return theme_of(palette).ink;
}

bool Enlightenment16ControlLook::column_row_dividers() const { return false; }

}  // namespace enlightenment16look::details
