// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libaginggorillalook/private/aginggorilla_control_look.hpp>

#include <libaginggorillalook/aginggorilla_look.hpp>
#include <libaginggorillalook/private/aginggorilla_colors.hpp>
#include <libaginggorillalook/private/aginggorilla_drawing.hpp>
#include <libaginggorillalook/private/aginggorilla_window_decorator.hpp>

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

// The controls of the look AgingGorilla: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors:
// docs/aginggorilla-look.md.

namespace aginggorillalook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons: a line of text and what lies above and below it ---
constexpr float button_room = 8;
constexpr float menu_field_room = 8;
constexpr float text_field_room = 8;
constexpr float button_side_inset = 8;

// --- Drop-downs: the room at the right for the arrow, which a line parts from
// the label ---
constexpr float drop_down_width = 21;

// --- Check boxes and radio buttons, and the mark in them, that of an item of a
// menu ---
constexpr float mark_size = 13;
constexpr gfx::Size mixed_size{7, 3};
constexpr float dot_size = 5;

// --- Sliders: a groove, and a round button ---
constexpr float slider_groove = 5;
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{34, 17};
// how much lower than the handle the rest of it is, above and below
constexpr float switch_room = 2;

// --- Text fields ---
constexpr float text_side_inset = 4;
// what widgets::TextView keeps above and below its line
constexpr float text_view_inset = 1;

// The height a text field's text view needs for one line.
float text_view_height(const text::TextSystem& system) {
  const text::FontHeight height = system.height(text::FontRole::plain);
  return std::ceil(height.ascent + height.descent + height.leading + 1) +
         (2 * text_view_inset);
}

bool is_pressed(ControlStateFlags flags) {
  return flags.has(ControlState::clicked) && !flags.has(ControlState::disabled);
}

bool is_on(ControlStateFlags flags) {
  return flags.has_any(ControlState::activated |
                       ControlState::partially_activated);
}

// Whether a button shows its border: a flat one only when there is something to
// say.
bool has_surface(ControlStateFlags flags) {
  if (flags.has(ControlState::flat) && flags.has(ControlState::disabled)) {
    return is_on(flags);
  }
  return !flags.has(ControlState::flat) || is_on(flags) || is_pressed(flags) ||
         flags.has(ControlState::hover) || shows_focus(flags);
}

// The color of a sign or a label on a button.
gfx::Color ink_on(const Palette& palette, ControlStateFlags flags) {
  const Theme theme = theme_of(palette);
  if (!is_on(flags)) {
    return text_color_of(theme, flags);
  }
  return flags.has(ControlState::disabled) ? theme.paper : white;
}

// The gold of what is round or small, gray when disabled, turned while held.
Face gold_face(const Palette& palette, ControlStateFlags flags,
               Flow flow = Flow::corner) {
  constexpr gfx::Color gray = hex(0xB4B4B4);
  const bool disabled = flags.has(ControlState::disabled);
  const Face face =
      accent_face(disabled ? gray : accent_of(palette).color, flow);
  return is_pressed(flags) ? turned(face) : face;
}

// The color of a sign on it.
gfx::Color sign_on(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? theme_of(palette).paper
                                           : accent_of(palette).text;
}

// The surface of a button: on that of a title bar.
Face surface_of(const Palette& palette, ControlStateFlags flags) {
  const Theme theme = theme_of(palette);
  const bool disabled = flags.has(ControlState::disabled);
  if (is_on(flags)) {
    const Face face = title_face();
    if (disabled) {
      return gray_face(theme);
    }
    return is_pressed(flags) ? turned(face) : face;
  }
  if (is_pressed(flags)) {
    return pressed_face(theme);
  }
  return !disabled && flags.has(ControlState::hover) ? hover_face(theme)
                                                     : button_face(theme);
}

// The color of the line inside a button that has the focus.
gfx::Color focus_on(const Palette& palette, ControlStateFlags flags) {
  return is_on(flags) ? accent_of(palette).color : mark_color_of(palette);
}

// A button in \a rect; the line around the default one is twice as wide.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  ControlStateFlags flags, BorderFlags borders) {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  gfx::Rect inside = rect;
  if (flags.has(ControlState::default_button)) {
    draw_lines(canvas, inside, theme.line, borders);
  }
  draw_box(canvas, inside, surface_of(context.palette, flags), theme.line,
           borders);
  inside = inset_sides(inside, line_width, borders);
  if (shows_focus(flags)) {
    draw_lines(canvas, inside, focus_on(context.palette, flags), borders);
  }
}

