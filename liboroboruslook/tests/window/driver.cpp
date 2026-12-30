// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboroboruslook/oroborus_look.hpp>

#include <gtest/gtest.h>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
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
#include <string_view>
#include <utility>
#include <vector>

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {},
                                                  gfx::Size size = {300, 200}) {
  auto frame = oroboruslook::create_oroborus_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size(size);
  frame->set_focus(true);
  frame->set_title("Oroborus");
  return frame;
}

TEST(OroborusWindowTest, HasThreeButtonsAtTheLeft) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: close, minimize and maximize, 11 x 15, three
  //   pixels from each other; the frame is 5 wide, 19 above.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-5, -19, 305, 205}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -18, 300, -1}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{0, -17, 11, -2}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{14, -17, 25, -2}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{28, -17, 39, -2}));
  EXPECT_EQ(frame->region_at({5, -9}), Region::close_button);
  EXPECT_EQ(frame->region_at({19, -9}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({33, -9}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({100, -9}), Region::title_bar);
  EXPECT_EQ(frame->region_at({100, 10}), Region::none);
}

TEST(OroborusWindowTest, LeavesOutAMissingButton) {
  // What is tested: a window that cannot be closed, one that cannot be
  //   minimized, and one that cannot be resized.
  // Success criteria: it has no such button, one that cannot be resized none
  //   that maximizes, and those at its right move up.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::minimize_button),
            (gfx::Rect{0, -17, 11, -2}));
  EXPECT_EQ(open->region_at({33, -9}), Region::title_bar);
  const auto shown =
      make_frame(WindowLook::titled, WindowFlag::not_minimizable);
  EXPECT_TRUE(shown->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(shown->button_rect(Region::zoom_button),
            (gfx::Rect{14, -17, 25, -2}));
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button),
            (gfx::Rect{14, -17, 25, -2}));
}

