// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libescolook/esco_look.hpp>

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
  auto frame = escolook::create_esco_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size(size);
  frame->set_focus(true);
  frame->set_title("Esco");
  return frame;
}

TEST(EscoWindowTest, HasItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: the frame is 5 wide and 21 high above; the
  //   buttons that minimize, maximize and close follow each other to the right
  //   end of the content, 16 x 16 each.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-5, -21, 305, 205}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -18, 300, 0}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{252, -18, 268, -2}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{268, -18, 284, -2}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{284, -18, 300, -2}));
  EXPECT_EQ(frame->region_at({260, -9}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({276, -9}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({291, -9}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -9}), Region::title_bar);
  EXPECT_EQ(frame->region_at({100, 10}), Region::none);
}

TEST(EscoWindowTest, LeavesOutAMissingButton) {
  // What is tested: a window that cannot be closed, one that cannot be
  //   minimized, and one that cannot be resized.
  // Success criteria: it has no such button, one that cannot be resized none
  //   that maximizes; the others move to the right.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{284, -18, 300, -2}));
  EXPECT_EQ(open->region_at({260, -9}), Region::title_bar);
  const auto shown =
      make_frame(WindowLook::titled, WindowFlag::not_minimizable);
  EXPECT_TRUE(shown->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(shown->region_at({260, -9}), Region::title_bar);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button),
            (gfx::Rect{268, -18, 284, -2}));
}

