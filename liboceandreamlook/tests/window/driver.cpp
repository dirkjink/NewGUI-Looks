// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboceandreamlook/ocean_dream_look.hpp>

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
      oceandreamlook::create_ocean_dream_look()->create_window_decorator(
          text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size(size);
  frame->set_focus(true);
  frame->set_title("Ocean Dream");
  return frame;
}

TEST(OceanDreamWindowTest, HasItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: the frame is 5 wide and 21 high above; the
  //   buttons that minimize, maximize and close follow each other, 15 pixels
  //   each, up to the end of the content.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-5, -21, 305, 205}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -18, 300, 0}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{255, -18, 270, -3}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{270, -18, 285, -3}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{285, -18, 300, -3}));
  EXPECT_EQ(frame->region_at({260, -9}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({272, -9}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({291, -9}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -9}), Region::title_bar);
  EXPECT_EQ(frame->region_at({100, 10}), Region::none);
}

TEST(OceanDreamWindowTest, LeavesOutAMissingButton) {
  // What is tested: a window that cannot be closed, one that cannot be
  //   minimized, and one that cannot be resized.
  // Success criteria: it has no such button, one that cannot be resized none
  //   that maximizes; the others move to the right.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{285, -18, 300, -3}));
  EXPECT_EQ(open->region_at({260, -9}), Region::title_bar);
  const auto shown =
      make_frame(WindowLook::titled, WindowFlag::not_minimizable);
  EXPECT_TRUE(shown->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(shown->region_at({260, -9}), Region::title_bar);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button),
            (gfx::Rect{270, -18, 285, -3}));
}

