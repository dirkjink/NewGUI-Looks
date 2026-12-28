// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgemlook/gem_look.hpp>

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

#include <algorithm>
#include <array>
#include <cstddef>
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
  auto frame = gemlook::create_gem_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Open");
  return frame;
}

TEST(GemWindowTest, PutsTheButtonsAtBothEnds) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at(); the same of a
  //   floating one, and the bounds of one that cannot be resized.
  // Success criteria: the measured places: a line around the window, above it a
  //   title bar of 18 with the button that closes at its left end, and at the
  //   right end those that minimize and maximize, each 19 wide; the floating
  //   one has the first button alone; the bounds have room for the shadow of 2
  //   below and at the right, or for the strip of 4 that resizes.
  // Why it matters: users find the buttons without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -18, 300, 0}));
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-5, -23, 305, 205}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{0, -18, 19, 0}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{262, -18, 281, 0}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{281, -18, 300, 0}));
  EXPECT_EQ(frame->region_at({6, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({270, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({290, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);

  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            (gfx::Rect{-1, -19, 303, 203}));

  const auto floating = make_frame(WindowLook::floating);
  EXPECT_EQ(floating->title_bar_rect(), frame->title_bar_rect());
  EXPECT_EQ(floating->button_rect(Region::close_button),
            frame->button_rect(Region::close_button));
  EXPECT_TRUE(floating->button_rect(Region::zoom_button).is_empty());
  EXPECT_TRUE(floating->button_rect(Region::minimize_button).is_empty());
}

TEST(GemWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has a line but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered =
      make_frame(WindowLook::bordered, WindowFlag::not_resizable);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-1, -1, 301, 201}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(GemWindowTest, ResizesByAStripAroundIt) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: the line around the window and 4 pixels outside it
  //   resize, by the corner within 20 of it; the areas lie in the window's
  //   bounds, and none covers the content or the title bar; none for a fixed
  //   window.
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
  EXPECT_EQ(region_at({-3, -20}), Region::left_top_corner);
  EXPECT_EQ(region_at({15, -20}), Region::left_top_corner);
  EXPECT_EQ(region_at({-3, -10}), Region::left_top_corner);
  EXPECT_EQ(region_at({150, -20}), Region::top_border);
  EXPECT_EQ(region_at({150, -17}), Region::none);
  EXPECT_EQ(region_at({290, -20}), Region::right_top_corner);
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
  // in the place of the application, whose content stays
  canvas.fill_rect(frame.bounds(), {.color = gfx::Color{1, 0, 1, 1}});
  const gfx::extension::Caps caps;
  const look::Palette palette = gemlook::gem_palette(false);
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

TEST(GemWindowTest, DrawsTheFrameOfGEM) {
  // What is tested: the frame of a window with and without the focus, rendered:
  //   its line, its shadow, its title bar, and the content.
  // Success criteria: the measured ones: a black line around it, a shadow of 2
  //   which begins a pixel from the corners, and a line below the title bar;
  //   with the focus every other row of the bar has dots, but not around the
  //   title; without it the bar is white; nothing is drawn on the content.
  // Why it matters: the dots are what tells the active window; drawing into the
  //   content would cover the application.
  for (const bool focus : {true, false}) {
    SCOPED_TRACE(focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(focus);
    const test::Image image = drawn(*frame);
    const auto at = [&](float x, float y) {
      return pixel_at(image, *frame, x, y);
    };
    EXPECT_TRUE(is_near(at(150, 100), 0xFF00FF));
    EXPECT_TRUE(is_near(at(0, 0), 0xFF00FF));
    EXPECT_TRUE(is_near(at(299, 199), 0xFF00FF));
    EXPECT_TRUE(is_near(at(-1, 100), 0x000000));
    EXPECT_TRUE(is_near(at(-2, 100), 0xFF00FF));
    for (const float x : {300.0F, 301.0F, 302.0F}) {
      EXPECT_TRUE(is_near(at(x, 100), 0x000000)) << x;
      EXPECT_TRUE(is_near(at(150, x - 100), 0x000000)) << x;
    }
    EXPECT_TRUE(is_near(at(303, 100), 0xFF00FF));
    // where the shadow begins
    EXPECT_TRUE(is_near(at(301, -19), 0xFF00FF));
    EXPECT_TRUE(is_near(at(301, -18), 0x000000));
    EXPECT_TRUE(is_near(at(-1, 201), 0xFF00FF));
    EXPECT_TRUE(is_near(at(0, 201), 0x000000));
    // the title bar
    EXPECT_TRUE(is_near(at(100, -19), 0x000000));
    EXPECT_TRUE(is_near(at(100, -18), focus ? 0x808080 : 0xFFFFFF));
    EXPECT_TRUE(is_near(at(100, -17), 0xFFFFFF));
    EXPECT_TRUE(is_near(at(100, -2), focus ? 0x808080 : 0xFFFFFF));
    EXPECT_TRUE(is_near(at(100, -1), 0x000000));
    EXPECT_TRUE(is_near(at(140, -18), 0xFFFFFF));
    // the double line between a button and the title
    EXPECT_TRUE(is_near(at(16, -10), 0xFFFFFF));
    EXPECT_TRUE(is_near(at(17, -10), 0x000000));
    EXPECT_TRUE(is_near(at(18, -10), 0x000000));
    EXPECT_TRUE(is_near(at(262, -10), 0x000000));
    EXPECT_TRUE(is_near(at(263, -10), 0x000000));
    EXPECT_TRUE(is_near(at(264, -10), 0xFFFFFF));
  }
}

TEST(GemWindowTest, FramesDialogsTwice) {
  // What is tested: a modal window, which has no title bar.
  // Success criteria: the measured frame of a dialog: a line, 2 white pixels
  //   and a line of 2; no shadow.
  // Why it matters: the frame says that the dialog wants an answer first.
  const auto dialog = make_frame(WindowLook::modal, WindowFlag::not_resizable);
  EXPECT_EQ(dialog->bounds(), (gfx::Rect{-5, -5, 305, 205}));
  const test::Image image = drawn(*dialog);
  constexpr std::array<std::uint32_t, 6> colors{0x000000, 0xFFFFFF, 0xFFFFFF,
                                                0x000000, 0x000000, 0xFF00FF};
  for (std::int32_t i = 0; i < 6; i++) {
    const std::uint32_t expected = colors.at(static_cast<std::size_t>(i));
    EXPECT_TRUE(is_near(image.at(i, 100), expected)) << i;
    EXPECT_TRUE(is_near(image.at(100, i), expected)) << i;
    EXPECT_TRUE(is_near(image.at(309 - i, 100), expected)) << i;
    EXPECT_TRUE(is_near(image.at(100, 209 - i), expected)) << i;
  }
}

TEST(GemWindowTest, ResizesDocumentsByTheBoxInTheCorner) {
  // What is tested: resize_rect() of a document window, what is drawn there;
  //   the same of one that cannot be resized, and of one whose content is
  //   30 x 30.
  // Success criteria: a box of 19 in the lower right corner of the content,
  //   which belongs to the footprint, with a black sign of 7 x 11 with a white
  //   line; nothing for the fixed window; the small one is resized outside it.
  // Why it matters: it is where GEM resizes a window, between the two
  //   scroll bars; a window whose footprint left it out would get no clicks
  //   there.
  const auto frame = make_frame(WindowLook::document);
  const gfx::Rect corner{281, 181, 300, 200};
  EXPECT_EQ(frame->resize_rect(), corner);
  EXPECT_EQ(frame->region_at({290, 190}), Region::right_bottom_corner);
  EXPECT_TRUE(std::ranges::contains(frame->footprint(), corner));
  const test::Image image = drawn(*frame);
  EXPECT_TRUE(is_near(pixel_at(image, *frame, 281, 190), 0x000000));
  EXPECT_TRUE(is_near(pixel_at(image, *frame, 290, 181), 0x000000));
  EXPECT_TRUE(is_near(pixel_at(image, *frame, 283, 183), 0xFFFFFF));
  EXPECT_EQ(count_in(image, *frame, corner.inset_by_copy(1, 1), 0x000000),
            (7 * 11) - 7);
  EXPECT_TRUE(is_near(pixel_at(image, *frame, 280, 190), 0xFF00FF));
  const auto fixed =
      make_frame(WindowLook::document, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_rect().is_empty());
  frame->set_content_size({30, 30});
  EXPECT_FALSE(frame->resize_rect().intersects({0, 0, 30, 30}));
}

TEST(GemWindowTest, AnswersThePressedButton) {
  // What is tested: the three buttons at rest, pressed and without the focus,
  //   and the number of black pixels of their signs.
  // Success criteria: white with a black sign, and exactly the other way round
  //   when pressed, as measured; gray signs without the focus; no two have the
  //   same sign.
  // Why it matters: this is the only answer to the click, the sign is what
  //   tells the buttons apart.
  std::vector<int> signs;
  for (const Region button :
       {Region::minimize_button, Region::close_button, Region::zoom_button}) {
    SCOPED_TRACE(static_cast<int>(button));
    const auto frame = make_frame(WindowLook::titled);
    gfx::Rect area = frame->button_rect(button);
    // without the lines beside and below it
    area.y1 -= 1;
    if (button == Region::close_button) {
      area.x1 -= 2;
    } else {
      area.x0 += 2;
    }
    const test::Image rest = drawn(*frame);
    const int black = count_in(rest, *frame, area, 0x000000);
    signs.push_back(black);
    EXPECT_GT(black, 40);
    EXPECT_LT(black, 77);
    frame->set_pressed(button, true);
    const test::Image pressed = drawn(*frame);
    EXPECT_EQ(count_in(pressed, *frame, area, 0xFFFFFF), black);
    EXPECT_EQ(count_in(pressed, *frame, area, 0x000000), (17 * 17) - black);
    frame->set_pressed(button, false);
    frame->set_focus(false);
    EXPECT_EQ(count_in(drawn(*frame), *frame, area, 0x808080), black);
  }
  EXPECT_NE(signs.at(0), signs.at(1));
  EXPECT_NE(signs.at(0), signs.at(2));
  EXPECT_NE(signs.at(1), signs.at(2));
}

TEST(GemWindowTest, LeavesOutTheButtonsAWindowDoesWithout) {
  // What is tested: windows that cannot be maximized, neither maximized nor
  //   minimized, and not closed.
  // Success criteria: the buttons are missing, the one that maximizes moves to
  //   the right end without the other, and the title takes the room.
  // Why it matters: a button that looks as if it worked but does nothing would
  //   look broken.
  const gfx::Rect last{281, -18, 300, 0};
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button), last);
  const auto kept = make_frame(WindowLook::titled, WindowFlag::not_minimizable);
  EXPECT_TRUE(kept->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(kept->button_rect(Region::zoom_button), last);

  const auto dialog =
      make_frame(WindowLook::titled,
                 WindowFlag::not_zoomable | WindowFlag::not_minimizable);
  EXPECT_EQ(dialog->region_at({290, -10}), Region::title_bar);
  EXPECT_TRUE(is_near(pixel_at(drawn(*dialog), *dialog, 281, -10), 0x808080));

  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->region_at({6, -10}), Region::title_bar);
  EXPECT_TRUE(is_near(pixel_at(drawn(*open), *open, 17, -10), 0x808080));
}

}  // namespace
