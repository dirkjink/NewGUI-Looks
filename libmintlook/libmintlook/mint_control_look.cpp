// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmintlook/private/mint_control_look.hpp>

#include <libmintlook/mint_look.hpp>
#include <libmintlook/private/mint_colors.hpp>
#include <libmintlook/private/mint_drawing.hpp>
#include <libmintlook/private/mint_window_decorator.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/flat_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

// The controls of the Mint look: labels, buttons, check boxes, text fields,
// sliders and switches. Menus and lists are in mint_control_look_lists.cpp,
// tabs, frames and bars in mint_control_look_containers.cpp. All sizes and
// colors: docs/mint-look.md.

namespace mintlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 34;
constexpr float button_side_inset = 6;
constexpr Shade disabled_on{.light = hex(0xE7E7E7), .dark = hex(0x353535)};
constexpr Shade disabled_on_line{.light = hex(0xCECECE), .dark = hex(0x222222)};
// the button of the suggested action, green with any accent
constexpr gfx::Color default_fill = hex(0x6DB442);
constexpr gfx::Color default_hover = hex(0x88C663);
constexpr gfx::Color default_pressed = hex(0x568F34);
// the frame of the focus, from the button's edge
constexpr float focus_inset = 2;
// a drop-down's arrow: its middle from the frame's right edge
constexpr float drop_down_inset = 16;
constexpr float drop_down_room = 28;
constexpr float spinner_sign = 16;

// --- Check boxes and radio buttons ---
// They stand in 16, the box itself is 14.
constexpr float mark_size = 16;
constexpr float mark_margin = 1;
constexpr float mark_side_room = 2;
constexpr float check_radius = 2;
constexpr float radio_radius = 7;
constexpr Shade mark_fill{.light = hex(0xFFFFFF), .dark = hex(0x2D2D2D)};
constexpr Shade mark_line{.light = hex(0xCFCFCF), .dark = hex(0x262934)};
// what is disabled lets the window shine through
constexpr float disabled_opacity = 0.55F;
constexpr gfx::Rect mixed_line{4, 7, 12, 9};
constexpr float radio_dot = 4;

// --- Sliders and switches ---
constexpr float slider_thumb = 17;
constexpr float slider_groove = 5;
constexpr Shade groove{.light = hex(0xC7C7C7), .dark = hex(0x2B2B2B)};
constexpr Shade disabled_groove{.light = hex(0xDBDBDB), .dark = hex(0x303030)};
constexpr Shade thumb_line{.light = hex(0xC0C0C0), .dark = hex(0x242424)};
constexpr Shade disabled_thumb{.light = hex(0xFAFAFA), .dark = hex(0x3C3C3C)};
constexpr Shade disabled_thumb_line{.light = hex(0xD8D8D8),
                                    .dark = hex(0x282828)};
constexpr float tick_length = 4;
constexpr gfx::Size switch_area{52, 24};
constexpr gfx::Rect switch_track{1, 2, 51, 22};
constexpr float switch_thumb = 18;
constexpr Shade switch_off{.light = hex(0xCFCFCF), .dark = hex(0x5B5B5B)};
constexpr Shade switch_thumb_fill{.light = hex(0xFFFFFF),
                                  .dark = hex(0x353535)};
constexpr Shade switch_off_mark{.light = hex(0x8A8A8A), .dark = hex(0x353A47)};
constexpr Shade switch_on_mark{.light = hex(0xFFFFFF), .dark = hex(0x353A47)};
// the check mark's square of 16, and the cross
constexpr gfx::Rect switch_check{3, 4, 19, 20};
constexpr gfx::Rect switch_cross{38.5F, 9.5F, 43.5F, 14.5F};
constexpr float switch_cross_line = 1.5F;

// --- Text fields ---
constexpr float field_size = 31;
constexpr Shade field_line{.light = hex(0xBABABA), .dark = hex(0x292929)};
constexpr Shade disabled_field{.light = hex(0xFAFAFA), .dark = hex(0x3C3C3C)};
constexpr Shade disabled_field_line{.light = hex(0xD4D4D4),
                                    .dark = hex(0x2F2F2F)};
