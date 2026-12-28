// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenlooklook/private/open_look_colors.hpp>
#include <libopenlooklook/private/open_look_control_look.hpp>
#include <libopenlooklook/private/open_look_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look OPEN LOOK's menus and lists. All sizes and colors:
// docs/open-look-look.md.

namespace openlooklook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_item_height = 22;
// a mark begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 5;
constexpr float menu_mark_size = 9;
constexpr float menu_label_left = 18;
// how far the shape of a selected item stays away from the menu's sides and
// from the next item
constexpr float menu_selection_side = 3;
constexpr float menu_selection_gap = 2;

// --- Lists ---
constexpr float list_text_inset = 5;
constexpr float latch_size = 14;
constexpr float latch_arrow = 3;
constexpr float sort_arrow = 4;
constexpr float title_height = 20;

// The shape of an item under the mouse: a pressed button.
void draw_chosen_item(DrawContext& context, const gfx::Rect& rect) {
  Shades shades = panel_shades(context.palette);
  shades.groove = context.palette.get(ColorRole::menu_selected_background);
  draw_capsule(context.canvas,
               rect.inset_by_copy(menu_selection_side, menu_selection_gap),
               shades, Edge::sunken, shades.groove);
}

}  // namespace

// --- Menus ---

void OpenLookControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // a carved line separates it from the window
  const Shades shades = panel_shades(context.palette);
  fill(context.canvas, rect, shades.surface);
  if (has_area(rect)) {
    // widgets::MenuBar drew a dark line below \a rect before: it gets the light
    // one, and the dark one goes above it
    fill(context.canvas, {rect.x0, rect.y1 - line_width, rect.x1, rect.y1},
         shades.dark);
    fill(context.canvas, {rect.x0, rect.y1, rect.x1, rect.y1 + line_width},
         shades.light);
  }
}

void OpenLookControlLook::draw_menu_background(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Shades shades = panel_shades(context.palette);
    draw_surface(context.canvas, rect, shades, Edge::raised, shades.surface);
  }
}

void OpenLookControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen_item(context, rect);
  }
}

void OpenLookControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen_item(context, rect);
  }
}

gfx::Color OpenLookControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float OpenLookControlLook::menu_corner_radius() const { return 0; }

Insets OpenLookControlLook::menu_shadow_insets() const { return {}; }

void OpenLookControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                           gfx::Rect /*menu*/) const {
  // OPEN LOOK has none
}

Insets OpenLookControlLook::menu_item_margins(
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

void OpenLookControlLook::draw_menu_item_mark(DrawContext& context,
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
             flags.has(ControlState::disabled)
                 ? panel_shades(context.palette).disabled
                 : color);
}

bool OpenLookControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool OpenLookControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> OpenLookControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void OpenLookControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags,
                                        ListKind /*kind*/) const {
  // sunken; OPEN LOOK does not mark the one under the mouse
  if (flags.has(ControlState::activated) && has_area(row)) {
    draw_surface(context.canvas, row, panel_shades(context.palette),
                 Edge::sunken,
                 context.palette.get(ColorRole::list_selected_background));
  }
}

float OpenLookControlLook::list_row_text_inset(const text::TextSystem& text,
                                               ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color OpenLookControlLook::list_item_text_color(const Palette& palette,
                                                     ControlStateFlags flags,
                                                     ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return panel_shades(palette).disabled;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void OpenLookControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                          const gfx::Color& /*base*/,
                                          bool expanded,
                                          ControlStateFlags flags,
                                          ListKind /*kind*/) const {
  // OPEN LOOK has no trees: the small button of its menus, whose triangle
  // points to where the rows are or would be
  const float side = scaled(latch_size, context.text);
  const gfx::Rect box = box_in(rect, {side, side});
  if (!has_area(rect) || !has_area(box)) {
    return;
  }
  const Shades plain = panel_shades(context.palette);
  const Shades shades =
      flags.has(ControlState::disabled) ? faded(plain) : plain;
  draw_box(context.canvas, box, shades, flags.has(ControlState::clicked));
  draw_carved_arrow(context.canvas, box,
                    expanded ? ArrowDirection::down : ArrowDirection::right,
                    shades, scaled(latch_arrow, context.text));
}

// --- Column lists ---

float OpenLookControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void OpenLookControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // the list's surface, without an edge until it is pressed
  const bool pressed = flags.has(ControlState::clicked);
  fill(context.canvas, rect,
       pressed ? panel_shades(context.palette).groove
               : context.palette.get(ColorRole::list_background));
  if (pressed) {
    draw_edge(context.canvas, rect, panel_shades(context.palette),
              Edge::sunken);
  }
}

void OpenLookControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // a line in the color of the text below the titles, one in the shade between
  const Palette& palette = context.palette;
  if (orientation == layout::Orientation::horizontal) {
    draw_lines(context.canvas, rect, palette.get(ColorRole::list_item_text),
               Border::bottom);
  } else {
    draw_lines(context.canvas, rect, panel_shades(palette).dark, Border::right);
  }
}

void OpenLookControlLook::draw_sort_indicator(DrawContext& context,
                                              gfx::Rect rect,
                                              const gfx::Color& /*base*/,
                                              bool ascending,
                                              bool primary) const {
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::up : ArrowDirection::down,
             primary ? context.palette.get(ColorRole::list_item_text)
                     : panel_shades(context.palette).disabled,
             scaled(sort_arrow, context.text));
}

bool OpenLookControlLook::bold_sorted_column_title() const { return false; }

text::FontRole OpenLookControlLook::column_title_font_role() const {
  return text::FontRole::bold;
}

gfx::Color OpenLookControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::list_item_text);
}

bool OpenLookControlLook::column_row_dividers() const { return false; }

}  // namespace openlooklook::details
