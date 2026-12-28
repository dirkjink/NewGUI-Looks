// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfusionlook/private/fusion_colors.hpp>
#include <libfusionlook/private/fusion_control_look.hpp>
#include <libfusionlook/private/fusion_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look Fusion's menus and lists. All sizes and colors:
// docs/fusion-look.md.

namespace fusionlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// between the text of an item and the next, above and below
constexpr float menu_item_room = 3;
// the label begins this far from the menu's edge, the box before it closer
constexpr float menu_label_left = 28;
constexpr float menu_mark_left = 8;

// --- Lists ---
constexpr float list_text_inset = 4;
constexpr float list_arrow = 4;
constexpr float title_height = 22;

}  // namespace

// --- Menus ---

void FusionControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  constexpr float line_part = 0.37F;
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, theme.panel);
  // widgets::MenuBar drew a dark line below \a rect before
  fill(context.canvas, {rect.x0, rect.y1, rect.x1, rect.y1 + line_width},
       faint_line(theme, line_part));
}

void FusionControlLook::draw_menu_background(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags /*flags*/,
                                             BorderFlags /*borders*/) const {
  fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
  gfx::Rect inside = rect;
  constexpr float light = 0.19F;
  draw_lines(context.canvas, inside, theme_of(context.palette).line);
  draw_lines(context.canvas, inside, hex(0xFFFFFF, light));
}

void FusionControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    gfx::Rect item = inset_sides(rect, line_width,
                                 BorderFlags(Border::left) | Border::right);
    draw_lines(context.canvas, item,
               context.palette.get(ColorRole::menu_selected_border));
    fill(context.canvas, item,
         context.palette.get(ColorRole::menu_selected_background));
  }
}

void FusionControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    gfx::Rect item = rect;
    draw_lines(context.canvas, item,
               context.palette.get(ColorRole::menu_selected_border));
    fill(context.canvas, item,
         context.palette.get(ColorRole::menu_selected_background));
  }
}

gfx::Color FusionControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float FusionControlLook::menu_corner_radius() const { return 0; }

Insets FusionControlLook::menu_shadow_insets() const { return {}; }

void FusionControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                         gfx::Rect /*menu*/) const {
  // its menus have a line only
}

Insets FusionControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = scaled(menu_item_room, text),
          .right = base_->menu_item_margins(text).right,
          .bottom = scaled(menu_item_room, text)};
}

void FusionControlLook::draw_menu_item_mark(DrawContext& context,
                                            const gfx::Rect& margin,
                                            const gfx::Color& /*color*/,
                                            ControlStateFlags /*flags*/) const {
  if (!has_area(margin)) {
    return;
  }
  // a check box
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(check_box_size, context.text);
  gfx::Rect box =
      box_in({left, margin.y0, left + side, margin.y1}, {side, side});
  if (has_area(box)) {
    draw_check_box(context, box, {}, ControlState::activated);
  }
}

bool FusionControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool FusionControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> FusionControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void FusionControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags,
                                      ListKind /*kind*/) const {
  // Fusion does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float FusionControlLook::list_row_text_inset(const text::TextSystem& text,
                                             ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color FusionControlLook::list_item_text_color(const Palette& palette,
                                                   ControlStateFlags flags,
                                                   ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_color(theme_of(palette));
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void FusionControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& /*base*/,
                                        bool expanded, ControlStateFlags flags,
                                        ListKind /*kind*/) const {
  // a triangle that points to where the rows are or would be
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
             expanded ? ArrowDirection::down : ArrowDirection::right,
             color.with_alpha(arrow_part), scaled(list_arrow, context.text));
}

// --- Column lists ---

float FusionControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void FusionControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  constexpr float side_line = 0.36F;
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  fill(canvas, rect,
       flags.has(ControlState::clicked)
           ? gfx::Paint{.color = pressed_color(theme)}
           : face_paint(rect, {.start = theme.page, .end = theme.end}));
  draw_lines(canvas, rect, theme.line, Border::bottom);
  draw_lines(canvas, rect, faint_line(theme, side_line), Border::right);
}

void FusionControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // the lines of the box before it
  constexpr float side_line = 0.36F;
  const Theme theme = theme_of(context.palette);
  if (orientation == layout::Orientation::horizontal) {
    draw_lines(context.canvas, rect, theme.line, Border::bottom);
  } else {
    draw_lines(context.canvas, rect, faint_line(theme, side_line),
               Border::right);
  }
}

void FusionControlLook::draw_sort_indicator(DrawContext& context,
                                            gfx::Rect rect,
                                            const gfx::Color& /*base*/,
                                            bool ascending,
                                            bool primary) const {
  // as in Fusion, it points down when the first is the smallest
  const Theme theme = theme_of(context.palette);
  draw_arrow(
      context.canvas, rect,
      ascending ? ArrowDirection::down : ArrowDirection::up,
      (primary ? theme.text : disabled_color(theme)).with_alpha(arrow_part),
      scaled(list_arrow, context.text));
}

bool FusionControlLook::bold_sorted_column_title() const { return false; }

text::FontRole FusionControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color FusionControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::control_text);
}

bool FusionControlLook::column_row_dividers() const { return false; }

}  // namespace fusionlook::details
