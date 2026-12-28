// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenmentlook/private/enlightenment_control_look.hpp>

#include <libenlightenmentlook/enlightenment_look.hpp>
#include <libenlightenmentlook/private/enlightenment_colors.hpp>
#include <libenlightenmentlook/private/enlightenment_drawing.hpp>
#include <libenlightenmentlook/private/enlightenment_window_decorator.hpp>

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

// The controls of the look Enlightenment: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors:
// docs/enlightenment-look.md.

namespace enlightenmentlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
// with the room for the shadow, edge_room, on both sides
constexpr float button_size = 31;
constexpr float button_side_inset = 6;
constexpr Shade button_held{.light = hex(0xB8B8B8), .dark = hex(0x505050)};
constexpr Shade button_held_text{.light = hex(0x000000), .dark = hex(0xFFFFFF)};
constexpr Shade button_disabled_text{.light = hex(0x808080),
                                     .dark = hex(0x606060)};
// A button the mouse holds is smaller by this on every side.
constexpr float held_inset = 1;
// The strip at the right end of a drop-down, its room, and that of the text
constexpr float strip_width = 5;
constexpr Shade strip_disabled{.light = hex(0xF0F0F0), .dark = hex(0x606060)};
constexpr float drop_down_room = 13;
// how far inside its bounds widgets::MenuField has its bar
constexpr float menu_bar_inset = 2;

// --- Check boxes and radio buttons ---
constexpr float mark_room = 4;
constexpr Shade mark_disabled{.light = hex(0x838383), .dark = hex(0x767676)};
constexpr gfx::Size bar_size{7, 2};

// --- Sliders ---
constexpr float slider_thumb = 14;
constexpr float slider_groove = 4;
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{88, 15};
constexpr float switch_room = 4;

// --- Text fields ---
constexpr float field_size = 27;
constexpr float text_side_inset = 6;
constexpr float spinner_sign = 16;
constexpr float text_selection = 0.5F;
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

// Whether a button is in the accent: the default one, and one that is on, as
// the selected part of the theme's segments.
bool is_accented(ControlStateFlags flags) {
  return flags.has(ControlState::default_button) || is_on(flags);
}

// The surface of a button; std::nullopt for a flat one at rest.
std::optional<gfx::Color> button_face(const Palette& palette,
                                      ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    if (is_accented(flags)) {
      return disabled_field.for_palette(palette);
    }
    return flags.has(ControlState::flat)
               ? std::nullopt
               : std::optional(palette.get(ColorRole::panel_background));
  }
  if (is_held(flags)) {
    return button_held.for_palette(palette);
  }
  if (is_accented(flags)) {
    return accent_of(palette);
  }
  if (flags.has(ControlState::flat) && !flags.has(ControlState::hover)) {
    return std::nullopt;
  }
  return palette.get(ColorRole::control_background);
}

// The color of a button's label.
gfx::Color button_text(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return button_disabled_text.for_palette(palette);
  }
  if (is_held(flags)) {
    return button_held_text.for_palette(palette);
  }
  return is_accented(flags) ? text_on(palette, accent_of(palette))
                            : palette.get(ColorRole::control_text);
}

const Shadow& shadow_of(ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return disabled_shadow;
  }
  return is_held(flags) ? held_shadow : button_shadow;
}

// The surface of a button in \a rect, smaller while the mouse holds it.
gfx::Rect face_rect(const gfx::Rect& rect, ControlStateFlags flags,
                    BorderFlags borders) {
  const bool held = is_held(flags) && !flags.has(ControlState::disabled);
  return held ? inset_sides(rect, held_inset, borders) : rect;
}

// A button in \a rect, which on return is its surface. The corners are the
// theme's square ones unless the caller asks for others.
void draw_frame(DrawContext& context, gfx::Rect& rect,
                const std::optional<gfx::Radii>& radii, ControlStateFlags flags,
                BorderFlags borders) {
  const gfx::Rect room = rect;
  rect = inset_sides(rect, edge_room, borders);
  if (const std::optional<gfx::Color> face =
          button_face(context.palette, flags);
      face.has_value()) {
    draw_raised(context.canvas,
                {.rect = face_rect(rect, flags, borders),
                 .radii = radii.value_or(gfx::Radii{})},
                *face, shadow_of(flags), room);
  }
  if (shows_focus(flags)) {
    // on a button in the accent the brackets would not be seen in it
    draw_brackets(context.canvas, room,
                  is_accented(flags)
                      ? context.palette.get(ColorRole::panel_text)
                      : accent_of(context.palette),
                  bracket_line);
  }
}

