// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libicewmlook/private/icewm_control_look.hpp>

#include <libicewmlook/icewm_look.hpp>
#include <libicewmlook/private/icewm_colors.hpp>
#include <libicewmlook/private/icewm_drawing.hpp>
#include <libicewmlook/private/icewm_window_decorator.hpp>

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

// The controls of the look IceWM: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/icewm-look.md.

namespace icewmlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons: a line of text and what lies above and below it ---
constexpr float button_room = 8;
constexpr float menu_field_room = 8;
constexpr float text_field_room = 8;
constexpr float button_side_inset = 4;

// --- Drop-downs: the room at the right, with a rule at its left end, and the
// arrow in it ---
constexpr float drop_down_width = 20;
constexpr float drop_down_rule = 4;
constexpr float drop_down_arrow = 7;

// --- Check boxes and radio buttons: the room for either, so that the dots of
// the focus fit around the sign ---
constexpr float mark_size = 17;
constexpr float box_size = 13;
constexpr float sign_size = 7;

// --- Sliders ---
constexpr float slider_groove = 16;
constexpr gfx::Size slider_thumb{30, 14};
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

// The colors of a button: one that is on has the accent.
Surface button_surface_of(const Theme& theme, ControlStateFlags flags) {
  return surface_of(is_on(flags) && !flags.has(ControlState::disabled)
                        ? theme.chosen
                        : theme.paper);
}

// A button in \a rect; the default one has a black line around it.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  ControlStateFlags flags, BorderFlags borders) {
  const Theme theme = theme_of(context.palette);
  gfx::Rect box = rect;
  if (flags.has(ControlState::default_button)) {
    draw_lines(context.canvas, box, line_color, borders);
  }
  draw_button_box(context.canvas, box, button_surface_of(theme, flags),
                  is_sunk(flags), borders);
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
          theme_of(context.palette).ink, false);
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

// An arrow; a disabled one is gray with a light copy a pixel to the lower
// right.
void draw_sign(DrawContext& context, const gfx::Rect& rect,
               ArrowDirection direction, const gfx::Color& color, bool disabled,
               float side) {
  if (disabled) {
    draw_arrow(context.canvas, rect.offset_by_copy(line_width, line_width),
               direction, surface_of(theme_of(context.palette).paper).light,
               side);
  }
  draw_arrow(context.canvas, rect, direction, color, side);
}

// The sign of the drop-down \a rect: an arrow behind a rule.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const float left = rect.x1 - drop_down_width;
  const gfx::Rect rule{left, rect.y0 + drop_down_rule, rect.x1,
                       rect.y1 - drop_down_rule};
  if (!has_area(rule) || left <= rect.x0) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  gfx::Rect line = rule;
  draw_rule(context.canvas, line, button_surface_of(theme, flags),
            Border::left);
  // the lines of the button's edge at the right are no room
  const gfx::Rect place{line.x0, rect.y0, rect.x1 - (2 * line_width), rect.y1};
  draw_sign(context, place, ArrowDirection::down, text_color_of(theme, flags),
            flags.has(ControlState::disabled),
            scaled(drop_down_arrow, context.text));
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

IceWMControlLook::IceWMControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo IceWMControlLook::info() const {
  // the font is the desktop's
  return {.id = icewm_look_id,
          .display_name = "IceWM",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> IceWMControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<IceWMWindowDecorator>(text);
}

std::optional<Palette> IceWMControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return icewm_palette(dark, accent);
}

// --- Labels ---

