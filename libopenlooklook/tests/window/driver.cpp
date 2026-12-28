// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenlooklook/open_look_look.hpp>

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
#include <utility>
#include <vector>

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  auto frame = openlooklook::create_open_look_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Open");
  return frame;
}

TEST(OpenLookWindowTest, PutsTheButtonsAtBothEnds) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at(); the same of one
  //   that cannot be resized and of a floating one.
  // Success criteria: the measured places: a frame of 5, a title bar of 22 with
  //   the button that minimizes at its left end, the pushpin beside it, and the
  //   button that maximizes at the right end; the floating window has a title
  //   bar of 18 with the pushpin alone.
  // Why it matters: users find the buttons without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -22, 300, 0}));
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-5, -27, 305, 205}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{0, -22, 22, -2}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{22, -22, 44, -2}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{278, -22, 300, -2}));
  EXPECT_EQ(frame->region_at({10, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({32, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({290, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);

  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            frame->bounds());

  const auto floating = make_frame(WindowLook::floating);
  EXPECT_EQ(floating->title_bar_rect(), (gfx::Rect{0, -18, 300, 0}));
  EXPECT_EQ(floating->button_rect(Region::close_button),
            (gfx::Rect{0, -18, 22, -2}));
  EXPECT_TRUE(floating->button_rect(Region::zoom_button).is_empty());
  EXPECT_TRUE(floating->button_rect(Region::minimize_button).is_empty());
}

TEST(OpenLookWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the frame but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-5, -5, 305, 205}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(OpenLookWindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: every point of the frame resizes, by the corner within 22
  //   of it; the areas lie in the footprint's bounds and in none of the
  //   buttons, the title or the content; none for a fixed window.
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
      EXPECT_FALSE(area.rect.intersects(frame->title_bar_rect()));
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
  EXPECT_EQ(region_at({-3, -25}), Region::left_top_corner);
  EXPECT_EQ(region_at({15, -25}), Region::left_top_corner);
  EXPECT_EQ(region_at({-3, -7}), Region::left_top_corner);
  EXPECT_EQ(region_at({150, -25}), Region::top_border);
  EXPECT_EQ(region_at({290, -25}), Region::right_top_corner);
  EXPECT_EQ(region_at({-3, 100}), Region::left_border);
  EXPECT_EQ(region_at({302, 100}), Region::right_border);
  EXPECT_EQ(region_at({150, 202}), Region::bottom_border);
  EXPECT_EQ(region_at({-3, 195}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({290, 202}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({302, 202}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({302, 190}), Region::right_bottom_corner);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
}

test::Image drawn(look::WindowDecorator& frame) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  const look::Palette palette = openlooklook::open_look_palette(false);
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

// How many pixels of \a area of the window have \a color in \a image.
int count_in(const test::Image& image, const look::WindowDecorator& frame,
             const gfx::Rect& area, std::uint32_t color) {
  const gfx::Rect bounds = frame.bounds();
  const auto x0 = static_cast<std::int32_t>(area.x0 - bounds.x0);
  const auto y0 = static_cast<std::int32_t>(area.y0 - bounds.y0);
  const auto width = static_cast<std::int32_t>(area.width());
  const auto height = static_cast<std::int32_t>(area.height());
  int count = 0;
  for (std::int32_t y = 0; y < height; y++) {
    for (std::int32_t x = 0; x < width; x++) {
      count += is_near(image.at(x0 + x, y0 + y), color) ? 1 : 0;
    }
  }
  return count;
}

// The pixel of \a image, which shows \a frame, at \a x and \a y of the window.
test::Rgba8 pixel_at(const test::Image& image,
                     const look::WindowDecorator& frame, float x, float y) {
  const gfx::Rect bounds = frame.bounds();
  return image.at(static_cast<std::int32_t>(x - bounds.x0),
                  static_cast<std::int32_t>(y - bounds.y0));
}

TEST(OpenLookWindowTest, DrawsTheFrameOfOpenLook) {
  // What is tested: the frame of a window with and without the focus, rendered:
  //   its line, its corners, the title bar, and the content; the corners of one
  //   that cannot be resized.
  // Success criteria: the measured colors: a black line around it, 3 wide with
  //   the focus and 2 without; raised corners 11 long, none without resizing;
  //   with the focus carved lines above and below the title; a carved line
  //   below the title bar; the content is left untouched.
  // Why it matters: these lines are what tells the active window; drawing into
  //   the content would cover the application.
  for (const bool focus : {true, false}) {
    SCOPED_TRACE(focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(focus);
    const test::Image image = drawn(*frame);
    const auto at = [&](float x, float y) {
      return pixel_at(image, *frame, x, y);
    };
    EXPECT_TRUE(is_near(at(-5, 100), 0x000000));
    EXPECT_TRUE(is_near(at(-4, 100), 0x000000));
    EXPECT_TRUE(is_near(at(-3, 100), focus ? 0x000000 : 0xCCCCCC));
    EXPECT_TRUE(is_near(at(-2, 100), 0xCCCCCC));
    EXPECT_TRUE(is_near(at(301, 100), 0xCCCCCC));
    EXPECT_TRUE(is_near(at(302, 100), focus ? 0x000000 : 0xCCCCCC));
    EXPECT_TRUE(is_near(at(304, 100), 0x000000));
    EXPECT_TRUE(is_near(at(150, 204), 0x000000));
    // the corner reaches from -5 to 6
    EXPECT_TRUE(is_near(at(4, -27), 0xF4F4F4));
    EXPECT_TRUE(is_near(at(6, -27), 0x000000));
    EXPECT_TRUE(is_near(at(-5, -20), 0xF4F4F4));
    EXPECT_TRUE(is_near(at(-1, -27), 0xF4F4F4));
    EXPECT_TRUE(is_near(at(-1, -26), 0xCCCCCC));
    EXPECT_TRUE(is_near(at(-1, -23), 0x666666));
    EXPECT_TRUE(is_near(at(300, 204), 0x666666));
    EXPECT_TRUE(is_near(at(300, 203), 0xCCCCCC));
    EXPECT_TRUE(is_near(at(300, 200), 0xF4F4F4));
    // the lines above and below the title
    EXPECT_TRUE(is_near(at(150, -22), focus ? 0xF4F4F4 : 0xCCCCCC));
    EXPECT_TRUE(is_near(at(150, -21), focus ? 0x666666 : 0xCCCCCC));
    EXPECT_TRUE(is_near(at(150, -5), focus ? 0xF4F4F4 : 0xCCCCCC));
    EXPECT_TRUE(is_near(at(150, -4), focus ? 0x666666 : 0xCCCCCC));
    EXPECT_TRUE(is_near(at(150, -2), 0x666666));
    EXPECT_TRUE(is_near(at(150, -1), 0xF4F4F4));
    EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
  }
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(is_near(pixel_at(drawn(*fixed), *fixed, 4, -27), 0x000000));
}

TEST(OpenLookWindowTest, AnswersThePressedButton) {
  // What is tested: the three buttons at rest and pressed, and the number of
  //   dark pixels of their signs.
  // Success criteria: the boxes are raised at rest and sunken when pressed; the
  //   pushpin is stuck in at rest and lies on its side when pressed; no two
  //   have the same sign.
  // Why it matters: this is the only answer to the click, the sign is what
  //   tells the buttons apart.
  std::vector<int> signs;
  for (const Region button :
       {Region::minimize_button, Region::close_button, Region::zoom_button}) {
    SCOPED_TRACE(static_cast<int>(button));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect area = frame->button_rect(button);
    const test::Image rest = drawn(*frame);
    signs.push_back(count_in(rest, *frame, area, 0x666666));
    frame->set_pressed(button, true);
    const test::Image pressed = drawn(*frame);
    if (button == Region::close_button) {
      // the end of its head, 15 long in the middle of its cell
      EXPECT_TRUE(is_near(pixel_at(rest, *frame, area.x0 + 17, -14), 0xCCCCCC));
      EXPECT_TRUE(
          is_near(pixel_at(pressed, *frame, area.x0 + 17, -14), 0x666666));
    } else {
      EXPECT_TRUE(is_near(pixel_at(rest, *frame, area.x0 + 11, -20), 0xF4F4F4));
      EXPECT_TRUE(
          is_near(pixel_at(pressed, *frame, area.x0 + 11, -20), 0x666666));
    }
  }
  EXPECT_NE(signs.at(0), signs.at(1));
  EXPECT_NE(signs.at(0), signs.at(2));
  EXPECT_NE(signs.at(1), signs.at(2));
}

TEST(OpenLookWindowTest, LeavesOutTheButtonsAWindowDoesWithout) {
  // What is tested: windows that cannot be maximized, neither maximized nor
  //   minimized, and not closed.
  // Success criteria: the buttons are missing; the pushpin moves up to the left
  //   end; the lines of the title take the room.
  // Why it matters: a button that looks as if it worked but does nothing would
  //   look broken.
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->region_at({290, -10}), Region::title_bar);
  EXPECT_TRUE(is_near(pixel_at(drawn(*fixed), *fixed, 290, -21), 0x666666));

  const auto dialog =
      make_frame(WindowLook::titled,
                 WindowFlag::not_zoomable | WindowFlag::not_minimizable);
  EXPECT_EQ(dialog->button_rect(Region::close_button),
            (gfx::Rect{0, -22, 22, -2}));

  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->region_at({32, -10}), Region::title_bar);
  EXPECT_TRUE(is_near(pixel_at(drawn(*open), *open, 32, -21), 0x666666));
}

}  // namespace
