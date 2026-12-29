// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libqtcurvelook/private/qtcurve_control_look.hpp>

#include <libqtcurvelook/private/qtcurve_colors.hpp>
#include <libqtcurvelook/private/qtcurve_drawing.hpp>
#include <libqtcurvelook/private/qtcurve_window_decorator.hpp>
#include <libqtcurvelook/qtcurve_look.hpp>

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
#include <utility>

// The controls of the look QtCurve: labels, buttons, check boxes, text fields,
// sliders and switches. All sizes and colors: docs/qtcurve-look.md.

namespace qtcurvelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 23;
constexpr float button_side_inset = 9;
// the end of a drop-down or a button with a menu, with its arrow
constexpr float menu_sign_width = 17;

// --- Sliders ---
constexpr gfx::Size slider_size{23, 15};
constexpr float slider_track = 5;
constexpr float tick_length = 3;

// --- Switches: a groove with the thumb of a slider, since QtCurve has none ---
constexpr gfx::Size switch_area{40, 15};

// --- Text fields and drop-downs ---
constexpr float field_size = 20;
constexpr float text_side_inset = 4;
// the line of a text field and the shadow beside it
constexpr float text_field_edge = 2 * line_width;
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

// Whether the accent lies around a control: with the focus, under the mouse, or
// around the default button. What is held or on lies in a hollow instead.
bool is_glowing(ControlStateFlags flags) {
  return !flags.has(ControlState::disabled) &&
         (is_hovered(flags) || flags.has(ControlState::focused) ||
          flags.has(ControlState::default_button));
}

// The colors of a button. A disabled one has nearly the window's.
Skin button_skin(const Theme& theme, ControlStateFlags flags, bool stays_down) {
  const bool disabled = flags.has(ControlState::disabled);
  const Tone tone = stays_down && is_on(flags) ? Tone::pressed : tone_of(flags);
  Skin skin = skin_of(disabled ? theme.panel : theme.button, tone);
  if (tone != Tone::pressed && is_glowing(flags)) {
    skin.line = shade(theme.accent, factor::line);
  }
  return skin;
}

// A raised box or one that is held in \a rect, with what lies around it; on
// return the area inside its line. \a stays_down says whether it looks held
// while it is on.
void draw_raised(gfx::Canvas& canvas, gfx::Rect& rect, const Theme& theme,
                 ControlStateFlags flags, bool stays_down,
                 BorderFlags borders = ngui::look::all_borders,
                 float radius = corner_radius) {
  const bool down = is_pressed(flags) || (stays_down && is_on(flags));
  Relief relief = is_glowing(flags) ? Relief::glowing : Relief::raised;
  if (down) {
    relief = Relief::sunk;
  }
  draw_relief(canvas, rect, theme, relief, borders, radius);
  draw_box(canvas, rect, button_skin(theme, flags, stays_down), Border::top,
           borders, radius);
}

// A button in \a rect, which on return is the area inside its line.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  gfx::Rect box = inset_sides(rect, around, borders);
  if (has_area(rect) && has_area(box) && has_edge(flags)) {
    draw_raised(context.canvas, box, theme_of(context.palette), flags, true,
                borders);
  }
  rect = inset_sides(rect, control_edge, borders);
}

// The line and the floor of a text field in \a rect, which on return is the
// area inside the line.
void draw_field(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                const gfx::Color& floor, BorderFlags borders) {
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  const bool invalid = flags.has(ControlState::invalid) && !disabled;
  if (!invalid && !is_hovered(flags) && !shows_focus(flags)) {
    draw_hollow(context.canvas, rect, theme, floor, borders);
    return;
  }
  // the accent, and a pale line of it inside
  constexpr float pale_shade = 0.9F;
  constexpr float pale_part = 0.4F;
  const gfx::Color color =
      invalid ? context.palette.get(ColorRole::failure) : theme.accent;
  const auto draw = [&](const gfx::Color& tone, float radius) {
    fill_round(context.canvas, rect, radii_of(borders, radius),
               {.color = tone});
  };
  draw(invalid ? color : shade(color, factor::line), corner_radius);
  rect = inset_sides(rect, line_width, borders);
  draw(over(shade(color, pale_shade).with_alpha(pale_part), floor),
       corner_radius - line_width);
  gfx::Rect inside = inset_sides(rect, line_width, borders);
  std::swap(rect, inside);
  draw(floor, corner_radius - (2 * line_width));
  std::swap(rect, inside);
}