layout::Alignment IceWMControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float IceWMControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float IceWMControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// Draws a label with \a draw(by, flags, color): once, or disabled twice, in
// gray over a light one a pixel to the lower right.
template <typename Draw>
void draw_etched(const Palette& palette, ControlStateFlags flags,
                 const gfx::Color* text_color, bool has_shadow,
                 const Draw& draw) {
  const Theme theme = theme_of(palette);
  if (!flags.has(ControlState::disabled)) {
    // that of a pressed button moves with it; other labels have no color of
    // their own
    const bool moves = is_pressed(flags) && text_color != nullptr;
    draw(moves ? line_width : 0.0F, flags, text_color);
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

void IceWMControlLook::draw_label(DrawContext& context, std::string_view label,
                                  gfx::Rect rect, const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const gfx::Color* text_color) const {
  draw_etched(context.palette, flags, text_color, true,
              [&](float by, ControlStateFlags state, const gfx::Color* color) {
                base_->draw_label(context, label, rect.offset_by_copy(by, by),
                                  base, state, color);
              });
}

void IceWMControlLook::draw_label(DrawContext& context, std::string_view label,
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

void IceWMControlLook::draw_label(DrawContext& context, std::string_view label,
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

void IceWMControlLook::draw_label(DrawContext& context, std::string_view label,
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

Insets IceWMControlLook::frame_insets(const text::TextSystem& text,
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

Insets IceWMControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> IceWMControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the chosen tab, whose last row is the page's line
  constexpr float tab_bar_room = 11;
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

Insets IceWMControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float side = scaled(text_side_inset, text);
  return {
      .left = side, .top = field_inset, .right = side, .bottom = field_inset};
}

Insets IceWMControlLook::mark_focus_insets(const text::TextSystem& text) const {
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

text::FontRole IceWMControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

bool IceWMControlLook::has_stepper() const { return true; }

std::optional<gfx::Size> IceWMControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const gfx::Size size{scaled(slider_thumb.w, text),
                       scaled(slider_thumb.h, text)};
  return orientation == layout::Orientation::horizontal
             ? size
             : gfx::Size{size.h, size.w};
}

gfx::Size IceWMControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void IceWMControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void IceWMControlLook::do_draw_button_background(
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

void IceWMControlLook::do_draw_button_with_pop_up_background(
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

void IceWMControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  if (has_area(rect)) {
    draw_surface(context, rect, flags, borders);
    if (shows_focus(flags)) {
      // the bar covers what is further inside
      draw_dotted(context.canvas, inset_sides(rect, focus_inset, borders),
                  theme_of(context.palette).ink, false);
    }
  }
  rect = inset_sides(rect, menu_field_inset, borders);
}

void IceWMControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame
  draw_button_inside(context, rect,
                     flags & ~ControlStateFlags(ControlState::flat),
                     ngui::look::all_borders, menu_field_inset);
  if (popup_indicator && has_area(rect)) {
    draw_drop_down(context,
                   rect.inset_by_copy(-menu_field_inset, -menu_field_inset),
                   flags);
  }
}

void IceWMControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, theme_of(context.palette).paper);
}

// --- Check boxes and radio buttons ---

namespace {

// A radio button, the diamond that marks an item of a menu, but larger and
// sunk: its upper and lower edges, what is inside and the mark
constexpr auto radio_rows = std::to_array<std::string_view>(
    {"......u......", ".....ufu.....", "....ufffu....", "...uffoffu...",
     "..uffoooffu..", ".uffoooooffu.", "uffoooooooffl", ".lffoooooffl.",
     "..lffoooffl..", "...lffoffl...", "....lfffl....", ".....lfl.....",
     "......l......"});

// The mark of a check box, and of one that is neither on nor off
constexpr auto check_rows =
    std::to_array<std::string_view>({"##...##", "###.###", ".#####.", "..###..",
                                     ".#####.", "###.###", "##...##"});
constexpr auto mixed_rows =
    std::to_array<std::string_view>({".......", ".......", "#######", "#######",
                                     "#######", ".......", "......."});

// A sign of \a size, counted at the font size of 12 pixels, in the middle of
// its room \a rect.
gfx::Rect sign_in(const gfx::Rect& rect, float size) {
  const float side = std::round(rect.width() * size / mark_size);
  return box_in(rect, {side, side});
}

// The colors of the sunk box of a check box or radio button: pressed or
// disabled it is that of the window.
Surface mark_surface_of(const Theme& theme, ControlStateFlags flags) {
  Surface surface = surface_of(theme.paper);
  if (!is_pressed(flags) && !flags.has(ControlState::disabled)) {
    surface.face = theme.field;
  }
  return surface;
}

}  // namespace

void IceWMControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  draw_box(canvas, sign_in(rect, box_size), mark_surface_of(theme, flags),
           Relief::sunk);
  const gfx::Rect sign = sign_in(rect, sign_size);
  const gfx::Color ink = text_color_of(theme, flags);
  if (flags.has(ControlState::activated)) {
    draw_pattern(canvas, sign, check_rows, '#', ink);
  } else if (flags.has(ControlState::partially_activated)) {
    draw_pattern(canvas, sign, mixed_rows, '#', ink);
  }
  if (shows_focus(flags)) {
    draw_dotted(canvas, rect, theme.ink);
  }
}

void IceWMControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  if (shows_focus(flags)) {
    draw_dotted(canvas, rect, theme.ink);
  }
  const gfx::Rect sign = sign_in(rect, box_size);
  const Surface surface = mark_surface_of(theme, flags);
  draw_pattern(canvas, sign, radio_rows, 'f', surface.face);
  draw_pattern(canvas, sign, radio_rows, 'o',
               is_on(flags) ? text_color_of(theme, flags) : surface.face);
  draw_pattern(canvas, sign, radio_rows, 'u', surface.dark);
  draw_pattern(canvas, sign, radio_rows, 'l', surface.light);
}

// --- Text fields ---

std::optional<gfx::Color> IceWMControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  return theme_of(palette).field;
}