TEST(OroborusWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar, without a border, and one that
  //   cannot be resized.
  // Success criteria: a bordered window has the same edge on all four sides
  //   but no title bar and no buttons; a window that cannot be resized has the
  //   frame of the others, as measured; one without border has none at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-5, -5, 305, 205}));
  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            (gfx::Rect{-5, -19, 305, 205}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(OroborusWindowTest, ResizesByItsCorners) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: as measured: the four corners resize in both directions,
  //   that at the lower right up to 11 pixels from it; the edges between them
  //   move the window, those of a fixed window from end to end; the areas lie
  //   in the frame's bounds and in none of the buttons or the content; none for
  //   a fixed window.
  // Why it matters: an area over the close button would resize instead of
  //   close, one over the content would take the application's clicks.
  for (const gfx::Size size : {gfx::Size{300, 200}, gfx::Size{4, 3}}) {
    SCOPED_TRACE(size.w);
    const auto frame = make_frame(WindowLook::titled, {}, size);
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
    for (const look::WindowDecorator::ResizeArea& area :
         frame->resize_areas()) {
      if (area.rect.contains(where)) {
        return area.region;
      }
    }
    return Region::none;
  };
  EXPECT_EQ(region_at({-3, -9}), Region::left_top_corner);
  EXPECT_EQ(region_at({302, -9}), Region::right_top_corner);
  EXPECT_EQ(region_at({-3, 202}), Region::left_bottom_corner);
  for (const gfx::Point where :
       {gfx::Point{302, 202}, gfx::Point{302, 195}, gfx::Point{295, 202}}) {
    EXPECT_EQ(region_at(where), Region::right_bottom_corner);
  }
  EXPECT_TRUE(frame->resize_rect().contains({302, 202}));
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
  struct Edge {
    gfx::Point where{};
    Region region = Region::none;
  };
  for (const Edge& edge :
       {Edge{.where = {-3, 100}, .region = Region::left_border},
        Edge{.where = {302, 100}, .region = Region::right_border},
        Edge{.where = {150, 202}, .region = Region::bottom_border},
        Edge{.where = {292, 202}, .region = Region::bottom_border},
        Edge{.where = {150, -19}, .region = Region::title_bar}}) {
    EXPECT_EQ(region_at(edge.where), Region::none);
    EXPECT_EQ(frame->region_at(edge.where), edge.region);
    EXPECT_EQ(fixed->region_at(edge.where), edge.region);
  }
  EXPECT_EQ(fixed->region_at({302, 202}), Region::right_border);
  EXPECT_EQ(make_frame(WindowLook::bordered)->region_at({150, -3}),
            Region::top_border);
}

// What the frame must leave as it was
constexpr std::uint32_t outside = 0x404040;

// A pixel of the original's frame around a window of 300 x 150, counted from
// the content.
struct Place {
  std::int32_t x = 0;
  std::int32_t y = 0;
  std::uint32_t color = 0;
};

// With the focus and without it, as measured
const std::vector<Place> active_places{{.x = 60, .y = -19, .color = 0x000000},
                                       {.x = 60, .y = -18, .color = 0xE5E5E5},
                                       {.x = 60, .y = -17, .color = 0xBBBBBB},
                                       {.x = 60, .y = -16, .color = 0x000000},
                                       {.x = 60, .y = -15, .color = 0x6370A0},
                                       {.x = 60, .y = -14, .color = 0x798BC0},
                                       {.x = 60, .y = -13, .color = 0x6F7DAE},
                                       {.x = 60, .y = -12, .color = 0x5F6A96},
                                       {.x = 60, .y = -11, .color = 0x56648D},
                                       {.x = 60, .y = -10, .color = 0x4C5A85},
                                       {.x = 60, .y = -9, .color = 0x465381},
                                       {.x = 60, .y = -8, .color = 0x444F7B},
                                       {.x = 60, .y = -7, .color = 0x3A4775},
                                       {.x = 60, .y = -6, .color = 0x303865},
                                       {.x = 60, .y = -5, .color = 0x292D58},
                                       {.x = 60, .y = -4, .color = 0x000000},
                                       {.x = 60, .y = -3, .color = 0xB8B8B8},
                                       {.x = 60, .y = -2, .color = 0x919191},
                                       {.x = 60, .y = -1, .color = 0x000000},
                                       {.x = 250, .y = -19, .color = 0x000000},
                                       {.x = 250, .y = -18, .color = 0xE5E5E5},
                                       {.x = 250, .y = -17, .color = 0xBBBBBB},
                                       {.x = 250, .y = -16, .color = 0x000000},
                                       {.x = 250, .y = -15, .color = 0x6172A2},
                                       {.x = 250, .y = -14, .color = 0x798BC0},
                                       {.x = 250, .y = -13, .color = 0x707EAB},
                                       {.x = 250, .y = -12, .color = 0x5F6A96},
                                       {.x = 250, .y = -11, .color = 0x56628D},
                                       {.x = 250, .y = -10, .color = 0x4D5986},
                                       {.x = 250, .y = -9, .color = 0x465481},
                                       {.x = 250, .y = -8, .color = 0x43507E},
                                       {.x = 250, .y = -7, .color = 0x3C4675},
                                       {.x = 250, .y = -6, .color = 0x313866},
                                       {.x = 250, .y = -5, .color = 0x2A2E57},
                                       {.x = 250, .y = -4, .color = 0x000000},
                                       {.x = 250, .y = -3, .color = 0xB8B8B8},
                                       {.x = 250, .y = -2, .color = 0x919191},
                                       {.x = 250, .y = -1, .color = 0x000000},
                                       {.x = 12, .y = -19, .color = 0x000000},
                                       {.x = 12, .y = -18, .color = 0xE5E5E5},
                                       {.x = 12, .y = -17, .color = 0xEAEAEA},
                                       {.x = 12, .y = -16, .color = 0xF1F1F1},
                                       {.x = 12, .y = -15, .color = 0xF8F8F8},
                                       {.x = 12, .y = -14, .color = 0xFCFCFC},
                                       {.x = 12, .y = -13, .color = 0xFDFDFD},
                                       {.x = 12, .y = -12, .color = 0xFEFEFE},
                                       {.x = 12, .y = -11, .color = 0xFEFEFE},
                                       {.x = 12, .y = -10, .color = 0xFCFCFC},
                                       {.x = 12, .y = -9, .color = 0xF2F2F2},
                                       {.x = 12, .y = -8, .color = 0xE2E2E2},
                                       {.x = 12, .y = -7, .color = 0xD5D5D5},
                                       {.x = 12, .y = -6, .color = 0xC8C8C8},
                                       {.x = 12, .y = -5, .color = 0xBABABA},
                                       {.x = 12, .y = -4, .color = 0xADADAD},
                                       {.x = 12, .y = -3, .color = 0x9F9F9F},
                                       {.x = 12, .y = -2, .color = 0x979797},
                                       {.x = 12, .y = -1, .color = 0x000000},
                                       {.x = -5, .y = 75, .color = 0x000000},
                                       {.x = -4, .y = 75, .color = 0xF0F0F0},
                                       {.x = -3, .y = 75, .color = 0xD7D7D7},
                                       {.x = -2, .y = 75, .color = 0x919191},
                                       {.x = -1, .y = 75, .color = 0x000000},
                                       {.x = 300, .y = 75, .color = 0x000000},
                                       {.x = 301, .y = 75, .color = 0xECECEC},
                                       {.x = 302, .y = 75, .color = 0xD1D1D1},
                                       {.x = 303, .y = 75, .color = 0x919191},
                                       {.x = 304, .y = 75, .color = 0x000000},
                                       {.x = 30, .y = 150, .color = 0x000000},
                                       {.x = 30, .y = 151, .color = 0xF0F0F0},
                                       {.x = 30, .y = 152, .color = 0xD7D7D7},
                                       {.x = 30, .y = 153, .color = 0x919191},
                                       {.x = 30, .y = 154, .color = 0x000000},
                                       {.x = 150, .y = 150, .color = 0x000000},
                                       {.x = 150, .y = 151, .color = 0xF0F0F0},
                                       {.x = 150, .y = 152, .color = 0xD7D7D7},
                                       {.x = 150, .y = 153, .color = 0x919191},
                                       {.x = 150, .y = 154, .color = 0x000000}};
const std::vector<Place> inactive_places{
    {.x = 60, .y = -19, .color = 0x000000},
    {.x = 60, .y = -18, .color = 0xE5E5E5},
    {.x = 60, .y = -17, .color = 0xBBBBBB},
    {.x = 60, .y = -16, .color = 0x000000},
    {.x = 60, .y = -15, .color = 0x818181},
    {.x = 60, .y = -14, .color = 0x9C9C9C},
    {.x = 60, .y = -13, .color = 0x8E8E8E},
    {.x = 60, .y = -12, .color = 0x7A7A7A},
    {.x = 60, .y = -11, .color = 0x717171},
    {.x = 60, .y = -10, .color = 0x686868},
    {.x = 60, .y = -9, .color = 0x636363},
    {.x = 60, .y = -8, .color = 0x5F5F5F},
    {.x = 60, .y = -7, .color = 0x575757},
    {.x = 60, .y = -6, .color = 0x4A4A4A},
    {.x = 60, .y = -5, .color = 0x404040},
    {.x = 60, .y = -4, .color = 0x000000},
    {.x = 60, .y = -3, .color = 0xB8B8B8},
    {.x = 60, .y = -2, .color = 0x919191},
    {.x = 60, .y = -1, .color = 0x000000},
    {.x = 250, .y = -19, .color = 0x000000},
    {.x = 250, .y = -18, .color = 0xE5E5E5},
    {.x = 250, .y = -17, .color = 0xBBBBBB},
    {.x = 250, .y = -16, .color = 0x000000},
    {.x = 250, .y = -15, .color = 0x818181},
    {.x = 250, .y = -14, .color = 0x9C9C9C},
    {.x = 250, .y = -13, .color = 0x8D8D8D},
    {.x = 250, .y = -12, .color = 0x7A7A7A},
    {.x = 250, .y = -11, .color = 0x717171},
    {.x = 250, .y = -10, .color = 0x696969},
    {.x = 250, .y = -9, .color = 0x636363},
    {.x = 250, .y = -8, .color = 0x606060},
    {.x = 250, .y = -7, .color = 0x585858},
    {.x = 250, .y = -6, .color = 0x4B4B4B},
    {.x = 250, .y = -5, .color = 0x404040},
    {.x = 250, .y = -4, .color = 0x000000},
    {.x = 250, .y = -3, .color = 0xB8B8B8},
    {.x = 250, .y = -2, .color = 0x919191},
    {.x = 250, .y = -1, .color = 0x000000},
    {.x = 12, .y = -19, .color = 0x000000},
    {.x = 12, .y = -18, .color = 0xE5E5E5},
    {.x = 12, .y = -17, .color = 0xEAEAEA},
    {.x = 12, .y = -16, .color = 0xF1F1F1},
    {.x = 12, .y = -15, .color = 0xF8F8F8},
    {.x = 12, .y = -14, .color = 0xFCFCFC},
    {.x = 12, .y = -13, .color = 0xFDFDFD},
    {.x = 12, .y = -12, .color = 0xFEFEFE},
    {.x = 12, .y = -11, .color = 0xFEFEFE},
    {.x = 12, .y = -10, .color = 0xFCFCFC},
    {.x = 12, .y = -9, .color = 0xF2F2F2},
    {.x = 12, .y = -8, .color = 0xE2E2E2},
    {.x = 12, .y = -7, .color = 0xD5D5D5},
    {.x = 12, .y = -6, .color = 0xC8C8C8},
    {.x = 12, .y = -5, .color = 0xBABABA},
    {.x = 12, .y = -4, .color = 0xADADAD},
    {.x = 12, .y = -3, .color = 0x9F9F9F},
    {.x = 12, .y = -2, .color = 0x979797},
    {.x = 12, .y = -1, .color = 0x000000},
    {.x = -5, .y = 75, .color = 0x000000},
    {.x = -4, .y = 75, .color = 0xF0F0F0},
    {.x = -3, .y = 75, .color = 0xD7D7D7},
    {.x = -2, .y = 75, .color = 0x919191},
    {.x = -1, .y = 75, .color = 0x000000},
    {.x = 300, .y = 75, .color = 0x000000},
    {.x = 301, .y = 75, .color = 0xECECEC},
    {.x = 302, .y = 75, .color = 0xD1D1D1},
    {.x = 303, .y = 75, .color = 0x919191},
    {.x = 304, .y = 75, .color = 0x000000},
    {.x = 30, .y = 150, .color = 0x000000},
    {.x = 30, .y = 151, .color = 0xF0F0F0},
    {.x = 30, .y = 152, .color = 0xD7D7D7},
    {.x = 30, .y = 153, .color = 0x919191},
    {.x = 30, .y = 154, .color = 0x000000},
    {.x = 150, .y = 150, .color = 0x000000},
    {.x = 150, .y = 151, .color = 0xF0F0F0},
    {.x = 150, .y = 152, .color = 0xD7D7D7},
    {.x = 150, .y = 153, .color = 0x919191},
    {.x = 150, .y = 154, .color = 0x000000}};

// The brightness of the button that closes, and of the one that minimizes while
// it is pressed, as measured: 15 rows of 11.
using Grays = std::vector<std::vector<int>>;
const Grays close_grays{
    {234, 234, 230, 226, 222, 222, 222, 226, 230, 234, 234},
    {238, 234, 218, 202, 186, 182, 186, 202, 218, 234, 242},
    {242, 226, 198, 122, 38, 2, 38, 122, 198, 226, 242},
    {242, 202, 2, 146, 218, 246, 218, 146, 2, 202, 246},
    {242, 2, 182, 246, 242, 242, 242, 238, 178, 2, 242},
    {158, 122, 242, 134, 98, 234, 86, 130, 230, 110, 158},
    {50, 194, 234, 234, 2, 114, 2, 234, 226, 162, 50},
    {2, 202, 230, 226, 162, 2, 170, 234, 210, 150, 2},
    {46, 150, 190, 218, 2, 106, 2, 210, 154, 102, 46},
    {150, 82, 154, 90, 78, 190, 82, 98, 118, 62, 150},
    {230, 2, 110, 134, 142, 138, 122, 138, 102, 2, 230},
    {222, 210, 2, 66, 102, 118, 102, 62, 2, 210, 222},
    {202, 222, 234, 150, 46, 2, 46, 150, 234, 222, 202},
    {178, 190, 210, 234, 238, 242, 238, 234, 210, 190, 178},
    {158, 162, 174, 186, 194, 198, 194, 186, 174, 162, 158}};
const Grays held_minimize_grays{
    {234, 234, 230, 226, 222, 222, 222, 226, 230, 234, 234},
    {238, 234, 218, 202, 185, 185, 185, 202, 218, 234, 242},
    {242, 226, 196, 122, 38, 2, 38, 122, 196, 226, 242},
    {246, 202, 2, 51, 55, 64, 80, 72, 2, 202, 246},
    {242, 2, 51, 64, 64, 64, 68, 80, 98, 2, 242},
    {159, 51, 68, 68, 2, 2, 2, 86, 108, 72, 159},
    {47, 68, 72, 72, 35, 2, 72, 130, 103, 138, 47},
    {2, 83, 80, 80, 72, 10, 103, 117, 112, 168, 2},
    {47, 98, 98, 98, 98, 55, 140, 117, 138, 152, 47},
    {150, 86, 117, 117, 117, 117, 138, 131, 168, 93, 150},
    {230, 2, 130, 152, 138, 138, 152, 173, 136, 2, 230},
    {222, 210, 2, 93, 159, 181, 159, 93, 2, 210, 222},
    {202, 222, 234, 150, 47, 2, 47, 150, 234, 222, 202},
    {178, 190, 210, 234, 238, 242, 238, 234, 210, 190, 178},
    {159, 159, 174, 185, 196, 196, 196, 185, 174, 159, 159}};

test::Image drawn(
    look::WindowDecorator& frame,
    const look::Palette& palette = oroboruslook::oroborus_palette(false),
    const text::TextSystem& text = text::TextSystem::get_default()) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text,
                            .scale = 1};
  constexpr float gray = 64.0F / 255;
  canvas.fill_rect(frame.bounds(), {.color = gfx::Color{gray, gray, gray, 1}});
  frame.draw(context);
  gfx::SkiaBackend backend;
  auto image = test::render_to_image(backend, *canvas.finish());
  EXPECT_TRUE(image.has_value());
  return image.has_value() ? *std::move(image) : test::Image{};
}

