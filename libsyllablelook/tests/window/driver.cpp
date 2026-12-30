// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsyllablelook/syllable_look.hpp>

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
  auto frame = syllablelook::create_syllable_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size(size);
  frame->set_focus(true);
  frame->set_title("Syllable");
  return frame;
}

TEST(SyllableWindowTest, HasItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: the frame is 5 wide and 25 high above; the
  //   buttons that minimize, maximize and close are 24 x 18, the last one at
  //   the end of the content, the others 27 and 52 pixels before it.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-5, -25, 305, 205}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -21, 300, 0}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{224, -21, 248, -3}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{249, -21, 273, -3}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{276, -21, 300, -3}));
  EXPECT_EQ(frame->region_at({230, -9}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({260, -9}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({290, -9}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -9}), Region::title_bar);
  EXPECT_EQ(frame->region_at({100, 100}), Region::none);
}

TEST(SyllableWindowTest, LeavesThePlaceOfAMissingButton) {
  // What is tested: the buttons of windows that cannot be closed, minimized or
  //   resized.
  // Success criteria: as measured, the button is gone, one drags the window at
  //   its place, and the others stay where they are; a window that cannot be
  //   resized has none that maximizes.
  // Why it matters: whoever looks for a button finds it at the same place in
  //   every window.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{249, -21, 273, -3}));
  EXPECT_EQ(open->region_at({290, -9}), Region::title_bar);
  const auto shown =
      make_frame(WindowLook::titled, WindowFlag::not_minimizable);
  EXPECT_TRUE(shown->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(shown->region_at({230, -9}), Region::title_bar);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button),
            (gfx::Rect{224, -21, 248, -3}));
}

