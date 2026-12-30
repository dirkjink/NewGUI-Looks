// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowmakerlook/private/windowmaker_control_look.hpp>

#include <libwindowmakerlook/private/windowmaker_colors.hpp>
#include <libwindowmakerlook/private/windowmaker_drawing.hpp>
#include <libwindowmakerlook/private/windowmaker_window_decorator.hpp>
#include <libwindowmakerlook/windowmaker_look.hpp>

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

// The controls of the look Window Maker: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/windowmaker-look.md.

namespace windowmakerlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons: a line of text and what lies above and below it ---
constexpr float button_room = 8;
constexpr float menu_field_room = 8;
constexpr float text_field_room = 8;
constexpr float button_side_inset = 4;

// --- Drop-downs: the room at the right, and the sign in it: a small raised bar
// with a shadow, or a triangle for a button with a menu ---
constexpr float drop_down_width = 20;
constexpr auto pop_up_rows = std::to_array<std::string_view>(
    {"WWWWWWWW#..", "W......a#..", "W......a#aa", "W......a#aa", "Waaaaaaa#aa",
     "#########aa", "..aaaaaaaaa", "..aaaaaaaaa"});

// --- Check boxes and radio buttons: the room for either, so that the dots of
// the focus fit around the sign ---
constexpr float mark_size = 20;
constexpr float box_size = 16;
constexpr float round_size = 15;

// --- Sliders ---
constexpr float slider_groove = 16;
constexpr gfx::Size slider_thumb{19, 14};
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{40, 16};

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

// Whether a button shows its border: a flat one only when there is something to
// say.
bool has_surface(ControlStateFlags flags) {
  if (flags.has(ControlState::flat) && flags.has(ControlState::disabled)) {
    return is_on(flags);
  }
  return !flags.has(ControlState::flat) || is_on(flags) || is_pressed(flags) ||
         flags.has(ControlState::hover) || shows_focus(flags);
}

// Whether a button is sunk.
bool is_sunk(ControlStateFlags flags) {
  return is_pressed(flags) || is_on(flags);
}

// How the edges of a button lie: one that stays on is sunk deeper than one that
// is held.
Relief relief_of(ControlStateFlags flags) {
  if (is_pressed(flags)) {
    return Relief::pressed;
  }
  return is_on(flags) ? Relief::sunk : Relief::raised;
}

// The color of a button: held or on it is that of what is chosen, but one that
// is on and held shows that it will be off.
gfx::Color face_of(const Theme& theme, ControlStateFlags flags) {
  return is_pressed(flags) != is_on(flags) ? theme.chosen : theme.paper;
}

// A button in \a rect; the default one has a black line around it.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  ControlStateFlags flags, BorderFlags borders) {
  const Theme theme = theme_of(context.palette);
  gfx::Rect box = rect;
  if (flags.has(ControlState::default_button)) {
    draw_lines(context.canvas, box, line_color, borders);
  }
  draw_box(context.canvas, box, theme, relief_of(flags), face_of(theme, flags),
           borders);
}

// A button in \a rect, which on return is the area for its label.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_surface(flags)) {
    draw_surface(context, rect, flags, borders);
    if (shows_focus(flags)) {
      // they move with the label
      const float by = is_sunk(flags) ? line_width : 0;
      draw_dotted(
          context.canvas,
          inset_sides(rect, focus_inset, borders).offset_by_copy(by, by),
          theme_of(context.palette).ink);
    }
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

// The place of the sign of the drop-down \a rect.
gfx::Rect sign_place(const gfx::Rect& rect) {
  // as measured: a little to the right of the middle
  return {rect.x1 - drop_down_width + (2 * line_width), rect.y0,
          rect.x1 - line_width, rect.y1};
}

// The sign of a drop-down that shows what is chosen: a small raised bar with a
// shadow.
void draw_pop_up_sign(DrawContext& context, const gfx::Rect& rect) {
  const float scale = scale_of(context.text);
  const gfx::Rect place = box_in(
      sign_place(rect),
      {std::round(static_cast<float>(pop_up_rows.front().size()) * scale),
       std::round(static_cast<float>(pop_up_rows.size()) * scale)});
  if (!has_area(place) || place.x0 <= rect.x0) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  draw_pattern(context.canvas, place, pop_up_rows, 'W', theme.light);
  draw_pattern(context.canvas, place, pop_up_rows, 'a', theme.shadow);
  draw_pattern(context.canvas, place, pop_up_rows, '#', line_color);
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

WindowMakerControlLook::WindowMakerControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo WindowMakerControlLook::info() const {
  // the font is the desktop's
  return {.id = windowmaker_look_id,
          .display_name = "Window Maker",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator>
WindowMakerControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<WindowMakerWindowDecorator>(text);
}

std::optional<Palette> WindowMakerControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return windowmaker_palette(dark, accent);
}

// --- Labels ---

layout::Alignment WindowMakerControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float WindowMakerControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float WindowMakerControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// Draws a label with \a draw(by, flags, color): that of a pressed button moves
// with it, a disabled one is gray.
template <typename Draw>
void draw_moved(const Palette& palette, ControlStateFlags flags,
                const gfx::Color* text_color, const Draw& draw) {
  if (!flags.has(ControlState::disabled)) {
    // other labels have no color of their own
    const bool moves = is_pressed(flags) && text_color != nullptr;
    draw(moves ? line_width : 0.0F, flags, text_color);
    return;
  }
  const gfx::Color gray = theme_of(palette).gray;
  draw(0.0F, flags & ~ControlStateFlags(ControlState::disabled), &gray);
}

}  // namespace

