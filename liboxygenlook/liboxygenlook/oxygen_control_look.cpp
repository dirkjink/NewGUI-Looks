// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboxygenlook/private/oxygen_control_look.hpp>

#include <liboxygenlook/oxygen_look.hpp>
#include <liboxygenlook/private/oxygen_colors.hpp>
#include <liboxygenlook/private/oxygen_drawing.hpp>
#include <liboxygenlook/private/oxygen_window_decorator.hpp>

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

// The controls of the look Oxygen: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/oxygen-look.md.

namespace oxygenlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 34;
constexpr float button_side_inset = 6;
constexpr float gradient_end = 0.8F;
constexpr SlabShade button_rest{
    .from = {.light = hex(0xF7F7F6), .dark = hex(0x554F4B)},
    .to = {.light = hex(0xE9E7E5), .dark = hex(0x423D3A)},
    .top = {.light = hex(0xFCFCFC), .dark = hex(0x5C5550)},
    .side = {.light = hex(0xFAF9F9), .dark = hex(0x59544F)},
    .bottom = {.light = hex(0xECEBEB), .dark = hex(0x524D48)},
    .end = gradient_end};
constexpr SlabShade button_disabled{
    .from = {.light = hex(0xF4F3F2), .dark = hex(0x534D49)},
    .to = {.light = hex(0xDFDCD9), .dark = hex(0x3F3B37)},
    .top = {.light = hex(0xFCFBFB), .dark = hex(0x5A534E)},
    .side = {.light = hex(0xF9F9F8), .dark = hex(0x57524D)},
    .bottom = {.light = hex(0xEBEAE9), .dark = hex(0x504B46)},
    .end = gradient_end};
constexpr SlabShade default_rest{
    .from = {.light = hex(0xFAF9F9), .dark = hex(0x5D5752)},
    .to = {.light = hex(0xF0EEED), .dark = hex(0x4A4541)},
    .top = {.light = hex(0xFCFCFC), .dark = hex(0x635C57)},
    .side = {.light = hex(0xFAFAFA), .dark = hex(0x615A55)},
    .bottom = {.light = hex(0xEDECEC), .dark = hex(0x59534F)},
    .end = gradient_end};
constexpr SlabShade default_disabled{
    .from = {.light = hex(0xF0EFED), .dark = hex(0x4C4743)},
    .to = {.light = hex(0xD7D3CF), .dark = hex(0x383431)},
    .top = {.light = hex(0xFAF9F9), .dark = hex(0x534D49)},
    .side = {.light = hex(0xF7F7F6), .dark = hex(0x514C48)},
    .bottom = {.light = hex(0xE8E7E6), .dark = hex(0x4B4641)},
    .end = gradient_end};

// A button that is pressed or on: from one color to another, sunk
struct Sunken {
  Shade from;
  Shade to;
};
constexpr Sunken pressed_face{
    .from = {.light = hex(0xF2F0EF), .dark = hex(0x4E4844)},
    .to = {.light = hex(0xEAE8E6), .dark = hex(0x433E3B)}};
constexpr Sunken on_face{
    .from = {.light = hex(0xEFEEEC), .dark = hex(0x4A4541)},
    .to = {.light = hex(0xE6E4E1), .dark = hex(0x403B38)}};
constexpr Sunken default_on_face{
    .from = {.light = hex(0xF4F3F2), .dark = hex(0x534E49)},
    .to = {.light = hex(0xEEECEA), .dark = hex(0x494440)}};
constexpr Sunken disabled_on_face{
    .from = {.light = hex(0xE7E5E2), .dark = hex(0x45403C)},
    .to = {.light = hex(0xDDDAD7), .dark = hex(0x3A3633)}};
constexpr Hole light_button_hole{.top = 0.39F,
                                 .below_top = 0.137F,
                                 .side = 0.235F,
                                 .beside_side = 0.035F,
                                 .bottom = 0.115F};
constexpr Hole dark_button_hole{.top = 0.54F,
                                .below_top = 0.13F,
                                .side = 0.45F,
                                .beside_side = 0.05F,
                                .bottom = 0.39F};
