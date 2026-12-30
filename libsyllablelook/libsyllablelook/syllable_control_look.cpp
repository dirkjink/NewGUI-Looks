// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsyllablelook/private/syllable_control_look.hpp>

#include <libsyllablelook/private/syllable_colors.hpp>
#include <libsyllablelook/private/syllable_drawing.hpp>
#include <libsyllablelook/private/syllable_window_decorator.hpp>
#include <libsyllablelook/syllable_look.hpp>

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

// The controls of the look Syllable: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors:
// docs/syllable-look.md.

namespace syllablelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons: a line of text and what lies above and below it ---
constexpr float button_room = 10;
constexpr float menu_field_room = 9;
constexpr float text_field_room = 8;
constexpr float button_side_inset = 8;

// --- Drop-downs: the button beside the field, and the rows of its arrow ---
constexpr float drop_down_width = 21;
constexpr int drop_down_rows = 5;

// --- Check boxes and radio buttons ---
constexpr float mark_size = 14;
constexpr float disk_size = 12;

// --- Sliders: a lane, and a handle over it ---
constexpr float slider_lane = 7;
constexpr gfx::Size slider_thumb{11, 15};
// the marks beside the lane: a dark line and a light one
constexpr float tick_gap = 2;
constexpr float tick_length = 5;

// --- Switches ---
constexpr gfx::Size switch_area{36, 16};

// --- Text fields: their two lines ---
constexpr float text_frame_inset = 2;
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

// Whether the surface of a button lies deeper than the window.
bool is_sunken(ControlStateFlags flags) {
  return is_on(flags) || is_pressed(flags);
}

// The surface of a button.
Face button_face(const Theme& theme, ControlStateFlags flags) {
  return is_sunken(flags) ? sunken_face(theme, theme.paper)
                          : raised_face(theme, theme.paper);
}

// A button in \a rect. The default one has a line around it, the one with the
// focus a green one in its place, and the button is so much smaller.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  ControlStateFlags flags, BorderFlags borders) {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  gfx::Rect place = rect;
  if (shows_focus(flags)) {
    draw_focus(canvas, place, borders);
  } else if (flags.has(ControlState::default_button) &&
             !flags.has(ControlState::disabled)) {
    draw_lines(canvas, place, theme.ink, borders);
  }
  draw_face(canvas, place, button_face(theme, flags), borders);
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
// two apart.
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

// Where the field of the drop-down \a rect ends and its button begins.
float field_end(const gfx::Rect& rect, const text::TextSystem& text) {
  return std::max(rect.x0, rect.x1 - scaled(drop_down_width, text));
}

// The whole drop-down \a rect: a field, and a button without a gap beside it.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags, BorderFlags borders,
                    bool arrow = true) {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  const float middle = field_end(rect, context.text);
  draw_face(canvas, {rect.x0, rect.y0, middle, rect.y1},
            sunken_face(theme, disabled ? theme.gray_field : theme.field),
            borders);
  const gfx::Rect button{middle, rect.y0, rect.x1, rect.y1};
  draw_surface(context, button, flags, borders);
  if (arrow) {
    draw_button_arrow(canvas, button, ArrowDirection::down, theme, disabled,
                      scale_of(context.text), drop_down_rows);
  }
}

// The square of a check box or radio button in \a rect.
gfx::Rect mark_square(const gfx::Rect& rect) {
  const float side = std::min(rect.width(), rect.height());
  return box_in(rect, {side, side});
}

// The lane of a slider whose bar is \a rect: NewGUI gives one of another
// thickness, and as in the original one that ends half of a handle before the
// end of the view.
gfx::Rect lane_of(const gfx::Rect& rect, layout::Orientation orientation) {
  const bool level = orientation == layout::Orientation::horizontal;
  const float missing =
      std::max(0.0F, slider_lane - (level ? rect.height() : rect.width()));
  return band_of(
      level ? rect.inset_by_copy(0, -missing) : rect.inset_by_copy(-missing, 0),
      slider_lane, orientation);
}

}  // namespace

SyllableControlLook::SyllableControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo SyllableControlLook::info() const {
  // the font is the desktop's
  return {.id = syllable_look_id,
          .display_name = "Syllable",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> SyllableControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<SyllableWindowDecorator>(text);
}

std::optional<Palette> SyllableControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return syllable_palette(dark, accent);
}

