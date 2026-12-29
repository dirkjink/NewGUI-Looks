// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnimbuslook/private/nimbus_control_look.hpp>

#include <libnimbuslook/nimbus_look.hpp>
#include <libnimbuslook/private/nimbus_colors.hpp>
#include <libnimbuslook/private/nimbus_drawing.hpp>
#include <libnimbuslook/private/nimbus_window_decorator.hpp>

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

// The controls of the look Nimbus: labels, buttons, check boxes, text fields,
// sliders and switches. All sizes and colors: docs/nimbus-look.md.

namespace nimbuslook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 27;
constexpr float button_side_inset = 11;
// the end of a drop-down or a button with a menu, with its arrow
constexpr float menu_sign_width = 16;
constexpr gfx::Size menu_sign{7, 5};

// --- Sliders ---
constexpr float slider_size = 17;
constexpr float slider_track = 5;
constexpr float tick_length = 7;

// --- Switches: a groove with the thumb of a slider, since Nimbus has none ---
constexpr gfx::Size switch_area{34, 18};

// --- Steppers ---
constexpr gfx::Size stepper_sign{6, 4};

// --- Text fields and drop-downs ---
constexpr float field_size = 27;
constexpr float menu_field_size = 25;
constexpr float text_side_inset = 6;
// up to the end of the shadow at the upper edge of a text field
constexpr float text_field_edge = control_edge + (2 * line_width);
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

bool is_pressed(ControlStateFlags flags) {
  return flags.has(ControlState::clicked) && !flags.has(ControlState::disabled);
}

// Whether something is under the mouse that a click would change.
bool is_hovered(ControlStateFlags flags) {
  return flags.has(ControlState::hover) && !flags.has(ControlState::disabled);
}

// Whether a button has an edge: a flat one only when there is something to say.
bool has_edge(ControlStateFlags flags) {
  return !flags.has(ControlState::flat) || is_on(flags) || is_pressed(flags) ||
         is_hovered(flags) || shows_focus(flags);
}

// What the mouse does with a control in the state \a flags.
Tone tone_of(ControlStateFlags flags) {
  if (is_pressed(flags)) {
    return Tone::pressed;
  }
  return is_hovered(flags) ? Tone::hover : Tone::rest;
}

// The color of what is drawn on a button.
gfx::Color sign_color(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? disabled_color(theme) : theme.text;
}

// The colors of a button.
Skin button_skin(const Theme& theme, ControlStateFlags flags) {
  Surface surface = Surface::gray;
  if (is_on(flags)) {
    surface = Surface::on;
  } else if (flags.has(ControlState::default_button) &&
             !flags.has(ControlState::disabled)) {
    surface = Surface::blue;
  }
  const Skin skin = skin_of(theme, surface, tone_of(flags));
  return flags.has(ControlState::disabled) ? disabled_skin(theme, skin) : skin;
}

// What lies around \a box: the ring of the focus or a shadow.
void draw_around(gfx::Canvas& canvas, const gfx::Rect& box, const Theme& theme,
                 ControlStateFlags flags,
                 BorderFlags borders = ngui::look::all_borders,
                 float radius = corner_radius) {
  if (shows_focus(flags)) {
    draw_focus(canvas, box, theme, borders, radius);
  } else if (!flags.has(ControlState::disabled) &&
             borders.has(Border::bottom)) {
    draw_below(canvas, box, theme, is_pressed(flags) || is_on(flags), radius);
  }
}

// A button in \a rect, which on return is the area inside its line.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  gfx::Rect box = inset_sides(rect, focus_room, borders);
  if (has_area(rect) && has_area(box) && has_edge(flags)) {
    const Theme theme = theme_of(context.palette);
    draw_around(context.canvas, box, theme, flags, borders);
    draw_surface(context.canvas, box, button_skin(theme, flags), borders);
  }
  rect = inset_sides(rect, control_edge, borders);
}

// What a button keeps free at each side of its label. A narrow one, like the
// one beside NewGUI's color control, keeps more than half of its width for a
// sign.
float side_inset(const DrawContext& context, const gfx::Rect& rect,
                 float inset) {
  constexpr float part = 6;
  return std::min(scaled(inset, context.text), std::floor(rect.width() / part));
}

// The color of a check mark or dot.
gfx::Color mark_color(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    constexpr float dark_mark = 0.22F;
    constexpr float light_mark = 0.35F;
    const Theme theme = theme_of(palette);
    return over(theme.text.with_alpha(theme.dark ? light_mark : dark_mark),
                theme.panel);
  }
  return palette.get(ColorRole::control_mark);
}

