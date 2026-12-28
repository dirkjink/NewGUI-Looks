// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libukuilook/private/ukui_control_look.hpp>

#include <libukuilook/private/ukui_colors.hpp>
#include <libukuilook/private/ukui_drawing.hpp>
#include <libukuilook/private/ukui_window_decorator.hpp>
#include <libukuilook/ukui_look.hpp>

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

// The controls of the look UKUI: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/ukui-look.md.

namespace ukuilook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 36;
constexpr float button_side_inset = 13;
// The arrow of a drop-down: its middle from the button's right edge, and the
// room for it
constexpr float drop_down_inset = 17;
constexpr float drop_down_room = 30;
constexpr float drop_down_text = 8;

// --- Check boxes and radio buttons ---
constexpr float check_radius = 4;
constexpr float mark_room = 4;
constexpr float mark_ring_radius = 8;
// How far the surface keeps from its square, and how much darker (in the dark
// variant lighter) the line around an empty one is
struct MarkEdge {
  float inset = 0;
  float veil = 0;
};
constexpr MarkEdge check_edge{.inset = 0, .veil = 0.055F};
constexpr MarkEdge radio_edge{.inset = 0.8F, .veil = 0.08F};
constexpr gfx::Size bar_size{8, 1.2F};
constexpr float radio_dot = 5;
constexpr float radio_dot_hover = 7;

// --- Sliders ---
constexpr float slider_thumb = 18;
constexpr float slider_dot = 10;
constexpr float slider_groove = 4;
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{44, 22};
constexpr float switch_room = 4;
constexpr float switch_thumb = 16;
constexpr float switch_thumb_inset = 4;

// --- Text fields ---
constexpr float field_size = 36;
constexpr Shade field_hover{.light = hex(0xDCDCDC), .dark = hex(0x545454)};
constexpr Shade field_disabled{.light = hex(0xEEEEEE), .dark = hex(0x3C3C3C)};
constexpr float text_side_inset = 6;
constexpr float spinner_sign = 16;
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

// Whether the mouse holds a button. widgets::Button says only that it is on,
// as one that stays on does: under the mouse it is taken as held.
bool is_held(ControlStateFlags flags) {
  return flags.has(ControlState::clicked) ||
         (is_on(flags) && flags.has(ControlState::hover));
}

// The theme's gray over the window, at \a strength.
gfx::Color gray_face(const Palette& palette, float strength) {
  return veiled(palette.get(ColorRole::panel_background), palette, strength);
}

// How strong the veil over a surface is in a state, \a rest at rest.
float veil_of(ControlStateFlags flags, float rest) {
  if (is_held(flags)) {
    return veil_pressed;
  }
  return flags.has(ControlState::hover) ? veil_hover : rest;
}

// The accent as a surface: darker (in the dark variant lighter) under the
// mouse and while it is held.
gfx::Color accent_face(const Palette& palette, ControlStateFlags flags,
                       bool held) {
  const gfx::Color accent = accent_of(palette);
  if (flags.has(ControlState::disabled)) {
    return faded(palette, accent);
  }
  if (held) {
    return veiled(accent, palette, veil_pressed);
  }
  // half as strong as on gray
  return flags.has(ControlState::hover)
             ? veiled(accent, palette, veil_hover - veil_rest)
             : accent;
}

// Whether a button is in the accent: the default one, the theme's "important"
// one, and one that is on but not under the mouse, where it is taken as held.
bool is_accented(ControlStateFlags flags) {
  return flags.has(ControlState::default_button) ||
         (is_on(flags) && !is_held(flags));
}

// The surface of a button; std::nullopt for a flat one at rest.
std::optional<gfx::Color> button_face(const Palette& palette,
                                      ControlStateFlags flags) {
  if (is_accented(flags)) {
    return accent_face(palette, flags, is_held(flags));
  }
  const bool flat = flags.has(ControlState::flat);
  if (flags.has(ControlState::disabled)) {
    return flat ? std::nullopt
                : std::optional(gray_face(palette, veil_disabled));
  }
  if (flat && !is_held(flags) && !flags.has(ControlState::hover)) {
    return std::nullopt;
  }
  return gray_face(palette, veil_of(flags, veil_rest));
}

