// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboxygenlook/private/oxygen_colors.hpp>
#include <liboxygenlook/private/oxygen_control_look.hpp>
#include <liboxygenlook/private/oxygen_drawing.hpp>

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

// The look Oxygen's menus and lists. All sizes and colors:
// docs/oxygen-look.md.

namespace oxygenlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_radius = 4;
// the menu's edge: a row of its surface and the line of light
constexpr float menu_edge = 2;
constexpr Shade menu_from{.light = hex(0xE1DFDD), .dark = hex(0x33302F)};
constexpr Shade menu_to{.light = hex(0xC1BBB8), .dark = hex(0x232120)};
constexpr float menu_gradient_end = 0.75F;
constexpr Shade menu_light_top{.light = hex(0xF9F9F8), .dark = hex(0x4D4946)};
constexpr Shade menu_light{.light = hex(0xEDEBEA), .dark = hex(0x413D3A)};
constexpr float menu_item_height = 29;
constexpr float item_radius = 3;
// a mark's box begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 4;
constexpr float menu_mark_body = 17;
constexpr float menu_label_left = 27;
constexpr Hole menu_item_hole{.top = 0.12F,
                              .below_top = 0,
                              .side = 0.03F,
                              .beside_side = 0,
                              .bottom = 0.02F};
constexpr Shade title_fill{.light = hex(0xB1A9A6), .dark = hex(0x201F1E)};
constexpr Hole title_hole{.top = 0.1F,
                          .below_top = 0.01F,
                          .side = 0.03F,
                          .beside_side = 0,
                          .bottom = 0};

// --- Lists ---
constexpr float list_text_inset = 6;
constexpr float row_radius = 2.5F;
// a selected row and one under the mouse: a gradient with a line around it
struct RowTints {
  Tint from;
  Tint to;
  Tint line;
};
constexpr RowTints row_selected{
    .from = {.own = {.light = hex(0x75CCFD), .dark = hex(0xFEC592)},
             .light = {.lightness = 1.237F, .saturation = 1.242F},
             .dark = {.lightness = 1.216F, .saturation = 1.077F}},
    .to = {.own = {.light = hex(0x46AEEA), .dark = hex(0xF8A256)},
           .light = {.lightness = 1.017F, .saturation = 1.018F},
           .dark = {.lightness = 1.015F, .saturation = 1.01F}},
    .line = {.own = {.light = hex(0x43ACE8), .dark = hex(0xF79F52)},
             .light = {.lightness = 1.0F, .saturation = 1.0F},
             .dark = {.lightness = 1.0F, .saturation = 1.0F}}};
constexpr RowTints row_selected_hover{
    .from = {.own = {.light = hex(0x91D7FF), .dark = hex(0xFFD3AD)},
             .light = {.lightness = 1.338F, .saturation = 1.279F},
             .dark = {.lightness = 1.301F, .saturation = 1.097F}},
    .to = {.own = {.light = hex(0x4FBFFF), .dark = hex(0xFFB06A)},
           .light = {.lightness = 1.117F, .saturation = 1.279F},
           .dark = {.lightness = 1.097F, .saturation = 1.097F}},
    .line = {.own = {.light = hex(0x4ABDFF), .dark = hex(0xFFAD65)},
             .light = {.lightness = 1.1F, .saturation = 1.279F},
             .dark = {.lightness = 1.082F, .saturation = 1.097F}}};
constexpr RowTints row_hover{
    .from = {.own = {.light = hex(0xE3F5FF), .dark = hex(0x4B3E34)},
             .light = {.lightness = 1.612F, .saturation = 1.279F},
             .dark = {.lightness = 0.386F, .saturation = 0.199F}},
    .to = {.own = {.light = hex(0xDAEFFB), .dark = hex(0x4A3728)},
           .light = {.lightness = 1.569F, .saturation = 1.029F},
           .dark = {.lightness = 0.347F, .saturation = 0.327F}},
    .line = {.own = {.light = hex(0xBBE1F7), .dark = hex(0x6B4D31)},
             .light = {.lightness = 1.452F, .saturation = 1.01F},
             .dark = {.lightness = 0.474F, .saturation = 0.408F}}};
