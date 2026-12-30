// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgliderlook/glider_look.hpp>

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

#include <algorithm>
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
  auto frame = gliderlook::create_glider_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size(size);
  frame->set_focus(true);
  frame->set_title("Glider");
  return frame;
}

TEST(GliderWindowTest, HasItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: the frame is 5 wide and 21 high above; the
  //   buttons that minimize, maximize and close are squares of 15, one every 17
  //   pixels, up to the end of the content.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-5, -21, 305, 205}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -18, 300, 0}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{251, -18, 266, -3}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{268, -18, 283, -3}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{285, -18, 300, -3}));
  EXPECT_EQ(frame->region_at({255, -9}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({272, -9}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({291, -9}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -9}), Region::title_bar);
  EXPECT_EQ(frame->region_at({100, 10}), Region::none);
}

TEST(GliderWindowTest, LeavesOutAMissingButton) {
  // What is tested: a window that cannot be closed, one that cannot be
  //   minimized, and one that cannot be resized.
  // Success criteria: it has no such button, one that cannot be resized none
  //   that maximizes; the others move to the right.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{285, -18, 300, -3}));
  EXPECT_EQ(open->region_at({255, -9}), Region::title_bar);
  const auto shown =
      make_frame(WindowLook::titled, WindowFlag::not_minimizable);
  EXPECT_TRUE(shown->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(shown->region_at({255, -9}), Region::title_bar);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button),
            (gfx::Rect{268, -18, 283, -3}));
}

