// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcosmiclook/private/cosmic_colors.hpp>
#include <libcosmiclook/private/cosmic_control_look.hpp>
#include <libcosmiclook/private/cosmic_drawing.hpp>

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

// The COSMIC look's menus and lists. All sizes and colors:
// docs/cosmic-look.md.

namespace cosmiclook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_item_height = 36;
// a mark's box begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 16;
constexpr float menu_mark_size = 16;
constexpr float menu_label_left = 40;
constexpr Shade open_title{.light = hex(0xF6F6F6), .dark = hex(0x434343)};

// --- Lists ---
constexpr float row_height = 32;
constexpr float title_height = 32;
constexpr float list_text_inset = 16;
constexpr float sidebar_row_inset = 8;
constexpr float sidebar_row_gap = 1;  // above and below a row's surface
constexpr Shade sidebar_fill{.light = hex(0xEBEBEB), .dark = hex(0x272727)};
constexpr Shade sidebar_selected{.light = hex(0xD0D0D0), .dark = hex(0x343434)};
constexpr Shade sidebar_hover{.light = hex(0xC2C2C2), .dark = hex(0x3A3A3A)};

gfx::RRect rounded(const gfx::Rect& rect) {
  return {.rect = rect, .radii = gfx::Radii::uniform(corner_radius)};
}

bool is_sidebar(ListKind kind) {
  return kind == ListKind::sidebar_list || kind == ListKind::sidebar_outline;
}

}  // namespace

// --- Menus ---

void CosmicControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // a menu bar has the window's color; the line below it is
  // widgets::MenuBar's
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::panel_background)});
  }
}

void CosmicControlLook::draw_menu_background(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags /*flags*/,
                                             BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  draw_box(context.canvas, rounded(rect),
           context.palette.get(ColorRole::menu_background),
           context.palette.get(ColorRole::control_border));
  rect = rect.inset_by_copy(line_width, line_width);
}

void CosmicControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated) && has_area(rect)) {
    context.canvas.fill_rect(
        rect,
        {.color = context.palette.get(ColorRole::menu_selected_background)});
  }
}

void CosmicControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!flags.has(ControlState::activated) || !has_area(rect)) {
    return;
  }
  context.canvas.fill_rrect(capsule_of(rect),
                            {.color = open_title.for_palette(context.palette)});
}

float CosmicControlLook::menu_corner_radius() const { return corner_radius; }

Insets CosmicControlLook::menu_item_margins(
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

void CosmicControlLook::draw_menu_item_mark(DrawContext& context,
                                            const gfx::Rect& margin,
                                            const gfx::Color& /*color*/,
                                            ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // a check mark in the accent, without a box
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  draw_check_mark(context.canvas,
                  square_in({left, margin.y0, left + side, margin.y1}, side),
                  flags.has(ControlState::disabled)
                      ? disabled_text.for_palette(context.palette)
                      : accent_text(context.palette));
}

bool CosmicControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool CosmicControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> CosmicControlLook::list_background(
    const Palette& palette, ListKind kind) const {
  return is_sidebar(kind) ? std::optional(sidebar_fill.for_palette(palette))
                          : std::nullopt;
}

void CosmicControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags,
                                      ListKind kind) const {
  if (!has_area(row)) {
    return;
  }
  const bool selected = flags.has(ControlState::activated);
  if (!is_sidebar(kind)) {
    // from side to side; the theme does not mark the row under the mouse
    if (selected) {
      context.canvas.fill_rect(
          row,
          {.color = context.palette.get(ColorRole::list_selected_background)});
    }
    return;
  }
  const gfx::Rect inside =
      row.inset_by_copy(sidebar_row_inset, sidebar_row_gap);
  if (has_area(inside) && (selected || flags.has(ControlState::hover))) {
    const Shade& fill = selected ? sidebar_selected : sidebar_hover;
    context.canvas.fill_rrect(capsule_of(inside),
                              {.color = fill.for_palette(context.palette)});
  }
}

float CosmicControlLook::list_row_height(float height) const {
  // NewGUI asks without the kind of list: the height of a sidebar's items for
  // all of them
  return std::isfinite(height) ? std::max(height, row_height) : row_height;
}

float CosmicControlLook::list_row_text_inset(const text::TextSystem& text,
                                             ListKind kind) const {
  switch (kind) {
    case ListKind::list:
      return scaled(list_text_inset, text);
    case ListKind::sidebar_list:
      return sidebar_row_inset + scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color CosmicControlLook::list_item_text_color(const Palette& palette,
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

void CosmicControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& /*base*/,
                                        bool expanded,
                                        ControlStateFlags /*flags*/,
                                        ListKind /*kind*/) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             context.palette.get(ColorRole::list_item_text),
             scaled(2 * arrow_half, context.text) / 2);
}

// --- Column lists ---

float CosmicControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void CosmicControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/) const {
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::panel_background)});
  }
}

void CosmicControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  // a line below the titles, none between them
  if (orientation == layout::Orientation::horizontal) {
    draw_lines(context.canvas, rect, divider_shade.for_palette(context.palette),
               Border::bottom);
  }
}

void CosmicControlLook::draw_sort_indicator(DrawContext& context,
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

bool CosmicControlLook::bold_sorted_column_title() const { return false; }

text::FontRole CosmicControlLook::column_title_font_role() const {
  return text::FontRole::bold;
}

bool CosmicControlLook::column_row_dividers() const { return true; }

}  // namespace cosmiclook::details