// The surface in draw_frame()'s outline once more, since NewGUI draws the two
// apart.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  const std::optional<gfx::Radii>& radii,
                  ControlStateFlags flags, BorderFlags borders) {
  const gfx::Rect shown = face_rect(rect, flags, borders);
  if (const std::optional<gfx::Color> face =
          button_face(context.palette, flags);
      face.has_value() && has_area(shown)) {
    context.canvas.fill_rrect(
        {.rect = shown, .radii = radii.value_or(gfx::Radii{})},
        {.color = *face});
  }
}

// The strip that shows a button to be a drop-down, at the right end of its
// surface \a face.
void draw_strip(DrawContext& context, const gfx::Rect& face,
                ControlStateFlags flags) {
  const Palette& palette = context.palette;
  gfx::Color color = accent_of(palette);
  if (flags.has(ControlState::disabled)) {
    color = strip_disabled.for_palette(palette);
  } else if (is_held(flags) || is_accented(flags)) {
    color = strong_text.for_palette(palette);
  }
  draw_face(
      context.canvas,
      {std::max(face.x0, face.x1 - strip_width), face.y0, face.x1, face.y1},
      color);
}

// The brackets of the focus in \a room around the small \a control.
void draw_brackets_around(DrawContext& context, const gfx::Rect& control,
                          float room) {
  draw_brackets(context.canvas, control.inset_by_copy(-room, -room),
                accent_of(context.palette), bracket_line_small);
}

// The square of a check box or radio button in the middle of \a rect.
gfx::Rect mark_square(const gfx::Rect& rect) {
  return square_in(rect, std::max(rect.width(), rect.height()));
}

// What lies below a sign: a check mark, a switch's knob.
gfx::Color trough(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return disabled_field.for_palette(palette);
  }
  return flags.has(ControlState::clicked)
             ? held_field.for_palette(palette)
             : palette.get(ColorRole::document_background);
}

// A sign that has \a color at rest.
gfx::Color sign_color(const Palette& palette, ControlStateFlags flags,
                      const gfx::Color& color) {
  if (flags.has(ControlState::disabled)) {
    return disabled_text.for_palette(palette);
  }
  return flags.has(ControlState::clicked) ? strong_text.for_palette(palette)
                                          : color;
}

}  // namespace

EnlightenmentControlLook::EnlightenmentControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo EnlightenmentControlLook::info() const {
  // The theme shows the font of the desktop's settings.
  return {.id = enlightenment_look_id,
          .display_name = "Enlightenment",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator>
EnlightenmentControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<EnlightenmentWindowDecorator>(text);
}

std::optional<Palette> EnlightenmentControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return enlightenment_palette(dark, accent);
}

// --- Labels ---

layout::Alignment EnlightenmentControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float EnlightenmentControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float EnlightenmentControlLook::default_item_spacing(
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
            (is_on(flags) ||
             flags.has_any(ControlState::clicked | ControlState::disabled)));
  }

  [[nodiscard]] const gfx::Color* text_color() const {
    return color.has_value() ? &*color : nullptr;
  }

  ControlStateFlags flags;
  std::optional<gfx::Color> color;
};

}  // namespace

void EnlightenmentControlLook::draw_label(DrawContext& context,
                                          std::string_view label,
                                          gfx::Rect rect,
                                          const gfx::Color& base,
                                          ControlStateFlags flags,
                                          const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void EnlightenmentControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::Rect rect,
    const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void EnlightenmentControlLook::draw_label(DrawContext& context,
                                          std::string_view label,
                                          const gfx::Color& base,
                                          ControlStateFlags flags,
                                          const gfx::Point& where,
                                          const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void EnlightenmentControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.text_color());
}

// --- Sizes ---

Insets EnlightenmentControlLook::frame_insets(const text::TextSystem& text,
                                              FrameType frame_type,
                                              ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
    case FrameType::menu_field:
      return even(edge_room);
    case FrameType::scroll_view:
      return even(line_width);
    case FrameType::text_control:
      return even(field_line);
    case FrameType::group:
      return even(group_room + group_padding);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets EnlightenmentControlLook::background_insets(
    const text::TextSystem& text, BackgroundType background_type,
    ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(button_side_inset, text);
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.left = scaled(button_side_inset, text);
    insets.right = scaled(drop_down_room, text);
  }
  return insets;
}

