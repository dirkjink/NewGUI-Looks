// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libdeepinlook/private/deepin_control_look.hpp>

#include <libdeepinlook/deepin_look.hpp>
#include <libdeepinlook/private/deepin_colors.hpp>
#include <libdeepinlook/private/deepin_drawing.hpp>
#include <libdeepinlook/private/deepin_window_decorator.hpp>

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

// The controls of the look Deepin: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/deepin-look.md.

namespace deepinlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 36;
constexpr float button_side_inset = 10;
constexpr FaceShade rest_face{
    .from = {.light = hex(0xE6E6E6), .dark = hex(0x484848)},
    .to = {.light = hex(0xE3E3E3), .dark = hex(0x414141)}};
constexpr FaceShade hover_face{
    .from = {.light = hex(0xCFCFCF), .dark = hex(0x5A5A5A)},
    .to = {.light = hex(0xCCCCCC), .dark = hex(0x545454)}};
constexpr FaceShade disabled_face{
    .from = {.light = hex(0xF0F0F0), .dark = hex(0x2F2F2F)},
    .to = {.light = hex(0xEFEFEF), .dark = hex(0x2D2D2D)}};
// a pressed one has the accent over it
constexpr FaceShade pressed_base{
    .from = {.light = hex(0xB2B2C1), .dark = hex(0x3A3A56)},
    .to = {.light = hex(0xBDBDC8), .dark = hex(0x363657)}};
constexpr float pressed_accent = 0.1F;

// The default button, the theme's suggested action
constexpr FaceTones default_rest{.from = {.light = 0.092F, .dark = 0.092F},
                                 .to = {.light = 0, .dark = 0}};
constexpr FaceTones default_hover{.from = {.light = -0.016F, .dark = 0.18F},
                                  .to = {.light = -0.098F, .dark = 0.098F}};
constexpr FaceTones default_pressed{.from = {.light = -0.094F, .dark = -0.029F},
                                    .to = {.light = -0.141F, .dark = -0.113F}};

// The arrow of a drop-down: its middle from the button's right edge, and the
// room for it
constexpr float drop_down_inset = 16;
constexpr float drop_down_room = 30;

// --- Check boxes and radio buttons ---
constexpr float check_radius = 3;
constexpr float checked_radius = 4;
constexpr float check_line = 2;
// around the box: the ring of the focus and a gap
constexpr float mark_room = 4;
constexpr float mark_ring_radius = 6;
// the two pixels of an empty box's border, and what is inside
constexpr Shade mark_outer{.light = hex(0x696969), .dark = hex(0xA3A3A3)};
constexpr Shade mark_inner{.light = hex(0x696969), .dark = hex(0x7D7D7D)};
constexpr Shade mark_outer_disabled{.light = hex(0xBDBDBD),
                                    .dark = hex(0x494949)};
constexpr Shade mark_inner_disabled{.light = hex(0xBDBDBD),
                                    .dark = hex(0x383838)};
constexpr Shade mark_fill{.light = hex(0xF8F8F8), .dark = hex(0x121212)};
constexpr gfx::Size bar_size{8, 2};
constexpr Shade bar_fill{.light = hex(0x262626), .dark = hex(0xDBDBDB)};
constexpr Shade bar_disabled{.light = hex(0xA3A3A3), .dark = hex(0x595959)};
// the check mark lets what is below the box shine through
constexpr float check_opacity = 0.7F;
constexpr float radio_line_inset = 0.6F;
constexpr Shade radio_line{.light = hex(0x4A4A4A), .dark = hex(0x8A8A8A)};
constexpr Shade radio_line_disabled{.light = hex(0xB0B0B0),
                                    .dark = hex(0x434343)};
constexpr float radio_dot = 8;
constexpr Shade radio_dot_fill{.light = hex(0xFFFFFF), .dark = hex(0x000000)};
constexpr Tone radio_hover{.light = 0.2F, .dark = 0.2F};
constexpr Tone radio_pressed{.light = -0.1F, .dark = -0.1F};

