// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libarclook/private/arc_control_look.hpp>

#include <libarclook/arc_look.hpp>
#include <libarclook/private/arc_colors.hpp>
#include <libarclook/private/arc_drawing.hpp>
#include <libarclook/private/arc_window_decorator.hpp>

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

// The controls of the look Arc: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/arc-look.md.

namespace arclook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 28;
constexpr float button_side_inset = 8;
// The default button, which the theme does not mark: the accent, in the tones
// its suggested action has under the mouse and pressed
constexpr float default_hover = 1.176F;
constexpr float default_pressed = 0.824F;
// what a disabled button that is on keeps of its accent, and its border in the
// light variant
constexpr float disabled_on = 0.45F;
constexpr float disabled_on_line = 0.56F;
// what its label keeps of its color while disabled
constexpr float disabled_label = 0.8F;

// The arrow of a drop-down: its middle from the button's right edge, and the
// room for it
constexpr float drop_down_inset = 11;
constexpr float drop_down_room = 22;
constexpr float spinner_sign = 16;

// --- Check boxes and radio buttons ---
// between the box and the sign of the focus, and the sign itself
constexpr float mark_room = 2;

// --- Sliders ---
constexpr float slider_thumb = 17;
constexpr float slider_groove = 5;
constexpr Shade groove{.light = hex(0xCFD6E6), .dark = hex(0x2D303B)};
constexpr Shade groove_disabled{.light = hex(0xE0E5ED), .dark = hex(0x313541)};
constexpr float disabled_groove = 0.55F;  // what is left of the accent
constexpr Shade thumb_line{.light = hex(0xB7C2D8), .dark = hex(0x262933)};
constexpr Shade thumb_disabled_line{.light = hex(0xD3D9E5),
                                    .dark = hex(0x282B35)};
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{50, 20};
constexpr float switch_room = 1;  // around it
constexpr Shade switch_off{.light = hex(0xCFD6E6), .dark = hex(0x5B627B)};
constexpr Shade switch_thumb{.light = hex(0xFFFFFF), .dark = hex(0x353A47)};
constexpr Shade switch_off_sign{.light = hex(0x8A90A0), .dark = hex(0x353A47)};
constexpr Shade switch_disabled{.light = hex(0xE0E4ED), .dark = hex(0x43495A)};
constexpr Shade thumb_disabled{.light = hex(0xFAFBFB), .dark = hex(0x373C49)};
constexpr Shade sign_disabled{.light = hex(0xBFC3CA), .dark = hex(0x373C49)};
constexpr float disabled_switch = 0.55F;  // what is left of the accent
// the middle of a sign from the end it lies at, and the width of the sign of
// the focus around the thumb
constexpr float switch_sign_inset = 10;
constexpr float switch_focus_width = 22;

// --- Text fields ---
constexpr float field_size = 28;
constexpr Shade field_disabled{.light = hex(0xFAFBFB), .dark = hex(0x3C414E)};
// the theme's red over the field; all of it would leave its text hard to read
constexpr float invalid_veil = 0.2F;
constexpr float text_side_inset = 7;
// the accent over a spinner's button the mouse holds
constexpr float spinner_pressed = 0.35F;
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

// Whether a button shows the accent.
bool is_colored(ControlStateFlags flags) {
  return flags.has(ControlState::default_button) || is_on(flags) ||
         (flags.has(ControlState::clicked) &&
          !flags.has(ControlState::disabled));
}

// A button in the accent.
Box colored_box(const Palette& palette, ControlStateFlags flags) {
  const gfx::Color accent = accent_of(palette);
  if (flags.has(ControlState::disabled)) {
    const gfx::Color fill = faded(palette, accent, disabled_on);
    return {.fill = fill,
            .line = palette.is_dark()
                        ? fill
                        : faded(palette, accent, disabled_on_line)};
  }
  if (flags.has(ControlState::default_button)) {
    gfx::Color fill = accent;
    if (is_on(flags) || flags.has(ControlState::clicked)) {
      fill = toned(accent, default_pressed);
    } else if (flags.has(ControlState::hover)) {
      fill = toned(accent, default_hover);
    }
    return {.fill = fill, .line = fill};
  }
  // the dark variant keeps its border
  return {.fill = accent,
          .line = palette.is_dark() ? border_shade.dark : accent};
}