void WindowMakerControlLook::draw_label(DrawContext& context,
                                        std::string_view label, gfx::Rect rect,
                                        const gfx::Color& base,
                                        ControlStateFlags flags,
                                        const gfx::Color* text_color) const {
  draw_moved(context.palette, flags, text_color,
             [&](float by, ControlStateFlags state, const gfx::Color* color) {
               base_->draw_label(context, label, rect.offset_by_copy(by, by),
                                 base, state, color);
             });
}

void WindowMakerControlLook::draw_label(DrawContext& context,
                                        std::string_view label, gfx::Rect rect,
                                        const gfx::Color& base,
                                        ControlStateFlags flags,
                                        const layout::Alignment& alignment,
                                        const gfx::Color* text_color) const {
  draw_moved(context.palette, flags, text_color,
             [&](float by, ControlStateFlags state, const gfx::Color* color) {
               base_->draw_label(context, label, rect.offset_by_copy(by, by),
                                 base, state, alignment, color);
             });
}

void WindowMakerControlLook::draw_label(DrawContext& context,
                                        std::string_view label,
                                        const gfx::Color& base,
                                        ControlStateFlags flags,
                                        const gfx::Point& where,
                                        const gfx::Color* text_color) const {
  draw_moved(context.palette, flags, text_color,
             [&](float by, ControlStateFlags state, const gfx::Color* color) {
               base_->draw_label(context, label, base, state,
                                 gfx::Point{where.x + by, where.y + by}, color);
             });
}

void WindowMakerControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  draw_moved(context.palette, flags, text_color,
             [&](float by, ControlStateFlags state, const gfx::Color* color) {
               base_->draw_label(context, label, icon,
                                 rect.offset_by_copy(by, by), base, state,
                                 alignment, color);
             });
}

// --- Sizes ---

Insets WindowMakerControlLook::frame_insets(const text::TextSystem& text,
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
    case FrameType::scroll_view:
      return even(field_inset);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets WindowMakerControlLook::background_insets(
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

std::optional<float> WindowMakerControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // with the line of the page
  constexpr float tab_bar_room = 9;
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

Insets WindowMakerControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float side = scaled(text_side_inset, text);
  return {
      .left = side, .top = field_inset, .right = side, .bottom = field_inset};
}

Insets WindowMakerControlLook::mark_focus_insets(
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

text::FontRole WindowMakerControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

bool WindowMakerControlLook::has_stepper() const { return true; }

std::optional<gfx::Size> WindowMakerControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const gfx::Size size{scaled(slider_thumb.w, text),
                       scaled(slider_thumb.h, text)};
  return orientation == layout::Orientation::horizontal
             ? size
             : gfx::Size{size.h, size.w};
}

gfx::Size WindowMakerControlLook::switch_size(
    const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void WindowMakerControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void WindowMakerControlLook::do_draw_button_background(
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

void WindowMakerControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags, borders, control_inset);
  if (has_area(rect)) {
    const gfx::Rect button = inset_sides(rect, -control_inset, borders);
    // as measured: a pixel to the right of the other sign's place
    draw_triangle(context.canvas,
                  sign_place(button).offset_by_copy(line_width, 0),
                  theme_of(context.palette), ArrowDirection::down,
                  flags.has(ControlState::disabled), scale_of(context.text));
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void WindowMakerControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  if (has_area(rect)) {
    draw_surface(context, rect, flags, borders);
    if (shows_focus(flags)) {
      // the bar covers what is further inside
      draw_dotted(context.canvas, inset_sides(rect, line_width, borders),
                  theme_of(context.palette).ink);
    }
  }
  rect = inset_sides(rect, menu_field_inset, borders);
}

void WindowMakerControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame
  draw_button_inside(context, rect,
                     flags & ~ControlStateFlags(ControlState::flat),
                     ngui::look::all_borders, menu_field_inset);
  if (popup_indicator && has_area(rect)) {
    draw_pop_up_sign(context,
                     rect.inset_by_copy(-menu_field_inset, -menu_field_inset));
  }
}

void WindowMakerControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, theme_of(context.palette).paper);
}

