// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libadwaitalook/private/adwaita_control_look.hpp>

#include <libadwaitalook/adwaita_look.hpp>
#include <libadwaitalook/private/adwaita_colors.hpp>
#include <libadwaitalook/private/adwaita_drawing.hpp>
#include <libadwaitalook/private/adwaita_window_decorator.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/paint.hpp>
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

// The controls of the Adwaita look: labels, buttons, check boxes, text fields,
// sliders and switches. Menus and lists are in adwaita_control_look_lists.cpp,
// tabs, frames and bars in adwaita_control_look_containers.cpp. All sizes and
// colors: docs/adwaita-look.md.

namespace adwaitalook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float control_size = 34;  // buttons, drop-downs, text fields
constexpr float control_radius = 9;
constexpr float button_side_inset = 4.5F;
// a spinner's buttons, inside its field
constexpr Ink spinner_line{0.10F};
constexpr float spinner_sign = 16;
constexpr Ink spinner_hover{0.07F};
constexpr Ink spinner_pressed{0.16F};
constexpr Ink button_fill{0.10F};
constexpr Ink button_hover{0.15F};
constexpr Ink button_pressed{0.30F};
constexpr Ink button_on_hover{0.35F};
constexpr Ink button_disabled_on{0.15F};
constexpr Ink flat_hover{0.07F};
constexpr Ink flat_pressed{0.16F};
constexpr Ink flat_on{0.10F};
constexpr Ink flat_on_hover{0.13F};
// what lies over the accent under the mouse and pressed
constexpr gfx::Color accent_hover = hex(0xFFFFFF, 0.1F);
constexpr gfx::Color accent_pressed = hex(0x000000, 0.2F);
constexpr gfx::Color on_accent = hex(0xFFFFFF);
constexpr float disabled_opacity = 0.5F;
// a drop-down's arrow: its middle from the control's right edge
constexpr float drop_down_inset = 18;
constexpr float drop_down_room = 28;

// --- Check boxes and radio buttons ---
constexpr float mark_size = 20;
constexpr float check_radius = 6;
constexpr float mark_line = 2;
constexpr Ink mark_off{0.15F};
constexpr Ink mark_off_hover{0.20F};
constexpr Ink mark_off_pressed{0.25F};
constexpr Ink mark_off_disabled{0.075F};
constexpr gfx::Rect mixed_bar{4, 8, 16, 12};
constexpr float radio_dot = 8;

// --- Sliders and switches ---
constexpr float slider_thickness = 4;
constexpr float slider_thumb = 20;
constexpr Shade thumb_fill{.light = hex(0xFFFFFF), .dark = hex(0xD2D2D3)};
constexpr gfx::Color thumb_hover = hex(0xFFFFFF);
constexpr gfx::Color thumb_edge = hex(0x000000, 0.1F);
constexpr Shade disabled_thumb{.light = hex(0xFDFDFD), .dark = hex(0x7A7A7D)};
constexpr Ink disabled_trough{0.075F};
constexpr float tick_length = 6;
constexpr float tick_opacity = 0.55F;
// The track with the room for the focus ring around it
constexpr gfx::Size switch_track{46, 26};
constexpr float switch_room = focus_gap + focus_width;
constexpr float switch_inset = 3;
constexpr Ink switch_off{0.15F};
constexpr Ink switch_hover{0.20F};
constexpr Ink switch_pressed{0.25F};
constexpr Shadow knob_shadow{
    .drop = 2, .blur = 4, .spread = 0, .opacity = 0.2F};

// --- Text fields ---
constexpr Ink field_fill{0.10F};
constexpr float text_side_inset = 9;
// what widgets::TextView keeps above and below its line
constexpr float text_view_inset = 1;

// The height a text field's text view needs for one line.
float text_view_height(const text::TextSystem& system) {
  const text::FontHeight height = system.height(text::FontRole::plain);
  return std::ceil(height.ascent + height.descent + height.leading + 1) +
         (2 * text_view_inset);
}

