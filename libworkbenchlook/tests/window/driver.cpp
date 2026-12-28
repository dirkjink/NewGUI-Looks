// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libworkbenchlook/workbench_look.hpp>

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
  auto frame = workbenchlook::create_workbench_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Open");
  return frame;
}

TEST(WorkbenchWindowTest, PutsTheButtonsAtBothEnds) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at(); the same of one
  //   that cannot be resized and of a floating one.
  // Success criteria: the measured places: a frame of 4 around the window,
  //   above it a title bar of 20 over the whole width with the button that
  //   closes at its left end, and at the right end those that maximize and
  //   minimize; the same if it cannot be resized; the floating one has the
  //   first button alone.
  // Why it matters: users find the buttons without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{-4, -20, 304, 0}));
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-4, -20, 304, 204}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{-4, -20, 16, 0}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{264, -20, 284, 0}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{284, -20, 304, 0}));
  EXPECT_EQ(frame->region_at({6, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({274, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({294, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);

  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            frame->bounds());

  const auto floating = make_frame(WindowLook::floating);
  EXPECT_EQ(floating->title_bar_rect(), frame->title_bar_rect());
  EXPECT_EQ(floating->button_rect(Region::close_button),
            frame->button_rect(Region::close_button));
  EXPECT_TRUE(floating->button_rect(Region::zoom_button).is_empty());
  EXPECT_TRUE(floating->button_rect(Region::minimize_button).is_empty());
}

TEST(WorkbenchWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the frame but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered =
      make_frame(WindowLook::bordered, WindowFlag::not_resizable);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-4, -4, 304, 204}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(WorkbenchWindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: the frame resizes, by the corner within 20 of it, above
  // the
  //   title bar only its outer line; the areas lie in the window's bounds, and
  //   none covers the content or more of the title bar than its edge; none for
  //   a fixed window.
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
      // the frame beside the title bar and the line above it
      EXPECT_FALSE(
          area.rect.intersects(frame->title_bar_rect().inset_by_copy(4, 1)));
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
  EXPECT_EQ(region_at({150, -19}), Region::none);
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
  const look::Palette palette = workbenchlook::workbench_palette(false);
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

TEST(WorkbenchWindowTest, DrawsTheFrameOfWorkbench) {
  // What is tested: the frame of a window with and without the focus, rendered:
  //   its edges, its title bar, and the content.
  // Success criteria: the measured colors: outside an edge that is white above
  //   and at the left and black below and at the right, around the content one
  //   the other way round, between them blue with the focus and gray without;
  //   the title bar is raised; nothing is drawn on the content.
  // Why it matters: the blue is what tells the active window; drawing into the
  //   content would cover the application.
  for (const bool focus : {true, false}) {
    SCOPED_TRACE(focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(focus);
    const test::Image image = drawn(*frame);
    const auto at = [&](float x, float y) {
      return pixel_at(image, *frame, x, y);
    };
    const std::uint32_t fill = focus ? 0x6688BB : 0xAAAAAA;
    EXPECT_TRUE(is_near(at(150, 100), 0xFF00FF));
    EXPECT_TRUE(is_near(at(0, 0), 0xFF00FF));
    EXPECT_TRUE(is_near(at(299, 199), 0xFF00FF));
    EXPECT_TRUE(is_near(at(-4, 100), 0xFFFFFF));
    EXPECT_TRUE(is_near(at(-3, 100), fill));
    EXPECT_TRUE(is_near(at(-2, 100), fill));
    EXPECT_TRUE(is_near(at(-1, 100), 0x000000));
    EXPECT_TRUE(is_near(at(300, 100), 0xFFFFFF));
    EXPECT_TRUE(is_near(at(301, 100), fill));
    EXPECT_TRUE(is_near(at(302, 100), fill));
    EXPECT_TRUE(is_near(at(303, 100), 0x000000));
    EXPECT_TRUE(is_near(at(150, 200), 0xFFFFFF));
    EXPECT_TRUE(is_near(at(150, 202), fill));
    EXPECT_TRUE(is_near(at(150, 203), 0x000000));
    EXPECT_TRUE(is_near(at(100, -20), 0xFFFFFF));
    EXPECT_TRUE(is_near(at(100, -10), fill));
    EXPECT_TRUE(is_near(at(100, -1), 0x000000));
    // between a button and the title
    EXPECT_TRUE(is_near(at(15, -10), 0x000000));
    EXPECT_TRUE(is_near(at(16, -10), 0xFFFFFF));
    EXPECT_TRUE(is_near(at(263, -10), 0x000000));
    EXPECT_TRUE(is_near(at(264, -10), 0xFFFFFF));
  }
}

TEST(WorkbenchWindowTest, ResizesDocumentsByTheButtonInTheCorner) {
  // What is tested: resize_rect() of a document window, what is drawn there;
  //   the same of one that cannot be resized, and of one whose content is
  //   30 x 30.
  // Success criteria: a raised button of 18 in the lower right corner of the
  //   content, which belongs to the footprint, with a white triangle; nothing
  //   for the fixed window; the small one is resized outside it.
  // Why it matters: it is where Workbench resizes a window, between the two
  //   scroll bars; a window whose footprint left it out would get no clicks
  //   there.
  const auto frame = make_frame(WindowLook::document);
  const gfx::Rect corner{282, 182, 300, 200};
  EXPECT_EQ(frame->resize_rect(), corner);
  EXPECT_EQ(frame->region_at({290, 190}), Region::right_bottom_corner);
  EXPECT_TRUE(std::ranges::contains(frame->footprint(), corner));
  const test::Image image = drawn(*frame);
  EXPECT_TRUE(is_near(pixel_at(image, *frame, 282, 190), 0xFFFFFF));
  EXPECT_TRUE(is_near(pixel_at(image, *frame, 290, 182), 0xFFFFFF));
  EXPECT_TRUE(is_near(pixel_at(image, *frame, 285, 185), 0x6688BB));
  EXPECT_TRUE(is_near(pixel_at(image, *frame, 290, 199), 0x000000));
  EXPECT_GT(count_in(image, *frame, corner.inset_by_copy(3, 3), 0xFFFFFF), 20);
  EXPECT_EQ(pixel_at(image, *frame, 281, 190),
            pixel_at(image, *frame, 100, 100));
  const auto fixed =
      make_frame(WindowLook::document, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_rect().is_empty());
  frame->set_content_size({30, 30});
  EXPECT_FALSE(frame->resize_rect().intersects({0, 0, 30, 30}));
}

TEST(WorkbenchWindowTest, AnswersThePressedButton) {
  // What is tested: the three buttons at rest and pressed, and the number of
  //   light pixels of their signs.
  // Success criteria: raised at rest and sunken when pressed; no two have the
  //   same sign; pressed, the box of the one that closes is not white any more,
  //   the sign of the one that maximizes has more white, the third the same.
  // Why it matters: this is the only answer to the click, the sign is what
  //   tells the buttons apart.
  std::vector<int> signs;
  std::vector<int> held;
  for (const Region button :
       {Region::minimize_button, Region::close_button, Region::zoom_button}) {
    SCOPED_TRACE(static_cast<int>(button));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect area = frame->button_rect(button);
    const test::Image rest = drawn(*frame);
    signs.push_back(count_in(rest, *frame, area.inset_by_copy(2, 2), 0xFFFFFF));
    frame->set_pressed(button, true);
    const test::Image pressed = drawn(*frame);
    held.push_back(
        count_in(pressed, *frame, area.inset_by_copy(2, 2), 0xFFFFFF));
    EXPECT_TRUE(is_near(pixel_at(rest, *frame, area.x0 + 10, -20), 0xFFFFFF));
    EXPECT_TRUE(is_near(pixel_at(rest, *frame, area.x0 + 10, -1), 0x000000));
    EXPECT_TRUE(
        is_near(pixel_at(pressed, *frame, area.x0 + 10, -20), 0x000000));
    EXPECT_TRUE(is_near(pixel_at(pressed, *frame, area.x0 + 10, -1), 0xFFFFFF));
  }
  EXPECT_NE(signs.at(0), signs.at(1));
  EXPECT_NE(signs.at(0), signs.at(2));
  EXPECT_NE(signs.at(1), signs.at(2));
  EXPECT_EQ(held.at(0), signs.at(0));
  EXPECT_EQ(held.at(1), 0);
  EXPECT_GT(held.at(2), signs.at(2));
}

TEST(WorkbenchWindowTest, LeavesOutTheButtonsAWindowDoesWithout) {
  // What is tested: windows that cannot be maximized, neither maximized nor
  //   minimized, and not closed.
  // Success criteria: the buttons are missing, the one that maximizes moves to
  //   the right end without the other, and the title takes the room.
  // Why it matters: a button that looks as if it worked but does nothing would
  //   look broken.
  const gfx::Rect last{284, -20, 304, 0};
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
  EXPECT_TRUE(is_near(pixel_at(drawn(*dialog), *dialog, 284, -10), 0x6688BB));

  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->region_at({6, -10}), Region::title_bar);
  EXPECT_TRUE(is_near(pixel_at(drawn(*open), *open, 16, -10), 0x6688BB));
}

}  // namespace
