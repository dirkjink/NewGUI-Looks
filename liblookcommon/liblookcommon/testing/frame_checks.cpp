// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/testing/frame_checks.hpp>

#include <liblookcommon/testing/frames.hpp>

#include <gtest/gtest.h>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/window_defs.hpp>

#include <memory>
#include <optional>
#include <vector>

namespace lookcommon::testing {

using namespace ngui;
using Region = look::WindowDecorator::Region;

namespace {

std::unique_ptr<look::WindowDecorator> frame_of(
    const look::ControlLook& look, WindowLook window_look,
    WindowFlags flags = {}, const gfx::Size& size = {300, 200}) {
  return make_frame(look, "Window", window_look, flags, size);
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

// No area to resize it lies in a button of the frame.
void check_clear_of_buttons(const look::WindowDecorator& frame,
                            const gfx::Rect& area) {
  for (const Region button :
       {Region::close_button, Region::zoom_button, Region::minimize_button}) {
    EXPECT_FALSE(area.intersects(frame.button_rect(button)));
  }
}

void check_fixed_window(const look::ControlLook& look) {
  const auto fixed =
      frame_of(look, WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
}

bool is_button(Region region) {
  return region == Region::close_button || region == Region::zoom_button ||
         region == Region::minimize_button;
}

// What dragging a point resizes, in the order the window looks for it: a button
// over an edge that resizes stays a button.
Region resized_by(const look::WindowDecorator& frame, const gfx::Point& where) {
  if (is_button(frame.region_at(where))) {
    return Region::none;
  }
  if (frame.resize_rect().contains(where)) {
    return Region::right_bottom_corner;
  }
  for (const look::WindowDecorator::ResizeArea& area : frame.resize_areas()) {
    if (area.rect.contains(where)) {
      return area.region;
    }
  }
  return Region::none;
}

}  // namespace

void check_frames_without_title(const look::ControlLook& look,
                                WindowFlags flags) {
  const auto bordered = frame_of(look, WindowLook::bordered, flags);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  const auto bare = frame_of(look, WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

void check_button_row(const look::ControlLook& look, const ButtonRow& row) {
  const auto frame = frame_of(look, WindowLook::titled);
  EXPECT_EQ(middle(frame->button_rect(Region::close_button)), row.close);
  EXPECT_EQ(middle(frame->button_rect(Region::zoom_button)), row.zoom);
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)), row.minimize);
  EXPECT_EQ(frame->title_bar_rect(), row.title_bar);
  EXPECT_EQ(frame->region_at(row.close), Region::close_button);
  EXPECT_EQ(frame->region_at(row.zoom), Region::zoom_button);
  EXPECT_EQ(frame->region_at(row.minimize), Region::minimize_button);
  EXPECT_EQ(frame->region_at(row.title_text), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

void check_seven_resize_areas(const look::ControlLook& look) {
  const auto frame = frame_of(look, WindowLook::titled);
  ASSERT_EQ(frame->resize_areas().size(), 7U);
  EXPECT_TRUE(frame->bounds().contains(frame->resize_rect()));
  for (const look::WindowDecorator::ResizeArea& area : frame->resize_areas()) {
    EXPECT_TRUE(frame->bounds().contains(area.rect));
    check_clear_of_buttons(*frame, area.rect);
  }
  check_fixed_window(look);
}

void check_resize_areas(const look::ControlLook& look,
                        const std::vector<ResizePoint>& points,
                        const std::optional<gfx::Size>& title_inset) {
  for (const gfx::Size size : {gfx::Size{300, 200}, gfx::Size{4, 3}}) {
    SCOPED_TRACE(size.w);
    const auto frame = frame_of(look, WindowLook::titled, {}, size);
    const gfx::Rect bounds = frame->bounds();
    EXPECT_TRUE(bounds.contains(frame->resize_rect()));
    for (const look::WindowDecorator::ResizeArea& area :
         frame->resize_areas()) {
      if (area.rect.is_empty()) {
        continue;
      }
      EXPECT_TRUE(bounds.contains(area.rect));
      EXPECT_FALSE(area.rect.intersects({0, 0, size.w, size.h}));
      if (title_inset.has_value()) {
        EXPECT_FALSE(area.rect.intersects(frame->title_bar_rect().inset_by_copy(
            title_inset->w, title_inset->h)));
      } else {
        check_clear_of_buttons(*frame, area.rect);
      }
    }
  }
  const auto frame = frame_of(look, WindowLook::titled);
  for (const ResizePoint& point : points) {
    EXPECT_EQ(resized_by(*frame, point.where), point.region)
        << point.where.x << ", " << point.where.y;
  }
  check_fixed_window(look);
}

}  // namespace lookcommon::testing
