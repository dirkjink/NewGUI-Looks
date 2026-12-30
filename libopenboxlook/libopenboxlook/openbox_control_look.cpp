// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenboxlook/private/openbox_control_look.hpp>

#include <libopenboxlook/openbox_look.hpp>
#include <libopenboxlook/private/openbox_colors.hpp>
#include <libopenboxlook/private/openbox_drawing.hpp>
#include <libopenboxlook/private/openbox_window_decorator.hpp>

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
#include <array>
#include <cmath>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>

// The controls of the look Openbox: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/openbox-look.md.

namespace openboxlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons: a line of text and what lies above and below it ---
constexpr float button_room = 8;
constexpr float menu_field_room = 8;
constexpr float text_field_room = 8;
constexpr float button_side_inset = 4;

// --- Drop-downs: the room at the right for the arrow, which a line parts from
// the label ---
constexpr float drop_down_width = 18;

// --- Check boxes and radio buttons, and the mark in them, that of an item of a
// menu ---
constexpr float mark_size = 13;

// --- Sliders: the groove is as high as the handle below a window ---
constexpr float slider_groove = 5;
constexpr gfx::Size slider_thumb{11, 18};
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{36, 16};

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
  if (is_pressed(flags) ||
      (is_on(flags) && !flags.has(ControlState::disabled))) {
    return accent_of(palette).text;
  }
  return text_color_of(theme_of(palette), flags);
}

// A button in \a rect; the line around the default one is twice as wide.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  ControlStateFlags flags, BorderFlags borders) {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const Accent accent = accent_of(context.palette);
  gfx::Rect inside = inset_sides(rect, line_width, borders);
  if (is_pressed(flags)) {
    draw_raised(canvas, rect, theme, borders);
    draw_pressed(canvas, inside, accent.pressed);
  } else if (is_on(flags)) {
    draw_box(canvas, rect, theme,
             flags.has(ControlState::disabled)
                 ? Ends{.top = theme.slot, .bottom = theme.slot}
                 : accent.face,
             borders);
  } else {
    draw_raised(canvas, rect, theme, borders);
  }
  if (flags.has(ControlState::default_button)) {
    draw_lines(canvas, inside, theme.line, borders);
  }
  if (shows_focus(flags)) {
    draw_lines(canvas, inside,
               is_on(flags) || is_pressed(flags)
                   ? ink_on(context.palette, flags)
                   : focus_color_of(context.palette),
               borders);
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

// The arrow at the right end of the button \a rect, and the line before it.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  constexpr float line_inset = 3;
  const float width = scaled(drop_down_width, context.text);
  if (rect.width() <= width) {
    return;
  }
  const gfx::Color ink = ink_on(context.palette, flags);
  const gfx::Rect place{rect.x1 - width, rect.y0, rect.x1 - line_width,
                        rect.y1};
  fill(
      context.canvas,
      {place.x0, rect.y0 + line_inset, place.x0 + line_width,
       rect.y1 - line_inset},
      flags.has(ControlState::disabled) ? ink : theme_of(context.palette).line);
  draw_arrow(context.canvas,
             {place.x0 + line_width, place.y0, place.x1, place.y1},
             ArrowDirection::down, ink, scale_of(context.text));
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

OpenboxControlLook::OpenboxControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo OpenboxControlLook::info() const {
  // the font is the desktop's
  return {.id = openbox_look_id,
          .display_name = "Openbox",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> OpenboxControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<OpenboxWindowDecorator>(text);
}

std::optional<Palette> OpenboxControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return openbox_palette(dark, accent);
}

// --- Labels ---

layout::Alignment OpenboxControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float OpenboxControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float OpenboxControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// Draws a label with \a draw(flags, color): a disabled one is gray, one on a
// button that is pressed or on, or on the chosen tab, has the color for that.
template <typename Draw>
void draw_colored(const Palette& palette, ControlStateFlags flags,
                  const gfx::Color* text_color, const Draw& draw) {
  const bool disabled = flags.has(ControlState::disabled);
  // other labels, such as those of check boxes, stand beside their control and
  // have no color of their own
  if (!disabled &&
      (text_color == nullptr || !(is_pressed(flags) || is_on(flags)))) {
    draw(flags, text_color);
    return;
  }
  const gfx::Color ink = ink_on(palette, flags);
  draw(flags & ~ControlStateFlags(ControlState::disabled), &ink);
}

}  // namespace

void OpenboxControlLook::draw_label(DrawContext& context,
                                    std::string_view label, gfx::Rect rect,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const gfx::Color* text_color) const {
  draw_colored(context.palette, flags, text_color,
               [&](ControlStateFlags state, const gfx::Color* color) {
                 base_->draw_label(context, label, rect, base, state, color);
               });
}

void OpenboxControlLook::draw_label(DrawContext& context,
                                    std::string_view label, gfx::Rect rect,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const layout::Alignment& alignment,
                                    const gfx::Color* text_color) const {
  draw_colored(context.palette, flags, text_color,
               [&](ControlStateFlags state, const gfx::Color* color) {
                 base_->draw_label(context, label, rect, base, state, alignment,
                                   color);
               });
}

