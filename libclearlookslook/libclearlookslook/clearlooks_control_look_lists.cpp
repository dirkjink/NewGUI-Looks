// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libclearlookslook/private/clearlooks_colors.hpp>
#include <libclearlookslook/private/clearlooks_control_look.hpp>
#include <libclearlookslook/private/clearlooks_drawing.hpp>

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

// The look Clearlooks's menus and lists. All sizes and colors:
// docs/clearlooks-look.md.

namespace clearlookslook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_item_height = 29;
// a mark's box begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 5;
constexpr float menu_label_left = 21;
constexpr gfx::Color menu_line = hex(0xADAAA7);
constexpr gfx::Color menu_disabled_text = hex(0x999999);
// the theme has a plain band around its menus instead of a shadow
constexpr float menu_band = 2;
constexpr gfx::Color menu_band_color = hex(0xBEBBB8);
constexpr Face menu_bar_face = falling_face(hex(0xEBEAE9), hex(0xE4E3E1));

// --- Lists ---
constexpr float list_text_inset = 4;
constexpr Tint row_hover_from{
    .own = hex(0xE1ECFA), .tone = {.lightness = 1.353F, .saturation = 1.368F}};
constexpr Tint row_hover_to{
    .own = hex(0xCFE0F6), .tone = {.lightness = 1.291F, .saturation = 1.311F}};
constexpr float title_height = 24;
constexpr Face title_row{
    .first = hex(0xFFFFFF),
    .from = hex(0xF8F7F7),
    .to = hex(0xE4E3E2),
    .step = Step{.above = hex(0xF2F1F0), .below = hex(0xEDECEB)}};
constexpr gfx::Color column_line = hex(0xC4C2BF);
constexpr gfx::Color title_bottom = hex(0xA9A5A2);

bool is_sidebar(ListKind kind) {
  return kind == ListKind::sidebar_list || kind == ListKind::sidebar_outline;
}

}  // namespace

// --- Menus ---

void ClearlooksControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    draw_face(context.canvas, {.rect = rect, .radii = {}}, menu_bar_face);
  }
}

void ClearlooksControlLook::draw_menu_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rect(rect,
                   {.color = context.palette.get(ColorRole::menu_background)});
  draw_lines(canvas, rect, menu_line, ngui::look::all_borders);
}

void ClearlooksControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    const gfx::Color accent = accent_of(context.palette);
    draw_box(context.canvas, {.rect = rect, .radii = {}},
             selection_face(accent), plain_line(selection_line.of(accent)));
  }
}

void ClearlooksControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    // like a selected item
    const gfx::Color accent = accent_of(context.palette);
    draw_box(context.canvas, {.rect = rect, .radii = {}},
             selection_face(accent), plain_line(selection_line.of(accent)));
  }
}

float ClearlooksControlLook::menu_corner_radius() const { return 0; }

Insets ClearlooksControlLook::menu_shadow_insets() const {
  return {.left = menu_band,
          .top = menu_band,
          .right = menu_band,
          .bottom = menu_band};
}

void ClearlooksControlLook::draw_menu_shadow(DrawContext& context,
                                             gfx::Rect menu) const {
  if (has_area(menu)) {
    context.canvas.fill_ring(
        {.rect = menu.inset_by_copy(-menu_band, -menu_band), .radii = {}},
        {.rect = menu, .radii = {}}, {.color = menu_band_color});
  }
}

Insets ClearlooksControlLook::menu_item_margins(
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

void ClearlooksControlLook::draw_menu_item_mark(DrawContext& context,
                                                const gfx::Rect& margin,
                                                const gfx::Color& color,
                                                ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(mark_size, context.text);
  draw_sign(context.canvas,
            square_in({left, margin.y0, left + side, margin.y1}, side),
            Sign::check,
            flags.has(ControlState::disabled) ? menu_disabled_text : color);
}

bool ClearlooksControlLook::highlights_menu_field_label() const {
  return false;
}

// --- Lists ---

bool ClearlooksControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> ClearlooksControlLook::list_background(
    const Palette& palette, ListKind kind) const {
  if (is_sidebar(kind)) {
    // the window's color
    return palette.get(ColorRole::panel_background);
  }
  return std::nullopt;
}

void ClearlooksControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags,
                                          ListKind kind) const {
  if (!has_area(row)) {
    return;
  }
  // from side to side, with or without the focus
  const gfx::Color accent = accent_of(context.palette);
  const gfx::RRect shape{.rect = row, .radii = {}};
  if (flags.has(ControlState::activated)) {
    draw_face(context.canvas, shape, selection_face(accent));
    return;
  }
  // the theme marks the row under the mouse in plain lists, not in trees
  const bool plain = kind == ListKind::list || kind == ListKind::sidebar_list;
  if (plain && flags.has(ControlState::hover) &&
      !flags.has(ControlState::disabled)) {
    draw_face(context.canvas, shape,
              falling_face(row_hover_from.of(accent), row_hover_to.of(accent)));
  }
}

float ClearlooksControlLook::list_row_text_inset(const text::TextSystem& text,
                                                 ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color ClearlooksControlLook::list_item_text_color(
    const Palette& palette, ControlStateFlags flags, ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_text;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void ClearlooksControlLook::draw_list_latch(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    bool expanded, ControlStateFlags flags, ListKind kind) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             list_item_text_color(context.palette, flags, kind),
             scaled(2 * arrow_half, context.text) / 2);
}

// --- Column lists ---

float ClearlooksControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void ClearlooksControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/) const {
  // the theme does not mark the title under the mouse
  if (has_area(rect)) {
    draw_face(context.canvas, {.rect = rect, .radii = {}}, title_row);
  }
}

void ClearlooksControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  const bool bottom = orientation == layout::Orientation::horizontal;
  draw_lines(context.canvas, rect, bottom ? title_bottom : column_line,
             bottom ? Border::bottom : Border::right);
}

void ClearlooksControlLook::draw_sort_indicator(DrawContext& context,
                                                gfx::Rect rect,
                                                const gfx::Color& /*base*/,
                                                bool ascending,
                                                bool primary) const {
  draw_arrow(
      context.canvas, rect,
      ascending ? ArrowDirection::up : ArrowDirection::down,
      primary ? context.palette.get(ColorRole::list_item_text) : disabled_text,
      scaled(2 * arrow_half, context.text) / 2);
}

bool ClearlooksControlLook::bold_sorted_column_title() const { return false; }

text::FontRole ClearlooksControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color ClearlooksControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

bool ClearlooksControlLook::column_row_dividers() const { return false; }

}  // namespace clearlookslook::details