// A flat button keeps one pixel around what it shows
constexpr float flat_room = 1;

// The arrow of a drop-down: its middle from the button's right edge, and the
// room for it
constexpr float drop_down_inset = 12;
constexpr float drop_down_room = 18;
constexpr float spinner_sign = 14;

// --- Check boxes and radio buttons ---
constexpr float mark_body = 17;
constexpr float radio_body = 15;
constexpr SlabShade check_rest{
    .from = {.light = hex(0xF1EFEE), .dark = hex(0x4C4743)},
    .to = {.light = hex(0xE9E7E5), .dark = hex(0x433E3A)},
    .top = {.light = hex(0xFBFBFB), .dark = hex(0x5A534E)},
    .side = {.light = hex(0xFAF9F9), .dark = hex(0x58534E)},
    .bottom = {.light = hex(0xECEBEB), .dark = hex(0x514C47)}};
constexpr SlabShade check_disabled{
    .from = {.light = hex(0xECEAE8), .dark = hex(0x4A4541)},
    .to = {.light = hex(0xDEDBD8), .dark = hex(0x3F3B37)},
    .top = {.light = hex(0xFAF9F9), .dark = hex(0x58514C)},
    .side = {.light = hex(0xF9F9F8), .dark = hex(0x56514C)},
    .bottom = {.light = hex(0xEAE9E8), .dark = hex(0x4F4A45)}};
constexpr SlabShade radio_rest{
    .from = {.light = hex(0xDDDAD7), .dark = hex(0x443F3B)},
    .to = {.light = hex(0xD1CDC8), .dark = hex(0x393532)},
    .top = {.light = hex(0xF1F0EF), .dark = hex(0x554F4B)},
    .side = {.light = hex(0xEDECEA), .dark = hex(0x524D48)},
    .bottom = {.light = hex(0xDCDAD8), .dark = hex(0x484340)}};

// --- Sliders ---
constexpr float slider_thumb = 21;
constexpr float slider_groove = 5;
constexpr Shade slider_fill{.light = hex(0xB3ABA7), .dark = hex(0x211F1E)};
constexpr Hole slider_hole{.top = 0.23F,
                           .below_top = 0.12F,
                           .side = 0.09F,
                           .beside_side = 0.02F,
                           .bottom = 0.03F};
// what a disabled control's groove keeps of its color
constexpr float disabled_groove = 0.7F;
constexpr float tick_length = 4;
constexpr Shade tick_color{.light = hex(0xB3ABA7), .dark = hex(0x45423F)};

// --- Switches: a groove with a slider's thumb, since Qt has none ---
constexpr gfx::Size switch_area{42, 21};
constexpr float switch_groove = 13;

// --- Text fields ---
constexpr float field_size = 32;
// a pixel of the window and the edge of the hole
constexpr float field_inset = 2;
constexpr float field_room = 1;
constexpr Shade field_disabled{.light = hex(0xF3F3F3), .dark = hex(0x1D1C1C)};
constexpr float invalid_veil = 0.1F;
constexpr float text_side_inset = 7;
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

// The glow of a control: under the mouse, else with the focus.
std::optional<gfx::Color> glow_of(const Palette& palette,
                                  ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return std::nullopt;
  }
  if (flags.has(ControlState::hover)) {
    return hover_glow.of(accent_of(palette), palette);
  }
  if (flags.has(ControlState::focused)) {
    return focus_glow.of(accent_of(palette), palette);
  }
  return std::nullopt;
}

// The color of a button's label.
gfx::Color label_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? disabled_label.for_palette(palette)
             : palette.get(ColorRole::control_text);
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

const SlabShade& slab_of(ControlStateFlags flags) {
  const bool disabled = flags.has(ControlState::disabled);
  if (flags.has(ControlState::default_button)) {
    return disabled ? default_disabled : default_rest;
  }
  return disabled ? button_disabled : button_rest;
}

