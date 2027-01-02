// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/private/jugendstil_control_look.hpp>

#include <libjugendstillook/jugendstil_look.hpp>
#include <libjugendstillook/private/jugendstil_colors.hpp>
#include <libjugendstillook/private/jugendstil_drawing.hpp>
#include <libjugendstillook/private/jugendstil_fonts.hpp>
#include <libjugendstillook/private/jugendstil_window_decorator.hpp>

#include <liblookcommon/colors.hpp>
#include <liblookcommon/drawing.hpp>
#include <liblookcommon/hash_marks.hpp>
#include <liblookcommon/themed_control_look.hpp>
#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>

namespace jugendstillook::details {

using lookcommon::has_area;
using lookcommon::is_hot;
using lookcommon::is_on;
using lookcommon::is_pressed;
using lookcommon::is_sunken;
using lookcommon::shows_focus;
using ngui::look::ControlState;

namespace {
constexpr float frame = 3;
constexpr float side_inset = 31;
constexpr float mark_side = 18;
constexpr float mark_room = 3;
constexpr float switch_room = 3;
constexpr float thumb_size = 22;
constexpr float radius = 12;

bool emphasized(ControlStateFlags flags) {
  return !flags.has(ControlState::disabled) &&
         (flags.has(ControlState::default_button) || is_sunken(flags));
}

// The text and check marks keep the same color as the pointer moves.
// With a mid-tone user accent a lighter hover could lose contrast.
gfx::Color accent_face(const Palette& palette, ControlStateFlags flags,
                       bool pressed) {
  const auto selected = palette.get(ColorRole::control_mark);
  if (!pressed && !is_hot(flags)) {
    return selected;
  }
  const auto label = palette.get(ColorRole::list_selected_item_text);
  const auto away = lookcommon::is_light(label) ? hex(0x000000) : hex(0xFFFFFF);
  if (pressed) {
    return mix(selected, away, 0.32F);
  }
  const auto lifted = mix(selected, label, 0.12F);
  return lookcommon::contrast(lifted, label) >= label_contrast
             ? lifted
             : mix(selected, away, 0.16F);
}

gfx::Color face_color(const Palette& palette, ControlStateFlags flags) {
  const auto paper = palette.get(ColorRole::panel_background);
  if (flags.has(ControlState::disabled)) {
    return mix(paper, palette.get(ColorRole::panel_text), 0.07F);
  }
  if (emphasized(flags)) {
    return accent_face(palette, flags, is_sunken(flags));
  }
  const auto ground = palette.get(ColorRole::control_background);
  return is_hot(flags) ? mix(ground, gold, 0.24F) : ground;
}

gfx::Radii corners(const std::optional<gfx::Radii>& radii, BorderFlags borders,
                   float fallback) {
  return lookcommon::joined_radii(radii.value_or(gfx::Radii::uniform(fallback)),
                                  borders);
}

// Focus doubles the outside edge and separates it from the face with a
// contrasting hairline. The label never moves when focus changes.
void draw_frame(DrawContext& context, gfx::Rect& rect, gfx::Radii radii,
                gfx::Color face, ControlStateFlags flags, BorderFlags borders) {
  const auto& palette = context.palette;
  const auto edge = edge_color(palette, flags);
  const bool disabled = flags.has(ControlState::disabled);
  const bool alert =
      shows_focus(flags) || (!disabled && flags.has(ControlState::invalid));
  const auto rule = emphasized(flags) || is_hot(flags) ? gold : metal(palette);
  auto trim = alert ? palette.get(ColorRole::document_background) : rule;
  if (shows_focus(flags) && flags.has(ControlState::invalid)) {
    trim = palette.get(ColorRole::keyboard_navigation);
  }
  inlay(context.canvas, {.rect = rect, .radii = radii}, edge,
        alert ? edge : face, disabled ? edge : trim, borders);
  rect = lookcommon::inset_sides(rect, frame, borders);
  if (has_area(rect)) {
    context.canvas.fill_rrect(
        {.rect = rect, .radii = lookcommon::inner_radii(radii, frame)},
        {.color = face});
  }
}

struct SprayColors {
  gfx::Color stem;
  gfx::Color foliage;
};

SprayColors button_colors(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    const auto dim = edge_color(palette, flags);
    return {.stem = dim, .foliage = dim};
  }
  if (!emphasized(flags)) {
    return {.stem = metal(palette), .foliage = leaf};
  }
  if (lookcommon::is_light(palette.get(ColorRole::list_selected_item_text))) {
    return {.stem = gold, .foliage = hex(0xC2CE80)};
  }
  return {.stem = pine, .foliage = hex(0x35734A)};
}

void button_ornament(DrawContext& context, const gfx::Rect& inside,
                     ControlStateFlags flags, bool popup, float space) {
  if (flags.has(ControlState::flat) || inside.height() < 16 || space < 13) {
    return;
  }
  const auto [stem, foliage] = button_colors(context.palette, flags);
  const bool disabled = flags.has(ControlState::disabled);
  const auto [x, y] = center(inside);
  const float r = std::min(space * 0.245F, inside.height() * 0.28F);
  if (flags.has(ControlState::default_button) && !disabled && !popup &&
      !shows_focus(flags)) {
    for (const float rim : {inside.y0 - 0.5F, inside.y1 + 0.5F}) {
      jewel(context.canvas, {x, rim}, 7.5F, stem,
            face_color(context.palette, flags));
    }
  }
  for (const bool right : {false, true}) {
    if (popup && right) {
      continue;
    }
    const float sign = right ? -1.0F : 1.0F;
    const gfx::Point point{(right ? inside.x1 : inside.x0) + (sign * (r + 3)),
                           y};
    const float reach = space - r - 6;
    button_spray(context.canvas,
                 {.origin = point,
                  .length = reach,
                  .height = inside.height() * 0.9F,
                  .reverse = right},
                 stem, foliage);
    if (disabled) {
      diamond(context.canvas, point, r * 0.52F, r * 0.74F,
              muted(context.palette));
    } else {
      context.canvas.fill_ellipse(disk(point, r + 1.4F), {.color = stem});
      context.canvas.fill_ellipse(disk(point, r + 0.7F), {.color = ivory});
      blossom(context.canvas, point, r);
    }
  }
}

void button_surface(DrawContext& context, gfx::Rect& rect, gfx::Radii radii,
                    ControlStateFlags flags, BorderFlags borders, Insets room,
                    bool popup) {
  if (!has_area(rect)) {
    return;
  }
  const bool compact = flags.has(ControlState::flat) ||
                       rect.width() < room.left + room.right + 16;
  if (compact) {
    room.left = 0;
    if (!popup) {
      room.right = 0;
    }
  }
  if (lookcommon::has_surface(flags)) {
    const gfx::RRect shape{.rect = rect,
                           .radii = lookcommon::inner_radii(radii, frame)};
    context.canvas.fill_rrect(shape,
                              {.color = face_color(context.palette, flags)});
    if (borders == ngui::look::all_borders) {
      button_ornament(context, rect, flags, popup, room.left);
    }
    if (popup) {
      auto end = lookcommon::strip_of(rect, Border::right, room.right);
      const auto color =
          emphasized(flags)
              ? context.palette.get(ColorRole::list_selected_item_text)
              : context.palette.get(ColorRole::control_text);
      lookcommon::draw_lines(context.canvas, end, metal(context.palette),
                             Border::left);
      arrow(context.canvas, end, ArrowDirection::down,
            flags.has(ControlState::disabled) ? muted(context.palette) : color);
    }
  }
  rect.x0 += borders.has(Border::left) ? room.left : 0;
  rect.x1 -= borders.has(Border::right) ? room.right : 0;
  rect.y0 += borders.has(Border::top) ? room.top : 0;
  rect.y1 -= borders.has(Border::bottom) ? room.bottom : 0;
}

void mark(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
          bool radio) {
  if (!has_area(rect)) {
    return;
  }
  rect = lookcommon::mark_square(rect);
  const auto& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  const auto edge = edge_color(palette, flags);
  const auto corners =
      gfx::Radii::uniform(radio ? rect.width() / 2 : rect.width() * 0.28F);
  if (shows_focus(flags)) {
    const float outside = mark_room - 1;
    context.canvas.stroke_rrect(
        {.rect = rect.inset_by_copy(-outside, -outside),
         .radii = gfx::Radii::uniform(corners.tl + outside)},
        {.color = edge, .stroke_width = 2});
  }
  auto face = is_hot(flags) ? face_color(palette, ControlState::hover)
                            : palette.get(ColorRole::document_background);
  if (is_pressed(flags)) {
    face =
        mix(palette.get(ColorRole::document_background), metal(palette), 0.53F);
  }
  const auto selected = disabled
                            ? muted(palette)
                            : accent_face(palette, flags, is_pressed(flags));
  const bool filled = is_on(flags) && !radio;
  inlay(context.canvas, {.rect = rect, .radii = corners},
        is_pressed(flags) ? metal(palette) : edge, disabled ? face : gold,
        filled ? selected : face);
  if (!is_on(flags)) {
    return;
  }
  const auto color = disabled ? palette.get(ColorRole::panel_background)
                              : palette.get(ColorRole::list_selected_item_text);
  if (flags.has(ControlState::partially_activated)) {
    const auto middle =
        lookcommon::box_in(rect, {rect.width() * 0.56F, rect.height() * 0.18F});
    context.canvas.fill_rrect(lookcommon::capsule_of(middle),
                              {.color = radio ? selected : color});
  } else if (radio) {
    if (disabled) {
      context.canvas.fill_ellipse(disk(center(rect), rect.width() * 0.25F),
                                  {.color = selected});
    } else {
      blossom(context.canvas, center(rect), rect.width() * 0.35F);
    }
  } else {
    check(context.canvas, rect, color);
  }
}
}  // namespace

