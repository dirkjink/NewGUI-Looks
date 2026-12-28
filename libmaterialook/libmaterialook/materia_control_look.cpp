// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmaterialook/private/materia_control_look.hpp>

#include <libmaterialook/materia_look.hpp>
#include <libmaterialook/private/materia_colors.hpp>
#include <libmaterialook/private/materia_drawing.hpp>
#include <libmaterialook/private/materia_window_decorator.hpp>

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

// The controls of the look Materia: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/materia-look.md.

namespace materialook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 36;
constexpr float button_side_inset = 16;
constexpr float flat_side_inset = 8;
// The room around a button for its shadow, which NewGUI cuts off where the
// button's view ends; the theme's reaches further under the mouse
constexpr float edge_room = 3;
constexpr Shadow rest_shadow{
    .drop = 1.5F, .blur = 3, .spread = -0.5F, .opacity = 0.4F};
constexpr Shadow lifted_shadow{
    .drop = 1.5F, .blur = 3, .spread = 0, .opacity = 0.5F};
// the veil over a white one under the mouse, over one in the accent with the
// focus, the accent of one that is on, and the gray of that while disabled
constexpr float plain_hover_opacity = 0.04F;
constexpr float strong_focus_opacity = 0.12F;
constexpr float on_opacity = 0.16F;
constexpr float disabled_on_opacity = 0.19F;

// The arrow of a drop-down: its middle from the button's right edge, and the
// room for it
constexpr float drop_down_inset = 18;
constexpr float drop_down_room = 30;
// a spinner's sign and the round veil below it
constexpr float spinner_sign = 16;
constexpr float spinner_halo = 32;

// --- Check boxes and radio buttons ---
// between the box and the end of the round veil around it
constexpr float mark_room = 4;

// --- Sliders ---
constexpr float slider_thumb = 12;
constexpr float slider_halo = 32;
constexpr float slider_groove = 2;
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{36, 20};
constexpr float switch_track = 12;
constexpr float switch_room = 6;  // around the thumb, for the veil
constexpr Shade switch_thumb{.light = hex(0xFFFFFF), .dark = hex(0xA0A0A0)};
constexpr float track_opacity = 0.5F;    // of the accent
constexpr float disabled_switch = 0.5F;  // what is left of its colors
constexpr Shadow thumb_shadow{
    .drop = 1.5F, .blur = 3, .spread = -0.5F, .opacity = 0.4F};

// --- Text fields ---
constexpr float field_size = 36;
constexpr float field_opacity = 0.04F;
constexpr float focused_field_opacity = 0.112F;
constexpr float field_focus_line = 2;
constexpr float text_side_inset = 8;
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

// \a opacity of \a color on the opaque \a under.
gfx::Color veiled(const gfx::Color& color, float opacity,
                  const gfx::Color& under) {
  return over(color.with_alpha(opacity), under);
}

// Whether a button has a shadow.
bool is_raised(ControlStateFlags flags) {
  return !flags.has(ControlState::flat) && !flags.has(ControlState::disabled);
}

// The surface of a button; std::nullopt for a flat one at rest.
std::optional<gfx::Color> button_fill(const Palette& palette,
                                      ControlStateFlags flags) {
  const bool disabled = flags.has(ControlState::disabled);
  const bool flat = flags.has(ControlState::flat);
  if (is_on(flags)) {
    if (disabled) {
      return gray(palette, disabled_on_opacity);
    }
    const gfx::Color accent = accent_of(palette);
    const gfx::Color under = palette.get(flat ? ColorRole::panel_background
                                              : ColorRole::control_background);
    return veiled(accent, veil_opacity(flags, hover_opacity),
                  veiled(accent, on_opacity, under));
  }
  if (flat) {
    const float opacity = veil_opacity(flags, hover_opacity);
    return opacity > 0 ? std::optional(gray(palette, opacity)) : std::nullopt;
  }
  if (disabled) {
    return gray(palette, hover_opacity);
  }
  const bool focused = flags.has(ControlState::focused);
  if (flags.has(ControlState::default_button)) {
    const gfx::Color accent = accent_of(palette);
    return veiled(
        text_on(accent),
        veil_opacity(flags, focused ? strong_focus_opacity : hover_opacity),
        accent);
  }
  return over(ink(palette, veil_opacity(flags, focused ? hover_opacity
                                                       : plain_hover_opacity)),
              palette.get(ColorRole::control_background));
}

