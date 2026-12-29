// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libxfcelook/private/xfce_control_look.hpp>

#include <libxfcelook/private/xfce_colors.hpp>
#include <libxfcelook/private/xfce_drawing.hpp>
#include <libxfcelook/private/xfce_window_decorator.hpp>
#include <libxfcelook/xfce_look.hpp>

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
#include <string>
#include <string_view>

// The controls of the look Xfce: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/xfce-look.md.

namespace xfcelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons: a line of text and what lies above and below it ---
constexpr float button_room = 14;
// 4 less than measured: NewGUI places the text at the top, as in an item of a
// menu, and it would stand too high
constexpr float menu_field_room = 12;
constexpr float text_field_room = 10;
constexpr float button_side_inset = 4;

// --- Drop-downs: the room at the right and the middle of the sign, from the
// button's edge; its two arrows ---
constexpr float drop_down_width = 22;
constexpr float drop_down_sign = 11;
constexpr float drop_down_arrow = 7;
constexpr float drop_down_gap = 4;

// --- Check boxes and radio buttons ---
constexpr float mark_size = 11;

// --- Sliders ---
constexpr float slider_groove = 17;
constexpr gfx::Size slider_thumb{31, 15};
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{40, 17};

// --- The arrow of a spinner's button ---
constexpr float stepper_arrow = 5;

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

bool is_hot(ControlStateFlags flags) {
  return flags.has(ControlState::hover) && !flags.has(ControlState::disabled);
}

// Whether a button shows its border: a flat one only when there is something to
// say.
bool has_surface(ControlStateFlags flags) {
  return !flags.has(ControlState::flat) || is_on(flags) || is_pressed(flags) ||
         is_hot(flags) || shows_focus(flags);
}

// How a button is drawn: its color, and whether it is sunk.
struct ButtonLook {
  gfx::Color face{};
  Relief relief = Relief::raised;
};

ButtonLook button_look_of(const Theme& theme, ControlStateFlags flags) {
  if (is_pressed(flags) || is_on(flags)) {
    return {.face = theme.pressed, .relief = Relief::sunk};
  }
  return {.face = is_hot(flags) ? theme.chosen : theme.paper};
}

// A button in \a rect.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  ControlStateFlags flags, BorderFlags borders) {
  const ButtonLook look = button_look_of(theme_of(context.palette), flags);
  draw_box(context.canvas, rect, surface_of(look.face),
           {.relief = look.relief, .borders = borders});
}

// The color of what is written on a button.
gfx::Color sign_color_of(const Theme& theme, ControlStateFlags flags) {
  const bool accent = is_hot(flags) && !is_pressed(flags) && !is_on(flags);
  return accent ? theme.chosen_text : text_color_of(theme, flags);
}

// A button in \a rect, which on return is the area for its label.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_surface(flags)) {
    draw_surface(context, rect, flags, borders);
    if (shows_focus(flags)) {
      draw_dotted(context.canvas,
                  inset_sides(rect, control_inset - line_width, borders),
                  sign_color_of(theme_of(context.palette), flags));
    }
  }
  rect = inset_sides(rect, control_inset, borders);
}

// The part of a button inside the frame draw_button() drew: NewGUI draws the
// two apart, and the gradient reaches from the one into the other.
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

// An arrow; a disabled one is gray with a light copy a pixel to the lower
// right.
void draw_sign(DrawContext& context, const gfx::Rect& rect,
               ArrowDirection direction, const gfx::Color& color, bool disabled,
               float side) {
  if (disabled) {
    const Theme theme = theme_of(context.palette);
    draw_arrow(context.canvas, rect.offset_by_copy(line_width, line_width),
               direction, surface_of(theme.paper).light, side);
  }
  draw_arrow(context.canvas, rect, direction, color, side);
}

// The sign of the drop-down \a rect: an arrow up above one down.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const float side = scaled(drop_down_arrow, context.text);
  const float height = std::floor((side + 1) / 2);
  const float left =
      std::floor(rect.x1 - scaled(drop_down_sign, context.text) - (side / 2));
  const float top = rect.y0 + std::ceil((rect.height() - drop_down_gap) / 2);
  if (left <= rect.x0) {
    return;
  }
  const bool disabled = flags.has(ControlState::disabled);
  const gfx::Color color = sign_color_of(theme_of(context.palette), flags);
  draw_sign(context, {left, top - height, left + side, top}, ArrowDirection::up,
            color, disabled, side);
  const float below = top + drop_down_gap;
  draw_sign(context, {left, below, left + side, below + height},
            ArrowDirection::down, color, disabled, side);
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

XfceControlLook::XfceControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo XfceControlLook::info() const {
  // the font is the desktop's, as in GTK
  return {.id = xfce_look_id,
          .display_name = "Xfce",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> XfceControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<XfceWindowDecorator>(text);
}

std::optional<Palette> XfceControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return xfce_palette(dark, accent);
}