bool is_near(const test::Rgba8& pixel, std::uint32_t color) {
  // the surfaces are gradients here, pictures in the original
  constexpr int tolerance = 12;
  const auto channel = [color](unsigned shift) {
    return static_cast<int>((color >> shift) & 0xFFU);
  };
  return std::abs(pixel.r - channel(16)) <= tolerance &&
         std::abs(pixel.g - channel(8)) <= tolerance &&
         std::abs(pixel.b - channel(0)) <= tolerance;
}

// The pixel of \a image at (x, y), counted from the content of \a frame.
test::Rgba8 pixel_at(const test::Image& image,
                     const look::WindowDecorator& frame, std::int32_t x,
                     std::int32_t y) {
  const gfx::Rect bounds = frame.bounds();
  return image.at(x - static_cast<std::int32_t>(bounds.x0),
                  y - static_cast<std::int32_t>(bounds.y0));
}

// The sign of a button: its pixels that have \a color, as '#', in the middle of
// it.
std::string sign(const test::Image& image, const look::WindowDecorator& frame,
                 Region button, std::uint32_t color) {
  constexpr std::int32_t size = 5;
  const gfx::Rect area = frame.button_rect(button);
  const auto left = static_cast<std::int32_t>(area.x0) + 3;
  const auto top = static_cast<std::int32_t>(area.y0) + 5;
  std::string rows;
  for (std::int32_t y = 0; y < size; y++) {
    for (std::int32_t x = 0; x < size; x++) {
      rows +=
          is_near(pixel_at(image, frame, left + x, top + y), color) ? '#' : '.';
    }
    rows += '\n';
  }
  return rows;
}

