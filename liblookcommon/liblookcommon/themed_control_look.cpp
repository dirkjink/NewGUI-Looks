// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/themed_control_look.hpp>

#include <liblookcommon/drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/flat_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>
#include <string_view>

namespace lookcommon {

namespace gfx = ngui::gfx;
namespace layout = ngui::layout;
namespace text = ngui::text;
using ngui::look::ArrowDirection;
using ngui::look::BackgroundType;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::ControlState;
using ngui::look::ControlStateFlags;
using ngui::look::DrawContext;
using ngui::look::ListKind;
using ngui::look::Palette;

namespace {

// How far LabelStyle::below lies from the label.
constexpr float below_offset = 1;

std::optional<gfx::Color> value_of(const gfx::Color* color) {
  return color != nullptr ? std::optional(*color) : std::nullopt;
}

const gfx::Color* pointer_to(const std::optional<gfx::Color>& color) {
  return color.has_value() ? &*color : nullptr;
}

// A disabled label has its color from the look; the flat look would pale it
// once more.
ControlStateFlags enabled(ControlStateFlags flags) {
  return flags & ~ControlStateFlags(ControlState::disabled);
}

// Draws a label by draw(offset, color), with what is below it first.
template <typename Draw>
void draw_styled(const LabelStyle& style, const Draw& draw) {
  if (style.below.has_value()) {
    draw(style.offset + below_offset, &*style.below);
  }
  draw(style.offset, pointer_to(style.color));
}

}  // namespace

float text_view_height(const text::TextSystem& text) {
  constexpr float inset = 1;
  const text::FontHeight height = text.height(text::FontRole::plain);
  return std::ceil(height.ascent + height.descent + height.leading + 1) +
         (2 * inset);
}

ThemedControlLook::ThemedControlLook(const ControlMeasures& measures)
    : measures_(measures), flat_(ngui::look::create_flat_look()) {}

const ngui::look::ControlLook& ThemedControlLook::flat_look() const {
  return *flat_;
}

layout::Alignment ThemedControlLook::default_label_alignment() const {
  return flat_->default_label_alignment();
}

float ThemedControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return flat_->default_label_spacing(text);
}

float ThemedControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return flat_->default_item_spacing(text);
}

void ThemedControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void ThemedControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {}

void ThemedControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& base,
                                        gfx::Color fill_color,
                                        ControlStateFlags flags,
                                        layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void ThemedControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void ThemedControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void ThemedControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Color* text_color) const {
  draw_styled(
      label_style(context.palette, base, flags, value_of(text_color), false),
      [&](float by, const gfx::Color* color) {
        flat_->draw_label(context, label, rect.offset_by_copy(by, by), base,
                          enabled(flags), color);
      });
}

void ThemedControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const layout::Alignment& alignment,
                                   const gfx::Color* text_color) const {
  draw_styled(
      label_style(context.palette, base, flags, value_of(text_color), false),
      [&](float by, const gfx::Color* color) {
        flat_->draw_label(context, label, rect.offset_by_copy(by, by), base,
                          enabled(flags), alignment, color);
      });
}

void ThemedControlLook::draw_label(DrawContext& context, std::string_view label,
                                   const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Point& where,
                                   const gfx::Color* text_color) const {
  draw_styled(
      label_style(context.palette, base, flags, value_of(text_color), false),
      [&](float by, const gfx::Color* color) {
        flat_->draw_label(context, label, base, enabled(flags),
                          gfx::Point{where.x + by, where.y + by}, color);
      });
}

void ThemedControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::ImageHandle icon, gfx::Rect rect,
                                   const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const layout::Alignment& alignment,
                                   const gfx::Color* text_color) const {
  const bool has_icon = icon != gfx::ImageHandle{};
  const LabelStyle style =
      label_style(context.palette, base, flags, value_of(text_color), has_icon);
  if (style.below.has_value()) {
    // without the icon, which would be there twice
    const float by = style.offset + below_offset;
    flat_->draw_label(context, label, rect.offset_by_copy(by, by), base,
                      enabled(flags), alignment, &*style.below);
  }
  flat_->draw_label(context, label, icon,
                    rect.offset_by_copy(style.offset, style.offset), base,
                    enabled(flags), alignment, pointer_to(style.color));
}

gfx::Insets ThemedControlLook::background_insets(
    const text::TextSystem& text, BackgroundType background_type,
    ControlStateFlags flags) const {
  gfx::Insets insets = flat_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right =
        measures_.scaled(measures_.button_side_inset, text);
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.right = measures_.scaled(measures_.drop_down_room, text);
  }
  return insets;
}

float ThemedControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  return measures_.scroll_bar_width - 1;
}

std::optional<gfx::Size> ThemedControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const gfx::Size size{measures_.scaled(measures_.slider_thumb.w, text),
                       measures_.scaled(measures_.slider_thumb.h, text)};
  return orientation == layout::Orientation::horizontal
             ? size
             : gfx::Size{size.h, size.w};
}

gfx::Size ThemedControlLook::switch_size(const text::TextSystem& text) const {
  const float room = 2 * measures_.switch_room;
  return {measures_.scaled(measures_.switch_size.w, text) + room,
          measures_.scaled(measures_.switch_size.h, text) + room};
}

gfx::Insets ThemedControlLook::mark_focus_insets(
    const text::TextSystem& text) const {
  // widgets::CheckBox puts its box this far from its top but its label in the
  // middle of its height, which is the font's and 7 pixels: the room centers
  // the box beside the label
  constexpr float label_room = 7;
  const text::FontHeight font = text.height(text::FontRole::plain);
  const float height = std::ceil(font.ascent + font.descent) + label_room;
  const float side = measures_.mark_room;
  const float room = std::max(
      side,
      std::floor((height - measures_.scaled(measures_.mark_size, text)) / 2));
  return {.left = side, .top = room, .right = side, .bottom = room};
}

bool ThemedControlLook::list_rows_by_look() const { return true; }

void ThemedControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags,
                                      ListKind /*kind*/) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float ThemedControlLook::list_row_text_inset(const text::TextSystem& text,
                                             ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return measures_.scaled(measures_.list_text_inset, text);
    default:
      return flat_->list_row_text_inset(text, kind);
  }
}

std::optional<gfx::Color> ThemedControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  return palette.get(ColorRole::list_background);
}

float ThemedControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, measures_.title_height)
                               : measures_.title_height;
}

bool ThemedControlLook::bold_sorted_column_title() const { return false; }

bool ThemedControlLook::column_row_dividers() const { return false; }

bool ThemedControlLook::highlights_menu_field_label() const { return false; }

std::optional<gfx::Color> ThemedControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

void ThemedControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, context.palette.get(ColorRole::panel_background));
}

void ThemedControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, rect,
         context.palette.get(ColorRole::menu_selected_background));
  }
}

void ThemedControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool /*down*/) const {
  draw_scroll_bar_background(context, rect, base, flags, orientation);
  draw_arrow_shape(context, rect, base, direction, flags, ngui::look::no_tint);
}

gfx::Color ThemedControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return palette.get(ColorRole::panel_background);
}

std::optional<gfx::Color> ThemedControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  return palette.get(ColorRole::status_bar);
}

std::optional<gfx::Color> ThemedControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  return palette.get(ColorRole::document_background);
}

text::FontRole ThemedControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

}  // namespace lookcommon