// The color of a button's label.
gfx::Color button_text(const Palette& palette, ControlStateFlags flags) {
  const bool disabled = flags.has(ControlState::disabled);
  if (is_accented(flags)) {
    return sign_on(palette, accent_face(palette, flags, false), disabled);
  }
  return disabled ? disabled_text.for_palette(palette)
                  : palette.get(ColorRole::control_text);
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

// A button in \a rect, which on return is the area inside its edge.
void draw_frame(DrawContext& context, gfx::Rect& rect, const gfx::Radii& radii,
                ControlStateFlags flags, BorderFlags borders) {
  const Palette& palette = context.palette;
  const std::optional<gfx::Color> face = button_face(palette, flags);
  const gfx::RRect shape{.rect = rect, .radii = radii};
  if (face.has_value()) {
    draw_face(context.canvas, shape, *face);
  }
  if (shows_focus(flags)) {
    // the theme shows none; on the accent the ring would not be seen
    draw_focused(context.canvas, shape,
                 is_accented(flags) ? palette.get(ColorRole::panel_text)
                                    : accent_of(palette),
                 std::nullopt);
  }
  rect = inset_sides(rect, line_width, borders);
}

// The surface \a by inside draw_frame()'s outline once more, since NewGUI
// draws the two apart; the ring of the focus stays free. \a radii are the
// button's outer ones.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  const gfx::Radii& radii, float by, ControlStateFlags flags) {
  const std::optional<gfx::Color> face = button_face(context.palette, flags);
  if (!face.has_value()) {
    return;
  }
  const float more = shows_focus(flags) ? std::max(0.0F, focus_inset - by) : 0;
  draw_face(context.canvas,
            {.rect = rect.inset_by_copy(more, more),
             .radii = inner_radii(radii, by + more)},
            *face);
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
             ArrowDirection::down, button_text(context.palette, flags), half);
}

// The ring of the focus in \a room around \a control.
void draw_ring_around(DrawContext& context, const gfx::Rect& control,
                      float room, float radius) {
  draw_focused(context.canvas,
               {.rect = control.inset_by_copy(-room, -room),
                .radii = gfx::Radii::uniform(radius)},
               accent_of(context.palette), std::nullopt);
}

// The square of a check box or radio button in the middle of \a rect.
gfx::Rect mark_square(const gfx::Rect& rect) {
  return square_in(rect, std::max(rect.width(), rect.height()));
}

// The surface of a check box or radio button that is off, and the line around
// it.
void draw_empty_mark(DrawContext& context, const gfx::Rect& square,
                     float radius, const MarkEdge& edge,
                     ControlStateFlags flags) {
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  const gfx::Color face =
      gray_face(palette, disabled ? veil_disabled : veil_of(flags, veil_rest));
  const float unit = square.width() / mark_size;
  const auto shape = [&](float by) {
    return gfx::RRect{
        .rect = square.inset_by_copy(by, by),
        .radii = gfx::Radii::uniform(std::max(0.0F, radius - by))};
  };
  const float outer = edge.inset * unit;
  // the line fades with a disabled one
  draw_face(context.canvas, shape(outer),
            veiled(face, palette, disabled ? edge.veil / 4 : edge.veil));
  draw_face(context.canvas, shape(outer + unit), face);
}

// The tone of a check box or radio button that is on.
gfx::Color mark_face(const Palette& palette, ControlStateFlags flags) {
  return accent_face(palette, flags, flags.has(ControlState::clicked));
}

// The surface of a text field in a state.
gfx::Color field_color(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return field_disabled.for_palette(palette);
  }
  if (flags.has(ControlState::focused)) {
    return palette.get(ColorRole::document_background);
  }
  return flags.has(ControlState::hover)
             ? field_hover.for_palette(palette)
             : palette.get(ColorRole::control_background);
}

}  // namespace

UKUIControlLook::UKUIControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo UKUIControlLook::info() const {
  // The theme shows the font of the desktop's settings.
  return {.id = ukui_look_id,
          .display_name = "UKUI",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> UKUIControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<UKUIWindowDecorator>(text);
}

std::optional<Palette> UKUIControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return ukui_palette(dark, accent);
}