void OpenboxControlLook::draw_label(DrawContext& context,
                                    std::string_view label,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const gfx::Point& where,
                                    const gfx::Color* text_color) const {
  draw_colored(context.palette, flags, text_color,
               [&](ControlStateFlags state, const gfx::Color* color) {
                 base_->draw_label(context, label, base, state, where, color);
               });
}

void OpenboxControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  draw_colored(context.palette, flags, text_color,
               [&](ControlStateFlags state, const gfx::Color* color) {
                 base_->draw_label(context, label, icon, rect, base, state,
                                   alignment, color);
               });
}

// --- Sizes ---

Insets OpenboxControlLook::frame_insets(const text::TextSystem& text,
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

Insets OpenboxControlLook::background_insets(const text::TextSystem& text,
                                             BackgroundType background_type,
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

std::optional<float> OpenboxControlLook::control_height(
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

Insets OpenboxControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float side = scaled(text_side_inset, text);
  return {
      .left = side, .top = field_inset, .right = side, .bottom = field_inset};
}

Insets OpenboxControlLook::mark_focus_insets(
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

text::FontRole OpenboxControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

bool OpenboxControlLook::has_stepper() const { return true; }

std::optional<gfx::Size> OpenboxControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const gfx::Size size{scaled(slider_thumb.w, text),
                       scaled(slider_thumb.h, text)};
  return orientation == layout::Orientation::horizontal
             ? size
             : gfx::Size{size.h, size.w};
}

gfx::Size OpenboxControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void OpenboxControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void OpenboxControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags, borders, control_inset);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void OpenboxControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags, borders, control_inset);
  if (has_area(rect)) {
    context.canvas.save();
    context.canvas.clip_rect(rect);
    draw_drop_down(context, inset_sides(rect, -control_inset, borders), flags);
    context.canvas.restore();
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void OpenboxControlLook::do_draw_menu_field_frame(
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

void OpenboxControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame. It
  // writes the label in the color of the menus' items: on a pressed or blue
  // button that could not be read, so only the arrow says that it is pressed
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
  const float width = scaled(drop_down_width, context.text) - line_width;
  if (is_pressed(flags) && rect.width() > width) {
    draw_pressed(context.canvas, {button.x1 - width, rect.y0, rect.x1, rect.y1},
                 accent_of(context.palette).pressed);
  }
  draw_drop_down(context, button,
                 flags & ~ControlStateFlags(ControlState::activated));
}

void OpenboxControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, theme_of(context.palette).paper);
}

// --- Check boxes and radio buttons ---

namespace {

// A radio button: its line, that of the focus and the field, and the disk in it
constexpr auto circle_rows = std::to_array<std::string_view>(
    {"....#####....", "..##aaaaa##..", ".#aaoooooaa#.", ".#aoooooooa#.",
     "#aoooooooooa#", "#aoooooooooa#", "#aoooooooooa#", "#aoooooooooa#",
     "#aoooooooooa#", ".#aoooooooa#.", ".#aaoooooaa#.", "..##aaaaa##..",
     "....#####...."});
constexpr auto disk_rows = std::to_array<std::string_view>(
    {".###.", "#####", "#####", "#####", ".###."});
// what is neither on nor off: the sign of the button that minimizes
constexpr auto mixed_rows =
    std::to_array<std::string_view>({"#######", "#######", "#######"});

// A sign of \a size, counted at the font size of 12 pixels, in the middle of
// its room \a rect.
gfx::Rect sign_in(const gfx::Rect& rect, const gfx::Size& size) {
  const float scale = rect.width() / mark_size;
  return box_in(rect, {std::round(size.w * scale), std::round(size.h * scale)});
}

// The colors of a check box or a radio button.
struct MarkColors {
  Ends field{};
  gfx::Color edge{};
  gfx::Color mark{};
};

MarkColors mark_colors(const Palette& palette, ControlStateFlags flags) {
  const Theme theme = theme_of(palette);
  const Accent accent = accent_of(palette);
  const auto even = [](const gfx::Color& color) {
    return Ends{.top = color, .bottom = color};
  };
  MarkColors colors{.field = even(theme.field), .mark = accent.text};
  if (flags.has(ControlState::disabled)) {
    colors = {.field = even(theme.paper), .mark = theme.gray};
  } else if (is_pressed(flags)) {
    colors.field = even(accent.pressed);
  } else if (is_on(flags)) {
    colors.field = accent.face;
  }
  if (shows_focus(flags)) {
    colors.edge = is_on(flags) || is_pressed(flags) ? accent.text
                                                    : focus_color_of(palette);
  }
  return colors;
}

}  // namespace

void OpenboxControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const MarkColors colors = mark_colors(context.palette, flags);
  gfx::Rect box = rect;
  draw_lines(canvas, box, theme_of(context.palette).line);
  fill(canvas, box, gradient(box, colors.field));
  if (shows_focus(flags)) {
    draw_lines(canvas, box, colors.edge);
  }
  if (is_on(flags)) {
    const std::span<const std::string_view> sign =
        flags.has(ControlState::activated)
            ? std::span<const std::string_view>(cross_rows)
            : mixed_rows;
    draw_pattern(canvas, sign_in(rect, size_of(sign)), sign, '#', colors.mark);
  }
}

