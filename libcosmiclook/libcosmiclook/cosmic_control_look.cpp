// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcosmiclook/private/cosmic_control_look.hpp>

#include <libcosmiclook/cosmic_look.hpp>
#include <libcosmiclook/private/cosmic_colors.hpp>
#include <libcosmiclook/private/cosmic_drawing.hpp>
#include <libcosmiclook/private/cosmic_window_decorator.hpp>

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
#include <libngui/text/font.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

// The controls of the COSMIC look: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/cosmic-look.md.

namespace cosmiclook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 32;
constexpr float button_side_inset = 16;
constexpr Shade button_fill{.light = hex(0x2E2E2E, 0.25F),
                            .dark = hex(0x9E9E9E, 0.25F)};
constexpr Shade button_hover{.light = hex(0x2B2B2B, 0.4F),
                             .dark = hex(0x636363, 0.4F)};
constexpr Shade button_pressed{.light = hex(0x686868, 0.625F),
                               .dark = hex(0x2B2B2B, 0.625F)};
constexpr Shade button_disabled{.light = hex(0x2E2E2E, 0.125F),
                                .dark = hex(0x9E9E9E, 0.125F)};
// The arrow of a drop-down: its middle from the button's right edge, and the
// room for it
constexpr float drop_down_inset = 21;
constexpr float drop_down_room = 34;
constexpr float spinner_sign = 16;

// --- Check boxes and radio buttons ---
constexpr float mark_size = 16;
constexpr float check_radius = 4;
constexpr float radio_radius = 8;
constexpr float radio_dot = 6;
constexpr Shade mark_line{.light = hex(0x161616), .dark = hex(0xBEBEBE)};
constexpr Shade mark_fill{.light = hex(0xCACACA, 0.25F),
                          .dark = hex(0x272727, 0.25F)};
constexpr Shade mark_hover{.light = hex(0x979797, 0.25F),
                           .dark = hex(0x1F1F1F, 0.25F)};
constexpr float disabled_fill = 0.5F;  // of the usual one
constexpr gfx::Rect mixed_line{4, 7, 12, 9};

// --- Sliders and switches ---
// both keep the room of the focus around them
constexpr gfx::Size slider_thumb{20, 18};
constexpr float slider_rail = 4;
constexpr Shade rail_shade{.light = hex(0x484848), .dark = hex(0x808080)};
constexpr float tick_length = 4;
constexpr gfx::Size switch_area{48, 24};
constexpr float switch_inset = 2;
constexpr Shade switch_off{.light = hex(0x636363), .dark = hex(0x808080)};
constexpr Shade switch_off_hover{.light = hex(0x595959), .dark = hex(0x8D8D8D)};
constexpr Shade switch_on_hover{.light = hex(0x000000, 0.1F),
                                .dark = hex(0xFFFFFF, 0.1F)};
constexpr Shade switch_thumb{.light = hex(0xBEBEBE), .dark = hex(0x161616)};

// --- Text fields ---
constexpr float field_size = 36;
constexpr float field_line = 2;
constexpr float text_side_inset = 10;
// How much of the accent lies below selected text
constexpr float selection_opacity = 0.35F;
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

// A button is activated while it is on, but also while the mouse holds it.
bool is_held(ControlStateFlags flags) {
  return flags.has(ControlState::clicked) ||
         (is_on(flags) && flags.has(ControlState::hover));
}

// The surface of a button; std::nullopt for none. One that is on looks as under
// the mouse, as the theme's selected ones do.
std::optional<gfx::Color> button_color(const Palette& palette,
                                       ControlStateFlags flags) {
  const bool disabled = flags.has(ControlState::disabled);
  const bool held = is_held(flags) && !disabled;
  const bool lit = is_on(flags) || flags.has(ControlState::hover);
  if (flags.has(ControlState::flat)) {
    if (held) {
      return on_panel(pressed_veil, palette);
    }
    return is_on(flags) || (lit && !disabled)
               ? std::optional(on_panel(hover_veil, palette))
               : std::nullopt;
  }
  if (flags.has(ControlState::default_button)) {
    if (held || is_on(flags)) {
      flags |= ControlState::clicked;
    }
    return accent_surface(palette, flags);
  }
  if (disabled) {
    return on_panel(button_disabled, palette);
  }
  if (held) {
    return on_panel(button_pressed, palette);
  }
  return on_panel(lit ? button_hover : button_fill, palette);
}