// The blue end of a drop-down with its arrow, at the right end of \a rect, the
// area inside its line.
void draw_menu_sign(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const float width = scaled(menu_sign_width, context.text);
  if (!has_area(rect) || rect.width() < width) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  Skin skin = skin_of(theme, Surface::blue, tone_of(flags));
  if (flags.has(ControlState::disabled)) {
    skin = disabled_skin(theme, skin);
  }
  // it gets dark sooner than a button
  constexpr float darkest = 0.55F;
  skin.face.third_at = darkest;
  // with the line around the drop-down, which is blue there
  gfx::Rect part{rect.x1 - width, rect.y0 - line_width, rect.x1 + line_width,
                 rect.y1 + line_width};
  draw_surface(context.canvas, part, skin,
               BorderFlags(Border::top) | Border::right | Border::bottom);
  // the line to the gray part is fainter
  constexpr float faint = 0.4F;
  fill(context.canvas, {part.x0, part.y0, part.x0 + line_width, part.y1},
       skin.edge.start.with_alpha(faint));
  gfx::Color color = sign_color(theme, flags);
  if (is_pressed(flags)) {
    color = hex(0xFFFFFF);
  }
  draw_arrow(
      context.canvas, part, ArrowDirection::down, color,
      {scaled(menu_sign.w, context.text), scaled(menu_sign.h, context.text)});
}

// The square of a check box or radio button in \a rect.
gfx::Rect begin_mark(const gfx::Rect& rect) {
  const float side = std::min(rect.width(), rect.height());
  const gfx::Rect room = box_in(rect, {side, side});
  const float around = std::round(focus_room * side / check_box_size);
  return room.inset_by_copy(around, around);
}

// The part of \a bar before \a scale, from the left or from below.
gfx::Rect filled_part(const gfx::Rect& bar, float scale,
                      layout::Orientation orientation) {
  const float part = std::isfinite(scale) ? std::clamp(scale, 0.0F, 1.0F) : 0;
  gfx::Rect filled = bar;
  if (orientation == layout::Orientation::horizontal) {
    filled.x1 = bar.x0 + std::round(bar.width() * part);
  } else {
    filled.y0 = bar.y1 - std::round(bar.height() * part);
  }
  return filled;
}

// The groove in which a thumb moves, darker above, with a light below.
void draw_groove(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                 bool level, bool disabled) {
  constexpr float light = 0.6F;
  constexpr float faint = 0.3F;
  const float part = disabled ? faint : 1;
  const auto shade = [&](std::uint32_t color) {
    return over(theme.from_gray(hex(color)).with_alpha(part), theme.panel);
  };
  const gfx::Radii radii =
      gfx::Radii::uniform(std::min(rect.width(), rect.height()) / 2);
  const float below = level ? 0 : line_width;
  fill_round(canvas, rect.offset_by_copy(below, line_width - below), radii,
             {.color = theme.light(light * part)});
  const Face face{.start = shade(0x91959D),
                  .second = shade(0x999EA6),
                  .third = shade(0xB4B8C2),
                  .end = shade(0xBEC3CD)};
  fill_round(canvas, rect, radii,
             face_paint(rect, face, level ? Border::top : Border::left));
}

// The part of a groove that is done, in \a color.
void draw_done(gfx::Canvas& canvas, gfx::Rect rect, const gfx::Color& color,
               Border side) {
  if (!has_area(rect)) {
    return;
  }
  constexpr float darker = 0.4F;
  const gfx::Color dark = over(hex(0x000000, darker), color);
  const float radius = std::min(rect.width(), rect.height()) / 2;
  fill_round(
      canvas, rect, gfx::Radii::uniform(radius),
      face_paint(rect,
                 {.start = dark, .second = color, .third = color, .end = color},
                 side));
}

// The surface of a check box, whose gradient is even down to its darkest row,
// or of a disk, which is darkest in the whole middle.
Face mark_face(const Face& face, bool disk) {
  constexpr float half = 0.5F;
  constexpr float light = 0.6F;
  constexpr float box_second = 0.34F;
  constexpr float disk_second = 0.45F;
  constexpr float darkest = 0.68F;
  return {.start = face.start,
          .second =
              disk ? face.third : over(face.start.with_alpha(half), face.third),
          .third = face.third,
          .end = over(face.end.with_alpha(light), face.third),
          .second_at = disk ? disk_second : box_second,
          .third_at = darkest};
}