// --- Check boxes and radio buttons ---

namespace {

// A radio button, off and on: the circle, its light side, and the disk in it
constexpr auto radio_off_rows = std::to_array<std::string_view>(
    {".....aaaaa.....", "...aa#####aa...", "..a##.......a..", ".a#a...........",
     ".a#............", "a#............W", "a#............W", "a#............W",
     "a#............W", "a#............W", ".aa..........W.", ".a...........W.",
     "..a.........W..", "....W.....WW...", ".....WWWWW....."});
constexpr auto radio_on_rows = std::to_array<std::string_view>(
    {".....aaaaa.....", "...aa#####aa...", "..a##.....a.a..", ".a#a..oooo.....",
     ".a#.oooooooo...", "a#..oooooooo..W", "a#.oooooooooo.W", "a#.oooooooooo.W",
     "a#.oooooooooo.W", "a#.oooooooooo.W", ".aa.oooooooo.W.", ".a..oooooooo.W.",
     "..a...oooo..W..", "....W.....WW...", ".....WWWWW....."});

// The mark of a check box: its light upper edge, black and dark; and that of
// one that is neither on nor off
constexpr auto check_rows = std::to_array<std::string_view>(
    {"........W", ".......W#", "......W#a", ".....W#a.", "W#..W#a..",
     "W#aW#a...", "WaW#a....", "WW#a.....", "W#a......", "#a......."});
constexpr auto mixed_rows =
    std::to_array<std::string_view>({"WWWWWWWWW", "W#######a", "aaaaaaaaa"});

// A sign of \a size, counted at the font size of 12 pixels, in the middle of
// its room \a rect.
gfx::Rect sign_in(const gfx::Rect& rect, const gfx::Size& size) {
  const float scale = rect.width() / mark_size;
  return box_in(rect, {std::round(size.w * scale), std::round(size.h * scale)});
}

gfx::Size size_of(std::span<const std::string_view> rows) {
  return {static_cast<float>(rows.front().size()),
          static_cast<float>(rows.size())};
}

}  // namespace

void WindowMakerControlLook::draw_check_box(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const gfx::Rect box = sign_in(rect, {box_size, box_size});
  draw_box(canvas, box, theme, Relief::raised, theme.paper);
  // where the light and the black line meet they are dark
  fill(canvas, {box.x1 - line_width, box.y0, box.x1, box.y0 + line_width},
       theme.shadow);
  fill(canvas, {box.x0, box.y1 - line_width, box.x0 + line_width, box.y1},
       theme.shadow);
  // held it shows the mark, as in the original
  const bool on = flags.has(ControlState::activated) || is_pressed(flags);
  if (is_on(flags) || on) {
    const std::span<const std::string_view> rows =
        on ? std::span<const std::string_view>(check_rows)
           : std::span<const std::string_view>(mixed_rows);
    // as measured: a pixel to the upper right of the middle
    const gfx::Rect sign =
        sign_in(rect, size_of(rows)).offset_by_copy(line_width, -line_width);
    draw_pattern(canvas, sign, rows, 'W', theme.light);
    draw_pattern(canvas, sign, rows, 'a', theme.shadow);
    draw_pattern(canvas, sign, rows, '#', theme.dark ? theme.ink : line_color);
  }
  if (shows_focus(flags)) {
    draw_dotted(canvas, rect, theme.ink);
  }
}

void WindowMakerControlLook::draw_radio_button(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const gfx::Rect sign = sign_in(rect, {round_size, round_size});
  const bool on = is_on(flags) || is_pressed(flags);
  const std::span<const std::string_view> rows =
      on ? std::span<const std::string_view>(radio_on_rows)
         : std::span<const std::string_view>(radio_off_rows);
  draw_pattern(canvas, sign, rows, 'o', theme.dark ? theme.ink : theme.chosen);
  draw_pattern(canvas, sign, rows, 'a', theme.shadow);
  draw_pattern(canvas, sign, rows, 'W', theme.light);
  draw_pattern(canvas, sign, rows, '#', line_color);
  if (shows_focus(flags)) {
    draw_dotted(canvas, rect, theme.ink);
  }
}

// --- Text fields ---

std::optional<gfx::Color> WindowMakerControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  return theme_of(palette).field;
}