TEST(SyllableWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar, without a border, and one that
  //   cannot be resized.
  // Success criteria: a bordered window has the frame on every side, but no
  //   title bar and no buttons; a window that cannot be resized has the frame
  //   of the others, as measured; one without border has none at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-5, -5, 305, 205}));
  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            (gfx::Rect{-5, -25, 305, 205}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(SyllableWindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: as measured: the frame resizes, above by its upper four
  //   rows, and the corners in both directions, 16 pixels along the edges above
  //   and below and 8 up the sides; the areas lie in the frame's bounds and in
  //   none of the buttons or the content; there are none for a fixed window.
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
  struct Corner {
    gfx::Point where{};
    Region region = Region::none;
  };
  for (const Corner& corner :
       {Corner{.where = {-5, -25}, .region = Region::left_top_corner},
        Corner{.where = {10, -22}, .region = Region::left_top_corner},
        Corner{.where = {11, -22}, .region = Region::top_border},
        Corner{.where = {-5, -21}, .region = Region::left_border},
        Corner{.where = {288, -25}, .region = Region::top_border},
        Corner{.where = {289, -25}, .region = Region::right_top_corner},
        Corner{.where = {304, -21}, .region = Region::right_border},
        Corner{.where = {-1, 100}, .region = Region::left_border},
        Corner{.where = {300, 100}, .region = Region::right_border},
        Corner{.where = {-5, 196}, .region = Region::left_border},
        Corner{.where = {-5, 197}, .region = Region::left_bottom_corner},
        Corner{.where = {10, 204}, .region = Region::left_bottom_corner},
        Corner{.where = {11, 204}, .region = Region::bottom_border},
        Corner{.where = {288, 200}, .region = Region::bottom_border},
        Corner{.where = {289, 200}, .region = Region::right_bottom_corner},
        Corner{.where = {304, 196}, .region = Region::right_border},
        Corner{.where = {304, 197}, .region = Region::right_bottom_corner}}) {
    EXPECT_EQ(region_at(corner.where), corner.region)
        << corner.where.x << ", " << corner.where.y;
  }
  EXPECT_EQ(region_at({150, -21}), Region::none);
  EXPECT_EQ(frame->region_at({150, -21}), Region::title_bar);
  EXPECT_TRUE(frame->resize_rect().contains({304, 204}));
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
  EXPECT_EQ(fixed->region_at({-2, 100}), Region::none);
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

// All as measured
const std::vector<Place> focused_places{{.x = 150, .y = -25, .color = 0x0F2032},
                                        {.x = -5, .y = -25, .color = 0x0F2032},
                                        {.x = 304, .y = -25, .color = 0x0F2032},
                                        {.x = -5, .y = 60, .color = 0x0F2032},
                                        {.x = 304, .y = 60, .color = 0x0F2032},
                                        {.x = 150, .y = 154, .color = 0x0F2032},
                                        {.x = 150, .y = -24, .color = 0x6490DF},
                                        {.x = -4, .y = 60, .color = 0x6490DF},
                                        {.x = 303, .y = 60, .color = 0x193E50},
                                        {.x = 150, .y = 153, .color = 0x193E50},
                                        {.x = -3, .y = 60, .color = 0x3E65AC},
                                        {.x = -2, .y = 60, .color = 0x3E65AC},
                                        {.x = 301, .y = 60, .color = 0x3E65AC},
                                        {.x = 302, .y = 60, .color = 0x3E65AC},
                                        {.x = 150, .y = 151, .color = 0x3E65AC},
                                        {.x = 150, .y = 152, .color = 0x3E65AC},
                                        {.x = 150, .y = -1, .color = 0x1D4062},
                                        {.x = -1, .y = 60, .color = 0x1D4062},
                                        {.x = 300, .y = 60, .color = 0x1D4062},
                                        {.x = 150, .y = 150, .color = 0x1D4062},
                                        {.x = 150, .y = -23, .color = 0x224990},
                                        {.x = 150, .y = -22, .color = 0x244B92},
                                        {.x = 150, .y = -21, .color = 0x264D94},
                                        {.x = 150, .y = -20, .color = 0x284F96},
                                        {.x = 150, .y = -19, .color = 0x2A5198},
                                        {.x = 150, .y = -18, .color = 0x2C539A},
                                        {.x = 150, .y = -17, .color = 0x2E559C},
                                        {.x = 150, .y = -16, .color = 0x30579E},
                                        {.x = 150, .y = -15, .color = 0x3259A0},
                                        {.x = 150, .y = -14, .color = 0x345BA2},
                                        {.x = 150, .y = -13, .color = 0x365DA4},
                                        {.x = 150, .y = -12, .color = 0x385FA6},
                                        {.x = 150, .y = -11, .color = 0x3A61A8},
                                        {.x = 150, .y = -10, .color = 0x3C63AA},
                                        {.x = 150, .y = -9, .color = 0x3E65AC},
                                        {.x = 150, .y = -8, .color = 0x4067AE},
                                        {.x = 150, .y = -7, .color = 0x4269B0},
                                        {.x = 150, .y = -6, .color = 0x446BB2},
                                        {.x = 150, .y = -5, .color = 0x466DB4},
                                        {.x = 150, .y = -4, .color = 0x486FB6},
                                        {.x = 150, .y = -3, .color = 0x4A71B8},
                                        {.x = 150, .y = -2, .color = 0x4C73BA}};
const std::vector<Place> unfocused_places{
    {.x = 150, .y = -25, .color = 0x0F2032},
    {.x = -5, .y = -25, .color = 0x0F2032},
    {.x = 304, .y = -25, .color = 0x0F2032},
    {.x = -5, .y = 60, .color = 0x0F2032},
    {.x = 304, .y = 60, .color = 0x0F2032},
    {.x = 150, .y = 154, .color = 0x0F2032},
    {.x = 150, .y = -24, .color = 0xF4F4F4},
    {.x = -4, .y = 60, .color = 0xF4F4F4},
    {.x = 303, .y = 60, .color = 0xB8B8B8},
    {.x = 150, .y = 153, .color = 0xB8B8B8},
    {.x = -3, .y = 60, .color = 0xBFBFBF},
    {.x = -2, .y = 60, .color = 0xBFBFBF},
    {.x = 301, .y = 60, .color = 0xBFBFBF},
    {.x = 302, .y = 60, .color = 0xBFBFBF},
    {.x = 150, .y = 151, .color = 0xBFBFBF},
    {.x = 150, .y = 152, .color = 0xBFBFBF},
    {.x = 150, .y = -1, .color = 0x1D4062},
    {.x = -1, .y = 60, .color = 0x1D4062},
    {.x = 300, .y = 60, .color = 0x1D4062},
    {.x = 150, .y = 150, .color = 0x1D4062},
    {.x = 150, .y = -23, .color = 0xC1C1C1},
    {.x = 150, .y = -22, .color = 0xC3C3C3},
    {.x = 150, .y = -21, .color = 0xC5C5C5},
    {.x = 150, .y = -20, .color = 0xC7C7C7},
    {.x = 150, .y = -19, .color = 0xC9C9C9},
    {.x = 150, .y = -18, .color = 0xCBCBCB},
    {.x = 150, .y = -17, .color = 0xCDCDCD},
    {.x = 150, .y = -16, .color = 0xCFCFCF},
    {.x = 150, .y = -15, .color = 0xD1D1D1},
    {.x = 150, .y = -14, .color = 0xD3D3D3},
    {.x = 150, .y = -13, .color = 0xD5D5D5},
    {.x = 150, .y = -12, .color = 0xD7D7D7},
    {.x = 150, .y = -11, .color = 0xD9D9D9},
    {.x = 150, .y = -10, .color = 0xDBDBDB},
    {.x = 150, .y = -9, .color = 0xDDDDDD},
    {.x = 150, .y = -8, .color = 0xDFDFDF},
    {.x = 150, .y = -7, .color = 0xE1E1E1},
    {.x = 150, .y = -6, .color = 0xE3E3E3},
    {.x = 150, .y = -5, .color = 0xE5E5E5},
    {.x = 150, .y = -4, .color = 0xE7E7E7},
    {.x = 150, .y = -3, .color = 0xE9E9E9},
    {.x = 150, .y = -2, .color = 0xEBEBEB}};

test::Image drawn(
    look::WindowDecorator& frame,
    const look::Palette& palette = syllablelook::syllable_palette(false),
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

bool is_near(const test::Rgba8& pixel, std::uint32_t color, int tolerance = 2) {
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

// The colors of a column of \a button, \a x pixels from its left, against
// those measured from the top to the bottom.
void expect_column(const test::Image& image, const look::WindowDecorator& frame,
                   Region button, std::int32_t x,
                   const std::vector<std::uint32_t>& expected) {
  const gfx::Rect area = frame.button_rect(button);
  auto y = static_cast<std::int32_t>(area.y0);
  for (const std::uint32_t color : expected) {
    EXPECT_TRUE(is_near(
        pixel_at(image, frame, static_cast<std::int32_t>(area.x0) + x, y),
        color))
        << "column " << x << ", row " << y;
    y++;
  }
  EXPECT_EQ(static_cast<float>(y), area.y1);
}

// The sign of \a button, whose color is \a sign, and five pixels around it.
std::string sign_picture(const test::Image& image,
                         const look::WindowDecorator& frame, Region button,
                         std::uint32_t sign = 0xFEFEFE) {
  const gfx::Rect area = frame.button_rect(button);
  constexpr int beside = 8;
  constexpr int above = 5;
  std::string rows;
  for (auto y = static_cast<std::int32_t>(area.y0) + above;
       y < static_cast<std::int32_t>(area.y1) - above; y++) {
    for (auto x = static_cast<std::int32_t>(area.x0) + beside;
         x < static_cast<std::int32_t>(area.x1) - beside; x++) {
      rows += is_near(pixel_at(image, frame, x, y), sign, 0) ? '#' : '.';
    }
    rows += '\n';
  }
  return rows;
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

// Expects the pixels of \a places in the frame of a window of 300 x 150 without
// a title, and that its content is left as it was.
void expect_places(const std::vector<Place>& places, bool focus,
                   const look::Palette& palette) {
  const auto frame = make_frame(WindowLook::titled, {}, {300, 150});
  frame->set_title("");
  frame->set_focus(focus);
  const test::Image image = drawn(*frame, palette);
  for (const Place& place : places) {
    const test::Rgba8 there = pixel_at(image, *frame, place.x, place.y);
    EXPECT_TRUE(is_near(there, place.color))
        << focus << ", " << place.x << ", " << place.y << ": "
        << static_cast<int>(there.r) << ' ' << static_cast<int>(there.g) << ' '
        << static_cast<int>(there.b);
  }
  for (const auto& [x, y] : {std::pair{0, 0}, std::pair{299, 0},
                             std::pair{0, 149}, std::pair{299, 149}}) {
    EXPECT_TRUE(is_near(pixel_at(image, *frame, x, y), outside));
  }
}

TEST(SyllableWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window of 300 x 150 with and without the
  //   focus, rendered, at places of its lines, its sides and every row of its
  //   title bar.
  // Success criteria: the measured colors: with the focus a blue frame whose
  //   title bar gets lighter downwards, without it a gray one; the content is
  //   left untouched.
  // Why it matters: the blue is what tells which window has the focus; drawing
  //   into the content would cover the application.
  expect_places(focused_places, true, syllablelook::syllable_palette(false));
  expect_places(unfocused_places, false, syllablelook::syllable_palette(false));
}

TEST(SyllableWindowTest, FollowsTheAccent) {
  // What is tested: the frame in dark colors and with a green accent.
  // Success criteria: with the focus the same blue in dark windows, and sides
  //   in the green given, with darker lines; without the focus a dark gray one
  //   in dark windows.
  // Why it matters: a light frame around a dark window would dazzle.
  const std::vector<Place> dark{{.x = -3, .y = 60, .color = 0x3E65AC},
                                {.x = 150, .y = -23, .color = 0x224990}};
  expect_places(dark, true, syllablelook::syllable_palette(true));
  const look::Palette palette = syllablelook::syllable_palette(
      false, gfx::Color::from_rgba8(0x4E, 0x9A, 0x06, 255));
  expect_places({{.x = -3, .y = 60, .color = 0x4E9A06}}, true, palette);
  const auto frame = make_frame(WindowLook::titled, {}, {300, 150});
  const test::Image green = drawn(*frame, palette);
  EXPECT_LT(pixel_at(green, *frame, 303, 60).g,
            pixel_at(green, *frame, 302, 60).g);
  frame->set_focus(false);
  const test::Image behind =
      drawn(*frame, syllablelook::syllable_palette(true));
  EXPECT_LT(pixel_at(behind, *frame, -3, 60).g, 0x50);
}

TEST(SyllableWindowTest, FramesWindowsWithoutATitle) {
  // What is tested: the frame of a bordered window, 300 x 150.
  // Success criteria: the lines and the color of the sides on all of them.
  // Why it matters: without the line above, the frame would look cut off.
  const auto bordered = make_frame(WindowLook::bordered, {}, {300, 150});
  const test::Image edges = drawn(*bordered);
  EXPECT_TRUE(is_near(pixel_at(edges, *bordered, 150, -5), 0x0F2032));
  EXPECT_TRUE(is_near(pixel_at(edges, *bordered, 150, -4), 0x6490DF));
  EXPECT_TRUE(is_near(pixel_at(edges, *bordered, 150, -2), 0x3E65AC));
  EXPECT_TRUE(is_near(pixel_at(edges, *bordered, 150, -1), 0x1D4062));
}

// The texts that \a frame draws.
std::vector<gfx::GlyphRunRecord> runs_of(look::WindowDecorator& frame,
                                         const look::Palette& palette,
                                         const text::TextSystem& text) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text,
                            .scale = 1};
  frame.draw(context);
  std::vector<gfx::GlyphRunRecord> runs;
  const gfx::DisplayListRef list = canvas.finish();
  for (const gfx::Op operation : list->ops()) {
    if (operation.code() == gfx::OpCode::draw_glyph_run) {
      runs.push_back(operation.as<gfx::GlyphRunRecord>());
    }
  }
  return runs;
}

TEST(SyllableWindowTest, WritesTheTitleOnItsBar) {
  // What is tested: the place and the color of the title, short, empty and too
  //   long for its bar, with and without the focus, in light and in dark
  //   colors, with a font of known width.
  // Success criteria: at the left end of the bar, once, white with the focus
  //   and gray without it, as measured; a long one is cut before the buttons.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  for (const bool dark : {false, true}) {
    const look::Palette palette = syllablelook::syllable_palette(dark);
    for (const bool focus : {true, false}) {
      for (const std::string& title :
           {std::string("Syllable"), std::string(200, 'x'), std::string()}) {
        SCOPED_TRACE(testing::Message()
                     << dark << ' ' << focus << ' ' << title.size());
        const auto frame = make_frame(WindowLook::titled);
        frame->set_focus(focus);
        frame->set_title(title);
        const std::vector<gfx::GlyphRunRecord> runs =
            runs_of(*frame, palette, text);
        ASSERT_EQ(runs.size(), title.empty() ? 0U : 1U);
        if (runs.empty()) {
          continue;
        }
        const gfx::GlyphRunRecord& shown = runs.front();
        const float width = 7 * static_cast<float>(shown.glyph_count);
        EXPECT_EQ(shown.origin.x, 6);
        EXPECT_LE(shown.origin.x + width, 220);
        EXPECT_LT(shown.origin.y, -4);
        EXPECT_GT(shown.origin.y, -21 + 9);
        const float behind = dark ? 154.0F : 128.0F;
        const float expected = focus ? 1.0F : behind / 255.0F;
        EXPECT_NEAR(shown.color.g, expected, 0.01F);
      }
    }
  }
}

TEST(SyllableWindowTest, ButtonsHaveSigns) {
  // What is tested: the three buttons of a window with the focus and one
  //   without it, and one under the mouse and held.
  // Success criteria: the measured pixels: a plate that gets darker downwards,
  //   gray without the focus, with a bar, a window or a cross; the mouse
  //   changes nothing; one that is held gets lighter downwards.
  // Why it matters: the sign is what tells the buttons apart, and only the
  //   plate shows that a button is held.
  const auto frame = make_frame(WindowLook::titled);
  const std::string close =
      "##....##\n###..###\n.######.\n..####..\n"
      "..####..\n.######.\n###..###\n##....##\n";
  const std::string zoom =
      "########\n########\n#......#\n#......#\n"
      "#......#\n#......#\n#......#\n########\n";
  const std::string minimize =
      "........\n........\n........\n........\n"
      "........\n........\n########\n########\n";
  const auto expect_signs = [&](const test::Image& image) {
    EXPECT_EQ(sign_picture(image, *frame, Region::close_button), close);
    EXPECT_EQ(sign_picture(image, *frame, Region::zoom_button), zoom);
    EXPECT_EQ(sign_picture(image, *frame, Region::minimize_button), minimize);
  };
  const std::vector<std::uint32_t> first{
      0x264D94, 0x24507D, 0x234E7A, 0x224C76, 0x214A73, 0x204971,
      0x1F476E, 0x1E446A, 0x1D4267, 0x1B3E60, 0x1B3E60, 0x1B3E60,
      0x1B3E60, 0x1B3F61, 0x1B3F61, 0x1B3F61, 0x1B3F61, 0x486FB6};
  const std::vector<std::uint32_t> second{
      0x255380, 0x6BA6E2, 0x9EC6ED, 0x98C2EB, 0x91BDEA, 0x8CBBE9,
      0x85B6E8, 0x7FB3E7, 0x79AFE5, 0x5F9EDF, 0x5F9EDF, 0x60A0E0,
      0x62A1E0, 0x63A2E0, 0x65A3E1, 0x66A4E1, 0x3E88D4, 0x173654};
  const std::vector<std::uint32_t> inside{
      0x255380, 0xA5CAEE, 0x5380D0, 0x527FCE, 0x517DCB, 0x4F7BC9,
      0x4E7AC7, 0x4D78C5, 0x4B76C2, 0x4A75C0, 0x4973BE, 0x4771BC,
      0x466FB9, 0x456EB7, 0x436CB5, 0x426AB3, 0x68A5E1, 0x173654};
  for (const Region pointed : {Region::none, Region::close_button}) {
    frame->set_hover(pointed);
    const test::Image rest = drawn(*frame);
    expect_signs(rest);
    for (const Region button :
         {Region::close_button, Region::zoom_button, Region::minimize_button}) {
      for (const auto& [x, colors] :
           {std::pair{0, first}, std::pair{1, second}, std::pair{3, inside},
            std::pair{22, second}, std::pair{23, first}}) {
        expect_column(rest, *frame, button, x, colors);
      }
    }
  }

  frame->set_pressed(Region::close_button, true);
  const test::Image held = drawn(*frame);
  EXPECT_EQ(sign_picture(held, *frame, Region::close_button, 0xD9E7E7), close);
  expect_column(held, *frame, Region::close_button, 0,
                {0x264D94, 0x1B3F61, 0x1B3F61, 0x1B3F61, 0x1B3F61, 0x1B3E60,
                 0x1B3E60, 0x1B3E60, 0x1B3E60, 0x1D4267, 0x1E446A, 0x1F476E,
                 0x204971, 0x214A73, 0x224C76, 0x234E7A, 0x24507D, 0x486FB6});
  expect_column(held, *frame, Region::close_button, 1,
                {0x173654, 0x456B91, 0x667F98, 0x627D97, 0x5D7996, 0x5A7896,
                 0x567595, 0x527394, 0x4E7093, 0x3D668F, 0x3D668F, 0x3E6790,
                 0x3F6890, 0x406890, 0x416990, 0x426990, 0x285888, 0x255380});
  expect_column(held, *frame, Region::close_button, 3,
                {0x173654, 0x6A8299, 0x426AB3, 0x436CB5, 0x456EB7, 0x466FB9,
                 0x4771BC, 0x4973BE, 0x4A75C0, 0x4B76C2, 0x4D78C5, 0x4E7AC7,
                 0x4F7BC9, 0x517DCB, 0x527FCE, 0x5380D0, 0x6A8299, 0x255380});
  EXPECT_EQ(sign_picture(held, *frame, Region::zoom_button), zoom);
  frame->set_pressed(Region::close_button, false);

  frame->set_focus(false);
  const test::Image behind = drawn(*frame);
  expect_signs(behind);
  expect_column(behind, *frame, Region::close_button, 0,
                {0xC5C5C5, 0x8F8F8F, 0x8D8D8D, 0x8C8C8C, 0x8A8A8A, 0x898989,
                 0x878787, 0x848484, 0x828282, 0x7F7F7F, 0x7F7F7F, 0x7F7F7F,
                 0x7F7F7F, 0x7F7F7F, 0x7F7F7F, 0x7F7F7F, 0x7F7F7F, 0xE7E7E7});
  expect_column(behind, *frame, Region::close_button, 1,
                {0x919191, 0xCBCBCB, 0xDFDFDF, 0xDCDCDC, 0xDADADA, 0xD8D8D8,
                 0xD5D5D5, 0xD4D4D4, 0xD1D1D1, 0xC6C6C6, 0xC6C6C6, 0xC7C7C7,
                 0xC8C8C8, 0xC8C8C8, 0xC9C9C9, 0xCACACA, 0xB6B6B6, 0x777777});
  expect_column(behind, *frame, Region::close_button, 3,
                {0x919191, 0xE1E1E1, 0xB7B7B7, 0xB6B6B6, 0xB5B5B5, 0xB4B4B4,
                 0xB3B3B3, 0xB2B2B2, 0xB0B0B0, 0xAFAFAF, 0xAEAEAE, 0xADADAD,
                 0xABABAB, 0xAAAAAA, 0xA9A9A9, 0xA8A8A8, 0xCACACA, 0x777777});
}
}  // namespace