// What a button shows; std::nullopt for a flat one at rest.
std::optional<Box> button_box(const Palette& palette, ControlStateFlags flags) {
  const bool disabled = flags.has(ControlState::disabled);
  const bool hovered = !disabled && flags.has(ControlState::hover);
  if (flags.has(ControlState::flat) && !hovered && !is_on(flags) &&
      (disabled || !flags.has(ControlState::clicked))) {
    return std::nullopt;
  }
  if (is_colored(flags)) {
    return colored_box(palette, flags);
  }
  if (disabled) {
    return Box{.fill = disabled_fill.for_palette(palette),
               .line = disabled_line.for_palette(palette)};
  }
  return Box{
      .fill = (hovered ? button_hover : button_fill).for_palette(palette),
      .line = border_shade.for_palette(palette)};
}

// The color of a button's label.
gfx::Color label_color(const Palette& palette, ControlStateFlags flags) {
  const bool disabled = flags.has(ControlState::disabled);
  if (is_colored(flags)) {
    const gfx::Color fill = colored_box(palette, flags).fill;
    const gfx::Color text = text_on(accent_of(palette));
    return disabled ? over(text.with_alpha(disabled_label), fill) : text;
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

// A button in \a rect, which on return is the area inside its border.
void draw_frame(DrawContext& context, gfx::Rect& rect, const gfx::Radii& radii,
                ControlStateFlags flags, BorderFlags borders) {
  const std::optional<Box> box = button_box(context.palette, flags);
  if (has_area(rect) && box.has_value()) {
    draw_box(context.canvas, {.rect = rect, .radii = radii}, box->fill,
             box->line, borders);
  }
  rect = inset_sides(rect, line_width, borders);
}

// The surface inside draw_frame()'s border once more, since NewGUI draws the
// two apart. \a radii are the button's outer ones.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  const gfx::Radii& radii, ControlStateFlags flags) {
  const std::optional<Box> box = button_box(context.palette, flags);
  if (has_area(rect) && box.has_value()) {
    context.canvas.fill_rrect(
        {.rect = rect, .radii = inner_radii(radii, line_width)},
        {.color = box->fill});
  }
  if (shows_focus(flags)) {
    draw_focus_line(context.canvas, rect.inset_by_copy(line_width, line_width),
                    label_color(context.palette, flags));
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
                    ControlStateFlags flags) {
  const float x = rect.x1 + line_width - scaled(drop_down_inset, context.text);
  const float half = scaled(2 * arrow_half, context.text) / 2;
  if (x - half < rect.x0) {
    return;
  }
  draw_arrow(context.canvas, {x - half, rect.y0, x + half, rect.y1},
             ArrowDirection::down, label_color(context.palette, flags), half);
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
                    context.palette.get(ColorRole::panel_text));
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
    return over(palette.get(ColorRole::failure).with_alpha(invalid_veil),
                palette.get(ColorRole::document_background));
  }
  return palette.get(ColorRole::document_background);
}

}  // namespace

ArcControlLook::ArcControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo ArcControlLook::info() const {
  // The theme shows the font of the desktop's settings.
  return {.id = arc_look_id,
          .display_name = "Arc",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> ArcControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<ArcWindowDecorator>(text);
}

std::optional<Palette> ArcControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return arc_palette(dark, accent);
}

// --- Labels ---

layout::Alignment ArcControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float ArcControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float ArcControlLook::default_item_spacing(const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in Arc's gray instead of the
// base's own, on the accent in white.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given & ~ControlStateFlags(ControlState::disabled)) {
    if (is_colored_button(given, text_color)) {
      color = label_color(palette, given);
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
            is_colored(flags));
  }

  [[nodiscard]] const gfx::Color* text_color() const {
    return color.has_value() ? &*color : nullptr;
  }

  ControlStateFlags flags;
  std::optional<gfx::Color> color;
};

}  // namespace

