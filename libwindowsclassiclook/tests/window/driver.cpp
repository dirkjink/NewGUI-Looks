// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowsclassiclook/windows_classic_look.hpp>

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
  auto frame = windowsclassiclook::create_windows_classic_look()
                   ->create_window_decorator(text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Windows");
  return frame;
}

TEST(WindowsClassicWindowTest, PutsTheButtonsRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at(); the same of one
  //   that cannot be resized and of a floating one.
  // Success criteria: the measured places: minimize, maximize and, after a gap
  //   of 2, close at the right, 16 x 14 each in a title bar of 18 with a pixel
  //   below it, in a frame of 4; the frame is 3 without resizing; the floating
  //   window has a title bar of 15 with the last button alone, 11 x 11.
  // Why it matters: users find the buttons without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -19, 300, -1}));
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-4, -23, 304, 204}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{282, -17, 298, -3}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{264, -17, 280, -3}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{248, -17, 264, -3}));
  EXPECT_EQ(frame->region_at({290, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({272, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({256, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);

  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            (gfx::Rect{-3, -22, 303, 203}));

  const auto floating = make_frame(WindowLook::floating);
  EXPECT_EQ(floating->title_bar_rect(), (gfx::Rect{0, -16, 300, -1}));
  EXPECT_EQ(floating->button_rect(Region::close_button),
            (gfx::Rect{287, -14, 298, -3}));
  EXPECT_TRUE(floating->button_rect(Region::zoom_button).is_empty());
  EXPECT_TRUE(floating->button_rect(Region::minimize_button).is_empty());
}

TEST(WindowsClassicWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the frame but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-4, -4, 304, 204}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(WindowsClassicWindowTest, ResizesByItsFrame) {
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
  const look::Palette palette =
      windowsclassiclook::windows_classic_palette(false);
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

// How many pixels of \a color are inside the edge of a button of \a frame whose
// left side is at \a left, in \a image.
int count_in_button(const test::Image& image,
                    const look::WindowDecorator& frame, float left,
                    std::uint32_t color) {
  const gfx::Rect bounds = frame.bounds();
  const auto x0 = static_cast<std::int32_t>(left - bounds.x0);
  const auto y0 = static_cast<std::int32_t>(-17 - bounds.y0);
  int count = 0;
  for (std::int32_t y = 2; y < 12; y++) {
    for (std::int32_t x = 2; x < 14; x++) {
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

TEST(WindowsClassicWindowTest, DrawsTheFrameOfWindows) {
  // What is tested: the frame of a window with and without the focus, rendered:
  //   its edges, both ends of the title bar, and the content.
  // Success criteria: the measured colors: a raised edge with the light line
  //   inside; a title bar from navy to light blue, or from gray to light gray
  //   without the focus; the content is left untouched.
  // Why it matters: the blue is what tells the active window; drawing into the
  //   content would cover the application.
  struct Case {
    bool focus = false;
    std::uint32_t first = 0;
    std::uint32_t last = 0;
  };
  for (const Case& check :
       {Case{.focus = true, .first = 0x0A246A, .last = 0xA6CAF0},
        Case{.focus = false, .first = 0x808080, .last = 0xC0C0C0}}) {
    SCOPED_TRACE(check.focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(check.focus);
    const test::Image image = drawn(*frame);
    const auto at = [&](float x, float y) {
      return pixel_at(image, *frame, x, y);
    };
    EXPECT_TRUE(is_near(at(-4, 100), 0xD4D0C8));
    EXPECT_TRUE(is_near(at(-3, 100), 0xFFFFFF));
    EXPECT_TRUE(is_near(at(-1, 100), 0xD4D0C8));
    EXPECT_TRUE(is_near(at(300, 100), 0xD4D0C8));
    EXPECT_TRUE(is_near(at(302, 100), 0x808080));
    EXPECT_TRUE(is_near(at(303, 100), 0x404040));
    EXPECT_TRUE(is_near(at(150, 203), 0x404040));
    // the title bar with the line below it
    EXPECT_TRUE(is_near(at(0, -19), check.first));
    EXPECT_TRUE(is_near(at(299, -19), check.last));
    EXPECT_TRUE(is_near(at(299, -2), check.last));
    EXPECT_TRUE(is_near(at(150, -1), 0xD4D0C8));
    EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
  }
}

TEST(WindowsClassicWindowTest, SinksThePressedButton) {
  // What is tested: the three buttons at rest and pressed, and the number of
  //   black pixels of their signs.
  // Success criteria: raised at rest, sunken when pressed; each has a sign, and
  //   no two the same.
  // Why it matters: the edge is the only answer to the click, the sign is what
  //   tells the buttons apart.
  std::vector<int> signs;
  for (const Region button :
       {Region::minimize_button, Region::close_button, Region::zoom_button}) {
    SCOPED_TRACE(static_cast<int>(button));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect area = frame->button_rect(button);
    const test::Image rest = drawn(*frame);
    EXPECT_TRUE(
        is_near(pixel_at(rest, *frame, area.x0 + 8, area.y0 + 1), 0xFFFFFF));
    signs.push_back(count_in_button(rest, *frame, area.x0, 0x000000));
    frame->set_pressed(button, true);
    const test::Image pressed = drawn(*frame);
    EXPECT_TRUE(
        is_near(pixel_at(pressed, *frame, area.x0 + 8, area.y0), 0x808080));
    EXPECT_TRUE(
        is_near(pixel_at(pressed, *frame, area.x0 + 8, area.y0 + 1), 0x404040));
  }
  EXPECT_GT(signs.at(0), 0);
  EXPECT_GT(signs.at(1), 0);
  EXPECT_GT(signs.at(2), signs.at(0));
  EXPECT_NE(signs.at(2), signs.at(1));
}

TEST(WindowsClassicWindowTest, GraysTheButtonsAWindowDoesWithout) {
  // What is tested: windows that cannot be maximized, neither maximized nor
  //   minimized, and not closed.
  // Success criteria: the button does not answer and minimize stays in its
  //   place, but a gray sign is there; without both of them they are left out;
  //   the one that closes stays in gray.
  // Why it matters: Windows does so; a button that is black but does nothing
  //   would look broken.
  const auto grays = [](look::WindowDecorator& frame, float x) {
    const test::Image image = drawn(frame);
    return count_in_button(image, frame, x, 0x808080);
  };
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->region_at({272, -10}), Region::title_bar);
  EXPECT_EQ(fixed->button_rect(Region::minimize_button),
            (gfx::Rect{248, -17, 264, -3}));
  EXPECT_GT(grays(*fixed, 264), 10);
  EXPECT_EQ(grays(*fixed, 282), 0);

  const auto dialog =
      make_frame(WindowLook::titled,
                 WindowFlag::not_zoomable | WindowFlag::not_minimizable);
  const test::Image image = drawn(*dialog);
  EXPECT_TRUE(is_near(pixel_at(image, *dialog, 281, -16), 0xA6CAF0));
  EXPECT_FALSE(is_near(pixel_at(image, *dialog, 272, -16), 0xFFFFFF));

  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_GT(grays(*open, 282), 5);
}

}  // namespace