// What a button keeps free at each side of its label. A narrow one, like the
// one beside NewGUI's color control, keeps more than half of its width for a
// sign.
float side_inset(const DrawContext& context, const gfx::Rect& rect,
                 float inset) {
  constexpr float part = 6;
  return std::min(scaled(inset, context.text), std::floor(rect.width() / part));
}

// The arrow of a drop-down at the right end of \a rect, the area inside its
// line. Under the mouse it has the accent.
void draw_menu_sign(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const float width = scaled(menu_sign_width, context.text);
  if (!has_area(rect) || rect.width() < width) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  draw_arrow(context.canvas, {rect.x1 - width, rect.y0, rect.x1, rect.y1},
             ArrowDirection::down,
             is_hovered(flags) && !is_pressed(flags)
                 ? shade(theme.accent, factor::strong)
                 : sign_color(theme, flags),
             scaled(1, context.text));
}

// The square of a check box or radio button in \a rect.
gfx::Rect begin_mark(const gfx::Rect& rect) {
  const float side = std::min(rect.width(), rect.height());
  const gfx::Rect room = box_in(rect, {side, side});
  const float outside = std::round(around * side / check_box_size);
  return room.inset_by_copy(outside, outside);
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

// The groove in which a thumb moves, darker above or at the left.
void draw_groove(gfx::Canvas& canvas, gfx::Rect rect, const Theme& theme,
                 bool level, bool disabled) {
  const float radius = std::min(rect.width(), rect.height()) / 2;
  draw_relief(canvas, rect, theme, Relief::sunk, ngui::look::all_borders,
              radius);
  const Skin skin{.face = disabled ? face_of(theme.panel, 0.96F, 1.03F)
                                   : face_of(theme.panel, 0.86F, 0.925F),
                  .line = theme.line()};
  draw_box(canvas, rect, skin, level ? Border::top : Border::left,
           ngui::look::all_borders, radius);
}

// The part of a groove that is done, in \a color.
void draw_done(gfx::Canvas& canvas, gfx::Rect rect, const gfx::Color& color,
               bool level) {
  if (!has_area(rect)) {
    return;
  }
  const float radius = std::min(rect.width(), rect.height()) / 2;
  draw_box(canvas, rect,
           {.face = face_of(color, 1.06F, 0.935F),
            .line = shade(color, factor::line)},
           level ? Border::top : Border::left, ngui::look::all_borders, radius);
}

// The thumb of a slider in \a rect, with the room around it.
void draw_thumb(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                ControlStateFlags flags, layout::Orientation orientation) {
  gfx::Rect box = rect.inset_by_copy(around, around);
  if (!has_area(box)) {
    return;
  }
  const gfx::Rect thumb = box;
  // the light of the mouse stays while it is held
  if (flags.has(ControlState::clicked)) {
    flags = (flags & ~ControlStateFlags(ControlState::clicked)) |
            ControlState::hover;
  }
  Skin skin = button_skin(theme, flags, false);
  const bool glowing = is_glowing(flags);
  if (glowing) {
    skin.line = shade(theme.accent, factor::thumb_line);
  }
  draw_relief(canvas, box, theme, glowing ? Relief::glowing : Relief::raised,
              ngui::look::all_borders, corner_radius);
  draw_box(canvas, box, skin,
           orientation == layout::Orientation::horizontal ? Border::top
                                                          : Border::left,
           ngui::look::all_borders, corner_radius);
  draw_grip(
      canvas, thumb,
      shade(flags.has(ControlState::disabled) ? theme.panel : theme.button,
            factor::line),
      orientation);
}

}  // namespace

QtCurveControlLook::QtCurveControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo QtCurveControlLook::info() const {
  // KDE takes the desktop's fonts.
  return {.id = qtcurve_look_id,
          .display_name = "QtCurve",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> QtCurveControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<QtCurveWindowDecorator>(text);
}

std::optional<Palette> QtCurveControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return qtcurve_palette(dark, accent);
}

// --- Labels ---

layout::Alignment QtCurveControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float QtCurveControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float QtCurveControlLook::default_item_spacing(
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

void QtCurveControlLook::draw_label(DrawContext& context,
                                    std::string_view label, gfx::Rect rect,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, style.color());
}