void ArcControlLook::draw_label(DrawContext& context, std::string_view label,
                                gfx::Rect rect, const gfx::Color& base,
                                ControlStateFlags flags,
                                const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void ArcControlLook::draw_label(DrawContext& context, std::string_view label,
                                gfx::Rect rect, const gfx::Color& base,
                                ControlStateFlags flags,
                                const layout::Alignment& alignment,
                                const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void ArcControlLook::draw_label(DrawContext& context, std::string_view label,
                                const gfx::Color& base, ControlStateFlags flags,
                                const gfx::Point& where,
                                const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void ArcControlLook::draw_label(DrawContext& context, std::string_view label,
                                gfx::ImageHandle icon, gfx::Rect rect,
                                const gfx::Color& base, ControlStateFlags flags,
                                const layout::Alignment& alignment,
                                const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.text_color());
}

// --- Sizes ---

Insets ArcControlLook::frame_insets(const text::TextSystem& text,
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

Insets ArcControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> ArcControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs and the border of the page below them
  constexpr float tab_bar_height = 25;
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

Insets ArcControlLook::text_control_insets(const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(line_width, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets ArcControlLook::mark_focus_insets(const text::TextSystem& text) const {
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

text::FontRole ArcControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> ArcControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = line_width, .right = line_width, .bottom = line_width};
}

std::optional<gfx::Size> ArcControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation /*orientation*/) const {
  const float side = scaled(slider_thumb, text);
  return gfx::Size{side, side};
}

gfx::Size ArcControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text) + (2 * switch_room),
          scaled(switch_area.h, text) + (2 * switch_room)};
}

// --- Buttons and drop-downs ---

void ArcControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void ArcControlLook::do_draw_button_background(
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

void ArcControlLook::do_draw_button_with_pop_up_background(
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

void ArcControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // widgets::MenuField leaves a pixel between the frame and its bar, which
  // draws the background: the frame's surface lies below both
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void ArcControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Radii inside =
      inner_radii(button_radii(radii, ngui::look::all_borders), 2 * line_width);
  if (const std::optional<Box> box = button_box(context.palette, flags);
      box.has_value()) {
    context.canvas.fill_rrect({.rect = rect, .radii = inside},
                              {.color = box->fill});
  }
  if (shows_focus(flags)) {
    draw_focus_line(context.canvas, rect, label_color(context.palette, flags));
  }
  if (popup_indicator) {
    draw_drop_down(context, rect, flags);
  }
}

void ArcControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_surface(context, rect, button_radii(std::nullopt, borders), flags);
}

// --- Check boxes and radio buttons ---

void ArcControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags) const {
  rect = draw_mark(context, rect, check_radius, Sign::check, flags);
}

void ArcControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags) const {
  rect = draw_mark(context, rect, radio_radius, Sign::dot, flags);
}

// --- Text fields ---

std::optional<gfx::Color> ArcControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return field_color(palette, flags);
}

void ArcControlLook::draw_text_control_border(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              BorderFlags borders) const {
  if (has_area(rect)) {
    const Palette& palette = context.palette;
    const bool disabled = flags.has(ControlState::disabled);
    const bool invalid = !disabled && flags.has(ControlState::invalid);
    const bool ringed = palette.is_dark() && shows_focus(flags) && !invalid;
    gfx::Color line =
        (disabled ? disabled_line : border_shade).for_palette(palette);
    if (invalid) {
      line = palette.get(ColorRole::failure);
    } else if (shows_focus(flags) && !ringed) {
      line = accent_of(palette);
    }
    const gfx::Color fill = field_color(palette, flags);
    const gfx::Radii radii = radii_of(corner_radius, borders);
    draw_box(context.canvas, {.rect = rect, .radii = radii},
             ringed ? accent_of(palette) : fill, line, borders);
    if (ringed) {
      // the dark variant keeps its border and has the accent inside it
      const gfx::Rect inside = inset_sides(rect, 2 * line_width, borders);
      if (has_area(inside)) {
        context.canvas.fill_rrect(
            {.rect = inside, .radii = inner_radii(radii, 2 * line_width)},
            {.color = fill});
      }
    }
  }
  rect = inset_sides(rect, line_width, borders);
}