// --- Labels ---

layout::Alignment XfceControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float XfceControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float XfceControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// Draws a label with \a draw(by, flags, color): once, or disabled twice, in
// gray over a light one a pixel to the lower right. widgets::Button gives a
// color, which would be black on the accent of one under the mouse.
template <typename Draw>
void draw_etched(const Palette& palette, ControlStateFlags flags,
                 const gfx::Color* text_color, bool has_shadow,
                 const Draw& draw) {
  const Theme theme = theme_of(palette);
  if (!flags.has(ControlState::disabled)) {
    const bool accent = text_color != nullptr && is_hot(flags) &&
                        !is_pressed(flags) && !is_on(flags);
    draw(0.0F, flags, accent ? &theme.chosen_text : text_color);
    return;
  }
  const ControlStateFlags enabled =
      flags & ~ControlStateFlags(ControlState::disabled);
  if (has_shadow) {
    const gfx::Color light = surface_of(theme.paper).light;
    draw(line_width, enabled, &light);
  }
  draw(0.0F, enabled, &theme.gray);
}

}  // namespace

void XfceControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::Rect rect, const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const gfx::Color* text_color) const {
  draw_etched(context.palette, flags, text_color, true,
              [&](float by, ControlStateFlags state, const gfx::Color* color) {
                base_->draw_label(context, label, rect.offset_by_copy(by, by),
                                  base, state, color);
              });
}

void XfceControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::Rect rect, const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const layout::Alignment& alignment,
                                 const gfx::Color* text_color) const {
  draw_etched(context.palette, flags, text_color, true,
              [&](float by, ControlStateFlags state, const gfx::Color* color) {
                base_->draw_label(context, label, rect.offset_by_copy(by, by),
                                  base, state, alignment, color);
              });
}

void XfceControlLook::draw_label(DrawContext& context, std::string_view label,
                                 const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const gfx::Point& where,
                                 const gfx::Color* text_color) const {
  draw_etched(context.palette, flags, text_color, true,
              [&](float by, ControlStateFlags state, const gfx::Color* color) {
                base_->draw_label(context, label, base, state,
                                  gfx::Point{where.x + by, where.y + by},
                                  color);
              });
}

void XfceControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::ImageHandle icon, gfx::Rect rect,
                                 const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const layout::Alignment& alignment,
                                 const gfx::Color* text_color) const {
  // an icon would be there twice
  draw_etched(context.palette, flags, text_color, icon == gfx::ImageHandle{},
              [&](float by, ControlStateFlags state, const gfx::Color* color) {
                base_->draw_label(context, label, icon,
                                  rect.offset_by_copy(by, by), base, state,
                                  alignment, color);
              });
}

// --- Sizes ---

Insets XfceControlLook::frame_insets(const text::TextSystem& text,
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
    case FrameType::text_control:
    case FrameType::scroll_view:
      return even(field_inset);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets XfceControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> XfceControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the chosen tab, whose last row is the page's line
  constexpr float tab_bar_room = 14;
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

Insets XfceControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float side = scaled(text_side_inset, text);
  return {
      .left = side, .top = field_inset, .right = side, .bottom = field_inset};
}

Insets XfceControlLook::mark_focus_insets(const text::TextSystem& text) const {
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

text::FontRole XfceControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

bool XfceControlLook::has_stepper() const { return true; }

std::optional<gfx::Size> XfceControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const gfx::Size size{scaled(slider_thumb.w, text),
                       scaled(slider_thumb.h, text)};
  return orientation == layout::Orientation::horizontal
             ? size
             : gfx::Size{size.h, size.w};
}

gfx::Size XfceControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void XfceControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void XfceControlLook::do_draw_button_background(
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

void XfceControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags, borders, control_inset);
  if (has_area(rect)) {
    draw_drop_down(context, inset_sides(rect, -control_inset, borders), flags);
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

namespace {

// A drop-down does not answer to the mouse: NewGUI writes its text in the color
// of other text, which could not be read on the accent.
ControlStateFlags still(ControlStateFlags flags) {
  return flags & ~ControlStateFlags(ControlState::hover);
}

}  // namespace

void XfceControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  if (has_area(rect)) {
    draw_surface(context, rect, still(flags), borders);
    if (shows_focus(flags)) {
      // beside the line: the bar covers the rest
      draw_dotted(context.canvas, inset_sides(rect, line_width, borders),
                  theme_of(context.palette).ink);
    }
  }
  rect = inset_sides(rect, field_inset, borders);
}

void XfceControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame
  const ControlStateFlags state = still(flags);
  draw_button_inside(context, rect,
                     state & ~ControlStateFlags(ControlState::flat),
                     ngui::look::all_borders, field_inset);
  if (popup_indicator && has_area(rect)) {
    draw_drop_down(context, rect.inset_by_copy(-field_inset, -field_inset),
                   state);
  }
}

void XfceControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, theme_of(context.palette).paper);
}

// --- Check boxes and radio buttons ---

namespace {

// The pixels of a radio button, as measured: its dark and its light edge, its
// face, and the dot of one that is on.
constexpr auto radio_rows = std::to_array<std::string_view>(
    {"...ddddd...", "..dfffffd..", ".dfffffffl.", "dfffooofffl", "dffoooooffl",
     "dffoooooffl", "dffoooooffl", "dfffooofffl", ".dfffffffl.", "..lfffffl..",
     "...lllll..."});

// The dots of the focus in it
constexpr auto radio_focus = std::to_array<std::string_view>(
    {"...........", "....#.#....", "..#.....#..", "...........", ".#.......#.",
     "...........", ".#.......#.", "...........", "..#.....#..", "....#.#....",
     "..........."});

// The mark of a check box, with the box around it
constexpr auto check_rows = std::to_array<std::string_view>(
    {"...........", "...........", "..##...##..", "..###.###..", "...#####...",
     "....###....", "...#####...", "..###.###..", "..##...##..", "...........",
     "..........."});

// The colors of a check box or radio button.
struct MarkColors {
  gfx::Color dark{};   // its edge above and at the left
  gfx::Color light{};  // its edge below and at the right
  gfx::Color face{};
};

MarkColors mark_colors_of(const Theme& theme, ControlStateFlags flags) {
  if (is_pressed(flags)) {
    const Surface pressed = surface_of(theme.pressed);
    return {.dark = pressed.dark, .light = pressed.light, .face = pressed.face};
  }
  const Surface paper = surface_of(theme.paper);
  const bool plain = flags.has(ControlState::disabled) || is_hot(flags);
  return {.dark = paper.dark,
          .light = paper.light,
          .face = plain ? theme.paper : theme.field};
}

}  // namespace

void XfceControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const MarkColors colors = mark_colors_of(theme, flags);
  constexpr BorderFlags upper = BorderFlags(Border::left) | Border::top;
  fill(canvas, rect, colors.face);
  gfx::Rect edge = rect;
  draw_lines(canvas, edge, colors.light, ngui::look::all_borders & ~upper);
  edge = rect;
  draw_lines(canvas, edge, colors.dark, upper);
  if (shows_focus(flags)) {
    draw_dotted(canvas, rect.inset_by_copy(line_width, line_width), theme.ink);
  }
  // the engine shows one between on and off like one that is off
  if (flags.has(ControlState::activated)) {
    draw_pattern(canvas, rect, check_rows, '#', theme.ink);
  } else if (flags.has(ControlState::partially_activated)) {
    constexpr float inset = 3;
    fill(canvas, rect.inset_by_copy(inset, inset), theme.gray);
  }
}

void XfceControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const MarkColors colors = mark_colors_of(theme, flags);
  draw_pattern(canvas, rect, radio_rows, 'd', colors.dark);
  draw_pattern(canvas, rect, radio_rows, 'l', colors.light);
  draw_pattern(canvas, rect, radio_rows, 'f', colors.face);
  draw_pattern(canvas, rect, radio_rows, 'o',
               is_on(flags) ? theme.ink : colors.face);
  if (shows_focus(flags)) {
    draw_pattern(canvas, rect, radio_focus, '#', theme.ink);
  }
}

// --- Text fields ---

std::optional<gfx::Color> XfceControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  const Theme theme = theme_of(palette);
  return flags.has(ControlState::disabled) ? theme.paper : theme.field;
}

void XfceControlLook::draw_text_control_border(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               BorderFlags borders) const {
  if (has_area(rect)) {
    // the cursor alone shows the focus
    const Theme theme = theme_of(context.palette);
    const bool off = flags.has(ControlState::disabled);
    Surface surface = surface_of(theme.paper);
    fill(context.canvas, inset_sides(rect, line_width, borders),
         off ? theme.paper : theme.field);
    if (flags.has(ControlState::invalid) && !off) {
      surface.dark = context.palette.get(ColorRole::failure);
    }
    draw_field_frame(context.canvas, rect, surface, borders);
  }
  rect = inset_sides(rect, field_inset, borders);
}