void QtCurveControlLook::draw_label(DrawContext& context,
                                    std::string_view label, gfx::Rect rect,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const layout::Alignment& alignment,
                                    const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.color());
}

void QtCurveControlLook::draw_label(DrawContext& context,
                                    std::string_view label,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const gfx::Point& where,
                                    const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where, style.color());
}

void QtCurveControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.color());
}

// --- Sizes ---

Insets QtCurveControlLook::frame_insets(const text::TextSystem& text,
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

Insets QtCurveControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> QtCurveControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs and the upper edge of the page
  constexpr float tab_bar_height = 23;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text);
    case ControlKind::menu_field:
      return std::max(scaled(button_size, text),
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

Insets QtCurveControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room = std::max(
      text_field_edge, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets QtCurveControlLook::mark_focus_insets(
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

text::FontRole QtCurveControlLook::button_font_role() const {
  return text::FontRole::plain;
}

text::FontRole QtCurveControlLook::group_label_font_role() const {
  return text::FontRole::bold;
}

bool QtCurveControlLook::has_stepper() const { return true; }

std::optional<gfx::Size> QtCurveControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  // NewGUI gives the ends of the bar the room for it
  const gfx::Size size{scaled(slider_size.w, text),
                       scaled(slider_size.h, text)};
  return orientation == layout::Orientation::horizontal
             ? size
             : gfx::Size{size.h, size.w};
}

gfx::Size QtCurveControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void QtCurveControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void QtCurveControlLook::do_draw_button_background(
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

void QtCurveControlLook::do_draw_button_with_pop_up_background(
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
void QtCurveControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // a button; its arrow comes with the background
  gfx::Rect box = rect;
  draw_button(context, box, flags, borders);
  rect = box;
}

void QtCurveControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  if (has_area(rect) && popup_indicator) {
    draw_menu_sign(context, rect, flags);
  }
}
void QtCurveControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    fill(context.canvas, rect,
         face_paint(rect, button_skin(theme, flags, true).face));
  }
}

// --- Check boxes and radio buttons ---

void QtCurveControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect box = begin_mark(rect);
  if (!has_area(box)) {
    return;
  }
  constexpr float radius = 3;
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  rect = box;
  gfx::Rect inside = box;
  draw_raised(canvas, inside, theme, flags, false, ngui::look::all_borders,
              radius);
  const gfx::Color color = sign_color(theme, flags);
  if (flags.has(ControlState::partially_activated)) {
    constexpr gfx::Size bar{7, 2};
    const float unit = box.width() / (check_box_size - (2 * around));
    // a pixel below the middle
    const gfx::Rect below{box.x0, box.y0 + line_width, box.x1, box.y1};
    fill(canvas, box_in(below, {bar.w * unit, bar.h * unit}), color);
  } else if (flags.has(ControlState::activated)) {
    draw_check(canvas, box, color);
  }
}

void QtCurveControlLook::draw_radio_button(DrawContext& context,
                                           gfx::Rect& rect,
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
  gfx::Rect inside = box;
  draw_raised(canvas, inside, theme, flags, false, ngui::look::all_borders,
              box.width() / 2);
  if (is_on(flags)) {
    constexpr float size = 5.6F;
    const float unit = box.width() / (check_box_size - (2 * around));
    const gfx::Rect dot = box_in(box, {size * unit, size * unit}, false);
    fill_round(canvas, dot, gfx::Radii::uniform(dot.width() / 2),
               {.color = sign_color(theme, flags)});
  }
}

// --- Text fields ---
std::optional<gfx::Color> QtCurveControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::disabled)) {
    return palette.get(ColorRole::panel_background);
  }
  return palette.get(ColorRole::document_background);
}
void QtCurveControlLook::draw_text_control_border(DrawContext& context,
                                                  gfx::Rect& rect,
                                                  const gfx::Color& base,
                                                  ControlStateFlags flags,
                                                  BorderFlags borders) const {
  if (has_area(rect)) {
    gfx::Rect box = rect;
    draw_field(
        context, box, flags,
        text_control_background(context.palette, base, flags)
            .value_or(context.palette.get(ColorRole::document_background)),
        borders);
  }
  rect = inset_sides(rect, text_field_edge, borders);
}