// --- Sliders ---
constexpr gfx::Size slider_thumb{20, 24};  // of a horizontal one
// widgets::Slider has no more room above its groove
constexpr float slider_most_height = 19;
constexpr float slider_groove = 4;
constexpr float groove_dash = 2;
constexpr float groove_period = 3;
// a longer groove has no dashes: they would be too many to draw
constexpr float longest_dashed = 8192;
constexpr Shade groove{.light = hex(0xBFBFBF), .dark = hex(0x575757)};
constexpr Shade groove_disabled{.light = hex(0xE1E1E1), .dark = hex(0x343434)};
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{50, 24};
constexpr float switch_room = 4;
constexpr float switch_ring_radius = 10;
constexpr Shade switch_off{.light = hex(0x3C3C3C), .dark = hex(0xCACACA)};
constexpr Shade switch_off_disabled{.light = hex(0xA3A3A3),
                                    .dark = hex(0x5F5F5F)};

// --- Text fields ---
constexpr float field_size = 36;
constexpr Shade field_disabled{.light = hex(0xF0F0F0), .dark = hex(0x2E2E2E)};
constexpr Shade field_invalid{.light = hex(0xF7DBDA), .dark = hex(0x432726)};
constexpr Tone field_ring{.light = -0.1F, .dark = -0.1F};
constexpr float text_side_inset = 8;
constexpr float spinner_sign = 16;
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

Face pressed_face(const Palette& palette) {
  const gfx::Color veil = accent_of(palette).with_alpha(pressed_accent);
  const Face base = pressed_base.for_palette(palette);
  return {.from = over(veil, base.from), .to = over(veil, base.to)};
}

Face faded_face(const Palette& palette, const Face& face) {
  return {.from = faded(palette, face.from), .to = faded(palette, face.to)};
}

// The surface of the default button.
Face default_face(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return faded_face(palette, default_rest.for_palette(palette));
  }
  if (is_on(flags) || is_held(flags)) {
    return default_pressed.for_palette(palette);
  }
  return (flags.has(ControlState::hover) ? default_hover : default_rest)
      .for_palette(palette);
}

// The surface of a button; std::nullopt for a flat one at rest.
std::optional<Face> button_face(const Palette& palette,
                                ControlStateFlags flags) {
  if (flags.has(ControlState::default_button)) {
    return default_face(palette, flags);
  }
  const bool flat = flags.has(ControlState::flat);
  if (flags.has(ControlState::disabled)) {
    if (is_on(flags)) {
      return plain_face(faded(palette, accent_of(palette)));
    }
    return flat ? std::nullopt
                : std::optional(disabled_face.for_palette(palette));
  }
  if (is_held(flags)) {
    return pressed_face(palette);
  }
  if (is_on(flags)) {
    return plain_face(accent_of(palette));
  }
  if (flags.has(ControlState::hover)) {
    return hover_face.for_palette(palette);
  }
  return flat ? std::nullopt : std::optional(rest_face.for_palette(palette));
}

// The color of a button's label.
gfx::Color button_text(const Palette& palette, ControlStateFlags flags) {
  const bool standard = flags.has(ControlState::default_button);
  if (flags.has(ControlState::disabled)) {
    return standard || is_on(flags) ? faded_text(palette)
                                    : disabled_text.for_palette(palette);
  }
  const gfx::Color accent = accent_of(palette);
  if (standard) {
    return text_on(accent);
  }
  if (is_held(flags)) {
    return accent;
  }
  return is_on(flags) ? text_on(accent) : palette.get(ColorRole::control_text);
}

// The radii of a button: the theme's, or the ones the caller asks for; square
// where a side not in \a borders joins another button.
gfx::Radii button_radii(const std::optional<gfx::Radii>& radii,
                        BorderFlags borders) {
  if (!radii.has_value()) {
    return radii_of(corner_radius, borders);
  }
  const gfx::Radii joined = radii_of(1, borders);
  return {.tl = radii->tl * joined.tl,
          .tr = radii->tr * joined.tr,
          .br = radii->br * joined.br,
          .bl = radii->bl * joined.bl};
}

