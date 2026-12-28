// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libriscoslook/private/risc_os_colors.hpp>
#include <libriscoslook/private/risc_os_control_look.hpp>
#include <libriscoslook/private/risc_os_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look RISC OS's menus and lists. All sizes and colors:
// docs/risc-os-look.md.

namespace riscoslook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_item_height = 22;
// the label begins this far from the menu's edge, the check mark before it
constexpr float menu_label_left = 17;
constexpr float menu_mark_size = 22;
// what the bar of the item under the mouse leaves free: the check mark and the
// triangle of a submenu
constexpr float menu_bar_left = 13;
constexpr float menu_bar_right = 13;

// --- Lists ---
constexpr float list_text_inset = 5;
constexpr float latch_arrow = 6;
constexpr float sort_arrow = 5;
constexpr float title_height = 20;

}  // namespace

// --- Menus ---

void RiscOsControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // a carved line separates it from the window
  const Shades shades = panel_shades(context.palette);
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

void RiscOsControlLook::draw_menu_background(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags /*flags*/,
                                             BorderFlags /*borders*/) const {
  fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
  draw_lines(context.canvas, rect,
             context.palette.get(ColorRole::window_border));
}

void RiscOsControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas,
         {rect.x0 + scaled(menu_bar_left, context.text), rect.y0,
          rect.x1 - scaled(menu_bar_right, context.text), rect.y1},
         context.palette.get(ColorRole::menu_selected_background));
  }
}

void RiscOsControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, rect,
         context.palette.get(ColorRole::menu_selected_background));
  }
}

gfx::Color RiscOsControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float RiscOsControlLook::menu_corner_radius() const { return 0; }

Insets RiscOsControlLook::menu_shadow_insets() const { return {}; }

void RiscOsControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                         gfx::Rect /*menu*/) const {
  // RISC OS has none
}

Insets RiscOsControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  // the item is its font's line and the margins, and a pixel to the next item
  const text::FontHeight height = text.height(text::FontRole::plain);
  const float line = std::ceil(height.ascent + height.descent + height.leading);
  const float room =
      std::max(0.0F, scaled(menu_item_height, text) - line_width - line);
  const float top = std::floor(room / 2);
  return {.left = scaled(menu_label_left, text),
          .top = top,
          .right = std::max(base_->menu_item_margins(text).right,
                            scaled(menu_bar_right, text) + edge_width),
          .bottom = room - top};
}

void RiscOsControlLook::draw_menu_item_mark(DrawContext& context,
                                            const gfx::Rect& margin,
                                            const gfx::Color& /*color*/,
                                            ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // it stands beside the bar of the item under the mouse, not on it
  const float side = scaled(menu_mark_size, context.text);
  const float middle = std::floor((margin.y0 + margin.y1 - side) / 2);
  draw_check(context.canvas,
             {margin.x0 - line_width, middle, margin.x0 - line_width + side,
              middle + side},
             flags.has(ControlState::disabled)
                 ? panel_shades(context.palette).disabled
                 : context.palette.get(ColorRole::menu_item_text));
}

bool RiscOsControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool RiscOsControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> RiscOsControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void RiscOsControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags,
                                      ListKind /*kind*/) const {
  // RISC OS does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float RiscOsControlLook::list_row_text_inset(const text::TextSystem& text,
                                             ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color RiscOsControlLook::list_item_text_color(const Palette& palette,
                                                   ControlStateFlags flags,
                                                   ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return panel_shades(palette).disabled;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void RiscOsControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& /*base*/,
                                        bool expanded, ControlStateFlags flags,
                                        ListKind /*kind*/) const {
  // RISC OS has no trees: the triangle of its menus, which points to where the
  // rows are or would be
  const Shades shades = panel_shades(context.palette);
  draw_arrow(
      context.canvas, rect,
      expanded ? ArrowDirection::down : ArrowDirection::right,
      flags.has(ControlState::disabled) ? shades.line : sign_gray(shades),
      scaled(latch_arrow, context.text));
}

// --- Column lists ---

float RiscOsControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void RiscOsControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // the title of a menu or window
  draw_slab(context.canvas, rect,
            slab_of(context.palette.get(ColorRole::window_inactive_tab)),
            flags.has(ControlState::clicked));
}

void RiscOsControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // the black lines between the parts of a window
  draw_lines(context.canvas, rect,
             context.palette.get(ColorRole::window_border),
             orientation == layout::Orientation::horizontal ? Border::bottom
                                                            : Border::right);
}

void RiscOsControlLook::draw_sort_indicator(DrawContext& context,
                                            gfx::Rect rect,
                                            const gfx::Color& /*base*/,
                                            bool ascending,
                                            bool primary) const {
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::up : ArrowDirection::down,
             primary
                 ? context.palette.get(ColorRole::window_inactive_text)
                 : slab_of(context.palette.get(ColorRole::window_inactive_tab))
                       .inner_dark,
             scaled(sort_arrow, context.text));
}

bool RiscOsControlLook::bold_sorted_column_title() const { return false; }

text::FontRole RiscOsControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color RiscOsControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::window_inactive_text);
}

bool RiscOsControlLook::column_row_dividers() const { return false; }

}  // namespace riscoslook::details