void WindowMakerControlLook::draw_text_control_border(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  if (has_area(rect)) {
    // the cursor alone shows the focus
    const Theme theme = theme_of(context.palette);
    const bool invalid =
        flags.has(ControlState::invalid) && !flags.has(ControlState::disabled);
    draw_box(context.canvas, rect, theme, Relief::field, theme.field, borders);
    if (invalid) {
      gfx::Rect line = rect;
      draw_lines(context.canvas, line, context.palette.get(ColorRole::failure),
                 borders);
    }
  }
  rect = inset_sides(rect, field_inset, borders);
}

void WindowMakerControlLook::draw_stepper_button(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, ArrowDirection direction) const {
  if (!has_area(rect)) {
    return;
  }
  // a button for each; one that is held is on for NewGUI
  const Theme theme = theme_of(context.palette);
  const bool down = is_sunk(flags);
  draw_box(context.canvas, rect, theme, down ? Relief::pressed : Relief::raised,
           down ? theme.chosen : theme.paper);
  draw_arrow(context.canvas, rect, direction, text_color_of(theme, flags),
             scaled(stepper_arrow, context.text));
}

std::optional<gfx::Color> WindowMakerControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  return theme_of(palette).paper;
}

// --- Sliders ---

namespace {

// The handle of a slider or a switch: a raised box with a line across its
// middle.
void draw_thumb(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags, layout::Orientation orientation) {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  draw_box(canvas, rect, theme, Relief::raised, theme.paper);
  // the light line at the left is twice as wide as that of a button
  constexpr float light_width = 2 * line_width;
  fill(canvas,
       {rect.x0, rect.y0 + line_width, rect.x0 + light_width,
        rect.y1 - (2 * line_width)},
       theme.light);
  const bool level = orientation == layout::Orientation::horizontal;
  if (level) {
    // as measured: the dark line goes on to the upper end
    fill(canvas,
         {rect.x1 - light_width, rect.y0, rect.x1 - line_width,
          rect.y0 + line_width},
         theme.shadow);
  }
  gfx::Rect inside =
      inset_sides(rect.inset_by_copy(line_width, line_width), line_width,
                  BorderFlags(Border::right) | Border::bottom);
  if (level) {
    inside.x0 += std::floor((inside.width() - (2 * line_width)) / 2);
    inside.x1 = inside.x0 + line_width;
  } else {
    inside.y0 += std::floor((inside.height() - (2 * line_width)) / 2);
    inside.y1 = inside.y0 + line_width;
  }
  fill(canvas, inside, theme.shadow);
  fill(canvas,
       inside.offset_by_copy(level ? line_width : 0, level ? 0 : line_width),
       theme.light);
  if (shows_focus(flags)) {
    draw_dotted(canvas, rect.inset_by_copy(focus_inset, focus_inset),
                theme.ink);
  }
}

}  // namespace

gfx::Color WindowMakerControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return theme_of(palette).groove;
}

void WindowMakerControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect bar = groove_of(rect, orientation);
  draw_box(context.canvas, bar, theme_of(context.palette), Relief::pressed,
           right_fill_color);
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

void WindowMakerControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void WindowMakerControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  draw_thumb(context, rect, flags, orientation);
}

void WindowMakerControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // there is one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void WindowMakerControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void WindowMakerControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = theme.shadow;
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

void WindowMakerControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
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
  gfx::Color groove =
      on ? context.palette.get(ColorRole::status_bar) : theme.groove;
  if (disabled) {
    groove = theme.paper;
  }
  draw_box(context.canvas, rect, theme, Relief::pressed, groove);
  const float middle = std::floor((rect.x0 + rect.x1) / 2);
  gfx::Rect thumb = rect.inset_by_copy(line_width, line_width);
  (on ? thumb.x0 : thumb.x1) = middle;
  if (has_area(thumb)) {
    draw_thumb(context, thumb, flags, layout::Orientation::horizontal);
  }
}

// --- Arrows ---

void WindowMakerControlLook::draw_arrow_shape(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ArrowDirection direction, ControlStateFlags flags, float tint) const {
  constexpr float arrow_size = 9;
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
  const Theme theme = theme_of(palette);
  if (in_menu && direction == ArrowDirection::right) {
    // the sign of a submenu
    draw_triangle(context.canvas, rect, theme, direction,
                  flags.has(ControlState::disabled), scale_of(context.text));
    return;
  }
  draw_arrow(context.canvas, rect, direction,
             in_menu ? base : text_color_of(theme, flags),
             scaled(arrow_size, context.text));
}

}  // namespace windowmakerlook::details

namespace windowmakerlook {

std::shared_ptr<const ngui::look::ControlLook> create_windowmaker_look() {
  return std::make_shared<const details::WindowMakerControlLook>();
}

std::expected<void, ngui::Error> register_windowmaker_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(windowmaker_look_id),
                      create_windowmaker_look);
}

}  // namespace windowmakerlook