// The outline of a button: a pill, or with the radii the caller asks for;
// square where a side not in \a borders joins another button.
gfx::RRect button_shape(const gfx::Rect& rect,
                        const std::optional<gfx::Radii>& radii,
                        BorderFlags borders) {
  const gfx::Radii own = capsule_of(rect).radii;
  const gfx::Radii round = radii.value_or(own);
  const gfx::Radii joined = radii_of(1, borders);
  return {.rect = rect,
          .radii = {.tl = round.tl * joined.tl,
                    .tr = round.tr * joined.tr,
                    .br = round.br * joined.br,
                    .bl = round.bl * joined.bl}};
}

// The radii inside a frame of line_width, from the ones given for the frame.
std::optional<gfx::Radii> radii_inside(const std::optional<gfx::Radii>& radii) {
  return radii.has_value() ? std::optional(inner_radii(*radii, line_width))
                           : std::nullopt;
}

// A button without its label.
void draw_button(DrawContext& context, const gfx::RRect& shape,
                 ControlStateFlags flags) {
  const std::optional<gfx::Color> color = button_color(context.palette, flags);
  if (has_area(shape.rect) && color.has_value()) {
    context.canvas.fill_rrect(shape, {.color = *color});
  }
}

// The color of an arrow on a control.
gfx::Color arrow_color(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::default_button)) {
    return text_on_accent(palette);
  }
  return flags.has(ControlState::disabled)
             ? disabled_text.for_palette(palette)
             : palette.get(ColorRole::control_text);
}

// The arrow of a drop-down whose surface, inside its frame, is \a rect.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const float x = rect.x1 + line_width - scaled(drop_down_inset, context.text);
  const float half = scaled(2 * arrow_half, context.text) / 2;
  if (x - half < rect.x0) {
    return;
  }
  draw_arrow(context.canvas, {x - half, rect.y0, x + half, rect.y1},
             ArrowDirection::down, arrow_color(context.palette, flags), half);
}

// The box of a check box or radio button: its surface and its border.
struct Box {
  gfx::Color fill;
  gfx::Color line;
};

Box mark_box(const Palette& palette, ControlStateFlags flags, bool filled) {
  const bool disabled = flags.has(ControlState::disabled);
  if (filled) {
    // the theme shows the mouse holding it as it does the mouse over it
    ControlStateFlags state = flags & ControlStateFlags(ControlState::disabled);
    if (flags.has_any(ControlState::hover | ControlState::clicked)) {
      state |= ControlState::hover;
    }
    const gfx::Color color = accent_surface(palette, state);
    return {.fill = color, .line = color};
  }
  const gfx::Color line = mark_line.for_palette(palette);
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  if (disabled) {
    const gfx::Color fill = mark_fill.for_palette(palette);
    return {.fill = over(fill.with_alpha(fill.a * disabled_fill), panel),
            .line = over(line.with_alpha(disabled_opacity), panel)};
  }
  const bool lit = flags.has_any(ControlState::hover | ControlState::clicked);
  return {.fill = on_panel(lit ? mark_hover : mark_fill, palette),
          .line = line};
}

// A check box or radio button in the middle of \a rect.
struct Mark {
  gfx::Rect square;  // its box
  float unit;        // a pixel of the theme
  bool filled;       // with the accent
  gfx::Color sign;   // the color of what lies in it
};

Mark draw_mark(DrawContext& context, const gfx::Rect& rect, float radius,
               ControlStateFlags flags) {
  const Palette& palette = context.palette;
  const gfx::Rect square =
      square_in(rect, std::max(rect.width(), rect.height()));
  const Mark mark{.square = square,
                  .unit = square.width() / mark_size,
                  .filled = is_on(flags),
                  .sign = mark_on_accent(palette)};
  if (!has_area(square)) {
    return mark;
  }
  const gfx::RRect box{.rect = square,
                       .radii = gfx::Radii::uniform(radius * mark.unit)};
  if (shows_focus(flags)) {
    // \a rect has the room of mark_focus_insets() around it
    draw_focus_line(context.canvas, palette, box);
  }
  const Box colors = mark_box(palette, flags, mark.filled);
  draw_box(context.canvas, box, colors.fill, colors.line);
  return mark;
}

// The bar of a check box or radio button that is partly on.
void draw_mixed_bar(gfx::Canvas& canvas, const Mark& mark) {
  const gfx::Rect bar{mark.square.x0 + (mixed_line.x0 * mark.unit),
                      mark.square.y0 + (mixed_line.y0 * mark.unit),
                      mark.square.x0 + (mixed_line.x1 * mark.unit),
                      mark.square.y0 + (mixed_line.y1 * mark.unit)};
  canvas.fill_rrect(capsule_of(bar), {.color = mark.sign});
}