// How far a button is from the measured one, on average, in steps of 255.
int distance(const test::Image& image, const look::WindowDecorator& frame,
             Region button, const Grays& measured) {
  const gfx::Rect area = frame.button_rect(button);
  int sum = 0;
  int count = 0;
  auto y = static_cast<std::int32_t>(area.y0);
  for (const std::vector<int>& row : measured) {
    auto x = static_cast<std::int32_t>(area.x0);
    for (const int gray : row) {
      const test::Rgba8 there = pixel_at(image, frame, x, y);
      sum += std::abs(
          (((there.r * 299) + (there.g * 587) + (there.b * 114)) / 1000) -
          gray);
      count++;
      x++;
    }
    y++;
  }
  return count > 0 ? sum / count : 255;
}

TEST(OroborusWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window of 300 x 150 with and without the
  //   focus, rendered, at places of its lines, its title bar and its edges.
  // Success criteria: the measured colors: silver between two lines, a title
  // bar
  //   that is lightest above its middle, and a field in it that is blue with
  //   the focus and gray without it; the content is left untouched.
  // Why it matters: the frame tells the active window, and drawing into the
  //   content would cover the application.
  for (const bool focus : {true, false}) {
    const auto frame = make_frame(WindowLook::titled, {}, {300, 150});
    frame->set_title("");
    frame->set_focus(focus);
    const test::Image image = drawn(*frame);
    for (const Place& place : focus ? active_places : inactive_places) {
      const test::Rgba8 there = pixel_at(image, *frame, place.x, place.y);
      EXPECT_TRUE(is_near(there, place.color))
          << focus << ", " << place.x << ", " << place.y << ": "
          << static_cast<int>(there.r) << ' ' << static_cast<int>(there.g)
          << ' ' << static_cast<int>(there.b);
    }
    for (const auto& [x, y] : {std::pair{0, 0}, std::pair{299, 0},
                               std::pair{0, 149}, std::pair{299, 149}}) {
      EXPECT_TRUE(is_near(pixel_at(image, *frame, x, y), outside));
    }
  }
}