std::optional<float> EnlightenmentControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  constexpr float tab_bar_height = 27;
  switch (kind) {
    case ControlKind::button:
    case ControlKind::menu_field:
      return scaled(button_size, text);
    case ControlKind::text_control:
      // the text never lies on the line of the focus
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * field_line));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets EnlightenmentControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(field_line, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets EnlightenmentControlLook::mark_focus_insets(
    const text::TextSystem& text) const {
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

text::FontRole EnlightenmentControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<gfx::Color> EnlightenmentControlLook::group_background(
    const Palette& palette) const {
  // widgets::GroupBox puts the label above the surface, as the theme does
  return palette.get(ColorRole::panel_background);
}

std::optional<Insets> EnlightenmentControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  // above the line of the field's focus
  return Insets{.left = 0, .top = 0, .right = 0, .bottom = field_line};
}

std::optional<gfx::Size> EnlightenmentControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation /*orientation*/) const {
  const float side = scaled(slider_thumb, text);
  return gfx::Size{side, side};
}

gfx::Size EnlightenmentControlLook::switch_size(
    const text::TextSystem& text) const {
  return {scaled(switch_area.w, text) + (2 * switch_room),
          scaled(switch_area.h, text) + (2 * switch_room)};
}

// --- Buttons and drop-downs ---

void EnlightenmentControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, radii, flags, borders);
}

void EnlightenmentControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, radii, flags, borders);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void EnlightenmentControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, radii, flags, borders);
  if (has_area(rect)) {
    draw_strip(context, face_rect(rect, flags, borders), flags);
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void EnlightenmentControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, radii, flags, borders);
}

void EnlightenmentControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // widgets::MenuField puts its bar, which draws this, into the room for the
  // shadow
  const gfx::Rect inside = rect.inset_by_copy(edge_room - menu_bar_inset,
                                              edge_room - menu_bar_inset);
  draw_surface(context, inside, radii, flags, ngui::look::all_borders);
  if (popup_indicator) {
    draw_strip(context, face_rect(inside, flags, ngui::look::all_borders),
               flags);
  }
}

void EnlightenmentControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_surface(context, rect, std::nullopt, flags, borders);
}

// --- Check boxes and radio buttons ---

void EnlightenmentControlLook::draw_check_box(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  draw_face(context.canvas, rect, trough(palette, flags));
  if (is_on(flags)) {
    const float unit = rect.width() / mark_size;
    const gfx::Color sign =
        flags.has(ControlState::disabled)
            ? mark_disabled.for_palette(palette)
            : sign_color(palette, flags, palette.get(ColorRole::control_mark));
    if (flags.has(ControlState::partially_activated)) {
      draw_face(context.canvas,
                square_in(rect, bar_size.w * unit)
                    .inset_by_copy(0, (bar_size.w - bar_size.h) / 2 * unit),
                sign);
    } else {
      draw_check(context.canvas, rect, sign);
    }
  }
  if (shows_focus(flags)) {
    draw_brackets_around(context, rect, mark_room);
  }
}

void EnlightenmentControlLook::draw_radio_button(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  // one that is on is a disk in the text's color
  const Palette& palette = context.palette;
  context.canvas.fill_ellipse(
      rect,
      {.color = is_on(flags) ? sign_color(palette, flags,
                                          palette.get(ColorRole::control_mark))
                             : trough(palette, flags)});
  if (shows_focus(flags)) {
    draw_brackets_around(context, rect, mark_room);
  }
}

// --- Text fields ---

std::optional<gfx::Color> EnlightenmentControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  // the same in every state
  return palette.get(ColorRole::document_background);
}

void EnlightenmentControlLook::draw_text_control_border(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  const Palette& palette = context.palette;
  draw_face(context.canvas, rect, palette.get(ColorRole::document_background));
  // without a border; the focus and a value that is not allowed are a line at
  // the bottom
  const bool invalid =
      flags.has(ControlState::invalid) && !flags.has(ControlState::disabled);
  if (invalid || shows_focus(flags)) {
    draw_face(
        context.canvas,
        {rect.x0, std::max(rect.y0, rect.y1 - field_line), rect.x1, rect.y1},
        invalid ? palette.get(ColorRole::failure) : accent_of(palette));
  }
  rect = inset_sides(rect, field_line, borders);
}

