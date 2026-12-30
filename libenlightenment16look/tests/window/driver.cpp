// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenment16look/enlightenment16_look.hpp>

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
  auto frame = enlightenment16look::create_enlightenment16_look()
                   ->create_window_decorator(text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size(size);
  frame->set_focus(true);
  frame->set_title("Enlightenment 0.16");
  return frame;
}

TEST(Enlightenment16WindowTest, HasThreeButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: minimize, maximize and close, 10 x 10, 3
  // from
  //   each other and 4 from the edge; a line around it all, a title bar of 19
  //   with a line below it, and below the content a line and a bar of 5.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-1, -21, 301, 207}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -20, 300, -1}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{260, -15, 270, -5}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{273, -15, 283, -5}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{286, -15, 296, -5}));
  EXPECT_EQ(frame->region_at({265, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({278, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({290, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(Enlightenment16WindowTest, LeavesOutAMissingButton) {
  // What is tested: a window that cannot be closed, one that cannot be
  //   minimized, and one that cannot be resized.
  // Success criteria: it has no such button, one that cannot be resized none
  //   that maximizes, and those at its left move up.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{286, -15, 296, -5}));
  EXPECT_EQ(open->region_at({265, -10}), Region::title_bar);
  const auto shown =
      make_frame(WindowLook::titled, WindowFlag::not_minimizable);
  EXPECT_TRUE(shown->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(shown->region_at({265, -10}), Region::title_bar);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button),
            (gfx::Rect{273, -15, 283, -5}));
}

TEST(Enlightenment16WindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar, without a border, and one that
  //   cannot be resized.
  // Success criteria: a bordered window has the line and the bar below but no
  //   title bar and no buttons; a window that cannot be resized keeps the bar
  //   below, as measured; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-1, -1, 301, 207}));
  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            (gfx::Rect{-1, -21, 301, 207}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(Enlightenment16WindowTest, ResizesByTheBarBelow) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: the bar below the content resizes, its ends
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
  EXPECT_EQ(region_at({277, 203}), Region::bottom_border);
  EXPECT_EQ(region_at({280, 203}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({300, 206}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({-1, 100}), Region::none);
  EXPECT_EQ(region_at({150, -21}), Region::none);
  EXPECT_TRUE(frame->resize_rect().contains({299, 203}));
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
}

// What the frame must leave as it was
constexpr std::uint32_t outside = 0x404040;
constexpr std::uint32_t line = 0x525252;

// The original's frame around a window of 300 x 150, counted from the content:
// the lines in the squares of 8 x 8 at its corners
struct Corner {
  std::int32_t x = 0;
  std::int32_t y = 0;
  std::string lines;
};
const std::vector<Corner> corners{{.x = -1,
                                   .y = -21,
                                   .lines = ".....###\n"
                                            "...##...\n"
                                            "..#.....\n"
                                            ".#......\n"
                                            ".#......\n"
                                            "#.......\n"
                                            "#.......\n"
                                            "#.......\n"},
                                  {.x = 293,
                                   .y = -21,
                                   .lines = "###.....\n"
                                            "...##...\n"
                                            ".....#..\n"
                                            "......#.\n"
                                            "......#.\n"
                                            ".......#\n"
                                            ".......#\n"
                                            "#......#\n"},
                                  {.x = -1,
                                   .y = 149,
                                   .lines = "#.......\n"
                                            "########\n"
                                            "#.......\n"
                                            ".#......\n"
                                            ".#......\n"
                                            "..#.....\n"
                                            "...##...\n"
                                            ".....###\n"},
                                  {.x = 293,
                                   .y = 149,
                                   .lines = ".......#\n"
                                            "########\n"
                                            ".......#\n"
                                            "......#.\n"
                                            "......#.\n"
                                            ".....#..\n"
                                            "...##...\n"
                                            "###.....\n"}};

// The rows of its title bar, and those of the ends of the bar below, with the
// focus and without it
struct Rows {
  std::vector<std::uint32_t> title;
  std::vector<std::uint32_t> end;
};
const Rows active_rows{
    .title = {0xD4DEECU, 0xD2DBEAU, 0xD0D9E8U, 0xCFD8E6U, 0xCDD6E4U, 0xCBD4E2U,
              0xC8D2DFU, 0xC6D0DEU, 0xC5CEDCU, 0xC3CCDAU, 0xC1CAD8U, 0xBFC8D5U,
              0xBDC7D4U, 0xBCC4D1U, 0xBAC2CFU, 0xB8C1CDU, 0xB6BECBU, 0xB5BCC9U,
              0xB3BBC7U},
    .end = {0xD1DBE9U, 0xC9D4E0U, 0xC2CBD8U, 0xBAC2CFU, 0xB3BBC7U}};
const Rows inactive_rows{
    .title = {0xECEDECU, 0xEAEAEAU, 0xE8E8E8U, 0xE6E6E6U, 0xE4E4E4U, 0xE2E2E2U,
              0xDFE0DFU, 0xDDDEDEU, 0xDBDCDCU, 0xD9DADAU, 0xD7D8D8U, 0xD5D5D5U,
              0xD3D4D4U, 0xD1D1D1U, 0xCFCFCFU, 0xCDCECDU, 0xCBCBCBU, 0xC9C9C9U,
              0xC7C7C7U},
    .end = {0xE9EAE9U, 0xE0E2E0U, 0xD8D9D8U, 0xCFCFCFU, 0xC7C7C7U}};

test::Image drawn(look::WindowDecorator& frame,
                  const look::Palette& palette =
                      enlightenment16look::enlightenment16_palette(false)) {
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

// The pixels of \a image in the square of \a size at (x, y), counted from the
// content of \a frame, that have \a color, as '#'.
std::string pattern(const test::Image& image,
                    const look::WindowDecorator& frame, std::int32_t x,
                    std::int32_t y, std::int32_t size, std::uint32_t color) {
  std::string rows;
  for (std::int32_t row = y; row < y + size; row++) {
    for (std::int32_t column = x; column < x + size; column++) {
      rows += is_near(pixel_at(image, frame, column, row), color) ? '#' : '.';
    }
    rows += '\n';
  }
  return rows;
}

// Those of a button that have \a color.
std::string sign(const test::Image& image, const look::WindowDecorator& frame,
                 Region button, std::uint32_t color) {
  const gfx::Rect rect = frame.button_rect(button);
  return pattern(image, frame, static_cast<std::int32_t>(rect.x0),
                 static_cast<std::int32_t>(rect.y0), 10, color);
}

TEST(Enlightenment16WindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window of 300 x 150 with and without the
  //   focus, rendered: its corners, the rows of its title bar, and the bar
  //   below with its ends.
  // Success criteria: the measured pixels: a line with round corners; the title
  //   bar and the ends of the bar below blue with the focus and gray without
  //   it, both darker downwards, the middle of that bar always the same gray;
  //   what lies outside the corners and the content are left untouched.
  // Why it matters: the frame tells the active window, and drawing into the
  //   content would cover the application.
  for (const bool focus : {true, false}) {
    SCOPED_TRACE(focus);
    const auto frame = make_frame(WindowLook::titled, {}, {300, 150});
    frame->set_title("");
    frame->set_focus(focus);
    const test::Image image = drawn(*frame);
    for (const Corner& corner : corners) {
      EXPECT_EQ(pattern(image, *frame, corner.x, corner.y, 8, line),
                corner.lines);
    }
    const Rows& rows = focus ? active_rows : inactive_rows;
    std::int32_t y = -20;
    for (const std::uint32_t expected : rows.title) {
      EXPECT_TRUE(is_near(pixel_at(image, *frame, 150, y), expected)) << y;
      y++;
    }
    y = 151;
    for (const std::uint32_t expected : rows.end) {
      // the original's first row is a step further on
      EXPECT_TRUE(is_near(pixel_at(image, *frame, 18, y), expected, 3)) << y;
      EXPECT_TRUE(is_near(pixel_at(image, *frame, 282, y), expected, 3)) << y;
      EXPECT_TRUE(is_near(pixel_at(image, *frame, 21, y), line)) << y;
      EXPECT_TRUE(is_near(pixel_at(image, *frame, 278, y), line)) << y;
      EXPECT_TRUE(is_near(pixel_at(image, *frame, 150, y), 0xEFEFEF)) << y;
      y++;
    }
    for (const std::int32_t row : {-21, -1, 150, 156}) {
      EXPECT_TRUE(is_near(pixel_at(image, *frame, 150, row), line)) << row;
    }
    for (const auto& [x, row] :
         {std::pair{0, 0}, std::pair{299, 0}, std::pair{0, 149},
          std::pair{299, 149}, std::pair{-1, -21}, std::pair{300, -21},
          std::pair{-1, 156}, std::pair{300, 156}}) {
      EXPECT_TRUE(is_near(pixel_at(image, *frame, x, row), outside));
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

TEST(Enlightenment16WindowTest, WritesTheTitleAtTheLeft) {
  // What is tested: the place and the color of the title, short and too long
  //   for its bar, with and without the focus, in light and in dark colors,
  //   with a font of known width.
  // Success criteria: 8 from the edge, after its shadow a pixel to the lower
  //   right; dark, white in dark colors and gray without the focus; a long one
  //   is cut and ends before the button that minimizes.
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
       {Case{.dark = false, .focus = true, .shade = 70.0F / 255},
        Case{.dark = false, .focus = false, .shade = 128.0F / 255},
        Case{.dark = true, .focus = true, .shade = 1},
        Case{.dark = true, .focus = false, .shade = 144.0F / 255}}) {
    const look::Palette palette =
        enlightenment16look::enlightenment16_palette(check.dark);
    for (const std::string& title :
         {std::string("Enlightenment 0.16"), std::string(200, 'x')}) {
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
        const bool shadow = runs == 1;
        EXPECT_EQ(run.origin.x, shadow ? 9 : 8);
        EXPECT_LE(end, 258);
        EXPECT_LT(run.origin.y, -4);
        EXPECT_GT(run.origin.y, -20 + 9);
        EXPECT_NEAR(run.color.g, shadow ? 0 : check.shade, 0.01F);
      }
      EXPECT_EQ(runs, 2);
    }
  }
}

TEST(Enlightenment16WindowTest, ButtonsAnswerToAPress) {
  // What is tested: the three buttons at rest, under the mouse and pressed,
  // also
  //   on a dark green title bar.
  // Success criteria: the measured pixels: a light circle with a gray sign,
  // blue
  //   under the mouse, and with a darker sign when pressed; on green the sign
  //   of a pressed one is white.
  // Why it matters: it is the only answer to the click, the sign is what tells
  //   the buttons apart.
  struct Button {
    Region region;
    std::string sign;
  };
  const std::vector<Button> buttons{{.region = Region::minimize_button,
                                     .sign = "..........\n"
                                             "..........\n"
                                             "..........\n"
                                             "..........\n"
                                             "..######..\n"
                                             "..######..\n"
                                             "..........\n"
                                             "..........\n"
                                             "..........\n"
                                             "..........\n"},
                                    {.region = Region::zoom_button,
                                     .sign = "..........\n"
                                             "..........\n"
                                             "....##....\n"
                                             "....##....\n"
                                             "..######..\n"
                                             "..######..\n"
                                             "....##....\n"
                                             "....##....\n"
                                             "..........\n"
                                             "..........\n"},
                                    {.region = Region::close_button,
                                     .sign = "..........\n"
                                             "..........\n"
                                             "..........\n"
                                             "....##....\n"
                                             "...####...\n"
                                             "...####...\n"
                                             "....##....\n"
                                             "..........\n"
                                             "..........\n"
                                             "..........\n"}};
  const std::string circle =
      "...####...\n"
      "..#....#..\n"
      ".#......#.\n"
      "#........#\n"
      "#........#\n"
      "#........#\n"
      "#........#\n"
      ".#......#.\n"
      "..#....#..\n"
      "...####...\n";
  constexpr std::uint32_t rest = 0xB3B3B4;
  const look::Palette green = enlightenment16look::enlightenment16_palette(
      false, gfx::Color{0, 0.4F, 0, 1});
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    const auto inside = [&] {
      return pixel_at(
          drawn(*frame), *frame,
          static_cast<std::int32_t>(frame->button_rect(button.region).x0) + 4,
          -14);
    };
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, rest), button.sign);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, line), circle);
    EXPECT_TRUE(is_near(inside(), 0xF4F3F2));
    frame->set_hover(button.region);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, rest), button.sign);
    EXPECT_TRUE(is_near(inside(), 0xBFC8D5));
    frame->set_pressed(button.region, true);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, 0x6C6C6C),
              button.sign);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, line), circle);
    EXPECT_TRUE(is_near(inside(), 0xBFC8D5));
    EXPECT_EQ(sign(drawn(*frame, green), *frame, button.region, 0xFFFFFF),
              button.sign);
  }
}

}  // namespace
