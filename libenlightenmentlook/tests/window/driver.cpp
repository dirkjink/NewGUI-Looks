// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenmentlook/enlightenment_look.hpp>

#include <gtest/gtest.h>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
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
  auto frame =
      enlightenmentlook::create_enlightenment_look()->create_window_decorator(
          text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Enlightenment");
  return frame;
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(EnlightenmentWindowTest, PutsTheButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: minimize, maximize, close from the left, with their
  //   middles 63.5, 40.5 and 11.5 from the right edge and from the top;
  //   the title bar is 23 high; every part answers to a click in its middle.
  // Why it matters: it is Enlightenment's order; users close windows without
  //   looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(middle(frame->button_rect(Region::close_button)),
            (gfx::Point{288.5F, -11.5F}));
  EXPECT_EQ(middle(frame->button_rect(Region::zoom_button)),
            (gfx::Point{259.5F, -11.5F}));
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{236.5F, -11.5F}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -23, 300, 0}));
  EXPECT_EQ(frame->region_at({288.5F, -11.5F}), Region::close_button);
  EXPECT_EQ(frame->region_at({259.5F, -11.5F}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({236.5F, -11.5F}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -11}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(EnlightenmentWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be maximized.
  // Success criteria: it has no such button, and minimize takes its place
  //   beside close.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto frame = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{259.5F, -11.5F}));
}

TEST(EnlightenmentWindowTest, FramesWindowsByTheirLook) {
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

TEST(EnlightenmentWindowTest, ResizesAtEveryEdge) {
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
  const look::Palette palette = enlightenmentlook::enlightenment_palette(dark);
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

TEST(EnlightenmentWindowTest, KeepsTheContentSquare) {
  // What is tested: content_shape() of a titled window.
  // Success criteria: none, which leaves the content its rectangle.
  // Why it matters: the content is cut to this shape; the theme's windows have
  //   square corners.
  EXPECT_TRUE(make_frame(WindowLook::titled)->content_shape().rect.is_empty());
}

TEST(EnlightenmentWindowTest, DrawsTheTitleBarOfTheTheme) {
  // What is tested: the frame of a window with and without the focus, light
  //   and dark, rendered: the title bar, the shadow beside, above and below the
  //   window, and the content.
  // Success criteria: the colors and opacities measured in the theme, the
  //   shadow weaker without the focus; the content is left untouched.
  // Why it matters: only the shadow sets windows of the same color apart;
  //   drawing into the content would cover the application.
  struct Case {
    bool dark;
    bool focus;
    std::uint8_t bar;
    // of the shadow, three pixels from the edge and below it, one above it
    float beside;
    float below;
    float above;
  };
  for (const Case& check : {Case{.dark = false,
                                 .focus = true,
                                 .bar = 0x77,
                                 .beside = 0.180F,
                                 .below = 0.392F,
                                 .above = 0.067F},
                            Case{.dark = false,
                                 .focus = false,
                                 .bar = 0xD8,
                                 .beside = 0.090F,
                                 .below = 0.196F,
                                 .above = 0.035F},
                            Case{.dark = true,
                                 .focus = true,
                                 .bar = 0x20,
                                 .beside = 0.180F,
                                 .below = 0.392F,
                                 .above = 0.067F},
                            Case{.dark = true,
                                 .focus = false,
                                 .bar = 0x40,
                                 .beside = 0.090F,
                                 .below = 0.196F,
                                 .above = 0.035F}}) {
    SCOPED_TRACE(testing::Message() << check.dark << check.focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(check.focus);
    const gfx::Rect bounds = frame->bounds();
    const test::Image image = drawn(*frame, check.dark);
    const auto at = [&](float x, float y) {
      return image.at(static_cast<std::int32_t>(x - bounds.x0),
                      static_cast<std::int32_t>(y - bounds.y0));
    };
    EXPECT_LE(std::abs(at(100, -23).r - check.bar), 1);
    EXPECT_LE(std::abs(at(100, -1).r - check.bar), 1);
    // over white
    const auto opacity = [&at](float x, float y) {
      return 1 - (static_cast<float>(at(x, y).r) / 255);
    };
    EXPECT_NEAR(opacity(-3, 100), check.beside, 0.025F);
    EXPECT_NEAR(opacity(150, 202), check.below, 0.025F);
    EXPECT_NEAR(opacity(150, -24), check.above, 0.025F);
    EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
  }
}

TEST(EnlightenmentWindowTest, MarksThePressedButton) {
  // What is tested: the buttons at rest, under the mouse, pressed, and in a
  //   window without the focus, light and dark: a pixel of the sign and one of
  //   the bar beside it.
  // Success criteria: the measured colors; nothing under the mouse, as in the
  //   theme; the pressed sign has another color, the bar stays as it is.
  // Why it matters: the sign is all there is of a button; its color must tell
  //   that a press was taken, and which window has the focus.
  struct Case {
    bool dark;
    std::uint32_t bar;
    std::uint32_t rest;
    std::uint32_t pressed;
    std::uint32_t inactive;
  };
  const auto is_near = [](const test::Rgba8& pixel, std::uint32_t color) {
    return std::abs(pixel.r - static_cast<int>(color >> 16U)) <= 12 &&
           std::abs(pixel.b - static_cast<int>(color & 0xFFU)) <= 12;
  };
  for (const Case& check : {Case{.dark = false,
                                 .bar = 0x778899,
                                 .rest = 0xE0E0E0,
                                 .pressed = 0x303030,
                                 .inactive = 0x505050},
                            Case{.dark = true,
                                 .bar = 0x202020,
                                 .rest = 0xFFFFFF,
                                 .pressed = 0xDCDCDC,
                                 .inactive = 0xA0A0A0}}) {
    for (const Region button :
         {Region::close_button, Region::minimize_button, Region::zoom_button}) {
      SCOPED_TRACE(testing::Message()
                   << check.dark << static_cast<int>(button));
      const auto frame = make_frame(WindowLook::titled);
      const gfx::Rect bounds = frame->bounds();
      const gfx::Rect area = frame->button_rect(button);
      const auto x = static_cast<std::int32_t>(area.x0 - bounds.x0);
      const auto y = static_cast<std::int32_t>(area.y0 - bounds.y0);
      // the crossing of close, the tips of the others
      std::int32_t row = 11;
      if (button != Region::close_button) {
        row = button == Region::zoom_button ? 10 : 12;
      }
      const auto shows = [&](std::uint32_t color) {
        const test::Image image = drawn(*frame, check.dark);
        return is_near(image.at(x + 11, y + row), color) &&
               is_near(image.at(x + 1, y + 11), check.bar);
      };
      EXPECT_TRUE(shows(check.rest));
      frame->set_hover(button);
      EXPECT_TRUE(shows(check.rest));
      frame->set_pressed(button, true);
      EXPECT_TRUE(shows(check.pressed));
      frame->set_pressed(button, false);
      frame->set_hover(Region::none);
      frame->set_focus(false);
      const test::Image image = drawn(*frame, check.dark);
      EXPECT_TRUE(is_near(image.at(x + 11, y + row), check.inactive));
    }
  }
}

}  // namespace
