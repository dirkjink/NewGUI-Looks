// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkeramiklook/private/keramik_colors.hpp>
#include <libkeramiklook/private/keramik_control_look.hpp>
#include <libkeramiklook/private/keramik_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look Keramik's menus and lists. All sizes and colors:
// docs/keramik-look.md.

namespace keramiklook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// between the text of an item and the next, above and below
constexpr float menu_item_room = 2;
// the label begins this far from the menu's edge
constexpr float menu_label_left = 25;
// the box around the mark of an item, from the menu's edge
constexpr float menu_mark_left = 3;
constexpr float menu_mark_width = 19;

// --- Lists ---
constexpr float list_text_inset = 4;
constexpr float list_arrow = 4;
constexpr float title_height = 22;
constexpr float latch_size = 9;

// The lines of a column's title, at the right and below.
void draw_title_lines(gfx::Canvas& canvas, gfx::Rect& rect, const Theme& theme,
                      BorderFlags borders = BorderFlags(Border::right) |
                                            Border::bottom) {
  constexpr float beside = 0.6F;
  constexpr float below = 0.73F;
  draw_lines(canvas, rect, times(theme.button, beside),
             borders & Border::right);
  draw_lines(canvas, rect, times(theme.button, below),
             borders & Border::bottom);
}

}  // namespace

// --- Menus ---

void KeramikControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // widgets::MenuBar drew a dark line below \a rect before
    constexpr Tone above{.color = 0.94F, .white = 0};
    constexpr Tone below{.color = 0.81F, .white = 0.25F};
    const gfx::Color button = theme_of(context.palette).button;
    const float end = rect.y1 + line_width;
    fill(context.canvas, {rect.x0, rect.y0, rect.x1, end},
         gfx::Paint{
             .gradient = gfx::LinearGradient{
                 .p0 = {rect.x0, rect.y0},
                 .p1 = {rect.x0, end},
                 .stops = {{{.offset = 0, .color = toned(button, above)},
                            {.offset = 1, .color = toned(button, below)}}},
                 .count = 2}});
  }
}

void KeramikControlLook::draw_menu_background(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags /*flags*/,
                                              BorderFlags /*borders*/) const {
  fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
  gfx::Rect inside = rect;
  const Theme theme = theme_of(context.palette);
  draw_sunken_lines(context.canvas, inside, light_line(theme),
                    edge_color(theme));
  // the dark lines meet in the corner
  fill(context.canvas, {rect.x0, inside.y1, rect.x1, rect.y1},
       edge_color(theme));
  fill(context.canvas, {inside.x1, rect.y0, rect.x1, rect.y1},
       edge_color(theme));
}

void KeramikControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    // between the lines of the menu
    draw_shine(context.canvas,
               inset_sides(rect, line_width,
                           BorderFlags(Border::left) | Border::right),
               {.color = theme_of(context.palette).accent}, item_shine);
  }
}

void KeramikControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated) && has_area(rect)) {
    // the beginning of the menu
    constexpr float brighter = 1.1F;
    const Theme theme = theme_of(context.palette);
    fill(context.canvas, rect, times(theme.panel, brighter));
    gfx::Rect item = rect;
    draw_lines(context.canvas, item, edge_color(theme),
               BorderFlags(Border::left) | Border::top);
  }
}

gfx::Color KeramikControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

float KeramikControlLook::menu_corner_radius() const { return 0; }

Insets KeramikControlLook::menu_shadow_insets() const { return {}; }

void KeramikControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                          gfx::Rect /*menu*/) const {
  // its menus have lines only
}

Insets KeramikControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = scaled(menu_item_room, text),
          .right = base_->menu_item_margins(text).right,
          .bottom = scaled(menu_item_room, text)};
}