// The surface of a text field on \a panel in a state. The theme's fields have
// no border, only this tint.
gfx::Color field_color(const Palette& palette, const gfx::Color& panel,
                       ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return over(disabled_fill.translucent(palette), panel);
  }
  if (flags.has(ControlState::invalid)) {
    return over(palette.get(ColorRole::failure).with_alpha(field_fill.amount),
                panel);
  }
  return over(field_fill.translucent(palette), panel);
}

bool is_pressed(ControlStateFlags flags) {
  return flags.has_any(ControlState::clicked | ControlState::activated |
                       ControlState::partially_activated);
}

// The accent as the surface of a control in a state.
gfx::Color accent_fill(const Palette& palette, ControlStateFlags flags) {
  const gfx::Color accent = accent_of(palette);
  if (flags.has(ControlState::disabled)) {
    return over(accent.with_alpha(disabled_opacity),
                palette.get(ColorRole::panel_background));
  }
  if (flags.has(ControlState::clicked)) {
    return over(accent_pressed, accent);
  }
  return flags.has(ControlState::hover) ? over(accent_hover, accent) : accent;
}

// What is drawn on accent_fill().
gfx::Color on_accent_fill(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? over(on_accent.with_alpha(disabled_opacity),
                    palette.get(ColorRole::panel_background))
             : on_accent;
}

// The color of a flat button's surface; none at rest.
std::optional<gfx::Color> flat_button_color(const Palette& palette,
                                            ControlStateFlags flags) {
  const bool pressed = is_pressed(flags);
  const bool hover = flags.has(ControlState::hover);
  if (flags.has(ControlState::disabled)) {
    return pressed ? std::optional(disabled_fill.for_palette(palette))
                   : std::nullopt;
  }
  if (flags.has(ControlState::clicked)) {
    return flat_pressed.for_palette(palette);
  }
  if (pressed) {
    return (hover ? flat_on_hover : flat_on).for_palette(palette);
  }
  return hover ? std::optional(flat_hover.for_palette(palette)) : std::nullopt;
}

// The color of a button's surface; none for a flat button at rest.
std::optional<gfx::Color> button_color(const Palette& palette,
                                       ControlStateFlags flags) {
  if (flags.has(ControlState::flat)) {
    return flat_button_color(palette, flags);
  }
  const bool pressed = is_pressed(flags);
  const bool hover = flags.has(ControlState::hover);
  if (flags.has(ControlState::default_button)) {
    return accent_fill(palette,
                       pressed ? flags | ControlState::clicked : flags);
  }
  if (flags.has(ControlState::disabled)) {
    return (pressed ? button_disabled_on : disabled_fill).for_palette(palette);
  }
  if (pressed) {
    const bool held = flags.has(ControlState::clicked);
    return (hover && !held ? button_on_hover : button_pressed)
        .for_palette(palette);
  }
  return (hover ? button_hover : button_fill).for_palette(palette);
}

bool shows_focus(ControlStateFlags flags) {
  return flags.has(ControlState::focused) && !flags.has(ControlState::disabled);
}

// Takes the focus from a state.
constexpr ControlStateFlags unfocused{ControlState::focused};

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

// The outermost pixel of a button in \a rect, which shrinks by it: the button
// has no border, but NewGUI draws the two apart.
void draw_frame(DrawContext& context, gfx::Rect& rect, const gfx::Radii& radii,
                ControlStateFlags flags, BorderFlags borders) {
  const gfx::RRect outer{.rect = rect, .radii = radii};
  const auto color = button_color(context.palette, flags);
  if (color.has_value() && has_area(rect)) {
    // all of it: a ring would leave a seam where it meets the surface
    context.canvas.fill_rrect(outer, {.color = *color});
  }
  if (shows_focus(flags)) {
    fill_border(context.canvas, outer, line_width, borders,
                focus_color(context.palette));
  }
  rect = inset_sides(rect, line_width, borders);
}