// The round thumb of a slider or a switch in \a rect, with room for its ring.
void draw_knob(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
               ControlStateFlags flags) {
  gfx::Rect box = rect.inset_by_copy(focus_room, focus_room);
  if (!has_area(box)) {
    return;
  }
  const float radius = std::min(box.width(), box.height()) / 2;
  Skin skin = skin_of(theme, Surface::blue, tone_of(flags));
  if (flags.has(ControlState::disabled)) {
    // the groove does not show through
    skin = disabled_skin(theme, skin);
  }
  skin.face = mark_face(skin.face, true);
  draw_around(canvas, box, theme, flags, ngui::look::all_borders, radius);
  draw_surface(canvas, box, skin, ngui::look::all_borders, radius);
}

// The colors of a check box or radio button.
Skin mark_skin(const Theme& theme, ControlStateFlags flags, bool disk) {
  Skin skin = skin_of(theme, is_on(flags) ? Surface::blue : Surface::gray,
                      tone_of(flags));
  skin.face = mark_face(skin.face, disk);
  return flags.has(ControlState::disabled) ? disabled_skin(theme, skin) : skin;
}

}  // namespace

NimbusControlLook::NimbusControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo NimbusControlLook::info() const {
  // Java takes the desktop's fonts.
  return {.id = nimbus_look_id,
          .display_name = "Nimbus",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> NimbusControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<NimbusWindowDecorator>(text);
}

std::optional<Palette> NimbusControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return nimbus_palette(dark, accent);
}

// --- Labels ---

layout::Alignment NimbusControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float NimbusControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float NimbusControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// The flags and the color to draw a label with. NewGUI would draw a disabled
// one in a tone of its own.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags state,
             const gfx::Color* text_color)
      : flags(state & ~ControlStateFlags(ControlState::disabled)) {
    if (state.has(ControlState::disabled)) {
      own = disabled_color(theme_of(palette));
    } else if (state.has(ControlState::default_button) &&
               state.has(ControlState::clicked)) {
      // on the dark blue of a default button that is pressed
      own = hex(0xFFFFFF);
    } else {
      given = text_color;
    }
  }

  // The color, or nullptr for NewGUI's.
  [[nodiscard]] const gfx::Color* color() const {
    return own.has_value() ? &*own : given;
  }

  ControlStateFlags flags;
  std::optional<gfx::Color> own;
  const gfx::Color* given = nullptr;
};

}  // namespace

void NimbusControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, style.color());
}

void NimbusControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const layout::Alignment& alignment,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.color());
}

void NimbusControlLook::draw_label(DrawContext& context, std::string_view label,
                                   const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Point& where,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where, style.color());
}

void NimbusControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::ImageHandle icon, gfx::Rect rect,
                                   const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const layout::Alignment& alignment,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.color());
}

// --- Sizes ---

Insets NimbusControlLook::frame_insets(const text::TextSystem& text,
                                       FrameType frame_type,
                                       ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  constexpr float group_room = 6;
  switch (frame_type) {
    case FrameType::button:
    case FrameType::text_control:
    case FrameType::menu_field:
      return even(control_edge);
    case FrameType::group:
      return even(group_room);
    case FrameType::scroll_view:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets NimbusControlLook::background_insets(const text::TextSystem& text,
                                            BackgroundType background_type,
                                            ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(button_side_inset, text);
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.right = scaled(menu_sign_width, text) + line_width;
  }
  return insets;
}

std::optional<float> NimbusControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs and the edge of the page
  constexpr float tab_bar_height = 29;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text);
    case ControlKind::menu_field:
      return std::max(scaled(menu_field_size, text),
                      text_view_height(text) + (2 * control_edge));
    case ControlKind::text_control:
      // the line never lies on the shadow
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * text_field_edge));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(check_box_size, text);
  }
  return std::nullopt;
}