constexpr Shade invalid_field{.light = hex(0xFD8D88), .dark = hex(0xB1413B)};
constexpr float text_side_inset = 8;
// what widgets::TextView keeps above and below its line
constexpr float text_view_inset = 1;

// The height a text field's text view needs for one line.
float text_view_height(const text::TextSystem& system) {
  const text::FontHeight height = system.height(text::FontRole::plain);
  return std::ceil(height.ascent + height.descent + height.leading + 1) +
         (2 * text_view_inset);
}

bool is_on(ControlStateFlags flags) {
  return flags.has_any(ControlState::activated |
                       ControlState::partially_activated);
}

// The surface and the border of a control; what is empty is not drawn.
struct Box {
  std::optional<gfx::Color> fill;
  std::optional<gfx::Color> line;
};

Box disabled_button(const Palette& palette, ControlStateFlags flags) {
  if (is_on(flags)) {
    return {.fill = disabled_on.for_palette(palette),
            .line = disabled_on_line.for_palette(palette)};
  }
  if (flags.has(ControlState::flat)) {
    return {};
  }
  return {.fill = disabled_fill.for_palette(palette),
          .line = disabled_border.for_palette(palette)};
}

Box button_box(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return disabled_button(palette, flags);
  }
  const bool pressed = flags.has(ControlState::clicked) || is_on(flags);
  const bool hover = flags.has(ControlState::hover);
  if (flags.has(ControlState::default_button) &&
      !flags.has(ControlState::flat)) {
    gfx::Color fill = hover ? default_hover : default_fill;
    if (pressed) {
      fill = default_pressed;
    }
    return {.fill = fill, .line = fill};
  }
  if (pressed) {
    return {.fill = pressed_fill.for_palette(palette),
            .line = pressed_border.for_palette(palette)};
  }
  if (flags.has(ControlState::flat) && !hover) {
    return {};
  }
  return {.fill = hover ? hover_fill.for_palette(palette)
                        : palette.get(ColorRole::control_background),
          .line = palette.get(ColorRole::control_border)};
}

// The radii of a button: the theme's, or the ones the caller asks for; square
// where a side not in \a borders joins another button.
gfx::Radii button_radii(const std::optional<gfx::Radii>& radii,
                        BorderFlags borders) {
  if (!radii.has_value()) {
    return radii_of(corner_radius, borders);
  }
  const gfx::Radii joined = radii_of(1, borders);
  return {.tl = radii->tl * joined.tl,
          .tr = radii->tr * joined.tr,
          .br = radii->br * joined.br,
          .bl = radii->bl * joined.bl};
}

// A button in \a rect, which on return is the area inside its border.
void draw_frame(DrawContext& context, gfx::Rect& rect, const gfx::Radii& radii,
                ControlStateFlags flags, BorderFlags borders) {
  const Box box = button_box(context.palette, flags);
  if (has_area(rect) && box.line.has_value()) {
    draw_box(context.canvas, {.rect = rect, .radii = radii}, box.fill,
             *box.line, borders);
  }
  rect = inset_sides(rect, line_width, borders);
}

// The surface inside draw_frame()'s border once more, since NewGUI draws the
// two apart. \a radii are the button's outer ones.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  const gfx::Radii& radii, ControlStateFlags flags) {
  const Box box = button_box(context.palette, flags);
  if (has_area(rect) && box.fill.has_value()) {
    context.canvas.fill_rrect(
        {.rect = rect, .radii = inner_radii(radii, line_width)},
        {.color = *box.fill});
  }
  if (shows_focus(flags)) {
    // \a rect lies inside the border
    const float inset = focus_inset - line_width;
    draw_focus_frame(context, rect.inset_by_copy(inset, inset));
  }
}

// The color of an arrow on a control.
gfx::Color arrow_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? disabled_text.for_palette(palette)
                                           : arrow_shade.for_palette(palette);
}

// The arrow of a drop-down whose surface, inside its border, is \a rect.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const float x = rect.x1 + line_width - scaled(drop_down_inset, context.text);
  const float half = scaled(2 * arrow_half, context.text) / 2;
  if (x - half < rect.x0) {
    return;
  }
  draw_arrow(context.canvas, {x - half, rect.y0, x + half, rect.y1},
             ArrowDirection::down, arrow_color(context.palette, flags), half);
}