// A font whose letters are all 7 wide.
class SevenWideText : public text::TextSystem {
 public:
  [[nodiscard]] float font_size(text::FontRole /*role*/) const override {
    return 12;
  }
  [[nodiscard]] text::FontHeight height(
      text::FontRole /*role*/) const override {
    return {.ascent = 11, .descent = 3, .leading = 0};
  }
  [[nodiscard]] float string_width(std::string_view text,
                                   text::FontRole /*role*/) const override {
    return 7 * static_cast<float>(text.size());
  }
  [[nodiscard]] std::string truncate(std::string_view text, float width,
                                     text::TruncationMode /*mode*/,
                                     text::FontRole /*role*/) const override {
    return std::string(text.substr(0, static_cast<std::size_t>(width / 7)));
  }
  [[nodiscard]] text::ShapedText shape(std::string_view text,
                                       text::FontRole role) const override {
    text::ShapedText shaped;
    shaped.font = 1;
    shaped.size_px = font_size(role);
    for (std::size_t i = 0; i < text.size(); i++) {
      shaped.glyphs.push_back(1);
      shaped.positions.emplace_back(7 * static_cast<float>(i), 0.0F);
    }
    shaped.advance = string_width(text, role);
    return shaped;
  }
};

TEST(OroborusWindowTest, RoundsTheFieldBehindTheTitle) {
  // What is tested: the ends of the field behind the title, rendered, in a
  //   window with all buttons and in one with none but that which closes.
  // Success criteria: as measured, it begins 42 pixels from the left end of the
  //   content and ends four before the right one, with round ends that get
  //   darker; with fewer buttons it begins further to the left.
  // Why it matters: the field is what this title bar is known by.
  const auto frame = make_frame(WindowLook::titled, {}, {300, 150});
  frame->set_title("");
  const test::Image image = drawn(*frame);
  const auto at = [&](std::int32_t x, std::int32_t y) {
    return pixel_at(image, *frame, x, y);
  };
  for (const std::int32_t x : {42, 296}) {
    EXPECT_LT(at(x, -10).r, 0x70);
    // the corner beside the round end
    EXPECT_GT(at(x, -15).r, 0xD0);
  }
  EXPECT_GT(at(41, -10).r, 0xE0);
  EXPECT_GT(at(297, -10).r, 0xE0);
  EXPECT_LT(at(45, -10).b, at(60, -10).b - 20);
  EXPECT_LT(at(293, -10).b, at(250, -10).b - 20);
  const auto alone = make_frame(
      WindowLook::titled,
      WindowFlags(WindowFlag::not_minimizable) | WindowFlag::not_resizable,
      {300, 150});
  alone->set_title("");
  EXPECT_LT(pixel_at(drawn(*alone), *alone, 14, -10).r, 0x70);
}