void XfceControlLook::draw_stepper_button(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags,
                                          ArrowDirection direction) const {
  if (!has_area(rect)) {
    return;
  }
  // flat; NewGUI says that a button is on while it is held
  const Theme theme = theme_of(context.palette);
  const ButtonLook look = button_look_of(theme, flags);
  fill(context.canvas, rect, theme.paper);
  draw_box(context.canvas, rect, surface_of(look.face),
           {.relief = look.relief, .fall = Fall::none});
  draw_sign(context, rect, direction, sign_color_of(theme, flags),
            flags.has(ControlState::disabled),
            scaled(stepper_arrow, context.text));
}

std::optional<gfx::Color> XfceControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // NewGUI keeps the text's color, which has to be readable on it
  const Theme theme = theme_of(palette);
  constexpr float part = 0.35F;
  return mix(theme.field, theme.chosen, part);
}

// --- Sliders ---

gfx::Color XfceControlLook::slider_bar_color(const Palette& palette,
                                             const gfx::Color& /*base*/) const {
  return theme_of(palette).pressed;
}

void XfceControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect bar = groove_of(rect, orientation);
  const Theme theme = theme_of(context.palette);
  // a disabled one is paler; a color of the application stays
  const bool pale = flags.has(ControlState::disabled) &&
                    right_fill_color == slider_bar_color(context.palette, {});
  draw_box(context.canvas, bar,
           surface_of(pale ? theme.paper : right_fill_color),
           {.relief = Relief::hollow});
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
  draw_gradient(context.canvas, before, bar, surface_of(left_fill_color),
                Fall::down);
}

void XfceControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                      const gfx::Color& base,
                                      gfx::Color fill_color,
                                      ControlStateFlags flags,
                                      layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void XfceControlLook::draw_slider_thumb(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags,
                                        layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // held it stays as it is under the mouse
  const Theme theme = theme_of(context.palette);
  const bool hot = !flags.has(ControlState::disabled) &&
                   flags.has_any(ControlState::hover | ControlState::clicked);
  const Surface surface = surface_of(hot ? theme.chosen : theme.paper);
  draw_box(context.canvas, rect, surface);
  if (shows_focus(flags)) {
    constexpr float inset = 3;
    draw_dotted(context.canvas, rect.inset_by_copy(inset, inset),
                hot ? theme.chosen_text : theme.ink);
  }
  constexpr float grip = 5;
  draw_grip(context.canvas, rect, surface, grip, orientation);
}

void XfceControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // there is one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void XfceControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void XfceControlLook::draw_slider_hash_marks(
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
  const Theme theme = theme_of(context.palette);
  const gfx::Color color = surface_of(theme.paper).dark;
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

void XfceControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                  const gfx::Color& /*base*/,
                                  ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a slider with two places: on, the thumb is at the right end and the rest
  // has the accent
  const Theme theme = theme_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Color groove = on ? theme.chosen : theme.pressed;
  if (disabled) {
    groove = theme.paper;
  }
  draw_box(context.canvas, rect, surface_of(groove),
           {.relief = Relief::hollow});
  const float middle = std::floor((rect.x0 + rect.x1) / 2);
  gfx::Rect thumb = rect.inset_by_copy(line_width, line_width);
  (on ? thumb.x0 : thumb.x1) = middle;
  if (!has_area(thumb)) {
    return;
  }
  const bool hot =
      !disabled && flags.has_any(ControlState::hover | ControlState::clicked);
  // on the accent of the groove a thumb in the same color would vanish
  draw_box(context.canvas, thumb,
           surface_of(hot && !on ? theme.chosen : theme.paper));
  if (shows_focus(flags)) {
    constexpr float inset = 3;
    draw_dotted(context.canvas, thumb.inset_by_copy(inset, inset),
                hot && !on ? theme.chosen_text : theme.ink);
  }
}

// --- Arrows ---

void XfceControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& base,
                                       ArrowDirection direction,
                                       ControlStateFlags flags,
                                       float tint) const {
  constexpr float arrow_size = 7;
  // An item of a menu gives the color of its text, which is white on a selected
  // one, and lightens it by this; the others give what the arrow stands on.
  constexpr float menu_tint = 0.75F;
  constexpr float same = 0.001F;
  const Palette& palette = context.palette;
  const bool in_menu =
      std::fabs(tint - menu_tint) < same &&
      (base == palette.get(ColorRole::menu_item_text) ||
       base == palette.get(ColorRole::menu_selected_item_text));
  if (has_area(rect)) {
    draw_sign(context, rect, direction,
              in_menu ? base : text_color_of(theme_of(palette), flags),
              !in_menu && flags.has(ControlState::disabled),
              scaled(arrow_size, context.text));
  }
}

}  // namespace xfcelook::details

namespace xfcelook {

std::shared_ptr<const ngui::look::ControlLook> create_xfce_look() {
  return std::make_shared<const details::XfceControlLook>();
}

std::expected<void, ngui::Error> register_xfce_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(xfce_look_id), create_xfce_look);
}

}  // namespace xfcelook