// The surface of a text field.
gfx::Color field_color(const Palette& palette) {
  return on_panel(mark_fill, palette);
}

// The rail of a slider, or a part of it.
void draw_rail(DrawContext& context, const gfx::Rect& rect,
               const gfx::Color& color, ControlStateFlags flags) {
  if (!has_area(rect)) {
    return;
  }
  const float opacity =
      flags.has(ControlState::disabled) ? disabled_opacity : 1;
  context.canvas.fill_rrect(
      capsule_of(rect),
      {.color = over(color.with_alpha(color.a * opacity),
                     context.palette.get(ColorRole::panel_background))});
}

}  // namespace

CosmicControlLook::CosmicControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo CosmicControlLook::info() const {
  // The theme shows the font of the desktop's settings, Open Sans unless the
  // user chose another one.
  return {.id = cosmic_look_id,
          .display_name = "COSMIC",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> CosmicControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<CosmicWindowDecorator>(text);
}

std::optional<Palette> CosmicControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return cosmic_palette(dark, accent);
}

// --- Labels ---

layout::Alignment CosmicControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float CosmicControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float CosmicControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: in the theme's color for its state instead
// of the base's own.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given) {
    const bool disabled = given.has(ControlState::disabled);
    flags.clear(ControlState::disabled);
    if (given.has(ControlState::default_button)) {
      color = text_on_accent(palette);
      if (disabled) {
        color = over(color->with_alpha(disabled_opacity),
                     accent_surface(palette, given));
      }
    } else if (disabled) {
      color = disabled_text.for_palette(palette);
    } else if (given.has(ControlState::flat) || is_selected_tab(given)) {
      color = accent_text(palette);
    } else if (text_color != nullptr) {
      color = *text_color;
    }
  }

  // A tab view marks the label of its selected tab; controls have is_control.
  static bool is_selected_tab(ControlStateFlags flags) {
    return flags.has(ControlState::activated) &&
           !flags.has(ControlState::is_control);
  }

  [[nodiscard]] const gfx::Color* text_color() const {
    return color.has_value() ? &*color : nullptr;
  }

  ControlStateFlags flags;
  std::optional<gfx::Color> color;
};

}  // namespace

void CosmicControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void CosmicControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const layout::Alignment& alignment,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  DrawContext own = context;
  std::optional<text::Font> bold;
  if (LabelStyle::is_selected_tab(flags) && context.font == nullptr) {
    own.font = &bold.emplace(text::Font::bold());
  }
  base_->draw_label(own, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void CosmicControlLook::draw_label(DrawContext& context, std::string_view label,
                                   const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Point& where,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void CosmicControlLook::draw_label(DrawContext& context, std::string_view label,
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

Insets CosmicControlLook::frame_insets(const text::TextSystem& text,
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
      return even(field_line);
    case FrameType::group:
      // clear of the round corners
      return even(corner_radius / 2);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets CosmicControlLook::background_insets(const text::TextSystem& text,
                                            BackgroundType background_type,
                                            ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(button_side_inset, text) - line_width;
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.right = scaled(drop_down_room, text);
  }
  return insets;
}

std::optional<float> CosmicControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  constexpr float tab_bar_height = 44;
  switch (kind) {
    case ControlKind::button:
    case ControlKind::menu_field:
      return scaled(button_size, text);
    case ControlKind::text_control:
      // the line never lies on the border
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * field_line));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets CosmicControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(field_line, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets CosmicControlLook::mark_focus_insets(
    const text::TextSystem& text) const {
  // widgets::CheckBox puts its box this far from its top but its label in the
  // middle of its height, which is the font's and 7 pixels: the room centers
  // the box beside the label
  constexpr float label_room = 7;
  const text::FontHeight font = text.height(text::FontRole::plain);
  const float height = std::ceil(font.ascent + font.descent) + label_room;
  const float room =
      std::max(focus_room, std::floor((height - scaled(mark_size, text)) / 2));
  return {.left = focus_room, .top = room, .right = focus_room, .bottom = room};
}

Insets CosmicControlLook::button_focus_insets(
    const text::TextSystem& /*text*/, ControlStateFlags /*flags*/) const {
  return {.left = focus_room,
          .top = focus_room,
          .right = focus_room,
          .bottom = focus_room};
}

std::optional<gfx::Color> CosmicControlLook::group_background(
    const Palette& palette) const {
  // a card; on it, too, for a box within a box
  return palette.get(ColorRole::list_background);
}

std::optional<Insets> CosmicControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = field_line, .right = field_line, .bottom = field_line};
}

std::optional<gfx::Size> CosmicControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const float along = scaled(slider_thumb.w, text) + (2 * focus_room);
  const float across = scaled(slider_thumb.h, text) + (2 * focus_room);
  return orientation == layout::Orientation::horizontal
             ? gfx::Size{along, across}
             : gfx::Size{across, along};
}