// The button's surface inside draw_frame()'s pixel, with the inner half of the
// focus ring. \a radii are the button's outer ones.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  const gfx::Radii& radii, ControlStateFlags flags,
                  BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::RRect surface{.rect = rect,
                           .radii = inner_radii(radii, line_width)};
  const auto color = button_color(context.palette, flags);
  if (color.has_value()) {
    context.canvas.fill_rrect(surface, {.color = *color});
  }
  if (shows_focus(flags)) {
    fill_border(context.canvas, surface, focus_width - line_width, borders,
                focus_color(context.palette));
  }
}

// The arrow of a drop-down whose surface is \a rect.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const Palette& palette = context.palette;
  gfx::Color color = palette.get(ColorRole::control_text);
  if (flags.has(ControlState::default_button)) {
    color = on_accent_fill(palette, flags);
  } else if (flags.has(ControlState::disabled)) {
    color = disabled_text.for_palette(palette);
  }
  const float x = rect.x1 + line_width - scaled(drop_down_inset, context.text);
  const float half = scaled(icon_size, context.text) / 2;
  if (x - half < rect.x0) {
    return;
  }
  draw_arrow(context.canvas, {x - half, rect.y0, x + half, rect.y1},
             ArrowDirection::down, color, 2 * half);
}

// The color of a check box or radio button: its surface when it is on or
// pressed, its ring otherwise.
gfx::Color mark_color(const Palette& palette, ControlStateFlags flags,
                      bool on) {
  if (on) {
    return accent_fill(palette, flags);
  }
  if (flags.has(ControlState::disabled)) {
    return mark_off_disabled.for_palette(palette);
  }
  if (flags.has(ControlState::clicked)) {
    return mark_off_pressed.for_palette(palette);
  }
  return (flags.has(ControlState::hover) ? mark_off_hover : mark_off)
      .for_palette(palette);
}

bool is_on(ControlStateFlags flags) {
  return flags.has_any(ControlState::activated |
                       ControlState::partially_activated);
}

// The box of a check box or radio button in the middle of \a rect, rounded by
// \a radius at the theme's size; gives the box.
gfx::Rect draw_mark_box(DrawContext& context, const gfx::Rect& rect,
                        float radius, ControlStateFlags flags) {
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
  const bool on = is_on(flags);
  const gfx::Paint paint{.color = mark_color(context.palette, flags, on)};
  const gfx::RRect inner = shape(-mark_line);
  const bool filled = on || (flags.has(ControlState::clicked) &&
                             !flags.has(ControlState::disabled));
  if (filled || !has_area(inner.rect)) {
    canvas.fill_rrect(shape(0), paint);
  } else {
    canvas.fill_ring(shape(0), inner, paint);
  }
  if (shows_focus(flags)) {
    canvas.fill_ring(shape(focus_gap + focus_width), shape(focus_gap),
                     {.color = focus_color(context.palette)});
  }
  return box;
}

}  // namespace

AdwaitaControlLook::AdwaitaControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo AdwaitaControlLook::info() const {
  // The theme shows the font of GNOME's settings, Adwaita Sans unless the user
  // chose another one. Where the desktop names none, the fonts are NewGUI's:
  // it brings no Adwaita Sans.
  return {.id = adwaita_look_id,
          .display_name = "Adwaita",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> AdwaitaControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<AdwaitaWindowDecorator>(text);
}

std::optional<Palette> AdwaitaControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return adwaita_palette(dark, accent);
}

// --- Labels ---

