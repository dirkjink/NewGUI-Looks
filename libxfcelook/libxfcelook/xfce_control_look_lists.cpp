// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libxfcelook/private/xfce_colors.hpp>
#include <libxfcelook/private/xfce_control_look.hpp>
#include <libxfcelook/private/xfce_drawing.hpp>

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
#include <optional>
#include <string_view>

// The look Xfce's menus and lists. All sizes and colors:
// docs/xfce-look.md.

namespace xfcelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// above and below the text of an item: one more than measured, for the text of
// drop-downs, which NewGUI places in the same way
constexpr float menu_item_room = 3;
// from the menu's lines to the box of the chosen item
constexpr float menu_item_inset = 1;
// a mark begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 6;
constexpr gfx::Size menu_mark_size{12, 11};
constexpr float menu_label_left = 22;

// The mark of an item, as measured
constexpr auto menu_mark = std::to_array<std::string_view>(
    {"..........##", "........####", ".......###..", "......###...",
     ".....###....", "##..###.....", "######......", ".#####......",
     "..###.......", "...##.......", "...#........"});

// --- Lists ---
constexpr float list_text_inset = 3;
constexpr float list_arrow = 9;
constexpr float title_height = 29;

// A chosen item of a menu or an open title of a menu bar.
void draw_chosen(DrawContext& context, const gfx::Rect& rect) {
  const gfx::Color color =
      context.palette.get(ColorRole::menu_selected_background);
  draw_box(context.canvas, rect, surface_of(color));
}

}  // namespace

// --- Menus ---

void XfceControlLook::draw_menu_bar_background(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    fill(context.canvas, rect, theme_of(context.palette).paper);
  }
}

void XfceControlLook::draw_menu_background(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const gfx::Color paper = context.palette.get(ColorRole::menu_background);
    const Surface surface = surface_of(paper);
    fill(context.canvas, rect, paper);
    draw_edge(context.canvas, rect, surface.light, surface.dark);
    rect = rect.inset_by_copy(line_width, line_width);
  }
}

void XfceControlLook::draw_menu_item_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen(context, rect.inset_by_copy(menu_item_inset, 0));
  }
}

void XfceControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen(context, rect);
  }
}

gfx::Color XfceControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float XfceControlLook::menu_corner_radius() const { return 0; }

Insets XfceControlLook::menu_shadow_insets() const { return {}; }

void XfceControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                       gfx::Rect /*menu*/) const {
  // GTK 2 has none
}

Insets XfceControlLook::menu_item_margins(const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = base_->menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void XfceControlLook::draw_menu_item_mark(DrawContext& context,
                                          const gfx::Rect& margin,
                                          const gfx::Color& color,
                                          ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const gfx::Size size{scaled(menu_mark_size.w, context.text),
                       scaled(menu_mark_size.h, context.text)};
  const gfx::Rect place =
      box_in({left, margin.y0, left + size.w, margin.y1}, size);
  draw_pattern(context.canvas, place, menu_mark, '#',
               flags.has(ControlState::disabled)
                   ? theme_of(context.palette).gray
                   : color);
}

bool XfceControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool XfceControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> XfceControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void XfceControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags,
                                    ListKind /*kind*/) const {
  // from side to side; GTK does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float XfceControlLook::list_row_text_inset(const text::TextSystem& text,
                                           ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color XfceControlLook::list_item_text_color(const Palette& palette,
                                                 ControlStateFlags flags,
                                                 ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void XfceControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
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
  context.canvas.fill_convex_polygon(triangle, {.color = theme.field});
  context.canvas.stroke_polyline(triangle, true,
                                 {.color = text_color_of(theme, flags)});
}

// --- Column lists ---

float XfceControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void XfceControlLook::draw_column_title_background(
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
           {.relief = pressed ? Relief::sunk : Relief::raised});
}

void XfceControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  // each title has a line and an edge at both sides
  constexpr BorderFlags sides = BorderFlags(Border::left) | Border::right;
  if (!has_area(rect) || orientation != layout::Orientation::vertical) {
    return;
  }
  const Surface surface = surface_of(theme_of(context.palette).paper);
  gfx::Rect side = rect.inset_by_copy(0, line_width);
  draw_lines(context.canvas, side, surface.dark, sides);
  side.y1 -= line_width;
  draw_edge(context.canvas, side, surface.light, surface.mid, sides);
}

void XfceControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                          const gfx::Color& /*base*/,
                                          bool ascending, bool primary) const {
  // it points to where the values get larger
  const Theme theme = theme_of(context.palette);
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::down : ArrowDirection::up,
             primary ? theme.ink : theme.gray,
             scaled(list_arrow, context.text));
}

bool XfceControlLook::bold_sorted_column_title() const { return false; }

text::FontRole XfceControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color XfceControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

bool XfceControlLook::column_row_dividers() const { return false; }

}  // namespace xfcelook::details
