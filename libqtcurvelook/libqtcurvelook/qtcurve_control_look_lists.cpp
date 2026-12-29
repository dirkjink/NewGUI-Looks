// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libqtcurvelook/private/qtcurve_colors.hpp>
#include <libqtcurvelook/private/qtcurve_control_look.hpp>
#include <libqtcurvelook/private/qtcurve_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

// The look QtCurve's menus and lists. All sizes and colors:
// docs/qtcurve-look.md.

namespace qtcurvelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// between the text of an item and the next, above and below
constexpr float menu_item_room = 3;
// the label begins this far from the menu's edge, the box before it closer
constexpr float menu_label_left = 28;
constexpr float menu_mark_left = 5;
constexpr float menu_mark_size = 15;
constexpr float item_radius = 4;

// --- Lists ---
constexpr float list_text_inset = 4;
constexpr float row_radius = 3;
constexpr float title_height = 21;

}  // namespace

// --- Menus ---

void QtCurveControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // the window's color; widgets::MenuBar drew a dark line below \a rect before
  fill(context.canvas, {rect.x0, rect.y0, rect.x1, rect.y1 + line_width},
       theme_of(context.palette).panel);
}

void QtCurveControlLook::draw_menu_background(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags /*flags*/,
                                              BorderFlags /*borders*/) const {
  const gfx::Color color = context.palette.get(ColorRole::menu_background);
  fill(context.canvas, rect, color);
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, shade(color, factor::line));
}

void QtCurveControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (!flags.has(ControlState::activated) || !has_area(rect)) {
    return;
  }
  // it fades into the menu towards the right end
  constexpr float even = 0.4F;
  const gfx::Color color =
      context.palette.get(ColorRole::menu_selected_background);
  const gfx::Rect box = inset_sides(rect, 2 * line_width,
                                    BorderFlags(Border::left) | Border::right);
  if (has_area(box)) {
    const gfx::Rect rest{box.x0 + (box.width() * even), box.y0, box.x1, box.y1};
    fill_round(context.canvas, box, gfx::Radii::uniform(item_radius),
               face_paint(rest, {.start = color, .end = color.with_alpha(0)},
                          Border::left));
  }
}

void QtCurveControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    fill_round(
        context.canvas, rect, gfx::Radii::uniform(row_radius),
        {.color = context.palette.get(ColorRole::menu_selected_background)});
  }
}

gfx::Color QtCurveControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float QtCurveControlLook::menu_corner_radius() const { return 0; }

Insets QtCurveControlLook::menu_shadow_insets() const { return {}; }

void QtCurveControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                          gfx::Rect /*menu*/) const {
  // its menus have a line only
}

Insets QtCurveControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = scaled(menu_item_room, text),
          .right = base_->menu_item_margins(text).right,
          .bottom = scaled(menu_item_room, text)};
}

void QtCurveControlLook::draw_menu_item_mark(DrawContext& context,
                                             const gfx::Rect& margin,
                                             const gfx::Color& color,
                                             ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // a check box
  const float side = scaled(menu_mark_size, context.text);
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const gfx::Rect box =
      box_in({left, margin.y0, left + side, margin.y1}, {side, side});
  if (has_area(box)) {
    constexpr float radius = 3;
    const Theme theme = theme_of(context.palette);
    gfx::Rect inside = box;
    draw_box(
        context.canvas, inside,
        skin_of(flags.has(ControlState::disabled) ? theme.panel : theme.button),
        Border::top, ngui::look::all_borders, radius);
    draw_check(context.canvas, box, color);
  }
}

bool QtCurveControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool QtCurveControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> QtCurveControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void QtCurveControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags,
                                       ListKind /*kind*/) const {
  // QtCurve does not mark the one under the mouse
  if (flags.has(ControlState::activated) && has_area(row)) {
    constexpr float lightest = 1.29F;
    constexpr float darkest = 0.91F;
    fill_round(context.canvas, row, gfx::Radii::uniform(row_radius),
               face_paint(row, face_of(context.palette.get(
                                           ColorRole::list_selected_background),
                                       lightest, darkest)));
  }
}

float QtCurveControlLook::list_row_text_inset(const text::TextSystem& text,
                                              ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color QtCurveControlLook::list_item_text_color(const Palette& palette,
                                                    ControlStateFlags flags,
                                                    ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_color(theme_of(palette));
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void QtCurveControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                         const gfx::Color& /*base*/,
                                         bool expanded, ControlStateFlags flags,
                                         ListKind /*kind*/) const {
  // an arrow that points to where the rows are or would be
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  gfx::Color color = theme.text;
  if (flags.has(ControlState::disabled)) {
    color = disabled_color(theme);
  } else if (flags.has(ControlState::activated)) {
    color = context.palette.get(ColorRole::list_selected_item_text);
  }
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right, color,
             scaled(1, context.text));
}

// --- Column lists ---

float QtCurveControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void QtCurveControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // flat, and darker in the last rows above the line; lighter while it is held,
  // with the accent below
  constexpr float lighter = 1.027F;
  constexpr float accent_part = 0.63F;
  constexpr float pale_part = 0.33F;
  constexpr auto rows = std::to_array<float>({0.912F, 0.95F, 0.985F});
  const Theme theme = theme_of(context.palette);
  const bool held = flags.has(ControlState::clicked);
  const gfx::Color color = held ? shade(theme.panel, lighter) : theme.panel;
  gfx::Canvas& canvas = context.canvas;
  fill(canvas, rect, color);
  gfx::Rect inside = rect;
  const gfx::Color accent = shade(theme.accent, factor::thumb_line);
  draw_lines(canvas, inside,
             held ? over(accent.with_alpha(accent_part), color) : theme.line(),
             Border::bottom);
  if (held) {
    draw_lines(canvas, inside, over(accent.with_alpha(pale_part), color),
               Border::bottom);
  }
  for (const float darker : rows) {
    if (!has_area(inside) || (held && darker == rows.front())) {
      continue;
    }
    draw_lines(canvas, inside, shade(color, darker), Border::bottom);
  }
}

void QtCurveControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  if (orientation == layout::Orientation::horizontal) {
    draw_lines(context.canvas, rect, theme.line(), Border::bottom);
    return;
  }
  // a line that fades towards its ends
  constexpr float room = 5;
  draw_fading_line(context.canvas,
                   {rect.x1 - line_width, rect.y0 + room, rect.x1,
                    rect.y1 - room - line_width},
                   theme.line());
}

void QtCurveControlLook::draw_sort_indicator(DrawContext& context,
                                             gfx::Rect rect,
                                             const gfx::Color& /*base*/,
                                             bool ascending,
                                             bool primary) const {
  // as in KDE, it points down when the first is the smallest
  const Theme theme = theme_of(context.palette);
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::down : ArrowDirection::up,
             primary ? theme.text : disabled_color(theme),
             scaled(1, context.text));
}

bool QtCurveControlLook::bold_sorted_column_title() const { return false; }

text::FontRole QtCurveControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color QtCurveControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::control_text);
}

bool QtCurveControlLook::column_row_dividers() const { return false; }

}  // namespace qtcurvelook::details