// --- Labels ---

layout::Alignment SyllableControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float SyllableControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float SyllableControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// Draws a label with \a draw(flags, color, offset): on a button it has the
// color of all text, elsewhere the one it was given. A disabled one has a white
// copy in its place and moves a pixel up and to the left, unless it stands in a
// menu or \a has_icon. That
// of a button that is held or on moves with it.
template <typename Draw>
void draw_colored(const Palette& palette, const gfx::Color& base,
                  ControlStateFlags flags, const gfx::Color* text_color,
                  const Draw& draw, bool has_icon = false) {
  const bool disabled = flags.has(ControlState::disabled);
  const bool on_button = base == palette.get(ColorRole::control_background) &&
                         flags.has(ControlState::is_control);
  const float by = on_button && is_sunken(flags) ? line_width : 0;
  gfx::Color ink = text_color_of(theme_of(palette), flags);
  if (text_color != nullptr && !disabled && !on_button) {
    ink = *text_color;
  }
  const ControlStateFlags shown =
      flags & ~ControlStateFlags(ControlState::disabled);
  if (disabled && !has_icon &&
      base != palette.get(ColorRole::menu_background) &&
      is_light(palette.get(ColorRole::panel_background))) {
    draw(shown, &white, by);
    draw(shown, &ink, by - line_width);
    return;
  }
  draw(shown, &ink, by);
}

}  // namespace

void SyllableControlLook::draw_label(DrawContext& context,
                                     std::string_view label, gfx::Rect rect,
                                     const gfx::Color& base,
                                     ControlStateFlags flags,
                                     const gfx::Color* text_color) const {
  draw_colored(context.palette, base, flags, text_color,
               [&](ControlStateFlags state, const gfx::Color* color, float by) {
                 base_->draw_label(context, label, rect.offset_by_copy(by, by),
                                   base, state, color);
               });
}

void SyllableControlLook::draw_label(DrawContext& context,
                                     std::string_view label, gfx::Rect rect,
                                     const gfx::Color& base,
                                     ControlStateFlags flags,
                                     const layout::Alignment& alignment,
                                     const gfx::Color* text_color) const {
  draw_colored(context.palette, base, flags, text_color,
               [&](ControlStateFlags state, const gfx::Color* color, float by) {
                 base_->draw_label(context, label, rect.offset_by_copy(by, by),
                                   base, state, alignment, color);
               });
}

void SyllableControlLook::draw_label(DrawContext& context,
                                     std::string_view label,
                                     const gfx::Color& base,
                                     ControlStateFlags flags,
                                     const gfx::Point& where,
                                     const gfx::Color* text_color) const {
  draw_colored(context.palette, base, flags, text_color,
               [&](ControlStateFlags state, const gfx::Color* color, float by) {
                 base_->draw_label(context, label, base, state,
                                   {where.x + by, where.y + by}, color);
               });
}

void SyllableControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  draw_colored(
      context.palette, base, flags, text_color,
      [&](ControlStateFlags state, const gfx::Color* color, float by) {
        base_->draw_label(context, label, icon, rect.offset_by_copy(by, by),
                          base, state, alignment, color);
      },
      icon != 0);
}

// --- Sizes ---

