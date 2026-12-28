// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmaterialook/private/materia_colors.hpp>
#include <libmaterialook/private/materia_control_look.hpp>
#include <libmaterialook/private/materia_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look Materia's menus and lists. All sizes and colors:
// docs/materia-look.md.

namespace materialook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr Shadow menu_shadow{
    .drop = 3, .blur = 8, .spread = -2, .opacity = 0.52F};
constexpr float menu_item_height = 28;
// a mark's box begins this far from the menu's edge, its surface is that much
// smaller than in a window, and the label comes after it
constexpr float menu_mark_left = 5;
constexpr float menu_mark_size = 22;
constexpr float menu_label_left = 32;

// --- Lists ---
constexpr float row_hover_opacity = 0.04F;
constexpr float list_text_inset = 5;
constexpr float title_height = 29;

// The theme's lines between and below the titles of columns, and the titles.
gfx::Color title_color(const Palette& palette, float opacity) {
  return over(ink(palette, opacity), palette.get(ColorRole::list_background));
}

bool is_sidebar(ListKind kind) {
  return kind == ListKind::sidebar_list || kind == ListKind::sidebar_outline;
}

// The surface of what is under the mouse or open.
void draw_veil(DrawContext& context, const gfx::Rect& rect, float opacity) {
  if (has_area(rect)) {
    context.canvas.fill_rect(rect, {.color = ink(context.palette, opacity)});
  }
}

}  // namespace

// --- Menus ---

void MateriaControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // the line below it is widgets::MenuBar's
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::window_tab)});
  }
}

void MateriaControlLook::draw_menu_background(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags /*flags*/,
                                              BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  context.canvas.fill_rrect(
      {.rect = rect, .radii = gfx::Radii::uniform(corner_radius)},
      {.color = context.palette.get(ColorRole::menu_background)});
}

void MateriaControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_veil(context, rect, hover_opacity);
  }
}

void MateriaControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_veil(context, rect, divider_opacity);
  }
}

float MateriaControlLook::menu_corner_radius() const { return corner_radius; }

Insets MateriaControlLook::menu_shadow_insets() const {
  const float reach = menu_shadow.reach();
  return {.left = reach,
          .top = std::max(0.0F, reach - menu_shadow.drop),
          .right = reach,
          .bottom = reach + menu_shadow.drop};
}

void MateriaControlLook::draw_menu_shadow(DrawContext& context,
                                          gfx::Rect menu) const {
  draw_shadow(context.canvas,
              {.rect = menu, .radii = gfx::Radii::uniform(corner_radius)},
              menu_shadow);
}

Insets MateriaControlLook::menu_item_margins(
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

void MateriaControlLook::draw_menu_item_mark(DrawContext& context,
                                             const gfx::Rect& margin,
                                             const gfx::Color& /*color*/,
                                             ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // a check box as in a window
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  draw_mark_box(context.canvas, context.palette,
                square_in({left, margin.y0, left + side, margin.y1}, side),
                context.palette.get(ColorRole::menu_background),
                {.is_round = false,
                 .sign = Sign::check,
                 .is_disabled = flags.has(ControlState::disabled)});
}

bool MateriaControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool MateriaControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> MateriaControlLook::list_background(
    const Palette& palette, ListKind kind) const {
  if (is_sidebar(kind)) {
    return palette.get(ColorRole::panel_background);
  }
  return std::nullopt;
}

void MateriaControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags,
                                       ListKind /*kind*/) const {
  // from side to side, with or without the focus
  if (flags.has(ControlState::activated) && has_area(row)) {
    context.canvas.fill_rect(
        row,
        {.color = accent_of(context.palette).with_alpha(selection_opacity)});
  } else if (flags.has(ControlState::hover)) {
    draw_veil(context, row, row_hover_opacity);
  }
}

float MateriaControlLook::list_row_text_inset(const text::TextSystem& text,
                                              ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color MateriaControlLook::list_item_text_color(const Palette& palette,
                                                    ControlStateFlags flags,
                                                    ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return title_color(palette, disabled_opacity);
  }
  if (flags.has(ControlState::activated)) {
    return palette.get(ColorRole::list_selected_item_text);
  }
  return palette.get(ColorRole::list_item_text);
}

void MateriaControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                         const gfx::Color& /*base*/,
                                         bool expanded, ControlStateFlags flags,
                                         ListKind kind) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             list_item_text_color(context.palette, flags, kind),
             scaled(2 * arrow_half, context.text) / 2);
}

// --- Column lists ---

float MateriaControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void MateriaControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/) const {
  // the theme does not mark the title under the mouse
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::list_background)});
  }
}

void MateriaControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  draw_lines(context.canvas, rect,
             title_color(context.palette, divider_opacity),
             orientation == layout::Orientation::vertical ? Border::right
                                                          : Border::bottom);
}

void MateriaControlLook::draw_sort_indicator(DrawContext& context,
                                             gfx::Rect rect,
                                             const gfx::Color& /*base*/,
                                             bool ascending,
                                             bool primary) const {
  draw_arrow(
      context.canvas, rect,
      ascending ? ArrowDirection::up : ArrowDirection::down,
      title_color(context.palette, primary ? hint_opacity : disabled_opacity),
      scaled(2 * arrow_half, context.text) / 2);
}

bool MateriaControlLook::bold_sorted_column_title() const { return false; }

text::FontRole MateriaControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color MateriaControlLook::column_title_text_color(
    const Palette& palette) const {
  return title_color(palette, hint_opacity);
}

bool MateriaControlLook::column_row_dividers() const { return false; }

}  // namespace materialook::details
