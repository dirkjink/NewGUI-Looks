// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenboxlook/openbox_look.hpp>

#include <gtest/gtest.h>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/gfx/skia_backend.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/test/image.hpp>
#include <libngui/test/render.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/window_defs.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {},
                                                  gfx::Size size = {300, 200}) {
  auto frame = openboxlook::create_openbox_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size(size);
  frame->set_focus(true);
  frame->set_title("Openbox");
  return frame;
}

// What the frame must leave as it was
constexpr std::uint32_t outside = 0x404040;

// A pixel of the original's frame around a window of 300 x 150, counted from
// the content.
struct Place {
  std::int32_t x = 0;
  std::int32_t y = 0;
  std::uint32_t color = 0;
};

// With the focus and without it, as measured
const std::vector<Place> active_places{{.x = -1, .y = -17, .color = 0x222222},
                                       {.x = 300, .y = -17, .color = 0x222222},
                                       {.x = -1, .y = -9, .color = 0x222222},
                                       {.x = 300, .y = -9, .color = 0x222222},
                                       {.x = -1, .y = -1, .color = 0x222222},
                                       {.x = 300, .y = -1, .color = 0x222222},
                                       {.x = -1, .y = 75, .color = 0x222222},
                                       {.x = 300, .y = 75, .color = 0x222222},
                                       {.x = -1, .y = 150, .color = 0x222222},
                                       {.x = 300, .y = 150, .color = 0x222222},
                                       {.x = -1, .y = 152, .color = 0x222222},
                                       {.x = 300, .y = 152, .color = 0x222222},
                                       {.x = -1, .y = 154, .color = 0x222222},
                                       {.x = 300, .y = 154, .color = 0x222222},
                                       {.x = 150, .y = -17, .color = 0x222222},
                                       {.x = 150, .y = -1, .color = 0x222222},
                                       {.x = 150, .y = 154, .color = 0x222222},
                                       {.x = 30, .y = -1, .color = 0x222222},
                                       {.x = 30, .y = -16, .color = 0x6375CE},
                                       {.x = 30, .y = -15, .color = 0x6273CC},
                                       {.x = 30, .y = -14, .color = 0x6071C8},
                                       {.x = 30, .y = -13, .color = 0x5E6FC4},
                                       {.x = 30, .y = -12, .color = 0x5D6CC0},
                                       {.x = 30, .y = -11, .color = 0x5B6ABC},
                                       {.x = 30, .y = -10, .color = 0x5967B8},
                                       {.x = 30, .y = -9, .color = 0x5865B4},
                                       {.x = 30, .y = -8, .color = 0x5663B1},
                                       {.x = 30, .y = -7, .color = 0x5460AD},
                                       {.x = 30, .y = -6, .color = 0x535EA9},
                                       {.x = 30, .y = -5, .color = 0x515BA5},
                                       {.x = 30, .y = -4, .color = 0x4F59A1},
                                       {.x = 30, .y = -3, .color = 0x4E579D},
                                       {.x = 30, .y = -2, .color = 0x4C5499},
                                       {.x = 260, .y = -16, .color = 0x6375CE},
                                       {.x = 260, .y = -14, .color = 0x6071C8},
                                       {.x = 260, .y = -9, .color = 0x5865B4},
                                       {.x = 260, .y = -4, .color = 0x4F59A1},
                                       {.x = 260, .y = -2, .color = 0x4C5499},
                                       {.x = 261, .y = -16, .color = 0x6375CE},
                                       {.x = 261, .y = -14, .color = 0x6071C8},
                                       {.x = 261, .y = -9, .color = 0x5865B4},
                                       {.x = 261, .y = -4, .color = 0x4F59A1},
                                       {.x = 261, .y = -2, .color = 0x4C5499},
                                       {.x = 262, .y = -16, .color = 0x6375CE},
                                       {.x = 262, .y = -14, .color = 0x6071C8},
                                       {.x = 262, .y = -9, .color = 0x5865B4},
                                       {.x = 262, .y = -4, .color = 0x4F59A1},
                                       {.x = 262, .y = -2, .color = 0x4C5499},
                                       {.x = 263, .y = -16, .color = 0x6375CE},
                                       {.x = 263, .y = -14, .color = 0x6071C8},
                                       {.x = 263, .y = -9, .color = 0x5865B4},
                                       {.x = 263, .y = -4, .color = 0x4F59A1},
                                       {.x = 263, .y = -2, .color = 0x4C5499},
                                       {.x = 271, .y = -16, .color = 0x6375CE},
                                       {.x = 271, .y = -14, .color = 0x6071C8},
                                       {.x = 271, .y = -9, .color = 0x5865B4},
                                       {.x = 271, .y = -4, .color = 0x4F59A1},
                                       {.x = 271, .y = -2, .color = 0x4C5499},
                                       {.x = 272, .y = -16, .color = 0x6375CE},
                                       {.x = 272, .y = -14, .color = 0x6071C8},
                                       {.x = 272, .y = -9, .color = 0x5865B4},
                                       {.x = 272, .y = -4, .color = 0x4F59A1},
                                       {.x = 272, .y = -2, .color = 0x4C5499},
                                       {.x = 273, .y = -16, .color = 0x6375CE},
                                       {.x = 273, .y = -14, .color = 0x6071C8},
                                       {.x = 273, .y = -9, .color = 0x5865B4},
                                       {.x = 273, .y = -4, .color = 0x4F59A1},
                                       {.x = 273, .y = -2, .color = 0x4C5499},
                                       {.x = 275, .y = -16, .color = 0x6375CE},
                                       {.x = 275, .y = -14, .color = 0x6071C8},
                                       {.x = 275, .y = -9, .color = 0x5865B4},
                                       {.x = 275, .y = -4, .color = 0x4F59A1},
                                       {.x = 275, .y = -2, .color = 0x4C5499},
                                       {.x = 285, .y = -16, .color = 0x6375CE},
                                       {.x = 285, .y = -14, .color = 0x6071C8},
                                       {.x = 285, .y = -9, .color = 0x5865B4},
                                       {.x = 285, .y = -4, .color = 0x4F59A1},
                                       {.x = 285, .y = -2, .color = 0x4C5499},
                                       {.x = 288, .y = -16, .color = 0x6375CE},
                                       {.x = 288, .y = -14, .color = 0x6071C8},
                                       {.x = 288, .y = -9, .color = 0x5865B4},
                                       {.x = 288, .y = -4, .color = 0x4F59A1},
                                       {.x = 288, .y = -2, .color = 0x4C5499},
                                       {.x = 298, .y = -16, .color = 0x6375CE},
                                       {.x = 298, .y = -14, .color = 0x6071C8},
                                       {.x = 298, .y = -9, .color = 0x5865B4},
                                       {.x = 298, .y = -4, .color = 0x4F59A1},
                                       {.x = 298, .y = -2, .color = 0x4C5499},
                                       {.x = 299, .y = -16, .color = 0x6375CE},
                                       {.x = 299, .y = -14, .color = 0x6071C8},
                                       {.x = 299, .y = -9, .color = 0x5865B4},
                                       {.x = 299, .y = -4, .color = 0x4F59A1},
                                       {.x = 299, .y = -2, .color = 0x4C5499},
                                       {.x = 0, .y = 150, .color = 0x222222},
                                       {.x = 0, .y = 151, .color = 0x6375CE},
                                       {.x = 0, .y = 152, .color = 0x5E6FC4},
                                       {.x = 0, .y = 153, .color = 0x5663B1},
                                       {.x = 21, .y = 150, .color = 0x222222},
                                       {.x = 21, .y = 151, .color = 0x6375CE},
                                       {.x = 21, .y = 152, .color = 0x5E6FC4},
                                       {.x = 21, .y = 153, .color = 0x5663B1},
                                       {.x = 22, .y = 150, .color = 0x222222},
                                       {.x = 22, .y = 151, .color = 0x222222},
                                       {.x = 22, .y = 152, .color = 0x222222},
                                       {.x = 22, .y = 153, .color = 0x222222},
                                       {.x = 23, .y = 150, .color = 0x222222},
                                       {.x = 23, .y = 151, .color = 0x6375CE},
                                       {.x = 23, .y = 152, .color = 0x5E6FC4},
                                       {.x = 23, .y = 153, .color = 0x5663B1},
                                       {.x = 150, .y = 150, .color = 0x222222},
                                       {.x = 150, .y = 151, .color = 0x6375CE},
                                       {.x = 150, .y = 152, .color = 0x5E6FC4},
                                       {.x = 150, .y = 153, .color = 0x5663B1},
                                       {.x = 276, .y = 150, .color = 0x222222},
                                       {.x = 276, .y = 151, .color = 0x6375CE},
                                       {.x = 276, .y = 152, .color = 0x5E6FC4},
                                       {.x = 276, .y = 153, .color = 0x5663B1},
                                       {.x = 277, .y = 150, .color = 0x222222},
                                       {.x = 277, .y = 151, .color = 0x222222},
                                       {.x = 277, .y = 152, .color = 0x222222},
                                       {.x = 277, .y = 153, .color = 0x222222},
                                       {.x = 278, .y = 150, .color = 0x222222},
                                       {.x = 278, .y = 151, .color = 0x6375CE},
                                       {.x = 278, .y = 152, .color = 0x5E6FC4},
                                       {.x = 278, .y = 153, .color = 0x5663B1},
                                       {.x = 299, .y = 150, .color = 0x222222},
                                       {.x = 299, .y = 151, .color = 0x6375CE},
                                       {.x = 299, .y = 152, .color = 0x5E6FC4},
                                       {.x = 299, .y = 153, .color = 0x5663B1}};