layout::Alignment AdwaitaControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float AdwaitaControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float AdwaitaControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in Adwaita's gray instead of the
// base's own, white on the default button.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given) {
    if (given.has(ControlState::disabled)) {
      color = given.has(ControlState::default_button)
                  ? on_accent_fill(palette, given)
                  : disabled_text.for_palette(palette);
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

void AdwaitaControlLook::draw_label(DrawContext& context,
                                    std::string_view label, gfx::Rect rect,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void AdwaitaControlLook::draw_label(DrawContext& context,
                                    std::string_view label, gfx::Rect rect,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const layout::Alignment& alignment,
                                    const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void AdwaitaControlLook::draw_label(DrawContext& context,
                                    std::string_view label,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const gfx::Point& where,
                                    const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void AdwaitaControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.text_color());
}

// --- Sizes ---

Insets AdwaitaControlLook::frame_insets(const text::TextSystem& text,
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

Insets AdwaitaControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> AdwaitaControlLook::control_height(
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

Insets AdwaitaControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(control_size);
  const float room =
      std::max(focus_width, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets AdwaitaControlLook::mark_focus_insets(
    const text::TextSystem& text) const {
  // widgets::CheckBox puts its box this far from its top but its label in the
  // middle of its height, which is the font's and 7 pixels: the room centers
  // the box beside the label
  constexpr float label_room = 7;
  const text::FontHeight font = text.height(text::FontRole::plain);
  const float height = std::ceil(font.ascent + font.descent) + label_room;
  const float room =
      std::max(focus_gap + focus_width,
               std::floor((height - scaled(mark_size, text)) / 2));
  return {.left = focus_gap + focus_width,
          .top = room,
          .right = focus_gap + focus_width,
          .bottom = room};
}

Insets AdwaitaControlLook::button_focus_insets(const text::TextSystem& /*text*/,
                                               ControlStateFlags flags) const {
  // The ring lies inside a button's edge, except where it would not be seen on
  // the accent.
  const float room =
      flags.has(ControlState::default_button) ? focus_gap + focus_width : 0;
  return {.left = room, .top = room, .right = room, .bottom = room};
}

text::FontRole AdwaitaControlLook::button_font_role() const {
  return text::FontRole::bold;
}

text::FontRole AdwaitaControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<gfx::Color> AdwaitaControlLook::group_background(
    const Palette& palette) const {
  // The window's color, so that nothing is filled to see. With it
  // widgets::GroupBox asks for the label's place (group_label_insets()) and
  // puts its content clear of the rounded corners (frame_insets()).
  return palette.get(ColorRole::panel_background);
}

std::optional<Insets> AdwaitaControlLook::group_label_insets(
    const text::TextSystem& /*text*/) const {
  // the theme's margin of 4 around the label, inside the border
  constexpr float margin = 4;
  return Insets{.left = line_width + margin,
                .top = line_width + margin,
                .right = line_width + margin,
                .bottom = margin};
}

std::optional<Insets> AdwaitaControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = line_width, .right = line_width, .bottom = line_width};
}

std::optional<gfx::Size> AdwaitaControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation /*orientation*/) const {
  const float side = scaled(slider_thumb, text);
  return gfx::Size{side, side};
}

gfx::Size AdwaitaControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_track.w, text) + (2 * switch_room),
          scaled(switch_track.h, text) + (2 * switch_room)};
}

// --- Buttons and drop-downs ---

void AdwaitaControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void AdwaitaControlLook::draw_button_focus_ring(DrawContext& context,
                                                const gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags) const {
  if (!shows_focus(flags)) {
    return;
  }
  fill_border(
      context.canvas,
      {.rect = rect,
       .radii = gfx::Radii::uniform(control_radius + focus_gap + focus_width)},
      focus_width, ngui::look::all_borders, focus_color(context.palette));
}

void AdwaitaControlLook::do_draw_button_background(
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

void AdwaitaControlLook::do_draw_button_with_pop_up_background(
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

void AdwaitaControlLook::do_draw_menu_field_frame(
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
                borders, focus_color(context.palette));
  }
}

void AdwaitaControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  draw_surface(context, rect, button_radii(radii, ngui::look::all_borders),
               flags & ~unfocused, ngui::look::all_borders);
  if (popup_indicator && has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
}

void AdwaitaControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_surface(context, rect, button_radii(std::nullopt, borders), flags,
               borders);
}

// --- Check boxes and radio buttons ---

void AdwaitaControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  const gfx::Rect box = draw_mark_box(context, rect, check_radius, flags);
  rect = box;
  if (!has_area(box)) {
    return;
  }
  const gfx::Color mark = on_accent_fill(context.palette, flags);
  if (flags.has(ControlState::partially_activated)) {
    const float unit = box.width() / mark_size;
    context.canvas.fill_rrect(
        capsule_of(
            {box.x0 + (mixed_bar.x0 * unit), box.y0 + (mixed_bar.y0 * unit),
             box.x0 + (mixed_bar.x1 * unit), box.y0 + (mixed_bar.y1 * unit)}),
        {.color = mark});
  } else if (flags.has(ControlState::activated)) {
    draw_check_mark(context.canvas, box, mark);
  }
}

void AdwaitaControlLook::draw_radio_button(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags) const {
  const gfx::Rect box = draw_mark_box(context, rect, mark_size / 2, flags);
  rect = box;
  if (is_on(flags) && has_area(box)) {
    context.canvas.fill_ellipse(
        square_in(box, radio_dot * box.width() / mark_size),
        {.color = on_accent_fill(context.palette, flags)});
  }
}

// --- Text fields ---

std::optional<gfx::Color> AdwaitaControlLook::text_control_background(
    const Palette& palette, const gfx::Color& panel,
    ControlStateFlags flags) const {
  return field_color(palette, panel, flags);
}

void AdwaitaControlLook::draw_text_control_border(DrawContext& context,
                                                  gfx::Rect& rect,
                                                  const gfx::Color& base,
                                                  ControlStateFlags flags,
                                                  BorderFlags borders) const {
  const gfx::Rect inner = inset_sides(rect, line_width, borders);
  if (!has_area(rect) || !has_area(inner)) {
    rect = inner;
    return;
  }
  const Palette& palette = context.palette;
  const gfx::RRect outer{.rect = rect,
                         .radii = button_radii(std::nullopt, borders)};
  context.canvas.fill_rrect(outer,
                            {.color = field_color(palette, base, flags)});
  if (shows_focus(flags)) {
    fill_border(context.canvas, outer, focus_width, borders,
                flags.has(ControlState::invalid)
                    ? palette.get(ColorRole::failure).with_alpha(focus_opacity)
                    : focus_color(palette));
  }
  rect = inner;
}

void AdwaitaControlLook::draw_spinner_button(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags flags,
                                             BorderFlags borders) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  // The button lies in the round of the field's corners, one pixel inside it,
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
      canvas.fill_rrect(surface,
                        {.color = spinner_pressed.translucent(palette)});
    } else if (flags.has(ControlState::hover)) {
      canvas.fill_rrect(surface, {.color = spinner_hover.translucent(palette)});
    }
  }
  canvas.fill_rect(
      {area.x0, area.y0, std::min(area.x0 + line_width, area.x1), area.y1},
      {.color = spinner_line.translucent(palette)});
  rect = square_in(rect, std::min({scaled(spinner_sign, context.text),
                                   rect.width(), rect.height()}));
}

std::optional<gfx::Color> AdwaitaControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags flags) const {
  // translucent, as text fields and documents have different backgrounds
  constexpr float focused_opacity = 0.28F;
  constexpr Ink unfocused{0.10F};
  return flags.has(ControlState::focused)
             ? accent_of(palette).with_alpha(focused_opacity)
             : unfocused.translucent(palette);
}

// --- Sliders ---

gfx::Color AdwaitaControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return trough.for_palette(palette);
}

void AdwaitaControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_thickness, orientation);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const bool disabled = flags.has(ControlState::disabled);
  canvas.fill_rrect(
      capsule_of(bar),
      {.color = disabled ? disabled_trough.for_palette(context.palette)
                         : right_fill_color});
  // widgets::Slider gives another color for the part before the thumb only
  // when the application asked for one; the theme always fills it
  if (disabled || left_fill_color == right_fill_color) {
    // a pressed slider keeps the color it has under the mouse
    left_fill_color = accent_fill(
        context.palette, flags & ~ControlStateFlags(ControlState::clicked));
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

void AdwaitaControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color fill_color, ControlStateFlags /*flags*/,
    layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_thickness, orientation);
  if (has_area(bar)) {
    context.canvas.fill_rrect(capsule_of(bar), {.color = fill_color});
  }
}

void AdwaitaControlLook::draw_slider_thumb(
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
  if (!disabled) {
    draw_shadow(canvas, capsule_of(circle), knob_shadow);
  }
  canvas.fill_ring(capsule_of(circle.inset_by_copy(-line_width, -line_width)),
                   capsule_of(circle),
                   {.color = disabled ? thumb_edge.with_alpha(thumb_edge.a *
                                                              disabled_opacity)
                                      : thumb_edge});
  gfx::Color fill = thumb_fill.for_palette(palette);
  if (disabled) {
    fill = disabled_thumb.for_palette(palette);
  } else if (flags.has_any(ControlState::hover | ControlState::clicked)) {
    fill = thumb_hover;
  }
  canvas.fill_ellipse(circle, {.color = fill});
  if (shows_focus(flags)) {
    canvas.fill_ring(
        capsule_of(circle.inset_by_copy(-focus_width, -focus_width)),
        capsule_of(circle), {.color = focus_color(palette)});
  }
}

void AdwaitaControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void AdwaitaControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void AdwaitaControlLook::draw_slider_hash_marks(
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

void AdwaitaControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags) const {
  // the track; around it lies the room switch_size() has for the focus ring
  const gfx::Rect track = rect.inset_by_copy(switch_room, switch_room);
  if (!has_area(rect) || !has_area(track)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  const bool pressed = flags.has(ControlState::clicked);
  const bool hover = flags.has(ControlState::hover);
  gfx::Color color = switch_off.for_palette(palette);
  if (on) {
    color = accent_fill(palette, flags);
  } else if (disabled) {
    color = disabled_trough.for_palette(palette);
  } else if (pressed) {
    color = switch_pressed.for_palette(palette);
  } else if (hover) {
    color = switch_hover.for_palette(palette);
  }
  const gfx::RRect shape = capsule_of(track);
  canvas.fill_rrect(shape, {.color = color});
  const gfx::Rect room = track.inset_by_copy(switch_inset, switch_inset);
  if (has_area(room)) {
    const float side = std::min(room.width(), room.height());
    const float x = on ? room.x1 - side : room.x0;
    const gfx::Rect knob{x, room.y0, x + side, room.y0 + side};
    if (!disabled) {
      canvas.save();
      canvas.clip_rrect(shape);
      draw_shadow(canvas, capsule_of(knob), knob_shadow);
      canvas.restore();
    }
    gfx::Color fill = thumb_fill.for_palette(palette);
    if (disabled) {
      fill = on ? on_accent_fill(palette, flags)
                : disabled_thumb.for_palette(palette);
    } else if (on || hover || pressed) {
      fill = thumb_hover;
    }
    canvas.fill_ellipse(knob, {.color = fill});
  }
  if (shows_focus(flags)) {
    fill_border(canvas, capsule_of(rect), focus_width, ngui::look::all_borders,
                focus_color(palette));
  }
}

// --- Arrows ---

void AdwaitaControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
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
             scaled(icon_size, context.text));
}

}  // namespace adwaitalook::details

namespace adwaitalook {

std::shared_ptr<const ngui::look::ControlLook> create_adwaita_look() {
  return std::make_shared<const details::AdwaitaControlLook>();
}

std::expected<void, ngui::Error> register_adwaita_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(adwaita_look_id), create_adwaita_look);
}

}  // namespace adwaitalook
