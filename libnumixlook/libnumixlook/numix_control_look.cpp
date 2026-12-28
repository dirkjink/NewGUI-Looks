// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnumixlook/private/numix_control_look.hpp>

#include <libnumixlook/numix_look.hpp>
#include <libnumixlook/private/numix_colors.hpp>
#include <libnumixlook/private/numix_drawing.hpp>
#include <libnumixlook/private/numix_window_decorator.hpp>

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

// The controls of the look Numix: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/numix-look.md.

namespace numixlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 31;
constexpr float button_side_inset = 8;
constexpr Shade on_fill{.light = hex(0xB2B2B2), .dark = hex(0x393939)};
constexpr Shade on_line{.light = hex(0xB2B2B2), .dark = hex(0x2C2C2C)};
// The default button, which the theme does not mark: the accent, with the
// border of a switch that is on, and its tones under the mouse and pressed
constexpr float accent_line = 0.94F;
constexpr float default_hover = 1.08F;
constexpr float default_pressed = 0.9F;
// what it keeps of the accent, and its label of its color, while disabled
constexpr float disabled_accent = 0.6F;
constexpr float disabled_label = 0.8F;

// The arrow of a drop-down: its middle from the button's right edge, and the
// room for it
constexpr float drop_down_inset = 14;
constexpr float drop_down_room = 26;
constexpr float spinner_sign = 16;

// --- Check boxes and radio buttons ---
// between the box and the sign of the focus, and the sign itself
constexpr float mark_room = 2;

// --- Sliders ---
constexpr float slider_thumb = 17;
constexpr float slider_groove = 3;
constexpr Shade groove{.light = hex(0xB2B2B2), .dark = hex(0x373737)};
constexpr Shade groove_disabled{.light = hex(0xC6C6C6), .dark = hex(0x3D3D3D)};
constexpr Shade thumb_fill{.light = hex(0xFFFFFF), .dark = hex(0x525252)};
constexpr Shade thumb_hover{.light = hex(0xFFFFFF), .dark = hex(0x5E5E5E)};
constexpr Shade thumb_line{.light = hex(0x9B9B9B), .dark = hex(0x292929)};
constexpr Shade thumb_disabled{.light = hex(0xA0A0A0), .dark = hex(0x898989)};
constexpr Shade thumb_disabled_line{.light = hex(0x818181),
                                    .dark = hex(0x3B3B3B)};
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{66, 24};
constexpr float switch_room = 1;  // around it
constexpr Shade switch_off{.light = hex(0xE8E8E8), .dark = hex(0x404040)};
constexpr Shade switch_off_line{.light = hex(0xDADADA), .dark = hex(0x3B3B3B)};
// The theme's disabled switch is as light in the dark variant; NewGUI's is not
constexpr Shade switch_disabled{.light = hex(0xD7D7D7), .dark = hex(0x3D3D3D)};
constexpr Shade switch_disabled_line{.light = hex(0xD8D8D8),
                                     .dark = hex(0x3B3B3B)};
constexpr gfx::Color switch_thumb = hex(0xFFFFFF);
constexpr Shade switch_thumb_disabled{.light = hex(0xE8EAEC),
                                      .dark = hex(0x525252)};
constexpr gfx::Color switch_off_sign = hex(0x8E969E);
constexpr Shade switch_on_sign{.light = hex(0xFFFFFF), .dark = hex(0x333333)};
// the thumb within the track, and its shadow
constexpr gfx::Size switch_thumb_size{30, 18};
constexpr float switch_thumb_inset = 3;
constexpr Shadow switch_thumb_shadow{
    .drop = 0.5F, .blur = 3, .spread = 0, .opacity = 0.13F};
// the middle of the sign from the end it lies at
constexpr float switch_sign_inset = 18;

// --- Text fields ---
constexpr float field_size = 31;
constexpr Shade field_line{.light = hex(0xB2B2B2), .dark = hex(0x363636)};
constexpr Shade field_focus_line{.light = hex(0x8E8E8E), .dark = hex(0x2D2D2D)};
constexpr Shade field_disabled{.light = hex(0xE6E6E6), .dark = hex(0x2E2E2E)};
// the shade a field has inside its border, but not below
constexpr Shade field_shade{.light = hex(0xE6E6E6), .dark = hex(0x2E2E2E)};
constexpr Shade field_invalid{.light = hex(0xF98E86), .dark = hex(0xA73C35)};
constexpr Shade invalid_shade{.light = hex(0xE18079), .dark = hex(0x973630)};
constexpr gfx::Color invalid_line = hex(0xE21B0C);
constexpr float text_side_inset = 7;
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