const Sunken& sunken_of(ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return disabled_on_face;
  }
  if (flags.has(ControlState::default_button)) {
    return default_on_face;
  }
  return is_on(flags) ? on_face : pressed_face;
}

bool is_sunken(ControlStateFlags flags) {
  return is_on(flags) || (flags.has(ControlState::clicked) &&
                          !flags.has(ControlState::disabled));
}

// A button without a surface at rest: what it shows else.
void draw_flat_button(DrawContext& context, const gfx::Rect& rect,
                      const gfx::Radii& radii, ControlStateFlags flags,
                      BorderFlags borders) {
  const gfx::RRect shape{.rect = inset_sides(rect, flat_room, borders),
                         .radii = radii};
  if (!has_area(shape.rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const std::optional<gfx::Color> glow = glow_of(context.palette, flags);
  if (is_on(flags)) {
    draw_groove(context, shape, groove_fill.for_palette(context.palette));
  }
  if (!glow.has_value()) {
    if (is_sunken(flags) && !is_on(flags)) {
      draw_hole(canvas, shape, frame_hole, borders);
    }
    return;
  }
  if (is_sunken(flags)) {
    draw_inner_glow(canvas, shape, *glow, borders);
    return;
  }
  // a line alone
  const gfx::RRect inner{.rect = inset_sides(shape.rect, line_width, borders),
                         .radii = inner_radii(radii, line_width)};
  if (has_area(inner.rect)) {
    canvas.fill_ring(shape, inner, {.color = *glow});
  }
}

// A button in \a rect, with its shadow or its glow.
void draw_button(DrawContext& context, const gfx::Rect& rect,
                 const gfx::Radii& radii, ControlStateFlags flags,
                 BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  if (flags.has(ControlState::flat)) {
    draw_flat_button(context, rect, radii, flags, borders);
    return;
  }
  const gfx::RRect body{.rect = inset_sides(rect, slab_room, borders),
                        .radii = radii};
  if (!has_area(body.rect)) {
    return;
  }
  const Palette& palette = context.palette;
  // where it joins another button, nothing of it lies on that
  canvas.save();
  canvas.clip_rect(rect);
  if (is_sunken(flags)) {
    const Sunken& face = sunken_of(flags);
    draw_groove(context, body, face.to.for_palette(palette), Hole{});
    draw_face(canvas, body,
              {.from = face.from.for_palette(palette),
               .to = face.to.for_palette(palette)});
    draw_hole(canvas, body,
              palette.is_dark() ? dark_button_hole : light_button_hole,
              borders);
  } else {
    draw_around(context, body, glow_of(palette, flags));
    draw_slab(canvas, body, slab_of(flags).for_palette(palette), borders);
  }
  canvas.restore();
}

// A button in \a rect, which on return is the area inside its line of light.
void draw_frame(DrawContext& context, gfx::Rect& rect, const gfx::Radii& radii,
                ControlStateFlags flags, BorderFlags borders) {
  draw_button(context, rect, radii, flags, borders);
  rect = inset_sides(rect, slab_inset, borders);
}

// The part \a rect of the button that draw_frame() drew in a rectangle larger
// by \a around, once more: NewGUI draws the two apart. What lies around the
// button stays as it is.
void draw_surface(DrawContext& context, const gfx::Rect& rect, float around,
                  const gfx::Radii& radii, ControlStateFlags flags,
                  BorderFlags borders) {
  if (!has_area(rect) || flags.has(ControlState::flat)) {
    return;
  }
  const gfx::Rect button = inset_sides(rect, -around, borders);
  const gfx::Rect inside = inset_sides(button, slab_inset, borders);
  if (!has_area(inside)) {
    return;
  }
  context.canvas.save();
  context.canvas.clip_rect(inside);
  draw_button(context, button, radii, flags, borders);
  context.canvas.restore();
}

// The color of an arrow on a control.
gfx::Color arrow_color(const Palette& palette, ControlStateFlags flags) {
  return label_color(palette, flags);
}

// The arrow of a drop-down that ends at \a right.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect, float right,
                    ControlStateFlags flags) {
  const float x = right - scaled(drop_down_inset, context.text);
  const float half = scaled(2 * arrow_half, context.text) / 2;
  if (x - half < rect.x0) {
    return;
  }
  draw_lit_arrow(context, {x - half, rect.y0, x + half, rect.y1},
                 ArrowDirection::down, arrow_color(context.palette, flags),
                 half);
}

// A check box or radio button in the middle of \a rect, with \a on as its sign
// when it is on; gives its square.
gfx::Rect draw_mark(DrawContext& context, const gfx::Rect& rect, Sign on,
                    ControlStateFlags flags) {
  const gfx::Rect square =
      square_in(rect, std::max(rect.width(), rect.height()));
  if (!has_area(square)) {
    return square;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const bool round = on == Sign::dot;
  const bool disabled = flags.has(ControlState::disabled);
  const float unit = square.width() / mark_size;
  const gfx::Rect area =
      square_in(square, (round ? radio_body : mark_body) * unit);
  const gfx::RRect body =
      round ? capsule_of(area)
            : gfx::RRect{.rect = area,
                         .radii = gfx::Radii::uniform(corner_radius * unit)};
  canvas.save();
  canvas.clip_rect(square);
  draw_around(context, body, glow_of(palette, flags));
  const SlabShade& box = disabled ? check_disabled : check_rest;
  draw_slab(canvas, body, (round ? radio_rest : box).for_palette(palette));
  if (is_on(flags)) {
    const Sign sign =
        flags.has(ControlState::partially_activated) ? Sign::dashes : on;
    draw_sign(canvas, square.offset_by_copy(0, line_width), sign,
              sign_light.for_palette(palette));
    draw_sign(canvas, square, sign,
              disabled ? disabled_label.for_palette(palette)
                       : palette.get(ColorRole::control_mark));
  }
  canvas.restore();
  return square;
}

// The groove of a slider, or a part of it.
void draw_slider_groove(DrawContext& context, const gfx::Rect& bar,
                        const gfx::Color& fill, bool disabled) {
  const gfx::Color under = context.palette.get(ColorRole::panel_background);
  draw_groove(context, capsule_of(bar),
              disabled ? over(fill.with_alpha(disabled_groove), under) : fill,
              slider_hole);
}

// The surface of a text field in a state.
gfx::Color field_color(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return field_disabled.for_palette(palette);
  }
  const gfx::Color fill = palette.get(ColorRole::document_background);
  if (flags.has(ControlState::invalid)) {
    return over(palette.get(ColorRole::failure).with_alpha(invalid_veil), fill);
  }
  return fill;
}

}  // namespace

