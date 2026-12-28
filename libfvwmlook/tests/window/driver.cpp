// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfvwmlook/fvwm_look.hpp>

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

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <string>
#include <utility>

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  auto frame = fvwmlook::create_fvwm_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Fvwm");
  return frame;
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(FvwmWindowTest, PutsTheMenuLeftAndTheOthersRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: the button that closes at the left, minimize and maximize
  //   at the right, squares of 22 side by side above the content; the frame
  //   reaches 7 around that; every part answers to a click in its middle.
  // Why it matters: it is fvwm's order; users find the buttons without looking.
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

TEST(FvwmWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be maximized.
  // Success criteria: it has no such button, and minimize takes its place at
  //   the end.
  // Why it matters: a gap would look like a
  //   button that failed to draw.
  const auto frame = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{289, -11}));
}

TEST(FvwmWindowTest, FramesWindowsByTheirLook) {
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

TEST(FvwmWindowTest, ResizesByItsFrame) {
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
  const look::Palette palette = fvwmlook::fvwm_palette(false);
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

// The colors of a frame, for the rows of pixels below.
struct Colors {
  std::uint32_t dark = 0;
  std::uint32_t light = 0;
  std::uint32_t surface = 0;
};
constexpr Colors blue{.dark = 0x1F1F5F, .light = 0x6666FF, .surface = 0x0000FF};
constexpr Colors red{.dark = 0x341111, .light = 0xC30000, .surface = 0x8B0000};

// What the pixels of a row from \a x on are, a letter each: d for dark, l for
// light, s for the surface, ? for any other color.
std::string row(const look::WindowDecorator& frame, const test::Image& image,
                const Colors& colors, int x, int y, std::size_t count,
                bool upright = false) {
  const gfx::Rect bounds = frame.bounds();
  std::string result;
  for (std::size_t i = 0; i < count; i++) {
    const int step = static_cast<int>(i);
    const test::Rgba8 pixel =
        image.at(x + (upright ? 0 : step) - static_cast<int>(bounds.x0),
                 y + (upright ? step : 0) - static_cast<int>(bounds.y0));
    if (is_near(pixel, colors.dark)) {
      result += 'd';
    } else if (is_near(pixel, colors.light)) {
      result += 'l';
    } else {
      result += is_near(pixel, colors.surface) ? 's' : '?';
    }
  }
  return result;
}

TEST(FvwmWindowTest, DrawsTheFrameOfOpenBsd) {
  // What is tested: the frame of a window with and without the focus, rendered:
  //   across each of its edges, through the title and the gap where a corner
  //   begins, and the content.
  // Success criteria: the measured rows of pixels: a dark line, two light ones,
  //   two of the surface and two dark ones, in blue with the focus and in dark
  //   red without; the content is left untouched.
  // Why it matters: the color is what tells the active window; drawing into the
  //   content would cover the application.
  for (const bool focus : {true, false}) {
    SCOPED_TRACE(focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_title("");
    frame->set_focus(focus);
    const test::Image image = drawn(*frame);
    const auto at = [&](int x, int y, std::size_t count, bool upright = false) {
      return row(*frame, image, focus ? blue : red, x, y, count, upright);
    };
    EXPECT_EQ(at(-7, 100, 7), "dllssdd");
    EXPECT_EQ(at(300, 100, 7), "dllssdd");
    EXPECT_EQ(at(150, 200, 7, true), "dllssdd");
    EXPECT_EQ(at(150, -29, 13, true), "dllssddllssss");
    EXPECT_EQ(at(150, -4, 4, true), "ssdd");
    // a corner ends, the edge between the corners begins
    EXPECT_EQ(at(18, -26, 8), "ssddllss");
    EXPECT_EQ(at(-4, -4, 8, true), "ssddllss");
    EXPECT_EQ(image.at(157, 129), (test::Rgba8{255, 255, 255, 255}));
  }
}

TEST(FvwmWindowTest, JoinsTheArmsOfItsCorners) {
  // What is tested: the inner side of the four corners of the frame: two rows
  // of
  //   six pixels where their arms meet, and the outer end of the upper right
  //   one.
  // Success criteria: the measured pixels: the lines of the two arms go into
  //   each other without a gap and meet on the diagonal.
  // Why it matters: a corner drawn as two bars looks like two parts, and the
  //   corner is one: it pulls both edges at once.
  const auto frame = make_frame(WindowLook::bordered);
  const test::Image image = drawn(*frame);
  const auto at = [&](int x, int y) {
    return row(*frame, image, blue, x, y, 6);
  };
  EXPECT_EQ(at(-6, -2), "llssdd");
  EXPECT_EQ(at(-6, -1), "llssdd");
  EXPECT_EQ(at(301, -6), "llllld");
  EXPECT_EQ(at(301, -5), "lllldd");
  EXPECT_EQ(at(301, -2), "dlssdd");
  EXPECT_EQ(at(301, -1), "llssdd");
  EXPECT_EQ(at(-6, 201), "llssdl");
  EXPECT_EQ(at(-6, 202), "llssll");
  EXPECT_EQ(at(301, 201), "llssdd");
  EXPECT_EQ(at(301, 202), "llssdd");
}

TEST(FvwmWindowTest, IsOfOnePieceWithoutResizing) {
  // What is tested: the frame of a window that cannot be resized: where a
  // corner
  //   would begin, and across its edges.
  // Success criteria: no gap; the edges look as those of other windows.
  // Why it matters: the gaps show where one pulls two edges at once; here one
  //   can pull none.
  const auto frame = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  const test::Image image = drawn(*frame);
  EXPECT_EQ(row(*frame, image, blue, 18, -26, 8), "ssssssss");
  EXPECT_EQ(row(*frame, image, blue, -4, -4, 8, true), "ssssssss");
  EXPECT_EQ(row(*frame, image, blue, -7, 100, 7), "dllssdd");
  EXPECT_EQ(row(*frame, image, blue, 300, 100, 7), "dllssdd");
  EXPECT_EQ(row(*frame, image, blue, 150, 200, 7, true), "dllssdd");
}

TEST(FvwmWindowTest, SinksThePressedButton) {
  // What is tested: the three buttons at rest and pressed: a row through their
  //   middle, with the sign.
  // Success criteria: light at the left and dark at the right, the other way
  //   round when pressed; the sign stays raised and has a width of its own for
  //   minimize and a height of its own for maximize.
  // Why it matters: the edge is the only answer to the click, the sign is what
  //   tells the buttons apart.
  struct Case {
    Region button;
    int x;
    std::string middle;
    std::size_t height;
  };
  for (const Case& check : {Case{.button = Region::close_button,
                                 .x = 0,
                                 .middle = "ssslssssssssssdsss",
                                 .height = 6},
                            Case{.button = Region::minimize_button,
                                 .x = 257,
                                 .middle = "sssssslssssdssssss",
                                 .height = 6},
                            Case{.button = Region::zoom_button,
                                 .x = 279,
                                 .middle = "ssslssssssssssdsss",
                                 .height = 12}}) {
    SCOPED_TRACE(check.x);
    const auto frame = make_frame(WindowLook::titled);
    const test::Image rest = drawn(*frame);
    frame->set_pressed(check.button, true);
    const test::Image pressed = drawn(*frame);
    const std::string raised = row(*frame, rest, blue, check.x, -11, 22);
    const std::string sunken = row(*frame, pressed, blue, check.x, -11, 22);
    EXPECT_EQ(raised.substr(0, 2), "ll");
    EXPECT_EQ(raised.substr(20), "dd");
    EXPECT_EQ(sunken.substr(0, 2), "dd");
    EXPECT_EQ(sunken.substr(20), "ll");
    EXPECT_EQ(raised.substr(2, 18), sunken.substr(2, 18));
    EXPECT_EQ(raised.substr(2, 18), check.middle);
    // from the sign's upper line to its lower one, in a column of its middle
    const std::string column =
        row(*frame, rest, blue, check.x + 11, -20, 18, true);
    EXPECT_EQ(column.find('d') - column.find('l') + 1, check.height);
  }
}

}  // namespace
