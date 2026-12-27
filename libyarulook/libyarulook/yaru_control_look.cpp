// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libyarulook/private/yaru_control_look.hpp>

#include <libyarulook/private/yaru_colors.hpp>
#include <libyarulook/private/yaru_drawing.hpp>
#include <libyarulook/private/yaru_window_decorator.hpp>
#include <libyarulook/yaru_look.hpp>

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

// The controls of the Yaru look: labels, buttons, check boxes, text fields,
// sliders and switches. Menus and lists are in yaru_control_look_lists.cpp,
// tabs, frames and bars in yaru_control_look_containers.cpp. All sizes and
// colors: docs/yaru-measurements.md.

namespace yarulook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float control_size = 34;  // buttons, drop-downs, text fields
constexpr float control_radius = 6;
constexpr float button_side_inset = 4.5F;
// a spinner's buttons, inside its field
constexpr float spinner_line_opacity = 0.3F;
constexpr float spinner_sign = 16;
constexpr Shade spinner_hover{.light = hex(0xEDEDED), .dark = hex(0x202020)};
constexpr gfx::Color spinner_pressed = hex(0x000000, 0.1F);
constexpr Shade button_fill{.light = hex(0xFFFFFF), .dark = hex(0x3C3C3C)};
constexpr Shade button_hover{.light = hex(0xFAFAFA), .dark = hex(0x414141)};
constexpr Shade button_pressed{.light = hex(0xDBDBDB), .dark = hex(0x1B1B1B)};
constexpr Shade button_disabled_on{.light = hex(0xEBEBEB),
                                   .dark = hex(0x1B1B1B)};
constexpr Shade flat_hover{.light = hex(0xDBDBDB), .dark = hex(0x2F2F2F)};
constexpr Shade flat_pressed{.light = hex(0xCCCCCC), .dark = hex(0x252525)};
// the suggested button, green whatever the accent is
constexpr Shade default_fill{.light = hex(0x11A428), .dark = hex(0x0E7F1F)};
constexpr Shade default_border{.light = hex(0x073F0F), .dark = hex(0x021104)};
constexpr Shade default_hover{.light = hex(0x0F9223), .dark = hex(0x0E8921)};
constexpr Shade default_hover_border{.light = hex(0x095615),
                                     .dark = hex(0x04280A)};
constexpr Shade default_pressed{.light = hex(0x0A5B16), .dark = hex(0x074310)};
constexpr gfx::Color on_accent = hex(0xFFFFFF);
constexpr Shade default_focus{.light = hex(0xFFFFFF, 0.8F),
                              .dark = hex(0xFFFFFF, 0.3F)};
// a drop-down's triangle: its middle from the control's right edge
constexpr float drop_down_inset = 17.5F;
constexpr float drop_down_room = 28;

// --- Check boxes and radio buttons ---
constexpr float mark_size = 16;
constexpr float check_radius = 3;
constexpr Shade mark_off{.light = hex(0xFFFFFF), .dark = hex(0x393939)};
constexpr Shade mark_off_border{.light = hex(0xBDBDBD), .dark = hex(0x000000)};
constexpr Shade mark_off_hover{.light = hex(0xF5F5F5), .dark = hex(0x3E3E3E)};
constexpr Shade mark_off_pressed{.light = hex(0xBDBDBD), .dark = hex(0x1B1B1B)};
constexpr gfx::Color mark_shadow = hex(0x000000, 0.05F);
constexpr gfx::Rect mixed_bar{4, 7, 12, 9};
constexpr float radio_dot = 6;

// --- Sliders and switches ---
constexpr float slider_thickness = 4;
constexpr float slider_thumb = 20;
constexpr gfx::Color thumb_fill = hex(0xFCFCFC);
constexpr gfx::Color thumb_hover = hex(0xFFFFFF);
constexpr gfx::Color thumb_edge = hex(0x000000, 0.2F);
constexpr gfx::Color thumb_drop = hex(0x000000, 0.1F);
constexpr Shade disabled_knob{.light = hex(0xFCFCFC), .dark = hex(0xC9C9C9)};
constexpr float tick_length = 6;
constexpr float tick_opacity = 0.55F;
constexpr gfx::Size switch_track{50, 26};
constexpr float switch_inset = 2;
constexpr Shade switch_off{.light = hex(0xCCCCCC), .dark = hex(0x4A4A4A)};
constexpr Shade switch_disabled{.light = hex(0xE6E6E6), .dark = hex(0x3D3D3D)};
constexpr Shadow knob_shadow{
    .drop = 2, .blur = 2, .spread = 0, .opacity = 0.1F};