TEST(OroborusWindowTest, WritesTheTitleOnItsColor) {
  // What is tested: the place and the color of the title, short, empty and too
  //   long for its bar, with and without the focus, in light and in dark
  //   colors, with a font of known width.
  // Success criteria: in the middle of its field, white with the focus and
  // light
  //   gray without it; a long one is cut before the round ends of the field.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  const gfx::extension::Caps caps;
  for (const bool dark : {false, true}) {
    const look::Palette palette = oroboruslook::oroborus_palette(dark);
    for (const bool focus : {true, false}) {
      for (const std::string& title :
           {std::string("Oroborus"), std::string(200, 'x'), std::string()}) {
        SCOPED_TRACE(testing::Message()
                     << dark << ' ' << focus << ' ' << title.size());
        const auto frame = make_frame(WindowLook::titled);
        frame->set_focus(focus);
        frame->set_title(title);
        gfx::Canvas canvas(frame->bounds());
        look::DrawContext context{.canvas = canvas,
                                  .caps = caps,
                                  .palette = palette,
                                  .text = text,
                                  .scale = 1};
        frame->draw(context);
        std::vector<gfx::GlyphRunRecord> runs;
        const gfx::DisplayListRef list = canvas.finish();
        for (const gfx::Op operation : list->ops()) {
          if (operation.code() == gfx::OpCode::draw_glyph_run) {
            runs.push_back(operation.as<gfx::GlyphRunRecord>());
          }
        }
        ASSERT_EQ(runs.size(), title.empty() ? 0U : 1U);
        for (const gfx::GlyphRunRecord& shown : runs) {
          const float end =
              shown.origin.x + (7 * static_cast<float>(shown.glyph_count));
          EXPECT_NEAR(shown.origin.x + end, 42 + 297, 8);
          EXPECT_GE(shown.origin.x, 42 + 7);
          EXPECT_LE(end, 297 - 7);
          EXPECT_LT(shown.origin.y, -4);
          EXPECT_GT(shown.origin.y, -16 + 9);
          EXPECT_NEAR(shown.color.g, focus ? 1.0F : 192.0F / 255, 0.01F);
        }
      }
    }
  }
}