// The color of a button's label.
gfx::Color label_color(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return gray(palette, disabled_opacity);
  }
  if (is_on(flags)) {
    const gfx::Color accent = accent_of(palette);
    return legible_on(accent, button_fill(palette, flags).value_or(accent));
  }
  if (flags.has(ControlState::flat)) {
    return gray(palette, hint_opacity);
  }
  if (flags.has(ControlState::default_button)) {
    return text_on(accent_of(palette));
  }
  return palette.get(ColorRole::control_text);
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

// The surface of a button in \a rect, with a line towards the one it joins.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  const gfx::Radii& radii, ControlStateFlags flags,
                  BorderFlags borders) {
  const std::optional<gfx::Color> fill = button_fill(context.palette, flags);
  if (!has_area(rect) || !fill.has_value()) {
    return;
  }
  context.canvas.fill_rrect({.rect = rect, .radii = radii}, {.color = *fill});
  if (!borders.has(Border::left)) {
    gfx::Rect joined = rect;
    draw_lines(context.canvas, joined, ink(context.palette, divider_opacity),
               Border::left);
  }
}

// A button in \a rect, which on return is its surface: the room around it has
// the shadow.
void draw_frame(DrawContext& context, gfx::Rect& rect, const gfx::Radii& radii,
                ControlStateFlags flags, BorderFlags borders) {
  const gfx::Rect room = rect;
  rect = inset_sides(rect, edge_room, borders);
  if (!has_area(rect)) {
    return;
  }
  if (is_raised(flags)) {
    context.canvas.save();
    context.canvas.clip_rect(room);
    draw_shadow(
        context.canvas, {.rect = rect, .radii = radii},
        veil_opacity(flags, hover_opacity) > 0 ? lifted_shadow : rest_shadow);
    context.canvas.restore();
  }
  draw_surface(context, rect, radii, flags, borders);
}

// The surface of a text field on \a ground.
gfx::Color field_color(const Palette& palette, ControlStateFlags flags,
                       const gfx::Color& ground) {
  const bool focused = shows_focus(flags);
  return over(ink(palette, focused ? focused_field_opacity : field_opacity),
              ground);
}

// The surface of a menu field, which has no accent when it has the focus.
gfx::Color menu_field_color(const Palette& palette, ControlStateFlags flags) {
  return gray(palette,
              std::max(field_opacity, veil_opacity(flags, hover_opacity)));
}

// A field in \a rect: round above, with \a line at its lower side.
void draw_field(DrawContext& context, const gfx::Rect& rect,
                const gfx::Color& fill, const gfx::Color& line, float thickness,
                BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Radii radii = radii_of(corner_radius, borders);
  radii.br = radii.bl = 0;
  context.canvas.fill_rrect({.rect = rect, .radii = radii}, {.color = fill});
  if (borders.has(Border::bottom)) {
    context.canvas.fill_rect(
        {rect.x0, std::max(rect.y0, rect.y1 - thickness), rect.x1, rect.y1},
        {.color = line});
  }
}

// The line below a field without the focus.
gfx::Color field_line(const Palette& palette, ControlStateFlags flags,
                      const gfx::Color& fill) {
  return over(
      ink(palette, flags.has(ControlState::disabled) ? divider_opacity
                                                     : inactive_opacity),
      fill);
}

// The arrow of a drop-down whose surface ends at \a right.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect, float right,
                    const gfx::Color& color) {
  const float x = right - scaled(drop_down_inset, context.text);
  const float half = scaled(2 * arrow_half, context.text) / 2;
  if (x - half < rect.x0) {
    return;
  }
  draw_arrow(context.canvas, {x - half, rect.y0, x + half, rect.y1},
             ArrowDirection::down, color, half);
}