constexpr float title_height = 30;
// below a column title: the last three rows, from above
constexpr Shade title_light{.light = hex(0xE9E7E6), .dark = hex(0x383533)};
constexpr Shade title_edge{.light = hex(0xD8D4D2), .dark = hex(0x353231)};
constexpr Shade title_line{.light = hex(0xC5BFBC), .dark = hex(0x242221)};
// the dots between two of them
constexpr Shade grip_color{.light = hex(0x8C8784), .dark = hex(0x151413)};
constexpr Shade grip_light{.light = hex(0xEAE9E8), .dark = hex(0x3B3836)};
constexpr float grip_size = 1.6F;
constexpr float grip_distance = 3;

bool is_sidebar(ListKind kind) {
  return kind == ListKind::sidebar_list || kind == ListKind::sidebar_outline;
}

// Fills a row of a list.
void draw_row(DrawContext& context, const gfx::Rect& row,
              const RowTints& tints) {
  const Palette& palette = context.palette;
  const gfx::Color accent = accent_of(palette);
  const gfx::Color line = tints.line.of(accent, palette);
  draw_slab(context.canvas,
            {.rect = row, .radii = gfx::Radii::uniform(row_radius)},
            {.face = {.from = tints.from.of(accent, palette),
                      .to = tints.to.of(accent, palette)},
             .shine = {.top = line, .side = line, .bottom = line}});
}

}  // namespace

// --- Menus ---

void OxygenControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // a menu bar has the window's color; the line below it is
  // widgets::MenuBar's
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::panel_background)});
  }
}

void OxygenControlLook::draw_menu_background(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags /*flags*/,
                                             BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const Face face{.from = menu_from.for_palette(palette),
                  .to = menu_to.for_palette(palette),
                  .end = menu_gradient_end};
  const gfx::RRect shape{.rect = rect,
                         .radii = gfx::Radii::uniform(menu_radius)};
  draw_face(canvas, shape, face);
  if (const gfx::RRect outer{.rect = rect.inset_by_copy(line_width, line_width),
                             .radii = inner_radii(shape.radii, line_width)};
      has_area(outer.rect)) {
    const gfx::Color side = menu_light.for_palette(palette);
    draw_slab(canvas, outer,
              {.face = face,
               .shine = {.top = menu_light_top.for_palette(palette),
                         .side = side,
                         .bottom = face.to}});
  }
  rect = rect.inset_by_copy(menu_edge, menu_edge);
}

void OxygenControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  // sunk into the menu, without the accent
  if (flags.has(ControlState::activated) && has_area(rect)) {
    const gfx::Rect item = inset_sides(
        rect, line_width, BorderFlags(Border::left) | Border::right);
    draw_groove(context,
                {.rect = inset_sides(item, line_width, Border::bottom),
                 .radii = gfx::Radii::uniform(item_radius)},
                context.palette.get(ColorRole::menu_selected_background),
                menu_item_hole);
  }
}

void OxygenControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated) && has_area(rect)) {
    draw_groove(context,
                {.rect = inset_sides(rect, line_width, Border::bottom),
                 .radii = gfx::Radii::uniform(item_radius)},
                title_fill.for_palette(context.palette), title_hole);
  }
}

float OxygenControlLook::menu_corner_radius() const { return menu_radius; }

Insets OxygenControlLook::menu_shadow_insets() const {
  return {.left = window_shadow_reach,
          .top = window_shadow_reach,
          .right = window_shadow_reach,
          .bottom = window_shadow_reach};
}

void OxygenControlLook::draw_menu_shadow(DrawContext& context,
                                         gfx::Rect menu) const {
  draw_window_shadow(context.canvas,
                     {.rect = menu, .radii = gfx::Radii::uniform(menu_radius)},
                     false);
}