// A button in \a rect, which on return is the area inside its border.
void draw_frame(DrawContext& context, gfx::Rect& rect, const gfx::Radii& radii,
                ControlStateFlags flags, BorderFlags borders) {
  const Palette& palette = context.palette;
  const std::optional<Face> face = button_face(palette, flags);
  const gfx::RRect shape{.rect = rect, .radii = radii};
  if (shows_focus(flags)) {
    draw_focused(context.canvas, palette, shape, accent_of(palette), face);
  } else if (has_area(rect) && face.has_value()) {
    if (flags.has(ControlState::flat)) {
      draw_face(context.canvas, shape, *face);
    } else {
      draw_box(context.canvas, shape, *face, border_veil.for_palette(palette),
               borders);
    }
  }
  rect = inset_sides(rect, line_width, borders);
}

// The surface \a by inside draw_frame()'s outline once more, since NewGUI
// draws the two apart; the ring of the focus stays free. \a radii are the
// button's outer ones.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  const gfx::Radii& radii, float by, ControlStateFlags flags) {
  const std::optional<Face> face = button_face(context.palette, flags);
  if (!face.has_value()) {
    return;
  }
  const float more = shows_focus(flags) ? std::max(0.0F, focus_inset - by) : 0;
  draw_face(context.canvas,
            {.rect = rect.inset_by_copy(more, more),
             .radii = inner_radii(radii, by + more)},
            *face);
}

// The arrow of a drop-down whose surface, inside its border, is \a rect.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const float x = rect.x1 + line_width - scaled(drop_down_inset, context.text);
  const float half = scaled(2 * arrow_half, context.text) / 2;
  if (x - half < rect.x0) {
    return;
  }
  draw_arrow(context.canvas, {x - half, rect.y0, x + half, rect.y1},
             ArrowDirection::down, button_text(context.palette, flags), half);
}

// The ring of the focus in \a room around \a control.
void draw_ring_around(DrawContext& context, const gfx::Rect& control,
                      float room, float radius) {
  draw_focused(context.canvas, context.palette,
               {.rect = control.inset_by_copy(-room, -room),
                .radii = gfx::Radii::uniform(radius)},
               accent_of(context.palette), std::nullopt);
}

// The square of a check box or radio button in the middle of \a rect.
gfx::Rect mark_square(const gfx::Rect& rect) {
  return square_in(rect, std::max(rect.width(), rect.height()));
}

// A check box that is on: the check mark reaches out of the box, where it has
// the box's color.
void draw_checked_box(DrawContext& context, const gfx::Rect& square, float unit,
                      bool disabled) {
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color accent = accent_of(palette);
  const gfx::Color fill = disabled ? faded(palette, accent) : accent;
  const gfx::Color sign = disabled
                              ? faded_text(palette)
                              : over(text_on(accent).with_alpha(check_opacity),
                                     palette.get(ColorRole::panel_background));
  const gfx::RRect box{.rect = square,
                       .radii = gfx::Radii::uniform(checked_radius * unit)};
  canvas.fill_rrect(box, {.color = fill});
  draw_check(canvas, square, fill);
  canvas.save();
  canvas.clip_rrect(box);
  draw_check(canvas, square, sign);
  canvas.restore();
}

// A check box that is off or in between.
void draw_empty_box(DrawContext& context, const gfx::Rect& square, float unit,
                    bool partially, bool disabled) {
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const auto draw_inside = [&](float by, const Shade& shade) {
    const gfx::Rect rect = square.inset_by_copy(by, by);
    if (has_area(rect)) {
      canvas.fill_rrect({.rect = rect,
                         .radii = gfx::Radii::uniform(
                             std::max(0.0F, (check_radius * unit) - by))},
                        {.color = shade.for_palette(palette)});
    }
  };
  draw_inside(0, disabled ? mark_outer_disabled : mark_outer);
  draw_inside(line_width, disabled ? mark_inner_disabled : mark_inner);
  draw_inside(check_line, mark_fill);
  if (partially) {
    const gfx::Rect bar =
        band_of(square_in(square, bar_size.w * unit), bar_size.h * unit,
                layout::Orientation::horizontal);
    canvas.fill_rect(
        bar,
        {.color = (disabled ? bar_disabled : bar_fill).for_palette(palette)});
  }
}