// The color of an arrow on a control.
gfx::Color arrow_color(const Palette& palette, ControlStateFlags flags) {
  return gray(palette, flags.has(ControlState::disabled) ? inactive_opacity
                                                         : hint_opacity);
}

// A check box or radio button in the middle of \a rect, with \a on as its
// sign when it is on; gives the square of its box.
gfx::Rect draw_mark(DrawContext& context, const gfx::Rect& rect, Sign on,
                    ControlStateFlags flags) {
  const gfx::Rect square =
      square_in(rect, std::max(rect.width(), rect.height()));
  std::optional<Sign> sign;
  if (is_on(flags)) {
    sign = flags.has(ControlState::partially_activated) ? Sign::bar : on;
  }
  const Palette& palette = context.palette;
  // \a rect has the room of mark_focus_insets() around it
  if (has_area(square)) {
    draw_halo(context.canvas, palette,
              square.inset_by_copy(-mark_room, -mark_room), flags,
              sign.has_value());
  }
  draw_mark_box(context.canvas, palette, square,
                palette.get(ColorRole::panel_background),
                {.is_round = on == Sign::dot,
                 .sign = sign,
                 .is_disabled = flags.has(ControlState::disabled)});
  return square;
}

}  // namespace

MateriaControlLook::MateriaControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo MateriaControlLook::info() const {
  // The theme shows the font of the desktop's settings.
  return {.id = materia_look_id,
          .display_name = "Materia",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> MateriaControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<MateriaWindowDecorator>(text);
}

std::optional<Palette> MateriaControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return materia_palette(dark, accent);
}

// --- Labels ---

layout::Alignment MateriaControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float MateriaControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float MateriaControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in Materia's gray instead of the
// base's own, on a button in the color that belongs to its state.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given & ~ControlStateFlags(ControlState::disabled)) {
    if (is_button(given, text_color)) {
      color = label_color(palette, given);
    } else if (given.has(ControlState::disabled)) {
      color = gray(palette, disabled_opacity);
    } else if (text_color != nullptr) {
      color = *text_color;
    }
  }

  // Check boxes give no color for their labels, buttons do; the label of a
  // selected tab is no control's.
  static bool is_button(ControlStateFlags flags, const gfx::Color* text_color) {
    return flags.has(ControlState::default_button) ||
           (text_color != nullptr && flags.has(ControlState::is_control) &&
            (is_on(flags) || flags.has(ControlState::flat)));
  }

  [[nodiscard]] const gfx::Color* text_color() const {
    return color.has_value() ? &*color : nullptr;
  }

  ControlStateFlags flags;
  std::optional<gfx::Color> color;
};

}  // namespace

void MateriaControlLook::draw_label(DrawContext& context,
                                    std::string_view label, gfx::Rect rect,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void MateriaControlLook::draw_label(DrawContext& context,
                                    std::string_view label, gfx::Rect rect,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const layout::Alignment& alignment,
                                    const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void MateriaControlLook::draw_label(DrawContext& context,
                                    std::string_view label,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const gfx::Point& where,
                                    const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void MateriaControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.text_color());
}

// --- Sizes ---

Insets MateriaControlLook::frame_insets(const text::TextSystem& text,
                                        FrameType frame_type,
                                        ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
      return even(edge_room);
    case FrameType::menu_field:
    case FrameType::text_control:
    case FrameType::scroll_view:
    case FrameType::group:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets MateriaControlLook::background_insets(const text::TextSystem& text,
                                             BackgroundType background_type,
                                             ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(
        flags.has(ControlState::flat) ? flat_side_inset : button_side_inset,
        text);
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.right = scaled(drop_down_room, text);
  }
  return insets;
}

std::optional<float> MateriaControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs and the border of the page below them
  constexpr float tab_bar_height = 37;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text) + (2 * edge_room);
    case ControlKind::menu_field:
      return scaled(field_size, text);
    case ControlKind::text_control:
      // the line of text never lies on the one below the field
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * field_focus_line));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets MateriaControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room = std::max(
      field_focus_line, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets MateriaControlLook::mark_focus_insets(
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

text::FontRole MateriaControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> MateriaControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{.left = 0, .top = 0, .right = 0, .bottom = field_focus_line};
}

std::optional<gfx::Size> MateriaControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation /*orientation*/) const {
  // with the room for the round veil
  const float side = scaled(slider_halo, text);
  return gfx::Size{side, side};
}