Insets NimbusControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room = std::max(
      text_field_edge, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets NimbusControlLook::mark_focus_insets(
    const text::TextSystem& text) const {
  // widgets::CheckBox puts its box this far from its top but its label in the
  // middle of its height, which is the font's and 7 pixels: the room centers
  // the box beside the label
  constexpr float label_room = 7;
  const text::FontHeight font = text.height(text::FontRole::plain);
  const float height = std::ceil(font.ascent + font.descent) + label_room;
  const float room =
      std::max(0.0F, std::floor((height - scaled(check_box_size, text)) / 2));
  return {.left = 0, .top = room, .right = 0, .bottom = room};
}

text::FontRole NimbusControlLook::button_font_role() const {
  return text::FontRole::plain;
}

text::FontRole NimbusControlLook::group_label_font_role() const {
  return text::FontRole::bold;
}

bool NimbusControlLook::has_stepper() const { return true; }

std::optional<gfx::Size> NimbusControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation /*orientation*/) const {
  // NewGUI gives the ends of the bar the room for it
  const float side = scaled(slider_size, text);
  return gfx::Size{side, side};
}

gfx::Size NimbusControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void NimbusControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void NimbusControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  const float side = side_inset(context, rect, button_side_inset);
  rect.x0 += borders.has(Border::left) ? side : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? side : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void NimbusControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/,
    layout::Orientation /*orientation*/) const {
  draw_menu_sign(context, rect, flags);
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}
void NimbusControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // a button; its blue end comes with the background
  gfx::Rect box = rect;
  draw_button(context, box, flags, borders);
  rect = box;
}

void NimbusControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, has the line of the frame in it
  if (!has_area(rect) || !popup_indicator) {
    return;
  }
  draw_menu_sign(context, rect.inset_by_copy(line_width, line_width), flags);
}
void NimbusControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    fill(context.canvas, rect,
         face_paint(rect, button_skin(theme, flags).face));
  }
}

// --- Check boxes and radio buttons ---

void NimbusControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect box = begin_mark(rect);
  if (!has_area(box)) {
    return;
  }
  constexpr float radius = 2;
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  rect = box;
  draw_around(canvas, box, theme,
              flags & ~ControlStateFlags(ControlState::activated),
              ngui::look::all_borders, radius);
  gfx::Rect inside = box;
  draw_surface(canvas, inside, mark_skin(theme, flags, false),
               ngui::look::all_borders, radius);
  const gfx::Color color = mark_color(context.palette, flags);
  const float unit = box.width() / (check_box_size - (2 * focus_room));
  if (flags.has(ControlState::partially_activated)) {
    constexpr gfx::Size bar{8, 2};
    fill(canvas, box_in(box, {bar.w * unit, bar.h * unit}, false), color);
  } else if (flags.has(ControlState::activated)) {
    constexpr gfx::Point mark{3, 1};
    draw_check(canvas, {box.x0 + (mark.x * unit), box.y0 + (mark.y * unit)},
               unit, color);
  }
}

void NimbusControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect box = begin_mark(rect);
  if (!has_area(box)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  rect = box;
  const float radius = box.width() / 2;
  draw_around(canvas, box, theme,
              flags & ~ControlStateFlags(ControlState::activated),
              ngui::look::all_borders, radius);
  gfx::Rect inside = box;
  draw_surface(canvas, inside, mark_skin(theme, flags, true),
               ngui::look::all_borders, radius);
  if (is_on(flags)) {
    // the dot is lighter above
    constexpr float size = 6;
    constexpr float top = 0.35F;
    constexpr float bottom = 0.8F;
    const float unit = box.width() / (check_box_size - (2 * focus_room));
    const gfx::Rect dot = box_in(box, {size * unit, size * unit}, false);
    const gfx::Color color = mark_color(context.palette, flags);
    if (has_area(dot)) {
      fill_round(canvas, dot, gfx::Radii::uniform(dot.width() / 2),
                 face_paint(dot, {.start = color.with_alpha(top),
                                  .second = color.with_alpha(bottom),
                                  .third = color,
                                  .end = color.with_alpha(bottom)}));
    }
  }
}

