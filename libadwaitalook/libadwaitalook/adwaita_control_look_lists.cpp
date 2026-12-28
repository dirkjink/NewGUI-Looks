// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libadwaitalook/private/adwaita_colors.hpp>
#include <libadwaitalook/private/adwaita_control_look.hpp>
#include <libadwaitalook/private/adwaita_drawing.hpp>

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

// The Adwaita look's menus and lists. All sizes and colors:
// docs/adwaita-look.md.

namespace adwaitalook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_radius = 15;
constexpr float menu_bar_item_radius = 9;
constexpr Ink menu_bar_item{0.10F};
constexpr gfx::Color menu_edge = hex(0x000000, 0.14F);
constexpr Shadow menu_shadow{
    .drop = 1, .blur = 9, .spread = 0, .opacity = 0.18F};
constexpr float menu_item_height = 34;
constexpr float menu_item_inset = 6;
constexpr float menu_item_radius = 9;
// the check mark begins the item's padding in, the label after the mark
constexpr float menu_mark_left = 16;
constexpr float menu_mark_size = 18;
constexpr float menu_label_left = 40;

// --- Lists ---
constexpr float list_text_inset = 8;
constexpr float sidebar_text_inset = 14;
constexpr float sidebar_row_radius = 9;
constexpr Ink sidebar_selection{0.10F};
constexpr Ink sidebar_hover{0.07F};
constexpr Ink row_hover{0.04F};
constexpr Ink title_pressed{0.07F};
constexpr float title_height = 30;
constexpr Ink latch_shade{0.80F};
constexpr Ink sort_shade{0.40F};
constexpr Ink secondary_sort_shade{0.20F};

bool is_sidebar(ListKind kind) {
  return kind == ListKind::sidebar_list || kind == ListKind::sidebar_outline;
}

}  // namespace

// --- Menus ---

void AdwaitaControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // a menu bar has the window's color, not that of the menus it opens; the
  // line below it is widgets::MenuBar's
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::panel_background)});
  }
}

void AdwaitaControlLook::draw_menu_background(DrawContext& context,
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
        {.color = menu_edge});
  }
  rect = inner;
}

void AdwaitaControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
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

void AdwaitaControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!flags.has(ControlState::activated) || !has_area(rect)) {
    return;
  }
  context.canvas.fill_rrect(
      {.rect = rect, .radii = gfx::Radii::uniform(menu_bar_item_radius)},
      {.color = menu_bar_item.for_palette(context.palette)});
}

gfx::Color AdwaitaControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

float AdwaitaControlLook::menu_corner_radius() const { return menu_radius; }

Insets AdwaitaControlLook::menu_shadow_insets() const {
  const float reach = menu_shadow.reach();
  return {.left = reach,
          .top = std::max(0.0F, reach - menu_shadow.drop),
          .right = reach,
          .bottom = reach + menu_shadow.drop};
}

void AdwaitaControlLook::draw_menu_shadow(DrawContext& context,
                                          gfx::Rect menu) const {
  draw_shadow(context.canvas,
              {.rect = menu, .radii = gfx::Radii::uniform(menu_radius)},
              menu_shadow);
}

Insets AdwaitaControlLook::menu_item_margins(
    const text::TextSystem& text) const {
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

void AdwaitaControlLook::draw_menu_item_mark(
    DrawContext& context, const gfx::Rect& margin, const gfx::Color& color,
    ControlStateFlags /*flags*/) const {
  if (!has_area(margin)) {
    return;
  }
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  draw_check_mark(context.canvas,
                  square_in({left, margin.y0, left + side, margin.y1}, side),
                  color);
}

bool AdwaitaControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool AdwaitaControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> AdwaitaControlLook::list_background(
    const Palette& palette, ListKind kind) const {
  if (is_sidebar(kind)) {
    return palette.get(ColorRole::panel_background);
  }
  return std::nullopt;
}

void AdwaitaControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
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
    color = is_sidebar(kind)
                ? sidebar_hover.for_palette(palette)
                : row_hover.on(palette, ColorRole::list_background);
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

float AdwaitaControlLook::list_row_text_inset(const text::TextSystem& text,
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

gfx::Color AdwaitaControlLook::list_item_text_color(const Palette& palette,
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

void AdwaitaControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                         const gfx::Color& /*base*/,
                                         bool expanded,
                                         ControlStateFlags /*flags*/,
                                         ListKind /*kind*/) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             latch_shade.for_palette(context.palette),
             scaled(icon_size, context.text));
}

// --- Column lists ---

float AdwaitaControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void AdwaitaControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  context.canvas.fill_rect(
      rect,
      {.color = flags.has(ControlState::clicked)
                    ? title_pressed.on(palette, ColorRole::list_background)
                    : palette.get(ColorRole::list_background)});
}

void AdwaitaControlLook::draw_column_title_separator(
    DrawContext& /*context*/, gfx::Rect /*rect*/, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation /*orientation*/) const {
  // the theme has none
}

void AdwaitaControlLook::draw_sort_indicator(DrawContext& context,
                                             gfx::Rect rect,
                                             const gfx::Color& /*base*/,
                                             bool ascending,
                                             bool primary) const {
  const gfx::Color color = (primary ? sort_shade : secondary_sort_shade)
                               .on(context.palette, ColorRole::list_background);
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::up : ArrowDirection::down, color,
             scaled(icon_size, context.text));
}

bool AdwaitaControlLook::bold_sorted_column_title() const { return true; }

text::FontRole AdwaitaControlLook::column_title_font_role() const {
  return text::FontRole::bold;
}

gfx::Color AdwaitaControlLook::column_title_text_color(
    const Palette& palette) const {
  constexpr Ink title_text{0.4F};
  return title_text.on(palette, ColorRole::list_background);
}

bool AdwaitaControlLook::column_row_dividers() const { return false; }

}  // namespace adwaitalook::details