gfx::Size MateriaControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text) + (2 * switch_room),
          scaled(switch_area.h, text) + (2 * switch_room)};
}

// --- Buttons and drop-downs ---

void MateriaControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void MateriaControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), flags, borders);
  // the label's room
  Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  // a small one keeps half its width for its icon
  const float widest = std::max(0.0F, rect.width() / 4);
  insets.left = std::min(insets.left, widest);
  insets.right = std::min(insets.right, widest);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void MateriaControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), flags, borders);
  if (has_area(rect)) {
    draw_drop_down(context, rect, rect.x1, label_color(context.palette, flags));
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void MateriaControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // like a text field; widgets::MenuField leaves a pixel between the frame and
  // its bar, which draws the background: the frame's surface lies below both
  const gfx::Color fill = menu_field_color(context.palette, flags);
  draw_field(context, rect, fill, field_line(context.palette, flags, fill),
             line_width, borders);
  rect = inset_sides(rect, line_width, borders);
}

void MateriaControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const float corner = corner_radius - (2 * line_width);
  context.canvas.fill_rrect(
      {.rect = rect, .radii = {.tl = corner, .tr = corner, .br = 0, .bl = 0}},
      {.color = menu_field_color(context.palette, flags)});
  if (popup_indicator) {
    draw_drop_down(context, rect, rect.x1 + (2 * line_width),
                   arrow_color(context.palette, flags));
  }
}

void MateriaControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = menu_field_color(context.palette, flags)});
  }
}

// --- Check boxes and radio buttons ---

void MateriaControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  rect = draw_mark(context, rect, Sign::check, flags);
}

void MateriaControlLook::draw_radio_button(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags) const {
  rect = draw_mark(context, rect, Sign::dot, flags);
}

// --- Text fields ---

std::optional<gfx::Color> MateriaControlLook::text_control_background(
    const Palette& palette, const gfx::Color& panel,
    ControlStateFlags flags) const {
  return field_color(palette, flags, panel);
}

void MateriaControlLook::draw_text_control_border(DrawContext& context,
                                                  gfx::Rect& rect,
                                                  const gfx::Color& /*base*/,
                                                  ControlStateFlags flags,
                                                  BorderFlags borders) const {
  const Palette& palette = context.palette;
  const gfx::Color fill =
      field_color(palette, flags, palette.get(ColorRole::panel_background));
  gfx::Color line = field_line(palette, flags, fill);
  if (!flags.has(ControlState::disabled) && flags.has(ControlState::invalid)) {
    line = palette.get(ColorRole::failure);
  } else if (shows_focus(flags)) {
    line = accent_of(palette);
  }
  draw_field(context, rect, fill, line,
             shows_focus(flags) ? field_focus_line : line_width, borders);
  rect = inset_sides(rect, line_width, borders);
}

void MateriaControlLook::draw_spinner_button(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags flags,
                                             BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // only its sign on the field, with a round veil; the focus is the field's
  ControlStateFlags shown = flags & ~ControlStateFlags(ControlState::focused);
  if (is_on(flags)) {
    // NewGUI's spinner says activated for a button the mouse holds
    shown |= ControlState::clicked;
  }
  draw_halo(context.canvas, context.palette,
            square_in(rect, scaled(spinner_halo, context.text)), shown, false);
  rect = square_in(rect, scaled(spinner_sign, context.text));
}

