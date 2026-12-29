// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcruxlook/private/crux_colors.hpp>
#include <libcruxlook/private/crux_control_look.hpp>
#include <libcruxlook/private/crux_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Crux's menus and lists. All sizes and colors:
// docs/crux-look.md.

namespace cruxlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// above and below the text of an item
constexpr float menu_item_room = 1;
// from the menu's line to the bar of the chosen item
constexpr float menu_item_inset = 2;
// a mark begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 7;
constexpr float menu_mark_size = 12;
constexpr float menu_label_left = 25;

// --- Lists ---
constexpr float list_text_inset = 3;
constexpr float list_arrow = 7;
constexpr float title_height = 22;

// A chosen item of a menu or an open title of a menu bar.
void draw_chosen(DrawContext& context, const gfx::Rect& rect) {
  // three dark lines above and two below
  constexpr std::array<float, 3> above{0.5F, 0.335F, 0.17F};
  constexpr std::array<float, 2> below{0.27F, 0.135F};
  fill(context.canvas, rect,
       context.palette.get(ColorRole::menu_selected_background));
  gfx::Rect inside = rect;
  for (const float each : above) {
    draw_lines(context.canvas, inside, shadow(each), Border::top);
  }
  for (const float each : below) {
    draw_lines(context.canvas, inside, shadow(each), Border::bottom);
  }
}

}  // namespace

// --- Menus ---

void CruxControlLook::draw_menu_bar_background(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    constexpr Plate plate{
        .light = 0xFF, .second = 0xDD, .from = 0xE7, .to = 0xB1, .shade = 0x9B};
    // NewGUI has drawn the line below it
    draw_lines(context.canvas, rect, shadow(1),
               ngui::look::all_borders & ~BorderFlags(Border::bottom));
    draw_plate(context.canvas, theme_of(context.palette), rect, plate);
  }
}

void CruxControlLook::draw_menu_background(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // NewGUI has the black line around it
    const Theme theme = theme_of(context.palette);
    constexpr std::uint8_t light = 0xFF;
    constexpr std::uint8_t dark = 0x9B;
    fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
    gfx::Rect edge = rect;
    draw_lines(context.canvas, edge, metal(theme, dark), lower);
    draw_lines(context.canvas, edge, metal(theme, light), upper);
    rect = rect.inset_by_copy(line_width, line_width);
  }
}

void CruxControlLook::draw_menu_item_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen(context, rect.inset_by_copy(menu_item_inset, 0));
  }
}

void CruxControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen(context, rect);
  }
}

gfx::Color CruxControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float CruxControlLook::menu_corner_radius() const { return 0; }

Insets CruxControlLook::menu_shadow_insets() const { return {}; }

void CruxControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                       gfx::Rect /*menu*/) const {
  // the theme has none
}

Insets CruxControlLook::menu_item_margins(const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = base_->menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void CruxControlLook::draw_menu_item_mark(DrawContext& context,
                                          const gfx::Rect& margin,
                                          const gfx::Color& color,
                                          ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // the check mark without a box, in the color of the text
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  const gfx::Rect box =
      box_in({left, margin.y0, left + side, margin.y1}, {side, side});
  const gfx::Color sign = flags.has(ControlState::disabled)
                              ? theme_of(context.palette).gray
                              : color;
  draw_check(context.canvas, box, sign);
}

bool CruxControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool CruxControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> CruxControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void CruxControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags,
                                    ListKind /*kind*/) const {
  // from side to side; the theme does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float CruxControlLook::list_row_text_inset(const text::TextSystem& text,
                                           ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color CruxControlLook::list_item_text_color(const Palette& palette,
                                                 ControlStateFlags flags,
                                                 ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void CruxControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                      const gfx::Color& /*base*/, bool expanded,
                                      ControlStateFlags flags,
                                      ListKind /*kind*/) const {
  // an outlined triangle, white inside
  if (!has_area(rect)) {
    return;
  }
  constexpr gfx::Size open{9, 5};
  const auto size = [&](float length) { return scaled(length, context.text); };
  const gfx::Rect box =
      box_in(rect, expanded ? gfx::Size{size(open.w), size(open.h)}
                            : gfx::Size{size(open.h), size(open.w)});
  if (!has_area(box)) {
    return;
  }
  constexpr float half = 0.5F;
  const gfx::Rect at = box.inset_by_copy(half, half);
  if (!has_area(at)) {
    return;
  }
  const auto triangle =
      expanded
          ? std::to_array<gfx::Point>(
                {{at.x0, at.y0}, {at.x1, at.y0}, {(at.x0 + at.x1) / 2, at.y1}})
          : std::to_array<gfx::Point>(
                {{at.x0, at.y0}, {at.x1, (at.y0 + at.y1) / 2}, {at.x0, at.y1}});
  const Theme theme = theme_of(context.palette);
  context.canvas.fill_convex_polygon(
      triangle, {.color = theme.dark ? theme.field : hex(0xFFFFFF)});
  context.canvas.stroke_polyline(triangle, true,
                                 {.color = text_color_of(theme, flags)});
}

// --- Column lists ---

float CruxControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void CruxControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  // a row without gaps; draw_column_title_separator() draws what is between
  // them
  if (!has_area(rect)) {
    return;
  }
  constexpr Plate rest{
      .light = 0xFF, .second = 0xDD, .from = 0xE7, .to = 0xB2, .shade = 0x9B};
  constexpr Plate hot{
      .light = 0xFF, .second = 0xEE, .from = 0xF8, .to = 0xC3, .shade = 0xA7};
  constexpr Plate held{
      .light = 0x83, .second = 0xBB, .from = 0xC4, .to = 0x91, .shade = 0xF4};
  const Plate* plate = &rest;
  if (flags.has(ControlState::clicked)) {
    plate = &held;
  } else if (flags.has(ControlState::hover)) {
    plate = &hot;
  }
  gfx::Rect title = rect;
  draw_lines(context.canvas, title, shadow(1), Border::bottom);
  if (has_area(title)) {
    draw_plate(context.canvas, theme_of(context.palette), title, *plate,
               top_and_bottom);
  }
}

void CruxControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  // a black line and the light edge of the next title
  if (has_area(rect) && orientation == layout::Orientation::vertical) {
    constexpr std::uint8_t light = 0xFF;
    gfx::Rect line = rect;
    draw_lines(context.canvas, line, shadow(1), Border::left);
    line.y1 -= 2 * line_width;
    draw_lines(context.canvas, line, metal(theme_of(context.palette), light),
               Border::left);
  }
}

void CruxControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                          const gfx::Color& /*base*/,
                                          bool ascending, bool primary) const {
  // it points to where the values get larger
  const Theme theme = theme_of(context.palette);
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::down : ArrowDirection::up,
             primary ? theme.ink : theme.gray,
             scaled(list_arrow, context.text));
}

bool CruxControlLook::bold_sorted_column_title() const { return false; }

text::FontRole CruxControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color CruxControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

bool CruxControlLook::column_row_dividers() const { return false; }

}  // namespace cruxlook::details
