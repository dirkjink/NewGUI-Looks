// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/testing/text_systems.hpp>
#include <liblookcommon/window_frame.hpp>

#include <gtest/gtest.h>
#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/window_defs.hpp>

#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

namespace {

using namespace ngui;
using lookcommon::testing::SevenWideText;
using Region = look::WindowDecorator::Region;
using ResizeArea = look::WindowDecorator::ResizeArea;

constexpr std::array order{Region::close_button, Region::zoom_button,
                           Region::minimize_button};
constexpr float edge_width = 4;
constexpr float bar_height = 20;
constexpr float button_width = 10;
constexpr gfx::Size window_size{100, 60};

// A frame of one of the three kinds, 4 wide, with a title bar of 20 and buttons
// of 10 from its right end on.
template <class Frame>
class TestFrame final : public Frame {
 public:
  template <class... Args>
  explicit TestFrame(const Args&... args) : Frame(args...) {
    this->set_window_look(WindowLook::titled);
    this->set_content_size(window_size);
  }

  using Frame::fitted_title;
  using Frame::is_enabled;
  using Frame::place_of;

  [[nodiscard]] gfx::Rect button_rect(Region button) const override {
    if (!this->is_enabled(button)) {
      return {0, 0, 0, 0};
    }
    const float right =
        bar_width() -
        (static_cast<float>(this->place_of(button)) * button_width);
    return {right - button_width, -button_width, right, 0};
  }
  [[nodiscard]] gfx::Rect title_bar_rect() const override {
    return this->has_title_bar()
               ? gfx::Rect{0, edge_width - bar_height, bar_width(), 0}
               : gfx::Rect{0, 0, 0, 0};
  }
  [[nodiscard]] std::vector<ResizeArea> resize_areas() const override {
    if constexpr (std::is_same_v<Frame, lookcommon::WindowFrame>) {
      gfx::Insets grip = edges();
      grip.top = edge_width;
      return this->resize_strips(grip, this->corner_within(15, edge_width));
    } else {
      return Frame::resize_areas();
    }
  }
  void draw(look::DrawContext& /*context*/) override {}

