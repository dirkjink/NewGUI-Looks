// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcosmiclook/cosmic_look.hpp>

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
#include <memory>
#include <utility>

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  auto frame = cosmiclook::create_cosmic_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Cosmic");
  return frame;
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(CosmicWindowTest, HasItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: minimize, maximize and close from left to right, 40
  //   apart, each 32 wide and 8 from the bar's edges; the title bar is 48 high;
  //   every part answers to a click in its middle.
  // Why it matters: users close windows without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{260, -40, 292, -8}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{220, -40, 252, -8}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{180, -40, 212, -8}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -48, 300, 0}));
  EXPECT_EQ(frame->region_at({276, -24}), Region::close_button);
  EXPECT_EQ(frame->region_at({236, -24}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({196, -24}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -24}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(CosmicWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be maximized, and one narrower than
  //   its buttons.
  // Success criteria: the first has no such button, and minimize takes its
  //   place; the title bar of the second has room for all three.
  // Why it matters: a gap would look like a button that failed to draw, and
  //   buttons over each other could not be hit.
  const auto frame = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{220, -40, 252, -8}));
  const auto narrow = make_frame(WindowLook::titled);
  narrow->set_content_size({20, 20});
  EXPECT_EQ(narrow->title_bar_rect().width(), 128);
  EXPECT_GE(narrow->button_rect(Region::minimize_button).x0, 0);
}

TEST(CosmicWindowTest, RoundsTheContentsLowerCorners) {
  // What is tested: content_shape() of a titled and of a bordered window.
  // Success criteria: round corners of 7, inside the line of one pixel around
  //   the window's 8, at the bottom of the titled one; square ones for the
  //   other.
  // Why it matters: the content would otherwise stick out of the frame's round
  //   corners.
  const gfx::RRect titled = make_frame(WindowLook::titled)->content_shape();
  EXPECT_EQ(titled.rect, (gfx::Rect{0, 0, 300, 200}));
  EXPECT_EQ(titled.radii.bl, 7);
  EXPECT_EQ(titled.radii.br, 7);
  EXPECT_EQ(titled.radii.tl, 0);
  EXPECT_EQ(make_frame(WindowLook::bordered)->content_shape().radii.br, 0);
}

TEST(CosmicWindowTest, FramesWindowsByTheirLook) {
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

TEST(CosmicWindowTest, ResizesAtEveryEdge) {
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

// The pixels of a frame, by the frame's own coordinates.
class Picture {
 public:
  Picture(look::WindowDecorator& frame, bool dark) : bounds_(frame.bounds()) {
    gfx::Canvas canvas(bounds_);
    const gfx::extension::Caps caps;
    const look::Palette palette = cosmiclook::cosmic_palette(dark);
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text::TextSystem::get_default(),
                              .scale = 1};
    frame.draw(context);
    gfx::SkiaBackend backend;
    auto image = test::render_to_image(backend, *canvas.finish());
    if (!image.has_value()) {
      ADD_FAILURE() << image.error().message;
      return;
    }
    image_ = *std::move(image);
  }

  [[nodiscard]] std::uint32_t at(float x, float y) const {
    const test::Rgba8 color =
        image_.at(static_cast<std::int32_t>(x - bounds_.x0),
                  static_cast<std::int32_t>(y - bounds_.y0));
    return (std::uint32_t{color.r} << 16U) | (std::uint32_t{color.g} << 8U) |
           color.b;
  }

  // The opacity of the black at a pixel over the white of the picture.
  [[nodiscard]] float shade(float x, float y) const {
    return 1 - (static_cast<float>(at(x, y) & 0xFFU) / 255);
  }

 private:
  gfx::Rect bounds_;
  test::Image image_;
};

TEST(CosmicWindowTest, MarksTheWindowWithTheFocus) {
  // What is tested: the frame of a window with and without the focus, light
  //   and dark, rendered: a pixel of the title bar, of the line beside the
  //   window, of what lies around that, and of the content.
  // Success criteria: the title bar in the window's color; a gray line; with
  //   the focus three pixels of the accent around it, without it none; the
  //   content is left untouched.
  // Why it matters: windows and their title bars have one color with and
  //   without the focus: the line in the accent is what shows where one types.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const auto frame = make_frame(WindowLook::titled);
    const std::uint32_t accent = dark ? 0x63D0DF : 0x00525A;
    const Picture active(*frame, dark);
    EXPECT_EQ(active.at(60, -24), dark ? 0x1B1B1BU : 0xD7D7D7U);
    EXPECT_EQ(active.at(-1, 100), dark ? 0x444444U : 0xB0B0B0U);
    EXPECT_EQ(active.at(-2, 100), accent);
    EXPECT_EQ(active.at(-4, 100), accent);
    EXPECT_NE(active.at(-5, 100), accent);
    EXPECT_EQ(active.at(150, 203), accent);
    EXPECT_EQ(active.at(150, 100), 0xFFFFFFU);
    frame->set_focus(false);
    const Picture inactive(*frame, dark);
    EXPECT_EQ(inactive.at(60, -24), dark ? 0x1B1B1BU : 0xD7D7D7U);
    EXPECT_EQ(inactive.at(-1, 100), dark ? 0x444444U : 0xB0B0B0U);
    EXPECT_NE(inactive.at(-2, 100), accent);
  }
}

TEST(CosmicWindowTest, ThrowsTheMeasuredShadow) {
  // What is tested: the shadow beside, above and below a window, light and
  //   dark, with and without the focus, next to its outermost line and 10
  //   pixels away.
  // Success criteria: the opacities measured in pictures of COSMIC's
  //   compositor, but for 2.5 %; nothing at the edge of the bounds.
  // Why it matters: windows of the same gray lie over each other; a shadow cut
  //   off at the bounds would show as a box around the window.
  struct Case {
    bool dark;
    bool focus;
    float beside;
    float beside_far;
    float above;
    float below;
  };
  for (const Case& check : {Case{.dark = false,
                                 .focus = true,
                                 .beside = 0.180F,
                                 .beside_far = 0.078F,
                                 .above = 0.102F,
                                 .below = 0.204F},
                            Case{.dark = false,
                                 .focus = false,
                                 .beside = 0.157F,
                                 .beside_far = 0.078F,
                                 .above = 0.098F,
                                 .below = 0.173F},
                            Case{.dark = true,
                                 .focus = true,
                                 .beside = 0.231F,
                                 .beside_far = 0.098F,
                                 .above = 0.133F,
                                 .below = 0.263F},
                            Case{.dark = true,
                                 .focus = false,
                                 .beside = 0.204F,
                                 .beside_far = 0.102F,
                                 .above = 0.129F,
                                 .below = 0.224F}}) {
    SCOPED_TRACE(testing::Message() << check.dark << check.focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(check.focus);
    const Picture picture(*frame, check.dark);
    const float lines = check.focus ? 4 : 1;
    EXPECT_NEAR(picture.shade(-lines - 1, 100), check.beside, 0.025F);
    EXPECT_NEAR(picture.shade(-lines - 11, 100), check.beside_far, 0.025F);
    EXPECT_NEAR(picture.shade(150, -48 - lines - 1), check.above, 0.025F);
    EXPECT_NEAR(picture.shade(150, 200 + lines), check.below, 0.025F);
    const gfx::Rect bounds = frame->bounds();
    EXPECT_LT(picture.shade(bounds.x0, 100), 0.01F);
    EXPECT_LT(picture.shade(150, bounds.y1 - 1), 0.01F);
  }
}

TEST(CosmicWindowTest, ShowsTheMouseOnAButton) {
  // What is tested: the close button at rest, under the mouse and pressed, and
  //   without the window's focus: the middle of its cross and its circle beside
  //   that.
  // Success criteria: the cross in the accent, without the focus in gray; no
  //   circle at rest, the measured grays under the mouse and pressed.
  // Why it matters: a pressed button that looks the same gives no sign that a
  //   release will close the window.
  const auto frame = make_frame(WindowLook::titled);
  const gfx::Point center = middle(frame->button_rect(Region::close_button));
  const auto check = [&](std::uint32_t cross, std::uint32_t circle) {
    const Picture picture(*frame, false);
    EXPECT_NEAR(static_cast<int>(picture.at(center.x, center.y) & 0xFFU),
                static_cast<int>(cross & 0xFFU), 1);
    EXPECT_NEAR(static_cast<int>(picture.at(center.x + 10, center.y) & 0xFFU),
                static_cast<int>(circle & 0xFFU), 1);
  };
  check(0x00525A, 0xD7D7D7);
  frame->set_hover(Region::close_button);
  check(0x00525A, 0xC0C0C0);
  frame->set_pressed(Region::close_button, true);
  check(0x00525A, 0xCACACA);
  frame->set_pressed(Region::close_button, false);
  frame->set_hover(Region::none);
  frame->set_focus(false);
  check(0x7F7F7F, 0xD7D7D7);
}

}  // namespace