OxygenControlLook::OxygenControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo OxygenControlLook::info() const {
  // The theme shows the font of the desktop's settings.
  return {.id = oxygen_look_id,
          .display_name = "Oxygen",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> OxygenControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<OxygenWindowDecorator>(text);
}

std::optional<Palette> OxygenControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return oxygen_palette(dark, accent);
}

// --- Labels ---

layout::Alignment OxygenControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float OxygenControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float OxygenControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in Oxygen's gray instead of the
// base's own.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given) {
    if (given.has(ControlState::disabled)) {
      color = label_color(palette, given);
      flags = given & ~ControlStateFlags(ControlState::disabled);
    } else if (text_color != nullptr) {
      color = *text_color;
    }
  }

  [[nodiscard]] const gfx::Color* text_color() const {
    return color.has_value() ? &*color : nullptr;
  }

  ControlStateFlags flags;
  std::optional<gfx::Color> color;
};

}  // namespace

void OxygenControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void OxygenControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const layout::Alignment& alignment,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void OxygenControlLook::draw_label(DrawContext& context, std::string_view label,
                                   const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Point& where,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void OxygenControlLook::draw_label(DrawContext& context, std::string_view label,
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

Insets OxygenControlLook::frame_insets(const text::TextSystem& text,
                                       FrameType frame_type,
                                       ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
    case FrameType::menu_field:
    case FrameType::group:
      return even(slab_inset);
    case FrameType::text_control:
      return even(field_inset);
    case FrameType::scroll_view:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets OxygenControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> OxygenControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the room above the tabs, the tabs and the line of light of the page below
  constexpr float tab_bar_height = 36;
  switch (kind) {
    case ControlKind::button:
    case ControlKind::menu_field:
      return scaled(button_size, text);
    case ControlKind::text_control:
      // the line never lies on the border
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * field_inset));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets OxygenControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(field_inset, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets OxygenControlLook::mark_focus_insets(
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

text::FontRole OxygenControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> OxygenControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{.left = 0,
                .top = field_inset,
                .right = field_inset,
                .bottom = field_inset};
}

std::optional<gfx::Size> OxygenControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation /*orientation*/) const {
  const float side = scaled(slider_thumb, text);
  return gfx::Size{side, side};
}

gfx::Size OxygenControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void OxygenControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void OxygenControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, slab_inset, button_radii(radii, borders), flags,
               borders);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void OxygenControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, slab_inset, button_radii(radii, borders), flags,
               borders);
  if (has_area(rect)) {
    draw_drop_down(context, rect, rect.x1 + slab_inset, flags);
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void OxygenControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void OxygenControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, begins this far inside the
  // frame: over the room for the shadow, which stays
  constexpr float bar_inset = 2;
  if (!has_area(rect)) {
    return;
  }
  draw_surface(context, rect, bar_inset,
               button_radii(radii, ngui::look::all_borders), flags,
               ngui::look::all_borders);
  if (popup_indicator) {
    draw_drop_down(context, rect, rect.x1 + bar_inset, flags);
  }
}

void OxygenControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_surface(context, rect, slab_inset, button_radii(std::nullopt, borders),
               flags, borders);
}

// --- Check boxes and radio buttons ---

void OxygenControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags) const {
  rect = draw_mark(context, rect, Sign::check, flags);
}

void OxygenControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags) const {
  rect = draw_mark(context, rect, Sign::dot, flags);
}

// --- Text fields ---

std::optional<gfx::Color> OxygenControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return field_color(palette, flags);
}

void OxygenControlLook::draw_text_control_border(DrawContext& context,
                                                 gfx::Rect& rect,
                                                 const gfx::Color& /*base*/,
                                                 ControlStateFlags flags,
                                                 BorderFlags borders) const {
  const Palette& palette = context.palette;
  const gfx::RRect hole{.rect = inset_sides(rect, field_room, borders),
                        .radii = radii_of(corner_radius, borders)};
  if (has_area(rect) && has_area(hole.rect)) {
    gfx::Canvas& canvas = context.canvas;
    // the shade of the edge lies on the window, that inside it on the field
    canvas.fill_rrect({.rect = inset_sides(hole.rect, line_width, borders),
                       .radii = inner_radii(hole.radii, line_width)},
                      {.color = field_color(palette, flags)});
    std::optional<gfx::Color> glow = glow_of(palette, flags);
    if (flags.has(ControlState::invalid) &&
        !flags.has(ControlState::disabled)) {
      glow = palette.get(ColorRole::failure);
    }
    if (glow.has_value()) {
      draw_inner_glow(canvas, hole, *glow, borders);
    } else {
      draw_hole(canvas, hole, frame_hole, borders);
    }
  }
  rect = inset_sides(rect, field_inset, borders);
}