const std::vector<Place> inactive_places{
    {.x = -1, .y = -17, .color = 0x222222},
    {.x = 300, .y = -17, .color = 0x222222},
    {.x = -1, .y = -9, .color = 0x222222},
    {.x = 300, .y = -9, .color = 0x222222},
    {.x = -1, .y = -1, .color = 0x222222},
    {.x = 300, .y = -1, .color = 0x222222},
    {.x = -1, .y = 75, .color = 0x222222},
    {.x = 300, .y = 75, .color = 0x222222},
    {.x = -1, .y = 150, .color = 0x222222},
    {.x = 300, .y = 150, .color = 0x222222},
    {.x = -1, .y = 152, .color = 0x222222},
    {.x = 300, .y = 152, .color = 0x222222},
    {.x = -1, .y = 154, .color = 0x222222},
    {.x = 300, .y = 154, .color = 0x222222},
    {.x = 150, .y = -17, .color = 0x222222},
    {.x = 150, .y = -1, .color = 0x222222},
    {.x = 150, .y = 154, .color = 0x222222},
    {.x = 30, .y = -1, .color = 0x222222},
    {.x = 30, .y = -16, .color = 0xE1E1E1},
    {.x = 30, .y = -15, .color = 0xDFDEDF},
    {.x = 30, .y = -14, .color = 0xDBDADB},
    {.x = 30, .y = -13, .color = 0xD7D6D7},
    {.x = 30, .y = -12, .color = 0xD3D2D3},
    {.x = 30, .y = -11, .color = 0xCFCECF},
    {.x = 30, .y = -10, .color = 0xCBC9CB},
    {.x = 30, .y = -9, .color = 0xC7C5C7},
    {.x = 30, .y = -8, .color = 0xC3C1C3},
    {.x = 30, .y = -7, .color = 0xBFBDBF},
    {.x = 30, .y = -6, .color = 0xBBB9BB},
    {.x = 30, .y = -5, .color = 0xB7B4B7},
    {.x = 30, .y = -4, .color = 0xB3B0B3},
    {.x = 30, .y = -3, .color = 0xAFACAF},
    {.x = 30, .y = -2, .color = 0xABA8AB},
    {.x = 260, .y = -16, .color = 0xE1E1E1},
    {.x = 260, .y = -14, .color = 0xDBDADB},
    {.x = 260, .y = -9, .color = 0xC7C5C7},
    {.x = 260, .y = -4, .color = 0xB3B0B3},
    {.x = 260, .y = -2, .color = 0xABA8AB},
    {.x = 261, .y = -16, .color = 0xE1E1E1},
    {.x = 261, .y = -14, .color = 0xDBDADB},
    {.x = 261, .y = -9, .color = 0xC7C5C7},
    {.x = 261, .y = -4, .color = 0xB3B0B3},
    {.x = 261, .y = -2, .color = 0xABA8AB},
    {.x = 262, .y = -16, .color = 0xE1E1E1},
    {.x = 262, .y = -14, .color = 0xDBDADB},
    {.x = 262, .y = -9, .color = 0xC7C5C7},
    {.x = 262, .y = -4, .color = 0xB3B0B3},
    {.x = 262, .y = -2, .color = 0xABA8AB},
    {.x = 263, .y = -16, .color = 0xE1E1E1},
    {.x = 263, .y = -14, .color = 0xDBDADB},
    {.x = 263, .y = -9, .color = 0xC7C5C7},
    {.x = 263, .y = -4, .color = 0xB3B0B3},
    {.x = 263, .y = -2, .color = 0xABA8AB},
    {.x = 271, .y = -16, .color = 0xE1E1E1},
    {.x = 271, .y = -14, .color = 0xDBDADB},
    {.x = 271, .y = -9, .color = 0xC7C5C7},
    {.x = 271, .y = -4, .color = 0xB3B0B3},
    {.x = 271, .y = -2, .color = 0xABA8AB},
    {.x = 272, .y = -16, .color = 0xE1E1E1},
    {.x = 272, .y = -14, .color = 0xDBDADB},
    {.x = 272, .y = -9, .color = 0xC7C5C7},
    {.x = 272, .y = -4, .color = 0xB3B0B3},
    {.x = 272, .y = -2, .color = 0xABA8AB},
    {.x = 273, .y = -16, .color = 0xE1E1E1},
    {.x = 273, .y = -14, .color = 0xDBDADB},
    {.x = 273, .y = -9, .color = 0xC7C5C7},
    {.x = 273, .y = -4, .color = 0xB3B0B3},
    {.x = 273, .y = -2, .color = 0xABA8AB},
    {.x = 275, .y = -16, .color = 0xE1E1E1},
    {.x = 275, .y = -14, .color = 0xDBDADB},
    {.x = 275, .y = -9, .color = 0xC7C5C7},
    {.x = 275, .y = -4, .color = 0xB3B0B3},
    {.x = 275, .y = -2, .color = 0xABA8AB},
    {.x = 285, .y = -16, .color = 0xE1E1E1},
    {.x = 285, .y = -14, .color = 0xDBDADB},
    {.x = 285, .y = -9, .color = 0xC7C5C7},
    {.x = 285, .y = -4, .color = 0xB3B0B3},
    {.x = 285, .y = -2, .color = 0xABA8AB},
    {.x = 288, .y = -16, .color = 0xE1E1E1},
    {.x = 288, .y = -14, .color = 0xDBDADB},
    {.x = 288, .y = -9, .color = 0xC7C5C7},
    {.x = 288, .y = -4, .color = 0xB3B0B3},
    {.x = 288, .y = -2, .color = 0xABA8AB},
    {.x = 298, .y = -16, .color = 0xE1E1E1},
    {.x = 298, .y = -14, .color = 0xDBDADB},
    {.x = 298, .y = -9, .color = 0xC7C5C7},
    {.x = 298, .y = -4, .color = 0xB3B0B3},
    {.x = 298, .y = -2, .color = 0xABA8AB},
    {.x = 299, .y = -16, .color = 0xE1E1E1},
    {.x = 299, .y = -14, .color = 0xDBDADB},
    {.x = 299, .y = -9, .color = 0xC7C5C7},
    {.x = 299, .y = -4, .color = 0xB3B0B3},
    {.x = 299, .y = -2, .color = 0xABA8AB},
    {.x = 0, .y = 150, .color = 0x222222},
    {.x = 0, .y = 151, .color = 0xE6E6E6},
    {.x = 0, .y = 152, .color = 0xE1E1E0},
    {.x = 0, .y = 153, .color = 0xD9D8D6},
    {.x = 21, .y = 150, .color = 0x222222},
    {.x = 21, .y = 151, .color = 0xE6E6E6},
    {.x = 21, .y = 152, .color = 0xE1E1E0},
    {.x = 21, .y = 153, .color = 0xD9D8D6},
    {.x = 22, .y = 150, .color = 0x222222},
    {.x = 22, .y = 151, .color = 0x222222},
    {.x = 22, .y = 152, .color = 0x222222},
    {.x = 22, .y = 153, .color = 0x222222},
    {.x = 23, .y = 150, .color = 0x222222},
    {.x = 23, .y = 151, .color = 0xE6E6E6},
    {.x = 23, .y = 152, .color = 0xE1E1E0},
    {.x = 23, .y = 153, .color = 0xD9D8D6},
    {.x = 150, .y = 150, .color = 0x222222},
    {.x = 150, .y = 151, .color = 0xE6E6E6},
    {.x = 150, .y = 152, .color = 0xE1E1E0},
    {.x = 150, .y = 153, .color = 0xD9D8D6},
    {.x = 276, .y = 150, .color = 0x222222},
    {.x = 276, .y = 151, .color = 0xE6E6E6},
    {.x = 276, .y = 152, .color = 0xE1E1E0},
    {.x = 276, .y = 153, .color = 0xD9D8D6},
    {.x = 277, .y = 150, .color = 0x222222},
    {.x = 277, .y = 151, .color = 0x222222},
    {.x = 277, .y = 152, .color = 0x222222},
    {.x = 277, .y = 153, .color = 0x222222},
    {.x = 278, .y = 150, .color = 0x222222},
    {.x = 278, .y = 151, .color = 0xE6E6E6},
    {.x = 278, .y = 152, .color = 0xE1E1E0},
    {.x = 278, .y = 153, .color = 0xD9D8D6},
    {.x = 299, .y = 150, .color = 0x222222},
    {.x = 299, .y = 151, .color = 0xE6E6E6},
    {.x = 299, .y = 152, .color = 0xE1E1E0},
    {.x = 299, .y = 153, .color = 0xD9D8D6}};

