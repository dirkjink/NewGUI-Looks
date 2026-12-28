// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplastiklook/plastik_look.hpp>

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

#include <algorithm>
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
  auto frame = plastiklook::create_plastik_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Open");
  return frame;
}

TEST(PlastikWindowTest, PutsTheButtonsAtTheRightEnd) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at(); the same of a
  //   floating one.
  // Success criteria: the measured places: a frame of 4 at the sides and below,
  // and over its
  //   whole width a title bar of 27, whose upper 3 resize; at its right end the
  //   buttons that minimize, maximize and close, 21 x 21, 1 apart, 4 from the
  //   top and 2 from the frame; the floating one has the last alone.
  // Why it matters: users find the buttons without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -24, 300, 0}));
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-4, -27, 304, 204}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{277, -23, 298, -2}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{255, -23, 276, -2}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{233, -23, 254, -2}));
  EXPECT_EQ(frame->region_at({290, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({265, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({240, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({298, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);

  const auto floating = make_frame(WindowLook::floating);
  EXPECT_EQ(floating->title_bar_rect(), frame->title_bar_rect());
  EXPECT_EQ(floating->button_rect(Region::close_button),
            frame->button_rect(Region::close_button));
  EXPECT_TRUE(floating->button_rect(Region::zoom_button).is_empty());
  EXPECT_TRUE(floating->button_rect(Region::minimize_button).is_empty());
}

TEST(PlastikWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has a line but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered =
      make_frame(WindowLook::bordered, WindowFlag::not_resizable);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-1, -1, 301, 201}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(PlastikWindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: the frame resizes, by the corner within 16 of it; the
  //   areas lie in the window's bounds, and none covers the content or the
  //   title bar; none for a fixed window.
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
  EXPECT_EQ(region_at({-3, -26}), Region::left_top_corner);
  EXPECT_EQ(region_at({10, -26}), Region::left_top_corner);
  EXPECT_EQ(region_at({-3, -13}), Region::left_top_corner);
  EXPECT_EQ(region_at({150, -26}), Region::top_border);
  EXPECT_EQ(region_at({150, -23}), Region::none);
  EXPECT_EQ(region_at({295, -26}), Region::right_top_corner);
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
  // in the place of the application, whose content stays
  canvas.fill_rect(frame.bounds(), {.color = gfx::Color{1, 0, 1, 1}});
  const gfx::extension::Caps caps;
  const look::Palette palette = plastiklook::plastik_palette(false);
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

bool is_near(const test::Rgba8& pixel, std::uint32_t color, int tolerance = 2) {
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

TEST(PlastikWindowTest, DrawsTheFrameOfPlastik) {
  // What is tested: the frame of a window with and without the focus, rendered:
  //   its lines, its title bar and the content.
  // Success criteria: the measured ones: a title bar with a gradient inside a
  //   line, blue with the focus and gray without, whose upper corners are
  //   round; at the sides and below four lines of the same color; nothing is
  //   drawn on the content.
  // Why it matters: the colors are what tells the active window; drawing into
  //   the content would cover the application.
  for (const bool focus : {true, false}) {
    SCOPED_TRACE(focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(focus);
    const test::Image image = drawn(*frame);
    const auto at = [&](float x, float y) {
      return pixel_at(image, *frame, x, y);
    };
    EXPECT_TRUE(is_near(at(150, 100), 0xFF00FF));
    EXPECT_TRUE(is_near(at(0, 0), 0xFF00FF));
    EXPECT_TRUE(is_near(at(299, 199), 0xFF00FF));
    // the title bar
    const std::uint32_t line = focus ? 0x20476E : 0x4E555D;
    const std::uint32_t light = focus ? 0x66A4E2 : 0xACB7C4;
    const std::uint32_t frame_color = focus ? 0x418EDC : 0x9DAABA;
    const std::uint32_t inner = focus ? 0x3B81C8 : 0x8E9AA9;
    const std::uint32_t shade = focus ? 0x3472B0 : 0x848F9C;
    constexpr int tolerance = 6;
    EXPECT_TRUE(is_near(at(40, -27), line));
    EXPECT_TRUE(is_near(at(40, -26), light, tolerance));
    EXPECT_TRUE(is_near(at(40, -25), focus ? 0x4892DD : 0xA3AEBB, tolerance));
    EXPECT_TRUE(is_near(at(40, -22), focus ? 0x397EC3 : 0x8893A1, tolerance));
    EXPECT_TRUE(is_near(at(40, -12), focus ? 0x3D86D0 : 0x929EAD, tolerance));
    EXPECT_TRUE(is_near(at(40, -2), focus ? 0x408DDB : 0x9CA9B9, tolerance));
    EXPECT_TRUE(is_near(at(40, -1), inner));
    // round corners, which show what is behind the window
    EXPECT_FALSE(is_near(at(-4, -27), line, 40));
    EXPECT_FALSE(is_near(at(303, -27), line, 40));
    // the frame
    EXPECT_TRUE(is_near(at(-4, 100), line));
    EXPECT_TRUE(is_near(at(-3, 100), light, tolerance));
    EXPECT_TRUE(is_near(at(-2, 100), frame_color));
    EXPECT_TRUE(is_near(at(-1, 100), inner));
    EXPECT_TRUE(is_near(at(300, 100), inner));
    EXPECT_TRUE(is_near(at(301, 100), frame_color));
    EXPECT_TRUE(is_near(at(302, 100), shade, tolerance));
    EXPECT_TRUE(is_near(at(303, 100), line));
    EXPECT_TRUE(is_near(at(150, 200), inner));
    EXPECT_TRUE(is_near(at(150, 202), shade, tolerance));
    EXPECT_TRUE(is_near(at(150, 203), line));
  }
}

TEST(PlastikWindowTest, FramesDialogs) {
  // What is tested: a modal window, which has no title bar.
  // Success criteria: the frame of the others all around, and no title bar.
  // Why it matters: the frame says that the dialog is a window of its own.
  const auto dialog = make_frame(WindowLook::modal, WindowFlag::not_resizable);
  EXPECT_EQ(dialog->bounds(), (gfx::Rect{-4, -4, 304, 204}));
  EXPECT_TRUE(dialog->title_bar_rect().is_empty());
  const test::Image image = drawn(*dialog);
  EXPECT_TRUE(is_near(image.at(0, 100), 0x20476E));
  EXPECT_TRUE(is_near(image.at(100, 0), 0x20476E));
  EXPECT_TRUE(is_near(image.at(100, 2), 0x418EDC));
  EXPECT_TRUE(is_near(image.at(100, 4), 0xFF00FF));
  EXPECT_TRUE(is_near(image.at(307, 100), 0x20476E));
  EXPECT_TRUE(is_near(image.at(100, 207), 0x20476E));
}

TEST(PlastikWindowTest, ResizesAThinLineFromOutsideToo) {
  // What is tested: a bordered window, whose frame is a line, that can be
  //   resized: its bounds, the areas that resize it, and what is drawn there.
  // Success criteria: 4 pixels from the content outwards resize; only the line
  //   is drawn.
  // Why it matters: a line alone is hard to hit with the mouse.
  const auto frame = make_frame(WindowLook::bordered);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-4, -4, 304, 204}));
  EXPECT_TRUE(std::ranges::any_of(
      frame->resize_areas(), [](const look::WindowDecorator::ResizeArea& area) {
        return area.region == Region::left_border &&
               area.rect.contains(gfx::Point{-4, 100}) &&
               area.rect.contains(gfx::Point{-1, 100});
      }));
  const test::Image image = drawn(*frame);
  EXPECT_TRUE(is_near(pixel_at(image, *frame, -1, 100), 0x20476E));
  EXPECT_TRUE(is_near(pixel_at(image, *frame, -2, 100), 0xFF00FF));
}

TEST(PlastikWindowTest, AnswersThePressedButton) {
  // What is tested: the three buttons at rest and pressed, with and without the
  //   focus, and the number of pixels of their signs.
  // Success criteria: the measured ones: a box lighter than the bar in a darker
  //   line, with a white sign on the blue bar and a light gray one on the gray
  //   bar; a darker surface when pressed; no two have the same sign.
  // Why it matters: this is the only answer to the click, the sign is what
  //   tells the buttons apart.
  struct Sign {
    Region button;
    int pixels;
  };
  for (const Sign& sign :
       {Sign{.button = Region::minimize_button, .pixels = 18},
        Sign{.button = Region::zoom_button, .pixels = 39},
        Sign{.button = Region::close_button, .pixels = 45}}) {
    SCOPED_TRACE(static_cast<int>(sign.button));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect area = frame->button_rect(sign.button);
    const test::Image rest = drawn(*frame);
    EXPECT_EQ(count_in(rest, *frame, area, 0xFFFFFF), sign.pixels);
    EXPECT_TRUE(
        is_near(pixel_at(rest, *frame, area.x0 + 8, area.y0), 0x3371B0, 4));
    // at the right in the row of the title's middle
    EXPECT_TRUE(is_near(pixel_at(rest, *frame, area.x0 + 18, area.y0 + 11),
                        0x5F9BD9, 6));
    frame->set_pressed(sign.button, true);
    const test::Image pressed = drawn(*frame);
    EXPECT_TRUE(is_near(pixel_at(pressed, *frame, area.x0 + 18, area.y0 + 11),
                        0x326DA9, 8));
    EXPECT_EQ(count_in(pressed, *frame, area, 0xFFFFFF), sign.pixels);
    frame->set_pressed(sign.button, false);
    frame->set_focus(false);
    EXPECT_EQ(count_in(drawn(*frame), *frame, area, 0xDDDDDD), sign.pixels);
  }
}

TEST(PlastikWindowTest, LeavesOutTheButtonsAWindowDoesWithout) {
  // What is tested: windows that cannot be maximized, neither maximized nor
  //   minimized, and not closed.
  // Success criteria: the buttons are missing, the others move to the right
  //   end.
  // Why it matters: a button that looks as if it worked but does nothing would
  //   look broken.
  const gfx::Rect last{277, -23, 298, -2};
  const gfx::Rect second{255, -23, 276, -2};
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button), second);
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button), last);
  EXPECT_EQ(open->button_rect(Region::minimize_button), second);

  const auto dialog =
      make_frame(WindowLook::titled,
                 WindowFlag::not_zoomable | WindowFlag::not_minimizable);
  EXPECT_EQ(dialog->button_rect(Region::close_button), last);
  EXPECT_EQ(dialog->region_at({265, -10}), Region::title_bar);
}

}  // namespace