TEST(EscoWindowTest, FramesWindowsByTheirLook) {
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

TEST(EscoWindowTest, ResizesByItsFrame) {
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
       {Corner{.where = {-3, -20}, .region = Region::left_top_corner},
        Corner{.where = {12, -20}, .region = Region::left_top_corner},
        Corner{.where = {-3, -10}, .region = Region::left_top_corner},
        Corner{.where = {150, -19}, .region = Region::top_border},
        Corner{.where = {295, -20}, .region = Region::right_top_corner},
        Corner{.where = {303, -5}, .region = Region::right_top_corner},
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
const std::vector<Place> active_places{{.x = 150, .y = -21, .color = 0x000000},
                                       {.x = -5, .y = 60, .color = 0x000000},
                                       {.x = 304, .y = 60, .color = 0x000000},
                                       {.x = 150, .y = 154, .color = 0x000000},
                                       {.x = -1, .y = 60, .color = 0x000000},
                                       {.x = 300, .y = 60, .color = 0x000000},
                                       {.x = 150, .y = -1, .color = 0x000000},
                                       {.x = 150, .y = 150, .color = 0x000000},
                                       {.x = 150, .y = -20, .color = 0xDCDAD5},
                                       {.x = 303, .y = -20, .color = 0xDCDAD5},
                                       {.x = -4, .y = 60, .color = 0xDCDAD5},
                                       {.x = -4, .y = 153, .color = 0xDCDAD5},
                                       {.x = 150, .y = -19, .color = 0x5B89B1},
                                       {.x = 303, .y = -19, .color = 0x5B89B1},
                                       {.x = -3, .y = 60, .color = 0x5B89B1},
                                       {.x = -3, .y = 153, .color = 0x5B89B1},
                                       {.x = 150, .y = -18, .color = 0x5B89B1},
                                       {.x = 150, .y = -17, .color = 0x5985AC},
                                       {.x = 150, .y = -9, .color = 0x4C6D8A},
                                       {.x = 150, .y = -2, .color = 0x41586B},
                                       {.x = -2, .y = -1, .color = 0x405567},
                                       {.x = -2, .y = 2, .color = 0x3B4C5A},
                                       {.x = -2, .y = 60, .color = 0x4B6983},
                                       {.x = 301, .y = -18, .color = 0x4B6983},
                                       {.x = 302, .y = 60, .color = 0x4B6983},
                                       {.x = 303, .y = -18, .color = 0x3A4956},
                                       {.x = 303, .y = 60, .color = 0x3A4956},
                                       {.x = 150, .y = 151, .color = 0x4B6983},
                                       {.x = 150, .y = 152, .color = 0x4B6983},
                                       {.x = 150, .y = 153, .color = 0x3A4956},
                                       {.x = -2, .y = 153, .color = 0x3A4956}};
const std::vector<Place> inactive_places{
    {.x = 150, .y = -21, .color = 0x9E9A91},
    {.x = -5, .y = 60, .color = 0x9E9A91},
    {.x = 304, .y = 60, .color = 0x9E9A91},
    {.x = 150, .y = 154, .color = 0x9E9A91},
    {.x = 150, .y = -20, .color = 0xDCDAD5},
    {.x = 150, .y = -10, .color = 0xDCDAD5},
    {.x = 150, .y = -1, .color = 0xDCDAD5},
    {.x = -1, .y = 60, .color = 0xDCDAD5},
    {.x = -4, .y = 153, .color = 0xDCDAD5},
    {.x = 303, .y = 60, .color = 0xDCDAD5},
    {.x = 150, .y = 150, .color = 0xDCDAD5}};
const std::vector<Place> dark_places{{.x = 150, .y = -21, .color = 0xE6E6E6},
                                     {.x = -5, .y = 60, .color = 0xE6E6E6},
                                     {.x = 150, .y = -1, .color = 0xE6E6E6},
                                     {.x = 300, .y = 60, .color = 0xE6E6E6},
                                     {.x = 150, .y = -20, .color = 0x3C3C3C},
                                     {.x = -4, .y = 60, .color = 0x3C3C3C},
                                     {.x = 150, .y = -19, .color = 0x5B89B1},
                                     {.x = 150, .y = -2, .color = 0x41586B}};

test::Image drawn(
    look::WindowDecorator& frame,
    const look::Palette& palette = escolook::esco_palette(false),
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
  // the original's gradients have steps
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

// The sign of a button: its pixels that have \a color, as '#', in the middle of
// it.
std::string sign(const test::Image& image, const look::WindowDecorator& frame,
                 Region button, std::uint32_t color) {
  constexpr std::int32_t size = 10;
  constexpr std::int32_t inset = 3;
  const gfx::Rect area = frame.button_rect(button);
  const auto left = static_cast<std::int32_t>(area.x0) + inset;
  const auto top = static_cast<std::int32_t>(area.y0) + inset;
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
  const test::Image image = drawn(*frame, escolook::esco_palette(dark));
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

TEST(EscoWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window of 300 x 150 with and without the
  //   focus and in dark colors, rendered, at places of its lines, its title bar
  //   and its edges.
  // Success criteria: the measured colors: a line, one in the color of windows,
  //   and the accent between a light and a dark line, with a gradient behind
  //   the title; without the focus a line around the color of windows; the
  //   content is left untouched.
  // Why it matters: the frame tells the active window, and drawing into the
  //   content would cover the application.
  expect_places(active_places, true, false);
  expect_places(inactive_places, false, false);
  expect_places(dark_places, true, true);
}

TEST(EscoWindowTest, DrawsTheTabBehindTheTitle) {
  // What is tested: the tab of a title of 28 pixels in a window 300 wide, with
  //   and without the focus.
  // Success criteria: as measured: white in a black line, from the row 18 above
  //   the content to that 3 above it, with the right line in the column 246;
  //   the left one is a slope of 14 steps, one pixel each, and the lower one
  //   begins two pixels before it; without the focus there is none.
  // Why it matters: the slanted tab is what one knows this theme by.
  const SevenWideText text;
  const auto frame = make_frame(WindowLook::titled);
  const test::Image image = drawn(*frame, escolook::esco_palette(false), text);
  // the title begins at 212, the slope ends 10 before it
  constexpr std::int32_t slope_end = 202;
  constexpr std::int32_t steps = 14;
  for (std::int32_t step = 0; step < steps; step++) {
    const std::int32_t y = step - 17;
    const std::int32_t line = slope_end - 1 - step;
    SCOPED_TRACE(step);
    EXPECT_TRUE(is_near(pixel_at(image, *frame, line, y), 0x000000));
    EXPECT_TRUE(is_near(pixel_at(image, *frame, line + 1, y), 0xFFFFFF));
    EXPECT_FALSE(is_near(pixel_at(image, *frame, line - 1, y), 0x000000));
    EXPECT_TRUE(is_near(pixel_at(image, *frame, 245, y), 0xFFFFFF));
    EXPECT_TRUE(is_near(pixel_at(image, *frame, 246, y), 0x000000));
  }
  for (const Place& place : {Place{.x = 202, .y = -18, .color = 0x000000},
                             Place{.x = 201, .y = -18, .color = 0x5B89B1},
                             Place{.x = 246, .y = -18, .color = 0x000000},
                             Place{.x = 247, .y = -18, .color = 0x5B89B1},
                             Place{.x = 185, .y = -3, .color = 0x000000},
                             Place{.x = 184, .y = -3, .color = 0x435B70},
                             Place{.x = 246, .y = -3, .color = 0x000000}}) {
    EXPECT_TRUE(is_near(pixel_at(image, *frame, place.x, place.y), place.color))
        << place.x << ", " << place.y;
  }
  frame->set_focus(false);
  const test::Image behind = drawn(*frame, escolook::esco_palette(false), text);
  EXPECT_TRUE(is_near(pixel_at(behind, *frame, 246, -10), 0xDCDAD5));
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

TEST(EscoWindowTest, WritesTheTitleOnItsTab) {
  // What is tested: the place and the color of the title, short, empty and too
  //   long for its bar, with and without the focus, in light and in dark
  //   colors, with a font of known width.
  // Success criteria: once, at the right, seven pixels before the line of its
  //   tab; black with the focus, gray without it; a long one is cut and leaves
  //   room for the tab's slope.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  for (const bool dark : {false, true}) {
    const look::Palette palette = escolook::esco_palette(dark);
    for (const bool focus : {true, false}) {
      for (const std::string& title :
           {std::string("Esco"), std::string(200, 'x'), std::string()}) {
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
        const float end =
            shown.origin.x + (7 * static_cast<float>(shown.glyph_count));
        EXPECT_NEAR(end, 239, 1);
        EXPECT_GE(shown.origin.x, 35);
        EXPECT_LT(shown.origin.y, -5);
        EXPECT_GT(shown.origin.y, -17 + 9);
        const float inactive = dark ? 142.0F / 255 : 154.0F / 255;
        EXPECT_NEAR(shown.color.g, focus ? 0.0F : inactive, 0.01F);
      }
    }
  }
}

struct Button {
  Region region = Region::none;
  std::string flat;    // at rest
  std::string raised;  // under the mouse and pressed
};

const std::vector<Button> buttons{{.region = Region::close_button,
                                   .flat = "##.....##.\n"
                                           "###...###.\n"
                                           ".###.###..\n"
                                           "..#####...\n"
                                           "...###....\n"
                                           "..#####...\n"
                                           ".###.###..\n"
                                           "###...###.\n"
                                           "##.....##.\n"
                                           "..........\n",
                                   .raised = "##.....##.\n"
                                             "###...###.\n"
                                             ".###.###..\n"
                                             "..#####...\n"
                                             "...###....\n"
                                             "..#####...\n"
                                             ".###.###..\n"
                                             "###...###.\n"
                                             "##.....##.\n"
                                             "..........\n"},
                                  {.region = Region::minimize_button,
                                   .flat = "..........\n"
                                           "..........\n"
                                           "..........\n"
                                           "..........\n"
                                           "..........\n"
                                           "########..\n"
                                           "########..\n"
                                           "########..\n"
                                           "..........\n"
                                           "..........\n",
                                   .raised = "..........\n"
                                             "..........\n"
                                             "..........\n"
                                             "..........\n"
                                             "..........\n"
                                             "#########.\n"
                                             "#.......#.\n"
                                             "#.......#.\n"
                                             "#########.\n"
                                             "..........\n"},
                                  {.region = Region::zoom_button,
                                   .flat = "#########.\n"
                                           "#########.\n"
                                           "#########.\n"
                                           "#.......#.\n"
                                           "#.......#.\n"
                                           "#.......#.\n"
                                           "#.......#.\n"
                                           "#.......#.\n"
                                           "#########.\n"
                                           "..........\n",
                                   .raised = "#########.\n"
                                             "#.......#.\n"
                                             "#.......#.\n"
                                             "#########.\n"
                                             "#.......#.\n"
                                             "#.......#.\n"
                                             "#.......#.\n"
                                             "#.......#.\n"
                                             "#########.\n"
                                             "..........\n"}};

TEST(EscoWindowTest, ButtonsHaveSigns) {
  // What is tested: the three buttons at rest, with and without the focus, and
  //   there also under the mouse.
  // Success criteria: the measured signs in white on the title bar alone, and
  //   without the focus in gray on the color of windows, where the mouse
  //   changes nothing.
  // Why it matters: the sign is what tells the buttons apart.
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, 0xFFFFFF),
              button.flat);
    frame->set_focus(false);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, 0x9E9A91),
              button.flat);
    frame->set_hover(button.region);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, 0x9E9A91),
              button.flat);
  }
}