test::Image drawn(
    look::WindowDecorator& frame,
    const look::Palette& palette = openboxlook::openbox_palette(false)) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text::TextSystem::get_default(),
                            .scale = 1};
  constexpr float gray = 64.0F / 255;
  canvas.fill_rect(frame.bounds(), {.color = gfx::Color{gray, gray, gray, 1}});
  frame.draw(context);
  gfx::SkiaBackend backend;
  auto image = test::render_to_image(backend, *canvas.finish());
  EXPECT_TRUE(image.has_value());
  return image.has_value() ? *std::move(image) : test::Image{};
}

bool is_near(const test::Rgba8& pixel, std::uint32_t color) {
  constexpr int tolerance = 3;
  const auto channel = [color](unsigned shift) {
    return static_cast<int>((color >> shift) & 0xFFU);
  };
  return std::abs(pixel.r - channel(16)) <= tolerance &&
         std::abs(pixel.g - channel(8)) <= tolerance &&
         std::abs(pixel.b - channel(0)) <= tolerance;
}

// The pixel of \a image at (x, y), counted from the content of \a frame.
test::Rgba8 pixel_at(const test::Image& image,
                     const look::WindowDecorator& frame, std::int32_t x,
                     std::int32_t y) {
  const gfx::Rect bounds = frame.bounds();
  return image.at(x - static_cast<std::int32_t>(bounds.x0),
                  y - static_cast<std::int32_t>(bounds.y0));
}