// --- Labels ---

layout::Alignment UKUIControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float UKUIControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float UKUIControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: in the theme's color for its state instead
// of the base's own.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given & ~ControlStateFlags(ControlState::disabled)) {
    if (is_colored_button(given, text_color)) {
      color = button_text(palette, given);
    } else if (given.has(ControlState::disabled)) {
      color = disabled_text.for_palette(palette);
    } else if (text_color != nullptr) {
      color = *text_color;
    }
  }

  // Check boxes give no color for their labels, buttons do; the label of a
  // selected tab is no control's.
  static bool is_colored_button(ControlStateFlags flags,
                                const gfx::Color* text_color) {
    return flags.has(ControlState::default_button) ||
           (text_color != nullptr && flags.has(ControlState::is_control) &&
            (is_on(flags) || flags.has(ControlState::clicked)));
  }

  [[nodiscard]] const gfx::Color* text_color() const {
    return color.has_value() ? &*color : nullptr;
  }

  ControlStateFlags flags;
  std::optional<gfx::Color> color;
};

}  // namespace

void UKUIControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::Rect rect, const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void UKUIControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::Rect rect, const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const layout::Alignment& alignment,
                                 const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void UKUIControlLook::draw_label(DrawContext& context, std::string_view label,
                                 const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const gfx::Point& where,
                                 const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void UKUIControlLook::draw_label(DrawContext& context, std::string_view label,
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

Insets UKUIControlLook::frame_insets(const text::TextSystem& text,
                                     FrameType frame_type,
                                     ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
    case FrameType::menu_field:
    case FrameType::scroll_view:
      return even(line_width);
    case FrameType::text_control:
      return even(focus_inset);
    case FrameType::group:
      return even(corner_radius);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets UKUIControlLook::background_insets(const text::TextSystem& text,
                                          BackgroundType background_type,
                                          ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(button_side_inset, text);
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.left = scaled(drop_down_text, text);
    insets.right = scaled(drop_down_room, text);
  }
  return insets;
}

std::optional<float> UKUIControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs and the line of the page below them
  constexpr float tab_bar_height = 40;
  switch (kind) {
    case ControlKind::button:
    case ControlKind::menu_field:
      return scaled(button_size, text);
    case ControlKind::text_control:
      // the line never lies on the ring of the focus
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * focus_inset));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets UKUIControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(focus_inset, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets UKUIControlLook::mark_focus_insets(const text::TextSystem& text) const {
  // widgets::CheckBox puts its box this far from its top but its label in the
  // middle of its height, which is the font's and 7 pixels: the room centers
  // the box beside the label
  constexpr float label_room = 7;
  const text::FontHeight font = text.height(text::FontRole::plain);
  const float height = std::ceil(font.ascent + font.descent) + label_room;
  const float room =
      std::max(mark_room, std::floor((height - scaled(mark_size, text)) / 2));
  return {.left = mark_room, .top = room, .right = mark_room, .bottom = room};
}

text::FontRole UKUIControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<gfx::Color> UKUIControlLook::group_background(
    const Palette& palette) const {
  // widgets::GroupBox puts the label above the surface, as the theme does
  return palette.get(ColorRole::document_background);
}

std::optional<Insets> UKUIControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  // inside the ring of the field's focus
  return Insets{.left = 0,
                .top = focus_inset,
                .right = focus_inset,
                .bottom = focus_inset};
}

std::optional<gfx::Size> UKUIControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation /*orientation*/) const {
  const float side = scaled(slider_thumb, text);
  return gfx::Size{side, side};
}

gfx::Size UKUIControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text) + (2 * switch_room),
          scaled(switch_area.h, text) + (2 * switch_room)};
}

// --- Buttons and drop-downs ---

void UKUIControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void UKUIControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), line_width, flags);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void UKUIControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), line_width, flags);
  if (has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void UKUIControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // widgets::MenuField leaves a pixel between the frame and its bar, which
  // draws the background: the frame's surface lies below both
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void UKUIControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  draw_surface(context, rect, button_radii(radii, ngui::look::all_borders),
               2 * line_width, flags);
  if (popup_indicator) {
    draw_drop_down(context, rect, flags);
  }
}

void UKUIControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_surface(context, rect, button_radii(std::nullopt, borders), line_width,
               flags);
}

// --- Check boxes and radio buttons ---

void UKUIControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  const float unit = rect.width() / mark_size;
  if (is_on(flags)) {
    const Palette& palette = context.palette;
    const gfx::Color fill = mark_face(palette, flags);
    draw_face(context.canvas,
              {.rect = rect, .radii = gfx::Radii::uniform(check_radius * unit)},
              fill);
    const gfx::Color sign =
        sign_on(palette, fill, flags.has(ControlState::disabled));
    if (flags.has(ControlState::partially_activated)) {
      context.canvas.fill_rect(
          square_in(rect, bar_size.w * unit)
              .inset_by_copy(0, (bar_size.w - bar_size.h) / 2 * unit),
          {.color = sign});
    } else {
      draw_check(context.canvas, rect, sign);
    }
  } else {
    draw_empty_mark(context, rect, check_radius * unit, check_edge, flags);
  }
  if (shows_focus(flags)) {
    draw_ring_around(context, rect, mark_room, mark_ring_radius);
  }
}

void UKUIControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  const float unit = rect.width() / mark_size;
  if (is_on(flags)) {
    const Palette& palette = context.palette;
    const gfx::Color fill = mark_face(palette, flags);
    const float edge = radio_edge.inset * unit;
    context.canvas.fill_ellipse(rect.inset_by_copy(edge, edge),
                                {.color = fill});
    const bool disabled = flags.has(ControlState::disabled);
    const bool wide = flags.has(ControlState::hover) &&
                      !flags.has(ControlState::clicked) && !disabled;
    // the dot stays white on a disabled one
    context.canvas.fill_ellipse(
        square_in(rect, (wide ? radio_dot_hover : radio_dot) * unit),
        {.color = sign_on(palette, fill, false)});
  } else {
    draw_empty_mark(context, rect, rect.width() / 2, radio_edge, flags);
  }
  if (shows_focus(flags)) {
    draw_ring_around(context, rect, mark_room, (rect.width() / 2) + mark_room);
  }
}

// --- Text fields ---

std::optional<gfx::Color> UKUIControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return field_color(palette, flags);
}

void UKUIControlLook::draw_text_control_border(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               BorderFlags borders) const {
  const Palette& palette = context.palette;
  const gfx::RRect shape{.rect = rect,
                         .radii = radii_of(corner_radius, borders)};
  const gfx::Color face = field_color(palette, flags);
  // without a border, but for the focus and a value that is not allowed
  const bool invalid =
      flags.has(ControlState::invalid) && !flags.has(ControlState::disabled);
  if (invalid || shows_focus(flags)) {
    draw_focused(context.canvas, shape,
                 invalid ? palette.get(ColorRole::failure) : accent_of(palette),
                 face);
  } else {
    draw_face(context.canvas, shape, face);
  }
  rect = inset_sides(rect, focus_inset, borders);
}

void UKUIControlLook::draw_spinner_button(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags,
                                          BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // a flat button on the field's surface; the focus is the field's. NewGUI's
  // spinner says activated for a button the mouse holds.
  const bool pressed = flags.has(ControlState::clicked) || is_on(flags);
  if (!flags.has(ControlState::disabled) &&
      (pressed || flags.has(ControlState::hover))) {
    draw_face(context.canvas,
              {.rect = rect,
               .radii = gfx::Radii::uniform(corner_radius - focus_inset)},
              veiled(field_color(context.palette, {}), context.palette,
                     pressed ? veil_pressed : veil_hover));
  }
  rect = square_in(rect, std::min({scaled(spinner_sign, context.text),
                                   rect.width(), rect.height()}));
}

std::optional<gfx::Color> UKUIControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the theme keeps the selection's color without the focus
  return accent_of(palette);
}

// --- Sliders ---

