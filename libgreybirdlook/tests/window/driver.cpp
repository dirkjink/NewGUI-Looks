// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgreybirdlook/greybird_look.hpp>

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

#include <cstdint>
#include <cstdlib>
#include <memory>
#include <utility>

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  auto frame = greybirdlook::create_greybird_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Greybird");
  return frame;
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(GreybirdWindowTest, PutsTheButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: minimize, maximize, close from the left, with their
  //   middles 58, 36 and 14 from the right edge and 12 below the top; the
  //   title bar is 23 high; every part answers to a click in its middle.
  // Why it matters: it is Xfwm's order; users close windows without
  // looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(middle(frame->button_rect(Region::close_button)),
            (gfx::Point{286, -11}));
  EXPECT_EQ(middle(frame->button_rect(Region::zoom_button)),
            (gfx::Point{264, -11}));
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{242, -11}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -23, 300, 0}));
  EXPECT_EQ(frame->region_at({286, -11}), Region::close_button);
  EXPECT_EQ(frame->region_at({264, -11}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({242, -11}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -11}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(GreybirdWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be maximized.
  // Success criteria: it has no such button, and minimize takes its place
  //   beside close.
  // Why it matters: Xfwm leaves such a button out; a gap would look like a
  //   button that failed to draw.
  const auto frame = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{264, -11}));
}

TEST(GreybirdWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the shadow but no title bar and
  //   no buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_LT(bordered->bounds().x0, 0);
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(GreybirdWindowTest, ResizesAtEveryEdge) {
  // What is tested: resize_areas() and resize_rect() of a resizable window and
  //   of one that is not.
  // Success criteria: seven areas and the right bottom corner, all in the
  //   bounds and in none of the buttons; none for a fixed window.
  // Why it matters: an area over the close button would resize instead of
  //   close, one outside the bounds would get no mouse.
  const auto frame = make_frame(WindowLook::titled);
  ASSERT_EQ(frame->resize_areas().size(), 7U);
  EXPECT_TRUE(frame->bounds().contains(frame->resize_rect()));
  for (const look::WindowDecorator::ResizeArea& area : frame->resize_areas()) {
    EXPECT_TRUE(frame->bounds().contains(area.rect));
    for (const Region button :
         {Region::close_button, Region::zoom_button, Region::minimize_button}) {
      EXPECT_FALSE(area.rect.intersects(frame->button_rect(button)));
    }
  }
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
}

test::Image drawn(look::WindowDecorator& frame, bool dark) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  const look::Palette palette = greybirdlook::greybird_palette(dark);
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

TEST(GreybirdWindowTest, DrawsTheTitleBarOfTheTheme) {
  // What is tested: the frame of a window with and without the focus, light
  //   and dark, rendered: the first, second and last row of the title bar, the
  //   line beside, above and below the window, the shadow next to it, and the
  //   content.
  // Success criteria: the colors and opacities measured in the theme, which
  //   are the same with and without the focus; the content is left untouched.
  // Why it matters: line and shadow set windows of the same gray apart;
  //   drawing into the content would cover the application.
  struct Case {
    bool dark;
    std::uint8_t first;
    std::uint8_t top;
    std::uint8_t bottom;
    std::uint8_t line;
  };
  for (const Case& check : {Case{.dark = false,
                                 .first = 0xFF,
                                 .top = 0xE3,
                                 .bottom = 0xCE,
                                 .line = 0x93},
                            Case{.dark = true,
                                 .first = 0x41,
                                 .top = 0x3B,
                                 .bottom = 0x3B,
                                 .line = 0x1D}}) {
    for (const bool focus : {true, false}) {
      SCOPED_TRACE(testing::Message() << check.dark << focus);
      const auto frame = make_frame(WindowLook::titled);
      frame->set_focus(focus);
      const gfx::Rect bounds = frame->bounds();
      const test::Image image = drawn(*frame, check.dark);
      const auto at = [&](float x, float y) {
        return image.at(static_cast<std::int32_t>(x - bounds.x0),
                        static_cast<std::int32_t>(y - bounds.y0));
      };
      EXPECT_LE(std::abs(at(30, -23).r - check.first), 1);
      EXPECT_LE(std::abs(at(30, -22).r - check.top), 1);
      EXPECT_LE(std::abs(at(30, -1).r - check.bottom), 1);
      EXPECT_LE(std::abs(at(-1, 100).r - check.line), 1);
      EXPECT_LE(std::abs(at(150, -24).r - check.line), 1);
      EXPECT_LE(std::abs(at(150, 200).r - check.line), 1);
      // over white
      const auto opacity = [&at](float x, float y) {
        return 1 - (static_cast<float>(at(x, y).r) / 255);
      };
      EXPECT_NEAR(opacity(-2, 100), 0.227F, 0.015F);
      EXPECT_NEAR(opacity(150, -25), 0.063F, 0.015F);
      EXPECT_NEAR(opacity(150, 201), 0.263F, 0.015F);
      EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
    }
  }
}

TEST(GreybirdWindowTest, MarksTheButtonUnderTheMouse) {
  // What is tested: the symbols of minimize and maximize at rest, under the
  //   mouse, pressed, and in a window without the focus, light and dark.
  // Success criteria: the measured colors; pressed the accent; maximize is a
  //   plus, whose upright line is where minimize shows the title bar.
  // Why it matters: the symbol's color is what tells which button a click will
  //   hit.
  struct Case {
    bool dark;
    std::uint32_t rest;
    std::uint32_t hover;
    std::uint32_t pressed;
    std::uint32_t inactive;
  };
  const auto is_near = [](const test::Rgba8& pixel, std::uint32_t color) {
    return std::abs(pixel.r - static_cast<int>(color >> 16U)) <= 2 &&
           std::abs(pixel.b - static_cast<int>(color & 0xFFU)) <= 2;
  };
  for (const Case& check : {Case{.dark = false,
                                 .rest = 0x7F7F7F,
                                 .hover = 0x525252,
                                 .pressed = 0x398EE7,
                                 .inactive = 0xC4C4C4},
                            Case{.dark = true,
                                 .rest = 0xFFFFFF,
                                 .hover = 0xB1B1B1,
                                 .pressed = 0x145BA6,
                                 .inactive = 0xBBBBBB}}) {
    for (const Region button : {Region::minimize_button, Region::zoom_button}) {
      SCOPED_TRACE(testing::Message()
                   << check.dark << static_cast<int>(button));
      const auto frame = make_frame(WindowLook::titled);
      const gfx::Rect bounds = frame->bounds();
      const gfx::Point center = middle(frame->button_rect(button));
      const auto symbol = [&](float x, float y) {
        return drawn(*frame, check.dark)
            .at(static_cast<std::int32_t>(center.x + x - bounds.x0),
                static_cast<std::int32_t>(center.y + y - bounds.y0));
      };
      EXPECT_TRUE(is_near(symbol(-3, 0), check.rest));
      EXPECT_EQ(is_near(symbol(0, -3), check.rest),
                button == Region::zoom_button);
      frame->set_hover(button);
      EXPECT_TRUE(is_near(symbol(-3, 0), check.hover));
      frame->set_pressed(button, true);
      EXPECT_TRUE(is_near(symbol(-3, 0), check.pressed));
      frame->set_pressed(button, false);
      frame->set_hover(Region::none);
      frame->set_focus(false);
      EXPECT_TRUE(is_near(symbol(-3, 0), check.inactive));
    }
  }
}

}  // namespace
