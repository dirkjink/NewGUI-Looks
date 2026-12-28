// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libukuilook/private/ukui_colors.hpp>
#include <libukuilook/private/ukui_control_look.hpp>
#include <libukuilook/private/ukui_drawing.hpp>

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

// The look UKUI's menus and lists. All sizes and colors:
// docs/ukui-look.md.

namespace ukuilook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// The menu's outline could not be measured (docs/ukui-look.md, "Menus"): it
// has the radius of the desktop's settings, the line of a window, and the
// shadow of a window without the focus.
constexpr float menu_radius = 8;
constexpr float menu_item_height = 36;
// the selection begins this far from the menu's edge, the mark and the label
// after it
constexpr float selection_inset = 4;
constexpr float menu_mark_left = 12;
constexpr float menu_mark_size = 16;
constexpr float menu_label_left = 36;
constexpr float title_inset = 4;

// --- Lists ---
constexpr float list_text_inset = 8;
constexpr float title_height = 36;
constexpr float title_line_inset = 10;

void draw_selection(DrawContext& context, const gfx::Rect& rect,
                    const gfx::Color& color) {
  draw_face(context.canvas,
            {.rect = rect, .radii = gfx::Radii::uniform(corner_radius)}, color);
}

}  // namespace

// --- Menus ---

void UKUIControlLook::draw_menu_bar_background(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags /*borders*/) const {
  // a menu bar has the window's color; the line below it is
  // widgets::MenuBar's
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::panel_background)});
  }
}

void UKUIControlLook::draw_menu_background(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  const gfx::Color fill = palette.get(ColorRole::menu_background);
  const auto shape = [&rect](float by) {
    return gfx::RRect{.rect = rect.inset_by_copy(by, by),
                      .radii = gfx::Radii::uniform(menu_radius - by)};
  };
  draw_face(context.canvas, shape(0),
            over(palette.get(ColorRole::window_border), fill));
  draw_face(context.canvas, shape(line_width), fill);
  rect = rect.inset_by_copy(line_width, line_width);
}

void UKUIControlLook::draw_menu_item_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    // the rectangle begins inside the menu's line
    constexpr float inset = selection_inset - line_width;
    draw_selection(context, rect.inset_by_copy(inset, 0),
                   context.palette.get(ColorRole::menu_selected_background));
  }
}

void UKUIControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    const float inset =
        std::min(scaled(title_inset, context.text), rect.height() / 4);
    draw_selection(context, rect.inset_by_copy(0, inset),
                   accent_of(context.palette));
  }
}

gfx::Color UKUIControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return sign_on(palette, accent_of(palette), false);
}

float UKUIControlLook::menu_corner_radius() const { return menu_radius; }

Insets UKUIControlLook::menu_shadow_insets() const {
  // does not know the variant: room for the larger one of the two shadows
  const Shadow& light = inactive_shadow.light;
  const Shadow& dark = inactive_shadow.dark;
  const float side = std::ceil(std::max(light.reach(), dark.reach()));
  return {.left = side,
          .top = std::ceil(
              std::max(light.reach() - light.drop, dark.reach() - dark.drop)),
          .right = side,
          .bottom = std::ceil(
              std::max(light.reach() + light.drop, dark.reach() + dark.drop))};
}

void UKUIControlLook::draw_menu_shadow(DrawContext& context,
                                       gfx::Rect menu) const {
  draw_shadow(context.canvas,
              {.rect = menu, .radii = gfx::Radii::uniform(menu_radius)},
              inactive_shadow.for_palette(context.palette));
}

Insets UKUIControlLook::menu_item_margins(const text::TextSystem& text) const {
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

void UKUIControlLook::draw_menu_item_mark(DrawContext& context,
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

bool UKUIControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool UKUIControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> UKUIControlLook::list_background(
    const Palette& /*palette*/, ListKind /*kind*/) const {
  // every kind of list has the palette's
  return std::nullopt;
}

void UKUIControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags,
                                    ListKind /*kind*/) const {
  // from side to side
  if (!has_area(row)) {
    return;
  }
  const Palette& palette = context.palette;
  if (flags.has(ControlState::activated)) {
    draw_selection(context, row,
                   palette.get(ColorRole::list_selected_background));
  } else if (flags.has(ControlState::hover)) {
    draw_selection(context, row,
                   veiled(palette.get(ColorRole::list_background), palette,
                          veil_hover_row));
  }
}

float UKUIControlLook::list_row_text_inset(const text::TextSystem& text,
                                           ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color UKUIControlLook::list_item_text_color(const Palette& palette,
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

void UKUIControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                      const gfx::Color& /*base*/, bool expanded,
                                      ControlStateFlags flags,
                                      ListKind kind) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             list_item_text_color(context.palette, flags, kind),
             scaled(2 * arrow_half, context.text) / 2);
}

// --- Column lists ---

float UKUIControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void UKUIControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/) const {
  // the theme does not mark the title under the mouse
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::list_background)});
  }
}

void UKUIControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  // no line below the titles, short ones between them
  if (orientation == layout::Orientation::horizontal) {
    return;
  }
  if (rect.height() > 3 * title_line_inset) {
    rect = rect.inset_by_copy(0, title_line_inset);
  }
  draw_lines(context.canvas, rect, page_line.for_palette(context.palette),
             Border::right);
}

void UKUIControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                          const gfx::Color& /*base*/,
                                          bool ascending, bool primary) const {
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::up : ArrowDirection::down,
             primary ? context.palette.get(ColorRole::panel_text)
                     : disabled_text.for_palette(context.palette),
             scaled(2 * arrow_half, context.text) / 2);
}

bool UKUIControlLook::bold_sorted_column_title() const { return false; }

bool UKUIControlLook::column_row_dividers() const { return false; }

}  // namespace ukuilook::details