// A color of a check box, radio button or switch in a state.
gfx::Color in_state(const Palette& palette, const gfx::Color& color,
                    ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? over(color.with_alpha(disabled_opacity),
                    palette.get(ColorRole::panel_background))
             : color;
}

gfx::Color mark_color(const Palette& palette, ControlStateFlags flags) {
  return in_state(palette, palette.get(ColorRole::control_mark), flags);
}

// The box of a check box or radio button in the middle of \a rect, rounded by
// \a radius at the theme's size; gives the square of 16 it stands in.
gfx::Rect draw_mark_box(DrawContext& context, const gfx::Rect& rect,
                        float radius, ControlStateFlags flags) {
  const gfx::Rect square =
      square_in(rect, std::max(rect.width(), rect.height()));
  if (!has_area(square)) {
    return square;
  }
  const float unit = square.width() / mark_size;
  const Palette& palette = context.palette;
  const gfx::RRect box{
      .rect = square.inset_by_copy(mark_margin * unit, mark_margin * unit),
      .radii = gfx::Radii::uniform(radius * unit)};
  if (is_on(flags)) {
    context.canvas.fill_rrect(
        box, {.color = in_state(palette, accent_of(palette), flags)});
  } else {
    draw_box(context.canvas, box,
             in_state(palette, mark_fill.for_palette(palette), flags),
             in_state(palette, mark_line.for_palette(palette), flags));
  }
  return square;
}

// The groove of a slider, or a part of it.
void draw_groove(DrawContext& context, const gfx::Rect& rect,
                 const gfx::Color& fill) {
  if (has_area(rect)) {
    context.canvas.fill_rrect(capsule_of(rect), {.color = fill});
  }
}

// \a part, given at the size of switch_area, in the switch \a area.
gfx::Rect in_switch(const gfx::Rect& area, const gfx::Rect& part) {
  const float unit = area.height() / switch_area.h;
  return {area.x0 + (part.x0 * unit), area.y0 + (part.y0 * unit),
          area.x0 + (part.x1 * unit), area.y0 + (part.y1 * unit)};
}

// The surface of a text field in a state.
gfx::Color field_color(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return disabled_field.for_palette(palette);
  }
  return flags.has(ControlState::invalid)
             ? invalid_field.for_palette(palette)
             : palette.get(ColorRole::document_background);
}

}  // namespace

MintControlLook::MintControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo MintControlLook::info() const {
  // The theme shows the font of the desktop's settings, Ubuntu unless the user
  // chose another one.
  return {.id = mint_look_id,
          .display_name = "Mint-Y",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> MintControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<MintWindowDecorator>(text);
}

std::optional<Palette> MintControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return mint_palette(dark, accent);
}

// --- Labels ---

layout::Alignment MintControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float MintControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float MintControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in Mint's gray instead of the
// base's own.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given) {
    if (given.has(ControlState::disabled)) {
      color = disabled_text.for_palette(palette);
      flags = given & ~ControlStateFlags(ControlState::disabled);
    } else if (given.has(ControlState::default_button)) {
      color = highlighted_text.for_palette(palette);
    } else if (text_color != nullptr) {
      color = *text_color;
    }
  }

  [[nodiscard]] const gfx::Color* text_color() const {
    return color.has_value() ? &*color : nullptr;
  }

  ControlStateFlags flags;
  std::optional<gfx::Color> color;
};

// The focus of a check box or radio button: a dashed frame around its label,
// which begins at the left of \a rect and stands in the middle of its height.
void draw_label_focus(DrawContext& context, std::string_view label,
                      const gfx::Rect& rect) {
  constexpr float gap = 2;
  const text::FontHeight font = context.text.height(text::FontRole::plain);
  const float width =
      std::ceil(context.text.string_width(label, text::FontRole::plain));
  const float line = std::ceil(font.ascent + font.descent);
  const float top = std::floor((rect.y0 + rect.y1 - line) / 2);
  const gfx::Rect frame{rect.x0 - gap, std::max(rect.y0, top - line_width),
                        std::min(rect.x0 + width + gap, rect.x1),
                        std::min(rect.y1, top + line + line_width)};
  if (has_area(rect)) {
    draw_focus_frame(context, frame);
  }
}

}  // namespace

void MintControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::Rect rect, const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void MintControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::Rect rect, const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const layout::Alignment& alignment,
                                 const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void MintControlLook::draw_label(DrawContext& context, std::string_view label,
                                 const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const gfx::Point& where,
                                 const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void MintControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::ImageHandle icon, gfx::Rect rect,
                                 const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const layout::Alignment& alignment,
                                 const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.text_color());
  // Of the controls that draw their label this way only check boxes and radio
  // buttons have it at the left; buttons show the focus by their border.
  if (shows_focus(flags) &&
      alignment.horizontal == layout::HorizontalAlignment::left) {
    draw_label_focus(context, label, rect);
  }
}

// --- Sizes ---

Insets MintControlLook::frame_insets(const text::TextSystem& text,
                                     FrameType frame_type,
                                     ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
    case FrameType::menu_field:
    case FrameType::text_control:
    case FrameType::scroll_view:
    case FrameType::group:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets MintControlLook::background_insets(const text::TextSystem& text,
                                          BackgroundType background_type,
                                          ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(button_side_inset, text);
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.right = scaled(drop_down_room, text);
  }
  return insets;
}

std::optional<float> MintControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs, and the border of their page
  constexpr float tab_bar_height = 25;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text);
    case ControlKind::menu_field:
      return scaled(field_size, text);
    case ControlKind::text_control:
      // the line never lies on the border
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * line_width));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets MintControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(line_width, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets MintControlLook::mark_focus_insets(const text::TextSystem& text) const {
  // widgets::CheckBox puts its box this far from its top but its label in the
  // middle of its height, which is the font's and 7 pixels: the room centers
  // the box beside the label
  constexpr float label_room = 7;
  const text::FontHeight font = text.height(text::FontRole::plain);
  const float height = std::ceil(font.ascent + font.descent) + label_room;
  const float room =
      std::max(0.0F, std::floor((height - scaled(mark_size, text)) / 2));
  return {.left = mark_side_room,
          .top = room,
          .right = mark_side_room,
          .bottom = room};
}

text::FontRole MintControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> MintControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = line_width, .right = line_width, .bottom = line_width};
}

std::optional<gfx::Size> MintControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation /*orientation*/) const {
  const float side = scaled(slider_thumb, text);
  return gfx::Size{side, side};
}

gfx::Size MintControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void MintControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void MintControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), flags);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void MintControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), flags);
  if (has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void MintControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // widgets::MenuField leaves a pixel between the frame and its bar, which
  // draws the background: the frame's surface lies below both
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void MintControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  draw_surface(context, rect, button_radii(radii, ngui::look::all_borders),
               flags);
  if (popup_indicator && has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
}

void MintControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_surface(context, rect, button_radii(std::nullopt, borders), flags);
}

// --- Check boxes and radio buttons ---

void MintControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags) const {
  const gfx::Rect box = draw_mark_box(context, rect, check_radius, flags);
  rect = box;
  if (!has_area(box)) {
    return;
  }
  const gfx::Color mark = mark_color(context.palette, flags);
  if (flags.has(ControlState::partially_activated)) {
    const float unit = box.width() / mark_size;
    context.canvas.fill_rect(
        {box.x0 + (mixed_line.x0 * unit), box.y0 + (mixed_line.y0 * unit),
         box.x0 + (mixed_line.x1 * unit), box.y0 + (mixed_line.y1 * unit)},
        {.color = mark});
  } else if (flags.has(ControlState::activated)) {
    draw_check_mark(context.canvas, box, mark);
  }
}

void MintControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  const gfx::Rect box = draw_mark_box(context, rect, radio_radius, flags);
  rect = box;
  if (is_on(flags) && has_area(box)) {
    context.canvas.fill_ellipse(
        square_in(box, radio_dot * box.width() / mark_size),
        {.color = mark_color(context.palette, flags)});
  }
}

// --- Text fields ---

std::optional<gfx::Color> MintControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return field_color(palette, flags);
}

