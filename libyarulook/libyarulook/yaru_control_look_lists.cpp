// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libyarulook/private/yaru_colors.hpp>
#include <libyarulook/private/yaru_control_look.hpp>
#include <libyarulook/private/yaru_drawing.hpp>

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

// The Yaru look's menus and lists. All sizes and colors:
// docs/yaru-measurements.md.

namespace yarulook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_radius = 12;
constexpr float menu_bar_line = 3;  // under the open title
constexpr Shade menu_edge{.light = hex(0x000000, 0.23F),
                          .dark = hex(0x000000, 0.75F)};
constexpr Shadow menu_shadow{
    .drop = 1, .blur = 2, .spread = 0, .opacity = 0.3F};
constexpr float menu_item_height = 30;
constexpr float menu_item_inset = 6;
constexpr float menu_item_radius = 6;
// the check mark begins the item's padding in, the label after the mark
constexpr float menu_mark_left = 8;
constexpr float menu_label_left = 28;

// --- Lists ---
constexpr float list_text_inset = 10;
constexpr float sidebar_text_inset = 14;
constexpr float sidebar_row_radius = 6;
constexpr Shade sidebar_selection{.light = hex(0xEBEBEB),
                                  .dark = hex(0x3C3C3C)};
constexpr float row_hover_opacity = 0.05F;
constexpr Shade title_line{.light = hex(0xD6D6D6), .dark = hex(0x515151)};
constexpr Shade title_pressed{.light = hex(0xEBEBEB), .dark = hex(0x1B1B1B)};
constexpr float title_height = 27;
constexpr Shade latch_shade{.light = hex(0x4D4D4D), .dark = hex(0xBEBEBE)};
constexpr float secondary_sort_opacity = 0.5F;

bool is_sidebar(ListKind kind) {
  return kind == ListKind::sidebar_list || kind == ListKind::sidebar_outline;
}

}  // namespace

// --- Menus ---

void YaruControlLook::draw_menu_bar_background(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags /*borders*/) const {
  // a menu bar has the window's color, not that of the menus it opens
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::panel_background)});
  }
}

void YaruControlLook::draw_menu_background(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags /*borders*/) const {
  const gfx::Rect inner = rect.inset_by_copy(line_width, line_width);
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  const gfx::RRect outer{.rect = rect,
                         .radii = gfx::Radii::uniform(menu_radius)};
  context.canvas.fill_rrect(outer,
                            {.color = palette.get(ColorRole::menu_background)});
  if (has_area(inner)) {
    context.canvas.fill_ring(
        outer,
        {.rect = inner, .radii = gfx::Radii::uniform(menu_radius - line_width)},
        {.color = menu_edge.for_palette(palette)});
  }
  rect = inner;
}

void YaruControlLook::draw_menu_item_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags /*borders*/) const {
  if (!flags.has(ControlState::activated)) {
    return;
  }
  // in from the menu's sides, and clear of its edge at the first and last item
  const gfx::Rect row = rect.inset_by_copy(menu_item_inset, 2 * line_width);
  if (!has_area(row)) {
    return;
  }
  context.canvas.fill_rrect(
      {.rect = row, .radii = gfx::Radii::uniform(menu_item_radius)},
      {.color = context.palette.get(ColorRole::menu_selected_background)});
}

void YaruControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!flags.has(ControlState::activated) || !has_area(rect)) {
    return;
  }
  // a line under the title, whose background stays the bar's
  gfx::Rect line = rect;
  line.y0 = std::max(rect.y0, rect.y1 - menu_bar_line);
  context.canvas.fill_rect(line, {.color = accent_of(context.palette)});
}

gfx::Color YaruControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::link_text);
}

float YaruControlLook::menu_corner_radius() const { return menu_radius; }

Insets YaruControlLook::menu_shadow_insets() const {
  const float reach = menu_shadow.reach();
  return {.left = reach,
          .top = std::max(0.0F, reach - menu_shadow.drop),
          .right = reach,
          .bottom = reach + menu_shadow.drop};
}

void YaruControlLook::draw_menu_shadow(DrawContext& context,
                                       gfx::Rect menu) const {
  draw_shadow(context.canvas,
              {.rect = menu, .radii = gfx::Radii::uniform(menu_radius)},
              menu_shadow);
}

