// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplastiklook/private/plastik_colors.hpp>
#include <libplastiklook/private/plastik_control_look.hpp>
#include <libplastiklook/private/plastik_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look Plastik's menus and lists. All sizes and colors:
// docs/plastik-look.md.

namespace plastiklook::details {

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

}  // namespace

// --- Menus ---

void PlastikControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // widgets::MenuBar drew a dark line below \a rect before
    fill(context.canvas, {rect.x0, rect.y0, rect.x1, rect.y1 + line_width},
         theme_of(context.palette).panel);
  }
}

void PlastikControlLook::draw_menu_background(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags /*flags*/,
                                              BorderFlags /*borders*/) const {
  constexpr float darker = 0.59F;
  fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside,
             times(theme_of(context.palette).panel, darker));
}

void PlastikControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    // between the lines of the menu
    draw_bevel(context.canvas,
               inset_sides(rect, line_width,
                           BorderFlags(Border::left) | Border::right),
               chosen_bevel(theme_of(context.palette).accent),
               BorderFlags(Border::top) | Border::bottom);
  }
}

void PlastikControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated) && has_area(rect)) {
    // a pressed button
    const Theme theme = theme_of(context.palette);
    gfx::Rect item = rect;
    draw_surface(context.canvas, item, theme.line, pressed_bevel(theme));
  }
}

gfx::Color PlastikControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

float PlastikControlLook::menu_corner_radius() const { return 0; }

Insets PlastikControlLook::menu_shadow_insets() const { return {}; }

void PlastikControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                          gfx::Rect /*menu*/) const {
  // its menus have a line only
}

Insets PlastikControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = scaled(menu_item_room, text),
          .right = base_->menu_item_margins(text).right,
          .bottom = scaled(menu_item_room, text)};
}

void PlastikControlLook::draw_menu_item_mark(
    DrawContext& context, const gfx::Rect& margin, const gfx::Color& /*color*/,
    ControlStateFlags /*flags*/) const {
  // the mark of a check box in a box with a dark line above and at the left
  const float left = margin.x0 + menu_mark_left;
  gfx::Rect box{left, margin.y0 + line_width,
                left + scaled(menu_mark_width, context.text),
                margin.y1 - line_width};
  if (!has_area(margin) || !has_area(box)) {
    return;
  }
  constexpr float darker = 0.35F;
  const Theme theme = theme_of(context.palette);
  const gfx::Color menu =
      over(context.palette.get(ColorRole::menu_background), theme.panel);
  constexpr float lighter = 1.05F;
  fill(context.canvas, box, times(menu, lighter));
  draw_lines(context.canvas, box, times(theme.panel, darker),
             BorderFlags(Border::top) | Border::left);
  if (!has_area(box)) {
    return;
  }
  const float side = std::min(
      {scaled(check_box_size, context.text), box.width(), box.height()});
  const gfx::Rect mark = box_in(box, {side, side});
  draw_check(context.canvas, {mark.x0, mark.y0}, side / check_box_size,
             context.palette.get(ColorRole::control_mark));
}

bool PlastikControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool PlastikControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> PlastikControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void PlastikControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags,
                                       ListKind /*kind*/) const {
  // Plastik does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float PlastikControlLook::list_row_text_inset(const text::TextSystem& text,
                                              ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color PlastikControlLook::list_item_text_color(const Palette& palette,
                                                    ControlStateFlags flags,
                                                    ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_color(theme_of(palette));
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void PlastikControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                         const gfx::Color& /*base*/,
                                         bool expanded, ControlStateFlags flags,
                                         ListKind /*kind*/) const {
  // a box with a minus when open and a plus when not
  constexpr float darker = 0.46F;
  const Theme theme = theme_of(context.palette);
  const float side = scaled(latch_size, context.text);
  gfx::Rect box = box_in(rect, {side, side});
  if (std::min(box.width(), box.height()) < latch_size) {
    // no room for a sign with a line around it
    return;
  }
  draw_box(context.canvas, box, times(theme.base, darker),
           {.color = theme.base}, ngui::look::all_borders, line_width);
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

float PlastikControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void PlastikControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a button whose lines are at the right and below
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  draw_lines(canvas, rect, theme.line,
             BorderFlags(Border::right) | Border::bottom);
  draw_bevel(canvas, rect,
             flags.has(ControlState::clicked) ? pressed_bevel(theme)
                                              : button_bevel(theme),
             ngui::look::all_borders, Border::top, 0);
}

void PlastikControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // the lines of the title before it
  draw_lines(context.canvas, rect, theme_of(context.palette).line,
             orientation == layout::Orientation::horizontal ? Border::bottom
                                                            : Border::right);
}

void PlastikControlLook::draw_sort_indicator(DrawContext& context,
                                             gfx::Rect rect,
                                             const gfx::Color& /*base*/,
                                             bool ascending,
                                             bool primary) const {
  // as in Plastik, it points down when the first is the smallest
  const Theme theme = theme_of(context.palette);
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::down : ArrowDirection::up,
             primary ? theme.text : disabled_color(theme),
             scaled(list_arrow, context.text));
}

bool PlastikControlLook::bold_sorted_column_title() const { return false; }

text::FontRole PlastikControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color PlastikControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::control_text);
}

bool PlastikControlLook::column_row_dividers() const { return false; }

}  // namespace plastiklook::details
