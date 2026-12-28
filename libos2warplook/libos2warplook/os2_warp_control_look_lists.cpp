// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libos2warplook/private/os2_warp_colors.hpp>
#include <libos2warplook/private/os2_warp_control_look.hpp>
#include <libos2warplook/private/os2_warp_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

// The look OS/2 Warp's menus and lists. All sizes and colors:
// docs/os2-warp-look.md.

namespace os2warplook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_item_height = 18;
// a mark begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 6;
constexpr float menu_mark_size = 8;
constexpr float menu_label_left = 17;
// how far the color of a selected item stays away from the menu's sides
constexpr float menu_selection_inset = 3;

// --- Lists ---
constexpr float list_text_inset = 3;
constexpr float latch_size = 14;
constexpr float latch_sign = 5;
constexpr float sort_arrow = 3;
constexpr float title_height = 17;

constexpr BorderFlags sides = BorderFlags(Border::left) | Border::right;

}  // namespace

// --- Menus ---

void Os2WarpControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // a carved line separates it from the window
  const Shades shades = menu_shades(context.palette);
  fill(context.canvas, rect, shades.surface);
  if (has_area(rect)) {
    // widgets::MenuBar drew a dark line below \a rect before: it gets the light
    // one, and the dark one goes above it
    fill(context.canvas, {rect.x0, rect.y1 - line_width, rect.x1, rect.y1},
         shades.dark);
    fill(context.canvas, {rect.x0, rect.y1, rect.x1, rect.y1 + line_width},
         shades.light);
  }
}

void Os2WarpControlLook::draw_menu_background(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags /*flags*/,
                                              BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Shades shades = menu_shades(context.palette);
    draw_surface(context.canvas, rect, shades, Edge::window, shades.surface);
  }
}

void Os2WarpControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, inset_sides(rect, menu_selection_inset, sides),
         context.palette.get(ColorRole::menu_selected_background));
  }
}

void Os2WarpControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, rect,
         context.palette.get(ColorRole::menu_selected_background));
  }
}

gfx::Color Os2WarpControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float Os2WarpControlLook::menu_corner_radius() const { return 0; }

Insets Os2WarpControlLook::menu_shadow_insets() const { return {}; }

void Os2WarpControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                          gfx::Rect /*menu*/) const {
  // OS/2 has none
}

Insets Os2WarpControlLook::menu_item_margins(
    const text::TextSystem& text) const {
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

void Os2WarpControlLook::draw_menu_item_mark(DrawContext& context,
                                             const gfx::Rect& margin,
                                             const gfx::Color& color,
                                             ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // a stone with four sides, light from the upper left
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  const gfx::Rect box =
      box_in({left, margin.y0, left + side, margin.y1}, {side, side});
  if (!has_area(box)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Point middle{(box.x0 + box.x1) / 2, (box.y0 + box.y1) / 2};
  const gfx::Point top{middle.x, box.y0};
  const gfx::Point right{box.x1, middle.y};
  const gfx::Point bottom{middle.x, box.y1};
  const gfx::Point start{box.x0, middle.y};
  const Shades shades = menu_shades(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  if (disabled ||
      color == context.palette.get(ColorRole::menu_selected_item_text)) {
    // in the color of the text, where the shades could not be told apart
    canvas.fill_convex_polygon(
        std::to_array<gfx::Point>({top, right, bottom, start}),
        {.color = disabled ? shades.disabled : color});
    return;
  }
  const auto draw = [&](gfx::Point first, gfx::Point second,
                        const gfx::Color& with) {
    canvas.fill_convex_polygon(
        std::to_array<gfx::Point>({middle, first, second}), {.color = with});
  };
  draw(start, top, shades.light);
  draw(top, right, shades.dark);
  draw(bottom, start, shades.dark);
  draw(right, bottom, shades.darkest);
}

bool Os2WarpControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool Os2WarpControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> Os2WarpControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void Os2WarpControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags,
                                       ListKind /*kind*/) const {
  // from side to side; OS/2 does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float Os2WarpControlLook::list_row_text_inset(const text::TextSystem& text,
                                              ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color Os2WarpControlLook::list_item_text_color(const Palette& palette,
                                                    ControlStateFlags flags,
                                                    ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return panel_shades(palette).disabled;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void Os2WarpControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                         const gfx::Color& /*base*/,
                                         bool expanded, ControlStateFlags flags,
                                         ListKind /*kind*/) const {
  // a small button with a minus when open and a plus when closed
  const float side = scaled(latch_size, context.text);
  gfx::Rect box = box_in(rect, {side, side});
  if (!has_area(rect) || !has_area(box)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const Shades shades = panel_shades(palette);
  const bool disabled = flags.has(ControlState::disabled);
  draw_lines(canvas, box, disabled ? shades.disabled : shades.darkest);
  draw_surface(canvas, box, shades, Edge::raised, shades.surface);
  // an odd size, so that the sign has a middle
  const float length =
      (2 * std::floor(scaled(latch_sign, context.text) / 2)) + 1;
  const gfx::Rect sign = box_in(box, {length, length});
  const auto draw = [&](float shift, const gfx::Color& color) {
    const gfx::Rect at{sign.x0 + shift, sign.y0 + shift, sign.x1 + shift,
                       sign.y1 + shift};
    if (!has_area(at)) {
      return;
    }
    fill(canvas, box_in(at, {at.width(), line_width}), color);
    if (!expanded) {
      fill(canvas, box_in(at, {line_width, at.height()}), color);
    }
  };
  draw(line_width, shades.light);
  draw(0, disabled ? shades.disabled : palette.get(ColorRole::control_text));
}

// --- Column lists ---

float Os2WarpControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void Os2WarpControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // the list's surface, without an edge until it is pressed
  fill(context.canvas, rect, context.palette.get(ColorRole::list_background));
  if (flags.has(ControlState::clicked)) {
    draw_edge(context.canvas, rect, panel_shades(context.palette),
              Edge::thin_sunken);
  }
}

void Os2WarpControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (has_area(rect)) {
    draw_lines(context.canvas, rect, panel_shades(context.palette).dark,
               orientation == layout::Orientation::horizontal ? Border::bottom
                                                              : Border::right);
  }
}

void Os2WarpControlLook::draw_sort_indicator(DrawContext& context,
                                             gfx::Rect rect,
                                             const gfx::Color& /*base*/,
                                             bool ascending,
                                             bool primary) const {
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::up : ArrowDirection::down,
             primary ? context.palette.get(ColorRole::list_item_text)
                     : panel_shades(context.palette).disabled,
             scaled(sort_arrow, context.text));
}

bool Os2WarpControlLook::bold_sorted_column_title() const { return false; }

text::FontRole Os2WarpControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color Os2WarpControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::list_item_text);
}

bool Os2WarpControlLook::column_row_dividers() const { return false; }

}  // namespace os2warplook::details