gfx::Size CosmicControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text) + (2 * focus_room),
          scaled(switch_area.h, text) + (2 * focus_room)};
}

// --- Buttons and drop-downs ---

void CosmicControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // the theme's buttons have no border: the frame is the button's edge
  draw_button(context, button_shape(rect, radii, borders), flags);
  rect = inset_sides(rect, line_width, borders);
}

void CosmicControlLook::draw_button_focus_ring(DrawContext& context,
                                               const gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags) const {
  if (shows_focus(flags)) {
    draw_focus_line(context.canvas, context.palette,
                    capsule_of(rect.inset_by_copy(focus_room, focus_room)));
  }
}

void CosmicControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button(context, button_shape(rect, radii_inside(radii), borders), flags);
  // the label's room; a round button gives all of its own to an icon
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  const float straight = std::max(0.0F, (rect.width() - rect.height()) / 2);
  rect.x0 += borders.has(Border::left) ? std::min(insets.left, straight) : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? std::min(insets.right, straight) : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void CosmicControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button(context, button_shape(rect, radii_inside(radii), borders), flags);
  if (has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void CosmicControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // The theme's drop-down is only its text and its arrow. It has no room
  // around it: the line of the focus is its edge.
  const gfx::Rect inside = inset_sides(rect, line_width, borders);
  if (shows_focus(flags) && has_area(rect) && has_area(inside)) {
    const gfx::RRect outer = button_shape(rect, radii, borders);
    context.canvas.fill_ring(
        outer, {.rect = inside, .radii = inner_radii(outer.radii, line_width)},
        {.color = accent_of(context.palette)});
  }
  rect = inside;
}

void CosmicControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  if (popup_indicator && has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
}

void CosmicControlLook::do_draw_plain_menu_field_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // no surface, as with an arrow
}

// --- Check boxes and radio buttons ---

void CosmicControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags) const {
  const Mark mark = draw_mark(context, rect, check_radius, flags);
  rect = mark.square;
  if (!mark.filled || !has_area(rect)) {
    return;
  }
  if (flags.has(ControlState::partially_activated)) {
    draw_mixed_bar(context.canvas, mark);
  } else {
    draw_check_mark(context.canvas, rect, mark.sign);
  }
}

void CosmicControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags) const {
  const Mark mark = draw_mark(context, rect, radio_radius, flags);
  rect = mark.square;
  if (!mark.filled || !has_area(rect)) {
    return;
  }
  if (flags.has(ControlState::partially_activated)) {
    draw_mixed_bar(context.canvas, mark);
  } else {
    context.canvas.fill_rrect(
        capsule_of(square_in(rect, radio_dot * mark.unit)),
        {.color = mark.sign});
  }
}

// --- Text fields ---

std::optional<gfx::Color> CosmicControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  return field_color(palette);
}

void CosmicControlLook::draw_text_control_border(DrawContext& context,
                                                 gfx::Rect& rect,
                                                 const gfx::Color& /*base*/,
                                                 ControlStateFlags flags,
                                                 BorderFlags borders) const {
  const Palette& palette = context.palette;
  gfx::Color line = on_panel(border_shade, palette);
  if (!flags.has(ControlState::disabled)) {
    if (flags.has(ControlState::invalid)) {
      line = palette.get(ColorRole::failure);
    } else if (flags.has_any(ControlState::focused | ControlState::hover)) {
      line = accent_of(palette);
    }
  }
  draw_box(context.canvas,
           {.rect = rect, .radii = radii_of(corner_radius, borders)},
           field_color(palette), line, field_line, borders);
  rect = inset_sides(rect, field_line, borders);
}

void CosmicControlLook::draw_spinner_button(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags,
                                            BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // a round flat button on the field
  const gfx::Rect circle =
      square_in(rect, std::min(rect.width(), rect.height()));
  const bool pressed = is_on(flags) || flags.has(ControlState::clicked);
  if (!flags.has(ControlState::disabled) &&
      (pressed || flags.has(ControlState::hover))) {
    const Shade& veil = pressed ? pressed_veil : hover_veil;
    context.canvas.fill_rrect(capsule_of(circle),
                              {.color = over(veil.for_palette(context.palette),
                                             field_color(context.palette))});
  }
  rect = square_in(circle, scaled(spinner_sign, context.text));
}