void EnlightenmentControlLook::draw_spinner_button(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // only the sign, as in the theme; NewGUI's spinner says activated for a
  // button the mouse holds
  if (!flags.has(ControlState::disabled) &&
      (flags.has(ControlState::clicked) || is_on(flags))) {
    draw_face(context.canvas, rect, button_held.for_palette(context.palette));
  }
  rect = square_in(rect, std::min({scaled(spinner_sign, context.text),
                                   rect.width(), rect.height()}));
}

std::optional<gfx::Color> EnlightenmentControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the theme keeps the selection's color without the focus
  return over(accent_of(palette).with_alpha(text_selection),
              palette.get(ColorRole::document_background));
}

// --- Sliders ---

gfx::Color EnlightenmentControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return palette.get(ColorRole::document_background);
}

void EnlightenmentControlLook::draw_slider_bar(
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
    done = disabled_text.for_palette(palette);
  }
  gfx::Canvas& canvas = context.canvas;
  draw_face(canvas, bar,
            disabled ? disabled_field.for_palette(palette) : right_fill_color);
  const float scale =
      std::isfinite(slider_scale) ? std::clamp(slider_scale, 0.0F, 1.0F) : 0;
  gfx::Rect before = bar;
  if (orientation == layout::Orientation::horizontal) {
    before.x1 = bar.x0 + (bar.width() * scale);
  } else {
    before.y0 = bar.y1 - (bar.height() * scale);
  }
  draw_face(canvas, before, done);
}

void EnlightenmentControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_face(context.canvas, band_of(rect, slider_groove, orientation),
            flags.has(ControlState::disabled)
                ? disabled_field.for_palette(context.palette)
                : fill_color);
}

void EnlightenmentControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  if (!has_area(rect)) {
    return;
  }
  // A disk in the text's color. The theme puts brackets around the whole
  // slider, which NewGUI does not hand over: the focus colors the disk.
  const Palette& palette = context.palette;
  const gfx::Color rest = shows_focus(flags)
                              ? accent_of(palette)
                              : palette.get(ColorRole::control_mark);
  context.canvas.fill_ellipse(rect,
                              {.color = sign_color(palette, flags, rest)});
}

void EnlightenmentControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void EnlightenmentControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void EnlightenmentControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = page_line.for_palette(context.palette);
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

void EnlightenmentControlLook::draw_switch(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags) const {
  // the rectangle keeps the room of the focus
  const gfx::Rect track = rect.inset_by_copy(switch_room, switch_room);
  if (!has_area(rect) || !has_area(track)) {
    return;
  }
  // a square knob at one end, and beside it the state in a word
  const Palette& palette = context.palette;
  const gfx::Color accent = accent_of(palette);
  const bool on = flags.has(ControlState::activated);
  draw_face(context.canvas, track, trough(palette, flags));
  const float side = std::min(track.height(), track.width());
  const float x = on ? track.x1 - side : track.x0;
  draw_face(context.canvas, {x, track.y0, x + side, track.y1},
            sign_color(palette, flags, accent));

  constexpr text::FontRole role = text::FontRole::plain;
  const std::string_view word = on ? "ON" : "OFF";
  const float width = context.text.string_width(word, role);
  if (const float room = track.width() - side; width <= room) {
    const text::FontHeight font = context.text.height(role);
    const gfx::Point where{
        (on ? track.x0 : track.x0 + side) + ((room - width) / 2),
        (track.y0 + track.y1 + font.ascent - font.descent) / 2};
    context.text.shape(word, role)
        .draw(context.canvas, where,
              {.color = sign_color(
                   palette, flags,
                   on ? accent : palette.get(ColorRole::panel_text))});
  }
  if (shows_focus(flags)) {
    draw_brackets_around(context, track, switch_room);
  }
}

// --- Arrows ---

void EnlightenmentControlLook::draw_arrow_shape(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ArrowDirection direction, ControlStateFlags flags, float /*tint*/) const {
  // the theme draws every arrow in the text's color, not in a tint of what
  // lies below it
  draw_arrow(context.canvas, rect, direction,
             flags.has(ControlState::disabled)
                 ? disabled_text.for_palette(context.palette)
                 : context.palette.get(ColorRole::control_text),
             scaled(2 * arrow_half, context.text) / 2);
}

}  // namespace enlightenmentlook::details

namespace enlightenmentlook {

std::shared_ptr<const ngui::look::ControlLook> create_enlightenment_look() {
  return std::make_shared<const details::EnlightenmentControlLook>();
}

std::expected<void, ngui::Error> register_enlightenment_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(enlightenment_look_id),
                      create_enlightenment_look);
}

}  // namespace enlightenmentlook