// --- Text fields ---
constexpr float text_side_inset = 9;
// what widgets::TextView keeps above and below its line
constexpr float text_view_inset = 1;

// The height a text field's text view needs for one line.
float text_view_height(const text::TextSystem& system) {
  const text::FontHeight height = system.height(text::FontRole::plain);
  return std::ceil(height.ascent + height.descent + height.leading + 1) +
         (2 * text_view_inset);
}

bool is_pressed(ControlStateFlags flags) {
  return flags.has_any(ControlState::clicked | ControlState::activated |
                       ControlState::partially_activated);
}

// The colors of a button's surface and border; none for a flat button at rest.
struct ButtonColors {
  gfx::Color fill;
  gfx::Color border;
};

std::optional<ButtonColors> button_colors(const Palette& palette,
                                          ControlStateFlags flags) {
  const auto of = [&palette](const Shade& fill, const Shade& border) {
    return ButtonColors{.fill = fill.for_palette(palette),
                        .border = border.for_palette(palette)};
  };
  const bool pressed = is_pressed(flags);
  const bool hover = flags.has(ControlState::hover);
  if (flags.has(ControlState::disabled)) {
    if (flags.has(ControlState::flat) && !pressed) {
      return std::nullopt;
    }
    return of(pressed ? button_disabled_on : disabled_fill, border_shade);
  }
  if (flags.has(ControlState::flat)) {
    if (pressed) {
      return of(flat_pressed, flat_pressed);
    }
    return hover ? std::optional(of(flat_hover, flat_hover)) : std::nullopt;
  }
  if (flags.has(ControlState::default_button)) {
    if (pressed) {
      return of(default_pressed, default_hover_border);
    }
    return hover ? of(default_hover, default_hover_border)
                 : of(default_fill, default_border);
  }
  if (pressed) {
    return of(button_pressed, border_shade);
  }
  return of(hover ? button_hover : button_fill, border_shade);
}

bool shows_focus(ControlStateFlags flags) {
  return flags.has(ControlState::focused) && !flags.has(ControlState::disabled);
}

// Takes the focus from a state.
constexpr ControlStateFlags unfocused{ControlState::focused};

gfx::Color button_focus(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::default_button)
             ? default_focus.for_palette(palette)
             : focus_color(palette);
}

// The radii of a button: the theme's, or the ones the caller asks for; square
// where a side not in \a borders joins another button.
gfx::Radii button_radii(const std::optional<gfx::Radii>& radii,
                        BorderFlags borders) {
  gfx::Radii corners = radii.value_or(gfx::Radii::uniform(control_radius));
  if (!borders.has(Border::left)) {
    corners.tl = corners.bl = 0;
  }
  if (!borders.has(Border::right)) {
    corners.tr = corners.br = 0;
  }
  if (!borders.has(Border::top)) {
    corners.tl = corners.tr = 0;
  }
  if (!borders.has(Border::bottom)) {
    corners.bl = corners.br = 0;
  }
  return corners;
}

// The ring of a button between \a outer and the area \a width inside it.
void fill_border(gfx::Canvas& canvas, const gfx::RRect& outer, float width,
                 BorderFlags borders, const gfx::Color& color) {
  const gfx::Rect inner = inset_sides(outer.rect, width, borders);
  if (!has_area(outer.rect)) {
    return;
  }
  if (!has_area(inner)) {
    canvas.fill_rrect(outer, {.color = color});
    return;
  }
  canvas.fill_ring(outer,
                   {.rect = inner, .radii = inner_radii(outer.radii, width)},
                   {.color = color});
}

// The button's border in \a rect, which shrinks by it, with the outer half of
// the focus ring over it.
void draw_frame(DrawContext& context, gfx::Rect& rect, const gfx::Radii& radii,
                ControlStateFlags flags, BorderFlags borders) {
  const gfx::RRect outer{.rect = rect, .radii = radii};
  if (const auto colors = button_colors(context.palette, flags)) {
    fill_border(context.canvas, outer, line_width, borders, colors->border);
  }
  if (shows_focus(flags)) {
    fill_border(context.canvas, outer, line_width, borders,
                button_focus(context.palette, flags));
  }
  rect = inset_sides(rect, line_width, borders);
}