JugendstilControlLook::JugendstilControlLook()
    : ThemedControlLook({.scaled = scaled,
                         .button_side_inset = side_inset,
                         .drop_down_room = 23,
                         .mark_size = mark_side,
                         .mark_room = mark_room,
                         .switch_size = {50, 25},
                         .switch_room = switch_room,
                         .slider_thumb = {thumb_size, thumb_size},
                         .list_text_inset = 8,
                         .scroll_bar_width = 17,
                         .title_height = 26}) {}

LookInfo JugendstilControlLook::info() const {
  return {.id = jugendstil_look_id,
          .display_name = "Jugendstil",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c2,
          .extended_caps = {},
          .fonts = {.plain = federo, .bold = federant, .fixed = {}}};
}

std::unique_ptr<WindowDecorator> JugendstilControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<JugendstilWindowDecorator>(text);
}

std::optional<Palette> JugendstilControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return jugendstil_palette(dark, accent);
}

LabelStyle JugendstilControlLook::label_style(
    const Palette& palette, const gfx::Color& /*base*/, ControlStateFlags flags,
    const std::optional<gfx::Color>& text_color, bool /*has_icon*/) const {
  const bool disabled = flags.has(ControlState::disabled);
  // Only a selected tab sets activated without is_control. Even when
  // disabled its label sits on the selection, not on the panel.
  if (!flags.has(ControlState::is_control) &&
      flags.has(ControlState::activated)) {
    const auto text = palette.get(ColorRole::list_selected_item_text);
    return {.color = disabled
                         ? mix(text,
                               palette.get(ColorRole::list_selected_background),
                               0.18F)
                         : text};
  }
  if (disabled) {
    return {.color = muted(palette)};
  }
  // Buttons pass the control text color explicitly. Labels beside
  // checks and radio buttons pass no color and stay on the panel.
  if (flags.has(ControlState::default_button) ||
      (text_color && flags.has(ControlState::is_control) &&
       emphasized(flags))) {
    return {.color = palette.get(ColorRole::list_selected_item_text),
            .offset = is_sunken(flags) ? 1.0F : 0.0F};
  }
  return {.color = text_color};
}