TEST(OceanDreamWindowTest, FramesWindowsByTheirLook) {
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
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-5, -5, 305, 205}));
  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            (gfx::Rect{-5, -21, 305, 205}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(OceanDreamWindowTest, ResizesByItsFrame) {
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
       {Corner{.where = {-2, -20}, .region = Region::left_top_corner},
        Corner{.where = {12, -20}, .region = Region::left_top_corner},
        Corner{.where = {-2, -7}, .region = Region::left_top_corner},
        Corner{.where = {150, -19}, .region = Region::top_border},
        Corner{.where = {295, -21}, .region = Region::right_top_corner},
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
  EXPECT_EQ(region_at({150, -17}), Region::none);
  EXPECT_EQ(frame->region_at({150, -17}), Region::title_bar);
  EXPECT_TRUE(frame->resize_rect().contains({302, 202}));
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
  EXPECT_EQ(fixed->region_at({-2, 100}), Region::none);
}

// What the frame must leave as it was
constexpr std::uint32_t outside = 0x404040;

// A pixel of the original's frame, counted from the content.
struct Place {
  std::int32_t x = 0;
  std::int32_t y = 0;
  std::uint32_t color = 0;
};

// The frame of a window of 300 x 150 without the focus, all as measured
const std::vector<Place> blue_places{{.x = 150, .y = -21, .color = 0x303234},
                                     {.x = 150, .y = -20, .color = 0x76AAC7},
                                     {.x = 150, .y = -19, .color = 0x257EB2},
                                     {.x = 150, .y = -10, .color = 0x247EB2},
                                     {.x = 150, .y = -3, .color = 0x2380B2},
                                     {.x = 150, .y = -2, .color = 0x0C5B85},
                                     {.x = 150, .y = -1, .color = 0x2A2F31},
                                     {.x = -5, .y = 20, .color = 0x2D2D2D},
                                     {.x = -4, .y = 20, .color = 0x7AADC9},
                                     {.x = -3, .y = 20, .color = 0x257EB2},
                                     {.x = -2, .y = 20, .color = 0x0A567F},
                                     {.x = -1, .y = 20, .color = 0x2D2D2D},
                                     {.x = 300, .y = 20, .color = 0x2D2D2D},
                                     {.x = 301, .y = 20, .color = 0x7AADC9},
                                     {.x = 302, .y = 20, .color = 0x257EB2},
                                     {.x = 303, .y = 20, .color = 0x0A567F},
                                     {.x = 304, .y = 20, .color = 0x2D2D2D},
                                     {.x = 150, .y = 150, .color = 0x2D2D2D},
                                     {.x = 150, .y = 151, .color = 0x7AADC9},
                                     {.x = 150, .y = 152, .color = 0x257EB2},
                                     {.x = 150, .y = 153, .color = 0x0A567F},
                                     {.x = 150, .y = 154, .color = 0x2D2D2D},
                                     {.x = -5, .y = -21, .color = 0x2D2D2D},
                                     {.x = 304, .y = 154, .color = 0x2D2D2D}};
// The left side and the first pixels of the title bar with the focus
const std::vector<Place> sand_places{{.x = -4, .y = 20, .color = 0xEFECE1},
                                     {.x = -3, .y = 20, .color = 0xFBF1CA},
                                     {.x = -2, .y = 20, .color = 0xE0D0A1},
                                     {.x = -1, .y = 20, .color = 0x2D2D2D},
                                     {.x = 1, .y = -20, .color = 0xEFECDF},
                                     {.x = 1, .y = -19, .color = 0xFAF0C9},
                                     {.x = 1, .y = -10, .color = 0xFAEFC8},
                                     {.x = 1, .y = -2, .color = 0xE3D3A5},
                                     {.x = 1, .y = 151, .color = 0xEFECE1},
                                     {.x = 1, .y = 152, .color = 0xF8ECC5},
                                     {.x = 1, .y = 153, .color = 0xE0D0A1},
                                     {.x = 301, .y = 20, .color = 0x7AADC9},
                                     {.x = 303, .y = 20, .color = 0x0A567F}};

// The beach of a window 900 wide whose title is 11 wide, a mean of four pixels
// each; x is counted from the frame.
const std::vector<Place> beach_places{{.x = 36, .y = -11, .color = 0xF8EDC5},
                                      {.x = 66, .y = -11, .color = 0xF2E5B9},
                                      {.x = 96, .y = -11, .color = 0xDDEAE5},
                                      {.x = 106, .y = -11, .color = 0xD8EDEC},
                                      {.x = 136, .y = -11, .color = 0x35B4C3},
                                      {.x = 146, .y = -11, .color = 0x23B0C6},
                                      {.x = 166, .y = -11, .color = 0x71C6D9},
                                      {.x = 196, .y = -11, .color = 0x20AEC5},
                                      {.x = 226, .y = -11, .color = 0x279CBD},
                                      {.x = 266, .y = -11, .color = 0x247EB2},
                                      {.x = 46, .y = -17, .color = 0xF6EBC4},
                                      {.x = 96, .y = -17, .color = 0x7CD1D1},
                                      {.x = 156, .y = -17, .color = 0x94D2E1},
                                      {.x = 206, .y = -17, .color = 0x1CA4C0},
                                      {.x = 76, .y = -4, .color = 0xF2E8C2},
                                      {.x = 116, .y = -4, .color = 0xE8EFEC},
                                      {.x = 156, .y = -4, .color = 0x1EB3C5},
                                      {.x = 196, .y = -4, .color = 0x74C6DA},
                                      {.x = 246, .y = -4, .color = 0x2697BA}};
// The edge below the same window
const std::vector<Place> shore_places{{.x = 7, .y = 61, .color = 0xEFECE1},
                                      {.x = 7, .y = 62, .color = 0xF7EDC6},
                                      {.x = 7, .y = 63, .color = 0xE0D0A1},
                                      {.x = 49, .y = 61, .color = 0xB5DDDD},
                                      {.x = 49, .y = 63, .color = 0xE8E8E0},
                                      {.x = 91, .y = 61, .color = 0xB5DDDD},
                                      {.x = 91, .y = 62, .color = 0x1CAEC4},
                                      {.x = 91, .y = 63, .color = 0x2692A5},
                                      {.x = 133, .y = 62, .color = 0x1CAFC6},
                                      {.x = 175, .y = 61, .color = 0x7AADC9},
                                      {.x = 175, .y = 62, .color = 0x257EB2},
                                      {.x = 175, .y = 63, .color = 0x0A567F}};

test::Image drawn(
    look::WindowDecorator& frame,
    const look::Palette& palette = oceandreamlook::ocean_dream_palette(false),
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

// The sign of a button: the nearly white pixels as '#' inside its square.
std::string sign(const test::Image& image, const look::WindowDecorator& frame,
                 Region button) {
  constexpr std::int32_t size = 11;
  constexpr std::int32_t place = 2;
  constexpr int lightest = 0xAC;
  const gfx::Rect area = frame.button_rect(button);
  const auto left = static_cast<std::int32_t>(area.x0) + place;
  const auto top = static_cast<std::int32_t>(area.y0) + place;
  std::string rows;
  for (std::int32_t y = 0; y < size; y++) {
    for (std::int32_t x = 0; x < size; x++) {
      rows +=
          pixel_at(image, frame, left + x, top + y).r > lightest ? '#' : '.';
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

// Expects the pixels of \a places in \a image of \a frame, \a shift further to
// the right.
void expect_places(const test::Image& image, const look::WindowDecorator& frame,
                   const std::vector<Place>& places, int tolerance,
                   std::int32_t shift = 0) {
  for (const Place& place : places) {
    const test::Rgba8 there = pixel_at(image, frame, place.x + shift, place.y);
    EXPECT_TRUE(is_near(there, place.color, tolerance))
        << place.x << ", " << place.y << ": " << static_cast<int>(there.r)
        << ' ' << static_cast<int>(there.g) << ' ' << static_cast<int>(there.b);
  }
}

TEST(OceanDreamWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window of 300 x 150 without a title, with
  // and
  //   without the focus, in light and in dark colors, at places of its lines.
  // Success criteria: the measured colors: all blue without the focus, sand at
  //   the left with it; the same in dark colors; the content is left untouched.
  // Why it matters: drawing into the content would cover the application.
  constexpr int tolerance = 7;
  for (const bool dark : {false, true}) {
    for (const bool focus : {false, true}) {
      SCOPED_TRACE(testing::Message() << dark << ' ' << focus);
      const auto frame = make_frame(WindowLook::titled, {}, {300, 150});
      frame->set_title("");
      frame->set_focus(focus);
      const test::Image image =
          drawn(*frame, oceandreamlook::ocean_dream_palette(dark));
      expect_places(image, *frame, focus ? sand_places : blue_places,
                    tolerance);
      for (const auto& [x, y] : {std::pair{0, 0}, std::pair{299, 0},
                                 std::pair{0, 149}, std::pair{299, 149}}) {
        EXPECT_TRUE(is_near(pixel_at(image, *frame, x, y), outside));
      }
    }
  }
}

TEST(OceanDreamWindowTest, HasABeachBehindItsTitle) {
  // What is tested: the title bar and the edge below of a window 900 wide with
  //   the focus and a title of 14 pixels against the original's with one of 11,
  //   which begins 13 pixels further right, behind a menu button; and with a
  //   title ten times as long.
  // Success criteria: near the measured colors, sand, foam, a second wave and
  //   the deep sea; a longer title moves them by its length, below by half of
  //   it.
  // Why it matters: the picture is drawn anew here; the title is black, which
  //   one could not read on the sea.
  constexpr int tolerance = 36;
  constexpr std::int32_t edge = 5;
  const SevenWideText text;
  for (const std::int32_t letters : {2, 20}) {
    SCOPED_TRACE(letters);
    const std::int32_t longer = 7 * (letters - 2);
    const auto frame = make_frame(WindowLook::titled, {}, {900, 60});
    frame->set_title(std::string(static_cast<std::size_t>(letters), ' '));
    const test::Image image =
        drawn(*frame, oceandreamlook::ocean_dream_palette(false), text);
    const auto places_right_of_title = [&] {
      std::vector<Place> places = beach_places;
      // the test's font draws a box for each letter
      std::erase_if(places, [&](const Place& place) {
        return place.x - 10 - edge < 4 + (7 * 2);
      });
      return places;
    }();
    expect_places(image, *frame, places_right_of_title, tolerance,
                  longer - 10 - edge);
    expect_places(image, *frame, shore_places, tolerance,
                  (longer / 2) - 5 - edge);
  }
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

TEST(OceanDreamWindowTest, WritesTheTitleOnItsBar) {
  // What is tested: the place and the color of the title, short, empty and too
  //   long for its bar, with and without the focus, in light and in dark
  //   colors, with a font of known width.
  // Success criteria: once, at the left; black on the sand with the focus,
  //   white on the blue without it, also in dark colors, whose frame is the
  //   same; a long one is cut before the buttons.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  for (const bool dark : {false, true}) {
    const look::Palette palette = oceandreamlook::ocean_dream_palette(dark);
    for (const bool focus : {true, false}) {
      for (const std::string& title :
           {std::string("Ocean Dream"), std::string(200, 'x'), std::string()}) {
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
                  255);
        EXPECT_LT(shown.origin.y, -4);
        EXPECT_GT(shown.origin.y, -20 + 9);
        EXPECT_NEAR(shown.color.g, focus ? 0.0F : 1.0F, 0.01F);
      }
    }
  }
}

TEST(OceanDreamWindowTest, ButtonsHaveSigns) {
  // What is tested: the signs of the three buttons with and without the focus.
  // Success criteria: the measured signs, a line, a square and a cross; the
  //   focus changes nothing, as in the original.
  // Why it matters: the sign is what tells the buttons apart.
  struct Button {
    Region region = Region::none;
    std::string sign;
  };
  for (const Button& button : {Button{.region = Region::close_button,
                                      .sign = "...........\n"
                                              "...........\n"
                                              "..##...##..\n"
                                              "..###.###..\n"
                                              "...#####...\n"
                                              "....###....\n"
                                              "...#####...\n"
                                              "..###.###..\n"
                                              "..##...##..\n"
                                              "...........\n"
                                              "...........\n"},
                               Button{.region = Region::minimize_button,
                                      .sign = "...........\n"
                                              "...........\n"
                                              "...........\n"
                                              "...........\n"
                                              "...........\n"
                                              "...........\n"
                                              "...........\n"
                                              "...........\n"
                                              "..#######..\n"
                                              "...........\n"
                                              "...........\n"},
                               Button{.region = Region::zoom_button,
                                      .sign = "...........\n"
                                              "...........\n"
                                              "..#######..\n"
                                              "..#.....#..\n"
                                              "..#.....#..\n"
                                              "..#.....#..\n"
                                              "..#.....#..\n"
                                              "..#.....#..\n"
                                              "..#######..\n"
                                              "...........\n"
                                              "...........\n"}}) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region), button.sign);
    frame->set_focus(false);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region), button.sign);
  }
}