Insets OxygenControlLook::menu_item_margins(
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

void OxygenControlLook::draw_menu_item_mark(DrawContext& context,
                                            const gfx::Rect& margin,
                                            const gfx::Color& color,
                                            ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // a check mark in a box sunk into the menu, as in the theme
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_body, context.text);
  const gfx::Rect box =
      square_in({left, margin.y0, left + side, margin.y1}, side);
  if (!has_area(box)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  draw_hole(canvas, {.rect = box, .radii = gfx::Radii::uniform(corner_radius)},
            menu_item_hole);
  const float unit = box.width() / menu_mark_body;
  const gfx::Rect sign =
      box.inset_by_copy((menu_mark_body - mark_size) / 2 * unit,
                        (menu_mark_body - mark_size) / 2 * unit);
  draw_sign(canvas, sign.offset_by_copy(0, line_width), Sign::check,
            sign_light.for_palette(palette));
  draw_sign(canvas, sign, Sign::check,
            flags.has(ControlState::disabled)
                ? disabled_text.for_palette(palette)
                : color);
}

bool OxygenControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool OxygenControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> OxygenControlLook::list_background(
    const Palette& palette, ListKind kind) const {
  if (is_sidebar(kind)) {
    return palette.get(ColorRole::panel_background);
  }
  return std::nullopt;
}

void OxygenControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags,
                                      ListKind /*kind*/) const {
  if (!has_area(row)) {
    return;
  }
  // from side to side, with or without the focus
  const bool hovered = flags.has(ControlState::hover);
  if (flags.has(ControlState::activated)) {
    draw_row(context, row, hovered ? row_selected_hover : row_selected);
  } else if (hovered && !flags.has(ControlState::disabled)) {
    draw_row(context, row, row_hover);
  }
}

float OxygenControlLook::list_row_text_inset(const text::TextSystem& text,
                                             ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color OxygenControlLook::list_item_text_color(const Palette& palette,
                                                   ControlStateFlags flags,
                                                   ListKind kind) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_text.for_palette(palette);
  }
  if (flags.has(ControlState::activated)) {
    return palette.get(ColorRole::list_selected_item_text);
  }
  if (is_sidebar(kind)) {
    return palette.get(ColorRole::panel_text);
  }
  return palette.get(ColorRole::list_item_text);
}

void OxygenControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& /*base*/,
                                        bool expanded, ControlStateFlags flags,
                                        ListKind kind) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             list_item_text_color(context.palette, flags, kind),
             scaled(2 * arrow_half, context.text) / 2);
}

// --- Column lists ---

float OxygenControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void OxygenControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/) const {
  // in the window's color; the theme does not mark the one under the mouse
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::panel_background)});
  }
}

void OxygenControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  if (orientation == layout::Orientation::horizontal) {
    // the edge of the titles, from below
    float bottom = rect.y1;
    for (const Shade& shade : {title_line, title_edge, title_light}) {
      if (bottom - line_width >= rect.y0) {
        canvas.fill_rect({rect.x0, bottom - line_width, rect.x1, bottom},
                         {.color = shade.for_palette(palette)});
      }
      bottom -= line_width;
    }
    return;
  }
  // three dots with their light at the right edge
  const float x = rect.x1 - (2 * line_width);
  const float middle = std::floor((rect.y0 + rect.y1) / 2);
  canvas.save();
  canvas.clip_rect(rect);
  for (const float down : {-grip_distance, 0.0F, grip_distance}) {
    const gfx::Rect dot{x, middle + down, x + grip_size,
                        middle + down + grip_size};
    canvas.fill_ellipse(dot.offset_by_copy(0.5F, 0.5F),
                        {.color = grip_light.for_palette(palette)});
    canvas.fill_ellipse(dot, {.color = grip_color.for_palette(palette)});
  }
  canvas.restore();
}

void OxygenControlLook::draw_sort_indicator(DrawContext& context,
                                            gfx::Rect rect,
                                            const gfx::Color& /*base*/,
                                            bool ascending,
                                            bool primary) const {
  draw_lit_arrow(context, rect,
                 ascending ? ArrowDirection::up : ArrowDirection::down,
                 primary ? context.palette.get(ColorRole::panel_text)
                         : disabled_text.for_palette(context.palette),
                 scaled(2 * arrow_half, context.text) / 2);
}

bool OxygenControlLook::bold_sorted_column_title() const { return false; }

text::FontRole OxygenControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color OxygenControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

bool OxygenControlLook::column_row_dividers() const { return false; }

}  // namespace oxygenlook::details