Insets JugendstilControlLook::frame_insets(const text::TextSystem& /*text*/,
                                           FrameType type,
                                           ControlStateFlags /*flags*/) const {
  const float width =
      type == FrameType::group || type == FrameType::scroll_view ? 1 : frame;
  return {.left = width, .top = width, .right = width, .bottom = width};
}

std::optional<float> JugendstilControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  switch (kind) {
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_side, text);
    case ControlKind::button:
      return std::max(scaled(34, text),
                      lookcommon::line_height(text) + (2 * frame));
    case ControlKind::tab_bar:
    case ControlKind::menu_field:
      return std::max(scaled(31, text),
                      lookcommon::line_height(text) + (2 * frame));
    case ControlKind::text_control:
      return std::max(scaled(31, text),
                      lookcommon::text_view_height(text) + (2 * frame));
  }
  return std::nullopt;
}

Insets JugendstilControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(31);
  const float inset =
      std::floor((height - lookcommon::text_view_height(text)) / 2);
  const float side = std::max(frame, scaled(8, text));
  return {.left = side, .top = inset, .right = side, .bottom = inset};
}

std::optional<Insets> JugendstilControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{.left = 0, .top = frame, .right = frame, .bottom = frame};
}

void JugendstilControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  if (!lookcommon::has_surface(flags)) {
    rect = lookcommon::inset_sides(rect, frame, borders);
    return;
  }
  draw_frame(context, rect, corners(radii, borders, radius),
             face_color(context.palette, flags), flags, borders);
}

void JugendstilControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  button_surface(context, rect, corners(radii, borders, radius), flags, borders,
                 background_insets(context.text, BackgroundType::button, flags),
                 false);
}

void JugendstilControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  button_surface(context, rect, corners(radii, borders, radius), flags, borders,
                 background_insets(context.text,
                                   BackgroundType::button_with_pop_up, flags),
                 true);
}

void JugendstilControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, corners(radii, borders, 8),
             face_color(context.palette, flags), flags, borders);
}

void JugendstilControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const auto inner = lookcommon::inner_radii(
      corners(radii, ngui::look::all_borders, 8), frame);
  const gfx::RRect shape{.rect = rect, .radii = inner};
  context.canvas.fill_rrect(shape,
                            {.color = face_color(context.palette, flags)});
  if (popup_indicator) {
    // MenuFieldBar reserves 13 pixels plus label spacing for the arrow.
    const auto end = lookcommon::strip_of(rect, Border::right, 16);
    const auto color =
        flags.has(ControlState::disabled) ? muted(context.palette) : pine;
    context.canvas.fill_rrect(
        {.rect = end,
         .radii = {.tl = 0, .tr = inner.tr, .br = inner.br, .bl = 0}},
        {.color = color});
    arrow(context.canvas, end, ArrowDirection::down, ivory);
  }
}

void JugendstilControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  if (has_area(rect)) {
    context.canvas.fill_rrect(
        {.rect = rect, .radii = lookcommon::radii_of(5, borders)},
        {.color = face_color(context.palette, flags)});
  }
}

void JugendstilControlLook::draw_check_box(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags) const {
  mark(context, rect, flags, false);
}

void JugendstilControlLook::draw_radio_button(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags) const {
  mark(context, rect, flags, true);
}

std::optional<gfx::Color> JugendstilControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  const auto page = palette.get(ColorRole::document_background);
  if (flags.has(ControlState::disabled)) {
    return mix(palette.get(ColorRole::panel_background),
               palette.get(ColorRole::panel_text), 0.06F);
  }
  return flags.has(ControlState::invalid)
             ? mix(page, palette.get(ColorRole::failure), 0.09F)
             : page;
}

std::optional<gfx::Color> JugendstilControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  return mix(palette.get(ColorRole::document_background),
             palette.get(ColorRole::list_selected_background), 0.32F);
}

void JugendstilControlLook::draw_text_control_border(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, BorderFlags borders) const {
  const auto face =
      text_control_background(context.palette, base, flags).value_or(base);
  draw_frame(context, rect, lookcommon::radii_of(8, borders), face, flags,
             borders);
  // Keep the engraving in the upper and lower margins, away from typed
  // text. A keyboard or validation ring takes precedence.
  if (rect.width() >= 120 && rect.height() >= 18 &&
      borders == ngui::look::all_borders && !shows_focus(flags) &&
      !flags.has(ControlState::invalid) && !flags.has(ControlState::disabled)) {
    const auto trim = metal(context.palette);
    const float x = center(rect).x;
    jewel(context.canvas, {x, rect.y0 - 0.5F}, 5.5F, trim, face);
    jewel(context.canvas, {x, rect.y1 + 0.5F}, 5.5F, trim, face);
  }
}

void JugendstilControlLook::draw_spinner_button(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags borders) const {
  if (!has_area(rect)) {
    return;
  }
  const auto& palette = context.palette;
  const auto corners = lookcommon::radii_of(5, borders);
  const bool pressed = !flags.has(ControlState::disabled) && is_sunken(flags);
  const auto face = pressed ? mix(palette.get(ColorRole::control_background),
                                  metal(palette), 0.35F)
                            : face_color(palette, flags);
  context.canvas.fill_rrect({.rect = rect, .radii = corners}, {.color = face});
  lookcommon::draw_lines(context.canvas, rect, metal(palette), Border::left);
  rect = lookcommon::square_in(rect, scaled(14, context.text));
}

void JugendstilControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  const auto track = rect.inset_by_copy(switch_room, switch_room);
  if (!has_area(track)) {
    return;
  }
  const auto& palette = context.palette;
  const bool on = is_on(flags);
  const bool disabled = flags.has(ControlState::disabled);
  const auto edge = edge_color(palette, flags);
  if (shows_focus(flags)) {
    context.canvas.stroke_rrect(
        lookcommon::capsule_of(rect.inset_by_copy(1, 1)),
        {.color = edge, .stroke_width = 2});
  }
  const auto face = on && !disabled
                        ? accent_face(palette, flags, is_pressed(flags))
                        : mix(palette.get(ColorRole::panel_background),
                              muted(palette), 0.38F);
  inlay(context.canvas, lookcommon::capsule_of(track), edge,
        disabled ? edge : gold, face);
  const auto room = track.inset_by_copy(2, 2);
  if (!has_area(room)) {
    return;
  }
  const float r = std::min(room.width(), room.height()) / 2;
  // A held switch gives slightly towards its other position. It keeps
  // its mark until the pointer is released.
  const float give =
      is_pressed(flags) ? std::min(2.0F, (room.width() / 2) - r) : 0;
  const float x = on ? room.x1 - r - give : room.x0 + r + give;
  const float y = center(room).y;
  const auto rim = is_hot(flags) || is_pressed(flags) ? brass : edge;
  medallion(context.canvas, disk({x, y}, r), on && !disabled, rim);
  if (room.width() > r * 3.4F && !disabled) {
    const gfx::Point other{on ? room.x0 + r : room.x1 - r, y};
    if (on) {
      check(context.canvas, disk(other, r * 0.78F),
            palette.get(ColorRole::list_selected_item_text));
    } else {
      context.canvas.stroke_rrect(
          lookcommon::capsule_of(disk(other, r * 0.36F)),
          {.color = palette.get(ColorRole::panel_text), .stroke_width = 1.5F});
    }
  }
}

gfx::Color JugendstilControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return mix(palette.get(ColorRole::panel_background),
             palette.get(ColorRole::control_border), 0.2F);
}

void JugendstilControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left, gfx::Color right, float scale, ControlStateFlags flags,
    layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const auto track = lookcommon::groove_of(rect, orientation, 7);
  const auto shape = lookcommon::capsule_of(track);
  const auto edge = edge_color(context.palette, flags);
  const bool disabled = flags.has(ControlState::disabled);
  const auto fill =
      left == right ? context.palette.get(ColorRole::control_mark) : left;
  context.canvas.fill_rrect(shape, {.color = right});
  const auto before = lookcommon::filled_part(track, scale, orientation);
  if (has_area(before)) {
    context.canvas.save();
    context.canvas.clip_rect(before);
    context.canvas.fill_rrect(
        shape, {.color = disabled ? muted(context.palette) : fill});
    context.canvas.restore();
  }
  context.canvas.stroke_rrect(
      shape, {.color = disabled ? edge : metal(context.palette)});
}

void JugendstilControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    gfx::Color fill, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill, fill, 0, flags, orientation);
}

void JugendstilControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  if (!has_area(rect)) {
    return;
  }
  auto square = lookcommon::mark_square(rect);
  const auto edge = edge_color(context.palette, flags);
  if (shows_focus(flags)) {
    context.canvas.fill_ellipse(square, {.color = edge});
    square.inset_by(2, 2);
  } else if (!is_hot(flags) && !is_pressed(flags)) {
    square.inset_by(1, 1);
  }
  medallion(context.canvas, square, !flags.has(ControlState::disabled),
            is_pressed(flags) ? brass : edge);
}

void JugendstilControlLook::draw_slider_hash_marks(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    std::int32_t count, HashMarkLocation location, ControlStateFlags flags,
    layout::Orientation orientation) const {
  const lookcommon::HashMarks marks{.bar = rect,
                                    .count = count,
                                    .location = location,
                                    .orientation = orientation,
                                    .length = 4};
  lookcommon::draw_hash_marks(context.canvas,
                              lookcommon::hash_marks_at_edges(marks),
                              edge_color(context.palette, flags));
}

void JugendstilControlLook::draw_arrow_shape(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ArrowDirection direction, ControlStateFlags flags, float /*tint*/) const {
  const auto color = flags.has(ControlState::is_control)
                         ? context.palette.get(ColorRole::control_text)
                         : base;
  arrow(context.canvas, rect, direction,
        flags.has(ControlState::disabled) ? muted(context.palette) : color);
}

}  // namespace jugendstillook::details

namespace jugendstillook {

std::shared_ptr<const ngui::look::ControlLook> create_jugendstil_look() {
  return std::make_shared<const details::JugendstilControlLook>();
}

std::expected<void, ngui::Error> register_jugendstil_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(jugendstil_look_id), create_jugendstil_look);
}

}  // namespace jugendstillook
