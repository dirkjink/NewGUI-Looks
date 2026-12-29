// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libindustriallook/industrial_look.hpp>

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
  auto frame =
      industriallook::create_industrial_look()->create_window_decorator(
          text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Industrial");
  return frame;
}

TEST(IndustrialWindowTest, PutsItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: from the right end close, maximize and
  //   minimize, 15 x 15, 17 from each other, 5 from the window's edge and 3
  //   from the upper one; a frame of 5 and a bar of 21.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-5, -21, 305, 205}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{285, -18, 300, -3}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{268, -18, 283, -3}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{251, -18, 266, -3}));
  EXPECT_EQ(frame->region_at({257, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({275, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({293, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(IndustrialWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be closed.
  // Success criteria: it has no such button, and maximize takes its place.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{285, -18, 300, -3}));
}

TEST(IndustrialWindowTest, FramesWindowsByTheirLook) {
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

TEST(IndustrialWindowTest, ResizesByItsFrame) {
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
  const look::Palette palette = industriallook::industrial_palette(false);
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

TEST(IndustrialWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window with and without the focus, rendered:
  //   its four sides from the outer to the inner line, the title bar from top
  //   to bottom, and the content.
  // Success criteria: the measured colors: with the focus a gradient of the
  //   accent, below it a border that starts dark and gets light within 32 rows,
  //   a light edge at the left and a dark one at the right and below, and a
  //   black line around the content; without the focus the window's color, a
  //   white and a gray edge and no inner line; round corners; the content is
  //   left untouched.
  // Why it matters: the frame tells the active window, and drawing into the
  //   content would cover the application.
  const auto look_at = [](bool focus) {
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(focus);
    frame->set_title("");
    return drawn(*frame);
  };
  const test::Image active = look_at(true);
  const test::Image inactive = look_at(false);
  struct Place {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::uint32_t active = 0;
    std::uint32_t inactive = 0;
  };
  // the frame begins 5 to the left of the content and 21 above it
  for (const Place& place : std::vector<Place>{
           {.x = 100, .y = 0, .active = 0x000000, .inactive = 0x000000},
           {.x = 100, .y = 1, .active = 0xBACEE2, .inactive = 0xFFFFFF},
           {.x = 100, .y = 2, .active = 0x7291B1, .inactive = 0xF6F6F6},
           {.x = 100, .y = 11, .active = 0x617A93, .inactive = 0xF6F6F6},
           {.x = 100, .y = 19, .active = 0x526679, .inactive = 0xF6F6F6},
           {.x = 100, .y = 20, .active = 0x000000, .inactive = 0xF6F6F6},
           {.x = 0, .y = 150, .active = 0x000000, .inactive = 0x000000},
           {.x = 1, .y = 150, .active = 0xBACEE2, .inactive = 0xFFFFFF},
           {.x = 2, .y = 150, .active = 0xADBDCD, .inactive = 0xF6F6F6},
           {.x = 3, .y = 22, .active = 0x4E5F70, .inactive = 0xF6F6F6},
           {.x = 3, .y = 40, .active = 0x8595A6, .inactive = 0xF6F6F6},
           {.x = 4, .y = 150, .active = 0x000000, .inactive = 0xF6F6F6},
           {.x = 305, .y = 150, .active = 0x000000, .inactive = 0xF6F6F6},
           {.x = 306, .y = 150, .active = 0xADBDCD, .inactive = 0xF6F6F6},
           {.x = 308, .y = 150, .active = 0x4B5C6D, .inactive = 0xACACAC},
           {.x = 309, .y = 150, .active = 0x000000, .inactive = 0x000000},
           {.x = 150, .y = 221, .active = 0x000000, .inactive = 0xF6F6F6},
           {.x = 150, .y = 222, .active = 0xADBDCD, .inactive = 0xF6F6F6},
           {.x = 150, .y = 224, .active = 0x4B5C6D, .inactive = 0xACACAC},
           {.x = 150, .y = 225, .active = 0x000000, .inactive = 0x000000},
           {.x = 0, .y = 0, .active = 0xFFFFFF, .inactive = 0xFFFFFF},
           {.x = 150, .y = 120, .active = 0xFFFFFF, .inactive = 0xFFFFFF}}) {
    SCOPED_TRACE(testing::Message() << place.x << ", " << place.y);
    EXPECT_TRUE(is_near(active.at(place.x, place.y), place.active, 4));
    EXPECT_TRUE(is_near(inactive.at(place.x, place.y), place.inactive));
  }
}

TEST(IndustrialWindowTest, ButtonsAnswerToTheMouse) {
  // What is tested: the three buttons at rest, under the mouse and pressed:
  //   their line, their surface and the pixels of their signs.
  // Success criteria: the measured signs, 9 x 9, in white; the measured
  // surface,
  //   darker than the bar, lighter under the mouse and much darker when
  //   pressed; the other buttons do not change.
  // Why it matters: the surface is the only answer to the click, the sign is
  //   what tells the buttons apart.
  struct Button {
    Region region;
    std::string sign;
  };
  const std::vector<Button> buttons{{.region = Region::minimize_button,
                                     .sign = "........."
                                             "........."
                                             "........."
                                             "........."
                                             "........."
                                             "........."
                                             "........."
                                             "#########"
                                             "#########"},
                                    {.region = Region::zoom_button,
                                     .sign = "#########"
                                             "#########"
                                             "#.......#"
                                             "#.......#"
                                             "#.......#"
                                             "#.......#"
                                             "#.......#"
                                             "#.......#"
                                             "#########"},
                                    {.region = Region::close_button,
                                     .sign = "##.....##"
                                             "###...###"
                                             ".###.###."
                                             "..#####.."
                                             "...###..."
                                             "..#####.."
                                             ".###.###."
                                             "###...###"
                                             "##.....##"}};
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
    EXPECT_TRUE(is_near(at(rest, 7, 0), 0x94ABC1, 4));
    EXPECT_TRUE(is_near(at(rest, 0, 0), 0x819CB7, 4));
    EXPECT_TRUE(is_near(at(rest, 7, 1), 0x506377, 4));
    EXPECT_TRUE(is_near(at(rest, 7, 13), 0x3F4D5B, 6));
    std::string sign;
    for (int y = 3; y < 12; y++) {
      for (int x = 3; x < 12; x++) {
        sign += at(rest, x, y).g > 0xF0 ? '#' : '.';
      }
    }
    EXPECT_EQ(sign, button.sign);
    frame->set_hover(button.region);
    const test::Image hot = drawn(*frame);
    EXPECT_TRUE(is_near(at(hot, 7, 1), 0x718090, 4));
    EXPECT_TRUE(is_near(at(hot, 7, 13), 0x67727D, 4));
    frame->set_pressed(button.region, true);
    const test::Image held = drawn(*frame);
    EXPECT_TRUE(is_near(at(held, 7, 1), 0x2F363E, 4));
    EXPECT_TRUE(is_near(
        at(held, 7, 11),
        button.region == Region::close_button ? 0x2A3037 : 0xBCBCBC, 6));
    const Region other = button.region == Region::close_button
                             ? Region::zoom_button
                             : Region::close_button;
    const gfx::Rect beside = frame->button_rect(other);
    const auto x = static_cast<std::int32_t>(beside.x0 - bounds.x0) + 7;
    const auto y = static_cast<std::int32_t>(beside.y0 - bounds.y0) + 1;
    EXPECT_EQ(held.at(x, y), rest.at(x, y));
  }
}

}  // namespace
