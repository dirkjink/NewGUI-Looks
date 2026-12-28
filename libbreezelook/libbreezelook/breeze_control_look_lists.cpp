// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbreezelook/private/breeze_colors.hpp>
#include <libbreezelook/private/breeze_control_look.hpp>
#include <libbreezelook/private/breeze_drawing.hpp>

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

// The Breeze look's menus and lists. All sizes and colors:
// docs/breeze-look.md.

namespace breezelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// The theme's shadow of a menu is the window manager's; this one is NewGUI's.
constexpr Shadow menu_shadow{
    .drop = 2, .blur = 10, .spread = 0, .opacity = 0.2F};
constexpr float menu_item_height = 29;
constexpr float menu_item_inset = 4;
// the box of a mark begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 10;
constexpr float menu_mark_size = 16;
constexpr float menu_label_left = 32;

// --- Lists ---
constexpr float list_text_inset = 6;
constexpr float row_inset = 1;
constexpr float selected_hover = 1.1F;
constexpr Tint row_line{0.8F};
constexpr float title_height = 30;

bool is_sidebar(ListKind kind) {
  return kind == ListKind::sidebar_list || kind == ListKind::sidebar_outline;
}

gfx::RRect rounded(const gfx::Rect& rect) {
  return {.rect = rect, .radii = gfx::Radii::uniform(corner_radius)};
}

}  // namespace

// --- Menus ---

void BreezeControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // a menu bar has the window's color, not that of the menus it opens; the
  // line below it is widgets::MenuBar's
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::panel_background)});
  }
}

void BreezeControlLook::draw_menu_background(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags /*flags*/,
                                             BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  draw_box(context.canvas, rounded(rect),
           context.palette.get(ColorRole::menu_background),
           border_shade.for_palette(context.palette));
  rect = rect.inset_by_copy(line_width, line_width);
}

void BreezeControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (!flags.has(ControlState::activated)) {
    return;
  }
  // in from the menu's sides, and clear of its edge at the first and last item
  draw_box(context.canvas,
           rounded(rect.inset_by_copy(menu_item_inset, line_width)),
           context.palette.get(ColorRole::menu_selected_background),
           context.palette.get(ColorRole::menu_selected_border));
}

void BreezeControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!flags.has(ControlState::activated) || !has_area(rect)) {
    return;
  }
  context.canvas.fill_rrect(rounded(rect),
                            {.color = accent_of(context.palette)});
}

gfx::Color BreezeControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return highlighted_text.for_palette(palette);
}

float BreezeControlLook::menu_corner_radius() const { return corner_radius; }

Insets BreezeControlLook::menu_shadow_insets() const {
  const float reach = menu_shadow.reach();
  return {.left = reach,
          .top = std::max(0.0F, reach - menu_shadow.drop),
          .right = reach,
          .bottom = reach + menu_shadow.drop};
}

void BreezeControlLook::draw_menu_shadow(DrawContext& context,
                                         gfx::Rect menu) const {
  draw_shadow(context.canvas, rounded(menu), menu_shadow);
}

Insets BreezeControlLook::menu_item_margins(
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

void BreezeControlLook::draw_menu_item_mark(DrawContext& context,
                                            const gfx::Rect& margin,
                                            const gfx::Color& color,
                                            ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // a check box, as in the theme
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  gfx::Rect box = square_in({left, margin.y0, left + side, margin.y1}, side);
  draw_check_box(context, box, color,
                 ControlStateFlags(ControlState::activated) |
                     (flags & ControlStateFlags(ControlState::disabled)));
}

bool BreezeControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool BreezeControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> BreezeControlLook::list_background(
    const Palette& palette, ListKind kind) const {
  if (is_sidebar(kind)) {
    return palette.get(ColorRole::panel_background);
  }
  return std::nullopt;
}

void BreezeControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags,
                                      ListKind kind) const {
  if (!has_area(row)) {
    return;
  }
  const gfx::Rect inside = row.inset_by_copy(row_inset, row_inset);
  if (!has_area(inside)) {
    return;
  }
  const Palette& palette = context.palette;
  const bool hover = flags.has(ControlState::hover);
  if (flags.has(ControlState::activated)) {
    // the theme keeps the selection's color without the focus
    const gfx::Color accent = accent_of(palette);
    context.canvas.fill_rrect(
        rounded(inside),
        {.color = hover ? brighter(accent, selected_hover) : accent});
  } else if (hover) {
    const ColorRole below = is_sidebar(kind) ? ColorRole::panel_background
                                             : ColorRole::list_background;
    draw_box(context.canvas, rounded(inside), pressed_tint.on(palette, below),
             row_line.on(palette, below));
  }
}

float BreezeControlLook::list_row_text_inset(const text::TextSystem& text,
                                             ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color BreezeControlLook::list_item_text_color(const Palette& palette,
                                                   ControlStateFlags flags,
                                                   ListKind kind) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_text.for_palette(palette);
  }
  if (flags.has(ControlState::activated)) {
    return palette.get(ColorRole::list_selected_item_text);
  }
  return palette.get(is_sidebar(kind) ? ColorRole::panel_text
                                      : ColorRole::list_item_text);
}

void BreezeControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& /*base*/,
                                        bool expanded,
                                        ControlStateFlags /*flags*/,
                                        ListKind /*kind*/) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             arrow_shade.on(context.palette, ColorRole::list_background),
             scaled(2 * arrow_half, context.text) / 2);
}

// --- Column lists ---

float BreezeControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void BreezeControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  const bool marked =
      flags.has_any(ControlState::hover | ControlState::clicked);
  context.canvas.fill_rect(
      rect,
      {.color = marked ? hover_tint.on(palette, ColorRole::control_background)
                       : palette.get(ColorRole::control_background)});
}

void BreezeControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  draw_lines(context.canvas, rect,
             context.palette.get(ColorRole::control_border),
             orientation == layout::Orientation::horizontal ? Border::bottom
                                                            : Border::right);
}

void BreezeControlLook::draw_sort_indicator(DrawContext& context,
                                            gfx::Rect rect,
                                            const gfx::Color& /*base*/,
                                            bool ascending,
                                            bool primary) const {
  const Ink shade{primary ? arrow_shade.amount : arrow_shade.amount / 2};
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::up : ArrowDirection::down,
             shade.on(context.palette, ColorRole::control_background),
             scaled(2 * arrow_half, context.text) / 2);
}

bool BreezeControlLook::bold_sorted_column_title() const { return false; }

text::FontRole BreezeControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color BreezeControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::control_text);
}

bool BreezeControlLook::column_row_dividers() const { return false; }

}  // namespace breezelook::details
