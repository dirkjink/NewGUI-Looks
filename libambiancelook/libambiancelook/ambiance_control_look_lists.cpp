// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libambiancelook/private/ambiance_colors.hpp>
#include <libambiancelook/private/ambiance_control_look.hpp>
#include <libambiancelook/private/ambiance_drawing.hpp>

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

// The look Ambiance's menus and lists. All sizes and colors:
// docs/ambiance-look.md.

namespace ambiancelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_item_height = 25;
// a mark's box begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 4;
constexpr float menu_label_left = 20;
constexpr gfx::Color menu_line = hex(0x2F2F2C);
constexpr gfx::Color menu_inner_line = hex(0x474640);
constexpr gfx::Color menu_disabled_text = hex(0x8E8B85);
constexpr Shadow menu_shadow{
    .drop = 5, .blur = 14, .spread = 1.5F, .opacity = 0.265F};
constexpr gfx::Color menu_bar_fill = hex(0x3E3D39);
constexpr gfx::Color menu_bar_text = hex(0xDFDBD2);
constexpr Face title_face{
    .first = hex(0x706C5F), .from = hex(0x53514A), .to = hex(0x43423D)};
constexpr gfx::Color title_line = hex(0x2E2E2C);

// The selected item of a menu
constexpr Tint selection_from{
    .own = hex(0xF9875A), .tone = {.lightness = 1.094F, .saturation = 1.094F}};
constexpr Tint selection_to{
    .own = hex(0xE66A37), .tone = {.lightness = 0.919F, .saturation = 0.915F}};
constexpr Tint selection_line{
    .own = hex(0xAD512C), .tone = {.lightness = 0.7F, .saturation = 0.699F}};

// --- Lists ---
constexpr float list_text_inset = 4;
constexpr float title_height = 30;
constexpr Face title_row{.first = hex(0xFFFFFF),
                         .from = hex(0xFFFFFF),
                         .to = hex(0xFBFBFB),
                         .last = hex(0xFFFFFF)};
constexpr gfx::Color column_line = hex(0xE5E3E1);
constexpr gfx::Color title_bottom = hex(0xDCD9D7);

bool is_sidebar(ListKind kind) {
  return kind == ListKind::sidebar_list || kind == ListKind::sidebar_outline;
}

}  // namespace

// --- Menus ---

void AmbianceControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    context.canvas.fill_rect(rect, {.color = menu_bar_fill});
  }
}

void AmbianceControlLook::draw_menu_background(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rect(rect,
                   {.color = context.palette.get(ColorRole::menu_background)});
  draw_lines(canvas, rect, menu_line, ngui::look::all_borders);
  gfx::Rect inside = rect;
  draw_lines(canvas, inside, menu_inner_line, ngui::look::all_borders);
}

void AmbianceControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    const gfx::Color accent = accent_of(context.palette);
    draw_box(context.canvas, {.rect = rect, .radii = {}},
             falling_face(selection_from.of(accent), selection_to.of(accent)),
             plain_line(selection_line.of(accent)));
  }
}

void AmbianceControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    const BorderFlags sides =
        BorderFlags(Border::left) | Border::top | Border::right;
    draw_box(context.canvas,
             {.rect = rect, .radii = radii_of(corner_radius, sides)},
             title_face, plain_line(title_line), sides);
  }
}

gfx::Color AmbianceControlLook::menu_bar_item_text_color(
    const Palette& /*palette*/) const {
  return menu_bar_text;
}

float AmbianceControlLook::menu_corner_radius() const { return 0; }

Insets AmbianceControlLook::menu_shadow_insets() const {
  const float reach = std::ceil(menu_shadow.reach());
  return {.left = reach,
          .top = std::max(0.0F, reach - menu_shadow.drop),
          .right = reach,
          .bottom = reach + menu_shadow.drop};
}

void AmbianceControlLook::draw_menu_shadow(DrawContext& context,
                                           gfx::Rect menu) const {
  draw_shadow(context.canvas, {.rect = menu, .radii = {}}, menu_shadow);
}

Insets AmbianceControlLook::menu_item_margins(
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

void AmbianceControlLook::draw_menu_item_mark(DrawContext& context,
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

bool AmbianceControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool AmbianceControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> AmbianceControlLook::list_background(
    const Palette& palette, ListKind kind) const {
  if (is_sidebar(kind)) {
    // the window's color
    return palette.get(ColorRole::panel_background);
  }
  return std::nullopt;
}

void AmbianceControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags,
                                        ListKind /*kind*/) const {
  if (!has_area(row)) {
    return;
  }
  // from side to side, with or without the focus; the mouse changes nothing
  if (flags.has(ControlState::activated)) {
    context.canvas.fill_rect(row, {.color = accent_of(context.palette)});
  }
}

float AmbianceControlLook::list_row_text_inset(const text::TextSystem& text,
                                               ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color AmbianceControlLook::list_item_text_color(const Palette& palette,
                                                     ControlStateFlags flags,
                                                     ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_text;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void AmbianceControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                          const gfx::Color& /*base*/,
                                          bool expanded,
                                          ControlStateFlags flags,
                                          ListKind kind) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             list_item_text_color(context.palette, flags, kind),
             scaled(2 * arrow_half, context.text) / 2);
}

// --- Column lists ---

float AmbianceControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void AmbianceControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/) const {
  // the theme does not mark the title under the mouse
  if (has_area(rect)) {
    draw_face(context.canvas, {.rect = rect, .radii = {}}, title_row);
  }
}

void AmbianceControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  const bool bottom = orientation == layout::Orientation::horizontal;
  draw_lines(context.canvas, rect, bottom ? title_bottom : column_line,
             bottom ? Border::bottom : Border::right);
}

void AmbianceControlLook::draw_sort_indicator(DrawContext& context,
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

bool AmbianceControlLook::bold_sorted_column_title() const { return false; }

text::FontRole AmbianceControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color AmbianceControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

bool AmbianceControlLook::column_row_dividers() const { return false; }

}  // namespace ambiancelook::details