// The dashes of a slider's groove.
void draw_groove(DrawContext& context, const gfx::Rect& rect,
                 const gfx::Color& color, layout::Orientation orientation) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const float from = horizontal ? rect.x0 : rect.y0;
  const float to = horizontal ? rect.x1 : rect.y1;
  if (to - from > longest_dashed) {
    canvas.fill_rect(rect, {.color = color});
    return;
  }
  const int count = static_cast<int>(std::ceil((to - from) / groove_period));
  for (int i = 0; i < count; i++) {
    const float start = from + (static_cast<float>(i) * groove_period);
    const float end = std::min(start + groove_dash, to);
    const gfx::Rect dash = horizontal ? gfx::Rect{start, rect.y0, end, rect.y1}
                                      : gfx::Rect{rect.x0, start, rect.x1, end};
    if (has_area(dash)) {
      canvas.fill_rect(dash, {.color = color});
    }
  }
}

// The surface of a text field in a state.
gfx::Color field_color(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return field_disabled.for_palette(palette);
  }
  if (flags.has(ControlState::invalid)) {
    return field_invalid.for_palette(palette);
  }
  return palette.get(ColorRole::control_background);
}

}  // namespace

DeepinControlLook::DeepinControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo DeepinControlLook::info() const {
  // The theme shows the font of the desktop's settings.
  return {.id = deepin_look_id,
          .display_name = "Deepin",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> DeepinControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<DeepinWindowDecorator>(text);
}

std::optional<Palette> DeepinControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return deepin_palette(dark, accent);
}

// --- Labels ---

layout::Alignment DeepinControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float DeepinControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float DeepinControlLook::default_item_spacing(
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
    if (is_selected_tab(given) || is_colored_button(given, text_color)) {
      color = button_text(palette, given);
    } else if (given.has(ControlState::disabled)) {
      color = disabled_text.for_palette(palette);
    } else if (text_color != nullptr) {
      color = *text_color;
    }
  }

  // A tab view marks the label of its selected tab; controls have is_control.
  static bool is_selected_tab(ControlStateFlags flags) {
    return flags.has(ControlState::activated) &&
           !flags.has(ControlState::is_control);
  }

  // Check boxes give no color for their labels, buttons do.
  static bool is_colored_button(ControlStateFlags flags,
                                const gfx::Color* text_color) {
    return flags.has(ControlState::default_button) ||
           (text_color != nullptr &&
            (is_on(flags) || flags.has(ControlState::clicked)));
  }

  [[nodiscard]] const gfx::Color* text_color() const {
    return color.has_value() ? &*color : nullptr;
  }

  ControlStateFlags flags;
  std::optional<gfx::Color> color;
};

}  // namespace

void DeepinControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void DeepinControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const layout::Alignment& alignment,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void DeepinControlLook::draw_label(DrawContext& context, std::string_view label,
                                   const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Point& where,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void DeepinControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::ImageHandle icon, gfx::Rect rect,
                                   const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const layout::Alignment& alignment,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.text_color());
}

// --- Sizes ---

Insets DeepinControlLook::frame_insets(const text::TextSystem& text,
                                       FrameType frame_type,
                                       ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
    case FrameType::menu_field:
    case FrameType::scroll_view:
      return even(line_width);
    case FrameType::text_control:
      return even(focus_inset);
    case FrameType::group:
      return even(corner_radius);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets DeepinControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> DeepinControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs and the line of the page below them
  constexpr float tab_bar_height = 36;
  switch (kind) {
    case ControlKind::button:
    case ControlKind::menu_field:
      return scaled(button_size, text);
    case ControlKind::text_control:
      // the line never lies on the ring of the focus
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * focus_inset));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets DeepinControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(focus_inset, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets DeepinControlLook::mark_focus_insets(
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

text::FontRole DeepinControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<gfx::Color> DeepinControlLook::group_background(
    const Palette& palette) const {
  // widgets::GroupBox puts the label above the surface, close to the theme's
  return group_fill.for_palette(palette);
}

std::optional<Insets> DeepinControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  // inside the ring of the field's focus
  return Insets{.left = 0,
                .top = focus_inset,
                .right = focus_inset,
                .bottom = focus_inset};
}

std::optional<gfx::Size> DeepinControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const float along = scaled(slider_thumb.w, text);
  const float across = scaled(slider_thumb.h, text);
  return orientation == layout::Orientation::horizontal
             ? gfx::Size{along, std::min(across, slider_most_height)}
             : gfx::Size{across, along};
}