// A button in \a rect, which on return is the area for its label.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_surface(flags)) {
    draw_surface(context, rect, flags, borders);
  }
  rect = inset_sides(rect, control_inset, borders);
}

// The part of a button inside the frame draw_button() drew: NewGUI draws the
// two apart, each with its own idea of where the mouse is.
void draw_button_inside(DrawContext& context, const gfx::Rect& rect,
                        ControlStateFlags flags, BorderFlags borders,
                        float inset) {
  if (!has_surface(flags) || !has_area(rect)) {
    return;
  }
  context.canvas.save();
  context.canvas.clip_rect(rect);
  draw_surface(context, inset_sides(rect, -inset, borders), flags, borders);
  context.canvas.restore();
}

// The arrow at the right end of the button \a rect, on a round button like that
// which opens the menu of a window; in the middle if there is no more room.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const float width =
      std::min(scaled(drop_down_width, context.text), rect.width());
  const float scale = scale_of(context.text);
  const gfx::Rect place = box_in(
      {rect.x1 - width, rect.y0, rect.x1, rect.y1},
      {std::round(ball_size.w * scale), std::round(ball_size.h * scale)});
  if (!has_area(place)) {
    return;
  }
  ControlStateFlags state = flags;
  if (is_on(flags)) {
    state.set(ControlState::clicked, true);
  }
  draw_disk(context.canvas, place, gold_face(context.palette, state), black);
  draw_ball_arrow(context.canvas, place, sign_on(context.palette, flags),
                  scale);
}

// The square of a check box or radio button in \a rect.
gfx::Rect mark_square(const gfx::Rect& rect) {
  const float side = std::min(rect.width(), rect.height());
  return box_in(rect, {side, side});
}

// The groove of a slider whose bar is \a rect: NewGUI gives one of another
// thickness.
gfx::Rect groove_of(const gfx::Rect& rect, layout::Orientation orientation) {
  const bool level = orientation == layout::Orientation::horizontal;
  const float missing =
      std::max(0.0F, slider_groove - (level ? rect.height() : rect.width()));
  return band_of(
      level ? rect.inset_by_copy(0, -missing) : rect.inset_by_copy(-missing, 0),
      slider_groove, orientation);
}

}  // namespace

AgingGorillaControlLook::AgingGorillaControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo AgingGorillaControlLook::info() const {
  // the font is the desktop's
  return {.id = aginggorilla_look_id,
          .display_name = "AgingGorilla",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator>
AgingGorillaControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<AgingGorillaWindowDecorator>(text);
}

std::optional<Palette> AgingGorillaControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return aginggorilla_palette(dark, accent);
}

// --- Labels ---

layout::Alignment AgingGorillaControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float AgingGorillaControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float AgingGorillaControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// Draws a label with \a draw(flags, color): that of a button has the color for
// its surface, that of the chosen tab the one for this, the others that of the
// window.
template <typename Draw>
void draw_colored(const Palette& palette, const gfx::Color& base,
                  ControlStateFlags flags, const gfx::Color* text_color,
                  const Draw& draw) {
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Color ink = text_color_of(theme_of(palette), flags);
  if (text_color != nullptr) {
    if (base == palette.get(ColorRole::control_background) ||
        (!disabled && is_on(flags))) {
      ink = ink_on(palette, flags);
    } else if (!disabled) {
      ink = *text_color;
    }
  }
  draw(flags & ~ControlStateFlags(ControlState::disabled), &ink);
}

}  // namespace

void AgingGorillaControlLook::draw_label(DrawContext& context,
                                         std::string_view label, gfx::Rect rect,
                                         const gfx::Color& base,
                                         ControlStateFlags flags,
                                         const gfx::Color* text_color) const {
  draw_colored(context.palette, base, flags, text_color,
               [&](ControlStateFlags state, const gfx::Color* color) {
                 base_->draw_label(context, label, rect, base, state, color);
               });
}

void AgingGorillaControlLook::draw_label(DrawContext& context,
                                         std::string_view label, gfx::Rect rect,
                                         const gfx::Color& base,
                                         ControlStateFlags flags,
                                         const layout::Alignment& alignment,
                                         const gfx::Color* text_color) const {
  draw_colored(context.palette, base, flags, text_color,
               [&](ControlStateFlags state, const gfx::Color* color) {
                 base_->draw_label(context, label, rect, base, state, alignment,
                                   color);
               });
}

