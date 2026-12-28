// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libos2warplook/os2_warp_look.hpp>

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
  auto frame = os2warplook::create_os2_warp_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Warp");
  return frame;
}

TEST(Os2WarpWindowTest, PutsTheButtonsRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at(); the same of one
  //   that cannot be resized and of a floating one.
  // Success criteria: the measured places: maximize at the right end, minimize
  //   and close left of it, each in a square as high as the title bar of 18, in
  //   a frame of 4 at the sides and 5 above and below; 4 all around without
  //   resizing; the floating window has a title bar of 15 with the button that
  //   closes alone.
  // Why it matters: users find the buttons without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -18, 300, 0}));
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-4, -23, 304, 205}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{282, -18, 300, 0}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{264, -18, 282, 0}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{246, -18, 264, 0}));
  EXPECT_EQ(frame->region_at({290, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({272, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({256, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);

  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            (gfx::Rect{-4, -22, 304, 204}));

  const auto floating = make_frame(WindowLook::floating);
  EXPECT_EQ(floating->title_bar_rect(), (gfx::Rect{0, -15, 300, 0}));
  EXPECT_EQ(floating->button_rect(Region::close_button),
            (gfx::Rect{285, -15, 300, 0}));
  EXPECT_TRUE(floating->button_rect(Region::zoom_button).is_empty());
  EXPECT_TRUE(floating->button_rect(Region::minimize_button).is_empty());
}

TEST(Os2WarpWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the frame but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-4, -5, 304, 205}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(Os2WarpWindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: every point of the frame resizes, by the corner within 23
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
  EXPECT_EQ(region_at({-3, -21}), Region::left_top_corner);
  EXPECT_EQ(region_at({15, -21}), Region::left_top_corner);
  EXPECT_EQ(region_at({-3, -5}), Region::left_top_corner);
  EXPECT_EQ(region_at({150, -21}), Region::top_border);
  EXPECT_EQ(region_at({290, -21}), Region::right_top_corner);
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
  const look::Palette palette = os2warplook::os2_warp_palette(false);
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

TEST(Os2WarpWindowTest, DrawsTheFrameOfOs2) {
  // What is tested: the frame of a window with and without the focus, rendered:
  //   its edges, the title bar, and the content.
  // Success criteria: the measured colors: a dark line around it, black at the
  //   right and below, and a light one inside; the title bar blue in a sunken
  //   line, or gray without one; the buttons stand on the frame; the content is
  //   left untouched.
  // Why it matters: the blue is what tells the active window; drawing into the
  //   content would cover the application.
  for (const bool focus : {true, false}) {
    SCOPED_TRACE(focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(focus);
    const test::Image image = drawn(*frame);
    const auto at = [&](float x, float y) {
      return pixel_at(image, *frame, x, y);
    };
    EXPECT_TRUE(is_near(at(-4, 100), 0x808080));
    EXPECT_TRUE(is_near(at(-3, 100), 0xFFFFFF));
    EXPECT_TRUE(is_near(at(-1, 100), 0xCCCCCC));
    EXPECT_TRUE(is_near(at(300, 100), 0xCCCCCC));
    EXPECT_TRUE(is_near(at(302, 100), 0x808080));
    EXPECT_TRUE(is_near(at(303, 100), 0x000000));
    EXPECT_TRUE(is_near(at(150, 204), 0x000000));
    EXPECT_TRUE(is_near(at(150, -18), 0x808080));
    EXPECT_TRUE(is_near(at(150, -10), focus ? 0x2B00AA : 0x808080));
    EXPECT_TRUE(is_near(at(150, -1), focus ? 0xFFFFFF : 0x808080));
    EXPECT_TRUE(is_near(at(246, -10), 0xCCCCCC));
    EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
  }
}

TEST(Os2WarpWindowTest, SinksThePressedButton) {
  // What is tested: the three buttons at rest and pressed, and the number of
  //   dark pixels of their signs.
  // Success criteria: light above at rest, dark when pressed; no two have the
  //   same sign.
  // Why it matters: the edge is the only answer to the click, the sign is what
  //   tells the buttons apart.
  std::vector<int> signs;
  for (const Region button :
       {Region::minimize_button, Region::close_button, Region::zoom_button}) {
    SCOPED_TRACE(static_cast<int>(button));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect area = frame->button_rect(button);
    // the sign lies in the middle of its square, 8 or 14 large
    const float top =
        area.y0 + (button == Region::minimize_button ? 5.0F : 2.0F);
    const test::Image rest = drawn(*frame);
    EXPECT_TRUE(is_near(pixel_at(rest, *frame, area.x0 + 8, top), 0xFFFFFF));
    signs.push_back(count_in(rest, *frame, area, 0x808080));
    frame->set_pressed(button, true);
    const test::Image pressed = drawn(*frame);
    EXPECT_TRUE(is_near(pixel_at(pressed, *frame, area.x0 + 8, top), 0x808080));
  }
  EXPECT_GT(signs.at(0), 0);
  EXPECT_GT(signs.at(1), signs.at(0));
  EXPECT_GT(signs.at(2), signs.at(0));
  EXPECT_NE(signs.at(2), signs.at(1));
}

TEST(Os2WarpWindowTest, LeavesOutTheButtonsAWindowDoesWithout) {
  // What is tested: windows that cannot be maximized, neither maximized nor
  //   minimized, and not closed.
  // Success criteria: the other buttons move up to the right end; the one that
  //   closes stays where it is, paler and without an answer.
  // Why it matters: a button that looks as if it worked but does nothing would
  //   look broken.
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button),
            (gfx::Rect{282, -18, 300, 0}));
  EXPECT_EQ(fixed->button_rect(Region::close_button),
            (gfx::Rect{264, -18, 282, 0}));

  const auto dialog =
      make_frame(WindowLook::titled,
                 WindowFlag::not_zoomable | WindowFlag::not_minimizable);
  EXPECT_EQ(dialog->button_rect(Region::close_button),
            (gfx::Rect{282, -18, 300, 0}));
  EXPECT_TRUE(is_near(pixel_at(drawn(*dialog), *dialog, 280, -10), 0x2B00AA));

  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->region_at({256, -10}), Region::title_bar);
  const test::Image image = drawn(*open);
  const gfx::Rect area{246, -18, 264, 0};
  EXPECT_EQ(count_in(image, *open, area, 0x808080), 0);
  EXPECT_GT(count_in(image, *open, area, 0xA6A6A6), 5);
}

}  // namespace