TEST(OceanDreamWindowTest, ButtonsShowTheMouse) {
  // What is tested: the button that closes at rest, under the mouse and
  //   pressed: its rim, the line inside it, its face and its shadow.
  // Success criteria: the measured colors: the face is lighter under the mouse
  //   and darker while pressed; the button beside it stays.
  // Why it matters: a click there closes the window; one has to see which
  //   button it hits.
  struct Case {
    const char* name = "";
    bool hover = false;
    bool pressed = false;
    std::vector<Place> places;
  };
  for (const Case& check :
       {Case{.name = "rest",
             .places = {{.x = 290, .y = -17, .color = 0xE1EAEF},
                        {.x = 290, .y = -16, .color = 0x0E5D88},
                        {.x = 292, .y = -14, .color = 0x257EB2},
                        {.x = 298, .y = -10, .color = 0xD8E8F1}}},
        Case{.name = "hover",
             .hover = true,
             .places = {{.x = 290, .y = -17, .color = 0xE1EAEF},
                        {.x = 290, .y = -16, .color = 0x1B658D},
                        {.x = 292, .y = -15, .color = 0x6EAED1},
                        {.x = 298, .y = -10, .color = 0xE5F0F6}}},
        Case{.name = "pressed",
             .pressed = true,
             .places = {{.x = 290, .y = -17, .color = 0xE1EAEF},
                        {.x = 290, .y = -16, .color = 0x0A567F},
                        {.x = 292, .y = -15, .color = 0x0A567F},
                        {.x = 298, .y = -10, .color = 0xD3E1E8}}}}) {
    SCOPED_TRACE(check.name);
    const auto frame = make_frame(WindowLook::titled, {}, {300, 150});
    if (check.hover) {
      frame->set_hover(Region::close_button);
    }
    if (check.pressed) {
      frame->set_pressed(Region::close_button, true);
    }
    const test::Image image = drawn(*frame);
    constexpr int tolerance = 10;
    expect_places(image, *frame, check.places, tolerance);
    expect_places(image, *frame,
                  {{.x = 299, .y = -10, .color = 0x26698E},
                   {.x = 277, .y = -10, .color = 0x257EB2}},
                  tolerance);
  }
}

}  // namespace
