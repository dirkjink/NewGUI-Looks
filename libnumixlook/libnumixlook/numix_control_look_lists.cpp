// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnumixlook/private/numix_colors.hpp>
#include <libnumixlook/private/numix_control_look.hpp>
#include <libnumixlook/private/numix_drawing.hpp>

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

// The look Numix's menus and lists. All sizes and colors:
// docs/numix-look.md.

namespace numixlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr Shadow menu_shadow{
    .drop = 1, .blur = 3, .spread = 0, .opacity = 0.2F};
// the line around a menu, outside it
constexpr Shade menu_outline{.light = hex(0x000000, 0.13F),
                             .dark = hex(0x000000, 0.6F)};
constexpr float menu_item_height = 27;
// a mark's box begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 2;
constexpr float menu_label_left = 26;
constexpr gfx::Color open_title = hex(0x686868);

// --- Lists ---
constexpr float list_text_inset = 5;
constexpr float title_height = 26;
constexpr Shade title_text{.light = hex(0xAAAAAA), .dark = hex(0x888888)};
constexpr Shade title_line{.light = hex(0xDEDEDE), .dark = hex(0x444444)};

void draw_selection(DrawContext& context, const gfx::Rect& rect) {
  if (has_area(rect)) {
    context.canvas.fill_rect(rect, {.color = accent_of(context.palette)});
  }
}

}  // namespace

// --- Menus ---

void NumixControlLook::draw_menu_bar_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags /*flags*/,
                                                BorderFlags /*borders*/) const {
  // the line below it is widgets::MenuBar's
  if (has_area(rect)) {
    context.canvas.fill_rect(rect, {.color = menu_fill});
  }
}

void NumixControlLook::draw_menu_background(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // without a border: its line lies outside it (draw_menu_shadow())
  context.canvas.fill_rect(
      rect, {.color = context.palette.get(ColorRole::menu_background)});
}

void NumixControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_selection(context, rect);
  }
}

void NumixControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated) && has_area(rect)) {
    context.canvas.fill_rect(rect, {.color = open_title});
  }
}

float NumixControlLook::menu_corner_radius() const { return 0; }

Insets NumixControlLook::menu_shadow_insets() const {
  const float reach = menu_shadow.reach();
  return {.left = reach,
          .top = std::max(0.0F, reach - menu_shadow.drop),
          .right = reach,
          .bottom = reach + menu_shadow.drop};
}

void NumixControlLook::draw_menu_shadow(DrawContext& context,
                                        gfx::Rect menu) const {
  if (!has_area(menu)) {
    return;
  }
  draw_shadow(context.canvas, {.rect = menu, .radii = {}}, menu_shadow);
  gfx::Rect outline = menu.inset_by_copy(-line_width, -line_width);
  draw_lines(context.canvas, outline, menu_outline.for_palette(context.palette),
             ngui::look::all_borders);
}

Insets NumixControlLook::menu_item_margins(const text::TextSystem& text) const {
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

void NumixControlLook::draw_menu_item_mark(DrawContext& context,
                                           const gfx::Rect& margin,
                                           const gfx::Color& /*color*/,
                                           ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // only the sign, in the accent, but on a selected item in its text's color
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(mark_size, context.text);
  const gfx::Color accent = accent_of(context.palette);
  gfx::Color color = legible_on(accent, menu_fill);
  if (flags.has(ControlState::disabled)) {
    color = disabled_text.for_palette(context.palette);
  } else if (flags.has(ControlState::activated)) {
    color = text_on(accent);
  }
  draw_sign(context.canvas,
            square_in({left, margin.y0, left + side, margin.y1}, side),
            Sign::check, color);
}

bool NumixControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool NumixControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> NumixControlLook::list_background(
    const Palette& /*palette*/, ListKind /*kind*/) const {
  // a sidebar has the color of every list
  return std::nullopt;
}

void NumixControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags,
                                     ListKind /*kind*/) const {
  // from side to side, with or without the focus; the theme does not mark the
  // row under the mouse
  if (flags.has(ControlState::activated)) {
    draw_selection(context, row);
  }
}

float NumixControlLook::list_row_text_inset(const text::TextSystem& text,
                                            ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color NumixControlLook::list_item_text_color(const Palette& palette,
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

void NumixControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                       const gfx::Color& /*base*/,
                                       bool expanded, ControlStateFlags flags,
                                       ListKind kind) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             list_item_text_color(context.palette, flags, kind),
             scaled(2 * arrow_half, context.text) / 2);
}

// --- Column lists ---

float NumixControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void NumixControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/) const {
  // the theme does not mark the title under the mouse
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::list_background)});
  }
}

void NumixControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  draw_lines(context.canvas, rect, title_line.for_palette(context.palette),
             orientation == layout::Orientation::vertical ? Border::right
                                                          : Border::bottom);
}

void NumixControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                           const gfx::Color& /*base*/,
                                           bool ascending, bool primary) const {
  draw_arrow(
      context.canvas, rect,
      ascending ? ArrowDirection::up : ArrowDirection::down,
      (primary ? title_text : disabled_text).for_palette(context.palette),
      scaled(2 * arrow_half, context.text) / 2);
}

bool NumixControlLook::bold_sorted_column_title() const { return false; }

text::FontRole NumixControlLook::column_title_font_role() const {
  return text::FontRole::bold;
}

gfx::Color NumixControlLook::column_title_text_color(
    const Palette& palette) const {
  return title_text.for_palette(palette);
}

bool NumixControlLook::column_row_dividers() const { return false; }

}  // namespace numixlook::details