void MintControlLook::draw_text_control_border(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               BorderFlags borders) const {
  const Palette& palette = context.palette;
  gfx::Color line = field_line.for_palette(palette);
  if (flags.has(ControlState::disabled)) {
    line = disabled_field_line.for_palette(palette);
  } else if (flags.has(ControlState::invalid)) {
    line = palette.get(ColorRole::failure);
  } else if (shows_focus(flags)) {
    line = accent_of(palette);
  }
  draw_box(context.canvas,
           {.rect = rect, .radii = radii_of(corner_radius, borders)},
           field_color(palette, flags), line, borders);
  rect = inset_sides(rect, line_width, borders);
}

void MintControlLook::draw_spinner_button(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags,
                                          BorderFlags borders) const {
  if (!has_area(rect)) {
    return;
  }
  // a button's surface up to the field's border, with a line at its left; the
  // focus is the field's
  const Palette& palette = context.palette;
  ControlStateFlags surface =
      flags & (ControlStateFlags(ControlState::disabled) | ControlState::hover |
               ControlState::clicked);
  if (is_on(flags)) {
    // NewGUI's spinner says activated for a button the mouse holds
    surface |= ControlState::clicked;
  }
  const Box box = button_box(palette, surface);
  context.canvas.fill_rrect(
      {.rect = rect,
       .radii = inner_radii(radii_of(corner_radius, borders), line_width)},
      {.color = box.fill.value_or(palette.get(ColorRole::control_background))});
  gfx::Rect inside = rect;
  draw_lines(
      context.canvas, inside,
      (flags.has(ControlState::disabled) ? disabled_border : border_shade)
          .for_palette(palette),
      Border::left);
  rect = square_in(inside, std::min({scaled(spinner_sign, context.text),
                                     inside.width(), inside.height()}));
}

std::optional<gfx::Color> MintControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the theme keeps the selection's color without the focus
  return accent_of(palette);
}

// --- Sliders ---

gfx::Color MintControlLook::slider_bar_color(const Palette& palette,
                                             const gfx::Color& /*base*/) const {
  return groove.for_palette(palette);
}

void MintControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_groove, orientation);
  if (!has_area(bar)) {
    return;
  }
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  draw_groove(
      context, bar,
      disabled ? disabled_groove.for_palette(palette) : right_fill_color);
  // widgets::Slider gives another color for the part before the thumb only
  // when the application asked for one; the theme always fills it
  gfx::Color done = left_fill_color == right_fill_color ? accent_of(palette)
                                                        : left_fill_color;
  if (disabled) {
    done = over(done.with_alpha(disabled_opacity),
                disabled_groove.for_palette(palette));
  }
  const float scale =
      std::isfinite(slider_scale) ? std::clamp(slider_scale, 0.0F, 1.0F) : 0;
  gfx::Rect before = bar;
  if (orientation == layout::Orientation::horizontal) {
    before.x1 = bar.x0 + (bar.width() * scale);
  } else {
    before.y0 = bar.y1 - (bar.height() * scale);
  }
  if (!has_area(before)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.save();
  canvas.clip_rect(before);
  draw_groove(context, bar, done);
  canvas.restore();
}

void MintControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                      const gfx::Color& /*base*/,
                                      gfx::Color fill_color,
                                      ControlStateFlags flags,
                                      layout::Orientation orientation) const {
  draw_groove(context, band_of(rect, slider_groove, orientation),
              flags.has(ControlState::disabled)
                  ? disabled_groove.for_palette(context.palette)
                  : fill_color);
}

void MintControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  const gfx::Rect circle =
      square_in(rect, std::max(rect.width(), rect.height()));
  if (!has_area(circle)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Color fill = palette.get(ColorRole::control_background);
  gfx::Color line = thumb_line.for_palette(palette);
  if (flags.has(ControlState::disabled)) {
    fill = disabled_thumb.for_palette(palette);
    line = disabled_thumb_line.for_palette(palette);
  } else if (flags.has(ControlState::clicked)) {
    fill = line = accent_of(palette);
  }
  draw_box(context.canvas, capsule_of(circle), fill, line);
  if (shows_focus(flags)) {
    constexpr float inset = 3;
    const gfx::Rect ring = circle.inset_by_copy(inset, inset);
    context.canvas.fill_ring(
        capsule_of(ring),
        capsule_of(ring.inset_by_copy(line_width, line_width)),
        {.color = accent_of(palette)});
  }
}

void MintControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void MintControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void MintControlLook::draw_slider_hash_marks(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    std::int32_t count, HashMarkLocation location, ControlStateFlags flags,
    layout::Orientation orientation) const {
  // \a rect is the bar with the marks' length on either side
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const float start = horizontal ? rect.x0 : rect.y0;
  const float length = (horizontal ? rect.width() : rect.height()) - line_width;
  if (!has_area(rect) || !(length > 0) || !std::isfinite(length)) {
    return;
  }
  // at least the two ends, at most every other pixel: the application's count
  // is unbounded
  constexpr float most = 4096;
  const auto fit =
      static_cast<std::int32_t>(std::min(std::floor(length / 2) + 1, most));
  const std::int32_t marks =
      std::clamp(count, std::int32_t{2}, std::max(fit, std::int32_t{2}));
  const float step = length / static_cast<float>(marks - 1);
  const gfx::Color color =
      (flags.has(ControlState::disabled) ? disabled_groove : groove)
          .for_palette(context.palette);
  const auto draw_row = [&](float across) {
    for (std::int32_t i = 0; i < marks; i++) {
      const float along = std::round(start + (static_cast<float>(i) * step));
      context.canvas.fill_rect(
          horizontal ? gfx::Rect{along, across, along + line_width,
                                 across + tick_length}
                     : gfx::Rect{across, along, across + tick_length,
                                 along + line_width},
          {.color = color});
    }
  };
  const auto has = [location](HashMarkLocation wanted) {
    return (static_cast<std::uint32_t>(location) &
            static_cast<std::uint32_t>(wanted)) != 0;
  };
  if (has(HashMarkLocation::top_or_left)) {
    draw_row(horizontal ? rect.y0 : rect.x0);
  }
  if (has(HashMarkLocation::bottom_or_right)) {
    draw_row((horizontal ? rect.y1 : rect.x1) - tick_length);
  }
}

// --- Switches ---

void MintControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                  const gfx::Color& /*base*/,
                                  ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const bool on = flags.has(ControlState::activated);
  const auto shade = [&](const Shade& given) {
    return in_state(palette, given.for_palette(palette), flags);
  };
  const gfx::Rect track = in_switch(rect, switch_track);
  canvas.fill_rrect(capsule_of(track),
                    {.color = on ? in_state(palette, accent_of(palette), flags)
                                 : shade(switch_off)});
  if (on) {
    draw_check_mark(canvas, in_switch(rect, switch_check),
                    shade(switch_on_mark));
  } else {
    draw_cross(canvas, in_switch(rect, switch_cross),
               switch_cross_line * rect.height() / switch_area.h,
               shade(switch_off_mark));
  }
  const float inset = (switch_track.height() - switch_thumb) / 2;
  const float x =
      on ? switch_track.x1 - inset - switch_thumb : switch_track.x0 + inset;
  const float y = switch_track.y0 + inset;
  canvas.fill_ellipse(
      in_switch(rect, {x, y, x + switch_thumb, y + switch_thumb}),
      {.color = shade(switch_thumb_fill)});
  if (shows_focus(flags)) {
    draw_focus_frame(context, rect);
  }
}

// --- Arrows ---

void MintControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ArrowDirection direction,
                                       ControlStateFlags flags,
                                       float /*tint*/) const {
  // the theme draws every arrow in the text's color, not in a tint of what
  // lies below it
  draw_arrow(context.canvas, rect, direction,
             arrow_color(context.palette, flags),
             scaled(2 * arrow_half, context.text) / 2);
}

}  // namespace mintlook::details

namespace mintlook {

std::shared_ptr<const ngui::look::ControlLook> create_mint_look() {
  return std::make_shared<const details::MintControlLook>();
}

std::expected<void, ngui::Error> register_mint_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(mint_look_id), create_mint_look);
}

}  // namespace mintlook
