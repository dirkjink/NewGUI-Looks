// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenmentlook/private/enlightenment_colors.hpp>
#include <libenlightenmentlook/private/enlightenment_control_look.hpp>
#include <libenlightenmentlook/private/enlightenment_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look Enlightenment's menus and lists. All sizes and colors:
// docs/enlightenment-look.md.

namespace enlightenmentlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_item_height = 24;
constexpr float menu_mark_left = 5;
constexpr float menu_label_left = 23;

// --- Lists ---
constexpr float list_text_inset = 5;
constexpr float title_height = 23;

}  // namespace

// --- Menus ---

void EnlightenmentControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // a menu bar has the window's color; the line below it is
  // widgets::MenuBar's
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::panel_background)});
  }
}

void EnlightenmentControlLook::draw_menu_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // a surface with a shadow, without a border
  draw_face(context.canvas, rect,
            context.palette.get(ColorRole::menu_background));
}

void EnlightenmentControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_face(context.canvas, rect,
              context.palette.get(ColorRole::menu_selected_background));
  }
}

void EnlightenmentControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_face(context.canvas, rect,
              context.palette.get(ColorRole::menu_selected_background));
  }
}

gfx::Color EnlightenmentControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float EnlightenmentControlLook::menu_corner_radius() const { return 0; }

Insets EnlightenmentControlLook::menu_shadow_insets() const {
  const float reach = menu_shadow.reach();
  return {.left = std::ceil(reach),
          .top = std::ceil(std::max(0.0F, reach - menu_shadow.drop)),
          .right = std::ceil(reach),
          .bottom = std::ceil(reach + menu_shadow.drop)};
}

void EnlightenmentControlLook::draw_menu_shadow(DrawContext& context,
                                                gfx::Rect menu) const {
  draw_shadow(context.canvas, {.rect = menu, .radii = {}}, menu_shadow);
}

Insets EnlightenmentControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  // the item is its font's line and the margins, and a pixel to the next item
  const text::FontHeight height = text.height(text::FontRole::plain);
  const float line = std::ceil(height.ascent + height.descent + height.leading);
  const float room =
      std::max(0.0F, scaled(menu_item_height, text) - line_width - line);
  // The pixel to the next item goes above the text: a menu field takes this
  // margin for its own text, which would stand too high otherwise.
  const float top = std::min(room, std::floor(room / 2) + line_width);
  return {.left = scaled(menu_label_left, text),
          .top = top,
          .right = base_->menu_item_margins(text).right,
          .bottom = room - top};
}

void EnlightenmentControlLook::draw_menu_item_mark(
    DrawContext& context, const gfx::Rect& margin, const gfx::Color& color,
    ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // a check mark alone, in the text's color
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(mark_size, context.text);
  draw_check(context.canvas,
             square_in({left, margin.y0, left + side, margin.y1}, side),
             flags.has(ControlState::disabled)
                 ? disabled_text.for_palette(context.palette)
                 : color);
}

bool EnlightenmentControlLook::highlights_menu_field_label() const {
  return false;
}

// --- Lists ---

bool EnlightenmentControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> EnlightenmentControlLook::list_background(
    const Palette& /*palette*/, ListKind /*kind*/) const {
  // every kind of list has the palette's
  return std::nullopt;
}

void EnlightenmentControlLook::draw_list_row(DrawContext& context,
                                             gfx::Rect row,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags flags,
                                             ListKind /*kind*/) const {
  // from side to side
  if (!has_area(row)) {
    return;
  }
  // the theme does not mark the row under the mouse
  if (flags.has(ControlState::activated)) {
    draw_face(context.canvas, row,
              context.palette.get(ColorRole::list_selected_background));
  }
}

float EnlightenmentControlLook::list_row_text_inset(
    const text::TextSystem& text, ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color EnlightenmentControlLook::list_item_text_color(
    const Palette& palette, ControlStateFlags flags, ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_text.for_palette(palette);
  }
  if (flags.has(ControlState::activated)) {
    return palette.get(ColorRole::list_selected_item_text);
  }
  return palette.get(ColorRole::list_item_text);
}

void EnlightenmentControlLook::draw_list_latch(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    bool expanded, ControlStateFlags flags, ListKind kind) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             list_item_text_color(context.palette, flags, kind),
             scaled(2 * arrow_half, context.text) / 2);
}

// --- Column lists ---

float EnlightenmentControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void EnlightenmentControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/) const {
  // The theme has no lists with titles: they look like its buttons.
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::control_background)});
  }
}

void EnlightenmentControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  // no line below the titles, gaps between them
  if (orientation == layout::Orientation::horizontal) {
    return;
  }
  draw_lines(context.canvas, rect,
             context.palette.get(ColorRole::panel_background), Border::right);
}

void EnlightenmentControlLook::draw_sort_indicator(DrawContext& context,
                                                   gfx::Rect rect,
                                                   const gfx::Color& /*base*/,
                                                   bool ascending,
                                                   bool primary) const {
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::up : ArrowDirection::down,
             primary ? context.palette.get(ColorRole::panel_text)
                     : disabled_text.for_palette(context.palette),
             scaled(2 * arrow_half, context.text) / 2);
}

bool EnlightenmentControlLook::bold_sorted_column_title() const {
  return false;
}

bool EnlightenmentControlLook::column_row_dividers() const { return false; }

}  // namespace enlightenmentlook::details
