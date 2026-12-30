// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libaginggorillalook/aginggorilla_look.hpp>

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
      aginggorillalook::create_aginggorilla_look()->create_window_decorator(
          text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size(size);
  frame->set_focus(true);
  frame->set_title("AgingGorilla");
  return frame;
}

TEST(AgingGorillaWindowTest, HasItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: the frame is 6 wide and 26 high above; the
  //   buttons that minimize, maximize and close follow each other up to two
  //   pixels before the right end of the content, 17 pixels each.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-6, -26, 306, 206}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -23, 300, 0}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{247, -18, 264, 0}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{264, -18, 281, 0}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{281, -18, 298, 0}));
  EXPECT_EQ(frame->region_at({255, -9}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({272, -9}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({291, -9}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -9}), Region::title_bar);
  EXPECT_EQ(frame->region_at({100, 10}), Region::none);
}

TEST(AgingGorillaWindowTest, LeavesOutAMissingButton) {
  // What is tested: a window that cannot be closed, one that cannot be
  //   minimized, and one that cannot be resized.
  // Success criteria: it has no such button, one that cannot be resized none
  //   that maximizes; the others move to the right.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{281, -18, 298, 0}));
  EXPECT_EQ(open->region_at({255, -9}), Region::title_bar);
  const auto shown =
      make_frame(WindowLook::titled, WindowFlag::not_minimizable);
  EXPECT_TRUE(shown->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(shown->region_at({255, -9}), Region::title_bar);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button),
            (gfx::Rect{264, -18, 281, 0}));
}

