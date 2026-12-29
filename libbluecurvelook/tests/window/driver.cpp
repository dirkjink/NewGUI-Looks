// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbluecurvelook/bluecurve_look.hpp>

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
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  auto frame = bluecurvelook::create_bluecurve_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Bluecurve");
  return frame;
}

TEST(BluecurveWindowTest, PutsItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: from the right end close, maximize and
  //   minimize, 16 x 14, 18 from each other, 4 from the window's edge and 3
  //   from the upper one; a frame of 5 and a bar of 20.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-5, -20, 305, 205}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{285, -17, 301, -3}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{267, -17, 283, -3}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{249, -17, 265, -3}));
  EXPECT_EQ(frame->region_at({257, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({275, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({293, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(BluecurveWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be closed.
  // Success criteria: it has no such button, and maximize takes its place.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{285, -17, 301, -3}));
}

TEST(BluecurveWindowTest, FramesWindowsByTheirLook) {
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

TEST(BluecurveWindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: every point of the frame resizes, by the corner within 20
  //   of it; the areas lie in the frame's bounds and in none of the buttons or
  //   the content; none for a fixed window.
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
  EXPECT_EQ(region_at({-3, -19}), Region::left_top_corner);
  EXPECT_EQ(region_at({12, -19}), Region::left_top_corner);
  EXPECT_EQ(region_at({-3, -10}), Region::left_top_corner);
  EXPECT_EQ(region_at({150, -19}), Region::top_border);
  EXPECT_EQ(region_at({295, -19}), Region::right_top_corner);
  EXPECT_EQ(region_at({-1, 100}), Region::left_border);
  EXPECT_EQ(region_at({303, 100}), Region::right_border);
  EXPECT_EQ(region_at({150, 203}), Region::bottom_border);
  EXPECT_EQ(region_at({-1, 195}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({290, 201}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({303, 203}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({301, 190}), Region::right_bottom_corner);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
}

test::Image drawn(look::WindowDecorator& frame) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  const look::Palette palette = bluecurvelook::bluecurve_palette(false);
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

TEST(BluecurveWindowTest, StripesTheActiveTitleBar) {
  // What is tested: the frame of a window with and without the focus, rendered:
  //   its lines, rows of the title bar left of its middle, the surface below
  //   the buttons and the content.
  // Success criteria: the measured colors: a black line around the window's
  //   gray; with the focus a bar in the accent, light above, with stripes that
  //   recur every 5 pixels, move a pixel to the left in each row and fade
  //   towards the middle, and a pale surface behind a dark line for the
  //   buttons; plain gray without the focus; the content is left untouched.
  // Why it matters: the stripes tell the active window, and drawing into the
  //   content would cover the application.
  const auto look_at = [](bool focus) {
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(focus);
    frame->set_title("");
    return drawn(*frame);
  };
  const test::Image active = look_at(true);
  const test::Image inactive = look_at(false);
  // the frame begins 5 to the left of the content and 20 above it
  for (const test::Image& image : {active, inactive}) {
    EXPECT_TRUE(is_near(image.at(150, 0), 0x000000));
    EXPECT_TRUE(is_near(image.at(0, 120), 0x000000));
    EXPECT_TRUE(is_near(image.at(2, 120), 0xE6E6E6));
    EXPECT_TRUE(is_near(image.at(307, 120), 0xE6E6E6));
    EXPECT_TRUE(is_near(image.at(309, 120), 0x000000));
    EXPECT_TRUE(is_near(image.at(150, 224), 0x000000));
    EXPECT_EQ(image.at(150, 120), (test::Rgba8{255, 255, 255, 255}));
    // the corner is round
    EXPECT_EQ(image.at(0, 0), (test::Rgba8{255, 255, 255, 255}));
  }
  EXPECT_TRUE(is_near(active.at(60, 1), 0xA7B8DD, 5));
  EXPECT_TRUE(is_near(active.at(60, 2), 0x627DBA, 4));
  EXPECT_TRUE(is_near(active.at(60, 18), 0x738CC1, 4));
  EXPECT_TRUE(is_near(active.at(252, 1), 0xBEC6D8, 3));
  EXPECT_TRUE(is_near(active.at(252, 18), 0xD9E1F5, 4));
  const auto darkest = [&active](std::int32_t from, std::int32_t row) {
    std::int32_t found = from;
    for (std::int32_t x = from; x < from + 5; x++) {
      if (active.at(x, row).r < active.at(found, row).r) {
        found = x;
      }
    }
    return found;
  };
  const std::int32_t stripe = darkest(20, 9);
  EXPECT_LT(active.at(stripe, 9).r + 10, active.at(stripe + 2, 9).r);
  EXPECT_GT(active.at(stripe + 1, 9).r, active.at(stripe + 2, 9).r + 10);
  EXPECT_EQ(darkest(25, 9), stripe + 5);
  EXPECT_EQ(darkest(stripe - 2, 10), stripe - 1);
  const std::int32_t faint = darkest(110, 9);
  EXPECT_LT(active.at(faint + 2, 9).r - active.at(faint, 9).r,
            active.at(stripe + 2, 9).r - active.at(stripe, 9).r);
  for (const std::int32_t x : {20, 21, 22, 150, 250}) {
    EXPECT_TRUE(is_near(inactive.at(x, 9), 0xD9D9D9)) << x;
  }
}

TEST(BluecurveWindowTest, DarkensThePressedButton) {
  // What is tested: the three buttons at rest and pressed: their line, their
  //   surface and the pixels of their signs.
  // Success criteria: the measured line and light surface, darker when pressed;
  //   the measured signs, 7 x 7.
  // Why it matters: the surface is the only answer to the click, the sign is
  //   what tells the buttons apart.
  struct Button {
    Region region;
    std::string sign;
  };
  const std::vector<Button> buttons{{.region = Region::minimize_button,
                                     .sign = "......."
                                             "......."
                                             "......."
                                             "......."
                                             "#######"
                                             "#######"
                                             "#######"},
                                    {.region = Region::zoom_button,
                                     .sign = "#######"
                                             "#######"
                                             "#######"
                                             "#.....#"
                                             "#.....#"
                                             "#.....#"
                                             "#######"},
                                    {.region = Region::close_button,
                                     .sign = ".#...#."
                                             "###.###"
                                             ".#####."
                                             "..###.."
                                             ".#####."
                                             "###.###"
                                             ".#...#."}};
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect bounds = frame->bounds();
    const gfx::Rect area = frame->button_rect(button.region);
    const auto at = [&](const test::Image& image, int x, int y) {
      return image.at(static_cast<std::int32_t>(area.x0 - bounds.x0) + x,
                      static_cast<std::int32_t>(area.y0 - bounds.y0) + y);
    };
    const test::Image rest = drawn(*frame);
    EXPECT_TRUE(is_near(at(rest, 8, 0), 0x858FA4, 8));
    EXPECT_TRUE(is_near(at(rest, 8, 1), 0xF8F9FD, 4));
    EXPECT_TRUE(is_near(at(rest, 2, 7), 0xE5E9F7, 6));
    EXPECT_TRUE(is_near(at(rest, 8, 12), 0xCED3DE, 6));
    std::string sign;
    for (int y = 3; y < 10; y++) {
      for (int x = 4; x < 11; x++) {
        sign += at(rest, x, y).g < 0xA0 ? '#' : '.';
      }
    }
    EXPECT_EQ(sign, button.sign);
    frame->set_pressed(button.region, true);
    EXPECT_LT(at(drawn(*frame), 2, 7).g, at(rest, 2, 7).g - 15);
  }
}

}  // namespace
