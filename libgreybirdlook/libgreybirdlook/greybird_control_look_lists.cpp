// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgreybirdlook/private/greybird_colors.hpp>
#include <libgreybirdlook/private/greybird_control_look.hpp>
#include <libgreybirdlook/private/greybird_drawing.hpp>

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

// The look Greybird's menus and lists. All sizes and colors:
// docs/greybird-look.md.

namespace greybirdlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr Shadow menu_shadow{
    .drop = 1, .blur = 2, .spread = 0, .opacity = 0.105F};
// a line of black, over the menu's surface
constexpr Shade menu_line{.light = hex(0x000000, 0.2F),
                          .dark = hex(0x000000, 0.73F)};
constexpr float menu_item_height = 27;
// a mark's box begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 6;
constexpr float menu_label_left = 29;
constexpr float menu_mark_radius = 3;

// The selected item of a menu and the open title of a menu bar: from one tone
// of the accent to another, with a line around it
struct Selection {
  Tone from;
  Tone to;
  Tone line;
};
constexpr Selection menu_selection{
    .from = both(1.193F), .to = both(1.01F), .line = both(0.8F)};
constexpr Selection title_selection{
    .from = both(1.198F), .to = both(1), .line = both(1.102F)};

// --- Lists ---
constexpr float list_text_inset = 5;
constexpr Shade row_hover{.light = hex(0xF3F3F3), .dark = hex(0x363739)};
constexpr Shade sidebar_fill{.light = hex(0xDAE0E6), .dark = hex(0x222222)};
// the selected row of a sidebar: sunk, between a dark and a light line
constexpr FaceShade sidebar_selection{
    .first = {.light = hex(0xAFAFAF), .dark = hex(0x323435)},
    .from = {.light = hex(0xD0D8DF), .dark = hex(0x212121)},
    .to = {.light = hex(0xD0D8DF), .dark = hex(0x212121)},
    .last = Shade{.light = hex(0xE7E7E7), .dark = hex(0x424547)}};
constexpr float title_height = 25;
constexpr Shade title_text{.light = hex(0x9C9C9C), .dark = hex(0x8E8E8E)};

bool is_sidebar(ListKind kind) {
  return kind == ListKind::sidebar_list || kind == ListKind::sidebar_outline;
}

void draw_selection(DrawContext& context, const gfx::Rect& rect,
                    const Selection& selection) {
  const gfx::Color accent = accent_of(context.palette);
  draw_box(
      context.canvas, {.rect = rect, .radii = {}},
      falling_face(toned(accent, selection.from), toned(accent, selection.to)),
      plain_line(toned(accent, selection.line)));
}

}  // namespace

// --- Menus ---

void GreybirdControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // a menu bar has the window's color; the line below it is
  // widgets::MenuBar's
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::panel_background)});
  }
}

void GreybirdControlLook::draw_menu_background(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Color fill = context.palette.get(ColorRole::menu_background);
  draw_box(context.canvas, {.rect = rect, .radii = {}}, plain_face(fill),
           plain_line(over(menu_line.for_palette(context.palette), fill)));
  rect = rect.inset_by_copy(line_width, line_width);
}

void GreybirdControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_selection(context, rect, menu_selection);
  }
}

void GreybirdControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_selection(context, rect, title_selection);
  }
}

float GreybirdControlLook::menu_corner_radius() const { return 0; }

Insets GreybirdControlLook::menu_shadow_insets() const {
  const float reach = menu_shadow.reach();
  return {.left = reach,
          .top = std::max(0.0F, reach - menu_shadow.drop),
          .right = reach,
          .bottom = reach + menu_shadow.drop};
}

void GreybirdControlLook::draw_menu_shadow(DrawContext& context,
                                           gfx::Rect menu) const {
  draw_shadow(context.canvas, {.rect = menu, .radii = {}}, menu_shadow);
}

Insets GreybirdControlLook::menu_item_margins(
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

void GreybirdControlLook::draw_menu_item_mark(DrawContext& context,
                                              const gfx::Rect& margin,
                                              const gfx::Color& color,
                                              ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // a check mark in a box, both in the text's color, as in the theme
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(mark_size, context.text);
  const gfx::Rect box =
      square_in({left, margin.y0, left + side, margin.y1}, side);
  const gfx::Color shown = flags.has(ControlState::disabled)
                               ? disabled_text.for_palette(context.palette)
                               : color;
  draw_box(context.canvas,
           {.rect = box, .radii = gfx::Radii::uniform(menu_mark_radius)},
           std::nullopt, plain_line(shown));
  draw_sign(context.canvas, box, Sign::check, shown);
}

bool GreybirdControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool GreybirdControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> GreybirdControlLook::list_background(
    const Palette& palette, ListKind kind) const {
  if (is_sidebar(kind)) {
    return sidebar_fill.for_palette(palette);
  }
  return std::nullopt;
}

void GreybirdControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags,
                                        ListKind kind) const {
  if (!has_area(row)) {
    return;
  }
  // from side to side, with or without the focus
  if (flags.has(ControlState::activated)) {
    draw_face(context.canvas, {.rect = row, .radii = {}},
              is_sidebar(kind) ? sidebar_selection.for_palette(context.palette)
                               : plain_face(context.palette.get(
                                     ColorRole::list_selected_background)));
  } else if (kind == ListKind::list && flags.has(ControlState::hover)) {
    // the theme marks the row under the mouse in plain lists only
    context.canvas.fill_rect(row,
                             {.color = row_hover.for_palette(context.palette)});
  }
}

float GreybirdControlLook::list_row_text_inset(const text::TextSystem& text,
                                               ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color GreybirdControlLook::list_item_text_color(const Palette& palette,
                                                     ControlStateFlags flags,
                                                     ListKind kind) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_text.for_palette(palette);
  }
  if (flags.has(ControlState::activated)) {
    return palette.get(is_sidebar(kind) ? ColorRole::panel_text
                                        : ColorRole::list_selected_item_text);
  }
  return palette.get(ColorRole::list_item_text);
}

void GreybirdControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                          const gfx::Color& /*base*/,
                                          bool expanded,
                                          ControlStateFlags flags,
                                          ListKind kind) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             list_item_text_color(context.palette, flags, kind),
             scaled(2 * arrow_half, context.text) / 2);
}

// --- Column lists ---

float GreybirdControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void GreybirdControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/) const {
  // the theme does not mark the title under the mouse
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::list_background)});
  }
}

void GreybirdControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  draw_lines(context.canvas, rect,
             context.palette.get(ColorRole::panel_background),
             orientation == layout::Orientation::horizontal ? Border::bottom
                                                            : Border::right);
}

void GreybirdControlLook::draw_sort_indicator(DrawContext& context,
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

bool GreybirdControlLook::bold_sorted_column_title() const { return false; }

text::FontRole GreybirdControlLook::column_title_font_role() const {
  return text::FontRole::bold;
}

gfx::Color GreybirdControlLook::column_title_text_color(
    const Palette& palette) const {
  return title_text.for_palette(palette);
}

bool GreybirdControlLook::column_row_dividers() const { return false; }

}  // namespace greybirdlook::details
