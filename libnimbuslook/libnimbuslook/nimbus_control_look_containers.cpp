// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnimbuslook/private/nimbus_colors.hpp>
#include <libnimbuslook/private/nimbus_control_look.hpp>
#include <libnimbuslook/private/nimbus_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

// The look Nimbus's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/nimbus-look.md.

namespace nimbuslook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// the edge of the page, which lies in the bar: a blue band between two lines
constexpr float page_top = 5;
// the room above the tabs
constexpr float tab_gap = 3;
// the ring of the focus, from the tab's edge
constexpr float tab_focus_inset = 3;

// --- Progress bars: with the room for the glow around what is done ---
constexpr float bar_height = 19;

// --- Scroll bars ---
constexpr float scroll_bar_size = 15;
constexpr gfx::Size scroll_sign{7, 7};

// Turns what is drawn for a tab above its page to the side of \a bar at which
// the tabs stand. `x` goes along the bar and `y` towards the page.
struct TabSpace {
  gfx::Rect bar;
  Border side;

  [[nodiscard]] bool upright() const {
    return side == Border::left || side == Border::right;
  }

  [[nodiscard]] float length() const {
    return upright() ? bar.height() : bar.width();
  }

  [[nodiscard]] float depth() const {
    return upright() ? bar.width() : bar.height();
  }

  [[nodiscard]] gfx::Point point(gfx::Point at) const {
    switch (side) {
      case Border::top:
        return {bar.x0 + at.x, bar.y0 + at.y};
      case Border::bottom:
        return {bar.x0 + at.x, bar.y1 - at.y};
      case Border::left:
        return {bar.x0 + at.y, bar.y0 + at.x};
      case Border::right:
        return {bar.x1 - at.y, bar.y0 + at.x};
    }
    return at;
  }

  [[nodiscard]] gfx::Rect rect(const gfx::Rect& of) const {
    const gfx::Point a = point({of.x0, of.y0});
    const gfx::Point b = point({of.x1, of.y1});
    return {std::min(a.x, b.x), std::min(a.y, b.y), std::max(a.x, b.x),
            std::max(a.y, b.y)};
  }
};

// The band between the tabs and their page.
void draw_page_edge(gfx::Canvas& canvas, const TabSpace& space,
                    const Theme& theme) {
  const float from = space.depth() - page_top;
  const auto rows = [&](float start, float end, const gfx::Color& color) {
    fill(canvas, space.rect({0, from + start, space.length(), from + end}),
         color);
  };
  const gfx::Color line = theme.from_blue(hex(0x000012));
  rows(0, 1, line);
  rows(1, 2, theme.from_blue(hex(0xB7CCDF)));
  rows(2, 3, theme.from_blue(hex(0xBACFE2)));
  rows(3, 4, theme.from_blue(hex(0xBDD2E5)));
  rows(4, page_top, line);
}

// A tab: a box whose two outer corners are round. The chosen one is blue and
// goes on into the band at the page. \a near and \a far say whether it has a
// line at its sides: two tabs share one.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool chosen, bool near, bool far, ControlStateFlags flags) {
  const TabSpace space{.bar = rect, .side = side};
  const float bottom = space.depth() - page_top;
  if (!has_area(rect) || space.length() <= 2 * corner_radius ||
      bottom <= tab_gap + corner_radius) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  const bool upright = space.upright();
  BorderFlags borders = side;
  if (near) {
    borders = borders | (upright ? Border::top : Border::left);
  }
  if (far) {
    borders = borders | (upright ? Border::bottom : Border::right);
  }
  const gfx::Rect box = space.rect(
      {0, tab_gap, space.length(), chosen ? bottom + line_width : bottom});
  // whichever side the page is at, the light end of the tab is above or left
  const auto blue = [&theme](std::uint32_t color) {
    return theme.from_blue(hex(color));
  };
  const auto gray = [&theme](std::uint32_t color) {
    return theme.from_gray(hex(color));
  };
  Face face = chosen ? Face{.start = blue(0xF6F8FA),
                            .second = blue(0xD5DFE7),
                            .third = blue(0xA4B9CC),
                            .end = blue(0xB2C7DA),
                            .third_at = 0.8F}
                     : Face{.start = gray(0xFBFBFC),
                            .second = gray(0xE7E8EC),
                            .third = gray(0xDEE0E5),
                            .end = gray(0xD7DAE0)};
  Edge edge = chosen ? Edge{.start = blue(0x213649), .end = blue(0x000012)}
                     : Edge{.start = gray(0x676A70), .end = gray(0x050517)};
  if (side == Border::bottom || side == Border::right) {
    face = {.start = face.end,
            .second = face.third,
            .third = face.second,
            .end = face.start,
            .second_at = 1 - face.third_at,
            .third_at = 1 - face.second_at};
  }
  if (side == Border::bottom) {
    std::swap(edge.start, edge.end);
  }
  gfx::Rect inside = box;
  const gfx::Rect area = inset_sides(box, line_width, borders);
  draw_box(canvas, inside, edge_paint(box, edge),
           face_paint(area, face, upright ? Border::left : Border::top),
           borders);
  if (shows_focus(flags)) {
    constexpr float faint = 0.37F;
    const auto ring = [&](float inset, float part) {
      draw_ring(canvas,
                space.rect({inset, tab_gap + inset, space.length() - inset,
                            bottom + line_width - inset}),
                theme.focus.with_alpha(part), ngui::look::all_borders,
                line_width);
    };
    ring(tab_focus_inset - line_width, faint);
    ring(tab_focus_inset, 1);
    ring(tab_focus_inset + line_width, faint);
  }
}