std::optional<gfx::Color> CosmicControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // NewGUI keeps the text's color, so that the theme's full accent would hide
  // it
  return over(accent_of(palette).with_alpha(selection_opacity),
              field_color(palette));
}

// --- Sliders ---

gfx::Color CosmicControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return rail_shade.for_palette(palette);
}

void CosmicControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_rail, orientation);
  if (!has_area(bar)) {
    return;
  }
  // widgets::Slider gives another color for the part before the thumb only
  // when the application asked for one; the theme always fills it
  const gfx::Color done = left_fill_color == right_fill_color
                              ? accent_of(context.palette)
                              : left_fill_color;
  const float scale =
      std::isfinite(slider_scale) ? std::clamp(slider_scale, 0.0F, 1.0F) : 0;
  gfx::Rect before = bar;
  gfx::Rect after = bar;
  if (orientation == layout::Orientation::horizontal) {
    before.x1 = after.x0 = bar.x0 + (bar.width() * scale);
  } else {
    before.y0 = after.y1 = bar.y1 - (bar.height() * scale);
  }
  gfx::Canvas& canvas = context.canvas;
  const auto draw_part = [&](const gfx::Rect& part, const gfx::Color& color) {
    if (has_area(part)) {
      canvas.save();
      canvas.clip_rect(part);
      draw_rail(context, bar, color, flags);
      canvas.restore();
    }
  };
  draw_part(after, right_fill_color);
  draw_part(before, done);
}

void CosmicControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& /*base*/,
                                        gfx::Color fill_color,
                                        ControlStateFlags flags,
                                        layout::Orientation orientation) const {
  draw_rail(context, band_of(rect, slider_rail, orientation), fill_color,
            flags);
}

void CosmicControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  // the rectangle has the room of slider_thumb_size() around the thumb
  const gfx::Rect thumb = rect.inset_by_copy(focus_room, focus_room);
  if (!has_area(rect) || !has_area(thumb)) {
    return;
  }
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  if (!disabled && flags.has_any(ControlState::hover | ControlState::clicked)) {
    context.canvas.fill_rrect(capsule_of(rect),
                              {.color = hover_veil.for_palette(palette)});
  }
  if (shows_focus(flags)) {
    draw_focus_line(context.canvas, palette, capsule_of(thumb));
  }
  context.canvas.fill_rrect(
      capsule_of(thumb),
      {.color = accent_surface(
           palette, flags & ControlStateFlags(ControlState::disabled))});
}

void CosmicControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void CosmicControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void CosmicControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = rail_shade.for_palette(context.palette);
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

void CosmicControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags) const {
  const gfx::Rect track = rect.inset_by_copy(focus_room, focus_room);
  if (!has_area(rect) || !has_area(track)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  const bool lit =
      !disabled && flags.has_any(ControlState::hover | ControlState::clicked);
  if (shows_focus(flags)) {
    draw_focus_line(canvas, palette, capsule_of(track));
  }

  gfx::Color fill = switch_off.for_palette(palette);
  if (on) {
    fill = accent_of(palette);
    if (lit) {
      fill = over(switch_on_hover.for_palette(palette), fill);
    }
  } else if (lit) {
    fill = switch_off_hover.for_palette(palette);
  }
  gfx::Color knob = switch_thumb.for_palette(palette);
  if (disabled) {
    fill = over(fill.with_alpha(disabled_opacity),
                palette.get(ColorRole::panel_background));
    knob = over(knob.with_alpha(disabled_opacity), fill);
  }
  canvas.fill_rrect(capsule_of(track), {.color = fill});

  const float side = std::min(track.width(), track.height());
  const float x = on ? track.x1 - side : track.x0;
  const gfx::Rect thumb =
      gfx::Rect{x, track.y0, x + side, track.y0 + side}.inset_by_copy(
          switch_inset, switch_inset);
  if (has_area(thumb)) {
    canvas.fill_rrect(capsule_of(thumb), {.color = knob});
  }
}

// --- Arrows ---

void CosmicControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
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

}  // namespace cosmiclook::details

namespace cosmiclook {

std::shared_ptr<const ngui::look::ControlLook> create_cosmic_look() {
  return std::make_shared<const details::CosmicControlLook>();
}

std::expected<void, ngui::Error> register_cosmic_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(cosmic_look_id), create_cosmic_look);
}

}  // namespace cosmiclook
