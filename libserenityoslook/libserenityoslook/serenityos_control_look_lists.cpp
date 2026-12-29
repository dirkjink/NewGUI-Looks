// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libserenityoslook/private/serenityos_colors.hpp>
#include <libserenityoslook/private/serenityos_control_look.hpp>
#include <libserenityoslook/private/serenityos_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look SerenityOS's menus and lists. All sizes and colors:
// docs/serenityos-look.md.

namespace serenityoslook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_item_height = 22;
// the stripe at the left, in which the marks stand, and the label after it
constexpr float menu_stripe_width = 25;
constexpr float menu_label_left = 31;
// a mark is a check mark in the box of a check box
constexpr float menu_box_size = 13;
constexpr float menu_mark_size = 7;

// --- Lists ---
constexpr float list_text_inset = 4;
// a selected row while its list has no focus, in both schemes
constexpr gfx::Color inactive_selection = hex(0x606060);
constexpr float latch_size = 9;
constexpr float sort_arrow = 4;
constexpr float title_height = 16;

constexpr BorderFlags sides = BorderFlags(Border::left) | Border::right;

}  // namespace

// --- Menus ---

void SerenityOsControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // no edge: it goes over into the window
  fill(context.canvas, rect, panel_shades(context.palette).surface);
}

void SerenityOsControlLook::draw_menu_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // a black line around it, inside it the stripe at the left
    const Palette& palette = context.palette;
    fill(context.canvas, rect, palette.get(ColorRole::menu_background));
    draw_lines(context.canvas, rect, hex(0x000000));
    const float room = scaled(menu_stripe_width, context.text);
    fill(context.canvas,
         {std::min(rect.x0 + line_width, rect.x1), rect.y0,
          std::min(rect.x0 + room, rect.x1), rect.y1},
         panel_shades(palette).surface);
  }
}

void SerenityOsControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    // inside the menu's edge
    gfx::Rect item = inset_sides(rect, edge_width, sides);
    fill(context.canvas, item,
         context.palette.get(ColorRole::menu_selected_background));
    draw_lines(context.canvas, item,
               context.palette.get(ColorRole::menu_selected_border));
  }
}

void SerenityOsControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated) && has_area(rect)) {
    const Shades shades = button_shades(context.palette);
    draw_surface(context.canvas, rect, shades, Edge::thin_sunken,
                 shades.surface);
  }
}

float SerenityOsControlLook::menu_corner_radius() const { return 0; }

Insets SerenityOsControlLook::menu_shadow_insets() const {
  // the same in dark colors, which have none: the look is not told
  return {.left = shadow_reach,
          .top = shadow_reach,
          .right = shadow_reach,
          .bottom = shadow_reach};
}

void SerenityOsControlLook::draw_menu_shadow(DrawContext& context,
                                             gfx::Rect menu) const {
  if (!context.palette.is_dark()) {
    details::draw_shadow(context.canvas, menu);
  }
}

Insets SerenityOsControlLook::menu_item_margins(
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

void SerenityOsControlLook::draw_menu_item_mark(DrawContext& context,
                                                const gfx::Rect& margin,
                                                const gfx::Color& /*color*/,
                                                ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // a check box in the stripe
  const Palette& palette = context.palette;
  const float side = scaled(menu_box_size, context.text);
  const float mark = scaled(menu_mark_size, context.text);
  const float room = scaled(menu_stripe_width, context.text);
  const gfx::Rect box =
      box_in({margin.x0, margin.y0, margin.x0 + room, margin.y1}, {side, side});
  if (!has_area(box)) {
    return;
  }
  const bool disabled = flags.has(ControlState::disabled);
  const Shades shades = panel_shades(palette);
  gfx::Rect inside = box;
  draw_surface(
      context.canvas, inside, shades, Edge::field,
      disabled ? shades.surface : palette.get(ColorRole::document_background));
  draw_check(context.canvas, box_in(box, {mark, mark}),
             disabled ? shades.dark : palette.get(ColorRole::control_mark));
}

bool SerenityOsControlLook::highlights_menu_field_label() const {
  return false;
}

// --- Lists ---

bool SerenityOsControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> SerenityOsControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void SerenityOsControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags,
                                          ListKind /*kind*/) const {
  // from side to side, gray while the list has no focus
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         flags.has(ControlState::focused)
             ? context.palette.get(ColorRole::list_selected_background)
             : inactive_selection);
  }
}

float SerenityOsControlLook::list_row_text_inset(const text::TextSystem& text,
                                                 ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color SerenityOsControlLook::list_item_text_color(
    const Palette& palette, ControlStateFlags flags, ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return panel_shades(palette).disabled;
  }
  if (flags.has(ControlState::activated) && !flags.has(ControlState::focused)) {
    return hex(0xFFFFFF);
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void SerenityOsControlLook::draw_list_latch(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    bool expanded, ControlStateFlags flags, ListKind /*kind*/) const {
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

float SerenityOsControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void SerenityOsControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Shades shades = button_shades(context.palette);
  const bool pressed = flags.has(ControlState::clicked);
  const bool lit = pressed || flags.has(ControlState::hover);
  draw_surface(context.canvas, rect, shades,
               pressed ? Edge::pressed : Edge::button,
               lit ? shades.hover : shades.surface);
}

void SerenityOsControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // the edges of two buttons beside each other
  const Shades shades = button_shades(context.palette);
  const bool below = orientation == layout::Orientation::horizontal;
  const Border last = below ? Border::bottom : Border::right;
  gfx::Rect line = rect;
  if (!below) {
    draw_lines(context.canvas, line, shades.light, last);
  }
  draw_lines(context.canvas, line, shades.darkest, last);
  if (has_area(line)) {
    draw_lines(context.canvas, line, shades.dark, last);
  }
}

void SerenityOsControlLook::draw_sort_indicator(DrawContext& context,
                                                gfx::Rect rect,
                                                const gfx::Color& /*base*/,
                                                bool ascending,
                                                bool primary) const {
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::up : ArrowDirection::down,
             primary ? context.palette.get(ColorRole::panel_text)
                     : panel_shades(context.palette).disabled,
             scaled(sort_arrow, context.text));
}

bool SerenityOsControlLook::bold_sorted_column_title() const { return false; }

text::FontRole SerenityOsControlLook::column_title_font_role() const {
  return text::FontRole::bold;
}

gfx::Color SerenityOsControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

bool SerenityOsControlLook::column_row_dividers() const { return false; }

}  // namespace serenityoslook::details
