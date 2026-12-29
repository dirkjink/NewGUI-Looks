// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcruxlook/crux_look.hpp>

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
  auto frame = cruxlook::create_crux_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Crux");
  return frame;
}

TEST(CruxWindowTest, PutsItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: from the right end close, maximize and
  //   minimize, 13 x 13, 15 from each other, 7 from the window's edge and 4
  //   from the upper one; a frame of 5 at the left and 6 at the right and
  //   below, and a bar of 21.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-5, -21, 306, 206}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{286, -17, 299, -4}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{271, -17, 284, -4}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{256, -17, 269, -4}));
  EXPECT_EQ(frame->region_at({260, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({277, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({292, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(CruxWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be closed.
  // Success criteria: it has no such button, and maximize takes its place.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{286, -17, 299, -4}));
}

TEST(CruxWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the frame but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-5, -5, 306, 206}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(CruxWindowTest, ResizesByItsFrame) {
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
  EXPECT_EQ(region_at({-3, -20}), Region::left_top_corner);
  EXPECT_EQ(region_at({12, -20}), Region::left_top_corner);
  EXPECT_EQ(region_at({-3, -10}), Region::left_top_corner);
  EXPECT_EQ(region_at({150, -20}), Region::top_border);
  EXPECT_EQ(region_at({295, -20}), Region::right_top_corner);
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
  const look::Palette palette = cruxlook::crux_palette(false);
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

TEST(CruxWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window with and without the focus, rendered:
  //   the metal of the title bar from top to bottom, its colored part, the
  //   three other sides from the outer line to the content, and the content.
  // Success criteria: the measured colors within 12 of 255: with the focus the
  //   accent in the title bar, at the left and in the left part below, else a
  //   gray in its place; metal everywhere else; the content is left untouched.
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
           {.x = 150, .y = 0, .active = 0x0C0C0C, .inactive = 0x6D6D6D},
           {.x = 150, .y = 1, .active = 0xDBDBDB, .inactive = 0xE9E9E9},
           {.x = 150, .y = 2, .active = 0xE0E0E0, .inactive = 0xEEEEEE},
           {.x = 150, .y = 3, .active = 0xEFEFEF, .inactive = 0xF5F5F5},
           {.x = 150, .y = 4, .active = 0xEDEDED, .inactive = 0xF3F3F3},
           {.x = 150, .y = 5, .active = 0xE1E1E1, .inactive = 0xECECEC},
           {.x = 150, .y = 6, .active = 0xD9D9D9, .inactive = 0xE8E8E8},
           {.x = 150, .y = 7, .active = 0xD6D6D6, .inactive = 0xE5E5E5},
           {.x = 150, .y = 8, .active = 0xD4D4D4, .inactive = 0xE4E4E4},
           {.x = 150, .y = 9, .active = 0xD1D1D1, .inactive = 0xE3E3E3},
           {.x = 150, .y = 10, .active = 0xCECECE, .inactive = 0xE1E1E1},
           {.x = 150, .y = 11, .active = 0xCACACA, .inactive = 0xDFDFDF},
           {.x = 150, .y = 12, .active = 0xC5C5C5, .inactive = 0xDBDBDB},
           {.x = 150, .y = 13, .active = 0xBFBFBF, .inactive = 0xD8D8D8},
           {.x = 150, .y = 14, .active = 0xB8B8B8, .inactive = 0xD4D4D4},
           {.x = 150, .y = 15, .active = 0xB0B0B0, .inactive = 0xCFCFCF},
           {.x = 150, .y = 16, .active = 0xA7A7A7, .inactive = 0xCACACA},
           {.x = 150, .y = 17, .active = 0xA0A0A0, .inactive = 0xC6C6C6},
           {.x = 150, .y = 18, .active = 0x989898, .inactive = 0xC1C1C1},
           {.x = 150, .y = 19, .active = 0x818181, .inactive = 0xB3B3B3},
           {.x = 150, .y = 20, .active = 0x080808, .inactive = 0x6B6B6B},
           {.x = 3, .y = 1, .active = 0x98B5B7, .inactive = 0xD8D8D8},
           {.x = 3, .y = 2, .active = 0x759B9D, .inactive = 0xCBCBCB},
           {.x = 3, .y = 5, .active = 0x699294, .inactive = 0xC5C5C5},
           {.x = 3, .y = 8, .active = 0x558487, .inactive = 0xBEBEBE},
           {.x = 3, .y = 11, .active = 0x487376, .inactive = 0xB6B6B6},
           {.x = 3, .y = 14, .active = 0x406769, .inactive = 0xADADAD},
           {.x = 3, .y = 17, .active = 0x3A5D5F, .inactive = 0xA6A6A6},
           {.x = 3, .y = 18, .active = 0x385B5C, .inactive = 0xA4A4A4},
           {.x = 0, .y = 110, .active = 0x000000, .inactive = 0x666666},
           {.x = 1, .y = 110, .active = 0x7DA1A3, .inactive = 0xCECECE},
           {.x = 2, .y = 110, .active = 0x4D7B7E, .inactive = 0xBABABA},
           {.x = 3, .y = 110, .active = 0x3A5D5F, .inactive = 0xA4A4A4},
           {.x = 4, .y = 110, .active = 0x000000, .inactive = 0x666666},
           {.x = 305, .y = 110, .active = 0x000000, .inactive = 0x666666},
           {.x = 306, .y = 110, .active = 0xEFEFEF, .inactive = 0xF4F4F4},
           {.x = 307, .y = 110, .active = 0xCFCFCF, .inactive = 0xE2E2E2},
           {.x = 308, .y = 110, .active = 0x7E7E7E, .inactive = 0xB2B2B2},
           {.x = 309, .y = 110, .active = 0x020202, .inactive = 0x676767},
           {.x = 310, .y = 110, .active = 0x020202, .inactive = 0x676767},
           {.x = 60, .y = 221, .active = 0x000000, .inactive = 0x666666},
           {.x = 60, .y = 222, .active = 0x7DA1A3, .inactive = 0xCECECE},
           {.x = 60, .y = 223, .active = 0x4D7B7E, .inactive = 0xBABABA},
           {.x = 60, .y = 224, .active = 0x37585A, .inactive = 0xA4A4A4},
           {.x = 60, .y = 225, .active = 0x000000, .inactive = 0x666666},
           {.x = 60, .y = 226, .active = 0x000000, .inactive = 0x666666},
           {.x = 250, .y = 221, .active = 0x000000, .inactive = 0x666666},
           {.x = 250, .y = 222, .active = 0xEFEFEF, .inactive = 0xF5F5F5},
           {.x = 250, .y = 223, .active = 0xCFCFCF, .inactive = 0xE2E2E2},
           {.x = 250, .y = 224, .active = 0x7E7E7E, .inactive = 0xB2B2B2},
           {.x = 250, .y = 225, .active = 0x000000, .inactive = 0x666666},
           {.x = 250, .y = 226, .active = 0x000000, .inactive = 0x666666},
           {.x = 150, .y = 120, .active = 0xFFFFFF, .inactive = 0xFFFFFF}}) {
    SCOPED_TRACE(testing::Message() << place.x << ", " << place.y);
    constexpr int tolerance = 12;
    const test::Rgba8 with = active.at(place.x, place.y);
    const test::Rgba8 without = inactive.at(place.x, place.y);
    EXPECT_TRUE(is_near(with, place.active, tolerance))
        << int{with.r} << ' ' << int{with.g} << ' ' << int{with.b};
    EXPECT_TRUE(is_near(without, place.inactive, tolerance))
        << int{without.r} << ' ' << int{without.g} << ' ' << int{without.b};
  }
}

TEST(CruxWindowTest, ButtonsAnswerToTheMouse) {
  // What is tested: the three buttons at rest, under the mouse and pressed:
  //   their line, their surface and the pixels of their signs.
  // Success criteria: the measured signs, in 7 x 7, in black; the measured
  //   surface within 12 of 255, lighter under the mouse and darker when
  //   pressed; the other buttons do not change.
  // Why it matters: the surface is the only answer to the click, the sign is
  //   what tells the buttons apart.
  struct Button {
    Region region;
    std::string sign;
  };
  const std::vector<Button> buttons{{.region = Region::minimize_button,
                                     .sign = "......."
                                             "......."
                                             "......."
                                             "......."
                                             "......."
                                             ".#####."
                                             "......."},
                                    {.region = Region::zoom_button,
                                     .sign = "......."
                                             ".#####."
                                             ".#####."
                                             ".#...#."
                                             ".#...#."
                                             ".#####."
                                             "......."},
                                    {.region = Region::close_button,
                                     .sign = ".#...#."
                                             "###.###"
                                             ".#####."
                                             "..###.."
                                             ".#####."
                                             "###.###"
                                             ".#...#."}};
  constexpr int tolerance = 12;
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
    // beside the sign, from above to below
    const auto expect =
        [&at](const test::Image& image,
              const std::vector<std::pair<int, std::uint32_t>>& measured) {
          for (const auto& [y, color] : measured) {
            const test::Rgba8 pixel = at(image, 2, y);
            EXPECT_TRUE(is_near(pixel, color, tolerance))
                << y << ' ' << int{pixel.r};
          }
        };
    expect(rest, {{1, 0xF9F9F9},
                  {2, 0xDDDDDD},
                  {5, 0xCFCFCF},
                  {8, 0xC2C2C2},
                  {10, 0xB9B9B9},
                  {11, 0x8C8C8C}});
    EXPECT_TRUE(is_near(at(rest, 6, 0), 0x717171, tolerance));
    EXPECT_TRUE(is_near(at(rest, 6, 12), 0x353535, tolerance));
    std::string sign;
    for (int y = 3; y < 10; y++) {
      for (int x = 3; x < 10; x++) {
        sign += at(rest, x, y).g < 0x58 ? '#' : '.';
      }
    }
    EXPECT_EQ(sign, button.sign);
    frame->set_hover(button.region);
    expect(drawn(*frame), {{1, 0xFFFFFF},
                           {2, 0xFEFEFE},
                           {5, 0xF8F8F8},
                           {8, 0xF3F3F3},
                           {10, 0xEFEFEF},
                           {11, 0xB8B8B8}});
    frame->set_pressed(button.region, true);
    const test::Image held = drawn(*frame);
    expect(held, {{1, 0xAFAFAF},
                  {2, 0x9C9C9C},
                  {5, 0x929292},
                  {8, 0x868686},
                  {10, 0x7F7F7F},
                  {11, 0x616161}});
    const Region other = button.region == Region::close_button
                             ? Region::zoom_button
                             : Region::close_button;
    const gfx::Rect beside = frame->button_rect(other);
    const auto x = static_cast<std::int32_t>(beside.x0 - bounds.x0) + 3;
    const auto y = static_cast<std::int32_t>(beside.y0 - bounds.y0) + 2;
    EXPECT_EQ(held.at(x, y), rest.at(x, y));
  }
}

}  // namespace