// The button's surface inside its border, with the inner half of the focus
// ring over it. \a radii are the button's outer ones.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  const gfx::Radii& radii, ControlStateFlags flags,
                  BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::RRect surface{.rect = rect,
                           .radii = inner_radii(radii, line_width)};
  if (const auto colors = button_colors(context.palette, flags)) {
    context.canvas.fill_rrect(surface, {.color = colors->fill});
  }
  if (shows_focus(flags)) {
    fill_border(context.canvas, surface, focus_width - line_width, borders,
                button_focus(context.palette, flags));
  }
}

// The triangle of a drop-down whose surface is \a rect.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const Palette& palette = context.palette;
  gfx::Color color = palette.get(ColorRole::control_text);
  if (flags.has(ControlState::disabled)) {
    color = disabled_text.for_palette(palette);
  } else if (flags.has(ControlState::default_button)) {
    color = on_accent;
  }
  const float x = rect.x1 + line_width - scaled(drop_down_inset, context.text);
  const float half = scaled(icon_size, context.text) / 2;
  if (x - half < rect.x0) {
    return;
  }
  draw_triangle(context.canvas, {x - half, rect.y0, x + half, rect.y1},
                ArrowDirection::down, color, 2 * half);
}

// The colors of a check box or radio button.
struct MarkColors {
  gfx::Color fill;
  gfx::Color border;
  gfx::Color mark;
};

MarkColors mark_colors(const Palette& palette, ControlStateFlags flags,
                       bool on) {
  if (flags.has(ControlState::disabled)) {
    return {.fill = disabled_fill.for_palette(palette),
            .border = border_shade.for_palette(palette),
            .mark = disabled_text.for_palette(palette)};
  }
  const bool pressed = flags.has(ControlState::clicked);
  const bool hover = flags.has(ControlState::hover);
  if (on) {
    gfx::Color fill = palette.get(ColorRole::control_mark);
    if (pressed) {
      fill = mark_pressed_tone.of(accent_of(palette), palette.is_dark());
    } else if (hover) {
      fill = mark_hover_tone.of(accent_of(palette), palette.is_dark());
    }
    return {.fill = fill, .border = fill, .mark = on_accent};
  }
  Shade fill = hover ? mark_off_hover : mark_off;
  if (pressed) {
    fill = mark_off_pressed;
  }
  return {.fill = fill.for_palette(palette),
          .border = mark_off_border.for_palette(palette),
          .mark = on_accent};
}

bool is_on(ControlStateFlags flags) {
  return flags.has_any(ControlState::activated |
                       ControlState::partially_activated);
}

// The box of a check box or radio button in the middle of \a rect, rounded by
// \a radius at the theme's size; gives the box.
gfx::Rect draw_mark_box(DrawContext& context, const gfx::Rect& rect,
                        float radius, ControlStateFlags flags,
                        const MarkColors& colors) {
  const gfx::Rect box = square_in(rect, std::max(rect.width(), rect.height()));
  if (!has_area(box)) {
    return box;
  }
  gfx::Canvas& canvas = context.canvas;
  const float corner = radius * box.width() / mark_size;
  const auto shape = [&box, corner](float out) {
    return gfx::RRect{
        .rect = box.inset_by_copy(-out, -out),
        .radii = gfx::Radii::uniform(std::max(0.0F, corner + out))};
  };
  if (!flags.has(ControlState::disabled)) {
    gfx::RRect below = shape(0);
    below.rect.y0 += line_width;
    below.rect.y1 += line_width;
    canvas.fill_rrect(below, {.color = mark_shadow});
  }
  canvas.fill_rrect(shape(0), {.color = colors.border});
  if (const gfx::RRect inner = shape(-line_width); has_area(inner.rect)) {
    canvas.fill_rrect(inner, {.color = colors.fill});
  }
  if (shows_focus(flags)) {
    canvas.fill_ring(shape(focus_width), shape(0),
                     {.color = focus_color(context.palette)});
  }
  return box;
}

}  // namespace

YaruControlLook::YaruControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo YaruControlLook::info() const {
  // The fonts stay NewGUI's: the desktop's Ubuntu Sans is not among those
  // NewGUI brings.
  return {.id = yaru_look_id,
          .display_name = "Yaru",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {}};
}

std::unique_ptr<WindowDecorator> YaruControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<YaruWindowDecorator>(text);
}

std::optional<Palette> YaruControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return yaru_palette(dark, accent);
}

// --- Labels ---

