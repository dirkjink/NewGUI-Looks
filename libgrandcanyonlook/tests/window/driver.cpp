// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgrandcanyonlook/grand_canyon_look.hpp>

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
  auto frame =
      grandcanyonlook::create_grand_canyon_look()->create_window_decorator(
          text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size(size);
  frame->set_focus(true);
  frame->set_title("Grand Canyon");
  return frame;
}

TEST(GrandCanyonWindowTest, HasItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: the frame is 3 wide and 19 high above; the
  //   buttons that minimize, maximize and close follow each other, 18 pixels
  //   each, up to the end of the content.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-3, -19, 303, 203}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -16, 300, 0}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{246, -16, 264, -1}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{264, -16, 282, -1}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{282, -16, 300, -1}));
  EXPECT_EQ(frame->region_at({255, -9}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({272, -9}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({291, -9}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -9}), Region::title_bar);
  EXPECT_EQ(frame->region_at({100, 10}), Region::none);
}

TEST(GrandCanyonWindowTest, LeavesOutAMissingButton) {
  // What is tested: a window that cannot be closed, one that cannot be
  //   minimized, and one that cannot be resized.
  // Success criteria: it has no such button, one that cannot be resized none
  //   that maximizes; the others move to the right.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{282, -16, 300, -1}));
  EXPECT_EQ(open->region_at({255, -9}), Region::title_bar);
  const auto shown =
      make_frame(WindowLook::titled, WindowFlag::not_minimizable);
  EXPECT_TRUE(shown->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(shown->region_at({255, -9}), Region::title_bar);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button),
            (gfx::Rect{264, -16, 282, -1}));
}