void OpenboxControlLook::draw_radio_button(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const MarkColors colors = mark_colors(context.palette, flags);
  draw_pattern(canvas, rect, circle_rows, '#', theme_of(context.palette).line);
  // one color, the middle one: the rows of the pattern are drawn alone
  constexpr float half = 0.5F;
  const gfx::Color field = mix(colors.field.top, colors.field.bottom, half);
  draw_pattern(canvas, rect, circle_rows, 'o', field);
  draw_pattern(canvas, rect, circle_rows, 'a',
               shows_focus(flags) ? colors.edge : field);
  if (is_on(flags)) {
    draw_pattern(canvas, sign_in(rect, size_of(disk_rows)), disk_rows, '#',
                 colors.mark);
  }
}

// --- Text fields ---

std::optional<gfx::Color> OpenboxControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  return theme_of(palette).field;
}

void OpenboxControlLook::draw_text_control_border(DrawContext& context,
                                                  gfx::Rect& rect,
                                                  const gfx::Color& /*base*/,
                                                  ControlStateFlags flags,
                                                  BorderFlags borders) const {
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
      draw_lines(context.canvas, inside, focus_color_of(context.palette),
                 borders);
    }
  }
  rect = inset_sides(rect, field_inset, borders);
}

void OpenboxControlLook::draw_stepper_button(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags flags,
                                             ArrowDirection direction) const {
  if (!has_area(rect)) {
    return;
  }
  // a button for each; one that is held is on for NewGUI
  ControlStateFlags state = flags;
  if (is_on(flags)) {
    state.set(ControlState::clicked, true);
    state.set(ControlState::activated, false);
  }
  draw_surface(context, rect, state & ~ControlStateFlags(ControlState::focused),
               ngui::look::all_borders);
  draw_arrow(context.canvas, rect, direction, ink_on(context.palette, state),
             scale_of(context.text));
}

std::optional<gfx::Color> OpenboxControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the text on it keeps its color
  constexpr float pale = 0.5F;
  return mix(theme_of(palette).field, accent_of(palette).face.top, pale);
}

// --- Sliders ---

namespace {

// The handle of a slider or a switch.
void draw_thumb(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags) {
  // on it says nothing: a switch shows that beside it
  constexpr ControlStateFlags on = ControlStateFlags(ControlState::activated) |
                                   ControlState::partially_activated;
  draw_surface(context, rect, flags & ~on, ngui::look::all_borders);
}

}  // namespace

gfx::Color OpenboxControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return theme_of(palette).slot;
}

void OpenboxControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect bar = groove_of(rect, orientation);
  const Theme theme = theme_of(context.palette);
  // without a color of the application it is the handle below a window
  const bool own = right_fill_color == theme.slot;
  draw_box(context.canvas, bar, theme,
           own ? handle_of(theme) : ends_of(context.palette, right_fill_color));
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
  fill(context.canvas, before,
       gradient(before, ends_of(context.palette, left_fill_color)));
}

void OpenboxControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void OpenboxControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  if (has_area(rect)) {
    draw_thumb(context, rect, flags);
  }
}

void OpenboxControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // there is one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void OpenboxControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void OpenboxControlLook::draw_slider_hash_marks(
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

void OpenboxControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a slider with two places: on, the thumb is at the right end and the rest
  // has the color of progress bars
  const Theme theme = theme_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  const Ends off{.top = disabled ? theme.paper : theme.slot,
                 .bottom = disabled ? theme.paper : theme.slot};
  draw_box(context.canvas, rect, theme,
           on && !disabled ? ends_of(context.palette,
                                     context.palette.get(ColorRole::status_bar))
                           : off);
  const float middle = std::floor((rect.x0 + rect.x1) / 2);
  gfx::Rect thumb = rect;
  (on ? thumb.x0 : thumb.x1) = middle;
  if (has_area(thumb)) {
    draw_thumb(context, thumb, flags);
  }
}

// --- Arrows ---

void OpenboxControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& base,
                                          ArrowDirection direction,
                                          ControlStateFlags flags,
                                          float tint) const {
  // An item of a menu gives the color of its text, which is white on a selected
  // one, and lightens it by this; the others give what the arrow stands on.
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
  const gfx::Color ink = text_color_of(theme_of(palette), flags);
  if (in_menu) {
    // it has the color of the label
    const gfx::Color color = flags.has(ControlState::disabled) ? ink : base;
    draw_arrow(context.canvas, rect, direction, color, scale_of(context.text));
    return;
  }
  draw_arrow(context.canvas, rect, direction, ink, scale_of(context.text));
}

}  // namespace openboxlook::details

namespace openboxlook {

std::shared_ptr<const ngui::look::ControlLook> create_openbox_look() {
  return std::make_shared<const details::OpenboxControlLook>();
}

std::expected<void, ngui::Error> register_openbox_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(openbox_look_id), create_openbox_look);
}

}  // namespace openboxlook