void QtCurveControlLook::draw_stepper_button(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& base,
                                             ControlStateFlags flags,
                                             ArrowDirection direction) const {
  if (!has_area(rect)) {
    return;
  }
  // The two halves are one text field that holds the arrows only. NewGUI says
  // "activated" for the one the mouse holds.
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  // NewGUI put the color of controls there
  fill(canvas, rect, theme.panel);
  const bool up = direction == ArrowDirection::up;
  const bool held =
      flags.has_any(ControlState::activated | ControlState::clicked) &&
      !flags.has(ControlState::disabled);
  // each shows its half of the field
  gfx::Rect whole = rect;
  (up ? whole.y1 : whole.y0) += up ? rect.height() : -rect.height();
  canvas.save();
  canvas.clip_rect(rect);
  draw_field(context, whole,
             flags & ~(ControlState::activated | ControlState::clicked),
             text_control_background(context.palette, base, flags)
                 .value_or(theme.base),
             ngui::look::all_borders);
  canvas.restore();
  // the two arrows stand closer to each other than to the line
  constexpr float beyond = 3;
  constexpr float between = 1;
  rect = {rect.x0 + line_width, rect.y0 + (up ? beyond : between),
          rect.x1 - line_width, rect.y1 - (up ? 0 : 2 * between)};
  draw_arrow(canvas, rect, direction,
             held || is_hovered(flags) ? shade(theme.accent, factor::strong)
                                       : sign_color(theme, flags),
             scaled(1, context.text));
}

std::optional<gfx::Color> QtCurveControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // NewGUI keeps the text's color, which needs a lighter one below it
  constexpr float part = 0.5F;
  return theme_of(palette).accent.with_alpha(part);
}

// --- Sliders ---

gfx::Color QtCurveControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return palette.get(ColorRole::panel_background);
}

void QtCurveControlLook::draw_slider_bar(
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
  const bool disabled = flags.has(ControlState::disabled);
  draw_groove(context.canvas, track, theme, level, disabled);
  // the color slider_bar_color() gave is the window's own
  if (right_fill_color != context.palette.get(ColorRole::panel_background)) {
    draw_done(context.canvas, track, over(right_fill_color, theme.panel),
              level);
  }
  // a disabled one is empty
  if (left_fill_color != right_fill_color && !disabled) {
    draw_done(context.canvas, filled_part(track, slider_scale, orientation),
              over(left_fill_color, theme.panel), level);
  }
}

void QtCurveControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}
void QtCurveControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (has_area(rect)) {
    draw_thumb(context.canvas, rect, theme_of(context.palette), flags,
               orientation);
  }
}

void QtCurveControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // QtCurve has one form of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void QtCurveControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void QtCurveControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = theme_of(context.palette).line();
  // they stand beside the thumb
  const float middle =
      horizontal ? (rect.y0 + rect.y1) / 2 : (rect.x0 + rect.x1) / 2;
  const float frame_size = scaled(slider_size.h, context.text);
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

void QtCurveControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  const gfx::Rect groove = rect.inset_by_copy(around, around);
  if (!has_area(groove)) {
    return;
  }
  draw_groove(context.canvas, groove, theme, true, disabled);
  if (on && !disabled) {
    draw_done(context.canvas, groove, theme.accent, true);
  }
  gfx::Rect knob = rect;
  const float length =
      std::min(rect.width(), scaled(slider_size.w, context.text));
  if (on) {
    knob.x0 = knob.x1 - length;
  } else {
    knob.x1 = knob.x0 + length;
  }
  draw_thumb(context.canvas, knob, theme,
             flags & ~ControlStateFlags(ControlState::activated),
             layout::Orientation::horizontal);
}

// --- Arrows ---

void QtCurveControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& base,
                                          ArrowDirection direction,
                                          ControlStateFlags flags,
                                          float /*tint*/) const {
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
  draw_arrow(context.canvas, rect, direction, color, scaled(1, context.text));
}

}  // namespace qtcurvelook::details

namespace qtcurvelook {

std::shared_ptr<const ngui::look::ControlLook> create_qtcurve_look() {
  return std::make_shared<const details::QtCurveControlLook>();
}

std::expected<void, ngui::Error> register_qtcurve_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(qtcurve_look_id), create_qtcurve_look);
}

}  // namespace qtcurvelook