gfx::Color UKUIControlLook::slider_bar_color(const Palette& palette,
                                             const gfx::Color& /*base*/) const {
  return gray_face(palette, veil_rest);
}

void UKUIControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_groove, orientation);
  if (!has_area(bar)) {
    return;
  }
  // The theme fills the part before the thumb; widgets::Slider gives another
  // color for it only when the application asked for one.
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Color done = left_fill_color == right_fill_color ? accent_of(palette)
                                                        : left_fill_color;
  if (disabled) {
    done = faded(palette, done);
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::RRect shape = capsule_of(bar);
  draw_face(canvas, shape,
            disabled ? gray_face(palette, veil_hover_row) : right_fill_color);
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
  draw_face(canvas, shape, done);
  canvas.restore();
}

void UKUIControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                      const gfx::Color& /*base*/,
                                      gfx::Color fill_color,
                                      ControlStateFlags flags,
                                      layout::Orientation orientation) const {
  draw_face(context.canvas,
            capsule_of(band_of(rect, slider_groove, orientation)),
            flags.has(ControlState::disabled)
                ? gray_face(context.palette, veil_hover_row)
                : fill_color);
}

void UKUIControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  if (!has_area(rect)) {
    return;
  }
  // a white disk with a wide ring in the accent
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  const gfx::Color accent = accent_of(palette);
  const gfx::Color ring = disabled ? faded(palette, accent) : accent;
  context.canvas.fill_ellipse(rect, {.color = ring});
  const float dot = shows_focus(flags) ? slider_dot / 2 : slider_dot;
  context.canvas.fill_ellipse(
      square_in(rect, dot / slider_thumb * rect.width()),
      {.color = sign_on(palette, ring, disabled)});
}

void UKUIControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void UKUIControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void UKUIControlLook::draw_slider_hash_marks(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    std::int32_t count, HashMarkLocation location, ControlStateFlags /*flags*/,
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
  const gfx::Color color = gray_face(context.palette, veil_pressed);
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

void UKUIControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                  const gfx::Color& /*base*/,
                                  ControlStateFlags flags) const {
  // the rectangle keeps the room of the focus
  const gfx::Rect track = rect.inset_by_copy(switch_room, switch_room);
  if (!has_area(rect) || !has_area(track)) {
    return;
  }
  const Palette& palette = context.palette;
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  const gfx::Color fill =
      on ? accent_face(palette, flags, flags.has(ControlState::clicked))
         : gray_face(palette,
                     disabled ? veil_disabled : veil_of(flags, veil_rest));
  draw_face(context.canvas, capsule_of(track), fill);

  const float unit = track.height() / switch_area.h;
  const float side = switch_thumb * unit;
  const float inset = switch_thumb_inset * unit;
  const float x = on ? track.x1 - inset - side : track.x0 + inset;
  const float y = (track.y0 + track.y1 - side) / 2;
  const gfx::Color white =
      palette.is_dark() ? palette.get(ColorRole::control_text) : hex(0xFFFFFF);
  context.canvas.fill_ellipse(
      {x, y, x + side, y + side},
      {.color = on || disabled ? sign_on(palette, fill, disabled) : white});
  if (shows_focus(flags)) {
    draw_ring_around(context, track, switch_room,
                     (track.height() / 2) + switch_room);
  }
}

// --- Arrows ---

void UKUIControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ArrowDirection direction,
                                       ControlStateFlags flags,
                                       float /*tint*/) const {
  // the theme draws every arrow in the text's color, not in a tint of what
  // lies below it
  draw_arrow(context.canvas, rect, direction,
             flags.has(ControlState::disabled)
                 ? disabled_text.for_palette(context.palette)
                 : context.palette.get(ColorRole::control_text),
             scaled(2 * arrow_half, context.text) / 2);
}

}  // namespace ukuilook::details

namespace ukuilook {

std::shared_ptr<const ngui::look::ControlLook> create_ukui_look() {
  return std::make_shared<const details::UKUIControlLook>();
}

std::expected<void, ngui::Error> register_ukui_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(ukui_look_id), create_ukui_look);
}

}  // namespace ukuilook