gfx::Size DeepinControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text) + (2 * switch_room),
          scaled(switch_area.h, text) + (2 * switch_room)};
}

// --- Buttons and drop-downs ---

void DeepinControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void DeepinControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), line_width, flags);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void DeepinControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), line_width, flags);
  if (has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void DeepinControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // widgets::MenuField leaves a pixel between the frame and its bar, which
  // draws the background: the frame's surface lies below both
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void DeepinControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  draw_surface(context, rect, button_radii(radii, ngui::look::all_borders),
               2 * line_width, flags);
  if (popup_indicator) {
    draw_drop_down(context, rect, flags);
  }
}

void DeepinControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_surface(context, rect, button_radii(std::nullopt, borders), line_width,
               flags);
}

// --- Check boxes and radio buttons ---

void DeepinControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  const float unit = rect.width() / mark_size;
  const bool disabled = flags.has(ControlState::disabled);
  const bool partially = flags.has(ControlState::partially_activated);
  // the theme shows neither the mouse over it nor its button
  if (flags.has(ControlState::activated) && !partially) {
    draw_checked_box(context, rect, unit, disabled);
  } else {
    draw_empty_box(context, rect, unit, partially, disabled);
  }
  if (shows_focus(flags)) {
    draw_ring_around(context, rect, mark_room, mark_ring_radius);
  }
}

void DeepinControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const float unit = rect.width() / mark_size;
  const bool disabled = flags.has(ControlState::disabled);
  if (is_on(flags)) {
    const gfx::Color accent = accent_of(palette);
    gfx::Color fill = accent;
    if (disabled) {
      fill = faded(palette, accent);
    } else if (flags.has(ControlState::clicked)) {
      fill = radio_pressed.of(accent, palette);
    } else if (flags.has(ControlState::hover)) {
      fill = radio_hover.of(accent, palette);
    }
    canvas.fill_ellipse(rect, {.color = fill});
    canvas.fill_ellipse(square_in(rect, radio_dot * unit),
                        {.color = radio_dot_fill.for_palette(palette)});
  } else {
    const gfx::Rect outer =
        rect.inset_by_copy(radio_line_inset * unit, radio_line_inset * unit);
    const gfx::Rect inner = outer.inset_by_copy(unit, unit);
    canvas.fill_ellipse(outer,
                        {.color = (disabled ? radio_line_disabled : radio_line)
                                      .for_palette(palette)});
    canvas.fill_ellipse(inner, {.color = mark_fill.for_palette(palette)});
  }
  if (shows_focus(flags)) {
    draw_ring_around(context, rect, mark_room, (rect.width() / 2) + mark_room);
  }
}

// --- Text fields ---

std::optional<gfx::Color> DeepinControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return field_color(palette, flags);
}

void DeepinControlLook::draw_text_control_border(DrawContext& context,
                                                 gfx::Rect& rect,
                                                 const gfx::Color& /*base*/,
                                                 ControlStateFlags flags,
                                                 BorderFlags borders) const {
  const Palette& palette = context.palette;
  const gfx::RRect shape{.rect = rect,
                         .radii = radii_of(corner_radius, borders)};
  const Face face = plain_face(field_color(palette, flags));
  // without a border, but for the focus
  if (shows_focus(flags)) {
    draw_focused(context.canvas, palette, shape,
                 field_ring.of(accent_of(palette), palette), face);
  } else {
    draw_face(context.canvas, shape, face);
  }
  rect = inset_sides(rect, focus_inset, borders);
}

