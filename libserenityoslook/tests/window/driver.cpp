// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libserenityoslook/serenityos_look.hpp>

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
  auto frame =
      serenityoslook::create_serenityos_look()->create_window_decorator(
          text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Files");
  return frame;
}

TEST(SerenityOsWindowTest, PutsTheButtonsRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at(); the same of a
  //   floating one; the frame of one that cannot be resized.
  // Success criteria: the measured places: minimize, maximize and close at the
  //   right without gaps, 15 x 15 each in a title bar of 19 with a pixel below
  //   it, in a frame of 4, also without resizing; a floating window has a title
  //   bar of 15; the shadow reaches 12 further.
  // Why it matters: users find the buttons without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -20, 300, -1}));
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-16, -36, 316, 216}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{283, -18, 298, -3}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{268, -18, 283, -3}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{253, -18, 268, -3}));
  EXPECT_EQ(frame->region_at({290, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({275, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({260, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);

  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            frame->bounds());

  const auto floating = make_frame(WindowLook::floating);
  EXPECT_EQ(floating->title_bar_rect(), (gfx::Rect{0, -16, 300, -1}));
  EXPECT_EQ(floating->button_rect(Region::close_button),
            (gfx::Rect{283, -16, 298, -1}));
}

TEST(SerenityOsWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the frame but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-16, -16, 316, 216}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(SerenityOsWindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: every point of the frame resizes, by the corner within 24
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

test::Image drawn(look::WindowDecorator& frame, bool dark = false) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  const look::Palette palette = serenityoslook::serenityos_palette(dark);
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
  const auto y0 = static_cast<std::int32_t>(-18 - bounds.y0);
  int count = 0;
  for (std::int32_t y = 2; y < 13; y++) {
    for (std::int32_t x = 2; x < 13; x++) {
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

TEST(SerenityOsWindowTest, DrawsTheMeasuredFrame) {
  // What is tested: the frame of a window with and without the focus and in
  //   dark colors, rendered: its edges, both ends of the title bar, its
  //   stripes, the shadow and the content.
  // Success criteria: the measured colors: a raised edge with the light line
  //   inside; a title bar from brown to light orange, gray without the focus,
  //   grayish blue in dark colors; stripes in every other row; a shadow that
  //   fades out in light colors alone; the content is left untouched.
  // Why it matters: the color is what tells the active window; drawing into the
  //   content would cover the application.
  struct Case {
    const char* name = "";
    bool focus = false;
    bool dark = false;
    std::uint32_t first = 0;
    std::uint32_t last = 0;
    std::uint32_t stripe = 0;
    std::uint32_t surface = 0xD4D0C8;
    std::uint32_t light = 0xFFFFFF;
    std::uint32_t shade = 0x808080;
    std::uint32_t darkest = 0x404040;
  };
  for (const Case& check : {Case{.name = "active",
                                 .focus = true,
                                 .first = 0x6E2209,
                                 .last = 0xF4CA9E,
                                 .stripe = 0x6E2209},
                            Case{.name = "inactive",
                                 .first = 0x808080,
                                 .last = 0xC0C0C0,
                                 .stripe = 0x808080},
                            Case{.name = "dark",
                                 .focus = true,
                                 .dark = true,
                                 .first = 0x3D3D4F,
                                 .last = 0xB7B7DA,
                                 .stripe = 0x000000,
                                 .surface = 0x555555,
                                 .light = 0x6F6F6F,
                                 .shade = 0x3D3E40,
                                 .darkest = 0x2E2F30}}) {
    SCOPED_TRACE(check.name);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(check.focus);
    const test::Image image = drawn(*frame, check.dark);
    const auto at = [&](float x, float y) {
      return pixel_at(image, *frame, x, y);
    };
    EXPECT_TRUE(is_near(at(-4, 100), check.surface));
    EXPECT_TRUE(is_near(at(-3, 100), check.light));
    EXPECT_TRUE(is_near(at(-1, 100), check.surface));
    EXPECT_TRUE(is_near(at(300, 100), check.surface));
    EXPECT_TRUE(is_near(at(302, 100), check.shade));
    EXPECT_TRUE(is_near(at(303, 100), check.darkest));
    EXPECT_TRUE(is_near(at(150, 203), check.darkest));
    // the title bar with the line below it
    EXPECT_TRUE(is_near(at(0, -20), check.first));
    EXPECT_TRUE(is_near(at(299, -20), check.last));
    EXPECT_TRUE(is_near(at(299, -2), check.last));
    EXPECT_TRUE(is_near(at(150, -1), check.surface));
    // the stripes end two before the buttons
    for (const float y : {-18.0F, -16.0F, -4.0F}) {
      EXPECT_TRUE(is_near(at(250, y), check.stripe)) << y;
      EXPECT_FALSE(is_near(at(250, y + 1), check.stripe)) << y;
      EXPECT_FALSE(is_near(at(251, y), check.stripe)) << y;
    }
    // the shadow on white
    if (check.dark) {
      EXPECT_TRUE(is_near(at(304, 100), 0xFFFFFF));
    } else {
      EXPECT_TRUE(is_near(at(304, 100), 0x8A8A8A));
      EXPECT_GT(at(309, 100).r, at(304, 100).r);
      EXPECT_GT(at(315, 100).r, 245);
    }
    EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
  }
}

TEST(SerenityOsWindowTest, SinksThePressedButton) {
  // What is tested: the three buttons at rest, under the mouse and pressed, and
  //   the number of black pixels of their signs.
  // Success criteria: raised at rest, lighter under the mouse, sunken when
  //   pressed; the triangles have 2, 4 and 6 pixels, the cross more.
  // Why it matters: the edge is the only answer to the click, the sign is what
  //   tells the buttons apart.
  for (const Region button :
       {Region::minimize_button, Region::zoom_button, Region::close_button}) {
    SCOPED_TRACE(static_cast<int>(button));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect area = frame->button_rect(button);
    const test::Image rest = drawn(*frame);
    EXPECT_TRUE(
        is_near(pixel_at(rest, *frame, area.x0 + 7, area.y0), 0xFFFFFF));
    EXPECT_TRUE(
        is_near(pixel_at(rest, *frame, area.x0 + 2, area.y0 + 2), 0xD4D0C8));
    EXPECT_EQ(count_in_button(rest, *frame, area.x0, 0x000000),
              button == Region::close_button ? 40 : 12);
    frame->set_hover(button);
    const test::Image over = drawn(*frame);
    EXPECT_TRUE(
        is_near(pixel_at(over, *frame, area.x0 + 2, area.y0 + 2), 0xE3DFDB));
    frame->set_pressed(button, true);
    const test::Image pressed = drawn(*frame);
    EXPECT_TRUE(
        is_near(pixel_at(pressed, *frame, area.x0 + 7, area.y0), 0x404040));
  }
}

TEST(SerenityOsWindowTest, LeavesOutTheButtonsAWindowDoesWithout) {
  // What is tested: windows that cannot be maximized, neither maximized nor
  //   minimized, and not closed.
  // Success criteria: the button is not there and the others move up to the
  //   right without a gap, as in SerenityOS.
  // Why it matters: a button that does nothing would look broken.
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button),
            (gfx::Rect{268, -18, 283, -3}));
  EXPECT_EQ(fixed->region_at({260, -10}), Region::title_bar);

  const auto dialog =
      make_frame(WindowLook::titled,
                 WindowFlag::not_zoomable | WindowFlag::not_minimizable);
  EXPECT_TRUE(dialog->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(dialog->button_rect(Region::close_button),
            (gfx::Rect{283, -18, 298, -3}));

  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{283, -18, 298, -3}));
}

}  // namespace