void KeramikControlLook::draw_menu_item_mark(
    DrawContext& context, const gfx::Rect& margin, const gfx::Color& /*color*/,
    ControlStateFlags /*flags*/) const {
  // a tick in a light box with a dark line above and at the left
  const float left = margin.x0 + menu_mark_left;
  gfx::Rect box{left, margin.y0 + line_width,
                left + scaled(menu_mark_width, context.text),
                margin.y1 - line_width};
  if (!has_area(margin) || !has_area(box)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  constexpr float brighter = 1.1F;
  fill(context.canvas, box, times(theme.panel, brighter));
  draw_lines(context.canvas, box, edge_color(theme),
             BorderFlags(Border::top) | Border::left);
  if (!has_area(box)) {
    return;
  }
  constexpr gfx::Size tick{8, 7};
  const float unit = std::min({std::max(line_width, scaled(1, context.text)),
                               box.width() / tick.w, box.height() / tick.h});
  const gfx::Rect mark = box_in(box, {tick.w * unit, tick.h * unit});
  draw_tick(context.canvas, {mark.x0, mark.y0}, unit,
            context.palette.get(ColorRole::control_mark));
}

bool KeramikControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool KeramikControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> KeramikControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void KeramikControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags,
                                       ListKind /*kind*/) const {
  // Keramik does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float KeramikControlLook::list_row_text_inset(const text::TextSystem& text,
                                              ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color KeramikControlLook::list_item_text_color(const Palette& palette,
                                                    ControlStateFlags flags,
                                                    ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_color(theme_of(palette));
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void KeramikControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                         const gfx::Color& /*base*/,
                                         bool expanded, ControlStateFlags flags,
                                         ListKind /*kind*/) const {
  // a box with a minus when open and a plus when not
  const Theme theme = theme_of(context.palette);
  const float side = scaled(latch_size, context.text);
  gfx::Rect box = box_in(rect, {side, side});
  if (std::min(box.width(), box.height()) < latch_size) {
    // no room for a sign with a line around it
    return;
  }
  draw_box(context.canvas, box, disabled_color(theme), {.color = theme.base},
           ngui::look::all_borders, 0);
  const gfx::Color color = flags.has(ControlState::disabled)
                               ? disabled_color(theme)
                               : context.palette.get(ColorRole::list_item_text);
  const gfx::Rect sign = box.inset_by_copy(line_width, line_width);
  const gfx::Rect level =
      band_of(sign, line_width, layout::Orientation::horizontal);
  fill(context.canvas, level, color);
  if (!expanded) {
    const gfx::Rect upright =
        band_of(sign, line_width, layout::Orientation::vertical);
    fill(context.canvas, {upright.x0, upright.y0, upright.x1, level.y0}, color);
    fill(context.canvas, {upright.x0, level.y1, upright.x1, upright.y1}, color);
  }
}

// --- Column lists ---

float KeramikControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void KeramikControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  draw_title_lines(context.canvas, rect, theme);
  draw_shine(
      context.canvas, rect, {.color = theme.button},
      flags.has(ControlState::clicked) ? pressed_title_shine : title_shine);
}

void KeramikControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // the lines of the title before it
  draw_title_lines(context.canvas, rect, theme_of(context.palette),
                   orientation == layout::Orientation::horizontal
                       ? BorderFlags(Border::bottom)
                       : BorderFlags(Border::right));
}

void KeramikControlLook::draw_sort_indicator(DrawContext& context,
                                             gfx::Rect rect,
                                             const gfx::Color& /*base*/,
                                             bool ascending,
                                             bool primary) const {
  // as in Keramik, it points down when the first is the smallest
  const Theme theme = theme_of(context.palette);
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::down : ArrowDirection::up,
             primary ? theme.text : disabled_color(theme),
             scaled(list_arrow, context.text));
}

bool KeramikControlLook::bold_sorted_column_title() const { return false; }

text::FontRole KeramikControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color KeramikControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::control_text);
}

bool KeramikControlLook::column_row_dividers() const { return false; }

}  // namespace keramiklook::details