 protected:
  [[nodiscard]] float side_width() const {
    if constexpr (std::is_same_v<Frame, lookcommon::ThinFrame>) {
      return this->edge();
    } else {
      return edge_width;
    }
  }
  [[nodiscard]] gfx::Insets edges() const override {
    const float side = side_width();
    return {.left = side,
            .top = this->has_title_bar() ? bar_height : side,
            .right = side,
            .bottom = side};
  }
  [[nodiscard]] float bar_width() const override {
    return std::max(this->content_size().w,
                    static_cast<float>(this->button_count()) * button_width);
  }
};

using Ring = TestFrame<lookcommon::WindowFrame>;
using Shadowed = TestFrame<lookcommon::ShadowFrame>;
using Thin = TestFrame<lookcommon::ThinFrame>;

Ring ring(const text::TextSystem& text,
          const lookcommon::FrameButtons& buttons = {.order = order}) {
  return Ring(text, buttons);
}

Shadowed shadowed(const text::TextSystem& text) {
  return Shadowed(text, lookcommon::FrameButtons{.order = order},
                  lookcommon::ShadowGrip{.corner = 10, .outside = 5});
}

Thin thin(const text::TextSystem& text) {
  return Thin(text, lookcommon::FrameButtons{.order = order},
              lookcommon::ThinGrip{
                  .edge = edge_width, .line = 1, .width = 6, .corner = 12});
}

// What a point resizes, as NewGUI's window looks it up.
std::optional<Region> resized_at(const look::WindowDecorator& frame,
                                 gfx::Point where) {
  for (const ResizeArea& area : frame.resize_areas()) {
    if (area.rect.contains(where)) {
      return area.region;
    }
  }
  if (frame.resize_rect().contains(where)) {
    return Region::right_bottom_corner;
  }
  return std::nullopt;
}

// Whether a point belongs to the frame's shape.
bool covers(const look::WindowDecorator& frame, gfx::Point where) {
  return std::ranges::any_of(frame.footprint(), [&](const gfx::Rect& part) {
    return part.contains(where);
  });
}

TEST(WindowFrameTest, IsAsLargeAsItsEdges) {
  // What is tested: bounds() and footprint() of a titled, a bordered and a
  //   borderless window, and of one narrower than its buttons.
  // Success criteria: the edges around the content, at the top the title bar
  //   where there is one; without border the content alone and no shape; the
  //   frame does not become narrower than the buttons.
  // Why it matters: the window is made as large as the bounds, and its shape
  //   decides where clicks go through to the window below.
  const SevenWideText text;
  Ring frame = ring(text);
  EXPECT_EQ(frame.bounds(), (gfx::Rect{-4, -20, 104, 64}));
  EXPECT_EQ(frame.footprint(), (std::vector<gfx::Rect>{{-4, -20, 104, 0},
                                                       {-4, 0, 0, 60},
                                                       {100, 0, 104, 60},
                                                       {-4, 60, 104, 64}}));
  frame.set_content_size({5, 60});
  EXPECT_EQ(frame.bounds(), (gfx::Rect{-4, -20, 34, 64}));
  frame.set_window_look(WindowLook::bordered);
  EXPECT_EQ(frame.bounds(), (gfx::Rect{-4, -4, 9, 64}));
  frame.set_window_look(WindowLook::no_border);
  EXPECT_EQ(frame.bounds(), (gfx::Rect{0, 0, 5, 60}));
  EXPECT_TRUE(frame.footprint().empty());
}

TEST(WindowFrameTest, HasTheButtonsTheWindowAllows) {
  // What is tested: is_enabled() and place_of() with all buttons, with flags
  //   that take one away, without a title bar, with the rules for zooming and
  //   for floating windows, and with an order that lacks a button.
  // Success criteria: a button is there only if the window, the rules and the
  //   order have it, and the others move up.
  // Why it matters: a button that does nothing misleads, and a gap or two
  //   buttons in one place cannot be hit.
  const SevenWideText text;
  Ring frame = ring(text);
  EXPECT_TRUE(std::ranges::all_of(
      order, [&](Region button) { return frame.is_enabled(button); }));
  EXPECT_FALSE(frame.is_enabled(Region::title_bar));
  EXPECT_EQ(frame.place_of(Region::minimize_button), 2);
  frame.set_flags(WindowFlag::not_zoomable);
  EXPECT_FALSE(frame.is_enabled(Region::zoom_button));
  EXPECT_EQ(frame.place_of(Region::minimize_button), 1);
  frame.set_window_look(WindowLook::bordered);
  EXPECT_FALSE(frame.is_enabled(Region::close_button));

  Ring strict = ring(
      text,
      {.order = order, .zoom_needs_resizing = true, .small_only_closes = true});
  EXPECT_TRUE(strict.is_enabled(Region::zoom_button));
  strict.set_flags(WindowFlag::not_resizable);
  EXPECT_FALSE(strict.is_enabled(Region::zoom_button));
  EXPECT_TRUE(strict.is_enabled(Region::minimize_button));
  strict.set_window_look(WindowLook::floating);
  EXPECT_TRUE(strict.is_enabled(Region::close_button));
  EXPECT_FALSE(strict.is_enabled(Region::minimize_button));

  constexpr std::array only{Region::close_button};
  EXPECT_FALSE(ring(text, {.order = only}).is_enabled(Region::zoom_button));
}

TEST(WindowFrameTest, NamesTheRegionOfAPoint) {
  // What is tested: region_at() on a button, on the title bar, in the corner
  //   that resizes, in the content, and without border.
  // Success criteria: the region drawn there; none in the content and without
  //   border.
  // Why it matters: the window closes, moves or resizes by it.
  const SevenWideText text;
  Ring frame = ring(text);
  EXPECT_EQ(frame.region_at({95, -5}), Region::close_button);
  EXPECT_EQ(frame.region_at({85, -5}), Region::zoom_button);
  EXPECT_EQ(frame.region_at({30, -5}), Region::title_bar);
  EXPECT_EQ(frame.region_at({102, 62}), Region::right_bottom_corner);
  EXPECT_EQ(frame.region_at({50, 30}), Region::none);
  frame.set_window_look(WindowLook::no_border);
  EXPECT_EQ(frame.region_at({95, -5}), Region::none);
}

TEST(WindowFrameTest, ResizesAllAroundOnItsEdges) {
  // What is tested: resize_strips() and resize_rect(): each edge in its middle,
  //   both arms of each corner, a point inside, a very small window, and one
  //   that cannot be resized.
  // Success criteria: each place resizes its side or corner; corners share a
  //   small window evenly; nothing resizes where the window does not.
  // Why it matters: a strip that is missing or swapped makes a window that
  //   cannot be resized there, or that moves the wrong side.
  const SevenWideText text;
  Ring frame = ring(text);
  EXPECT_EQ(resized_at(frame, {-2, 20}), Region::left_border);
  EXPECT_EQ(resized_at(frame, {102, 20}), Region::right_border);
  EXPECT_EQ(resized_at(frame, {50, -18}), Region::top_border);
  EXPECT_EQ(resized_at(frame, {50, 62}), Region::bottom_border);
  for (const gfx::Point where : {gfx::Point{5, -18}, gfx::Point{-2, -10}}) {
    EXPECT_EQ(resized_at(frame, where), Region::left_top_corner);
  }
  for (const gfx::Point where : {gfx::Point{95, -18}, gfx::Point{102, -10}}) {
    EXPECT_EQ(resized_at(frame, where), Region::right_top_corner);
  }
  for (const gfx::Point where : {gfx::Point{5, 62}, gfx::Point{-2, 55}}) {
    EXPECT_EQ(resized_at(frame, where), Region::left_bottom_corner);
  }
  for (const gfx::Point where :
       {gfx::Point{95, 62}, gfx::Point{102, 55}, gfx::Point{102, 62}}) {
    EXPECT_EQ(resized_at(frame, where), Region::right_bottom_corner);
  }
  EXPECT_EQ(resized_at(frame, {50, 30}), std::nullopt);

  frame.set_window_look(WindowLook::bordered);
  frame.set_content_size({6, 60});
  EXPECT_EQ(resized_at(frame, {2, 62}), Region::left_bottom_corner);
  EXPECT_EQ(resized_at(frame, {4, 62}), Region::right_bottom_corner);

  frame.set_flags(WindowFlag::not_resizable);
  EXPECT_TRUE(frame.resize_areas().empty());
  EXPECT_TRUE(frame.resize_rect().is_empty());
}

TEST(WindowFrameTest, ShortensATitleThatIsTooLong) {
  // What is tested: fitted_title() with exactly the room the title needs, and
  //   with less.
  // Success criteria: the whole title, then a shorter one that fits.
  // Why it matters: a longer title would run into the buttons.
  const SevenWideText text;
  Ring frame = ring(text);
  frame.set_title("Title");
  EXPECT_EQ(frame.fitted_title(text, text::FontRole::bold, 35), "Title");
  const std::string shown = frame.fitted_title(text, text::FontRole::bold, 34);
  EXPECT_LT(shown.size(), 5U);
  EXPECT_LE(text.string_width(shown, text::FontRole::bold), 34);
}

TEST(ShadowFrameTest, ResizesInItsShadow) {
  // What is tested: resize_areas(), resize_rect() and footprint() of a frame
  //   that resizes outside itself.
  // Success criteria: every side and corner resizes within 5 pixels outside the
  //   frame, not beyond and not inside; the corner at the lower right also
  //   inside, over at most a third of the content; all of it belongs to the
  //   shape, the rest of the shadow does not.
  // Why it matters: such windows have no edge one can see; without the strips
  //   they could not be resized, and with a larger shape they would take the
  //   clicks of the windows below.
  const SevenWideText text;
  Shadowed frame = shadowed(text);
  EXPECT_EQ(resized_at(frame, {-6, 20}), Region::left_border);
  EXPECT_EQ(resized_at(frame, {106, 20}), Region::right_border);
  EXPECT_EQ(resized_at(frame, {50, -22}), Region::top_border);
  EXPECT_EQ(resized_at(frame, {50, 66}), Region::bottom_border);
  EXPECT_EQ(resized_at(frame, {-6, -22}), Region::left_top_corner);
  EXPECT_EQ(resized_at(frame, {106, -22}), Region::right_top_corner);
  EXPECT_EQ(resized_at(frame, {-6, 66}), Region::left_bottom_corner);
  EXPECT_EQ(resized_at(frame, {106, 66}), Region::right_bottom_corner);
  EXPECT_EQ(resized_at(frame, {-10, 20}), std::nullopt);
  EXPECT_EQ(resized_at(frame, {-2, 20}), std::nullopt);
  EXPECT_EQ(frame.resize_rect(), (gfx::Rect{90, 50, 109, 69}));
  EXPECT_TRUE(covers(frame, {-6, 20}));
  EXPECT_TRUE(covers(frame, {50, -10}));
  EXPECT_FALSE(covers(frame, {-10, 20}));
  frame.set_content_size({30, 9});
  EXPECT_EQ(frame.resize_rect(), (gfx::Rect{20, 6, 39, 18}));
  frame.set_flags(WindowFlag::not_resizable);
  EXPECT_TRUE(frame.resize_areas().empty());
  EXPECT_FALSE(covers(frame, {-6, 20}));
}

TEST(ThinFrameTest, CanBeTakenHoldOfOutsideALine) {
  // What is tested: bounds(), resize_areas(), resize_rect() and footprint() of
  // a
  //   frame of 4 pixels and of the line around a bordered window, with a least
  //   width of 6; then of one that cannot be resized.
  // Success criteria: what is missing to 6 pixels lies outside the frame and
  //   belongs to its shape; without resizing nothing lies outside.
  // Why it matters: a line of one pixel is hardly ever hit with a mouse.
  const SevenWideText text;
  Thin frame = thin(text);
  EXPECT_EQ(frame.bounds(), (gfx::Rect{-6, -22, 106, 66}));
  frame.set_window_look(WindowLook::bordered);
  EXPECT_EQ(frame.bounds(), (gfx::Rect{-6, -6, 106, 66}));
  EXPECT_EQ(resized_at(frame, {-5, 30}), Region::left_border);
  EXPECT_EQ(resized_at(frame, {50, -0.5F}), Region::top_border);
  EXPECT_EQ(resized_at(frame, {105, 65}), Region::right_bottom_corner);
  EXPECT_EQ(resized_at(frame, {0.5F, 30}), std::nullopt);
  EXPECT_EQ(frame.resize_rect(), (gfx::Rect{100, 60, 106, 66}));
  EXPECT_TRUE(covers(frame, {-5, 30}));
  frame.set_flags(WindowFlag::not_resizable);
  EXPECT_EQ(frame.bounds(), (gfx::Rect{-1, -1, 101, 61}));
  EXPECT_FALSE(covers(frame, {-5, 30}));
  frame.set_window_look(WindowLook::no_border);
  EXPECT_TRUE(frame.footprint().empty());
}

}  // namespace