void AgingGorillaControlLook::draw_label(DrawContext& context,
                                         std::string_view label,
                                         const gfx::Color& base,
                                         ControlStateFlags flags,
                                         const gfx::Point& where,
                                         const gfx::Color* text_color) const {
  draw_colored(context.palette, base, flags, text_color,
               [&](ControlStateFlags state, const gfx::Color* color) {
                 base_->draw_label(context, label, base, state, where, color);
               });
}

void AgingGorillaControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  draw_colored(context.palette, base, flags, text_color,
               [&](ControlStateFlags state, const gfx::Color* color) {
                 base_->draw_label(context, label, icon, rect, base, state,
                                   alignment, color);
               });
}

// --- Sizes ---

Insets AgingGorillaControlLook::frame_insets(const text::TextSystem& text,
                                             FrameType frame_type,
                                             ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
    case FrameType::group:
      return even(control_inset);
    case FrameType::menu_field:
      return even(menu_field_inset);
    case FrameType::text_control:
      return even(field_inset);
    case FrameType::scroll_view:
      return even(list_inset);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets AgingGorillaControlLook::background_insets(
    const text::TextSystem& text, BackgroundType background_type,
    ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(button_side_inset, text);
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.right = scaled(drop_down_width, text);
  }
  return insets;
}

std::optional<float> AgingGorillaControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // with the line of the page
  constexpr float tab_bar_room = 7;
  const float line = line_height(text);
  switch (kind) {
    case ControlKind::button:
      return line + button_room;
    case ControlKind::menu_field:
      return line + menu_field_room;
    case ControlKind::text_control:
      return std::max(line + text_field_room,
                      text_view_height(text) + (2 * field_inset));
    case ControlKind::tab_bar:
      return line + tab_bar_room;
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets AgingGorillaControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float side = scaled(text_side_inset, text);
  return {
      .left = side, .top = field_inset, .right = side, .bottom = field_inset};
}

Insets AgingGorillaControlLook::mark_focus_insets(
    const text::TextSystem& text) const {
  // widgets::CheckBox puts its box this far from its top but its label in the
  // middle of its height, which is the font's and 7 pixels: the room centers
  // the box beside the label
  constexpr float label_room = 7;
  const text::FontHeight font = text.height(text::FontRole::plain);
  const float height = std::ceil(font.ascent + font.descent) + label_room;
  const float room =
      std::max(0.0F, std::floor((height - scaled(mark_size, text)) / 2));
  return {.left = 0, .top = room, .right = 0, .bottom = room};
}

text::FontRole AgingGorillaControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

bool AgingGorillaControlLook::has_stepper() const { return true; }

std::optional<gfx::Size> AgingGorillaControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const gfx::Size size{scaled(ball_size.w, text), scaled(ball_size.h, text)};
  return orientation == layout::Orientation::horizontal
             ? size
             : gfx::Size{size.h, size.w};
}

gfx::Size AgingGorillaControlLook::switch_size(
    const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void AgingGorillaControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void AgingGorillaControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags, borders, control_inset);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  // a narrow button, such as that beside a color, keeps room for its arrow
  constexpr float arrow_room = 7;
  const float most =
      std::max(0.0F, (rect.width() - scaled(arrow_room, context.text)) / 2);
  rect.x0 += borders.has(Border::left) ? std::min(insets.left, most) : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? std::min(insets.right, most) : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void AgingGorillaControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags, borders, control_inset);
  if (has_area(rect)) {
    context.canvas.save();
    // the round button needs more room than a label, up to the line
    context.canvas.clip_rect(
        inset_sides(rect, line_width - control_inset, borders));
    draw_drop_down(context, inset_sides(rect, -control_inset, borders), flags);
    context.canvas.restore();
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void AgingGorillaControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  if (has_area(rect)) {
    // it looks the same while it is pressed, as the bar in it
    constexpr ControlStateFlags states =
        ControlStateFlags(ControlState::clicked) | ControlState::activated |
        ControlState::partially_activated;
    draw_surface(context, rect, flags & ~states, borders);
  }
  rect = inset_sides(rect, menu_field_inset, borders);
}

void AgingGorillaControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame. It
  // writes the label in the color of the menus' items; only the part with the
  // arrow says that it is pressed
  constexpr ControlStateFlags states =
      ControlStateFlags(ControlState::flat) | ControlState::clicked |
      ControlState::activated | ControlState::partially_activated |
      ControlState::focused;
  draw_button_inside(context, rect, flags & ~states, ngui::look::all_borders,
                     menu_field_inset);
  if (!popup_indicator || !has_area(rect)) {
    return;
  }
  const gfx::Rect button =
      rect.inset_by_copy(-menu_field_inset, -menu_field_inset);
  draw_drop_down(context, button,
                 flags & ~ControlStateFlags(ControlState::activated));
}

void AgingGorillaControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, theme_of(context.palette).paper);
}

// --- Check boxes and radio buttons ---

namespace {

// A sign of \a size, counted at the font size of 12 pixels, in the middle of
// its room \a rect.
gfx::Rect sign_in(const gfx::Rect& rect, const gfx::Size& size) {
  const float scale = rect.width() / mark_size;
  return box_in(rect, {std::round(size.w * scale), std::round(size.h * scale)});
}

// The surface of a check box or a radio button.
Face mark_face(const Palette& palette, ControlStateFlags flags) {
  if (is_on(flags)) {
    return gold_face(palette, flags);
  }
  const Theme theme = theme_of(palette);
  if (flags.has(ControlState::disabled)) {
    return plain_face(theme.paper);
  }
  return plain_face(is_pressed(flags) ? pressed_face(theme).from : theme.field);
}

// The line of the focus in one of them.
gfx::Color mark_focus(const Palette& palette, ControlStateFlags flags) {
  return is_on(flags) ? sign_on(palette, flags) : mark_color_of(palette);
}

}  // namespace

void AgingGorillaControlLook::draw_check_box(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  const float scale = rect.width() / mark_size;
  draw_box(context.canvas, rect, mark_face(context.palette, flags),
           theme_of(context.palette).line);
  if (shows_focus(flags)) {
    gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
    draw_lines(context.canvas, inside, mark_focus(context.palette, flags));
  }
  const gfx::Color ink = sign_on(context.palette, flags);
  if (flags.has(ControlState::partially_activated) &&
      !flags.has(ControlState::activated)) {
    fill(context.canvas, sign_in(rect, mixed_size), ink);
  } else if (is_on(flags)) {
    draw_cross(context.canvas, rect, ink, scale);
  }
}

void AgingGorillaControlLook::draw_radio_button(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  // round, to tell it from a check box; with the focus its line is wider
  const Face face = mark_face(context.palette, flags);
  const gfx::Color line = theme_of(context.palette).line;
  draw_disk(context.canvas, rect, face, line);
  if (shows_focus(flags)) {
    draw_disk(context.canvas, rect.inset_by_copy(line_width, line_width), face,
              mark_focus(context.palette, flags));
  }
  if (is_on(flags)) {
    context.canvas.fill_ellipse(sign_in(rect, {dot_size, dot_size}),
                                {.color = sign_on(context.palette, flags)});
  }
}

// --- Text fields ---

std::optional<gfx::Color> AgingGorillaControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  return theme_of(palette).field;
}

void AgingGorillaControlLook::draw_text_control_border(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    gfx::Rect inside = rect;
    draw_lines(context.canvas, inside, theme.line, borders);
    fill(context.canvas, inside, theme.field);
    const bool invalid =
        flags.has(ControlState::invalid) && !flags.has(ControlState::disabled);
    if (invalid) {
      draw_lines(context.canvas, inside,
                 context.palette.get(ColorRole::failure), borders);
    } else if (shows_focus(flags)) {
      draw_lines(context.canvas, inside, mark_color_of(context.palette),
                 borders);
    }
  }
  rect = inset_sides(rect, field_inset, borders);
}

void AgingGorillaControlLook::draw_stepper_button(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, ArrowDirection direction) const {
  if (!has_area(rect)) {
    return;
  }
  // a button for each; one that is held is on for NewGUI
  ControlStateFlags state = flags;
  if (is_on(flags)) {
    state.set(ControlState::clicked, true);
    state.set(ControlState::activated, false);
  }
  draw_box(context.canvas, rect, surface_of(context.palette, state),
           theme_of(context.palette).line);
  draw_arrow(context.canvas, rect, direction, ink_on(context.palette, state),
             scale_of(context.text));
}

