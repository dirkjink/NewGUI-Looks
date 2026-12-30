// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfluxboxlook/fluxbox_look.hpp>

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
  auto frame = fluxboxlook::create_fluxbox_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size(size);
  frame->set_focus(true);
  frame->set_title("Fluxbox");
  return frame;
}

TEST(FluxboxWindowTest, HasThreeButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: minimize, maximize and close, 16 x 16, a
  //   pixel from each other and from the edges; a black line around it all, a
  //   title bar of 18 with a line below it, and below the content a line and a
  //   bar of 4.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-1, -20, 301, 206}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -19, 300, -1}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{249, -18, 265, -2}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{266, -18, 282, -2}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{283, -18, 299, -2}));
  EXPECT_EQ(frame->region_at({257, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({274, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({290, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(FluxboxWindowTest, LeavesOutAMissingButton) {
  // What is tested: a window that cannot be closed, one that cannot be
  //   minimized, and one that cannot be resized.
  // Success criteria: it has no such button, one that cannot be resized none
  //   that maximizes, and those at its left move up.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{283, -18, 299, -2}));
  EXPECT_EQ(open->region_at({257, -10}), Region::title_bar);
  const auto shown =
      make_frame(WindowLook::titled, WindowFlag::not_minimizable);
  EXPECT_TRUE(shown->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(shown->region_at({257, -10}), Region::title_bar);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button),
            (gfx::Rect{266, -18, 282, -2}));
}

TEST(FluxboxWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar, without a border, and one that
  //   cannot be resized.
  // Success criteria: a bordered window has the line and the bar below but no
  //   title bar and no buttons; a window that cannot be resized has no bar
  //   below; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-1, -1, 301, 206}));
  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            (gfx::Rect{-1, -20, 301, 201}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(FluxboxWindowTest, ResizesByTheBarBelow) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: the bar below the content resizes, its ends of 21 pixels
  //   sideways too; the areas lie in the frame's bounds and in none of the
  //   buttons or the content; none for a fixed window.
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
  EXPECT_EQ(region_at({2, 203}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({20, 203}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({22, 203}), Region::bottom_border);
  EXPECT_EQ(region_at({278, 203}), Region::bottom_border);
  EXPECT_EQ(region_at({280, 203}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({300, 205}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({-1, 100}), Region::none);
  EXPECT_EQ(region_at({150, -20}), Region::none);
  EXPECT_TRUE(frame->resize_rect().contains({299, 203}));
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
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
const std::vector<Place> active_places{{.x = -1, .y = -20, .color = 0x000000},
                                       {.x = -1, .y = -10, .color = 0x000000},
                                       {.x = -1, .y = -1, .color = 0x000000},
                                       {.x = -1, .y = 75, .color = 0x000000},
                                       {.x = -1, .y = 150, .color = 0x000000},
                                       {.x = -1, .y = 153, .color = 0x000000},
                                       {.x = -1, .y = 155, .color = 0x000000},
                                       {.x = 300, .y = -20, .color = 0x000000},
                                       {.x = 300, .y = -10, .color = 0x000000},
                                       {.x = 300, .y = -1, .color = 0x000000},
                                       {.x = 300, .y = 75, .color = 0x000000},
                                       {.x = 300, .y = 150, .color = 0x000000},
                                       {.x = 300, .y = 153, .color = 0x000000},
                                       {.x = 300, .y = 155, .color = 0x000000},
                                       {.x = 150, .y = -20, .color = 0x000000},
                                       {.x = 150, .y = -1, .color = 0x000000},
                                       {.x = 150, .y = 155, .color = 0x000000},
                                       {.x = 30, .y = -1, .color = 0x000000},
                                       {.x = 30, .y = -19, .color = 0x859FC7},
                                       {.x = 30, .y = -18, .color = 0x829CC3},
                                       {.x = 30, .y = -17, .color = 0x7F99C0},
                                       {.x = 30, .y = -16, .color = 0x7C96BD},
                                       {.x = 30, .y = -15, .color = 0x7993BA},
                                       {.x = 30, .y = -14, .color = 0x7691B6},
                                       {.x = 30, .y = -13, .color = 0x738EB3},
                                       {.x = 30, .y = -12, .color = 0x718BB0},
                                       {.x = 30, .y = -11, .color = 0x6E88AD},
                                       {.x = 30, .y = -10, .color = 0x6B86A9},
                                       {.x = 30, .y = -9, .color = 0x6883A6},
                                       {.x = 30, .y = -8, .color = 0x6580A3},
                                       {.x = 30, .y = -7, .color = 0x627DA0},
                                       {.x = 30, .y = -6, .color = 0x607A9D},
                                       {.x = 30, .y = -5, .color = 0x5D7899},
                                       {.x = 30, .y = -4, .color = 0x5A7596},
                                       {.x = 30, .y = -3, .color = 0x577293},
                                       {.x = 30, .y = -2, .color = 0x546F90},
                                       {.x = 248, .y = -19, .color = 0x859FC7},
                                       {.x = 248, .y = -18, .color = 0x829CC3},
                                       {.x = 248, .y = -10, .color = 0x6B86A9},
                                       {.x = 248, .y = -3, .color = 0x577293},
                                       {.x = 248, .y = -2, .color = 0x546F90},
                                       {.x = 249, .y = -19, .color = 0x859FC7},
                                       {.x = 249, .y = -18, .color = 0x859FC7},
                                       {.x = 249, .y = -10, .color = 0x6B86AA},
                                       {.x = 249, .y = -3, .color = 0x557090},
                                       {.x = 249, .y = -2, .color = 0x546F90},
                                       {.x = 250, .y = -19, .color = 0x859FC7},
                                       {.x = 250, .y = -18, .color = 0x859FC7},
                                       {.x = 250, .y = -10, .color = 0x6B86AA},
                                       {.x = 250, .y = -3, .color = 0x557090},
                                       {.x = 250, .y = -2, .color = 0x546F90},
                                       {.x = 265, .y = -19, .color = 0x859FC7},
                                       {.x = 265, .y = -18, .color = 0x829CC3},
                                       {.x = 265, .y = -10, .color = 0x6B86A9},
                                       {.x = 265, .y = -3, .color = 0x577293},
                                       {.x = 265, .y = -2, .color = 0x546F90},
                                       {.x = 266, .y = -19, .color = 0x859FC7},
                                       {.x = 266, .y = -18, .color = 0x859FC7},
                                       {.x = 266, .y = -10, .color = 0x6B86AA},
                                       {.x = 266, .y = -3, .color = 0x557090},
                                       {.x = 266, .y = -2, .color = 0x546F90},
                                       {.x = 282, .y = -19, .color = 0x859FC7},
                                       {.x = 282, .y = -18, .color = 0x829CC3},
                                       {.x = 282, .y = -10, .color = 0x6B86A9},
                                       {.x = 282, .y = -3, .color = 0x577293},
                                       {.x = 282, .y = -2, .color = 0x546F90},
                                       {.x = 283, .y = -19, .color = 0x859FC7},
                                       {.x = 283, .y = -18, .color = 0x859FC7},
                                       {.x = 283, .y = -10, .color = 0x6B86AA},
                                       {.x = 283, .y = -3, .color = 0x557090},
                                       {.x = 283, .y = -2, .color = 0x546F90},
                                       {.x = 298, .y = -19, .color = 0x859FC7},
                                       {.x = 298, .y = -18, .color = 0x859FC7},
                                       {.x = 298, .y = -10, .color = 0x6B86AA},
                                       {.x = 298, .y = -3, .color = 0x557090},
                                       {.x = 298, .y = -2, .color = 0x546F90},
                                       {.x = 299, .y = -19, .color = 0x859FC7},
                                       {.x = 299, .y = -18, .color = 0x829CC3},
                                       {.x = 299, .y = -10, .color = 0x6B86A9},
                                       {.x = 299, .y = -3, .color = 0x577293},
                                       {.x = 299, .y = -2, .color = 0x546F90},
                                       {.x = 0, .y = 150, .color = 0x000000},
                                       {.x = 0, .y = 151, .color = 0xF0F0F0},
                                       {.x = 0, .y = 152, .color = 0xE5E5E5},
                                       {.x = 0, .y = 153, .color = 0xDBDADB},
                                       {.x = 0, .y = 154, .color = 0xD1CFD1},
                                       {.x = 19, .y = 150, .color = 0x000000},
                                       {.x = 19, .y = 151, .color = 0xF0F0F0},
                                       {.x = 19, .y = 152, .color = 0xE5E5E5},
                                       {.x = 19, .y = 153, .color = 0xDBDADB},
                                       {.x = 19, .y = 154, .color = 0xD1CFD1},
                                       {.x = 20, .y = 150, .color = 0x000000},
                                       {.x = 20, .y = 151, .color = 0x000000},
                                       {.x = 20, .y = 152, .color = 0x000000},
                                       {.x = 20, .y = 153, .color = 0x000000},
                                       {.x = 20, .y = 154, .color = 0x000000},
                                       {.x = 21, .y = 150, .color = 0x000000},
                                       {.x = 21, .y = 151, .color = 0xF0F0F0},
                                       {.x = 21, .y = 152, .color = 0xE5E5E5},
                                       {.x = 21, .y = 153, .color = 0xDBDADB},
                                       {.x = 21, .y = 154, .color = 0xD1CFD1},
                                       {.x = 150, .y = 150, .color = 0x000000},
                                       {.x = 150, .y = 151, .color = 0xF0F0F0},
                                       {.x = 150, .y = 152, .color = 0xE5E5E5},
                                       {.x = 150, .y = 153, .color = 0xDBDADB},
                                       {.x = 150, .y = 154, .color = 0xD1CFD1},
                                       {.x = 278, .y = 150, .color = 0x000000},
                                       {.x = 278, .y = 151, .color = 0xF0F0F0},
                                       {.x = 278, .y = 152, .color = 0xE5E5E5},
                                       {.x = 278, .y = 153, .color = 0xDBDADB},
                                       {.x = 278, .y = 154, .color = 0xD1CFD1},
                                       {.x = 279, .y = 150, .color = 0x000000},
                                       {.x = 279, .y = 151, .color = 0x000000},
                                       {.x = 279, .y = 152, .color = 0x000000},
                                       {.x = 279, .y = 153, .color = 0x000000},
                                       {.x = 279, .y = 154, .color = 0x000000},
                                       {.x = 280, .y = 150, .color = 0x000000},
                                       {.x = 280, .y = 151, .color = 0xF0F0F0},
                                       {.x = 280, .y = 152, .color = 0xE5E5E5},
                                       {.x = 280, .y = 153, .color = 0xDBDADB},
                                       {.x = 280, .y = 154, .color = 0xD1CFD1},
                                       {.x = 299, .y = 150, .color = 0x000000},
                                       {.x = 299, .y = 151, .color = 0xF0F0F0},
                                       {.x = 299, .y = 152, .color = 0xE5E5E5},
                                       {.x = 299, .y = 153, .color = 0xDBDADB},
                                       {.x = 299, .y = 154, .color = 0xD1CFD1}};
const std::vector<Place> inactive_places{
    {.x = -1, .y = -20, .color = 0x000000},
    {.x = -1, .y = -10, .color = 0x000000},
    {.x = -1, .y = -1, .color = 0x000000},
    {.x = -1, .y = 75, .color = 0x000000},
    {.x = -1, .y = 150, .color = 0x000000},
    {.x = -1, .y = 153, .color = 0x000000},
    {.x = -1, .y = 155, .color = 0x000000},
    {.x = 300, .y = -20, .color = 0x000000},
    {.x = 300, .y = -10, .color = 0x000000},
    {.x = 300, .y = -1, .color = 0x000000},
    {.x = 300, .y = 75, .color = 0x000000},
    {.x = 300, .y = 150, .color = 0x000000},
    {.x = 300, .y = 153, .color = 0x000000},
    {.x = 300, .y = 155, .color = 0x000000},
    {.x = 150, .y = -20, .color = 0x000000},
    {.x = 150, .y = -1, .color = 0x000000},
    {.x = 150, .y = 155, .color = 0x000000},
    {.x = 30, .y = -1, .color = 0x000000},
    {.x = 30, .y = -19, .color = 0xF0F0F0},
    {.x = 30, .y = -18, .color = 0xEDEDED},
    {.x = 30, .y = -17, .color = 0xEBEBEB},
    {.x = 30, .y = -16, .color = 0xE9E8E9},
    {.x = 30, .y = -15, .color = 0xE6E6E6},
    {.x = 30, .y = -14, .color = 0xE4E3E4},
    {.x = 30, .y = -13, .color = 0xE2E1E2},
    {.x = 30, .y = -12, .color = 0xE0DEE0},
    {.x = 30, .y = -11, .color = 0xDDDCDD},
    {.x = 30, .y = -10, .color = 0xDBDADB},
    {.x = 30, .y = -9, .color = 0xD9D7D9},
    {.x = 30, .y = -8, .color = 0xD6D5D6},
    {.x = 30, .y = -7, .color = 0xD4D2D4},
    {.x = 30, .y = -6, .color = 0xD2D0D2},
    {.x = 30, .y = -5, .color = 0xD0CDD0},
    {.x = 30, .y = -4, .color = 0xCDCBCD},
    {.x = 30, .y = -3, .color = 0xCBC8CB},
    {.x = 30, .y = -2, .color = 0xC9C6C9},
    {.x = 248, .y = -19, .color = 0xF0F0F0},
    {.x = 248, .y = -18, .color = 0xEDEDED},
    {.x = 248, .y = -10, .color = 0xDBDADB},
    {.x = 248, .y = -3, .color = 0xCBC8CB},
    {.x = 248, .y = -2, .color = 0xC9C6C9},
    {.x = 249, .y = -19, .color = 0xF0F0F0},
    {.x = 249, .y = -18, .color = 0xF0F0F0},
    {.x = 249, .y = -10, .color = 0xDBDADB},
    {.x = 249, .y = -3, .color = 0xC9C6C9},
    {.x = 249, .y = -2, .color = 0xC9C6C9},
    {.x = 250, .y = -19, .color = 0xF0F0F0},
    {.x = 250, .y = -18, .color = 0xF0F0F0},
    {.x = 250, .y = -10, .color = 0xDBDADB},
    {.x = 250, .y = -3, .color = 0xC9C6C9},
    {.x = 250, .y = -2, .color = 0xC9C6C9},
    {.x = 265, .y = -19, .color = 0xF0F0F0},
    {.x = 265, .y = -18, .color = 0xEDEDED},
    {.x = 265, .y = -10, .color = 0xDBDADB},
    {.x = 265, .y = -3, .color = 0xCBC8CB},
    {.x = 265, .y = -2, .color = 0xC9C6C9},
    {.x = 266, .y = -19, .color = 0xF0F0F0},
    {.x = 266, .y = -18, .color = 0xF0F0F0},
    {.x = 266, .y = -10, .color = 0xDBDADB},
    {.x = 266, .y = -3, .color = 0xC9C6C9},
    {.x = 266, .y = -2, .color = 0xC9C6C9},
    {.x = 282, .y = -19, .color = 0xF0F0F0},
    {.x = 282, .y = -18, .color = 0xEDEDED},
    {.x = 282, .y = -10, .color = 0xDBDADB},
    {.x = 282, .y = -3, .color = 0xCBC8CB},
    {.x = 282, .y = -2, .color = 0xC9C6C9},
    {.x = 283, .y = -19, .color = 0xF0F0F0},
    {.x = 283, .y = -18, .color = 0xF0F0F0},
    {.x = 283, .y = -10, .color = 0xDBDADB},
    {.x = 283, .y = -3, .color = 0xC9C6C9},
    {.x = 283, .y = -2, .color = 0xC9C6C9},
    {.x = 298, .y = -19, .color = 0xF0F0F0},
    {.x = 298, .y = -18, .color = 0xF0F0F0},
    {.x = 298, .y = -10, .color = 0xDBDADB},
    {.x = 298, .y = -3, .color = 0xC9C6C9},
    {.x = 298, .y = -2, .color = 0xC9C6C9},
    {.x = 299, .y = -19, .color = 0xF0F0F0},
    {.x = 299, .y = -18, .color = 0xEDEDED},
    {.x = 299, .y = -10, .color = 0xDBDADB},
    {.x = 299, .y = -3, .color = 0xCBC8CB},
    {.x = 299, .y = -2, .color = 0xC9C6C9},
    {.x = 0, .y = 150, .color = 0x000000},
    {.x = 0, .y = 151, .color = 0xF0F0F0},
    {.x = 0, .y = 152, .color = 0xE5E5E5},
    {.x = 0, .y = 153, .color = 0xDBDADB},
    {.x = 0, .y = 154, .color = 0xD1CFD1},
    {.x = 19, .y = 150, .color = 0x000000},
    {.x = 19, .y = 151, .color = 0xF0F0F0},
    {.x = 19, .y = 152, .color = 0xE5E5E5},
    {.x = 19, .y = 153, .color = 0xDBDADB},
    {.x = 19, .y = 154, .color = 0xD1CFD1},
    {.x = 20, .y = 150, .color = 0x000000},
    {.x = 20, .y = 151, .color = 0x000000},
    {.x = 20, .y = 152, .color = 0x000000},
    {.x = 20, .y = 153, .color = 0x000000},
    {.x = 20, .y = 154, .color = 0x000000},
    {.x = 21, .y = 150, .color = 0x000000},
    {.x = 21, .y = 151, .color = 0xF0F0F0},
    {.x = 21, .y = 152, .color = 0xE5E5E5},
    {.x = 21, .y = 153, .color = 0xDBDADB},
    {.x = 21, .y = 154, .color = 0xD1CFD1},
    {.x = 150, .y = 150, .color = 0x000000},
    {.x = 150, .y = 151, .color = 0xF0F0F0},
    {.x = 150, .y = 152, .color = 0xE5E5E5},
    {.x = 150, .y = 153, .color = 0xDBDADB},
    {.x = 150, .y = 154, .color = 0xD1CFD1},
    {.x = 278, .y = 150, .color = 0x000000},
    {.x = 278, .y = 151, .color = 0xF0F0F0},
    {.x = 278, .y = 152, .color = 0xE5E5E5},
    {.x = 278, .y = 153, .color = 0xDBDADB},
    {.x = 278, .y = 154, .color = 0xD1CFD1},
    {.x = 279, .y = 150, .color = 0x000000},
    {.x = 279, .y = 151, .color = 0x000000},
    {.x = 279, .y = 152, .color = 0x000000},
    {.x = 279, .y = 153, .color = 0x000000},
    {.x = 279, .y = 154, .color = 0x000000},
    {.x = 280, .y = 150, .color = 0x000000},
    {.x = 280, .y = 151, .color = 0xF0F0F0},
    {.x = 280, .y = 152, .color = 0xE5E5E5},
    {.x = 280, .y = 153, .color = 0xDBDADB},
    {.x = 280, .y = 154, .color = 0xD1CFD1},
    {.x = 299, .y = 150, .color = 0x000000},
    {.x = 299, .y = 151, .color = 0xF0F0F0},
    {.x = 299, .y = 152, .color = 0xE5E5E5},
    {.x = 299, .y = 153, .color = 0xDBDADB},
    {.x = 299, .y = 154, .color = 0xD1CFD1}};

test::Image drawn(
    look::WindowDecorator& frame,
    const look::Palette& palette = fluxboxlook::fluxbox_palette(false)) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text::TextSystem::get_default(),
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
  constexpr int tolerance = 2;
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

// The pixels of a button that have \a color, as '#'.
std::string sign(const test::Image& image, const look::WindowDecorator& frame,
                 Region button, std::uint32_t color) {
  const auto left = static_cast<std::int32_t>(frame.button_rect(button).x0);
  std::string rows;
  for (std::int32_t y = -18; y < -2; y++) {
    for (std::int32_t x = 0; x < 16; x++) {
      rows += is_near(pixel_at(image, frame, left + x, y), color) ? '#' : '.';
    }
    rows += '\n';
  }
  return rows;
}

TEST(FluxboxWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window of 300 x 150 with and without the
  //   focus, rendered, at places of its lines, its title bar, its buttons and
  //   the bar below.
  // Success criteria: the measured colors: blue with the focus and gray
  //   without it, both darker downwards; the content is left untouched.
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

TEST(FluxboxWindowTest, WritesTheTitleInTheMiddle) {
  // What is tested: the place and the color of the title, short and too long
  //   for its bar, with and without the focus, in light and in dark colors,
  //   with a font of known width.
  // Success criteria: in the middle of the room beside the buttons; white,
  //   without the focus gray; a long one is cut and ends before the button that
  //   minimizes.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  const gfx::extension::Caps caps;
  struct Case {
    bool dark = false;
    bool focus = false;
    float shade = 0;
  };
  for (const Case& check :
       {Case{.dark = false, .focus = true, .shade = 1},
        Case{.dark = false, .focus = false, .shade = 150.0F / 255},
        Case{.dark = true, .focus = true, .shade = 1},
        Case{.dark = true, .focus = false, .shade = 142.0F / 255}}) {
    const look::Palette palette = fluxboxlook::fluxbox_palette(check.dark);
    for (const std::string& title :
         {std::string("Fluxbox"), std::string(200, 'x')}) {
      SCOPED_TRACE(testing::Message()
                   << check.dark << ' ' << check.focus << ' ' << title.size());
      const auto frame = make_frame(WindowLook::titled);
      frame->set_focus(check.focus);
      frame->set_title(title);
      gfx::Canvas canvas(frame->bounds());
      look::DrawContext context{.canvas = canvas,
                                .caps = caps,
                                .palette = palette,
                                .text = text,
                                .scale = 1};
      frame->draw(context);
      int runs = 0;
      const gfx::DisplayListRef list = canvas.finish();
      for (const gfx::Op operation : list->ops()) {
        if (operation.code() != gfx::OpCode::draw_glyph_run) {
          continue;
        }
        runs++;
        const auto& run = operation.as<gfx::GlyphRunRecord>();
        const float end =
            run.origin.x + (7 * static_cast<float>(run.glyph_count));
        EXPECT_NEAR(run.origin.x + end, 249, 7);
        EXPECT_LE(end, 246);
        EXPECT_LT(run.origin.y, -4);
        EXPECT_GT(run.origin.y, -19 + 9);
        EXPECT_NEAR(run.color.g, check.shade, 0.01F);
      }
      EXPECT_EQ(runs, 1);
    }
  }
}

TEST(FluxboxWindowTest, ButtonsAnswerToAPress) {
  // What is tested: the three buttons at rest, under the mouse and pressed, and
  //   their signs on a yellow title bar.
  // Success criteria: the measured pixels: a light sign in lines of one pixel;
  //   pressed the button is slate with a darker line above and at the left and
  //   a lighter one on the other sides, and the sign stays where it is; the
  //   mouse alone changes nothing; on yellow the signs are black.
  // Why it matters: it is the only answer to the click, the sign is what tells
  //   the buttons apart.
  struct Button {
    Region region;
    std::string sign;
  };
  const std::vector<Button> buttons{{.region = Region::minimize_button,
                                     .sign = "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "..############..\n"
                                             "..#..........#..\n"
                                             "..############..\n"
                                             "................\n"
                                             "................\n"},
                                    {.region = Region::zoom_button,
                                     .sign = "................\n"
                                             "................\n"
                                             "..############..\n"
                                             "..############..\n"
                                             "..#..........#..\n"
                                             "..#..........#..\n"
                                             "..#..........#..\n"
                                             "..#..........#..\n"
                                             "..#..........#..\n"
                                             "..#..........#..\n"
                                             "..#..........#..\n"
                                             "..#..........#..\n"
                                             "..#..........#..\n"
                                             "..############..\n"
                                             "................\n"
                                             "................\n"},
                                    {.region = Region::close_button,
                                     .sign = "................\n"
                                             "................\n"
                                             "..#..........#..\n"
                                             "...#........#...\n"
                                             "....#......#....\n"
                                             ".....#....#.....\n"
                                             "......#..#......\n"
                                             ".......##.......\n"
                                             ".......##.......\n"
                                             "......#..#......\n"
                                             ".....#....#.....\n"
                                             "....#......#....\n"
                                             "...#........#...\n"
                                             "..#..........#..\n"
                                             "................\n"
                                             "................\n"}};
  const std::string dark_line =
      "################\n"
      "#...............\n"
      "#...............\n"
      "#...............\n"
      "#...............\n"
      "#...............\n"
      "#...............\n"
      "#...............\n"
      "#...............\n"
      "#...............\n"
      "#...............\n"
      "#...............\n"
      "#...............\n"
      "#...............\n"
      "#...............\n"
      "#...............\n";
  const std::string light_line =
      "................\n"
      "...............#\n"
      "...............#\n"
      "...............#\n"
      "...............#\n"
      "...............#\n"
      "...............#\n"
      "...............#\n"
      "...............#\n"
      "...............#\n"
      "...............#\n"
      "...............#\n"
      "...............#\n"
      "...............#\n"
      "...............#\n"
      ".###############\n";
  constexpr std::uint32_t light = 0xD6D7E7;
  const look::Palette yellow =
      fluxboxlook::fluxbox_palette(false, gfx::Color{1, 0.88F, 0, 1});
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, light), button.sign);
    EXPECT_EQ(sign(drawn(*frame, yellow), *frame, button.region, 0x000000),
              button.sign);
    frame->set_hover(button.region);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, light), button.sign);
    frame->set_pressed(button.region, true);
    const test::Image held = drawn(*frame);
    EXPECT_EQ(sign(held, *frame, button.region, light), button.sign);
    EXPECT_EQ(sign(held, *frame, button.region, 0x2F3B47), dark_line);
    EXPECT_EQ(sign(held, *frame, button.region, 0x5F778F), light_line);
  }
}

}  // namespace