// The box of a scroll bar's part that NewGUI gave without the bar's lines at
// the sides.
gfx::Rect across_bar(const gfx::Rect& rect, layout::Orientation orientation) {
  return orientation == layout::Orientation::vertical
             ? gfx::Rect{rect.x0 - line_width, rect.y0, rect.x1 + line_width,
                         rect.y1}
             : gfx::Rect{rect.x0, rect.y0 - line_width, rect.x1,
                         rect.y1 + line_width};
}

// The thumb: flat at the left or upper side of the bar, round at the other.
void draw_bar_thumb(gfx::Canvas& canvas, const gfx::Rect& rect,
                    const Theme& theme, Tone tone, bool upright) {
  constexpr float third_at = 0.34F;
  constexpr float second_at = 0.2F;
  Face face{.start = hex(0xF9FBFC),
            .second = hex(0xCCD9E4),
            .third = hex(0xABC0D3),
            .end = hex(0xE5F8FB),
            .second_at = second_at,
            .third_at = third_at};
  gfx::Color line = hex(0x30465A);
  // the flat side has a light line
  gfx::Color side = hex(0xB7C2CC);
  if (tone == Tone::hover) {
    face.start = hex(0xFBFCFD);
    face.second = hex(0xD8E4EF);
    face.third = hex(0xBED3E5);
    face.end = hex(0xF7FBFF);
  } else if (tone == Tone::pressed) {
    face.start = hex(0x94ADC2);
    face.second = hex(0x6186A7);
    face.third = hex(0x3A6993);
    face.end = hex(0x7AA8D3);
    line = hex(0x0A1C2C);
    side = hex(0x6F8293);
  }
  for (gfx::Color* color :
       {&face.start, &face.second, &face.third, &face.end, &line, &side}) {
    *color = theme.from_blue(*color);
  }
  const float radius = std::min(upright ? rect.width() : rect.height(),
                                (upright ? rect.height() : rect.width()) / 2);
  const auto radii = [upright](float round) {
    return upright ? gfx::Radii{.tl = 0, .tr = round, .br = round, .bl = 0}
                   : gfx::Radii{.tl = 0, .tr = 0, .br = round, .bl = round};
  };
  fill_round(canvas, rect, radii(radius), {.color = line});
  const gfx::Rect inside = inset_sides(
      rect, line_width,
      upright ? BorderFlags(Border::top) | Border::right | Border::bottom
              : BorderFlags(Border::left) | Border::right | Border::bottom);
  if (has_area(inside)) {
    const Border flat = upright ? Border::left : Border::top;
    const gfx::Radii round = radii(std::max(0.0F, radius - line_width));
    fill_round(canvas, inside, round, {.color = side});
    const gfx::Rect surface = inset_sides(inside, line_width, flat);
    if (has_area(surface)) {
      fill_round(canvas, surface, round, face_paint(surface, face, flat));
    }
  }
}

}  // namespace