// The surface and the border of a button.
struct Box {
  gfx::Color fill{};
  gfx::Color line{};
};

// Whether a button is on or held by the mouse.
bool is_pressed(ControlStateFlags flags) {
  return is_on(flags) || (flags.has(ControlState::clicked) &&
                          !flags.has(ControlState::disabled));
}

// Whether a button is drawn as under the mouse, which the theme does for the
// one with the focus too.
bool is_lit(ControlStateFlags flags) {
  return !flags.has(ControlState::disabled) &&
         flags.has_any(ControlState::hover | ControlState::focused);
}

gfx::Color pick(const Shade& shade, bool dark) {
  return dark ? shade.dark : shade.light;
}

// The default button.
Box default_box(const Palette& palette, ControlStateFlags flags) {
  const gfx::Color accent = accent_of(palette);
  gfx::Color fill = accent;
  if (flags.has(ControlState::disabled)) {
    fill = faded(palette, accent, disabled_accent);
  } else if (is_pressed(flags)) {
    fill = toned(accent, default_pressed);
  } else if (is_lit(flags)) {
    fill = toned(accent, default_hover);
  }
  return {.fill = fill, .line = toned(fill, accent_line)};
}

// A button in the grays of the light or the \a dark variant.
Box gray_box(ControlStateFlags flags, bool dark) {
  if (flags.has(ControlState::disabled)) {
    return {.fill = pick(disabled_fill, dark),
            .line = pick(disabled_line, dark)};
  }
  if (flags.has(ControlState::clicked) || (is_on(flags) && is_lit(flags))) {
    return {.fill = pick(pressed_fill, dark), .line = pick(pressed_line, dark)};
  }
  if (is_on(flags)) {
    return {.fill = pick(on_fill, dark), .line = pick(on_line, dark)};
  }
  if (is_lit(flags)) {
    return {.fill = pick(button_hover, dark), .line = pick(lit_line, dark)};
  }
  return {.fill = pick(button_fill, dark), .line = pick(border_shade, dark)};
}

// What a button shows; std::nullopt for a flat one at rest.
std::optional<Box> button_box(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::flat) && !is_lit(flags) &&
      (flags.has(ControlState::disabled) || !is_pressed(flags))) {
    return std::nullopt;
  }
  return flags.has(ControlState::default_button)
             ? default_box(palette, flags)
             : gray_box(flags, palette.is_dark());
}

// What a drop-down of widgets::MenuField shows. Its text has the color of the
// menu's items, which is light in both variants: so the light variant has the
// dark one's drop-down, dark like the menu it opens.
Box menu_field_box(ControlStateFlags flags) { return gray_box(flags, true); }

// The color of a button's label.
gfx::Color label_color(const Palette& palette, ControlStateFlags flags) {
  const bool disabled = flags.has(ControlState::disabled);
  if (flags.has(ControlState::default_button)) {
    const gfx::Color text = text_on(accent_of(palette));
    return disabled ? over(text.with_alpha(disabled_label),
                           default_box(palette, flags).fill)
                    : text;
  }
  if (disabled) {
    return disabled_text.for_palette(palette);
  }
  return is_pressed(flags) ? pressed_text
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

// A button showing \a box in \a rect, which on return is the area inside its
// border.
void draw_frame(DrawContext& context, gfx::Rect& rect, const gfx::Radii& radii,
                const std::optional<Box>& box, BorderFlags borders) {
  if (has_area(rect) && box.has_value()) {
    draw_box(context.canvas, {.rect = rect, .radii = radii}, box->fill,
             box->line, borders);
  }
  rect = inset_sides(rect, line_width, borders);
}

// The surface inside draw_frame()'s border once more, since NewGUI draws the
// two apart. \a radii are the button's outer ones.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  const gfx::Radii& radii, const std::optional<Box>& box) {
  if (has_area(rect) && box.has_value()) {
    context.canvas.fill_rrect(
        {.rect = rect, .radii = inner_radii(radii, line_width)},
        {.color = box->fill});
  }
}

// The color of an arrow on a control.
gfx::Color arrow_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? disabled_text.for_palette(palette)
             : palette.get(ColorRole::control_text);
}

// The arrow of a drop-down whose surface, inside its border, is \a rect.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    const gfx::Color& color) {
  const float x = rect.x1 + line_width - scaled(drop_down_inset, context.text);
  const float half = scaled(2 * arrow_half, context.text) / 2;
  if (x - half < rect.x0) {
    return;
  }
  draw_arrow(context.canvas, {x - half, rect.y0, x + half, rect.y1},
             ArrowDirection::down, color, half);
}

