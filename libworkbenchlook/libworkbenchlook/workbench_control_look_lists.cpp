// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libworkbenchlook/private/workbench_colors.hpp>
#include <libworkbenchlook/private/workbench_control_look.hpp>
#include <libworkbenchlook/private/workbench_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cmath>

// The look Workbench's menus and lists. All sizes and colors:
// docs/workbench-look.md.

namespace workbenchlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// between the text of an item and the next, above and below
constexpr float menu_item_top = 1;
constexpr float menu_item_bottom = 1;
// the label begins this far from the menu's edge, the check mark before it
constexpr float menu_label_left = 16;
constexpr float menu_mark_size = 17;
// what the bar of the item under the mouse leaves free: the black line, which
// is thicker at the sides, and as much of the menu
constexpr float menu_side_line = 2;
constexpr float menu_bar_inset = 2 * menu_side_line;

// --- Lists ---
constexpr float latch_arrow = 5;
constexpr float sort_arrow = 4;

}  // namespace

// --- Menus ---

void WorkbenchControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // the white bar at the top of the screen, with a black line below
  fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
  if (has_area(rect)) {
    // widgets::MenuBar drew a dark line below \a rect before
    fill(context.canvas, {rect.x0, rect.y1, rect.x1, rect.y1 + line_width},
         context.palette.get(ColorRole::window_border));
  }
}

void WorkbenchControlLook::draw_menu_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags /*flags*/,
                                                BorderFlags /*borders*/) const {
  fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
  gfx::Rect inside = rect;
  const gfx::Color line = context.palette.get(ColorRole::window_border);
  draw_lines(context.canvas, inside, line);
  draw_lines(context.canvas, inside, line, Border::left | Border::right);
}

void WorkbenchControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas,
         {rect.x0 + menu_bar_inset - line_width, rect.y0,
          rect.x1 - menu_bar_inset + line_width, rect.y1},
         context.palette.get(ColorRole::menu_selected_background));
  }
}

void WorkbenchControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, rect,
         context.palette.get(ColorRole::menu_selected_background));
  }
}

Insets WorkbenchControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = scaled(menu_item_top, text),
          .right = flat_look().menu_item_margins(text).right,
          .bottom = scaled(menu_item_bottom, text)};
}

void WorkbenchControlLook::draw_menu_item_mark(
    DrawContext& context, const gfx::Rect& margin, const gfx::Color& color,
    ControlStateFlags /*flags*/) const {
  if (!has_area(margin)) {
    return;
  }
  const float side = scaled(menu_mark_size, context.text);
  const float middle = std::floor((margin.y0 + margin.y1 - side) / 2);
  draw_check(context.canvas,
             {margin.x0 - line_width, middle, margin.x0 - line_width + side,
              middle + side},
             color);
}

// --- Lists ---

gfx::Color WorkbenchControlLook::list_item_text_color(const Palette& palette,
                                                      ControlStateFlags flags,
                                                      ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return panel_shades(palette).disabled;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void WorkbenchControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                           const gfx::Color& /*base*/,
                                           bool expanded,
                                           ControlStateFlags flags,
                                           ListKind /*kind*/) const {
  // Workbench has no trees: the triangle of its menus, which points to where
  // the rows are or would be
  const Shades shades = panel_shades(context.palette);
  draw_tipped_arrow(context.canvas, rect,
                    expanded ? ArrowDirection::down : ArrowDirection::right,
                    flags.has(ControlState::disabled)
                        ? shades.disabled
                        : context.palette.get(ColorRole::list_item_text),
                    scaled(latch_arrow, context.text));
}

// --- Column lists ---

void WorkbenchControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a button
  const Shades shades = panel_shades(context.palette);
  const bool pressed = flags.has(ControlState::clicked);
  draw_surface(context.canvas, rect, shades,
               pressed ? Edge::sunken : Edge::raised,
               pressed ? shades.pressed : shades.surface);
}

void WorkbenchControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // the dark edge of the button before it
  draw_lines(context.canvas, rect,
             context.palette.get(ColorRole::window_border),
             orientation == layout::Orientation::horizontal ? Border::bottom
                                                            : Border::right);
}

void WorkbenchControlLook::draw_sort_indicator(DrawContext& context,
                                               gfx::Rect rect,
                                               const gfx::Color& /*base*/,
                                               bool ascending,
                                               bool primary) const {
  draw_tipped_arrow(context.canvas, rect,
                    ascending ? ArrowDirection::up : ArrowDirection::down,
                    primary
                        ? context.palette.get(ColorRole::window_inactive_text)
                        : panel_shades(context.palette).trough,
                    scaled(sort_arrow, context.text));
}

gfx::Color WorkbenchControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::window_inactive_text);
}

}  // namespace workbenchlook::details
