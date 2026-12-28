// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmotiflook/motif_look.hpp>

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
  auto frame = motiflook::create_motif_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Motif");
  return frame;
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(MotifWindowTest, PutsTheMenuLeftAndTheOthersRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: the button that closes at the left, minimize and maximize
  //   at the right, squares of 22 side by side above the content; the frame
  //   reaches 7 around that; every part answers to a click in its middle.
  // Why it matters: it is mwm's order; users find the buttons without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(middle(frame->button_rect(Region::close_button)),
            (gfx::Point{11, -11}));
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{267, -11}));
  EXPECT_EQ(middle(frame->button_rect(Region::zoom_button)),
            (gfx::Point{289, -11}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -22, 300, 0}));
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-7, -29, 307, 207}));
  EXPECT_EQ(frame->region_at({11, -11}), Region::close_button);
  EXPECT_EQ(frame->region_at({267, -11}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({289, -11}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({100, -11}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(MotifWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be maximized.
  // Success criteria: it has no such button, and minimize takes its place at
  //   the end.
  // Why it matters: mwm leaves such a button out; a gap would look like a
  //   button that failed to draw.
  const auto frame = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{289, -11}));
}

TEST(MotifWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the frame but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-7, -7, 307, 207}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(MotifWindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: every point of the frame resizes, by the corner within 29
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
  EXPECT_EQ(region_at({-5, -27}), Region::left_top_corner);
  EXPECT_EQ(region_at({15, -27}), Region::left_top_corner);
  EXPECT_EQ(region_at({-5, -5}), Region::left_top_corner);
  EXPECT_EQ(region_at({150, -27}), Region::top_border);
  EXPECT_EQ(region_at({290, -27}), Region::right_top_corner);
  EXPECT_EQ(region_at({-5, 100}), Region::left_border);
  EXPECT_EQ(region_at({303, 100}), Region::right_border);
  EXPECT_EQ(region_at({150, 203}), Region::bottom_border);
  EXPECT_EQ(region_at({-5, 195}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({290, 203}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({303, 203}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({303, 190}), Region::right_bottom_corner);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
}

test::Image drawn(look::WindowDecorator& frame) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  const look::Palette palette = motiflook::motif_palette(false);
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

TEST(MotifWindowTest, DrawsTheFrameOfMwm) {
  // What is tested: the frame of a window with and without the focus and of one
  //   that cannot be resized, rendered: its edges, the lines across it where a
  //   corner begins, the title's surface, and the content.
  // Success criteria: the measured colors: orange with the focus and gray
  //   without it, raised outside and sunken towards the content; the lines
  //   across are missing without resizing; the content is left untouched.
  // Why it matters: the orange is what tells the active window; the lines show
  //   where one pulls two edges at once; drawing into the content would cover
  //   the application.
  struct Case {
    bool focus = false;
    std::uint32_t surface = 0;
    std::uint32_t light = 0;
    std::uint32_t dark = 0;
  };
  for (const Case& check : {Case{.focus = true,
                                 .surface = 0xEDA870,
                                 .light = 0xF8D9C0,
                                 .dark = 0x7E593B},
                            Case{.focus = false,
                                 .surface = 0x999999,
                                 .light = 0xD2D2D2,
                                 .dark = 0x4F4F4F}}) {
    SCOPED_TRACE(check.focus);
    for (const bool resizable : {true, false}) {
      SCOPED_TRACE(resizable);
      const auto frame = make_frame(
          WindowLook::titled,
          resizable ? WindowFlags{} : WindowFlags(WindowFlag::not_resizable));
      frame->set_focus(check.focus);
      const gfx::Rect bounds = frame->bounds();
      const test::Image image = drawn(*frame);
      const auto at = [&](float x, float y) {
        return image.at(static_cast<std::int32_t>(x - bounds.x0),
                        static_cast<std::int32_t>(y - bounds.y0));
      };
      // from the left
      EXPECT_TRUE(is_near(at(-7, 100), check.light));
      EXPECT_TRUE(is_near(at(-6, 100), check.light));
      EXPECT_TRUE(is_near(at(-4, 100), check.surface));
      EXPECT_TRUE(is_near(at(-1, 100), check.dark));
      EXPECT_TRUE(is_near(at(300, 100), check.light));
      EXPECT_TRUE(is_near(at(302, 100), check.surface));
      EXPECT_TRUE(is_near(at(305, 100), check.dark));
      EXPECT_TRUE(is_near(at(306, 100), check.dark));
      // the title
      EXPECT_TRUE(is_near(at(60, -23), check.dark));
      EXPECT_TRUE(is_near(at(60, -22), check.light));
      EXPECT_TRUE(is_near(at(60, -11), check.surface));
      EXPECT_TRUE(is_near(at(60, -1), check.dark));
      // the lines across
      EXPECT_TRUE(is_near(at(21, -25), resizable ? check.dark : check.surface));
      EXPECT_TRUE(
          is_near(at(22, -25), resizable ? check.light : check.surface));
      EXPECT_TRUE(is_near(at(-4, 0), resizable ? check.light : check.surface));
      EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
    }
  }
}

TEST(MotifWindowTest, SinksThePressedButton) {
  // What is tested: the three buttons at rest and pressed: their edge above and
  //   the symbol's.
  // Success criteria: raised at rest, sunken when pressed; the symbols are
  //   raised boxes of three different sizes in the middle.
  // Why it matters: the edge is the only answer to the click, the size is what
  //   tells the buttons apart.
  std::vector<int> sizes;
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
    EXPECT_TRUE(is_near(at(rest, 10, 0), 0xF8D9C0));
    EXPECT_TRUE(is_near(at(rest, 2, 2), 0xEDA870));
    int light = 0;
    for (int y = 2; y < 20; y++) {
      for (int x = 2; x < 20; x++) {
        light += is_near(at(rest, x, y), 0xF8D9C0) ? 1 : 0;
      }
    }
    sizes.push_back(light);
    frame->set_pressed(button, true);
    EXPECT_TRUE(is_near(at(drawn(*frame), 10, 0), 0x7E593B));
  }
  EXPECT_GT(sizes.at(0), 4);
  EXPECT_LT(sizes.at(0), sizes.at(1));
  EXPECT_LT(sizes.at(1), sizes.at(2));
}

}  // namespace