std::optional<gfx::Color> MateriaControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the theme's accent below white text; NewGUI keeps the text's color, which
  // could not be read on it
  return accent_of(palette).with_alpha(selection_opacity);
}

// --- Sliders ---

gfx::Color MateriaControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return gray(palette, inactive_opacity);
}

void MateriaControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_groove, orientation);
  if (!has_area(bar)) {
    return;
  }
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  context.canvas.fill_rect(
      bar,
      {.color = disabled ? gray(palette, divider_opacity) : right_fill_color});
  // widgets::Slider gives another color for the part before the thumb only
  // when the application asked for one; the theme always fills it
  const gfx::Color done = left_fill_color == right_fill_color
                              ? accent_of(palette)
                              : left_fill_color;
  const float scale =
      std::isfinite(slider_scale) ? std::clamp(slider_scale, 0.0F, 1.0F) : 0;
  gfx::Rect before = bar;
  if (orientation == layout::Orientation::horizontal) {
    before.x1 = bar.x0 + (bar.width() * scale);
  } else {
    before.y0 = bar.y1 - (bar.height() * scale);
  }
  if (has_area(before)) {
    context.canvas.fill_rect(
        before, {.color = disabled ? gray(palette, inactive_opacity) : done});
  }
}

void MateriaControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_groove, orientation);
  if (has_area(bar)) {
    context.canvas.fill_rect(
        bar, {.color = flags.has(ControlState::disabled)
                           ? gray(context.palette, divider_opacity)
                           : fill_color});
  }
}

void MateriaControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  // the disk in the middle of its veil
  const gfx::Rect halo = square_in(rect, scaled(slider_halo, context.text));
  const gfx::Rect disk = square_in(rect, scaled(slider_thumb, context.text));
  if (!has_area(rect) || !has_area(disk)) {
    return;
  }
  const Palette& palette = context.palette;
  draw_halo(context.canvas, palette, halo, flags, true);
  context.canvas.fill_ellipse(disk,
                              {.color = flags.has(ControlState::disabled)
                                            ? gray(palette, inactive_opacity)
                                            : accent_of(palette)});
}

void MateriaControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void MateriaControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void MateriaControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = gray(context.palette, inactive_opacity);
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

void MateriaControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags) const {
  const gfx::Rect track = rect.inset_by_copy(switch_room, switch_room);
  if (!has_area(rect) || !has_area(track)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);

  const float unit = track.height() / switch_area.h;
  const gfx::Color accent = accent_of(palette);
  const float left = disabled ? disabled_switch : 1;
  canvas.fill_rrect(capsule_of(band_of(track, switch_track * unit,
                                       layout::Orientation::horizontal)),
                    {.color = on ? faded(palette, accent, track_opacity * left)
                                 : gray(palette, inactive_opacity * left)});

  const float side = std::min(track.width(), track.height());
  const float x = on ? track.x1 - side : track.x0;
  const gfx::Rect thumb{x, track.y0, x + side, track.y0 + side};
  draw_halo(canvas, palette, thumb.inset_by_copy(-switch_room, -switch_room),
            flags, on);
  draw_shadow(canvas, capsule_of(thumb), thumb_shadow);
  canvas.fill_ellipse(
      thumb,
      {.color = faded(palette, on ? accent : switch_thumb.for_palette(palette),
                      left)});
}

// --- Arrows ---

void MateriaControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ArrowDirection direction,
                                          ControlStateFlags flags,
                                          float /*tint*/) const {
  // the theme draws every arrow in the text's color, not in a tint of what
  // lies below it
  draw_arrow(context.canvas, rect, direction,
             arrow_color(context.palette, flags),
             scaled(2 * arrow_half, context.text) / 2);
}

}  // namespace materialook::details

namespace materialook {

std::shared_ptr<const ngui::look::ControlLook> create_materia_look() {
  return std::make_shared<const details::MateriaControlLook>();
}

std::expected<void, ngui::Error> register_materia_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(materia_look_id), create_materia_look);
}

}  // namespace materialook