void ArcControlLook::draw_spinner_button(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags flags,
                                         BorderFlags borders) const {
  if (!has_area(rect)) {
    return;
  }
  // a surface like a button's, with a line at the left of the first one; the
  // focus is the field's
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  const bool last = borders.has(Border::right);
  // NewGUI's spinner says activated for a button the mouse holds
  const bool pressed =
      !disabled && (flags.has(ControlState::clicked) || is_on(flags));
  gfx::Color fill =
      (flags.has(ControlState::hover) ? button_hover : button_fill)
          .for_palette(palette);
  if (disabled) {
    fill = disabled_fill.for_palette(palette);
  } else if (pressed) {
    fill = over(accent_of(palette).with_alpha(spinner_pressed), fill);
  }
  gfx::Rect inside = rect;
  if (!last) {
    draw_lines(context.canvas, inside,
               (disabled ? disabled_line : border_shade).for_palette(palette),
               Border::left);
  }
  if (has_area(inside)) {
    const float corner = last ? corner_radius - line_width : 0;
    context.canvas.fill_rrect(
        {.rect = inside,
         .radii = {.tl = 0, .tr = corner, .br = corner, .bl = 0}},
        {.color = fill});
  }
  rect = square_in(inside, std::min({scaled(spinner_sign, context.text),
                                     inside.width(), inside.height()}));
}

std::optional<gfx::Color> ArcControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the theme keeps the selection's color without the focus
  return accent_of(palette);
}

// --- Sliders ---

gfx::Color ArcControlLook::slider_bar_color(const Palette& palette,
                                            const gfx::Color& /*base*/) const {
  return groove.for_palette(palette);
}

void ArcControlLook::draw_slider_bar(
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
      {.color = disabled ? faded(palette, done, disabled_groove) : done});
  canvas.restore();
}

void ArcControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                     const gfx::Color& /*base*/,
                                     gfx::Color fill_color,
                                     ControlStateFlags flags,
                                     layout::Orientation orientation) const {
  draw_empty_groove(context, band_of(rect, slider_groove, orientation),
                    fill_color, flags.has(ControlState::disabled));
}

void ArcControlLook::draw_slider_thumb(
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
             disabled_fill.for_palette(palette),
             thumb_disabled_line.for_palette(palette));
    return;
  }
  const gfx::Color accent = accent_of(palette);
  if (flags.has(ControlState::clicked)) {
    context.canvas.fill_rrect(capsule_of(circle), {.color = accent});
    return;
  }
  draw_box(context.canvas, capsule_of(circle),
           (flags.has(ControlState::hover) ? button_hover : button_fill)
               .for_palette(palette),
           shows_focus(flags) ? accent : thumb_line.for_palette(palette));
}

void ArcControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void ArcControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void ArcControlLook::draw_slider_hash_marks(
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

void ArcControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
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

  // the thumb and the sign are cut out of the track
  gfx::Color fill =
      (disabled ? switch_disabled : switch_off).for_palette(palette);
  gfx::Color cut =
      (disabled ? thumb_disabled : switch_thumb).for_palette(palette);
  gfx::Color sign =
      (disabled ? sign_disabled : switch_off_sign).for_palette(palette);
  if (on) {
    const gfx::Color accent = accent_of(palette);
    fill = disabled ? faded(palette, accent, disabled_switch) : accent;
    cut = disabled ? cut : legible_on(cut, accent);
    sign = cut;
  }
  canvas.fill_rrect(capsule_of(track), {.color = fill});

  const float side = std::min(track.width(), track.height());
  const float x = on ? track.x1 - side : track.x0;
  const gfx::Rect thumb =
      gfx::Rect{x, track.y0, x + side, track.y0 + side}.inset_by_copy(
          line_width, line_width);
  if (has_area(thumb)) {
    canvas.fill_ellipse(thumb, {.color = cut});
  }
  const float unit = track.height() / switch_area.h;
  const float half = mark_size * unit / 2;
  const float middle = on ? track.x0 + (switch_sign_inset * unit)
                          : track.x1 - (switch_sign_inset * unit);
  const float y = (track.y0 + track.y1) / 2;
  draw_sign(canvas, {middle - half, y - half, middle + half, y + half},
            on ? Sign::check : Sign::cross, sign);
  if (shows_focus(flags)) {
    const float width = std::min(switch_focus_width * unit, track.width());
    draw_focus_line(canvas,
                    {on ? track.x1 - width : track.x0, track.y0,
                     on ? track.x1 : track.x0 + width, track.y1},
                    palette.get(ColorRole::panel_text));
  }
}

// --- Arrows ---

void ArcControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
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

}  // namespace arclook::details

namespace arclook {

std::shared_ptr<const ngui::look::ControlLook> create_arc_look() {
  return std::make_shared<const details::ArcControlLook>();
}

std::expected<void, ngui::Error> register_arc_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(arc_look_id), create_arc_look);
}

}  // namespace arclook