TEST(GrandCanyonWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar, without a border, and one that
  //   cannot be resized.
  // Success criteria: a bordered window has the frame on every side, but no
  // title bar and no buttons; a window that cannot be resized
  //   has the frame of the others, as measured; one without border has none at
  //   all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-3, -3, 303, 203}));
  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            (gfx::Rect{-3, -19, 303, 203}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(GrandCanyonWindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: as measured: the frame resizes, the title bar by its
  //   upper three rows, and the corners in both directions, here within 20
  //   pixels; the areas lie in the frame's bounds and in none of the buttons or
  //   the content; there are none for a fixed window.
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
       {Corner{.where = {-2, -18}, .region = Region::left_top_corner},
        Corner{.where = {12, -18}, .region = Region::left_top_corner},
        Corner{.where = {-2, -5}, .region = Region::left_top_corner},
        Corner{.where = {150, -17}, .region = Region::top_border},
        Corner{.where = {295, -19}, .region = Region::right_top_corner},
        Corner{.where = {302, -5}, .region = Region::right_top_corner},
        Corner{.where = {-1, 100}, .region = Region::left_border},
        Corner{.where = {301, 100}, .region = Region::right_border},
        Corner{.where = {150, 202}, .region = Region::bottom_border},
        Corner{.where = {10, 202}, .region = Region::left_bottom_corner},
        Corner{.where = {-2, 190}, .region = Region::left_bottom_corner},
        Corner{.where = {290, 202}, .region = Region::right_bottom_corner},
        Corner{.where = {302, 190}, .region = Region::right_bottom_corner}}) {
    EXPECT_EQ(region_at(corner.where), corner.region)
        << corner.where.x << ", " << corner.where.y;
  }
  EXPECT_EQ(region_at({150, -15}), Region::none);
  EXPECT_EQ(frame->region_at({150, -15}), Region::title_bar);
  EXPECT_TRUE(frame->resize_rect().contains({302, 202}));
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
const std::vector<Place> frame_places{{.x = 150, .y = -19, .color = 0xAD9B8A},
                                      {.x = -3, .y = -19, .color = 0xAD9B8A},
                                      {.x = 302, .y = -19, .color = 0xAD9B8A},
                                      {.x = -3, .y = -10, .color = 0xAD9B8A},
                                      {.x = 302, .y = -10, .color = 0xAD9B8A},
                                      {.x = 30, .y = -18, .color = 0xF4EDE7},
                                      {.x = 30, .y = -15, .color = 0xE8DBCE},
                                      {.x = 30, .y = -12, .color = 0x98897A},
                                      {.x = 30, .y = -11, .color = 0xA08F81},
                                      {.x = 30, .y = -10, .color = 0xA79686},
                                      {.x = 30, .y = -6, .color = 0xC4B09D},
                                      {.x = 30, .y = -2, .color = 0xDAC5B2},
                                      {.x = 30, .y = -1, .color = 0xAD9B8A},
                                      {.x = -2, .y = -10, .color = 0xA69585},
                                      {.x = -1, .y = 3, .color = 0xEEEEE0},
                                      {.x = -1, .y = 5, .color = 0xEEEEE0},
                                      {.x = -2, .y = 3, .color = 0xEEEEE0},
                                      {.x = 300, .y = 3, .color = 0xEEEEE0},
                                      {.x = 301, .y = 5, .color = 0xEEEEE0},
                                      {.x = -3, .y = 20, .color = 0xAD9B8A}};
// Light and dark places of two of the streaks across the title bar
const std::vector<Place> streak_places{{.x = 167, .y = -10, .color = 0xB1A294},
                                       {.x = 171, .y = -10, .color = 0xA89787},
                                       {.x = 175, .y = -10, .color = 0xB3A597},
                                       {.x = 179, .y = -10, .color = 0xB1A294},
                                       {.x = 183, .y = -10, .color = 0xA89787},
                                       {.x = 187, .y = -10, .color = 0xB3A597},
                                       {.x = 168, .y = -17, .color = 0xF2EAE3},
                                       {.x = 172, .y = -17, .color = 0xF0E8E0},
                                       {.x = 176, .y = -17, .color = 0xF2EBE4},
                                       {.x = 184, .y = -17, .color = 0xF0E8E0},
                                       {.x = 170, .y = -3, .color = 0xDBC7B4},
                                       {.x = 174, .y = -3, .color = 0xDFCDBC},
                                       {.x = 182, .y = -3, .color = 0xDCC8B4},
                                       {.x = 186, .y = -3, .color = 0xDFCDBC}};
// The button that closes, outside its sign
const std::vector<Place> glass_places{{.x = 292, .y = -17, .color = 0x928C88},
                                      {.x = 289, .y = -14, .color = 0xC7B9AC},
                                      {.x = 292, .y = -14, .color = 0xCDBFB2},
                                      {.x = 293, .y = -5, .color = 0xD6C5B6},
                                      {.x = 288, .y = -8, .color = 0xBBAB9A},
                                      {.x = 298, .y = -8, .color = 0xB4A291},
                                      {.x = 293, .y = -4, .color = 0xE0D2C4},
                                      {.x = 296, .y = -3, .color = 0xD9C4B1}};
const std::vector<Place> pressed_places{{.x = 292, .y = -17, .color = 0x8B8785},
                                        {.x = 289, .y = -14, .color = 0xA59C94},
                                        {.x = 292, .y = -14, .color = 0xA89F96},
                                        {.x = 293, .y = -5, .color = 0x9A8A7C},
                                        {.x = 288, .y = -8, .color = 0x918374},
                                        {.x = 297, .y = -8, .color = 0x918374},
                                        {.x = 293, .y = -4, .color = 0x685E54}};
const std::vector<Place> dark_places{{.x = -3, .y = 20, .color = 0x594F46},
                                     {.x = -1, .y = 3, .color = 0x3A3934}};

test::Image drawn(
    look::WindowDecorator& frame,
    const look::Palette& palette = grandcanyonlook::grand_canyon_palette(false),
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

// The sign of a button: its nearly black pixels as '#' in its round glass.
std::string sign(const test::Image& image, const look::WindowDecorator& frame,
                 Region button) {
  constexpr std::int32_t width = 14;
  constexpr std::int32_t height = 15;
  constexpr int darkest = 0x38;
  const gfx::Rect area = frame.button_rect(button);
  const auto left = static_cast<std::int32_t>(area.x1) - width;
  const auto top = static_cast<std::int32_t>(area.y0) - 1;
  std::string rows;
  for (std::int32_t y = 0; y < height; y++) {
    for (std::int32_t x = 0; x < width; x++) {
      rows += pixel_at(image, frame, left + x, top + y).b < darkest ? '#' : '.';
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
void expect_places(const std::vector<Place>& places, bool focus, bool dark,
                   int tolerance = 2, Region pressed = Region::none) {
  const auto frame = make_frame(WindowLook::titled, {}, {300, 150});
  frame->set_title("");
  frame->set_focus(focus);
  if (pressed != Region::none) {
    frame->set_pressed(pressed, true);
  }
  const test::Image image =
      drawn(*frame, grandcanyonlook::grand_canyon_palette(dark));
  for (const Place& place : places) {
    const test::Rgba8 there = pixel_at(image, *frame, place.x, place.y);
    EXPECT_TRUE(is_near(there, place.color, tolerance))
        << focus << dark << ", " << place.x << ", " << place.y << ": "
        << static_cast<int>(there.r) << ' ' << static_cast<int>(there.g) << ' '
        << static_cast<int>(there.b);
  }
  for (const auto& [x, y] : {std::pair{0, 0}, std::pair{299, 0},
                             std::pair{0, 149}, std::pair{299, 149}}) {
    EXPECT_TRUE(is_near(pixel_at(image, *frame, x, y), outside));
  }
}

TEST(GrandCanyonWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window of 300 x 150 with and without the
  //   focus and in dark colors, rendered, at places of its line, its title bar
  //   and its sides.
  // Success criteria: the measured colors, alike without the focus: a line, a
  //   title bar whose upper part is light and whose lower one begins dark, and
  //   the color of windows at the sides; the content is left
  //   untouched.
  // Why it matters: drawing into the content would cover the application.
  constexpr int tolerance = 3;
  expect_places(frame_places, true, false, tolerance);
  expect_places(frame_places, false, false, tolerance);
  expect_places(dark_places, true, true);
}

TEST(GrandCanyonWindowTest, HasStreaksOfLight) {
  // What is tested: the middle of the title bar at three heights against pixels
  //   of the original, and the same in the first pixels of the bar.
  // Success criteria: slanted streaks every 12 pixels as measured, near the
  //   left end none.
  // Why it matters: they are what one knows this theme by.
  constexpr int tolerance = 8;
  expect_places(streak_places, true, false, tolerance);
  const auto frame = make_frame(WindowLook::titled, {}, {300, 150});
  frame->set_title("");
  const test::Image image = drawn(*frame);
  const auto middle = [&](std::int32_t x) {
    return int{pixel_at(image, *frame, x, -10).r};
  };
  EXPECT_GT(middle(175), middle(183) + 8);
  EXPECT_LT(std::abs(middle(7) - middle(3)), 2);
}

TEST(GrandCanyonWindowTest, KeepsItsStreaksInAnyWidth) {
  // What is tested: how many operations the title bars of windows 300, 3000 and
  //   1e9 wide take.
  // Success criteria: more for a wider one, but no more than some thousand.
  // Why it matters: a width that an application made up must not keep the
  //   window from being drawn.
  const auto operations = [](float width) {
    const auto frame = make_frame(WindowLook::titled, {}, {width, 20});
    gfx::Canvas canvas(frame->bounds());
    const gfx::extension::Caps caps;
    const look::Palette palette = grandcanyonlook::grand_canyon_palette(false);
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text::TextSystem::get_default(),
                              .scale = 1};
    frame->draw(context);
    int count = 0;
    const gfx::DisplayListRef list = canvas.finish();
    for ([[maybe_unused]] const gfx::Op operation : list->ops()) {
      count++;
    }
    return count;
  };
  EXPECT_LT(operations(300), operations(3000));
  EXPECT_LT(operations(1e9F), 3000);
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

TEST(GrandCanyonWindowTest, WritesTheTitleOnItsBar) {
  // What is tested: the place and the color of the title, short, empty and too
  //   long for its bar, with and without the focus, in light and in dark
  //   colors, with a font of known width.
  // Success criteria: once, at the left; black with the focus, the measured
  //   dark brown without it, light in dark colors; a long one is cut before the
  //   buttons.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  for (const bool dark : {false, true}) {
    const look::Palette palette = grandcanyonlook::grand_canyon_palette(dark);
    for (const bool focus : {true, false}) {
      for (const std::string& title : {std::string("Grand Canyon"),
                                       std::string(200, 'x'), std::string()}) {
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
        EXPECT_EQ(shown.origin.x, 4);
        EXPECT_LE(shown.origin.x + (7 * static_cast<float>(shown.glyph_count)),
                  246);
        EXPECT_LT(shown.origin.y, -2);
        EXPECT_GT(shown.origin.y, -18 + 9);
        const float light = focus ? 0.0F : 97.0F / 255;
        const float dimmed = focus ? 230.0F / 255 : 176.0F / 255;
        EXPECT_NEAR(shown.color.g, dark ? dimmed : light, 0.01F);
      }
    }
  }
}

TEST(GrandCanyonWindowTest, ButtonsHaveSigns) {
  // What is tested: the signs of the three buttons with and without the focus,
  //   and under the mouse.
  // Success criteria: the measured signs, a dot, a ring and a cross; neither
  // the
  //   focus nor the mouse changes anything, as in the original.
  // Why it matters: the sign is what tells the buttons apart.
  struct Button {
    Region region = Region::none;
    std::string sign;
  };
  const std::string empty(14, '.');
  const auto rows = [&empty](int above, const std::string& sign, int below) {
    std::string all;
    for (int i = 0; i < above; i++) {
      all += empty + "\n";
    }
    all += sign;
    for (int i = 0; i < below; i++) {
      all += empty + "\n";
    }
    return all;
  };
  // the edges of the signs are soft: a few pixels may be on the other side
  constexpr std::ptrdiff_t most = 5;
  for (const Button& button : {Button{.region = Region::close_button,
                                      .sign = rows(5,
                                                   "....##..##....\n"
                                                   ".....#..#.....\n"
                                                   ".....####.....\n"
                                                   ".....####.....\n"
                                                   ".....#..#.....\n"
                                                   "....#....#....\n",
                                                   4)},
                               Button{.region = Region::minimize_button,
                                      .sign = rows(7,
                                                   "......##......\n"
                                                   "......##......\n",
                                                   6)},
                               Button{.region = Region::zoom_button,
                                      .sign = rows(3,
                                                   ".....####.....\n"
                                                   "...##....##...\n"
                                                   "..##......##..\n"
                                                   "..##......##..\n"
                                                   "..#........#..\n"
                                                   "..#........#..\n"
                                                   "..#........#..\n"
                                                   "...#......#...\n"
                                                   "....#....#....\n"
                                                   "......##......\n",
                                                   2)}}) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    const std::string there = sign(drawn(*frame), *frame, button.region);
    ASSERT_EQ(there.size(), button.sign.size());
    std::ptrdiff_t differing = 0;
    for (std::size_t i = 0; i < there.size(); i++) {
      differing += there.at(i) == button.sign.at(i) ? 0 : 1;
    }
    EXPECT_LE(differing, most) << there;
    frame->set_hover(button.region);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region), there);
    frame->set_focus(false);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region), there);
  }
}

TEST(GrandCanyonWindowTest, ButtonsAreRoundGlass) {
  // What is tested: the button that closes against pixels of the original, at
  //   rest and pressed, outside its sign.
  // Success criteria: near the measured colors: a dark upper rim and a light
  //   lower half, through which the title bar is seen; pressed, all of it is
  //   darker.
  // Why it matters: only the glass tells that it is a button, and only its
  //   shade that it is pressed.
  constexpr int tolerance = 20;
  expect_places(glass_places, true, false, tolerance);
  expect_places(pressed_places, true, false, tolerance + 4,
                Region::close_button);
}

}  // namespace
