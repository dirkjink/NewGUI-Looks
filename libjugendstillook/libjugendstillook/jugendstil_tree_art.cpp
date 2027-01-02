// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/private/jugendstil_tree_art.hpp>

#include <libjugendstillook/jugendstil_tree.hpp>
#include <libjugendstillook/private/jugendstil_colors.hpp>
#include <libjugendstillook/private/jugendstil_tree_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/path.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <span>

namespace jugendstillook::details::tree {
namespace {
namespace art = tree_art;
constexpr std::array ornaments{
    art::left_cap,   art::right_cap, art::clear,       art::spray,
    art::divider,    art::home,      art::folder_open, art::folder_closed,
    art::vine,       art::arrow,     art::feather,     art::red_seal,
    art::violet_seal};

void paint(gfx::Canvas& canvas, const art::Drawing& drawing, Placement place) {
  const auto width = std::sqrt(std::abs(place.x * place.y));
  if (width <= 0 || !std::isfinite(width)) {
    return;
  }
  std::size_t next = drawing.xy;
  const auto point = [&]() {
    const auto x =
        static_cast<float>(art::coordinates.at(next++)) * place.x / 128;
    const auto y =
        static_cast<float>(art::coordinates.at(next++)) * place.y / 128;
    return place.vertical ? gfx::Point{place.at.x - y, place.at.y + x}
                          : gfx::Point{place.at.x + x, place.at.y + y};
  };
  gfx::Path path;
  for (const auto& shape :
       std::span(art::shapes).subspan(drawing.first, drawing.count)) {
    path.clear();
    for (const auto verb : shape.verbs) {
      switch (verb) {
        case 'M':
          path.move_to(point());
          break;
        case 'L':
          path.line_to(point());
          break;
        case 'C': {
          const auto one = point();
          const auto two = point();
          path.cubic_to(one, two, point());
          break;
        }
        case 'Z':
          path.close();
          break;
        default:
          break;
      }
    }
    const auto alpha = place.opacity * shape.opacity;
    if (shape.fill != 0) {
      canvas.fill_path(path, {.color = hex(shape.fill).with_alpha(alpha)});
    }
    if (shape.stroke != 0) {
      canvas.stroke_path(path, {.color = hex(shape.stroke).with_alpha(alpha),
                                .stroke_width = shape.width * width,
                                .cap = gfx::Paint::Cap::round,
                                .join = gfx::Paint::Join::round});
    }
  }
}

void leaf_icon(gfx::Canvas& canvas, gfx::Point at, float scale) {
  const auto point = [&](float x, float y) {
    return gfx::Point{at.x + (x * scale), at.y + (y * scale)};
  };
  gfx::Path path;
  path.move_to(point(-10, 8));
  path.cubic_to(point(-6, 4), point(-11, -7), point(11, -11));
  path.cubic_to(point(6, -2), point(12, 8), point(-10, 8));
  path.close();
  canvas.fill_path(path, {.color = hex(0x92AA5A)});
  canvas.stroke_path(path, {.color = hex(0x24513A), .stroke_width = scale});
  path.clear();
  path.move_to(point(-11, 10));
  path.cubic_to(point(-7, 4), point(-3, -2), point(8, -8));
  path.move_to(point(-3, 1));
  path.line_to(point(-3, -3));
  path.move_to(point(-4, 3));
  path.line_to(point(3, 2));
  canvas.stroke_path(path, {.color = hex(0xF9E5A1), .stroke_width = scale});
}
}  // namespace

void motif(gfx::Canvas& canvas, Motif part, Placement place) {
  paint(canvas, ornaments.at(static_cast<std::size_t>(part)), place);
}

void flower(gfx::Canvas& canvas, TreeFlower part, gfx::Point at, float scale) {
  constexpr std::array flowers{art::poppy, art::iris, art::lily,
                               art::cornflower, art::sunflower};
  const auto index = static_cast<std::size_t>(part);
  if (index == 0 || index > flowers.size()) {
    leaf_icon(canvas, at, scale);
    return;
  }
  paint(canvas, flowers.at(index - 1), {.at = at, .x = scale, .y = scale});
}
}  // namespace jugendstillook::details::tree