Insets SyllableControlLook::frame_insets(const text::TextSystem& text,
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
      return even(text_frame_inset);
    case FrameType::scroll_view:
      return even(field_inset);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets SyllableControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> SyllableControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // with the two lines of the page
  constexpr float tab_bar_room = 12;
  const float line = line_height(text);
  switch (kind) {
    case ControlKind::button:
      return line + button_room;
    case ControlKind::menu_field:
      return line + menu_field_room;
    case ControlKind::text_control:
      return std::max(line + text_field_room,
                      text_view_height(text) + (2 * text_frame_inset));
    case ControlKind::tab_bar:
      return line + tab_bar_room;
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets SyllableControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float side = scaled(text_side_inset, text);
  return {.left = side,
          .top = text_frame_inset,
          .right = side,
          .bottom = text_frame_inset};
}

Insets SyllableControlLook::mark_focus_insets(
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

text::FontRole SyllableControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

bool SyllableControlLook::has_stepper() const { return true; }

std::optional<gfx::Size> SyllableControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const gfx::Size size{scaled(slider_thumb.w, text),
                       scaled(slider_thumb.h, text)};
  return orientation == layout::Orientation::horizontal
             ? size
             : gfx::Size{size.h, size.w};
}

gfx::Size SyllableControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void SyllableControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void SyllableControlLook::do_draw_button_background(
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

void SyllableControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  // the original has no such button: the arrow of a drop-down without a field
  draw_button_inside(context, rect, flags, borders, control_inset);
  if (has_area(rect)) {
    const gfx::Rect all = inset_sides(rect, -control_inset, borders);
    draw_button_arrow(context.canvas,
                      {field_end(all, context.text), all.y0, all.x1, all.y1},
                      ArrowDirection::down, theme_of(context.palette),
                      flags.has(ControlState::disabled), scale_of(context.text),
                      drop_down_rows);
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void SyllableControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  if (has_area(rect)) {
    draw_drop_down(context, rect, flags, borders);
  }
  rect = inset_sides(rect, menu_field_inset, borders);
}

void SyllableControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame
  if (!has_area(rect)) {
    return;
  }
  context.canvas.save();
  context.canvas.clip_rect(rect);
  draw_drop_down(context,
                 rect.inset_by_copy(-menu_field_inset, -menu_field_inset),
                 flags, ngui::look::all_borders, popup_indicator);
  context.canvas.restore();
}

void SyllableControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, theme_of(context.palette).paper);
}

// --- Check boxes and radio buttons ---

namespace {

// A radio button in pixels: 'd' is its dark line, 's' the shade around that,
// 'e' the light half of the line, 'f' the field and 'm' the mark of one that is
// on.
constexpr auto disk_rows = std::to_array<std::string_view>(
    {"....ssss....", "..ssddddss..", ".sddffffddf.", ".sdffffffef.",
     "sdfffmmfffef", "sdffmmmmffef", "sdffmmmmffef", "sdfffmmfffef",
     ".sdffffffef.", ".seeffffeef.", "..ffeeeeff..", "....ffff...."});

// The colors of a radio button. In the original it is a picture, which has the
// same colors whatever those of the window are, and whether it is disabled.
struct DiskColors {
  gfx::Color shade{};
  gfx::Color line{};
  gfx::Color light{};
  gfx::Color field{};
  gfx::Color mark{};
};

DiskColors disk_colors(const Theme& theme) {
  if (theme.dark) {
    // a shade as dark as in light windows would not be seen
    return {.shade = theme.gray,
            .line = black,
            .light = theme.soft,
            .field = theme.list,
            .mark = theme.ink};
  }
  return {.shade = hex(0x7F7F7F),
          .line = black,
          .light = hex(0xDFDFDF),
          .field = white,
          .mark = black};
}

// A bar of \a size: the mark of one that is neither on nor off.
void draw_bar(gfx::Canvas& canvas, const gfx::Rect& rect, gfx::Size size,
              const gfx::Color& color, float scale) {
  fill(canvas,
       box_in(rect, {std::round(size.w * scale), std::round(size.h * scale)}),
       color);
}

bool is_mixed(ControlStateFlags flags) {
  return flags.has(ControlState::partially_activated) &&
         !flags.has(ControlState::activated);
}

}  // namespace

void SyllableControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const float scale = rect.width() / mark_size;
  // a raised box, even while it is held; the line of the focus makes it smaller
  const bool focused = shows_focus(flags);
  gfx::Rect box = rect;
  if (focused) {
    draw_focus(canvas, box);
  }
  draw_face(canvas, box, raised_face(theme, theme.paper));
  const gfx::Rect inside = box.inset_by_copy(2 * line_width, 2 * line_width);
  const bool disabled = flags.has(ControlState::disabled);
  if (is_mixed(flags)) {
    constexpr gfx::Size bar{6, 2};
    draw_bar(canvas, inside, bar, text_color_of(theme, flags), scale);
  } else if (is_on(flags)) {
    draw_cross(canvas, inside, theme, disabled, focused, scale);
  }
}