std::optional<gfx::Color> AgingGorillaControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the text on it keeps its color
  constexpr float pale = 0.5F;
  return mix(theme_of(palette).field, accent_of(palette).color, pale);
}

// --- Sliders ---

namespace {

// The handle of a slider or a switch: a round button.
void draw_thumb(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags) {
  const Face face = gold_face(context.palette, flags);
  draw_disk(context.canvas, rect, face, black);
  if (const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
      shows_focus(flags) && has_area(inside)) {
    draw_disk(context.canvas, inside, face, sign_on(context.palette, flags));
  }
}

}  // namespace

gfx::Color AgingGorillaControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return gray_face(theme_of(palette)).to;
}

void AgingGorillaControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect bar = groove_of(rect, orientation);
  // without a color of the application it is the gray of the line around
  // windows without the focus
  const Theme theme = theme_of(context.palette);
  const Face groove = gray_face(theme);
  draw_box(
      context.canvas, bar,
      right_fill_color == groove.to ? groove : plain_face(right_fill_color),
      theme.line);
  // the part before the thumb only when the application asked for a color
  if (left_fill_color == right_fill_color) {
    return;
  }
  const float scale =
      std::isfinite(slider_scale) ? std::clamp(slider_scale, 0.0F, 1.0F) : 0;
  gfx::Rect before = bar.inset_by_copy(line_width, line_width);
  if (orientation == layout::Orientation::horizontal) {
    before.x1 = before.x0 + (before.width() * scale);
  } else {
    before.y0 = before.y1 - (before.height() * scale);
  }
  fill(context.canvas, before, left_fill_color);
}

void AgingGorillaControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void AgingGorillaControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  if (has_area(rect)) {
    draw_thumb(context, rect, flags);
  }
}

void AgingGorillaControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // there is one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void AgingGorillaControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void AgingGorillaControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = theme_of(context.palette).rule;
  // they stand beside the groove
  const float thickness = slider_groove;
  const float middle =
      horizontal ? (rect.y0 + rect.y1) / 2 : (rect.x0 + rect.x1) / 2;
  const float side = std::floor(middle - (thickness / 2));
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
    draw_row(side - tick_length);
  }
  if (has(HashMarkLocation::bottom_or_right)) {
    draw_row(side + thickness);
  }
}

// --- Switches ---

void AgingGorillaControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a slider with two places: on, the thumb is at the right end and the rest is
  // a title bar, over whose edges it stands
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  const Theme theme = theme_of(context.palette);
  const float room = std::min(scaled(switch_room, context.text),
                              std::floor(rect.height() / 4));
  draw_box(context.canvas, rect.inset_by_copy(0, room),
           on && !disabled ? title_face() : gray_face(theme), theme.line);
  const float width = std::min(
      std::round(rect.height() * ball_size.w / ball_size.h), rect.width());
  const float left = on ? rect.x1 - width : rect.x0;
  draw_thumb(context, {left, rect.y0, left + width, rect.y1}, flags);
}

// --- Arrows ---

void AgingGorillaControlLook::draw_arrow_shape(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ArrowDirection direction, ControlStateFlags flags, float tint) const {
  // An item of a menu gives the color of its text and lightens it by this; the
  // others give what the arrow stands on.
  constexpr float menu_tint = 0.75F;
  constexpr float same = 0.001F;
  const Palette& palette = context.palette;
  const bool in_menu =
      std::fabs(tint - menu_tint) < same &&
      (base == palette.get(ColorRole::menu_item_text) ||
       base == palette.get(ColorRole::menu_selected_item_text));
  if (!has_area(rect)) {
    return;
  }
  gfx::Color ink = in_menu ? text_color_of(theme_of(palette), flags)
                           : ink_on(palette, flags);
  if (in_menu && !flags.has(ControlState::disabled)) {
    ink = base;
  }
  draw_arrow(context.canvas, rect, direction, ink, scale_of(context.text));
}

}  // namespace aginggorillalook::details

namespace aginggorillalook {

std::shared_ptr<const ngui::look::ControlLook> create_aginggorilla_look() {
  return std::make_shared<const details::AgingGorillaControlLook>();
}

std::expected<void, ngui::Error> register_aginggorilla_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(aginggorilla_look_id),
                      create_aginggorilla_look);
}

}  // namespace aginggorillalook