void OxygenControlLook::draw_spinner_button(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags,
                                            BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // Two arrows on the field's surface, without lines. The theme colors the one
  // under the mouse; NewGUI draws the signs itself, so that a button shows it
  // with a glow around its sign.
  // NewGUI's spinner says activated for a button the mouse holds
  const gfx::Rect sign =
      square_in(rect, std::min({scaled(spinner_sign, context.text),
                                rect.width(), rect.height()}));
  const bool pressed = flags.has(ControlState::clicked) || is_on(flags);
  if (!flags.has(ControlState::disabled) &&
      (pressed || flags.has(ControlState::hover)) && has_area(sign)) {
    constexpr float hovered = 0.25F;
    constexpr float held = 0.5F;
    const gfx::Color glow =
        hover_glow.of(accent_of(context.palette), context.palette);
    context.canvas.fill_rrect(
        {.rect = sign, .radii = gfx::Radii::uniform(corner_radius)},
        {.color = glow.with_alpha(pressed ? held : hovered)});
  }
  rect = sign;
}

std::optional<gfx::Color> OxygenControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the theme keeps the selection's color without the focus
  return accent_of(palette);
}

// --- Sliders ---

gfx::Color OxygenControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return slider_fill.for_palette(palette);
}

void OxygenControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_groove, orientation);
  if (!has_area(bar)) {
    return;
  }
  const bool disabled = flags.has(ControlState::disabled);
  draw_slider_groove(context, bar, right_fill_color, disabled);
  // the theme fills no part of it: only when the application asked for a color
  if (left_fill_color == right_fill_color) {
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
  draw_slider_groove(context, bar, left_fill_color, disabled);
  canvas.restore();
}

void OxygenControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& /*base*/,
                                        gfx::Color fill_color,
                                        ControlStateFlags flags,
                                        layout::Orientation orientation) const {
  if (const gfx::Rect bar = band_of(rect, slider_groove, orientation);
      has_area(bar)) {
    draw_slider_groove(context, bar, fill_color,
                       flags.has(ControlState::disabled));
  }
}

namespace {

// A round thumb in \a square, with the room for its shadow or its glow.
void draw_round_thumb(DrawContext& context, const gfx::Rect& square,
                      ControlStateFlags flags) {
  const gfx::RRect body =
      capsule_of(square.inset_by_copy(slab_room, slab_room));
  if (!has_area(square) || !has_area(body.rect)) {
    return;
  }
  const Palette& palette = context.palette;
  context.canvas.save();
  context.canvas.clip_rect(square);
  draw_around(context, body, glow_of(palette, flags));
  Slab slab = thumb_slab.for_palette(palette);
  if (flags.has(ControlState::clicked) && !flags.has(ControlState::disabled)) {
    std::swap(slab.face.from, slab.face.to);
  }
  draw_slab(context.canvas, body, slab);
  context.canvas.restore();
}

}  // namespace

void OxygenControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  if (has_area(rect)) {
    draw_round_thumb(
        context, square_in(rect, std::max(rect.width(), rect.height())), flags);
  }
}

void OxygenControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void OxygenControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void OxygenControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = tick_color.for_palette(context.palette);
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

void OxygenControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  const float unit = rect.height() / switch_area.h;
  const float room = std::min(slab_room, rect.width() / 4);
  const gfx::Rect groove =
      band_of(rect.inset_by_copy(room, 0), std::round(switch_groove * unit),
              layout::Orientation::horizontal);
  const bool on = flags.has(ControlState::activated);
  if (has_area(groove)) {
    gfx::Color fill =
        on ? accent_of(palette) : groove_fill.for_palette(palette);
    if (flags.has(ControlState::disabled)) {
      fill = over(fill.with_alpha(disabled_groove),
                  palette.get(ColorRole::panel_background));
    }
    draw_groove(context, capsule_of(groove), fill);
  }
  const float side = std::min(rect.width(), rect.height());
  const float x = on ? rect.x1 - side : rect.x0;
  draw_round_thumb(context, {x, rect.y0, x + side, rect.y0 + side}, flags);
}

// --- Arrows ---

void OxygenControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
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

}  // namespace oxygenlook::details

namespace oxygenlook {

std::shared_ptr<const ngui::look::ControlLook> create_oxygen_look() {
  return std::make_shared<const details::OxygenControlLook>();
}

std::expected<void, ngui::Error> register_oxygen_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(oxygen_look_id), create_oxygen_look);
}

}  // namespace oxygenlook