// --- Progress bars ---
void NimbusControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        const gfx::Color& bar_color,
                                        float progress_position) const {
  gfx::Rect bar = band_of(rect, scaled(bar_height, context.text),
                          layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  bar = bar.inset_by_copy(focus_room, focus_room);
  if (!has_area(bar)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color color = over(bar_color, theme.panel);
  const auto gray = [&theme](std::uint32_t given) {
    return theme.from_gray(hex(given));
  };
  const auto done_color = [&color](std::uint32_t given) {
    return shifted(hex(given), own_orange, color);
  };
  const gfx::Rect done{bar.x0, bar.y0, std::min(bar.x1, progress_position),
                       bar.y1};
  if (has_area(done)) {
    // it glows
    constexpr float near = 0.39F;
    constexpr float far = 0.14F;
    for (const auto& [width, part] :
         {std::pair{focus_room, far}, std::pair{line_width, near}}) {
      draw_ring(canvas, done.inset_by_copy(-width, -width),
                color.with_alpha(part), ngui::look::all_borders, width);
    }
  }
  // two gradients, the lower one begins darker
  const auto draw_part = [&canvas](gfx::Rect box, const Edge& edge,
                                   const gfx::Color& first, const Edge& upper,
                                   const Edge& lower, const gfx::Color& last) {
    fill(canvas, box, edge_paint(box, edge));
    box = box.inset_by_copy(line_width, line_width);
    if (!has_area(box)) {
      return;
    }
    const float middle = std::round((box.y0 + box.y1) / 2);
    const gfx::Rect above{box.x0, box.y0, box.x1, middle};
    const gfx::Rect below{box.x0, middle, box.x1, box.y1};
    fill(canvas, above, edge_paint(above, upper));
    fill(canvas, below, edge_paint(below, lower));
    fill(canvas, {box.x0, box.y0, box.x1, box.y0 + line_width}, first);
    fill(canvas, {box.x0, box.y1 - line_width, box.x1, box.y1}, last);
  };
  draw_part(bar, {.start = gray(0x888B91), .end = gray(0xABAEB4)},
            gray(0xFFFFFF), {.start = gray(0xEFF0F2), .end = gray(0xDADBDE)},
            {.start = gray(0xCFD1D5), .end = gray(0xE4E6EA)}, gray(0xF9FBFF));
  if (has_area(done)) {
    draw_part(done,
              {.start = done_color(0x983E00), .end = done_color(0x862E0B)},
              done_color(0xECD1B3),
              {.start = done_color(0xE4BC8C), .end = done_color(0xC97A23)},
              {.start = done_color(0xC26802), .end = done_color(0xE58B26)},
              done_color(0xF29D37));
  }
}

// --- Tabs ---

void NimbusControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags /*flags*/,
                                       BorderFlags /*borders*/,
                                       BorderStyle /*border_style*/,
                                       Border side) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, theme.panel);
  if (const TabSpace space{.bar = rect, .side = side};
      space.depth() > page_top) {
    draw_page_edge(context.canvas, space, theme);
  }
}

void NimbusControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, true, true, flags);
}

void NimbusControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t selected, std::int32_t first,
    std::int32_t /*last*/) const {
  // the line between two tabs belongs to the chosen one or to the first of them
  draw_tab(context, rect, side, false, index == first, index + 1 != selected,
           flags);
}

void NimbusControlLook::draw_tab_content_frame(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               BorderFlags borders) const {
  if (has_area(rect)) {
    // The side left open belongs to the bar, whose last row of pixels lies in
    // the rectangle: it stays. Nothing else frames a page.
    fill(context.canvas,
         inset_sides(rect, line_width, ngui::look::all_borders & ~borders),
         theme_of(context.palette).panel);
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> NimbusControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void NimbusControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    BorderStyle border_style,
                                    ControlStateFlags /*flags*/,
                                    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, theme_of(context.palette).line, borders);
}

void NimbusControlLook::draw_raised_border(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags borders) const {
  draw_lines(context.canvas, rect, theme_of(context.palette).line, borders);
}

void NimbusControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         BorderFlags borders) const {
  // widgets::GroupBox as a separator draws one side
  if (borders != ngui::look::all_borders) {
    draw_lines(context.canvas, rect, theme_of(context.palette).line, borders);
    return;
  }
  if (!has_area(rect)) {
    return;
  }
  // a hollow: a shadow along its edge that ends within 4 pixels, more above
  constexpr float radius = 5;
  constexpr float group_room = 6;
  constexpr std::array<float, 4> shades{0.21F, 0.12F, 0.055F, 0.023F};
  constexpr std::array<float, 4> above{0.14F, 0.09F, 0.065F, 0.035F};
  gfx::Rect box = rect;
  float round = radius;
  for (std::size_t i = 0; i < shades.size() && has_area(box); i++) {
    draw_ring(context.canvas, box, hex(0x000000, shades.at(i)),
              ngui::look::all_borders, round);
    fill(context.canvas,
         {box.x0 + round, box.y0, box.x1 - round, box.y0 + line_width},
         hex(0x000000, above.at(i)));
    box = box.inset_by_copy(line_width, line_width);
    round = std::max(0.0F, round - line_width);
  }
  rect = rect.inset_by_copy(group_room, group_room);
}

std::optional<gfx::Color> NimbusControlLook::group_background(
    const Palette& palette) const {
  // the window's own; widgets::GroupBox puts the label above the frame then
  return palette.get(ColorRole::panel_background);
}

void NimbusControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& base,
                                      layout::Orientation orientation,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  fill(context.canvas, rect, base);
  // a line with a light beside it at each side, and a grip in the middle
  constexpr float lines_from = 8;
  constexpr float grip_length = 18;
  constexpr float grip_width = 4;
  constexpr float light = 0.6F;
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  const bool upright = orientation == layout::Orientation::horizontal;
  const float width = upright ? rect.width() : rect.height();
  const float length = upright ? rect.height() : rect.width();
  if (width >= lines_from) {
    const BorderFlags sides = upright
                                  ? BorderFlags(Border::left) | Border::right
                                  : BorderFlags(Border::top) | Border::bottom;
    gfx::Rect inside = rect;
    draw_lines(canvas, inside, theme.line, sides);
    draw_lines(canvas, inside, theme.light(light), sides);
  }
  if (width < grip_width || length < grip_length) {
    return;
  }
  const gfx::Rect grip =
      box_in(rect, upright ? gfx::Size{grip_width, grip_length}
                           : gfx::Size{grip_length, grip_width});
  constexpr float edge = 0.27F;
  draw_ring(canvas, grip, hex(0x000000, edge), ngui::look::all_borders,
            line_width);
  draw_ring(canvas, grip.offset_by_copy(line_width, line_width),
            theme.light(light).with_alpha(edge), ngui::look::all_borders,
            line_width);
}

void NimbusControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  draw_lines(context.canvas, rect,
             shows_focus(flags) ? theme.focus : theme.line, borders);
  if (border_style != BorderStyle::plain) {
    rect = inset_sides(rect, line_width, borders);
  }
}

// --- Scroll bars ---

float NimbusControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool NimbusControlLook::has_scroll_bar_arrows() const { return true; }

void NimbusControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const Border near =
      orientation == layout::Orientation::vertical ? Border::left : Border::top;
  const auto shade = [&theme](float part) {
    return over(hex(0x000000, part), theme.panel);
  };
  // with nothing to scroll a light gradient takes the whole bar
  if (flags.has(ControlState::disabled)) {
    constexpr float faint = 0.12F;
    constexpr float fainter = 0.055F;
    constexpr float light = 0.7F;
    constexpr float lightest = 0.97F;
    fill(context.canvas, rect,
         face_paint(rect,
                    {.start = shade(faint),
                     .second = shade(fainter),
                     .third = theme.light(light),
                     .end = theme.light(lightest)},
                    near));
    return;
  }
  constexpr float darkest = 0.52F;
  constexpr float dark = 0.205F;
  constexpr float light = 0.085F;
  constexpr float dark_at = 0.14F;
  constexpr float light_at = 0.37F;
  fill(context.canvas, rect,
       face_paint(rect,
                  {.start = shade(darkest),
                   .second = shade(dark),
                   .third = shade(light),
                   .end = shade(0),
                   .second_at = dark_at,
                   .third_at = light_at},
                  near));
}

void NimbusControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void NimbusControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew it
}

void NimbusControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  if (flags.has(ControlState::disabled)) {
    fill(context.canvas, rect.inset_by_copy(-line_width, -line_width),
         theme.panel);
    return;
  }
  // up to the outer line of the bar, and to the first line of its middle
  const gfx::Rect button = rect.inset_by_copy(-line_width, -line_width);
  const bool upright = orientation == layout::Orientation::vertical;
  Face face{.start = hex(0xE8E9EA),
            .second = hex(0xEAECEE),
            .third = hex(0xD5D9DC),
            .end = hex(0xF6FAFD)};
  gfx::Color line = hex(0x939598);
  if (down) {
    face = {.start = hex(0xCAD0D3),
            .second = hex(0xC8CED2),
            .third = hex(0xB5BBC2),
            .end = hex(0xD3D9DE)};
    line = hex(0x7E8387);
  } else if (flags.has(ControlState::hover)) {
    face = {.start = hex(0xF4F5F6),
            .second = hex(0xF8F9FA),
            .third = hex(0xE9ECF0),
            .end = hex(0xFFFFFF)};
  }
  for (gfx::Color* color :
       {&face.start, &face.second, &face.third, &face.end, &line}) {
    *color = theme.from_gray(*color);
  }
  const Border near = upright ? Border::left : Border::top;
  fill(context.canvas, button, face_paint(button, face, near));
  gfx::Rect inside = button;
  draw_lines(context.canvas, inside, line, near);
  constexpr float sign_part = 0.77F;
  draw_arrow(context.canvas, button, direction,
             down ? theme.text : theme.text.with_alpha(sign_part), scroll_sign);
}

void NimbusControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              layout::Orientation orientation,
                                              KnobStyle /*knob_style*/) const {
  if (flags.has(ControlState::disabled) || !has_area(rect)) {
    return;
  }
  // from side to side of the bar
  Tone tone = flags.has(ControlState::hover) ? Tone::hover : Tone::rest;
  if (flags.has(ControlState::clicked)) {
    tone = Tone::pressed;
  }
  draw_bar_thumb(context.canvas, across_bar(rect, orientation),
                 theme_of(context.palette), tone,
                 orientation == layout::Orientation::vertical);
}

}  // namespace nimbuslook::details
