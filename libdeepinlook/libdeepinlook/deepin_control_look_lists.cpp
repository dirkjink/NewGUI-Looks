// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libdeepinlook/private/deepin_colors.hpp>
#include <libdeepinlook/private/deepin_control_look.hpp>
#include <libdeepinlook/private/deepin_drawing.hpp>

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

// The look Deepin's menus and lists. All sizes and colors:
// docs/deepin-look.md.

namespace deepinlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// The menu's outline could not be measured (docs/deepin-look.md, "Menus"): it
// has the shape of its items, the theme's line for frames, and the shadow of a
// window without the focus.
constexpr Shade menu_line{.light = hex(0x000000, 0.047F),
                          .dark = hex(0xFFFFFF, 0.098F)};
constexpr float menu_item_height = 27;
// the selection begins this far from the menu's edge, the mark and the label
// after it
constexpr float selection_inset = 6;
constexpr float menu_mark_left = 9;
constexpr float menu_mark_size = 12;
constexpr float menu_label_left = 32;
// an open title of a menu bar, 22 of the bar's 34 pixels high
constexpr Tone title_tone{.light = -0.1F, .dark = -0.1F};
constexpr float title_inset = 6;

// --- Lists ---
constexpr float list_text_inset = 8;
constexpr float title_height = 28;
constexpr Shade title_fill{.light = hex(0xFFFFFF), .dark = hex(0x202020)};
constexpr Shade title_line{.light = hex(0xE5E5E5), .dark = hex(0x333333)};
constexpr float title_line_inset = 6;

void draw_selection(DrawContext& context, const gfx::Rect& rect,
                    const gfx::Color& color) {
  draw_face(context.canvas,
            {.rect = rect, .radii = gfx::Radii::uniform(corner_radius)},
            plain_face(color));
}

}  // namespace

// --- Menus ---

void DeepinControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // a menu bar has the window's color; the line below it is
  // widgets::MenuBar's
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::panel_background)});
  }
}

void DeepinControlLook::draw_menu_background(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags /*flags*/,
                                             BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  draw_box(context.canvas,
           {.rect = rect, .radii = gfx::Radii::uniform(corner_radius)},
           plain_face(context.palette.get(ColorRole::menu_background)),
           menu_line.for_palette(context.palette));
  rect = rect.inset_by_copy(line_width, line_width);
}

void DeepinControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    // the rectangle begins inside the menu's line
    constexpr float inset = selection_inset - line_width;
    draw_selection(context, rect.inset_by_copy(inset, 0),
                   accent_of(context.palette));
  }
}

void DeepinControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    const float inset =
        std::min(scaled(title_inset, context.text), rect.height() / 4);
    draw_selection(context, rect.inset_by_copy(0, inset),
                   title_tone.of(accent_of(context.palette), context.palette));
  }
}

float DeepinControlLook::menu_corner_radius() const { return corner_radius; }

Insets DeepinControlLook::menu_shadow_insets() const {
  const float reach = std::ceil(inactive_shadow.reach());
  const float more = inactive_shadow.drop - inactive_shadow.inset;
  const float less = inactive_shadow.drop + inactive_shadow.inset;
  return {.left = reach,
          .top = std::max(0.0F, reach - less),
          .right = reach,
          .bottom = reach + more};
}

void DeepinControlLook::draw_menu_shadow(DrawContext& context,
                                         gfx::Rect menu) const {
  draw_shadow(context.canvas,
              {.rect = menu, .radii = gfx::Radii::uniform(corner_radius)},
              inactive_shadow);
}

Insets DeepinControlLook::menu_item_margins(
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

void DeepinControlLook::draw_menu_item_mark(DrawContext& context,
                                            const gfx::Rect& margin,
                                            const gfx::Color& color,
                                            ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // a check mark alone, in the text's color
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  draw_check(context.canvas,
             square_in({left, margin.y0, left + side, margin.y1}, side),
             flags.has(ControlState::disabled)
                 ? disabled_text.for_palette(context.palette)
                 : color);
}

bool DeepinControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool DeepinControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> DeepinControlLook::list_background(
    const Palette& /*palette*/, ListKind /*kind*/) const {
  // every kind of list has the palette's
  return std::nullopt;
}

void DeepinControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags,
                                      ListKind /*kind*/) const {
  // from side to side; the theme does not mark the row under the mouse
  if (has_area(row) && flags.has(ControlState::activated)) {
    draw_selection(context, row,
                   context.palette.get(ColorRole::list_selected_background));
  }
}

float DeepinControlLook::list_row_text_inset(const text::TextSystem& text,
                                             ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color DeepinControlLook::list_item_text_color(const Palette& palette,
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

void DeepinControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& /*base*/,
                                        bool expanded, ControlStateFlags flags,
                                        ListKind kind) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             list_item_text_color(context.palette, flags, kind),
             scaled(2 * arrow_half, context.text) / 2);
}

// --- Column lists ---

float DeepinControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void DeepinControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/) const {
  // the theme does not mark the title under the mouse
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = title_fill.for_palette(context.palette)});
  }
}

void DeepinControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  const bool below = orientation == layout::Orientation::horizontal;
  if (!below && rect.height() > 3 * title_line_inset) {
    // short lines between the titles
    rect = rect.inset_by_copy(0, title_line_inset);
  }
  draw_lines(context.canvas, rect, title_line.for_palette(context.palette),
             below ? Border::bottom : Border::right);
}

void DeepinControlLook::draw_sort_indicator(DrawContext& context,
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

bool DeepinControlLook::bold_sorted_column_title() const { return false; }

bool DeepinControlLook::column_row_dividers() const { return false; }

}  // namespace deepinlook::details
