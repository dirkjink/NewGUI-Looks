// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libelementarylook/private/elementary_colors.hpp>
#include <libelementarylook/private/elementary_control_look.hpp>
#include <libelementarylook/private/elementary_drawing.hpp>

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

// The elementary look's menus and lists. All sizes and colors:
// docs/elementary-look.md.

namespace elementarylook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr ShadowShade menu_shadow{
    .light = {.drop = 3, .blur = 7, .spread = -5, .opacity = 0.98F},
    .dark = {.drop = 3, .blur = 6, .spread = -3, .opacity = 0.78F}};
constexpr float menu_radius = 6;
constexpr float menu_item_height = 27;
// a mark's box begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 12;
constexpr float menu_mark_size = 15;
constexpr float menu_label_left = 33;
constexpr FaceShade menu_face{
    .first = {.light = hex(0xFBFBFB), .dark = hex(0x3F3F3F)},
    .from = {.light = hex(0xFAFAFA), .dark = hex(0x333333)},
    .to = {.light = hex(0xFAFAFA), .dark = hex(0x333333)}};

// --- Lists ---
constexpr float list_text_inset = 6;
constexpr float title_height = 24;
constexpr Shade title_text{.light = hex(0x5B5B5B), .dark = hex(0xDADADA)};
constexpr Shade title_line{.light = hex(0xCCCCCC), .dark = hex(0x292929)};

gfx::RRect rounded(const gfx::Rect& rect) {
  return {.rect = rect, .radii = gfx::Radii::uniform(menu_radius)};
}

}  // namespace

// --- Menus ---

void ElementaryControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // a menu bar has the window's color; the line below it is
  // widgets::MenuBar's
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::panel_background)});
  }
}

void ElementaryControlLook::draw_menu_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  draw_box(context.canvas, rounded(rect),
           menu_face.for_palette(context.palette),
           frame_shade.for_palette(context.palette));
  rect = rect.inset_by_copy(line_width, line_width);
}

void ElementaryControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated) && has_area(rect)) {
    context.canvas.fill_rect(
        rect,
        {.color = context.palette.get(ColorRole::menu_selected_background)});
  }
}

void ElementaryControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!flags.has(ControlState::activated) || !has_area(rect)) {
    return;
  }
  // the theme does not mark the title of an open menu; a menu's selection does
  context.canvas.fill_rect(
      rect,
      {.color = context.palette.get(ColorRole::menu_selected_background)});
}

float ElementaryControlLook::menu_corner_radius() const { return menu_radius; }

Insets ElementaryControlLook::menu_shadow_insets() const {
  // room for the larger of the two
  const Shadow& shadow = menu_shadow.dark;
  const float reach = shadow.reach();
  return {.left = reach,
          .top = std::max(0.0F, reach - shadow.drop),
          .right = reach,
          .bottom = reach + shadow.drop};
}

void ElementaryControlLook::draw_menu_shadow(DrawContext& context,
                                             gfx::Rect menu) const {
  draw_shadow(context.canvas, rounded(menu),
              menu_shadow.for_palette(context.palette));
}

Insets ElementaryControlLook::menu_item_margins(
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

void ElementaryControlLook::draw_menu_item_mark(DrawContext& context,
                                                const gfx::Rect& margin,
                                                const gfx::Color& color,
                                                ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // a check box with its box, as in the theme
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  gfx::Rect box = square_in({left, margin.y0, left + side, margin.y1}, side);
  draw_check_box(context, box, color,
                 ControlStateFlags(ControlState::activated) |
                     (flags & ControlStateFlags(ControlState::disabled)));
}

bool ElementaryControlLook::highlights_menu_field_label() const {
  return false;
}

// --- Lists ---

bool ElementaryControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> ElementaryControlLook::list_background(
    const Palette& /*palette*/, ListKind /*kind*/) const {
  // a sidebar is a list like any other
  return std::nullopt;
}

void ElementaryControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags,
                                          ListKind /*kind*/) const {
  // from side to side, with or without the focus; the theme does not mark the
  // row under the mouse
  if (has_area(row) && flags.has(ControlState::activated)) {
    context.canvas.fill_rect(
        row,
        {.color = context.palette.get(ColorRole::list_selected_background)});
  }
}

float ElementaryControlLook::list_row_text_inset(const text::TextSystem& text,
                                                 ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color ElementaryControlLook::list_item_text_color(
    const Palette& palette, ControlStateFlags flags, ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_text.for_palette(palette);
  }
  if (flags.has(ControlState::activated)) {
    return palette.get(ColorRole::list_selected_item_text);
  }
  return palette.get(ColorRole::list_item_text);
}

void ElementaryControlLook::draw_list_latch(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    bool expanded, ControlStateFlags /*flags*/, ListKind /*kind*/) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             context.palette.get(ColorRole::list_item_text),
             scaled(2 * arrow_half, context.text) / 2);
}

// --- Column lists ---

float ElementaryControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void ElementaryControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/) const {
  // the theme does not mark the title under the mouse
  if (has_area(rect)) {
    draw_face(context.canvas, {.rect = rect, .radii = {}},
              button_face.for_palette(context.palette));
  }
}

void ElementaryControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  draw_lines(context.canvas, rect, title_line.for_palette(context.palette),
             orientation == layout::Orientation::horizontal ? Border::bottom
                                                            : Border::right);
}

void ElementaryControlLook::draw_sort_indicator(DrawContext& context,
                                                gfx::Rect rect,
                                                const gfx::Color& /*base*/,
                                                bool ascending,
                                                bool primary) const {
  draw_arrow(
      context.canvas, rect,
      ascending ? ArrowDirection::up : ArrowDirection::down,
      (primary ? title_text : disabled_text).for_palette(context.palette),
      scaled(2 * arrow_half, context.text) / 2);
}

bool ElementaryControlLook::bold_sorted_column_title() const { return false; }

text::FontRole ElementaryControlLook::column_title_font_role() const {
  return text::FontRole::bold;
}

gfx::Color ElementaryControlLook::column_title_text_color(
    const Palette& palette) const {
  return title_text.for_palette(palette);
}

bool ElementaryControlLook::column_row_dividers() const { return false; }

}  // namespace elementarylook::details
