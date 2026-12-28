// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libelementarylook/elementary_look.hpp>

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

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  auto frame =
      elementarylook::create_elementary_look()->create_window_decorator(
          text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Elementary");
  return frame;
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(ElementaryWindowTest, ClosesAtTheLeft) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: close at the left edge, maximize at the right one with
  //   minimize beside it, each a square of 24; the title bar is 24 high; every
  //   part answers to a click in its middle.
  // Why it matters: it is elementary's order, the reverse of other desktops;
  //   users close windows without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{0, -24, 24, 0}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{276, -24, 300, 0}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{252, -24, 276, 0}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -24, 300, 0}));
  EXPECT_EQ(frame->region_at({12, -12}), Region::close_button);
  EXPECT_EQ(frame->region_at({288, -12}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({264, -12}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -12}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(ElementaryWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be maximized, and one narrower than
  //   its buttons.
  // Success criteria: the first has no such button, and minimize takes its
  //   place at the right edge; the title bar of the second has room for all
  //   three.
  // Why it matters: a gap would look like a button that failed to draw, and
  //   buttons over each other could not be hit.
  const auto frame = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{276, -24, 300, 0}));
  const auto narrow = make_frame(WindowLook::titled);
  narrow->set_content_size({20, 20});
  EXPECT_EQ(narrow->title_bar_rect().width(), 72);
  EXPECT_FALSE(narrow->button_rect(Region::close_button)
                   .intersects(narrow->button_rect(Region::minimize_button)));
}

TEST(ElementaryWindowTest, RoundsTheContentsLowerCorners) {
  // What is tested: content_shape() of a titled and of a bordered window.
  // Success criteria: round corners of 6 at the bottom of the titled one;
  //   square ones for the other.
  // Why it matters: the content would otherwise stick out of the frame's round
  //   corners.
  const gfx::RRect titled = make_frame(WindowLook::titled)->content_shape();
  EXPECT_EQ(titled.rect, (gfx::Rect{0, 0, 300, 200}));
  EXPECT_EQ(titled.radii.bl, 6);
  EXPECT_EQ(titled.radii.br, 6);
  EXPECT_EQ(titled.radii.tl, 0);
  EXPECT_EQ(make_frame(WindowLook::bordered)->content_shape().radii.br, 0);
}

TEST(ElementaryWindowTest, FramesWindowsByTheirLook) {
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

TEST(ElementaryWindowTest, ResizesAtEveryEdge) {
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

TEST(ElementaryWindowTest, DrawsTheTitleBarOfTheTheme) {
  // What is tested: the frame of a window with and without the focus, light
  //   and dark, rendered: a pixel of the title bar's first and last row, of the
  //   line beside, above and below the window, of the shadow next to it, and of
  //   the content.
  // Success criteria: the colors and opacities measured in the theme; the
  //   content is left untouched.
  // Why it matters: line and shadow set windows of the same gray apart;
  //   drawing into the content would cover the application.
  struct Case {
    bool dark;
    bool focus;
    std::uint8_t top;
    std::uint8_t bottom;
    float beside;
    float above;
    float below;
    float shadow;
  };
  for (const Case& check : {Case{.dark = false,
                                 .focus = true,
                                 .top = 0xE5,
                                 .bottom = 0xDF,
                                 .beside = 0.345F,
                                 .above = 0.26F,
                                 .below = 0.574F,
                                 .shadow = 0.158F},
                            Case{.dark = false,
                                 .focus = false,
                                 .top = 0xEA,
                                 .bottom = 0xEA,
                                 .beside = 0.249F,
                                 .above = 0.205F,
                                 .below = 0.395F,
                                 .shadow = 0.034F},
                            Case{.dark = true,
                                 .focus = true,
                                 .top = 0x32,
                                 .bottom = 0x2C,
                                 .beside = 0.824F,
                                 .above = 0.784F,
                                 .below = 0.902F,
                                 .shadow = 0.265F},
                            Case{.dark = true,
                                 .focus = false,
                                 .top = 0x39,
                                 .bottom = 0x39,
                                 .beside = 0.77F,
                                 .above = 0.745F,
                                 .below = 0.833F,
                                 .shadow = 0.059F}}) {
    SCOPED_TRACE(testing::Message() << check.dark << check.focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(check.focus);
    const gfx::Rect bounds = frame->bounds();
    gfx::Canvas canvas(bounds);
    const gfx::extension::Caps caps;
    const look::Palette palette =
        elementarylook::elementary_palette(check.dark);
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text::TextSystem::get_default(),
                              .scale = 1};
    frame->draw(context);
    gfx::SkiaBackend backend;
    const auto image = test::render_to_image(backend, *canvas.finish());
    ASSERT_TRUE(image.has_value());
    const auto at = [&](float x, float y) {
      return image->at(static_cast<std::int32_t>(x - bounds.x0),
                       static_cast<std::int32_t>(y - bounds.y0));
    };
    EXPECT_LE(std::abs(at(60, -1).r - check.bottom), 1);
    EXPECT_LE(std::abs(at(60, -24).r - check.top), 1);
    const auto opacity = [&at](float x, float y) {
      return 1 - (static_cast<float>(at(x, y).r) / 255);
    };
    EXPECT_NEAR(opacity(-1, 100), check.beside, 0.04F);
    EXPECT_NEAR(opacity(150, -25), check.above, 0.04F);
    EXPECT_NEAR(opacity(150, 200), check.below, 0.04F);
    EXPECT_NEAR(opacity(-2, 100), check.shadow, 0.04F);
    EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
  }
}

TEST(ElementaryWindowTest, FadesThePressedButton) {
  // What is tested: the middle of the close button's cross at rest, under the
  //   mouse and pressed, and without the window's focus.
  // Success criteria: the text color at rest and under the mouse, as in the
  //   theme; paler while pressed; the measured gray without the focus.
  // Why it matters: a pressed button that looks the same gives no sign that a
  //   release will close the window.
  const auto frame = make_frame(WindowLook::titled);
  const gfx::Rect bounds = frame->bounds();
  const gfx::Point center = middle(frame->button_rect(Region::close_button));
  const auto cross = [&] {
    gfx::Canvas canvas(bounds);
    const gfx::extension::Caps caps;
    const look::Palette palette = elementarylook::elementary_palette(false);
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text::TextSystem::get_default(),
                              .scale = 1};
    frame->draw(context);
    gfx::SkiaBackend backend;
    const auto image = test::render_to_image(backend, *canvas.finish());
    return image.has_value()
               ? int{image
                         ->at(static_cast<std::int32_t>(center.x - bounds.x0),
                              static_cast<std::int32_t>(center.y - bounds.y0))
                         .r}
               : -1;
  };
  EXPECT_NEAR(cross(), 0x33, 4);
  frame->set_hover(Region::close_button);
  EXPECT_NEAR(cross(), 0x33, 4);
  frame->set_pressed(Region::close_button, true);
  EXPECT_NEAR(cross(), 0x79, 4);
  frame->set_pressed(Region::close_button, false);
  frame->set_focus(false);
  EXPECT_NEAR(cross(), 0x8E, 4);
}

}  // namespace