void DeepinControlLook::draw_spinner_button(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags,
                                            BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // a flat button on the field's surface; the focus is the field's. NewGUI's
  // spinner says activated for a button the mouse holds.
  const bool pressed = flags.has(ControlState::clicked) || is_on(flags);
  if (!flags.has(ControlState::disabled) &&
      (pressed || flags.has(ControlState::hover))) {
    draw_face(context.canvas,
              {.rect = rect,
               .radii = gfx::Radii::uniform(corner_radius - focus_inset)},
              pressed ? pressed_face(context.palette)
                      : hover_face.for_palette(context.palette));
  }
  rect = square_in(rect, std::min({scaled(spinner_sign, context.text),
                                   rect.width(), rect.height()}));
}

std::optional<gfx::Color> DeepinControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the theme keeps the selection's color without the focus
  return accent_of(palette);
}

// --- Sliders ---

gfx::Color DeepinControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return groove.for_palette(palette);
}

void DeepinControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_groove, orientation);
  if (!has_area(bar)) {
    return;
  }
  // the theme does not fill it; widgets::Slider gives another color for the
  // part before the thumb only when the application asked for one
  const bool disabled = flags.has(ControlState::disabled);
  const gfx::Color rest = disabled
                              ? groove_disabled.for_palette(context.palette)
                              : right_fill_color;
  draw_groove(context, bar, rest, orientation);
  if (disabled || left_fill_color == right_fill_color) {
    return;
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
  gfx::Canvas& canvas = context.canvas;
  canvas.save();
  canvas.clip_rect(before);
  draw_groove(context, bar, left_fill_color, orientation);
  canvas.restore();
}

void DeepinControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& /*base*/,
                                        gfx::Color fill_color,
                                        ControlStateFlags flags,
                                        layout::Orientation orientation) const {
  draw_groove(context, band_of(rect, slider_groove, orientation),
              flags.has(ControlState::disabled)
                  ? groove_disabled.for_palette(context.palette)
                  : fill_color,
              orientation);
}

void DeepinControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  if (!has_area(rect)) {
    return;
  }
  // the theme shows neither the mouse over it nor its button
  const Palette& palette = context.palette;
  const gfx::Color accent = accent_of(palette);
  const gfx::RRect shape{.rect = rect,
                         .radii = gfx::Radii::uniform(corner_radius)};
  if (shows_focus(flags)) {
    draw_focused(context.canvas, palette, shape, accent, plain_face(accent));
  } else {
    draw_face(
        context.canvas, shape,
        plain_face(flags.has(ControlState::disabled) ? faded(palette, accent)
                                                     : accent));
  }
}

void DeepinControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void DeepinControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void DeepinControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = groove.for_palette(context.palette);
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

void DeepinControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags) const {
  // the rectangle keeps the room of the focus
  const gfx::Rect track = rect.inset_by_copy(switch_room, switch_room);
  if (!has_area(rect) || !has_area(track)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const gfx::Radii radii = gfx::Radii::uniform(corner_radius);
  canvas.fill_rrect({.rect = track, .radii = radii},
                    {.color = groove_fill.for_palette(palette)});

  // the thumb is half of the track
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Rect thumb = track;
  gfx::Color color{};
  if (on) {
    thumb.x0 = (track.x0 + track.x1) / 2;
    color = accent_of(palette);
    color = disabled ? faded(palette, color) : color;
  } else {
    thumb.x1 = (track.x0 + track.x1) / 2;
    color = (disabled ? switch_off_disabled : switch_off).for_palette(palette);
  }
  canvas.fill_rrect({.rect = thumb, .radii = radii}, {.color = color});
  if (shows_focus(flags)) {
    draw_ring_around(context, track, switch_room, switch_ring_radius);
  }
}

// --- Arrows ---

void DeepinControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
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
             scaled(2 * arrow_half, context.text) / 2);
}

}  // namespace deepinlook::details

namespace deepinlook {

std::shared_ptr<const ngui::look::ControlLook> create_deepin_look() {
  return std::make_shared<const details::DeepinControlLook>();
}

std::expected<void, ngui::Error> register_deepin_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(deepin_look_id), create_deepin_look);
}

}  // namespace deepinlook
