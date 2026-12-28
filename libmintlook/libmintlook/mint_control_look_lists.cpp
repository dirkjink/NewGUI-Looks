// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmintlook/private/mint_colors.hpp>
#include <libmintlook/private/mint_control_look.hpp>
#include <libmintlook/private/mint_drawing.hpp>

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

// The Mint look's menus and lists. All sizes and colors:
// docs/mint-look.md.

namespace mintlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr Shadow menu_shadow{
    .drop = 1, .blur = 6, .spread = 0, .opacity = 0.16F};
constexpr float menu_radius = 2;
constexpr float menu_item_height = 29;
// the square of a mark begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 7;
constexpr float menu_mark_size = 16;
constexpr float menu_label_left = 30;
constexpr Shade menu_bar_fill{.light = hex(0xE8E8E8), .dark = hex(0x2B2B2B)};
constexpr Shade menu_bar_open{.light = hex(0xD1D1D1), .dark = hex(0x404040)};

// --- Lists ---
constexpr float list_text_inset = 6;
constexpr Shade row_hover{.light = hex(0xF8F8F8), .dark = hex(0x494949)};
constexpr Shade sidebar_fill{.light = hex(0xFAFAFA), .dark = hex(0x3D3D3D)};
constexpr float title_height = 29;
constexpr Shade title_fill{.light = hex(0xF2F2F2), .dark = hex(0x353535)};
constexpr Shade title_text{.light = hex(0x515151), .dark = hex(0xC0C0C0)};

bool is_sidebar(ListKind kind) {
  return kind == ListKind::sidebar_list || kind == ListKind::sidebar_outline;
}

gfx::RRect rounded(const gfx::Rect& rect) {
  return {.rect = rect, .radii = gfx::Radii::uniform(menu_radius)};
}

}  // namespace

// --- Menus ---

void MintControlLook::draw_menu_bar_background(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags /*borders*/) const {
  // a menu bar has the title bar's color; the line below it is
  // widgets::MenuBar's
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = menu_bar_fill.for_palette(context.palette)});
  }
}

void MintControlLook::draw_menu_background(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  draw_box(context.canvas, rounded(rect),
           context.palette.get(ColorRole::menu_background),
           border_shade.for_palette(context.palette));
  rect = rect.inset_by_copy(line_width, line_width);
}

void MintControlLook::draw_menu_item_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated) && has_area(rect)) {
    context.canvas.fill_rect(
        rect,
        {.color = context.palette.get(ColorRole::menu_selected_background)});
  }
}

void MintControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!flags.has(ControlState::activated) || !has_area(rect)) {
    return;
  }
  context.canvas.fill_rect(
      rect, {.color = menu_bar_open.for_palette(context.palette)});
}

float MintControlLook::menu_corner_radius() const { return menu_radius; }

Insets MintControlLook::menu_shadow_insets() const {
  const float reach = menu_shadow.reach();
  return {.left = reach,
          .top = std::max(0.0F, reach - menu_shadow.drop),
          .right = reach,
          .bottom = reach + menu_shadow.drop};
}

void MintControlLook::draw_menu_shadow(DrawContext& context,
                                       gfx::Rect menu) const {
  draw_shadow(context.canvas, rounded(menu), menu_shadow);
}

Insets MintControlLook::menu_item_margins(const text::TextSystem& text) const {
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

void MintControlLook::draw_menu_item_mark(DrawContext& context,
                                          const gfx::Rect& margin,
                                          const gfx::Color& color,
                                          ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // a check box, as in the theme
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  gfx::Rect box = square_in({left, margin.y0, left + side, margin.y1}, side);
  draw_check_box(context, box, color,
                 ControlStateFlags(ControlState::activated) |
                     (flags & ControlStateFlags(ControlState::disabled)));
}

bool MintControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool MintControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> MintControlLook::list_background(
    const Palette& palette, ListKind kind) const {
  if (is_sidebar(kind)) {
    return sidebar_fill.for_palette(palette);
  }
  return std::nullopt;
}

void MintControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags,
                                    ListKind /*kind*/) const {
  if (!has_area(row)) {
    return;
  }
  // from side to side; the theme keeps the selection's color without the focus
  if (flags.has(ControlState::activated)) {
    context.canvas.fill_rect(row, {.color = accent_of(context.palette)});
  } else if (flags.has(ControlState::hover)) {
    context.canvas.fill_rect(row,
                             {.color = row_hover.for_palette(context.palette)});
  }
}

float MintControlLook::list_row_text_inset(const text::TextSystem& text,
                                           ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color MintControlLook::list_item_text_color(const Palette& palette,
                                                 ControlStateFlags flags,
                                                 ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_text.for_palette(palette);
  }
  if (flags.has(ControlState::activated)) {
    return palette.get(ColorRole::list_selected_item_text);
  }
  return palette.get(ColorRole::list_item_text);
}

void MintControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                      const gfx::Color& /*base*/, bool expanded,
                                      ControlStateFlags /*flags*/,
                                      ListKind /*kind*/) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             arrow_shade.for_palette(context.palette),
             scaled(2 * arrow_half, context.text) / 2);
}

// --- Column lists ---

float MintControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void MintControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/) const {
  // the theme does not mark the title under the mouse
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = title_fill.for_palette(context.palette)});
  }
}

void MintControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  draw_lines(context.canvas, rect,
             context.palette.get(ColorRole::control_border),
             orientation == layout::Orientation::horizontal ? Border::bottom
                                                            : Border::right);
}

void MintControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                          const gfx::Color& /*base*/,
                                          bool ascending, bool primary) const {
  draw_arrow(
      context.canvas, rect,
      ascending ? ArrowDirection::up : ArrowDirection::down,
      (primary ? arrow_shade : disabled_text).for_palette(context.palette),
      scaled(2 * arrow_half, context.text) / 2);
}

bool MintControlLook::bold_sorted_column_title() const { return false; }

text::FontRole MintControlLook::column_title_font_role() const {
  return text::FontRole::bold;
}

gfx::Color MintControlLook::column_title_text_color(
    const Palette& palette) const {
  return title_text.for_palette(palette);
}

bool MintControlLook::column_row_dividers() const { return false; }

}  // namespace mintlook::details