layout::Alignment YaruControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float YaruControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float YaruControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in Yaru's gray instead of the
// base's own, white on the default button.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given) {
    if (given.has(ControlState::disabled)) {
      color = disabled_text.for_palette(palette);
      flags = given & ~ControlStateFlags(ControlState::disabled);
    } else if (given.has(ControlState::default_button)) {
      color = on_accent;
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

}  // namespace

void YaruControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::Rect rect, const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void YaruControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::Rect rect, const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const layout::Alignment& alignment,
                                 const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void YaruControlLook::draw_label(DrawContext& context, std::string_view label,
                                 const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const gfx::Point& where,
                                 const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void YaruControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::ImageHandle icon, gfx::Rect rect,
                                 const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const layout::Alignment& alignment,
                                 const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.text_color());
}

// --- Sizes ---

Insets YaruControlLook::frame_insets(const text::TextSystem& text,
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
      return even(line_width);
    case FrameType::group:
      // clear of the rounded corners
      return even(4);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets YaruControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> YaruControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the header of a notebook, less the row it shares with its page
  constexpr float tab_bar_height = 37;
  switch (kind) {
    case ControlKind::button:
    case ControlKind::menu_field:
      return scaled(control_size, text);
    case ControlKind::text_control:
      // the line never lies under the focus ring
      return std::max(scaled(control_size, text),
                      text_view_height(text) + (2 * focus_width));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets YaruControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(control_size);
  const float room =
      std::max(focus_width, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets YaruControlLook::mark_focus_insets(const text::TextSystem& text) const {
  // widgets::CheckBox puts its box this far from its top but its label in the
  // middle of its height, which is the font's and 7 pixels: the room centers
  // the box beside the label
  constexpr float label_room = 7;
  const text::FontHeight font = text.height(text::FontRole::plain);
  const float height = std::ceil(font.ascent + font.descent) + label_room;
  const float room =
      std::max(focus_width, std::floor((height - scaled(mark_size, text)) / 2));
  return {
      .left = focus_width, .top = room, .right = focus_width, .bottom = room};
}

std::optional<gfx::Color> YaruControlLook::group_background(
    const Palette& palette) const {
  // The window's color, so that nothing is filled to see. With it
  // widgets::GroupBox asks for the label's place (group_label_insets()) and
  // puts its content clear of the rounded corners (frame_insets()).
  return palette.get(ColorRole::panel_background);
}

std::optional<Insets> YaruControlLook::group_label_insets(
    const text::TextSystem& /*text*/) const {
  // the theme's margin of 4 around the label, inside the border
  constexpr float margin = 4;
  return Insets{.left = line_width + margin,
                .top = line_width + margin,
                .right = line_width + margin,
                .bottom = margin};
}

std::optional<Insets> YaruControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = line_width, .right = line_width, .bottom = line_width};
}

std::optional<gfx::Size> YaruControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation /*orientation*/) const {
  const float side = scaled(slider_thumb, text);
  return gfx::Size{side, side};
}

gfx::Size YaruControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_track.w, text), scaled(switch_track.h, text)};
}

// --- Buttons and drop-downs ---

void YaruControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void YaruControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), flags, borders);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void YaruControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), flags, borders);
  if (has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void YaruControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // widgets::MenuField leaves a pixel between the frame and its bar, which
  // draws the background: the frame fills it and draws the whole focus ring
  const gfx::Rect outer = rect;
  const gfx::Radii corners = button_radii(radii, borders);
  draw_frame(context, rect, corners, flags & ~unfocused, borders);
  draw_surface(context, rect, corners, flags & ~unfocused, borders);
  if (shows_focus(flags)) {
    fill_border(context.canvas, {.rect = outer, .radii = corners}, focus_width,
                borders, button_focus(context.palette, flags));
  }
}

void YaruControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  draw_surface(context, rect, button_radii(radii, ngui::look::all_borders),
               flags & ~unfocused, ngui::look::all_borders);
  if (popup_indicator && has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
}

void YaruControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_surface(context, rect, button_radii(std::nullopt, borders), flags,
               borders);
}

// --- Check boxes and radio buttons ---

void YaruControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags) const {
  const MarkColors colors = mark_colors(context.palette, flags, is_on(flags));
  const gfx::Rect box =
      draw_mark_box(context, rect, check_radius, flags, colors);
  rect = box;
  if (!has_area(box)) {
    return;
  }
  if (flags.has(ControlState::partially_activated)) {
    const float unit = box.width() / mark_size;
    context.canvas.fill_rect(
        {box.x0 + (mixed_bar.x0 * unit), box.y0 + (mixed_bar.y0 * unit),
         box.x0 + (mixed_bar.x1 * unit), box.y0 + (mixed_bar.y1 * unit)},
        {.color = colors.mark});
  } else if (flags.has(ControlState::activated)) {
    draw_check_mark(context.canvas, box, colors.mark);
  }
}

void YaruControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  const MarkColors colors = mark_colors(context.palette, flags, is_on(flags));
  const gfx::Rect box =
      draw_mark_box(context, rect, mark_size / 2, flags, colors);
  rect = box;
  if (is_on(flags) && has_area(box)) {
    context.canvas.fill_ellipse(
        square_in(box, radio_dot * box.width() / mark_size),
        {.color = colors.mark});
  }
}

// --- Text fields ---

void YaruControlLook::draw_text_control_border(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               BorderFlags borders) const {
  const gfx::Rect inner = inset_sides(rect, line_width, borders);
  if (!has_area(rect) || !has_area(inner)) {
    rect = inner;
    return;
  }
  const Palette& palette = context.palette;
  const gfx::Radii radii = button_radii(std::nullopt, borders);
  const bool disabled = flags.has(ControlState::disabled);
  context.canvas.fill_rrect(
      {.rect = inner, .radii = inner_radii(radii, line_width)},
      {.color = disabled ? disabled_fill.for_palette(palette)
                         : palette.get(ColorRole::document_background)});
  const gfx::RRect outer{.rect = rect, .radii = radii};
  const bool invalid = flags.has(ControlState::invalid) && !disabled;
  fill_border(context.canvas, outer, line_width, borders,
              invalid ? palette.get(ColorRole::failure)
                      : border_shade.for_palette(palette));
  if (shows_focus(flags)) {
    fill_border(context.canvas, outer, focus_width, borders,
                invalid
                    ? palette.get(ColorRole::failure).with_alpha(focus_opacity)
                    : focus_color(palette));
  }
  rect = inner;
}

void YaruControlLook::draw_spinner_button(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags,
                                          BorderFlags borders) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  // The button lies inside the field's border, in the round of its corners,
  // and leaves out the field's focus ring, which shows through its view.
  const float ring = shows_focus(flags) ? focus_width - line_width : 0;
  const gfx::Rect area = inset_sides(rect, ring, borders);
  if (!has_area(area)) {
    return;
  }
  const gfx::RRect surface{
      .rect = area,
      .radii =
          inner_radii(button_radii(std::nullopt, borders), line_width + ring)};
  if (!flags.has(ControlState::disabled)) {
    if (is_pressed(flags)) {
      canvas.fill_rrect(surface, {.color = spinner_pressed});
    } else if (flags.has(ControlState::hover)) {
      canvas.fill_rrect(surface, {.color = spinner_hover.for_palette(palette)});
    }
  }
  canvas.fill_rect(
      {area.x0, area.y0, std::min(area.x0 + line_width, area.x1), area.y1},
      {.color =
           border_shade.for_palette(palette).with_alpha(spinner_line_opacity)});
  rect = square_in(rect, std::min({scaled(spinner_sign, context.text),
                                   rect.width(), rect.height()}));
}

std::optional<gfx::Color> YaruControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags flags) const {
  // translucent in the theme, over the field's background
  constexpr gfx::Color unfocused = hex(0x858585, 0.5F);
  const gfx::Color selection =
      flags.has(ControlState::focused)
          ? accent_of(palette).with_alpha(palette.is_dark() ? 0.8F : 0.3F)
          : unfocused;
  return over(selection, palette.get(ColorRole::document_background));
}

// --- Sliders ---

gfx::Color YaruControlLook::slider_bar_color(const Palette& palette,
                                             const gfx::Color& /*base*/) const {
  return trough.for_palette(palette);
}

void YaruControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_thickness, orientation);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  if (flags.has(ControlState::disabled)) {
    // an outline without a filled part
    canvas.fill_rrect(capsule_of(bar),
                      {.color = border_shade.for_palette(context.palette)});
    if (const gfx::Rect inner = bar.inset_by_copy(line_width, line_width);
        has_area(inner)) {
      canvas.fill_rrect(capsule_of(inner),
                        {.color = disabled_fill.for_palette(context.palette)});
    }
    return;
  }
  canvas.fill_rrect(capsule_of(bar), {.color = right_fill_color});
  // widgets::Slider gives another color for the part before the thumb only
  // when the application asked for one; the theme always fills it
  if (left_fill_color == right_fill_color) {
    left_fill_color = accent_of(context.palette);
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
  canvas.save();
  canvas.clip_rect(before);
  canvas.fill_rrect(capsule_of(bar), {.color = left_fill_color});
  canvas.restore();
}

void YaruControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                      const gfx::Color& /*base*/,
                                      gfx::Color fill_color,
                                      ControlStateFlags /*flags*/,
                                      layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_thickness, orientation);
  if (has_area(bar)) {
    context.canvas.fill_rrect(capsule_of(bar), {.color = fill_color});
  }
}

void YaruControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  const gfx::Rect circle =
      square_in(rect, std::max(rect.width(), rect.height()));
  if (!has_area(circle)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  const bool pressed = !disabled && flags.has(ControlState::clicked);
  if (!disabled) {
    canvas.fill_ellipse({circle.x0, circle.y0 + 1, circle.x1, circle.y1 + 1},
                        {.color = thumb_drop});
  }
  gfx::Color fill = flags.has(ControlState::hover) ? thumb_hover : thumb_fill;
  if (disabled) {
    fill = disabled_knob.for_palette(palette);
  }
  canvas.fill_ellipse(circle, {.color = fill});
  // the edge is black over the thumb; on dark windows it does not show
  if (pressed || !palette.is_dark()) {
    if (const gfx::Rect inner = circle.inset_by_copy(line_width, line_width);
        has_area(inner)) {
      canvas.fill_ring(
          capsule_of(circle), capsule_of(inner),
          {.color = pressed ? slider_pressed_tone.of(accent_of(palette),
                                                     palette.is_dark())
                            : thumb_edge});
    }
  }
  if (shows_focus(flags)) {
    canvas.fill_ring(
        capsule_of(circle.inset_by_copy(-focus_width, -focus_width)),
        capsule_of(circle), {.color = focus_color(palette)});
  }
}

void YaruControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void YaruControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void YaruControlLook::draw_slider_hash_marks(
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
  gfx::Color color = flags.has(ControlState::disabled)
                         ? disabled_text.for_palette(context.palette)
                         : context.palette.get(ColorRole::panel_text);
  color = color.with_alpha(tick_opacity);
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

void YaruControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                  const gfx::Color& /*base*/,
                                  ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Color track = switch_off.for_palette(palette);
  if (disabled) {
    track = switch_disabled.for_palette(palette);
  } else if (on) {
    track = palette.get(ColorRole::control_mark);
  }
  const gfx::RRect shape = capsule_of(rect);
  canvas.fill_rrect(shape, {.color = track});
  const gfx::Rect room = rect.inset_by_copy(switch_inset, switch_inset);
  if (has_area(room)) {
    const float side = std::min(room.width(), room.height());
    const float x = on ? room.x1 - side : room.x0;
    const gfx::Rect knob{x, room.y0, x + side, room.y0 + side};
    canvas.save();
    canvas.clip_rrect(shape);
    draw_shadow(canvas, capsule_of(knob), knob_shadow);
    canvas.restore();
    gfx::Color fill = flags.has(ControlState::hover) ? thumb_hover : thumb_fill;
    if (disabled) {
      fill = disabled_knob.for_palette(palette);
    }
    canvas.fill_ellipse(knob, {.color = fill});
  }
  if (shows_focus(flags)) {
    fill_border(canvas, shape, focus_width, ngui::look::all_borders,
                focus_color(palette));
  }
}

// --- Arrows ---

void YaruControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ArrowDirection direction,
                                       ControlStateFlags flags,
                                       float /*tint*/) const {
  // the theme draws every arrow in the text's color, not in a tint of what
  // lies below it
  draw_triangle(context.canvas, rect, direction,
                flags.has(ControlState::disabled)
                    ? disabled_text.for_palette(context.palette)
                    : context.palette.get(ColorRole::control_text),
                scaled(icon_size, context.text));
}

}  // namespace yarulook::details

namespace yarulook {

std::shared_ptr<const ngui::look::ControlLook> create_yaru_look() {
  return std::make_shared<const details::YaruControlLook>();
}

std::expected<void, ngui::Error> register_yaru_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(yaru_look_id), create_yaru_look);
}

}  // namespace yarulook
