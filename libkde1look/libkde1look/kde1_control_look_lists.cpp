// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde1look/private/kde1_colors.hpp>
#include <libkde1look/private/kde1_control_look.hpp>
#include <libkde1look/private/kde1_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look KDE 1's menus and lists. All sizes and colors:
// docs/kde1-look.md.

namespace kde1look::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_item_height = 23;
// a mark stands in a hollow, a pixel below its middle, and the label begins
// after it; all from the menu's edge
constexpr float menu_mark_box = 15;
constexpr float menu_mark_left = 5;
constexpr float menu_mark_size = 7;
constexpr float menu_label_left = 16;

// --- Lists ---
constexpr float list_text_inset = 2;
constexpr float latch_size = 9;
constexpr float sort_arrow = 4;
constexpr float title_height = 21;

constexpr BorderFlags sides = BorderFlags(Border::left) | Border::right;

}  // namespace

// --- Menus ---

void Kde1ControlLook::draw_menu_bar_background(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags /*borders*/) const {
  // no edge: it goes over into the window
  fill(context.canvas, rect, menu_shades(context.palette).surface);
}

void Kde1ControlLook::draw_menu_background(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Shades shades = menu_shades(context.palette);
    draw_surface(context.canvas, rect, shades, Edge::window, shades.surface);
  }
}

void Kde1ControlLook::draw_menu_item_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    // inside the menu's edge
    fill(context.canvas, inset_sides(rect, edge_width, sides),
         context.palette.get(ColorRole::menu_selected_background));
  }
}

void Kde1ControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated) && has_area(rect)) {
    draw_edge(context.canvas, rect, menu_shades(context.palette),
              Edge::thin_sunken);
  }
}

float Kde1ControlLook::menu_corner_radius() const { return 0; }

Insets Kde1ControlLook::menu_shadow_insets() const { return {}; }

void Kde1ControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                       gfx::Rect /*menu*/) const {
  // KDE 1 has none
}

Insets Kde1ControlLook::menu_item_margins(const text::TextSystem& text) const {
  // the item is its font's line and the margins, and a pixel to the next item
  const text::FontHeight height = text.height(text::FontRole::plain);
  const float line = std::ceil(height.ascent + height.descent + height.leading);
  const float room =
      std::max(0.0F, scaled(menu_item_height, text) - line_width - line);
  // the pixel to the next item goes above the text, which then stands in the
  // middle of the item with it
  const float top = std::min(room, std::floor(room / 2) + line_width);
  return {.left = scaled(menu_label_left, text),
          .top = top,
          .right = base_->menu_item_margins(text).right,
          .bottom = room - top};
}

void Kde1ControlLook::draw_menu_item_mark(DrawContext& context,
                                          const gfx::Rect& margin,
                                          const gfx::Color& /*color*/,
                                          ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  const Shades shades = menu_shades(context.palette);
  gfx::Rect hollow{margin.x0 + edge_width, margin.y0,
                   margin.x0 + scaled(menu_mark_box, context.text), margin.y1};
  if (has_area(hollow)) {
    // the accent of a chosen item begins a pixel after it
    fill(context.canvas,
         {hollow.x1, hollow.y0, hollow.x1 + line_width, hollow.y1},
         shades.surface);
    draw_surface(context.canvas, hollow, shades, Edge::thin_sunken,
                 shades.surface);
  }
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  const gfx::Rect mark = box_in(
      {left, margin.y0 + line_width, left + side, margin.y1 + line_width},
      {side, side});
  draw_check(context.canvas, mark,
             flags.has(ControlState::disabled)
                 ? shades.disabled
                 : context.palette.get(ColorRole::menu_item_text));
}

bool Kde1ControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool Kde1ControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> Kde1ControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void Kde1ControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags,
                                    ListKind /*kind*/) const {
  // from side to side; KDE does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float Kde1ControlLook::list_row_text_inset(const text::TextSystem& text,
                                           ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color Kde1ControlLook::list_item_text_color(const Palette& palette,
                                                 ControlStateFlags flags,
                                                 ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return panel_shades(palette).disabled;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void Kde1ControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                      const gfx::Color& /*base*/, bool expanded,
                                      ControlStateFlags flags,
                                      ListKind /*kind*/) const {
  // a box with a minus when open and a plus when closed
  // an odd size, so that its sign has a middle
  const float side = (2 * std::floor(scaled(latch_size, context.text) / 2)) + 1;
  gfx::Rect box = box_in(rect, {side, side});
  if (!has_area(rect) || !has_area(box)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  fill(canvas, box, palette.get(ColorRole::list_background));
  draw_lines(canvas, box, palette.get(ColorRole::control_border));
  const gfx::Rect sign = box.inset_by_copy(line_width, line_width);
  const gfx::Color color = flags.has(ControlState::disabled)
                               ? panel_shades(palette).disabled
                               : palette.get(ColorRole::list_item_text);
  fill(canvas, box_in(sign, {sign.width(), line_width}), color);
  if (!expanded) {
    fill(canvas, box_in(sign, {line_width, sign.height()}), color);
  }
}

// --- Column lists ---

float Kde1ControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void Kde1ControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  fill(context.canvas, rect, shades.surface);
  draw_edge(context.canvas, rect, shades,
            flags.has(ControlState::clicked) ? Edge::pressed : Edge::button);
}

void Kde1ControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // the edges of two buttons beside each other
  const Shades shades = panel_shades(context.palette);
  const bool below = orientation == layout::Orientation::horizontal;
  const Border last = below ? Border::bottom : Border::right;
  gfx::Rect line = rect;
  if (!below) {
    draw_lines(context.canvas, line, shades.light, last);
  }
  draw_lines(context.canvas, line, shades.line, last);
  if (has_area(line)) {
    draw_lines(context.canvas, line, shades.shade, last);
  }
}

void Kde1ControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                          const gfx::Color& /*base*/,
                                          bool ascending, bool primary) const {
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::up : ArrowDirection::down,
             primary ? context.palette.get(ColorRole::panel_text)
                     : panel_shades(context.palette).disabled,
             scaled(sort_arrow, context.text));
}

bool Kde1ControlLook::bold_sorted_column_title() const { return false; }

text::FontRole Kde1ControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color Kde1ControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

bool Kde1ControlLook::column_row_dividers() const { return false; }

}  // namespace kde1look::details
