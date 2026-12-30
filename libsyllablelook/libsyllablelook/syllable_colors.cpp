// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsyllablelook/private/syllable_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace syllablelook::details {

namespace gfx = ngui::gfx;

gfx::Color mix(const gfx::Color& from, const gfx::Color& to, float part) {
  return {std::lerp(from.r, to.r, part), std::lerp(from.g, to.g, part),
          std::lerp(from.b, to.b, part), from.a};
}

float brightness(const gfx::Color& color) {
  return (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
}

bool is_light(const gfx::Color& color) {
  constexpr float middle = 0.5F;
  return brightness(color) > middle;
}

gfx::Color text_on(const gfx::Color& accent) {
  return is_light(accent) ? black : white;
}

gfx::Color pale(const gfx::Color& accent) {
  if (accent == menu_blue) {
    return row_blue;
  }
  // about what lies between the two blues of the original
  constexpr float part = 0.55F;
  return mix(accent, white, part);
}

Theme make_theme(const gfx::Color& paper) {
  if (is_light(paper)) {
    return {.dark = false,
            .paper = paper,
            .light = white,
            .shadow = hex(0x969696),
            .edge = hex(0x8A8A8A),
            .soft = hex(0xCBCBCB),
            .page = hex(0x797979),
            .page_shadow = hex(0x484848),
            .lane = hex(0x787878),
            .menu = hex(0xD7D7D7),
            .column = hex(0xD3D3D7),
            .field = hex(0xF8FCF8),
            .gray_field = hex(0xD0D0D0),
            .list = white,
            .ink = black,
            .gray = hex(0x646464),
            .gray_arrow = hex(0x707070)};
  }
  return {.dark = true,
          .paper = paper,
          .light = hex(0x606060),
          .shadow = hex(0x202020),
          .edge = hex(0x181818),
          .soft = hex(0x4A4A4A),
          .page = hex(0x181818),
          .page_shadow = hex(0x101010),
          .lane = hex(0x202020),
          .menu = hex(0x404040),
          .column = hex(0x3C3C40),
          .field = hex(0x262826),
          .gray_field = hex(0x343434),
          .list = hex(0x262626),
          .ink = hex(0xE6E6E6),
          .gray = hex(0x8C8C8C),
          .gray_arrow = hex(0x808080)};
}

Face raised_face(const Theme& theme, const gfx::Color& inside) {
  return {.inside = inside,
          .outer_first = theme.edge,
          .outer_last = theme.edge,
          .inner_first = theme.light,
          .inner_last = theme.shadow};
}

Face sunken_face(const Theme& theme, const gfx::Color& inside) {
  return {.inside = inside,
          .outer_first = theme.shadow,
          .outer_last = theme.shadow,
          .inner_first = theme.edge,
          .inner_last = theme.soft};
}

Face page_face(const Theme& theme) {
  return {.inside = theme.paper,
          .outer_first = theme.page,
          .outer_last = theme.page_shadow,
          .inner_first = theme.light,
          .inner_last = theme.shadow};
}

namespace {

// Applies \a change to each color of \a run.
template <typename Change>
Run changed(const Run& run, const Change& change) {
  return {.from = change(run.from),
          .before = change(run.before),
          .after = change(run.after),
          .to = change(run.to)};
}

template <typename Change>
ButtonColors changed(const ButtonColors& colors, const Change& change) {
  return {.top = change(colors.top),
          .bottom = change(colors.bottom),
          .sides = changed(colors.sides, change),
          .inner_top = change(colors.inner_top),
          .inner_bottom = change(colors.inner_bottom),
          .corner = change(colors.corner),
          .corner_below = change(colors.corner_below),
          .inner_sides = changed(colors.inner_sides, change),
          .first = change(colors.first),
          .last = change(colors.last),
          .sign = colors.sign};
}

template <typename Change>
FrameColors changed(const FrameColors& colors, const Change& change) {
  return {.line = change(colors.line),
          .light = change(colors.light),
          .shadow = change(colors.shadow),
          .first = change(colors.first),
          .last = change(colors.last),
          .side = change(colors.side),
          .content = change(colors.content),
          .button = changed(colors.button, change),
          .held = changed(colors.held, change)};
}

// The frame of the original with the focus.
constexpr FrameColors blue_frame{
    .line = hex(0x0F2032),
    .light = hex(0x6490DF),
    .shadow = hex(0x193E50),
    .first = hex(0x224990),
    .last = hex(0x4E75BC),
    .side = frame_blue,
    .content = hex(0x1D4062),
    .button = {.top = hex(0x255380),
               .bottom = hex(0x173654),
               .sides = {.from = hex(0x24507D),
                         .before = hex(0x1D4267),
                         .after = hex(0x1B3E60),
                         .to = hex(0x1B3F61)},
               .inner_top = hex(0xA5CAEE),
               .inner_bottom = hex(0x68A5E1),
               .corner = hex(0x6BA6E2),
               .corner_below = hex(0x3E88D4),
               .inner_sides = {.from = hex(0x9EC6ED),
                               .before = hex(0x79AFE5),
                               .after = hex(0x5F9EDF),
                               .to = hex(0x66A4E1)},
               .first = hex(0x5380D0),
               .last = hex(0x426AB3),
               .sign = hex(0xFEFEFE)},
    .held = {.top = hex(0x173654),
             .bottom = hex(0x255380),
             .sides = {.from = hex(0x1B3F61),
                       .before = hex(0x1B3E60),
                       .after = hex(0x1D4267),
                       .to = hex(0x24507D)},
             .inner_top = hex(0x6A8299),
             .inner_bottom = hex(0x6A8299),
             .corner = hex(0x456B91),
             .corner_below = hex(0x285888),
             .inner_sides = {.from = hex(0x667F98),
                             .before = hex(0x4E7093),
                             .after = hex(0x3D668F),
                             .to = hex(0x426990)},
             .first = hex(0x426AB3),
             .last = hex(0x5380D0),
             .sign = hex(0xD9E7E7)}};

// That without it; its held button is the other's.
constexpr FrameColors gray_frame{
    .line = hex(0x0F2032),
    .light = hex(0xF4F4F4),
    .shadow = hex(0xB8B8B8),
    .first = hex(0xC1C1C1),
    .last = hex(0xEDEDED),
    .side = hex(0xBFBFBF),
    .content = hex(0x1D4062),
    .button = {.top = hex(0x919191),
               .bottom = hex(0x777777),
               .sides = {.from = hex(0x8F8F8F),
                         .before = hex(0x828282),
                         .after = hex(0x7F7F7F),
                         .to = hex(0x7F7F7F)},
               .inner_top = hex(0xE1E1E1),
               .inner_bottom = hex(0xCACACA),
               .corner = hex(0xCBCBCB),
               .corner_below = hex(0xB6B6B6),
               .inner_sides = {.from = hex(0xDFDFDF),
                               .before = hex(0xD1D1D1),
                               .after = hex(0xC6C6C6),
                               .to = hex(0xCACACA)},
               .first = hex(0xB7B7B7),
               .last = hex(0xA8A8A8),
               .sign = hex(0xFEFEFE)}};

}  // namespace

FrameColors focused_frame(const gfx::Color& accent) {
  if (accent == frame_blue) {
    return blue_frame;
  }
  // each color as much darker or lighter than the accent as the original's is
  // than its blue
  const float middle = brightness(frame_blue);
  return changed(blue_frame, [&](const gfx::Color& color) {
    const float bright = brightness(color);
    return bright <= middle
               ? mix(black, accent, bright / middle)
               : mix(accent, white, (bright - middle) / (1 - middle));
  });
}

FrameColors plain_frame(const Theme& theme, const gfx::Color& accent) {
  FrameColors colors = gray_frame;
  if (theme.dark) {
    constexpr float part = 0.3F;
    constexpr float sign = 0.7F;
    colors = changed(colors, [](const gfx::Color& color) {
      return mix(black, color, part);
    });
    colors.button.sign = mix(black, white, sign);
  }
  colors.held = focused_frame(accent).held;
  return colors;
}

}  // namespace syllablelook::details