// --- Text fields ---
std::optional<gfx::Color> NimbusControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::disabled)) {
    constexpr float lighter = 0.2F;
    return theme_of(palette).light(lighter);
  }
  return palette.get(ColorRole::document_background);
}
void NimbusControlLook::draw_text_control_border(DrawContext& context,
                                                 gfx::Rect& rect,
                                                 const gfx::Color& base,
                                                 ControlStateFlags flags,
                                                 BorderFlags borders) const {
  const gfx::Rect box = inset_sides(rect, focus_room, borders);
  if (has_area(rect) && has_area(box)) {
    // dark above, fainter at the sides and below; two more rows of shadow
    constexpr float top = 0.445F;
    constexpr float side = 0.28F;
    constexpr float bottom = 0.25F;
    constexpr float second = 0.2F;
    constexpr float third = 0.1F;
    constexpr float faint = 0.24F;
    const Palette& palette = context.palette;
    const bool disabled = flags.has(ControlState::disabled);
    const bool invalid = flags.has(ControlState::invalid) && !disabled;
    gfx::Canvas& canvas = context.canvas;
    if (shows_focus(flags)) {
      draw_focus(canvas, box, theme_of(palette), borders, 0);
    }
    fill(canvas, box,
         text_control_background(palette, base, flags)
             .value_or(palette.get(ColorRole::document_background)));
    gfx::Rect inside = box;
    if (invalid) {
      draw_lines(canvas, inside, palette.get(ColorRole::failure), borders);
    } else {
      const float part = disabled ? faint : 1;
      draw_lines(canvas, inside, hex(0x000000, top * part),
                 borders & BorderFlags(Border::top));
      draw_lines(canvas, inside, hex(0x000000, bottom * part),
                 borders & BorderFlags(Border::bottom));
      draw_lines(canvas, inside, hex(0x000000, side * part),
                 borders & (BorderFlags(Border::left) | Border::right));
      if (borders.has(Border::top)) {
        draw_lines(canvas, inside, hex(0x000000, second * part), Border::top);
        draw_lines(canvas, inside, hex(0x000000, third * part), Border::top);
      }
    }
  }
  rect = inset_sides(rect, control_edge, borders);
}

void NimbusControlLook::draw_stepper_button(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags,
                                            ArrowDirection direction) const {
  if (!has_area(rect)) {
    return;
  }
  // The two halves are one box with a line between them, which belongs to the
  // upper one. NewGUI says "activated" for the one the mouse holds.
  const Theme theme = theme_of(context.palette);
  // NewGUI put the color of controls there
  fill(context.canvas, rect, theme.panel);
  const bool up = direction == ArrowDirection::up;
  const bool disabled = flags.has(ControlState::disabled);
  const bool held =
      flags.has_any(ControlState::activated | ControlState::clicked) &&
      !disabled;
  Tone tone = is_hovered(flags) ? Tone::hover : Tone::rest;
  if (held) {
    tone = Tone::pressed;
  }
  Skin skin = skin_of(theme, Surface::blue, tone);
  if (disabled) {
    skin = disabled_skin(theme, skin);
  }
  gfx::Rect box = rect.inset_by_copy(focus_room, 0);
  (up ? box.y0 : box.y1) += up ? focus_room : -focus_room;
  if (!has_area(box)) {
    return;
  }
  // each shows its half of the box
  gfx::Rect whole = box;
  (up ? whole.y1 : whole.y0) += up ? box.height() : -box.height();
  const BorderFlags outer = BorderFlags(Border::left) | Border::right |
                            (up ? Border::top : Border::bottom);
  if (!up && !disabled) {
    draw_below(context.canvas, box, theme, false);
  }
  fill_round(context.canvas, box, radii_of(outer),
             edge_paint(whole, skin.edge));
  rect = inset_sides(box, line_width, up ? ngui::look::all_borders : outer);
  if (!has_area(rect)) {
    return;
  }
  fill_round(context.canvas, rect, radii_of(outer, corner_radius - line_width),
             face_paint(whole.inset_by_copy(0, line_width), skin.face));
  draw_arrow(context.canvas, rect, direction,
             held ? hex(0xFFFFFF) : sign_color(theme, flags),
             {scaled(stepper_sign.w, context.text),
              scaled(stepper_sign.h, context.text)});
}

std::optional<gfx::Color> NimbusControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // NewGUI keeps the text's color, which needs a lighter one below it
  constexpr float part = 0.5F;
  return theme_of(palette).accent.with_alpha(part);
}

// --- Sliders ---

gfx::Color NimbusControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return palette.get(ColorRole::panel_background);
}

void NimbusControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // on it the middle of the thumb goes from end to end
  const gfx::Rect track =
      band_of(rect, scaled(slider_track, context.text), orientation);
  const Theme theme = theme_of(context.palette);
  const bool level = orientation == layout::Orientation::horizontal;
  const Border side = level ? Border::top : Border::left;
  const bool disabled = flags.has(ControlState::disabled);
  // the color slider_bar_color() gave is the window's own
  if (right_fill_color == context.palette.get(ColorRole::panel_background)) {
    draw_groove(context.canvas, track, theme, level, disabled);
  } else {
    draw_done(context.canvas, track, over(right_fill_color, theme.panel), side);
  }
  if (left_fill_color == right_fill_color) {
    return;
  }
  draw_done(
      context.canvas, filled_part(track, slider_scale, orientation),
      disabled ? disabled_color(theme) : over(left_fill_color, theme.panel),
      side);
}

void NimbusControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& base,
                                        gfx::Color fill_color,
                                        ControlStateFlags flags,
                                        layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}
void NimbusControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  if (has_area(rect)) {
    draw_knob(context.canvas, rect, theme_of(context.palette), flags);
  }
}

void NimbusControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // Nimbus has one form of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void NimbusControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void NimbusControlLook::draw_slider_hash_marks(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    std::int32_t count, HashMarkLocation location, ControlStateFlags /*flags*/,
    layout::Orientation orientation) const {
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const float start = horizontal ? rect.x0 : rect.y0;
  const float length = (horizontal ? rect.width() : rect.height()) - line_width;
  if (!has_area(rect) || !(length > 0) || !std::isfinite(length)) {
    return;
  }
  // at least the two ends, at most every third pixel: the application's count
  // is unbounded
  constexpr float closest = 3;
  constexpr float most = 4096;
  const auto fit = static_cast<std::int32_t>(
      std::min(std::floor(length / closest) + 1, most));
  const std::int32_t marks =
      std::clamp(count, std::int32_t{2}, std::max(fit, std::int32_t{2}));
  const float step = length / static_cast<float>(marks - 1);
  constexpr float part = 0.83F;
  const Theme theme = theme_of(context.palette);
  const gfx::Color color = over(theme.text.with_alpha(part), theme.panel);
  // they stand beside the thumb
  const float middle =
      horizontal ? (rect.y0 + rect.y1) / 2 : (rect.x0 + rect.x1) / 2;
  const float frame_size = scaled(slider_size, context.text);
  const float side = std::round(middle - (frame_size / 2));
  const auto draw_row = [&](float across) {
    for (std::int32_t i = 0; i < marks; i++) {
      const float along = std::round(start + (static_cast<float>(i) * step));
      fill(context.canvas,
           horizontal ? gfx::Rect{along, across, along + line_width,
                                  across + tick_length}
                      : gfx::Rect{across, along, across + tick_length,
                                  along + line_width},
           color);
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
    draw_row(side + frame_size);
  }
}

// --- Switches ---

void NimbusControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  const gfx::Rect groove = rect.inset_by_copy(line_width, line_width);
  if (!has_area(groove)) {
    return;
  }
  if (on) {
    draw_done(context.canvas, groove,
              disabled ? disabled_color(theme) : theme.accent, Border::top);
  } else {
    draw_groove(context.canvas, groove, theme, true, disabled);
  }
  const float size = std::min(rect.width(), rect.height());
  gfx::Rect knob = rect;
  if (on) {
    knob.x0 = knob.x1 - size;
  } else {
    knob.x1 = knob.x0 + size;
  }
  draw_knob(context.canvas, knob, theme,
            flags & ~ControlStateFlags(ControlState::activated));
}

// --- Arrows ---

void NimbusControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& base,
                                         ArrowDirection direction,
                                         ControlStateFlags flags,
                                         float /*tint*/) const {
  // a filled triangle; NewGUI points at the menus of items with it
  constexpr gfx::Size size{8, 7};
  constexpr float part = 0.8F;
  if (!has_area(rect)) {
    return;
  }
  // The item of a menu points to the side and gives the color of its text.
  // Others give the color they stand on.
  gfx::Color color = sign_color(theme_of(context.palette), flags);
  const bool aside =
      direction == ArrowDirection::left || direction == ArrowDirection::right;
  if (aside && !flags.has(ControlState::disabled) &&
      base == context.palette.get(ColorRole::menu_selected_item_text)) {
    color = base;
  }
  draw_arrow(context.canvas, rect, direction, color.with_alpha(part),
             {scaled(size.w, context.text), scaled(size.h, context.text)});
}

}  // namespace nimbuslook::details

namespace nimbuslook {

std::shared_ptr<const ngui::look::ControlLook> create_nimbus_look() {
  return std::make_shared<const details::NimbusControlLook>();
}

std::expected<void, ngui::Error> register_nimbus_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(nimbus_look_id), create_nimbus_look);
}

}  // namespace nimbuslook
