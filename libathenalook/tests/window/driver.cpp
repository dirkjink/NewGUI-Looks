// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libathenalook/athena_look.hpp>

#include <gtest/gtest.h>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/skia_backend.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/test/image.hpp>
#include <libngui/test/render.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/window_defs.hpp>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <set>
#include <utility>

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  auto frame = athenalook::create_athena_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Athena");
  return frame;
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(AthenaWindowTest, PutsItsButtonsAsTwm) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect(), region_at() and resize_areas().
  // Success criteria: the button that minimizes at the left; at the right the
  //   one that resizes at the end, then close and maximize; squares of 16 in a
  //   title of 22, with a line of 2 below it and a frame of 2 around; every
  //   part answers to a click in its middle.
  // Why it matters: it is twm's order; users find the buttons without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{11, -13}));
  EXPECT_EQ(middle(frame->button_rect(Region::zoom_button)),
            (gfx::Point{251, -13}));
  EXPECT_EQ(middle(frame->button_rect(Region::close_button)),
            (gfx::Point{270, -13}));
  EXPECT_EQ(frame->resize_areas().front().region, Region::right_top_corner);
  EXPECT_EQ(middle(frame->resize_areas().front().rect), (gfx::Point{289, -13}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -24, 300, -2}));
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-2, -26, 302, 202}));
  EXPECT_EQ(frame->region_at({11, -13}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({251, -13}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({270, -13}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -13}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(AthenaWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be resized and one that cannot be
  //   closed.
  // Success criteria: the first has no button that resizes, and close takes its
  //   place at the end; in the second maximize takes the place of close.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_EQ(middle(fixed->button_rect(Region::close_button)),
            (gfx::Point{289, -13}));
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(middle(open->button_rect(Region::zoom_button)),
            (gfx::Point{270, -13}));
}

TEST(AthenaWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the frame but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-2, -2, 302, 202}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(AthenaWindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: every point of the frame resizes, by the corner within 20
  //   of it, and so does twm's button for it, by the right top corner; the
  //   areas lie in the frame's bounds and in none of the other buttons or the
  //   content; none for a fixed window.
  // Why it matters: an area over the close button would resize instead of
  //   close, one over the content would take the application's clicks.
  for (const gfx::Size size : {gfx::Size{300, 200}, gfx::Size{4, 3}}) {
    SCOPED_TRACE(size.w);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_content_size(size);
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
    if (frame->resize_rect().contains(where)) {
      return Region::right_bottom_corner;
    }
    for (const look::WindowDecorator::ResizeArea& area :
         frame->resize_areas()) {
      if (area.rect.contains(where)) {
        return area.region;
      }
    }
    return Region::none;
  };
  EXPECT_EQ(region_at({-1, -25}), Region::left_top_corner);
  EXPECT_EQ(region_at({15, -25}), Region::left_top_corner);
  EXPECT_EQ(region_at({-1, -10}), Region::left_top_corner);
  EXPECT_EQ(region_at({150, -25}), Region::top_border);
  EXPECT_EQ(region_at({295, -25}), Region::right_top_corner);
  EXPECT_EQ(region_at({289, -13}), Region::right_top_corner);
  EXPECT_EQ(region_at({-1, 100}), Region::left_border);
  EXPECT_EQ(region_at({301, 100}), Region::right_border);
  EXPECT_EQ(region_at({150, 201}), Region::bottom_border);
  EXPECT_EQ(region_at({-1, 195}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({290, 201}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({301, 201}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({301, 190}), Region::right_bottom_corner);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
}

test::Image drawn(look::WindowDecorator& frame) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  const look::Palette palette = athenalook::athena_palette(false);
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text::TextSystem::get_default(),
                            .scale = 1};
  frame.draw(context);
  gfx::SkiaBackend backend;
  auto image = test::render_to_image(backend, *canvas.finish());
  EXPECT_TRUE(image.has_value());
  return image.has_value() ? *std::move(image) : test::Image{};
}

bool is_near(const test::Rgba8& pixel, std::uint32_t color) {
  constexpr int tolerance = 2;
  const auto channel = [color](unsigned shift) {
    return static_cast<int>((color >> shift) & 0xFFU);
  };
  return std::abs(pixel.r - channel(16)) <= tolerance &&
         std::abs(pixel.g - channel(8)) <= tolerance &&
         std::abs(pixel.b - channel(0)) <= tolerance;
}

TEST(AthenaWindowTest, DrawsTheFrameOfTwm) {
  // What is tested: the frame of a window with and without the focus, rendered:
  //   its edges, the title, the line below it, the pattern and the content.
  // Success criteria: the measured colors: slate gray with the focus and gray
  //   without it around a green blue title; the pattern, light gray and green
  //   blue in turns, only with the focus; the content is left untouched.
  // Why it matters: the pattern is what tells the active window; drawing into
  //   the content would cover the application.
  for (const bool focus : {true, false}) {
    SCOPED_TRACE(focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(focus);
    const gfx::Rect bounds = frame->bounds();
    const test::Image image = drawn(*frame);
    const auto at = [&](float x, float y) {
      return image.at(static_cast<std::int32_t>(x - bounds.x0),
                      static_cast<std::int32_t>(y - bounds.y0));
    };
    const std::uint32_t border = focus ? 0x708090 : 0x808080;
    EXPECT_TRUE(is_near(at(-2, 100), border));
    EXPECT_TRUE(is_near(at(-1, 100), border));
    EXPECT_TRUE(is_near(at(301, 100), border));
    EXPECT_TRUE(is_near(at(150, 201), border));
    EXPECT_TRUE(is_near(at(150, -25), border));
    EXPECT_TRUE(is_near(at(150, -1), border));
    EXPECT_TRUE(is_near(at(150, -24), 0x22AA99));
    EXPECT_TRUE(is_near(at(150, -3), 0x22AA99));
    EXPECT_TRUE(is_near(at(150, -13), focus ? 0x7EC2B9 : 0x22AA99));
    EXPECT_TRUE(is_near(at(3, -13), 0xD9D9D9));
    EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
  }
}

TEST(AthenaWindowTest, FillsThePressedButton) {
  // What is tested: the three buttons at rest and pressed: their border, their
  //   surface and how many pixels their signs have.
  // Success criteria: a light border on the title's green blue; filled with the
  //   border's color when pressed; three different signs.
  // Why it matters: the filling is the only answer to the click, the sign is
  //   what tells the buttons apart.
  std::set<int> signs;
  for (const Region button :
       {Region::minimize_button, Region::close_button, Region::zoom_button}) {
    SCOPED_TRACE(static_cast<int>(button));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect bounds = frame->bounds();
    const gfx::Rect area = frame->button_rect(button);
    const auto at = [&](const test::Image& image, int x, int y) {
      return image.at(static_cast<std::int32_t>(area.x0 - bounds.x0) + x,
                      static_cast<std::int32_t>(area.y0 - bounds.y0) + y);
    };
    const test::Image rest = drawn(*frame);
    EXPECT_TRUE(is_near(at(rest, 8, 0), 0xD9D9D9));
    EXPECT_TRUE(is_near(at(rest, 2, 2), 0x22AA99));
    int light = 0;
    for (int y = 1; y < 15; y++) {
      for (int x = 1; x < 15; x++) {
        light += is_near(at(rest, x, y), 0xD9D9D9) ? 1 : 0;
      }
    }
    EXPECT_GT(light, 4);
    signs.insert(light);
    frame->set_pressed(button, true);
    EXPECT_TRUE(is_near(at(drawn(*frame), 2, 2), 0xD9D9D9));
  }
  EXPECT_EQ(signs.size(), 3U);
}

}  // namespace