// The pixels of a button that have \a color, as '#'.
std::string sign(const test::Image& image, const look::WindowDecorator& frame,
                 Region button, std::uint32_t color) {
  const auto left = static_cast<std::int32_t>(frame.button_rect(button).x0);
  std::string rows;
  for (std::int32_t y = -14; y < -3; y++) {
    for (std::int32_t x = 0; x < 11; x++) {
      rows += is_near(pixel_at(image, frame, left + x, y), color) ? '#' : '.';
    }
    rows += '\n';
  }
  return rows;
}

TEST(OpenboxWindowTest, HasThreeButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: minimize, maximize and close, 11 x 11, two
  //   pixels from each other and from the edges; a line around it all, a title
  //   bar of 15 with a line below it, and below the content a line and a handle
  //   of 3.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-1, -17, 301, 205}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -16, 300, -1}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{261, -14, 272, -3}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{274, -14, 285, -3}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{287, -14, 298, -3}));
  EXPECT_EQ(frame->region_at({266, -9}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({279, -9}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({292, -9}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(OpenboxWindowTest, LeavesOutAMissingButton) {
  // What is tested: a window that cannot be closed, one that cannot be
  //   minimized, and one that cannot be resized.
  // Success criteria: it has no such button, one that cannot be resized none
  //   that maximizes, and those at its left move up.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{287, -14, 298, -3}));
  EXPECT_EQ(open->region_at({266, -9}), Region::title_bar);
  const auto shown =
      make_frame(WindowLook::titled, WindowFlag::not_minimizable);
  EXPECT_TRUE(shown->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(shown->region_at({266, -9}), Region::title_bar);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button),
            (gfx::Rect{274, -14, 285, -3}));
}

TEST(OpenboxWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar, without a border, and one that
  //   cannot be resized.
  // Success criteria: a bordered window has the line and the handle below but
  // no
  //   title bar and no buttons; a window that cannot be resized keeps the
  //   handle, as measured, without the lines that part its ends; one without
  //   border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-1, -1, 301, 205}));
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_EQ(fixed->bounds(), (gfx::Rect{-1, -17, 301, 205}));
  const test::Image image = drawn(*fixed);
  for (std::int32_t x = 0; x < 300; x++) {
    ASSERT_EQ(pixel_at(image, *fixed, x, 202), pixel_at(image, *fixed, 0, 202));
  }
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(OpenboxWindowTest, ResizesByTheHandle) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: the ends of the handle, 22 pixels long, resize in both
  //   directions, its middle moves the window, as in the original, that of a
  //   fixed window from end to end; the areas lie in the frame's bounds and in
  //   none of the buttons or the content; none for a fixed window.
  // Why it matters: an area over the close button would resize instead of
  //   close, one over the content would take the application's clicks.
  for (const gfx::Size size : {gfx::Size{300, 200}, gfx::Size{4, 3}}) {
    SCOPED_TRACE(size.w);
    const auto frame = make_frame(WindowLook::titled, {}, size);
    const gfx::Rect bounds = frame->bounds();
    EXPECT_TRUE(bounds.contains(frame->resize_rect()));
    for (const look::WindowDecorator::ResizeArea& area :
         frame->resize_areas()) {
      if (area.rect.is_empty()) {
        continue;
      }
      EXPECT_TRUE(bounds.contains(area.rect));
      EXPECT_FALSE(area.rect.intersects({0, 0, size.w, size.h}));
      for (const Region button : {Region::close_button, Region::zoom_button,
                                  Region::minimize_button}) {
        EXPECT_FALSE(area.rect.intersects(frame->button_rect(button)));
      }
    }
  }
  const auto frame = make_frame(WindowLook::titled);
  const auto region_at = [&frame](gfx::Point where) {
    for (const look::WindowDecorator::ResizeArea& area :
         frame->resize_areas()) {
      if (area.rect.contains(where)) {
        return area.region;
      }
    }
    return Region::none;
  };
  EXPECT_EQ(region_at({2, 202}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({22, 202}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({24, 202}), Region::none);
  EXPECT_EQ(region_at({275, 202}), Region::none);
  EXPECT_EQ(frame->region_at({24, 202}), Region::bottom_border);
  EXPECT_EQ(frame->region_at({150, 202}), Region::bottom_border);
  EXPECT_EQ(region_at({278, 202}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({300, 204}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({-1, 100}), Region::none);
  EXPECT_EQ(region_at({150, -17}), Region::none);
  EXPECT_TRUE(frame->resize_rect().contains({299, 202}));
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_EQ(fixed->region_at({299, 202}), Region::bottom_border);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
}

TEST(OpenboxWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window of 300 x 150 with and without the
  //   focus, rendered, at places of its lines, its title bar, its buttons and
  //   the handle.
  // Success criteria: the measured colors: blue with the focus and gray
  //   without it, both darker downwards; the content is left untouched.
  // Why it matters: the frame tells the active window, and drawing into the
  //   content would cover the application.
  for (const bool focus : {true, false}) {
    const auto frame = make_frame(WindowLook::titled, {}, {300, 150});
    frame->set_title("");
    frame->set_focus(focus);
    const test::Image image = drawn(*frame);
    for (const Place& place : focus ? active_places : inactive_places) {
      const test::Rgba8 there = pixel_at(image, *frame, place.x, place.y);
      EXPECT_TRUE(is_near(there, place.color))
          << focus << ", " << place.x << ", " << place.y << ": "
          << static_cast<int>(there.r) << ' ' << static_cast<int>(there.g)
          << ' ' << static_cast<int>(there.b);
    }
    for (const auto& [x, y] : {std::pair{0, 0}, std::pair{299, 0},
                               std::pair{0, 149}, std::pair{299, 149}}) {
      EXPECT_TRUE(is_near(pixel_at(image, *frame, x, y), outside));
    }
  }
}

// A font whose letters are all 7 wide.
class SevenWideText : public text::TextSystem {
 public:
  [[nodiscard]] float font_size(text::FontRole /*role*/) const override {
    return 12;
  }
  [[nodiscard]] text::FontHeight height(
      text::FontRole /*role*/) const override {
    return {.ascent = 11, .descent = 3, .leading = 0};
  }
  [[nodiscard]] float string_width(std::string_view text,
                                   text::FontRole /*role*/) const override {
    return 7 * static_cast<float>(text.size());
  }
  [[nodiscard]] std::string truncate(std::string_view text, float width,
                                     text::TruncationMode /*mode*/,
                                     text::FontRole /*role*/) const override {
    return std::string(text.substr(0, static_cast<std::size_t>(width / 7)));
  }
  [[nodiscard]] text::ShapedText shape(std::string_view text,
                                       text::FontRole role) const override {
    text::ShapedText shaped;
    shaped.font = 1;
    shaped.size_px = font_size(role);
    for (std::size_t i = 0; i < text.size(); i++) {
      shaped.glyphs.push_back(1);
      shaped.positions.emplace_back(7 * static_cast<float>(i), 0.0F);
    }
    shaped.advance = string_width(text, role);
    return shaped;
  }
};

TEST(OpenboxWindowTest, WritesTheTitleInTheMiddle) {
  // What is tested: the place and the color of the title, short and too long
  //   for its bar, with and without the focus, in light and in dark colors,
  //   with a font of known width.
  // Success criteria: in the middle of the room beside the buttons; light,
  // white
  //   without the focus; with the focus a dark shadow lies a pixel to the lower
  //   right of it, as measured; a long one is cut and ends before the button
  //   that minimizes.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  const gfx::extension::Caps caps;
  struct Case {
    bool dark = false;
    bool focus = false;
    float shade = 0;
  };
  for (const Case& check :
       {Case{.dark = false, .focus = true, .shade = 242.0F / 255},
        Case{.dark = false, .focus = false, .shade = 1},
        Case{.dark = true, .focus = true, .shade = 242.0F / 255},
        Case{.dark = true, .focus = false, .shade = 197.0F / 255}}) {
    const look::Palette palette = openboxlook::openbox_palette(check.dark);
    for (const std::string& title :
         {std::string("Openbox"), std::string(200, 'x')}) {
      SCOPED_TRACE(testing::Message()
                   << check.dark << ' ' << check.focus << ' ' << title.size());
      const auto frame = make_frame(WindowLook::titled);
      frame->set_focus(check.focus);
      frame->set_title(title);
      gfx::Canvas canvas(frame->bounds());
      look::DrawContext context{.canvas = canvas,
                                .caps = caps,
                                .palette = palette,
                                .text = text,
                                .scale = 1};
      frame->draw(context);
      std::vector<gfx::GlyphRunRecord> runs;
      const gfx::DisplayListRef list = canvas.finish();
      for (const gfx::Op operation : list->ops()) {
        if (operation.code() == gfx::OpCode::draw_glyph_run) {
          runs.push_back(operation.as<gfx::GlyphRunRecord>());
        }
      }
      ASSERT_EQ(runs.size(), check.focus ? 2U : 1U);
      const gfx::GlyphRunRecord& run = runs.back();
      const float end =
          run.origin.x + (7 * static_cast<float>(run.glyph_count));
      EXPECT_NEAR(run.origin.x + end, 261, 7);
      EXPECT_LE(end, 260);
      EXPECT_LT(run.origin.y, -3);
      EXPECT_GT(run.origin.y, -16 + 9);
      EXPECT_NEAR(run.color.g, check.shade, 0.01F);
      if (check.focus) {
        const gfx::GlyphRunRecord& shadow = runs.front();
        EXPECT_EQ(shadow.origin,
                  (gfx::Point{run.origin.x + 1, run.origin.y + 1}));
        EXPECT_EQ(shadow.color.g, 0);
        EXPECT_NEAR(shadow.color.a, 0.75F, 0.01F);
      }
    }
  }
}

TEST(OpenboxWindowTest, ButtonsAnswerToAPress) {
  // What is tested: the three buttons at rest, under the mouse and pressed, and
  //   their signs on a yellow title bar.
  // Success criteria: the measured pixels: a light sign of 7 x 7 and nothing
  //   else; pressed a darker blue with a dark edge above and at the left and a
  //   light one on the other sides, also in a window without the focus, and the
  //   sign stays where it is; the mouse alone changes nothing; on yellow the
  //   signs are black.
  // Why it matters: it is the only answer to the click, the sign is what tells
  //   the buttons apart.
  struct Button {
    Region region;
    std::string sign;
  };
  const std::vector<Button> buttons{{.region = Region::minimize_button,
                                     .sign = "...........\n"
                                             "...........\n"
                                             "...........\n"
                                             "...........\n"
                                             "...........\n"
                                             "...........\n"
                                             "..#######..\n"
                                             "..#######..\n"
                                             "..#######..\n"
                                             "...........\n"
                                             "...........\n"},
                                    {.region = Region::zoom_button,
                                     .sign = "...........\n"
                                             "...........\n"
                                             "..#######..\n"
                                             "..#######..\n"
                                             "..#######..\n"
                                             "..#.....#..\n"
                                             "..#.....#..\n"
                                             "..#.....#..\n"
                                             "..#######..\n"
                                             "...........\n"
                                             "...........\n"},
                                    {.region = Region::close_button,
                                     .sign = "...........\n"
                                             "...........\n"
                                             "..##...##..\n"
                                             "..###.###..\n"
                                             "...#####...\n"
                                             "....###....\n"
                                             "...#####...\n"
                                             "..###.###..\n"
                                             "..##...##..\n"
                                             "...........\n"
                                             "...........\n"}};
  const std::string dark_line =
      "###########\n"
      "#..........\n"
      "#..........\n"
      "#..........\n"
      "#..........\n"
      "#..........\n"
      "#..........\n"
      "#..........\n"
      "#..........\n"
      "#..........\n"
      "#..........\n";
  const std::string light_line =
      "...........\n"
      "..........#\n"
      "..........#\n"
      "..........#\n"
      "..........#\n"
      "..........#\n"
      "..........#\n"
      "..........#\n"
      "..........#\n"
      "..........#\n"
      ".##########\n";
  constexpr std::uint32_t light = 0xF2F2F9;
  const look::Palette yellow =
      openboxlook::openbox_palette(false, gfx::Color{1, 0.88F, 0, 1});
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, light), button.sign);
    EXPECT_EQ(sign(drawn(*frame, yellow), *frame, button.region, 0x000000),
              button.sign);
    frame->set_hover(button.region);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, light), button.sign);
    frame->set_pressed(button.region, true);
    const test::Image held = drawn(*frame);
    EXPECT_EQ(sign(held, *frame, button.region, light), button.sign);
    EXPECT_EQ(sign(held, *frame, button.region, 0x39427C), dark_line);
    EXPECT_EQ(sign(held, *frame, button.region, 0x7285F9), light_line);
    frame->set_focus(false);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, light), button.sign);
    frame->set_pressed(button.region, false);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, 0xFFFFFF),
              button.sign);
  }
}

}  // namespace