TEST(GliderWindowTest, FramesWindowsByTheirLook) {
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
            (gfx::Rect{-5, -21, 305, 205}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(GliderWindowTest, ResizesByItsFrame) {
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
       {Corner{.where = {-4, -20}, .region = Region::left_top_corner},
        Corner{.where = {12, -20}, .region = Region::left_top_corner},
        Corner{.where = {-2, -5}, .region = Region::left_top_corner},
        Corner{.where = {150, -19}, .region = Region::top_border},
        Corner{.where = {295, -21}, .region = Region::right_top_corner},
        Corner{.where = {304, -5}, .region = Region::right_top_corner},
        Corner{.where = {-1, 100}, .region = Region::left_border},
        Corner{.where = {304, 100}, .region = Region::right_border},
        Corner{.where = {150, 204}, .region = Region::bottom_border},
        Corner{.where = {10, 204}, .region = Region::left_bottom_corner},
        Corner{.where = {-2, 190}, .region = Region::left_bottom_corner},
        Corner{.where = {290, 204}, .region = Region::right_bottom_corner},
        Corner{.where = {304, 190}, .region = Region::right_bottom_corner}}) {
    EXPECT_EQ(region_at(corner.where), corner.region)
        << corner.where.x << ", " << corner.where.y;
  }
  EXPECT_EQ(region_at({150, -17}), Region::none);
  EXPECT_EQ(frame->region_at({150, -17}), Region::title_bar);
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
const std::vector<Place> focused_places{
    {.x = 150, .y = -21, .color = 0x000000},
    {.x = -5, .y = -21, .color = 0x000000},
    {.x = 304, .y = -21, .color = 0x000000},
    {.x = -5, .y = 60, .color = 0x000000},
    {.x = 304, .y = 60, .color = 0x000000},
    {.x = 150, .y = 154, .color = 0x000000},
    {.x = 150, .y = -20, .color = 0xD8E3EF},
    {.x = -4, .y = 60, .color = 0xD8E3EF},
    {.x = 303, .y = 60, .color = 0x536578},
    {.x = 150, .y = 153, .color = 0x536578},
    {.x = 30, .y = -19, .color = 0x859FBB},
    {.x = 30, .y = -18, .color = 0x829CB7},
    {.x = 30, .y = -17, .color = 0x8099B4},
    {.x = 30, .y = -16, .color = 0x7D96B1},
    {.x = 30, .y = -15, .color = 0x7B93AE},
    {.x = 30, .y = -14, .color = 0x7991AB},
    {.x = 30, .y = -13, .color = 0x768EA7},
    {.x = 30, .y = -12, .color = 0x748BA4},
    {.x = 30, .y = -11, .color = 0x7188A1},
    {.x = 30, .y = -10, .color = 0x6F869E},
    {.x = 30, .y = -9, .color = 0x6D839B},
    {.x = 30, .y = -8, .color = 0x6A8097},
    {.x = 30, .y = -7, .color = 0x687D94},
    {.x = 30, .y = -6, .color = 0x667B91},
    {.x = 30, .y = -5, .color = 0x63788E},
    {.x = 30, .y = -4, .color = 0x61758B},
    {.x = 30, .y = -3, .color = 0x5E7287},
    {.x = 30, .y = -2, .color = 0x5C7084},
    {.x = 30, .y = -1, .color = 0x000000},
    {.x = -1, .y = 60, .color = 0x000000},
    {.x = 300, .y = 60, .color = 0x000000},
    {.x = 150, .y = 150, .color = 0x000000},
    {.x = -1, .y = -1, .color = 0x3A4149},
    {.x = 300, .y = -1, .color = 0x3A4149},
    {.x = -1, .y = 150, .color = 0x4E5E6F},
    {.x = 300, .y = 150, .color = 0x4E5E6F},
    {.x = -2, .y = -1, .color = 0x5A6D81},
    {.x = -2, .y = 0, .color = 0x536578},
    {.x = -2, .y = 2, .color = 0x586A7D},
    {.x = -2, .y = 10, .color = 0x708091},
    {.x = 301, .y = 20, .color = 0x8D9BAA},
    {.x = -3, .y = 31, .color = 0xB0BCC9},
    {.x = -3, .y = 60, .color = 0xB0BCC9},
    {.x = 302, .y = 120, .color = 0xB0BCC9},
    {.x = 150, .y = 151, .color = 0xB0BCC9},
    {.x = 150, .y = 152, .color = 0xB0BCC9}};
const std::vector<Place> unfocused_places{
    {.x = 150, .y = -21, .color = 0x000000},
    {.x = -5, .y = 60, .color = 0x000000},
    {.x = 304, .y = 60, .color = 0x000000},
    {.x = 150, .y = 154, .color = 0x000000},
    {.x = 150, .y = -20, .color = 0xFFFFFF},
    {.x = -4, .y = 60, .color = 0xFFFFFF},
    {.x = 303, .y = 60, .color = 0xABA698},
    {.x = 150, .y = 153, .color = 0xABA698},
    {.x = 30, .y = -19, .color = 0xEAE8E3},
    {.x = 30, .y = -1, .color = 0xEAE8E3},
    {.x = -1, .y = 60, .color = 0xEAE8E3},
    {.x = 300, .y = 60, .color = 0xEAE8E3},
    {.x = 150, .y = 150, .color = 0xEAE8E3}};
const std::vector<Place> dark_places{{.x = 150, .y = -20, .color = 0xD8E3EF},
                                     {.x = 30, .y = -10, .color = 0x6F869E},
                                     {.x = -2, .y = 60, .color = 0x586675},
                                     {.x = 302, .y = 60, .color = 0x586675},
                                     {.x = 303, .y = 60, .color = 0x536578}};
const std::vector<Place> green_places{{.x = 150, .y = -20, .color = 0x79FA00},
                                      {.x = 30, .y = -19, .color = 0x55B000},
                                      {.x = 30, .y = -10, .color = 0x488C08},
                                      {.x = 30, .y = -2, .color = 0x3C6C0F},
                                      {.x = -3, .y = 60, .color = 0x9CC174},
                                      {.x = 303, .y = 60, .color = 0x375C13}};

test::Image drawn(
    look::WindowDecorator& frame,
    const look::Palette& palette = gliderlook::glider_palette(false),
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

// The pixels of a button by the names of their colors: '#' is the sign, 'l',
// 'd' and 'W' the middle, dark and light line of a surface at rest, 'L' and 'D'
// under the mouse, 'm', 'n' and 'w' of one that is held, '.' any other.
std::string button_picture(const test::Image& image,
                           const look::WindowDecorator& frame, Region button,
                           std::uint32_t sign = 0x3A3A38) {
  const gfx::Rect area = frame.button_rect(button);
  struct Name {
    std::uint32_t color = 0;
    char name = ' ';
  };
  const std::vector<Name> names{
      {.color = sign, .name = '#'},     {.color = 0xD1CFC8, .name = 'l'},
      {.color = 0xA39E90, .name = 'd'}, {.color = 0xFFFFFF, .name = 'W'},
      {.color = 0xD6D2C8, .name = 'L'}, {.color = 0xADA591, .name = 'D'},
      {.color = 0xADA9A0, .name = 'm'}, {.color = 0x7F7A6F, .name = 'n'},
      {.color = 0xDBD8D2, .name = 'w'}};
  std::string rows;
  for (auto y = static_cast<std::int32_t>(area.y0);
       y < static_cast<std::int32_t>(area.y1); y++) {
    for (auto x = static_cast<std::int32_t>(area.x0);
         x < static_cast<std::int32_t>(area.x1); x++) {
      const test::Rgba8 there = pixel_at(image, frame, x, y);
      const auto found = std::ranges::find_if(
          names,
          [&there](const Name& name) { return is_near(there, name.color, 1); });
      rows += found == names.end() ? '.' : found->name;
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

TEST(GliderWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window of 300 x 150 with and without the
  //   focus, in dark colors and with a green accent, rendered, at places of its
  //   lines, its title bar and its sides.
  // Success criteria: the measured colors: with the focus a blue title bar that
  //   gets darker downwards, sides that get lighter, and a black line around
  //   the content; without it the color of windows between two lines; the
  //   content is left untouched.
  // Why it matters: the blue is what tells which window has the focus; drawing
  //   into the content would cover the application.
  expect_places(focused_places, true, gliderlook::glider_palette(false));
  expect_places(unfocused_places, false, gliderlook::glider_palette(false));
  expect_places(dark_places, true, gliderlook::glider_palette(true));
  expect_places(green_places, true,
                gliderlook::glider_palette(
                    false, gfx::Color::from_rgba8(0x4E, 0x9A, 0x06, 255)));
}

TEST(GliderWindowTest, FramesSmallWindows) {
  // What is tested: the frame of a window 300 x 10, lower than the gradient at
  //   its sides, and of one without a title bar, 300 x 150.
  // Success criteria: the colors of the first one's sides are those of a higher
  //   one, its lower edge is as measured; the second one has the color in which
  //   the sides end on all of them, and the black line above its content too.
  // Why it matters: a gradient squeezed into a low window would show as steps
  //   while one resizes it.
  const auto low = make_frame(WindowLook::titled, {}, {300, 10});
  const test::Image image = drawn(*low);
  EXPECT_TRUE(is_near(pixel_at(image, *low, -2, 2), 0x586A7D));
  EXPECT_TRUE(is_near(pixel_at(image, *low, 150, 10), 0x000000));
  EXPECT_TRUE(is_near(pixel_at(image, *low, 150, 13), 0x536578));
  const auto bordered = make_frame(WindowLook::bordered, {}, {300, 150});
  const test::Image edges = drawn(*bordered);
  EXPECT_TRUE(is_near(pixel_at(edges, *bordered, 150, -5), 0x000000));
  EXPECT_TRUE(is_near(pixel_at(edges, *bordered, 150, -4), 0xD8E3EF));
  EXPECT_TRUE(is_near(pixel_at(edges, *bordered, 150, -2), 0xB0BCC9));
  EXPECT_TRUE(is_near(pixel_at(edges, *bordered, 150, -1), 0x000000));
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

TEST(GliderWindowTest, WritesTheTitleOnItsBar) {
  // What is tested: the place and the color of the title, short, empty and too
  //   long for its bar, with and without the focus, in light and in dark
  //   colors, with a font of known width.
  // Success criteria: in the middle between the left end of the content and the
  //   buttons, as measured; with the focus white over three darker copies, as
  //   in the theme, the last of them a pixel to the right and below; without it
  //   gray and once; a long one is cut before the buttons.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  for (const bool dark : {false, true}) {
    const look::Palette palette = gliderlook::glider_palette(dark);
    for (const bool focus : {true, false}) {
      for (const std::string& title :
           {std::string("Glider"), std::string(200, 'x'), std::string()}) {
        SCOPED_TRACE(testing::Message()
                     << dark << ' ' << focus << ' ' << title.size());
        const auto frame = make_frame(WindowLook::titled);
        frame->set_focus(focus);
        frame->set_title(title);
        const std::vector<gfx::GlyphRunRecord> runs =
            runs_of(*frame, palette, text);
        const std::size_t copies = focus ? 4U : 1U;
        ASSERT_EQ(runs.size(), title.empty() ? 0U : copies);
        if (runs.empty()) {
          continue;
        }
        const gfx::GlyphRunRecord& shown = runs.back();
        const float width = 7 * static_cast<float>(shown.glyph_count);
        EXPECT_NEAR(shown.origin.x + (width / 2), 249.0F / 2, 2);
        EXPECT_LE(shown.origin.x + width + 2, 249);
        EXPECT_LT(shown.origin.y, -4);
        EXPECT_GT(shown.origin.y, -19 + 9);
        if (focus) {
          EXPECT_FLOAT_EQ(shown.color.g, 1);
          const gfx::GlyphRunRecord& shadow = runs.at(2);
          EXPECT_EQ(shadow.origin.x, shown.origin.x + 1);
          EXPECT_EQ(shadow.origin.y, shown.origin.y + 1);
          EXPECT_NEAR(shadow.color.g, 0x3A / 255.0F, 0.01F);
        } else {
          EXPECT_NEAR(shown.color.g, (dark ? 0x80 : 0x8B) / 255.0F, 0.01F);
        }
      }
    }
  }
}

TEST(GliderWindowTest, ButtonsHaveSigns) {
  // What is tested: the three buttons of a window with the focus and one
  //   without it, and the one that closes under the mouse and held.
  // Success criteria: the measured pixels: a raised square with a bar, a window
  //   or a cross, paler without the focus; lighter lines under the mouse;
  //   sunken while held.
  // Why it matters: the sign is what tells the buttons apart, and only the
  //   lines show that a button is held.
  const auto frame = make_frame(WindowLook::titled);
  const auto shows = [&frame](Region button, std::uint32_t sign = 0x3A3A38) {
    return button_picture(drawn(*frame), *frame, button, sign);
  };
  const std::string top = "lllllllllllllld\nlWWWWWWWWWWWWld\n";
  const std::string bottom = "lllllllllllllld\nddddddddddddddd\n";
  const std::string empty = "lW...........ld\n";
  const std::string full = "lW.#########.ld\n";
  const std::string sides = "lW.#.......#.ld\n";
  const std::string minimize = top + empty + empty + empty + empty + empty +
                               empty + empty + full + full + full + empty +
                               bottom;
  const std::string zoom = top + empty + full + full + sides + sides + sides +
                           sides + sides + sides + full + empty + bottom;
  const std::string cross =
      "..##.....##..\n..###...###..\n...###.###...\n....#####....\n"
      ".....###.....\n....#####....\n...###.###...\n..###...###..\n"
      "..##.....##..\n";
  EXPECT_EQ(shows(Region::minimize_button), minimize);
  EXPECT_EQ(shows(Region::zoom_button), zoom);
  const std::string close = shows(Region::close_button);
  std::string signs;
  for (std::size_t row = 3; row < 12; row++) {
    signs += close.substr((row * 16) + 1, 12) + ".\n";
  }
  std::ranges::replace(signs, 'W', '.');
  EXPECT_EQ(signs, cross);

  frame->set_focus(false);
  EXPECT_EQ(shows(Region::minimize_button, 0x989794), minimize);
  EXPECT_EQ(shows(Region::zoom_button, 0x8A877E), zoom);
  frame->set_focus(true);
  frame->set_hover(Region::close_button);
  EXPECT_EQ(shows(Region::close_button).substr(0, 32),
            "LLLLLLLLLLLLLLD\nLWWWWWWWWWWWWLD\n");
  EXPECT_EQ(shows(Region::minimize_button), minimize);
  frame->set_pressed(Region::close_button, true);
  EXPECT_EQ(shows(Region::close_button).substr(0, 48),
            "mmmmmmmmmmmmmmw\nmnnnnnnnnnnnnmw\nmn...........mw\n");
}

}  // namespace