// Expects the pixels of \a places, counted from the corner of \a button.
void expect_box(look::WindowDecorator& frame, Region button, bool dark,
                const std::vector<Place>& places) {
  const test::Image image = drawn(frame, escolook::esco_palette(dark));
  const gfx::Rect area = frame.button_rect(button);
  for (const Place& place : places) {
    EXPECT_TRUE(is_near(
        pixel_at(image, frame, static_cast<std::int32_t>(area.x0) + place.x,
                 static_cast<std::int32_t>(area.y0) + place.y),
        place.color))
        << dark << ' ' << place.x << ", " << place.y;
  }
}

TEST(EscoWindowTest, ButtonsRiseUnderTheMouse) {
  // What is tested: the three buttons under the mouse and pressed: their signs,
  //   and the box around them, in light and in dark colors.
  // Success criteria: as measured: black signs; under the mouse a box with a
  //   light edge above and at the left and a shadow and a black line at the
  //   other sides, pressed one with the shadow above and at the left and a
  //   light edge below; the signs have a shadow in both.
  // Why it matters: it is the only answer to the click.
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    frame->set_hover(button.region);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, 0x000000),
              button.raised);
    expect_box(*frame, button.region, false,
               {{.x = 0, .y = 0, .color = 0xFFFFFF},
                {.x = 14, .y = 0, .color = 0xFFFFFF},
                {.x = 15, .y = 0, .color = 0x000000},
                {.x = 0, .y = 15, .color = 0x000000},
                {.x = 1, .y = 1, .color = 0xEEEBE7},
                {.x = 14, .y = 1, .color = 0xAFA699},
                {.x = 1, .y = 14, .color = 0xAFA699}});
    expect_box(*frame, button.region, true,
               {{.x = 0, .y = 0, .color = 0x5D5D5D},
                {.x = 1, .y = 1, .color = 0x484848},
                {.x = 14, .y = 14, .color = 0x323232},
                {.x = 15, .y = 15, .color = 0x000000}});
    frame->set_pressed(button.region, true);
    expect_box(*frame, button.region, false,
               {{.x = 0, .y = 0, .color = 0x8C8982},
                {.x = 15, .y = 0, .color = 0x8C8982},
                {.x = 1, .y = 1, .color = 0x000000},
                {.x = 14, .y = 1, .color = 0x000000},
                {.x = 15, .y = 1, .color = 0xFBFBFA},
                {.x = 1, .y = 15, .color = 0xFBFBFA},
                {.x = 2, .y = 2, .color = 0xC4C2BD},
                {.x = 14, .y = 14, .color = 0xC4C2BD}});
    expect_box(*frame, button.region, true,
               {{.x = 0, .y = 0, .color = 0x212121},
                {.x = 2, .y = 2, .color = 0x303030},
                {.x = 15, .y = 15, .color = 0x3E3E3E}});
  }
  // the shadow of the cross, below its right half
  const auto frame = make_frame(WindowLook::titled);
  frame->set_hover(Region::close_button);
  expect_box(*frame, Region::close_button, false,
             {{.x = 12, .y = 4, .color = 0xAFA699},
              {.x = 7, .y = 9, .color = 0xAFA699},
              {.x = 4, .y = 12, .color = 0xAFA699}});
}

}  // namespace