TEST(OroborusWindowTest, ButtonsAnswerToAPress) {
  // What is tested: the three buttons at rest, under the mouse and pressed, and
  //   those of a window without the focus.
  // Success criteria: a round button of silver with a black sign, as measured,
  //   also without the focus; pressed it is blue, lighter downwards, with the
  //   same sign; the pixels are on average within 25 steps of the original's,
  //   whose circles have other edges; the mouse alone changes nothing.
  // Why it matters: it is the only answer to the click, the sign is what tells
  //   the buttons apart.
  struct Button {
    Region region;
    std::string sign;
  };
  const std::vector<Button> buttons{{.region = Region::close_button,
                                     .sign = ".....\n"
                                             ".#.#.\n"
                                             "..#..\n"
                                             ".#.#.\n"
                                             ".....\n"},
                                    {.region = Region::minimize_button,
                                     .sign = ".###.\n"
                                             "..#..\n"
                                             "..#..\n"
                                             ".....\n"
                                             ".....\n"},
                                    {.region = Region::zoom_button,
                                     .sign = ".###.\n"
                                             "#####\n"
                                             "#...#\n"
                                             "#...#\n"
                                             ".###.\n"}};
  constexpr std::uint32_t black = 0x000000;
  constexpr int most = 25;
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    const test::Image rest = drawn(*frame);
    EXPECT_EQ(sign(rest, *frame, button.region, black), button.sign);
    frame->set_hover(button.region);
    const test::Image hovered = drawn(*frame);
    for (std::int32_t y = 0; y < rest.height(); y++) {
      for (std::int32_t x = 0; x < rest.width(); x++) {
        ASSERT_EQ(hovered.at(x, y), rest.at(x, y));
      }
    }
    frame->set_pressed(button.region, true);
    const test::Image held = drawn(*frame);
    EXPECT_EQ(sign(held, *frame, button.region, black), button.sign);
    // above and below the sign
    const auto middle =
        static_cast<std::int32_t>(frame->button_rect(button.region).x0) + 5;
    const test::Rgba8 upper = pixel_at(held, *frame, middle, -13);
    const test::Rgba8 lower = pixel_at(held, *frame, middle, -6);
    EXPECT_GT(upper.b, upper.r + 20);
    EXPECT_GT(lower.b, upper.b + 80);
    if (button.region == Region::close_button) {
      EXPECT_LT(distance(rest, *frame, button.region, close_grays), most);
    } else if (button.region == Region::minimize_button) {
      EXPECT_LT(distance(held, *frame, button.region, held_minimize_grays),
                most);
    }
    const auto behind = make_frame(WindowLook::titled);
    behind->set_focus(false);
    EXPECT_EQ(sign(drawn(*behind), *behind, button.region, black), button.sign);
  }
}

}  // namespace