Insets YaruControlLook::menu_item_margins(const text::TextSystem& text) const {
  // the item is its font's line and the margins, and a pixel to the next item
  const text::FontHeight height = text.height(text::FontRole::plain);
  const float line = std::ceil(height.ascent + height.descent + height.leading);
  const float room =
      std::max(0.0F, scaled(menu_item_height, text) - line_width - line);
  const float top = std::floor(room / 2);
  return {.left = scaled(menu_label_left, text),
          .top = top,
          .right = base_->menu_item_margins(text).right,
          .bottom = room - top};
}

void YaruControlLook::draw_menu_item_mark(DrawContext& context,
                                          const gfx::Rect& margin,
                                          const gfx::Color& color,
                                          ControlStateFlags /*flags*/) const {
  if (!has_area(margin)) {
    return;
  }
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(icon_size, context.text);
  draw_check_mark(context.canvas,
                  square_in({left, margin.y0, left + side, margin.y1}, side),
                  color);
}

bool YaruControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool YaruControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> YaruControlLook::list_background(
    const Palette& palette, ListKind kind) const {
  if (is_sidebar(kind)) {
    return palette.get(ColorRole::panel_background);
  }
  return std::nullopt;
}

void YaruControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags,
                                    ListKind kind) const {
  if (!has_area(row)) {
    return;
  }
  const Palette& palette = context.palette;
  std::optional<gfx::Color> color;
  if (flags.has(ControlState::activated)) {
    // the theme keeps the selection's color without the focus
    color = is_sidebar(kind) ? sidebar_selection.for_palette(palette)
                             : palette.get(ColorRole::list_selected_background);
  } else if (flags.has(ControlState::hover)) {
    color = palette.get(ColorRole::panel_text).with_alpha(row_hover_opacity);
  }
  if (!color.has_value()) {
    return;
  }
  const gfx::Rect inset = row.inset_by_copy(menu_item_inset, line_width);
  if (is_sidebar(kind) && has_area(inset)) {
    context.canvas.fill_rrect(
        {.rect = inset, .radii = gfx::Radii::uniform(sidebar_row_radius)},
        {.color = *color});
    return;
  }
  context.canvas.fill_rect(row, {.color = *color});
}

float YaruControlLook::list_row_text_inset(const text::TextSystem& text,
                                           ListKind kind) const {
  switch (kind) {
    case ListKind::list:
      return scaled(list_text_inset, text);
    case ListKind::sidebar_list:
      return scaled(sidebar_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color YaruControlLook::list_item_text_color(const Palette& palette,
                                                 ControlStateFlags flags,
                                                 ListKind kind) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_text.for_palette(palette);
  }
  if (is_sidebar(kind)) {
    return palette.get(ColorRole::panel_text);
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void YaruControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                      const gfx::Color& /*base*/, bool expanded,
                                      ControlStateFlags /*flags*/,
                                      ListKind /*kind*/) const {
  draw_triangle(context.canvas, rect,
                expanded ? ArrowDirection::down : ArrowDirection::right,
                latch_shade.for_palette(context.palette),
                scaled(icon_size, context.text));
}

// --- Column lists ---

float YaruControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void YaruControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  context.canvas.fill_rect(
      rect, {.color = flags.has(ControlState::clicked)
                          ? title_pressed.for_palette(palette)
                          : palette.get(ColorRole::list_background)});
}

void YaruControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // below all titles, or after one
  const gfx::Rect line =
      orientation == layout::Orientation::horizontal
          ? gfx::Rect{rect.x0, rect.y1 - line_width, rect.x1, rect.y1}
          : gfx::Rect{rect.x1 - line_width, rect.y0, rect.x1, rect.y1};
  context.canvas.fill_rect(line,
                           {.color = title_line.for_palette(context.palette)});
}

void YaruControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                          const gfx::Color& /*base*/,
                                          bool ascending, bool primary) const {
  gfx::Color color = latch_shade.for_palette(context.palette);
  if (!primary) {
    color = color.with_alpha(secondary_sort_opacity);
  }
  draw_triangle(context.canvas, rect,
                ascending ? ArrowDirection::up : ArrowDirection::down, color,
                scaled(icon_size, context.text));
}

bool YaruControlLook::bold_sorted_column_title() const { return true; }

bool YaruControlLook::column_row_dividers() const { return false; }

}  // namespace yarulook::details
