// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnextsteplook/private/nextstep_colors.hpp>
#include <libnextsteplook/private/nextstep_control_look.hpp>
#include <libnextsteplook/private/nextstep_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look NeXTSTEP's menus and lists. All sizes and colors:
// docs/nextstep-look.md.

namespace nextsteplook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_item_height = 21;
// a mark's box begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 2;
constexpr float menu_mark_size = 13;
constexpr float menu_label_left = 17;

// --- Lists ---
constexpr float list_text_inset = 4;
constexpr float list_arrow = 9;
constexpr float title_height = 20;

// A title or an item of a menu that is open or selected: white, with the edge
// that NeXTSTEP's items have, and the black line to the next one.
void draw_selected(DrawContext& context, const gfx::Rect& rect) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect item = rect;
  fill(canvas, rect, context.palette.get(ColorRole::menu_selected_background));
  draw_lines(canvas, item, black, Border::bottom);
  if (has_area(item)) {
    draw_edge(canvas, item, panel_shades(context.palette), Relief::raised);
  }
}

}  // namespace

// --- Menus ---

void NextstepControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // a line below it, and its edge inside
    fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
    draw_lines(context.canvas, rect, black, Border::bottom);
    draw_edge(context.canvas, rect, panel_shades(context.palette),
              Relief::raised);
  }
}

void NextstepControlLook::draw_menu_background(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // the line around the menu
    fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
    draw_lines(context.canvas, rect, black);
  }
}

void NextstepControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_selected(context, rect);
  }
}

void NextstepControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_selected(context, rect);
  }
}

float NextstepControlLook::menu_corner_radius() const { return 0; }

Insets NextstepControlLook::menu_shadow_insets() const { return {}; }

void NextstepControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                           gfx::Rect /*menu*/) const {
  // NeXTSTEP has none
}

Insets NextstepControlLook::menu_item_margins(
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

void NextstepControlLook::draw_menu_item_mark(DrawContext& context,
                                              const gfx::Rect& margin,
                                              const gfx::Color& color,
                                              ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  draw_check(context.canvas,
             box_in({left, margin.y0, left + side, margin.y1}, {side, side}),
             flags.has(ControlState::disabled) ? dark_gray : color);
}

bool NextstepControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool NextstepControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> NextstepControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void NextstepControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags,
                                        ListKind /*kind*/) const {
  // from side to side; NeXTSTEP does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float NextstepControlLook::list_row_text_inset(const text::TextSystem& text,
                                               ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color NextstepControlLook::list_item_text_color(const Palette& palette,
                                                     ControlStateFlags flags,
                                                     ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return dark_gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void NextstepControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                          const gfx::Color& /*base*/,
                                          bool expanded,
                                          ControlStateFlags flags,
                                          ListKind kind) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             list_item_text_color(context.palette, flags, kind),
             scaled(list_arrow, context.text));
}

// --- Column lists ---

float NextstepControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void NextstepControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  // dark, with a black line below
  if (has_area(rect)) {
    fill(context.canvas, rect,
         flags.has(ControlState::clicked) ? black : dark_gray);
    draw_lines(context.canvas, rect, black, Border::bottom);
  }
}

void NextstepControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (has_area(rect)) {
    draw_lines(context.canvas, rect, black,
               orientation == layout::Orientation::horizontal ? Border::bottom
                                                              : Border::right);
  }
}

void NextstepControlLook::draw_sort_indicator(DrawContext& context,
                                              gfx::Rect rect,
                                              const gfx::Color& /*base*/,
                                              bool ascending,
                                              bool primary) const {
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::up : ArrowDirection::down,
             primary ? white : light_gray, scaled(list_arrow, context.text));
}

bool NextstepControlLook::bold_sorted_column_title() const { return false; }

text::FontRole NextstepControlLook::column_title_font_role() const {
  return text::FontRole::bold;
}

gfx::Color NextstepControlLook::column_title_text_color(
    const Palette& /*palette*/) const {
  return white;
}

bool NextstepControlLook::column_row_dividers() const { return true; }

}  // namespace nextsteplook::details
