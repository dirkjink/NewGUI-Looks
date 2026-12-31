// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmentalook/private/menta_colors.hpp>
#include <libmentalook/private/menta_control_look.hpp>
#include <libmentalook/private/menta_drawing.hpp>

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

// The look Menta's menus and lists. All sizes and colors:
// docs/menta-look.md.

namespace mentalook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_item_height = 31;
// a mark begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 5;
constexpr float menu_label_left = 24;
constexpr Face menu_bar_face = falling_face(hex(0xD4D4D4), hex(0xCCCCCC));
constexpr Face title_face = falling_face(hex(0xD3D3D3), hex(0xAEAEAE));

// The selected item of a menu and the selected row of a plain list: from the
// accent to this
constexpr Tint selection_to{
    .own = hex(0x92B76D), .tone = {.lightness = 0.851F, .saturation = 0.846F}};

// --- Lists ---
constexpr Tint row_hover{.own = hex(0xE0F0CF),
                         .tone = {.lightness = 1.303F, .saturation = 1.306F}};
constexpr gfx::Color sidebar_fill = hex(0xDADADA);
constexpr Face title_row{
    .first = hex(0xE3E3E3), .from = hex(0xF9F9F9), .to = hex(0xEAEAEA)};
constexpr gfx::Color title_line = hex(0xD4D4D4);

bool is_sidebar(ListKind kind) {
  return kind == ListKind::sidebar_list || kind == ListKind::sidebar_outline;
}

void draw_selection(DrawContext& context, const gfx::Rect& rect) {
  const gfx::Color accent = accent_of(context.palette);
  draw_face(context.canvas, {.rect = rect, .radii = {}},
            falling_face(accent, selection_to.of(accent)));
}

}  // namespace

// --- Menus ---

void MentaControlLook::draw_menu_bar_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags /*flags*/,
                                                BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    draw_face(context.canvas, {.rect = rect, .radii = {}}, menu_bar_face);
  }
}

void MentaControlLook::draw_menu_background(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Color fill = context.palette.get(ColorRole::menu_background);
  draw_box(context.canvas, {.rect = rect, .radii = {}}, plain_face(fill),
           plain_line(page_line));
  rect = rect.inset_by_copy(line_width, line_width);
}

void MentaControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_selection(context, rect);
  }
}

void MentaControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_face(context.canvas, {.rect = rect, .radii = {}}, title_face);
  }
}

gfx::Color MentaControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

void MentaControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                        gfx::Rect /*menu*/) const {}

Insets MentaControlLook::menu_item_margins(const text::TextSystem& text) const {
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
          .right = flat_look().menu_item_margins(text).right,
          .bottom = room - top};
}

void MentaControlLook::draw_menu_item_mark(DrawContext& context,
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
            flags.has(ControlState::disabled) ? disabled_text : color);
}

// --- Lists ---

std::optional<gfx::Color> MentaControlLook::list_background(
    const Palette& /*palette*/, ListKind kind) const {
  if (is_sidebar(kind)) {
    return sidebar_fill;
  }
  return std::nullopt;
}

void MentaControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags,
                                     ListKind kind) const {
  if (!has_area(row)) {
    return;
  }
  // from side to side, with or without the focus
  const gfx::Color accent = accent_of(context.palette);
  if (flags.has(ControlState::activated)) {
    // only a plain list has the gradient of a menu
    if (kind == ListKind::list) {
      draw_selection(context, row);
    } else {
      context.canvas.fill_rect(row, {.color = accent});
    }
  } else if (flags.has(ControlState::hover)) {
    context.canvas.fill_rect(row, {.color = row_hover.of(accent)});
  }
}

gfx::Color MentaControlLook::list_item_text_color(const Palette& palette,
                                                  ControlStateFlags flags,
                                                  ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_text;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void MentaControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                       const gfx::Color& /*base*/,
                                       bool expanded, ControlStateFlags flags,
                                       ListKind kind) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             list_item_text_color(context.palette, flags, kind),
             scaled(2 * arrow_half, context.text) / 2);
}

// --- Column lists ---

void MentaControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/) const {
  // the theme does not mark the title under the mouse
  if (has_area(rect)) {
    draw_face(context.canvas, {.rect = rect, .radii = {}}, title_row);
  }
}

void MentaControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  draw_lines(context.canvas, rect, title_line,
             orientation == layout::Orientation::horizontal ? Border::bottom
                                                            : Border::right);
}

void MentaControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                           const gfx::Color& /*base*/,
                                           bool ascending, bool primary) const {
  draw_arrow(
      context.canvas, rect,
      ascending ? ArrowDirection::up : ArrowDirection::down,
      primary ? context.palette.get(ColorRole::list_item_text) : disabled_text,
      scaled(2 * arrow_half, context.text) / 2);
}

gfx::Color MentaControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::list_item_text);
}

}  // namespace mentalook::details