// A check box or radio button in the middle of \a rect, rounded by \a radius
// at the theme's size, with \a on as its sign when it is on; gives the square
// of its box. The mouse does not change it in the theme.
gfx::Rect draw_mark(DrawContext& context, const gfx::Rect& rect, float radius,
                    Sign on, ControlStateFlags flags) {
  const gfx::Rect square =
      square_in(rect, std::max(rect.width(), rect.height()));
  std::optional<Sign> sign;
  if (is_on(flags)) {
    sign = flags.has(ControlState::partially_activated) ? Sign::bar : on;
  }
  draw_mark_box(context.canvas, context.palette, square, radius, sign,
                flags.has(ControlState::disabled));
  if (shows_focus(flags)) {
    // \a rect has the room of mark_focus_insets() around it
    draw_focus_line(context.canvas,
                    square.inset_by_copy(-mark_room, -mark_room),
                    accent_of(context.palette));
  }
  return square;
}

// The groove of a slider in \a rect where it is not filled.
void draw_empty_groove(DrawContext& context, const gfx::Rect& rect,
                       const gfx::Color& fill, bool disabled) {
  if (has_area(rect)) {
    context.canvas.fill_rrect(
        capsule_of(rect),
        {.color =
             disabled ? groove_disabled.for_palette(context.palette) : fill});
  }
}

// The surface of a text field in a state.
gfx::Color field_color(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return field_disabled.for_palette(palette);
  }
  if (flags.has(ControlState::invalid)) {
    return field_invalid.for_palette(palette);
  }
  return palette.get(ColorRole::document_background);
}

}  // namespace

NumixControlLook::NumixControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo NumixControlLook::info() const {
  // The theme shows the font of the desktop's settings.
  return {.id = numix_look_id,
          .display_name = "Numix",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> NumixControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<NumixWindowDecorator>(text);
}

std::optional<Palette> NumixControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return numix_palette(dark, accent);
}

// --- Labels ---

layout::Alignment NumixControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float NumixControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float NumixControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// The label of the selected tab: the accent, if it can be read on the tab.
gfx::Color selected_tab_text(const Palette& palette) {
  constexpr float needed = 2.4F;
  const gfx::Color accent = accent_of(palette);
  return contrast(accent, selected_tab.for_palette(palette)) >= needed
             ? accent
             : palette.get(ColorRole::panel_text);
}

// How the base look draws a label: disabled in Numix's gray instead of the
// base's own, on a button in the color that belongs to its state.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given & ~ControlStateFlags(ControlState::disabled)) {
    if (is_button(given, text_color)) {
      color = label_color(palette, given);
    } else if (given.has(ControlState::disabled)) {
      color = disabled_text.for_palette(palette);
    } else if (text_color != nullptr) {
      // the label of the selected tab, which is no control's, is activated
      color = given.has(ControlState::activated) &&
                      !given.has(ControlState::is_control)
                  ? selected_tab_text(palette)
                  : *text_color;
    }
  }

  // Check boxes give no color for their labels, buttons do.
  static bool is_button(ControlStateFlags flags, const gfx::Color* text_color) {
    return flags.has(ControlState::default_button) ||
           (text_color != nullptr && flags.has(ControlState::is_control) &&
            is_pressed(flags));
  }

  [[nodiscard]] const gfx::Color* text_color() const {
    return color.has_value() ? &*color : nullptr;
  }

  ControlStateFlags flags;
  std::optional<gfx::Color> color;
};

}  // namespace

void NumixControlLook::draw_label(DrawContext& context, std::string_view label,
                                  gfx::Rect rect, const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void NumixControlLook::draw_label(DrawContext& context, std::string_view label,
                                  gfx::Rect rect, const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const layout::Alignment& alignment,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void NumixControlLook::draw_label(DrawContext& context, std::string_view label,
                                  const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const gfx::Point& where,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void NumixControlLook::draw_label(DrawContext& context, std::string_view label,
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

Insets NumixControlLook::frame_insets(const text::TextSystem& text,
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

Insets NumixControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> NumixControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs with the line above and the one towards their page
  constexpr float tab_bar_height = 34;
  switch (kind) {
    case ControlKind::button:
    case ControlKind::menu_field:
      return scaled(button_size, text);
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

Insets NumixControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(line_width, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets NumixControlLook::mark_focus_insets(const text::TextSystem& text) const {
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

text::FontRole NumixControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> NumixControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = line_width, .right = line_width, .bottom = line_width};
}

std::optional<gfx::Size> NumixControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation /*orientation*/) const {
  const float side = scaled(slider_thumb, text);
  return gfx::Size{side, side};
}

gfx::Size NumixControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text) + (2 * switch_room),
          scaled(switch_area.h, text) + (2 * switch_room)};
}

// --- Buttons and drop-downs ---

void NumixControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders),
             button_box(context.palette, flags), borders);
}

void NumixControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders),
               button_box(context.palette, flags));
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void NumixControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders),
               button_box(context.palette, flags));
  if (has_area(rect)) {
    draw_drop_down(context, rect, label_color(context.palette, flags));
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void NumixControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // widgets::MenuField leaves a pixel between the frame and its bar, which
  // draws the background: the frame's surface lies below both
  draw_frame(context, rect, button_radii(radii, borders), menu_field_box(flags),
             borders);
}

void NumixControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Radii inside =
      inner_radii(button_radii(radii, ngui::look::all_borders), 2 * line_width);
  context.canvas.fill_rrect({.rect = rect, .radii = inside},
                            {.color = menu_field_box(flags).fill});
  if (popup_indicator) {
    draw_drop_down(context, rect,
                   flags.has(ControlState::disabled)
                       ? disabled_text.dark
                       : context.palette.get(ColorRole::menu_item_text));
  }
}

void NumixControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_surface(context, rect, button_radii(std::nullopt, borders),
               menu_field_box(flags));
}

// --- Check boxes and radio buttons ---

void NumixControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags) const {
  rect = draw_mark(context, rect, check_radius, Sign::check, flags);
}

void NumixControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags flags) const {
  rect = draw_mark(context, rect, radio_radius, Sign::dot, flags);
}

// --- Text fields ---

std::optional<gfx::Color> NumixControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return field_color(palette, flags);
}

void NumixControlLook::draw_text_control_border(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags borders) const {
  if (has_area(rect)) {
    const Palette& palette = context.palette;
    const bool disabled = flags.has(ControlState::disabled);
    const bool invalid = !disabled && flags.has(ControlState::invalid);
    gfx::Color line = (shows_focus(flags) ? field_focus_line : field_line)
                          .for_palette(palette);
    if (invalid) {
      line = invalid_line;
    }
    // the surface is a little darker inside the border, but not below
    const gfx::Radii radii = radii_of(corner_radius, borders);
    draw_box(context.canvas, {.rect = rect, .radii = radii},
             (invalid ? invalid_shade : field_shade).for_palette(palette), line,
             borders);
    const gfx::Rect inside =
        inset_sides(inset_sides(rect, line_width, borders), line_width,
                    borders & ~BorderFlags(Border::bottom));
    if (has_area(inside)) {
      context.canvas.fill_rect(inside, {.color = field_color(palette, flags)});
    }
  }
  rect = inset_sides(rect, line_width, borders);
}

void NumixControlLook::draw_spinner_button(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags,
                                           BorderFlags borders) const {
  if (!has_area(rect)) {
    return;
  }
  // a surface like a button's, with a line at its left
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  const bool last = borders.has(Border::right);
  // NewGUI's spinner says activated for a button the mouse holds
  Shade fill = button_fill;
  if (disabled) {
    fill = disabled_fill;
  } else if (is_pressed(flags)) {
    fill = pressed_fill;
  } else if (is_lit(flags)) {
    fill = button_hover;
  }
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, page_line.for_palette(palette),
             Border::left);
  if (has_area(inside)) {
    const float corner = last ? corner_radius - line_width : 0;
    context.canvas.fill_rrect(
        {.rect = inside,
         .radii = {.tl = 0, .tr = corner, .br = corner, .bl = 0}},
        {.color = fill.for_palette(palette)});
  }
  rect = square_in(inside, std::min({scaled(spinner_sign, context.text),
                                     inside.width(), inside.height()}));
}

std::optional<gfx::Color> NumixControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the theme keeps the selection's color without the focus
  return accent_of(palette);
}

// --- Sliders ---

gfx::Color NumixControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return groove.for_palette(palette);
}

void NumixControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_groove, orientation);
  if (!has_area(bar)) {
    return;
  }
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  draw_empty_groove(context, bar, right_fill_color, disabled);
  // widgets::Slider gives another color for the part before the thumb only
  // when the application asked for one; the theme always fills it
  const gfx::Color done = left_fill_color == right_fill_color
                              ? accent_of(palette)
                              : left_fill_color;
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
  canvas.fill_rrect(
      capsule_of(bar),
      {.color = disabled ? faded(palette, done, disabled_accent) : done});
  canvas.restore();
}

void NumixControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                       const gfx::Color& /*base*/,
                                       gfx::Color fill_color,
                                       ControlStateFlags flags,
                                       layout::Orientation orientation) const {
  draw_empty_groove(context, band_of(rect, slider_groove, orientation),
                    fill_color, flags.has(ControlState::disabled));
}

void NumixControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  const gfx::Rect circle =
      square_in(rect, std::max(rect.width(), rect.height()));
  if (!has_area(rect) || !has_area(circle)) {
    return;
  }
  const Palette& palette = context.palette;
  if (flags.has(ControlState::disabled)) {
    draw_box(context.canvas, capsule_of(circle),
             thumb_disabled.for_palette(palette),
             thumb_disabled_line.for_palette(palette));
    return;
  }
  if (flags.has(ControlState::clicked)) {
    context.canvas.fill_rrect(capsule_of(circle),
                              {.color = accent_of(palette)});
    return;
  }
  draw_box(context.canvas, capsule_of(circle),
           (flags.has(ControlState::hover) ? thumb_hover : thumb_fill)
               .for_palette(palette),
           thumb_line.for_palette(palette));
}

void NumixControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void NumixControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void NumixControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = disabled_text.for_palette(context.palette);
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

void NumixControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                   const gfx::Color& /*base*/,
                                   ControlStateFlags flags) const {
  const gfx::Rect track = rect.inset_by_copy(switch_room, switch_room);
  if (!has_area(rect) || !has_area(track)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);

  const float unit = track.height() / switch_area.h;
  const gfx::RRect outline{.rect = track,
                           .radii = gfx::Radii::uniform(corner_radius)};
  Box box{
      .fill = (disabled ? switch_disabled : switch_off).for_palette(palette),
      .line = (disabled ? switch_disabled_line : switch_off_line)
                  .for_palette(palette)};
  if (on && !disabled) {
    const gfx::Color accent = accent_of(palette);
    box = {.fill = accent, .line = toned(accent, accent_line)};
  }
  draw_box(canvas, outline, box.fill, box.line);

  const float inset = switch_thumb_inset * unit;
  const float width = std::min(switch_thumb_size.w * unit, track.width() / 2);
  const float x = on ? track.x1 - inset - width : track.x0 + inset;
  const gfx::Rect thumb{x, track.y0 + inset, x + width, track.y1 - inset};
  if (has_area(thumb)) {
    const gfx::RRect shape{.rect = thumb,
                           .radii = gfx::Radii::uniform(corner_radius)};
    draw_shadow(canvas, shape, switch_thumb_shadow);
    canvas.fill_rrect(
        shape, {.color = disabled ? switch_thumb_disabled.for_palette(palette)
                                  : switch_thumb});
    if (shows_focus(flags)) {
      draw_focus_line(canvas, thumb, accent_of(palette));
    }
  }

  gfx::Color sign = switch_off_sign;
  if (disabled) {
    sign = disabled_text.for_palette(palette);
  } else if (on) {
    sign = legible_on(switch_on_sign.for_palette(palette), box.fill);
  }
  const float half = mark_size * unit / 2;
  const float middle = on ? track.x0 + (switch_sign_inset * unit)
                          : track.x1 - (switch_sign_inset * unit);
  const float y = (track.y0 + track.y1) / 2;
  draw_sign(canvas, {middle - half, y - half, middle + half, y + half},
            on ? Sign::line : Sign::ring, sign);
}

// --- Arrows ---

void NumixControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& base,
                                        ArrowDirection direction,
                                        ControlStateFlags flags,
                                        float tint) const {
  // The theme draws every arrow in the text's color, not in a tint of what
  // lies below it. The item of a menu names its text's color as the base, with
  // a tint that would make it paler: light, also in the light variant.
  const bool in_menu =
      direction == ArrowDirection::right && tint < ngui::look::no_tint;
  draw_arrow(context.canvas, rect, direction,
             in_menu ? base : arrow_color(context.palette, flags),
             scaled(2 * arrow_half, context.text) / 2);
}

}  // namespace numixlook::details

namespace numixlook {

std::shared_ptr<const ngui::look::ControlLook> create_numix_look() {
  return std::make_shared<const details::NumixControlLook>();
}

std::expected<void, ngui::Error> register_numix_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(numix_look_id), create_numix_look);
}

}  // namespace numixlook
