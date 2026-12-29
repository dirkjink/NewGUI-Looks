// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnimbuslook/private/nimbus_colors.hpp>
#include <libnimbuslook/private/nimbus_control_look.hpp>
#include <libnimbuslook/private/nimbus_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look Nimbus's menus and lists. All sizes and colors:
// docs/nimbus-look.md.

namespace nimbuslook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// between the text of an item and the next, above and below
constexpr float menu_item_above = 1;
constexpr float menu_item_below = 2;
// the label begins this far from the menu's edge, the mark before it closer
constexpr float menu_label_left = 27;
constexpr float menu_mark_left = 12;
constexpr float menu_mark_size = 10;

// --- Lists ---
constexpr float list_text_inset = 6;
constexpr float title_height = 20;
constexpr gfx::Color title_line = hex(0x747980);
constexpr gfx::Color title_side = hex(0x878C93);

}  // namespace

// --- Menus ---

void NimbusControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // light above, lightest in the upper quarter, the window's color below
  constexpr float first = 0.8F;
  constexpr float lightest = 0.95F;
  constexpr float lightest_at = 0.27F;
  constexpr float window_at = 0.85F;
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect,
       face_paint(rect, {.start = theme.light(first),
                         .second = theme.light(lightest),
                         .third = theme.panel,
                         .end = theme.panel,
                         .second_at = lightest_at,
                         .third_at = window_at}));
  // widgets::MenuBar drew a dark line below \a rect before
  fill(context.canvas, {rect.x0, rect.y1, rect.x1, rect.y1 + line_width},
       theme.line);
}

void NimbusControlLook::draw_menu_background(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags /*flags*/,
                                             BorderFlags /*borders*/) const {
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, theme.from_gray(hex(0x595959)));
  // the first rows are lighter
  constexpr float dim = 0.1F;
  for (const float light : {1.0F, 0.4F, 0.2F}) {
    draw_lines(context.canvas, inside,
               hex(0xFFFFFF, theme.dark ? light * dim : light), Border::top);
  }
}

void NimbusControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas,
         inset_sides(rect, line_width,
                     BorderFlags(Border::left) | Border::right),
         context.palette.get(ColorRole::menu_selected_background));
  }
}

void NimbusControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, rect,
         context.palette.get(ColorRole::menu_selected_background));
  }
}

gfx::Color NimbusControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float NimbusControlLook::menu_corner_radius() const { return 0; }

Insets NimbusControlLook::menu_shadow_insets() const { return {}; }

void NimbusControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                         gfx::Rect /*menu*/) const {
  // its menus have a line only
}

Insets NimbusControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = scaled(menu_item_above, text),
          .right = base_->menu_item_margins(text).right,
          .bottom = scaled(menu_item_below, text)};
}

void NimbusControlLook::draw_menu_item_mark(DrawContext& context,
                                            const gfx::Rect& margin,
                                            const gfx::Color& color,
                                            ControlStateFlags /*flags*/) const {
  if (!has_area(margin)) {
    return;
  }
  // the check mark in the color of the text, a little fainter
  constexpr float part = 0.85F;
  const float side = scaled(menu_mark_size, context.text);
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const gfx::Rect box =
      box_in({left, margin.y0, left + side, margin.y1}, {side, side});
  if (has_area(box)) {
    draw_check(context.canvas, {box.x0, box.y0}, box.width() / menu_mark_size,
               color.with_alpha(part));
  }
}

bool NimbusControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool NimbusControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> NimbusControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void NimbusControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags,
                                      ListKind /*kind*/) const {
  // Nimbus does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float NimbusControlLook::list_row_text_inset(const text::TextSystem& text,
                                             ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color NimbusControlLook::list_item_text_color(const Palette& palette,
                                                   ControlStateFlags flags,
                                                   ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_color(theme_of(palette));
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void NimbusControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& /*base*/,
                                        bool expanded, ControlStateFlags flags,
                                        ListKind /*kind*/) const {
  // a triangle that points to where the rows are or would be
  constexpr gfx::Size sign{7, 7};
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  float part = 0.6F;
  gfx::Color color = theme.text;
  if (flags.has(ControlState::disabled)) {
    color = disabled_color(theme);
  } else if (flags.has(ControlState::activated)) {
    color = context.palette.get(ColorRole::list_selected_item_text);
    part = 1;
  }
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             color.with_alpha(part),
             {scaled(sign.w, context.text), scaled(sign.h, context.text)});
}

// --- Column lists ---

float NimbusControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void NimbusControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  Face face{.start = hex(0xFBFBFC),
            .second = hex(0xE9EAEE),
            .third = hex(0xD7DAE0),
            .end = hex(0xF0F3F9)};
  if (flags.has(ControlState::clicked)) {
    face = skin_of(theme, Surface::gray, Tone::pressed).face;
  } else {
    if (flags.has(ControlState::hover)) {
      face = {.start = hex(0xFDFDFE),
              .second = hex(0xF4F6F8),
              .third = hex(0xEAECF2),
              .end = hex(0xFFFFFF)};
    }
    for (gfx::Color* color :
         {&face.start, &face.second, &face.third, &face.end}) {
      *color = theme.from_gray(*color);
    }
  }
  gfx::Canvas& canvas = context.canvas;
  fill(canvas, rect, face_paint(rect, face));
  draw_lines(canvas, rect, theme.from_gray(title_line), Border::bottom);
  draw_lines(canvas, rect, theme.from_gray(title_side), Border::right);
}

void NimbusControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // the lines of the box before it
  const Theme theme = theme_of(context.palette);
  if (orientation == layout::Orientation::horizontal) {
    draw_lines(context.canvas, rect, theme.from_gray(title_line),
               Border::bottom);
  } else {
    draw_lines(context.canvas, rect, theme.from_gray(title_side),
               Border::right);
  }
}

void NimbusControlLook::draw_sort_indicator(DrawContext& context,
                                            gfx::Rect rect,
                                            const gfx::Color& /*base*/,
                                            bool ascending,
                                            bool primary) const {
  // as in Nimbus, it points up when the first is the smallest
  constexpr gfx::Size sign{8, 7};
  const Theme theme = theme_of(context.palette);
  const gfx::Color color =
      theme.dark ? theme.focus : theme.from_blue(hex(0x4C78A3));
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::up : ArrowDirection::down,
             primary ? color : disabled_color(theme),
             {scaled(sign.w, context.text), scaled(sign.h, context.text)});
}

bool NimbusControlLook::bold_sorted_column_title() const { return false; }

text::FontRole NimbusControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color NimbusControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::control_text);
}

bool NimbusControlLook::column_row_dividers() const { return false; }

}  // namespace nimbuslook::details