void SyllableControlLook::draw_radio_button(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const float scale = rect.width() / mark_size;
  if (shows_focus(flags)) {
    gfx::Rect line = rect;
    draw_focus(canvas, line);
  }
  const float side = std::round(disk_size * scale);
  const gfx::Rect disk = box_in(rect, {side, side});
  const DiskColors colors = disk_colors(theme);
  const bool dot = is_on(flags) && !is_mixed(flags);
  draw_pattern(canvas, disk, disk_rows, 'f', colors.field);
  draw_pattern(canvas, disk, disk_rows, 'm', dot ? colors.mark : colors.field);
  draw_pattern(canvas, disk, disk_rows, 's', colors.shade);
  draw_pattern(canvas, disk, disk_rows, 'e', colors.light);
  draw_pattern(canvas, disk, disk_rows, 'd', colors.line);
  if (is_mixed(flags)) {
    constexpr gfx::Size bar{6, 2};
    draw_bar(canvas, disk, bar, colors.mark, scale);
  }
}

// --- Text fields ---

std::optional<gfx::Color> SyllableControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  const Theme theme = theme_of(palette);
  return flags.has(ControlState::disabled) ? theme.gray_field : theme.field;
}

void SyllableControlLook::draw_text_control_border(DrawContext& context,
                                                   gfx::Rect& rect,
                                                   const gfx::Color& /*base*/,
                                                   ControlStateFlags flags,
                                                   BorderFlags borders) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    const bool disabled = flags.has(ControlState::disabled);
    Face face = sunken_face(theme, disabled ? theme.gray_field : theme.field);
    if (flags.has(ControlState::invalid) && !disabled) {
      face.outer_first = face.outer_last =
          context.palette.get(ColorRole::failure);
    }
    // as in the original, only the caret shows the focus
    draw_face(context.canvas, rect, face, borders);
  }
  rect = inset_sides(rect, text_frame_inset, borders);
}

void SyllableControlLook::draw_stepper_button(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              ArrowDirection direction) const {
  if (!has_area(rect)) {
    return;
  }
  // a button for each; one that is held is on for NewGUI
  const Theme theme = theme_of(context.palette);
  draw_face(context.canvas, rect, button_face(theme, flags));
  draw_button_arrow(context.canvas, rect, direction, theme,
                    flags.has(ControlState::disabled), scale_of(context.text));
}

std::optional<gfx::Color> SyllableControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // that of rows, so that the text on it keeps its color
  constexpr float part = 0.5F;
  const Theme theme = theme_of(palette);
  const gfx::Color row = palette.get(ColorRole::list_selected_background);
  return theme.dark ? mix(theme.field, row, part) : row;
}

// --- Sliders ---

namespace {

// The handle of a slider.
void draw_thumb(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags) {
  const Theme theme = theme_of(context.palette);
  gfx::Rect place = rect;
  if (shows_focus(flags)) {
    draw_focus(context.canvas, place);
  }
  draw_face(context.canvas, place, raised_face(theme, theme.paper));
}

}  // namespace

gfx::Color SyllableControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return theme_of(palette).lane;
}

void SyllableControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect bar = lane_of(rect, orientation);
  const Theme theme = theme_of(context.palette);
  draw_face(context.canvas, bar, sunken_face(theme, right_fill_color));
  // the part before the thumb only when the application asked for a color
  if (left_fill_color == right_fill_color) {
    return;
  }
  const float scale =
      std::isfinite(slider_scale) ? std::clamp(slider_scale, 0.0F, 1.0F) : 0;
  gfx::Rect before = bar.inset_by_copy(field_inset, field_inset);
  if (orientation == layout::Orientation::horizontal) {
    before.x1 = rect.x0 + (rect.width() * scale);
  } else {
    before.y0 = rect.y1 - (rect.height() * scale);
  }
  fill(context.canvas, before, left_fill_color);
}

void SyllableControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void SyllableControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  if (has_area(rect)) {
    draw_thumb(context, rect, flags);
  }
}

void SyllableControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // there is one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void SyllableControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void SyllableControlLook::draw_slider_hash_marks(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    std::int32_t count, HashMarkLocation location, ControlStateFlags /*flags*/,
    layout::Orientation orientation) const {
  // \a rect is the bar with the marks' length on either side
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const float start = horizontal ? rect.x0 : rect.y0;
  const float length =
      (horizontal ? rect.width() : rect.height()) - (2 * line_width);
  if (!has_area(rect) || !(length > 0) || !std::isfinite(length)) {
    return;
  }
  // at least the two ends, at most every fourth pixel: the application's count
  // is unbounded
  constexpr float most = 4096;
  const auto fit =
      static_cast<std::int32_t>(std::min(std::floor(length / 4) + 1, most));
  const std::int32_t marks =
      std::clamp(count, std::int32_t{2}, std::max(fit, std::int32_t{2}));
  const float step = length / static_cast<float>(marks - 1);
  const Theme theme = theme_of(context.palette);
  // they stand beside the lane, each a dark line and a light one
  const float middle =
      horizontal ? (rect.y0 + rect.y1) / 2 : (rect.x0 + rect.x1) / 2;
  const float side = std::floor(middle - (slider_lane / 2));
  const auto draw_line = [&](float along, float across,
                             const gfx::Color& color) {
    fill(context.canvas,
         horizontal ? gfx::Rect{along, across, along + line_width,
                                across + tick_length}
                    : gfx::Rect{across, along, across + tick_length,
                                along + line_width},
         color);
  };
  const auto draw_row = [&](float across) {
    for (std::int32_t i = 0; i < marks; i++) {
      const float along = std::round(start + (static_cast<float>(i) * step));
      draw_line(along, across, theme.shadow);
      draw_line(along + line_width, across, theme.light);
    }
  };
  const auto has = [location](HashMarkLocation wanted) {
    return (static_cast<std::uint32_t>(location) &
            static_cast<std::uint32_t>(wanted)) != 0;
  };
  if (has(HashMarkLocation::top_or_left)) {
    draw_row(side - tick_gap - tick_length);
  }
  if (has(HashMarkLocation::bottom_or_right)) {
    draw_row(side + slider_lane + tick_gap);
  }
}

// --- Switches ---

void SyllableControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a slider with two places; on, the lane has the color of progress bars
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  const Theme theme = theme_of(context.palette);
  gfx::Color lane = disabled ? theme.gray_field : theme.lane;
  if (on && !disabled) {
    lane = context.palette.get(ColorRole::status_bar);
  }
  draw_face(context.canvas, rect, sunken_face(theme, lane));
  const gfx::Rect room = rect.inset_by_copy(2 * line_width, 2 * line_width);
  const float width = std::floor(room.width() / 2);
  const float left = on ? room.x1 - width : room.x0;
  gfx::Rect handle{left, room.y0, left + width, room.y1};
  if (!has_area(handle)) {
    return;
  }
  if (shows_focus(flags)) {
    draw_focus(context.canvas, handle);
  }
  draw_face(context.canvas, handle, raised_face(theme, theme.paper));
}

// --- Arrows ---

void SyllableControlLook::draw_arrow_shape(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ArrowDirection direction, ControlStateFlags flags, float tint) const {
  // An item of a menu gives the color of its text and lightens it by this; the
  // others give what the arrow stands on.
  constexpr float menu_tint = 0.75F;
  constexpr float same = 0.001F;
  constexpr int submenu_rows = 5;
  const Palette& palette = context.palette;
  const bool in_menu =
      std::fabs(tint - menu_tint) < same &&
      (base == palette.get(ColorRole::menu_item_text) ||
       base == palette.get(ColorRole::menu_selected_item_text));
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(palette);
  const bool disabled = flags.has(ControlState::disabled);
  if (in_menu && !disabled) {
    draw_arrow(context.canvas, rect, direction, base, scale_of(context.text),
               submenu_rows);
    return;
  }
  draw_button_arrow(context.canvas, rect, direction, theme, disabled,
                    scale_of(context.text));
}

}  // namespace syllablelook::details

namespace syllablelook {

std::shared_ptr<const ngui::look::ControlLook> create_syllable_look() {
  return std::make_shared<const details::SyllableControlLook>();
}

std::expected<void, ngui::Error> register_syllable_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(syllable_look_id), create_syllable_look);
}

}  // namespace syllablelook