TEST(AgingGorillaWindowTest, FramesWindowsByTheirLook) {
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
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-6, -6, 306, 206}));
  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            (gfx::Rect{-6, -26, 306, 206}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(AgingGorillaWindowTest, ResizesByItsFrame) {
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
       {Corner{.where = {-3, -25}, .region = Region::left_top_corner},
        Corner{.where = {12, -25}, .region = Region::left_top_corner},
        Corner{.where = {-3, -10}, .region = Region::left_top_corner},
        Corner{.where = {150, -24}, .region = Region::top_border},
        Corner{.where = {295, -25}, .region = Region::right_top_corner},
        Corner{.where = {303, -9}, .region = Region::right_top_corner},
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
  EXPECT_EQ(region_at({150, -22}), Region::none);
  EXPECT_EQ(frame->region_at({150, -22}), Region::title_bar);
  EXPECT_TRUE(frame->resize_rect().contains({302, 202}));
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
  EXPECT_EQ(fixed->region_at({-3, 100}), Region::none);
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
const std::vector<Place> active_places{{.x = 150, .y = -26, .color = 0x000000},
                                       {.x = 150, .y = -24, .color = 0x000000},
                                       {.x = -6, .y = 60, .color = 0x000000},
                                       {.x = -4, .y = 60, .color = 0x000000},
                                       {.x = 302, .y = 60, .color = 0x000000},
                                       {.x = 305, .y = 60, .color = 0x000000},
                                       {.x = 150, .y = 153, .color = 0x000000},
                                       {.x = 150, .y = 155, .color = 0x000000},
                                       {.x = -6, .y = -26, .color = 0xDCDAD5},
                                       {.x = -5, .y = -25, .color = 0xDCDAD5},
                                       {.x = -4, .y = -24, .color = 0x000000},
                                       {.x = 305, .y = -26, .color = 0xDCDAD5},
                                       {.x = 304, .y = -25, .color = 0x000000},
                                       {.x = -6, .y = 155, .color = 0xDCDAD5},
                                       {.x = 305, .y = 155, .color = 0xDCDAD5},
                                       {.x = 150, .y = -23, .color = 0xA9A9A9},
                                       {.x = -3, .y = 60, .color = 0xA9A9A9},
                                       {.x = -3, .y = 152, .color = 0xA9A9A9},
                                       {.x = 301, .y = -23, .color = 0xA9A9A9},
                                       {.x = 150, .y = -22, .color = 0xD3D3D3},
                                       {.x = 150, .y = -21, .color = 0xD3D3D3},
                                       {.x = -2, .y = 60, .color = 0xD3D3D3},
                                       {.x = -1, .y = 60, .color = 0xD3D3D3},
                                       {.x = 300, .y = 60, .color = 0xD3D3D3},
                                       {.x = 301, .y = 60, .color = 0xD3D3D3},
                                       {.x = 150, .y = 151, .color = 0xD3D3D3},
                                       {.x = 150, .y = 152, .color = 0xD3D3D3},
                                       {.x = 150, .y = 150, .color = 0xFFFFFF},
                                       {.x = 0, .y = 150, .color = 0xFFFFFF},
                                       {.x = 299, .y = 150, .color = 0xFFFFFF},
                                       {.x = 150, .y = -20, .color = 0x000000},
                                       {.x = 150, .y = -19, .color = 0x000000},
                                       {.x = 0, .y = -10, .color = 0x000000},
                                       {.x = 1, .y = -10, .color = 0x000000},
                                       {.x = 298, .y = -10, .color = 0x000000},
                                       {.x = 299, .y = -10, .color = 0x000000},
                                       {.x = 150, .y = -6, .color = 0x000000},
                                       {.x = 150, .y = -5, .color = 0x000000},
                                       {.x = 150, .y = -18, .color = 0x494D59},
                                       {.x = 150, .y = -17, .color = 0x515961},
                                       {.x = 150, .y = -16, .color = 0x494D59},
                                       {.x = 150, .y = -7, .color = 0x515961},
                                       {.x = 2, .y = -18, .color = 0x494D59},
                                       {.x = 297, .y = -18, .color = 0x494D59},
                                       {.x = 150, .y = -4, .color = 0xDCDAD5},
                                       {.x = 150, .y = -1, .color = 0xDCDAD5}};
const std::vector<Place> inactive_places{
    {.x = 150, .y = -26, .color = 0xDCDAD5},
    {.x = -6, .y = 60, .color = 0xDCDAD5},
    {.x = 305, .y = 60, .color = 0xDCDAD5},
    {.x = 150, .y = 155, .color = 0xDCDAD5},
    {.x = 150, .y = -25, .color = 0x000000},
    {.x = -5, .y = 60, .color = 0x000000},
    {.x = 304, .y = 60, .color = 0x000000},
    {.x = 150, .y = 154, .color = 0x000000},
    {.x = -4, .y = -24, .color = 0xDCDAD5},
    {.x = 304, .y = -25, .color = 0xDCDAD5},
    {.x = -3, .y = 60, .color = 0xA9A9A9},
    {.x = -2, .y = 60, .color = 0xD3D3D3},
    {.x = 150, .y = -18, .color = 0x494D59},
    {.x = 150, .y = -7, .color = 0x515961}};
const std::vector<Place> dark_places{{.x = 150, .y = -26, .color = 0x000000},
                                     {.x = -6, .y = -26, .color = 0x3C3C3C},
                                     {.x = 150, .y = -23, .color = 0xA9A9A9},
                                     {.x = -2, .y = 60, .color = 0xD3D3D3},
                                     {.x = 150, .y = 150, .color = 0xFFFFFF},
                                     {.x = 150, .y = -18, .color = 0x494D59},
                                     {.x = 150, .y = -2, .color = 0x3C3C3C}};

test::Image drawn(
    look::WindowDecorator& frame,
    const look::Palette& palette =
        aginggorillalook::aginggorilla_palette(false),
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

// The sign of a button: its pixels that are more white than gold, as '#', from
// the fifth column and the sixth row of the round part on.
std::string sign(const test::Image& image, const look::WindowDecorator& frame,
                 Region button, int least_blue) {
  constexpr std::int32_t width = 7;
  constexpr std::int32_t height = 9;
  const gfx::Rect area = frame.button_rect(button);
  const auto left = static_cast<std::int32_t>(area.x0) + 5;
  const auto top = static_cast<std::int32_t>(area.y0) + 6;
  std::string rows;
  for (std::int32_t y = 0; y < height; y++) {
    for (std::int32_t x = 0; x < width; x++) {
      const int blue = pixel_at(image, frame, left + x, top + y).b;
      rows += blue > least_blue ? '#' : '.';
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

// Expects the pixels of \a places in the frame of a window without a title, and
// that its content is left as it was.
void expect_places(const std::vector<Place>& places, bool focus, bool dark) {
  const auto frame = make_frame(WindowLook::titled, {}, {300, 150});
  frame->set_title("");
  frame->set_focus(focus);
  const test::Image image =
      drawn(*frame, aginggorillalook::aginggorilla_palette(dark));
  for (const Place& place : places) {
    const test::Rgba8 there = pixel_at(image, *frame, place.x, place.y);
    EXPECT_TRUE(is_near(there, place.color))
        << focus << dark << ", " << place.x << ", " << place.y << ": "
        << static_cast<int>(there.r) << ' ' << static_cast<int>(there.g) << ' '
        << static_cast<int>(there.b);
  }
  for (const auto& [x, y] : {std::pair{0, 0}, std::pair{299, 0},
                             std::pair{0, 149}, std::pair{299, 149}}) {
    EXPECT_TRUE(is_near(pixel_at(image, *frame, x, y), outside));
  }
}

TEST(AgingGorillaWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window of 300 x 150 with and without the
  //   focus and in dark colors, rendered, at places of its lines, its title bar
  //   and its edges.
  // Success criteria: the measured colors: a black line of three pixels, whose
  // outer
  //   one has the color of windows without the focus, a gray and a light one,
  //   and a black bar with slate stripes behind the title; dark windows have
  //   the same; the content is left untouched.
  // Why it matters: the frame tells the active window, and drawing into the
  //   content would cover the application.
  expect_places(active_places, true, false);
  expect_places(inactive_places, false, false);
  expect_places(dark_places, true, true);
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

TEST(AgingGorillaWindowTest, WritesTheTitleOnItsBar) {
  // What is tested: the place and the color of the title, short, empty and too
  //   long for its bar, with and without the focus, in light and in dark
  //   colors, with a font of known width.
  // Success criteria: once, at the left; white with the focus, the measured
  //   gray without it; a long one is cut before the buttons.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  for (const bool dark : {false, true}) {
    const look::Palette palette = aginggorillalook::aginggorilla_palette(dark);
    for (const bool focus : {true, false}) {
      for (const std::string& title :
           {std::string("Gorilla"), std::string(200, 'x'), std::string()}) {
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
        EXPECT_EQ(shown.origin.x, 6);
        EXPECT_LE(shown.origin.x + (7 * static_cast<float>(shown.glyph_count)),
                  247);
        EXPECT_LT(shown.origin.y, -6);
        EXPECT_GT(shown.origin.y, -18 + 9);
        EXPECT_NEAR(shown.color.g, focus ? 1.0F : 190.0F / 255, 0.01F);
      }
    }
  }
}

struct Button {
  Region region = Region::none;
  std::string sign;
};

const std::vector<Button> buttons{{.region = Region::close_button,
                                   .sign = ".#...#.\n"
                                           ".######\n"
                                           ".#####.\n"
                                           "..###..\n"
                                           ".#####.\n"
                                           ".######\n"
                                           ".#...#.\n"
                                           ".......\n"
                                           ".......\n"},
                                  {.region = Region::minimize_button,
                                   .sign = ".##....\n"
                                           ".###...\n"
                                           ".###...\n"
                                           ".#####.\n"
                                           "..####.\n"
                                           "...####\n"
                                           "...####\n"
                                           "...####\n"
                                           ".......\n"},
                                  {.region = Region::zoom_button,
                                   .sign = ".#####.\n"
                                           ".#####.\n"
                                           ".######\n"
                                           ".#...##\n"
                                           ".#...##\n"
                                           ".#...##\n"
                                           ".######\n"
                                           ".......\n"
                                           ".......\n"}};

TEST(AgingGorillaWindowTest, ButtonsHaveSigns) {
  // What is tested: the signs of the three buttons with and without the focus,
  //   and under the mouse.
  // Success criteria: the measured signs, white with the focus and paler
  //   without it; the mouse changes nothing, as in the original.
  // Why it matters: the sign is what tells the buttons apart.
  constexpr int white_part = 0x90;
  constexpr int pale_part = 0x50;
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, white_part),
              button.sign);
    frame->set_hover(button.region);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, white_part),
              button.sign);
    frame->set_focus(false);
    const test::Image behind = drawn(*frame);
    EXPECT_EQ(sign(behind, *frame, button.region, 0xA0).find('#'),
              std::string::npos);
    EXPECT_EQ(sign(behind, *frame, button.region, pale_part), button.sign);
  }
}

// The original's button that closes, outside its sign, counted from the content
// of a window of 300 x 150
const std::vector<Place> ball_places{{.x = 289, .y = -17, .color = 0x010102},
                                     {.x = 289, .y = -1, .color = 0x000000},
                                     {.x = 282, .y = -9, .color = 0x0B0802},
                                     {.x = 296, .y = -9, .color = 0x0F0B00},
                                     {.x = 287, .y = -14, .color = 0xFEB720},
                                     {.x = 289, .y = -14, .color = 0xF7B018},
                                     {.x = 291, .y = -14, .color = 0xE19E0D},
                                     {.x = 284, .y = -10, .color = 0xF2AA0F},
                                     {.x = 284, .y = -7, .color = 0xD6970B},
                                     {.x = 294, .y = -10, .color = 0xB88305},
                                     {.x = 294, .y = -7, .color = 0xA77604},
                                     {.x = 287, .y = -4, .color = 0xB58006},
                                     {.x = 287, .y = -3, .color = 0xA17306},
                                     {.x = 291, .y = -3, .color = 0x926803},
                                     {.x = 289, .y = -3, .color = 0xA87704},
                                     {.x = 293, .y = -13, .color = 0xC38A09},
                                     {.x = 285, .y = -13, .color = 0xF5B225}};

TEST(AgingGorillaWindowTest, ButtonsAreGoldenBalls) {
  // What is tested: the round part of the three buttons against pixels of the
  //   original, and of a button that is pressed.
  // Success criteria: near the measured colors, which are those of an image: a
  //   gold that gets darker to the lower right in a black line; pressed it is
  //   the other way round, which is chosen here.
  // Why it matters: these buttons are what one knows this theme by.
  constexpr int tolerance = 28;
  const auto frame = make_frame(WindowLook::titled, {}, {300, 150});
  const test::Image image = drawn(*frame);
  for (const std::int32_t step : {0, -17, -34}) {
    for (const Place& place : ball_places) {
      const test::Rgba8 there =
          pixel_at(image, *frame, place.x + step, place.y);
      EXPECT_TRUE(is_near(there, place.color, tolerance))
          << step << ": " << place.x << ", " << place.y << ": "
          << static_cast<int>(there.r) << ' ' << static_cast<int>(there.g)
          << ' ' << static_cast<int>(there.b);
    }
  }
  constexpr std::int32_t upper = -14;
  constexpr std::int32_t lower = -4;
  frame->set_pressed(Region::close_button, true);
  const test::Image pressed = drawn(*frame);
  EXPECT_GT(pixel_at(image, *frame, 287, upper).r,
            pixel_at(image, *frame, 291, lower).r + 40);
  EXPECT_LT(pixel_at(pressed, *frame, 287, upper).r,
            pixel_at(pressed, *frame, 291, lower).r - 40);
}

}  // namespace