void IceWMControlLook::draw_text_control_border(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags borders) const {
  if (has_area(rect)) {
    // the cursor alone shows the focus
    const Theme theme = theme_of(context.palette);
    const bool invalid =
        flags.has(ControlState::invalid) && !flags.has(ControlState::disabled);
    const Surface paper = surface_of(theme.paper);
    draw_box(context.canvas, rect,
             {.face = theme.field, .light = paper.light, .dark = paper.dark},
             Relief::sunk, borders);
    if (invalid) {
      gfx::Rect line = rect;
      draw_lines(context.canvas, line, context.palette.get(ColorRole::failure),
                 borders);
    }
  }
  rect = inset_sides(rect, field_inset, borders);
}

void IceWMControlLook::draw_stepper_button(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags,
                                           ArrowDirection direction) const {
  if (!has_area(rect)) {
    return;
  }
  // a button for each; one that is held is on for NewGUI
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  draw_button_box(context.canvas, rect, surface_of(theme.paper),
                  is_sunk(flags));
  draw_sign(context, rect, direction, text_color_of(theme, flags), disabled,
            scaled(stepper_arrow, context.text));
}

std::optional<gfx::Color> IceWMControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // NewGUI keeps the text's color, which has to be readable on it
  const Theme theme = theme_of(palette);
  constexpr float part = 0.35F;
  return is_light(theme.chosen) == theme.dark
             ? mix(theme.field, theme.chosen, part)
             : theme.chosen;
}

// --- Sliders ---

namespace {

// The handle of a slider or a switch.
void draw_thumb(DrawContext& context, const gfx::Rect& rect,
                const gfx::Color& face, ControlStateFlags flags,
                layout::Orientation orientation) {
  const Surface surface = surface_of(face);
  draw_button_box(context.canvas, rect, surface);
  draw_grip(context.canvas, rect, surface, orientation);
  if (shows_focus(flags)) {
    draw_dotted(context.canvas, rect.inset_by_copy(focus_inset, focus_inset),
                theme_of(context.palette).ink, false);
  }
}

}  // namespace

gfx::Color IceWMControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return theme_of(palette).paper;
}

void IceWMControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect bar = groove_of(rect, orientation);
  const Surface paper = surface_of(theme_of(context.palette).paper);
  draw_box(context.canvas, bar,
           {.face = right_fill_color, .light = paper.light, .dark = paper.dark},
           Relief::sunk);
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

void IceWMControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                       const gfx::Color& base,
                                       gfx::Color fill_color,
                                       ControlStateFlags flags,
                                       layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void IceWMControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  draw_thumb(context, rect,
             flags.has(ControlState::disabled) ? theme.paper : theme.chosen,
             flags, orientation);
}

void IceWMControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // there is one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void IceWMControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void IceWMControlLook::draw_slider_hash_marks(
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

void IceWMControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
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
  gfx::Color groove = on ? theme.chosen : theme.field;
  if (disabled) {
    groove = theme.paper;
  }
  const Surface paper = surface_of(theme.paper);
  draw_box(context.canvas, rect,
           {.face = groove, .light = paper.light, .dark = paper.dark},
           Relief::sunk);
  const float middle = std::floor((rect.x0 + rect.x1) / 2);
  gfx::Rect thumb = rect.inset_by_copy(line_width, line_width);
  (on ? thumb.x0 : thumb.x1) = middle;
  if (has_area(thumb)) {
    draw_thumb(context, thumb, theme.paper, flags,
               layout::Orientation::horizontal);
  }
}

// --- Arrows ---

void IceWMControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& base,
                                        ArrowDirection direction,
                                        ControlStateFlags flags,
                                        float tint) const {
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
  if (has_area(rect)) {
    draw_sign(context, rect, direction,
              in_menu ? base : text_color_of(theme_of(palette), flags),
              !in_menu && flags.has(ControlState::disabled),
              scaled(arrow_size, context.text));
  }
}

}  // namespace icewmlook::details

namespace icewmlook {

std::shared_ptr<const ngui::look::ControlLook> create_icewm_look() {
  return std::make_shared<const details::IceWMControlLook>();
}

std::expected<void, ngui::Error> register_icewm_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(icewm_look_id), create_icewm_look);
}

}  // namespace icewmlook
