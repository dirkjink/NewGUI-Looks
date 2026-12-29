// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde2look/kde2_look.hpp>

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
#include <array>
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
                                                  WindowFlags flags = {}) {
  auto frame = kde2look::create_kde2_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("KDE 2");
  return frame;
}

TEST(Kde2WindowTest, PutsItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: from the right end close, maximize and
  //   minimize, 16 x 16, 18 from each other, 3 from the window's edge and 1
  //   from the upper one; a frame of 4 and a bar of 19.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-4, -20, 304, 208}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{284, -17, 300, -1}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{268, -17, 284, -1}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{252, -17, 268, -1}));
  EXPECT_EQ(frame->region_at({260, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({276, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({293, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(Kde2WindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be closed.
  // Success criteria: it has no such button, and maximize takes its place.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{284, -17, 300, -1}));
}

TEST(Kde2WindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the frame but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-4, -4, 304, 208}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(Kde2WindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: every point of the frame resizes, by the corner within 22
  //   of it; the areas lie in the frame's bounds and in none of the buttons or
  //   the content; none for a fixed window.
  // Why it matters: an area over the close button would resize instead of
  //   close, one over the content would take the application's clicks.
  for (const gfx::Size size : {gfx::Size{300, 200}, gfx::Size{4, 3}}) {
    SCOPED_TRACE(size.w);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_content_size(size);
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
    if (frame->resize_rect().contains(where)) {
      return Region::right_bottom_corner;
    }
    for (const look::WindowDecorator::ResizeArea& area :
         frame->resize_areas()) {
      if (area.rect.contains(where)) {
        return area.region;
      }
    }
    return Region::none;
  };
  EXPECT_EQ(region_at({-3, -18}), Region::left_top_corner);
  EXPECT_EQ(region_at({12, -18}), Region::left_top_corner);
  EXPECT_EQ(region_at({-3, -10}), Region::left_top_corner);
  EXPECT_EQ(region_at({150, -18}), Region::top_border);
  EXPECT_EQ(region_at({295, -18}), Region::right_top_corner);
  EXPECT_EQ(region_at({260, -18}), Region::top_border);
  EXPECT_EQ(region_at({-1, 100}), Region::left_border);
  EXPECT_EQ(region_at({303, 100}), Region::right_border);
  EXPECT_EQ(region_at({150, 206}), Region::bottom_border);
  EXPECT_EQ(region_at({-1, 195}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({290, 206}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({303, 203}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({301, 190}), Region::right_bottom_corner);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
}

// The names of the measured colors in the patterns below; '_' is the content,
// which the frame must leave as it was, '.' what is outside the window.
constexpr std::uint32_t outside = 0x808080;
constexpr std::array<std::pair<char, std::uint32_t>, 9> names{
    {{'.', outside},
     {'#', 0x000000},
     {'W', 0xFFFFFF},
     {'m', 0xB7B7B7},
     {'x', 0x6E6E6E},
     {'G', 0x7EA9E4},
     {'D', 0x384B65},
     {'t', 0x465D7E},
     {'s', 0x2A384C}}};

test::Image drawn(look::WindowDecorator& frame) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  const look::Palette palette = kde2look::kde2_palette(false);
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text::TextSystem::get_default(),
                            .scale = 1};
  constexpr float gray = 128.0F / 255;
  canvas.fill_rect(frame.bounds(), {.color = gfx::Color{gray, gray, gray, 1}});
  frame.draw(context);
  gfx::SkiaBackend backend;
  auto image = test::render_to_image(backend, *canvas.finish());
  EXPECT_TRUE(image.has_value());
  return image.has_value() ? *std::move(image) : test::Image{};
}

bool is_near(const test::Rgba8& pixel, std::uint32_t color) {
  constexpr int tolerance = 1;
  const auto channel = [color](unsigned shift) {
    return static_cast<int>((color >> shift) & 0xFFU);
  };
  return std::abs(pixel.r - channel(16)) <= tolerance &&
         std::abs(pixel.g - channel(8)) <= tolerance &&
         std::abs(pixel.b - channel(0)) <= tolerance;
}

// The pixels of \a area, counted from the content of \a frame, by the names of
// their colors; '~' for the color of windows and the shades of a gradient, 'a'
// for those of the accent, '?' for any other color.
std::string pattern(const test::Image& image,
                    const look::WindowDecorator& frame, const gfx::Rect& area) {
  const gfx::Rect bounds = frame.bounds();
  std::string rows;
  const auto right = static_cast<std::int32_t>(area.x1);
  const auto bottom = static_cast<std::int32_t>(area.y1);
  for (auto y = static_cast<std::int32_t>(area.y0); y < bottom; y++) {
    for (auto x = static_cast<std::int32_t>(area.x0); x < right; x++) {
      const test::Rgba8 pixel =
          image.at(x - static_cast<std::int32_t>(bounds.x0),
                   y - static_cast<std::int32_t>(bounds.y0));
      const auto* const name = std::ranges::find_if(
          names,
          [&pixel](const auto& each) { return is_near(pixel, each.second); });
      const bool in_content = x >= 0 && y >= 0 && x < 300 && y < 200;
      const bool gray = pixel.r == pixel.g && pixel.g == pixel.b;
      const auto shade = [&pixel](int from, int to) {
        const int blue = pixel.b;
        return blue >= from && blue <= to;
      };
      if (name == names.end() && gray && shade(0xB8, 0xF0)) {
        rows += '~';
      } else if (name == names.end() && pixel.b > pixel.r + 60 &&
                 shade(0x89, 0x98)) {
        rows += 'a';
      } else if (name == names.end()) {
        rows += '?';
      } else {
        rows += in_content && name->second == outside ? '_' : name->first;
      }
    }
    rows += '\n';
  }
  return rows;
}

TEST(Kde2WindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the corners and edges of the frame of a window with the
  //   focus, rendered, with the end of the title and the buttons.
  // Success criteria: the pixels of the original: a black line without the
  //   pixels in the corners; the gradient in the accent, which runs down for 21
  //   pixels beside the content; a dark line before the three buttons; a thick
  //   lower edge with two darker ends; the content is left untouched.
  // Why it matters: the frame tells the active window, and drawing into the
  //   content would cover the application.
  const auto frame = make_frame(WindowLook::titled);
  frame->set_title("");
  const test::Image image = drawn(*frame);
  EXPECT_EQ(pattern(image, *frame, {-4, -20, 2, 0}),
            ".#####\n"
            "#GGGGG\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gaaaa\n"
            "#Gtxxx\n");
  EXPECT_EQ(pattern(image, *frame, {-4, 18, 2, 26}),
            "#Gtx__\n"
            "#Gtx__\n"
            "#Gtx__\n"
            "#G#x__\n"
            "##~x__\n"
            "#W~x__\n"
            "#W~x__\n"
            "#W~x__\n");
  EXPECT_EQ(pattern(image, *frame, {250, -20, 304, 0}),
            "#####################################################.\n"
            "sWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWx#\n"
            "s~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x#\n"
            "s~mmmmmmmmmmmmmmmWmmmmmmmmmmmmmmmWmmmmmmmmmmmmmmmW~~x#\n"
            "s~mxxxxxxxxxxxxxxWmxxxxxxxxxxxxxxWmxxxxxxxxxxxxxxW~~x#\n"
            "s~mxWWWWWWWWWWWmxWmxWWWWWWWWWWWmxWmxWWWWWWWWWWWmxW~~x#\n"
            "s~mxW~~~~~~~~~~mxWmxW~~~~~~~~~~mxWmxW~~~~~~~~~~mxW~~x#\n"
            "s~mxW~~~~~~~~~~mxWmxW~########~mxWmxW~~#~~~~#~~mxW~~x#\n"
            "s~mxW~~~~~~~~~~mxWmxW~########~mxWmxW~###~~###~mxW~~x#\n"
            "s~mxW~~~####~~~mxWmxW~##~~~~##~mxWmxW~~######~~mxW~~x#\n"
            "s~mxW~~~####~~~mxWmxW~##~~~~##~mxWmxW~~~####~~~mxW~~x#\n"
            "s~mxW~~~####~~~mxWmxW~##~~~~##~mxWmxW~~~####~~~mxW~~x#\n"
            "s~mxW~~~####~~~mxWmxW~##~~~~##~mxWmxW~~######~~mxW~~x#\n"
            "s~mxW~~~~~~~~~~mxWmxW~########~mxWmxW~###~~###~mxW~~x#\n"
            "s~mxW~~~~~~~~~~mxWmxW~########~mxWmxW~~#~~~~#~~mxW~~x#\n"
            "s~mxW~~~~~~~~~~mxWmxW~~~~~~~~~~mxWmxW~~~~~~~~~~mxW~~x#\n"
            "s~mxmmmmmmmmmmmmxWmxmmmmmmmmmmmmxWmxmmmmmmmmmmmmxW~~x#\n"
            "s~mxxxxxxxxxxxxxxWmxxxxxxxxxxxxxxWmxxxxxxxxxxxxxxW~~x#\n"
            "s~WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW~~x#\n"
            "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx~x#\n");
  EXPECT_EQ(pattern(image, *frame, {-4, 198, 20, 208}),
            "#W~x____________________\n"
            "#W~x____________________\n"
            "#W~xxxxxxxxxxxxxxxxxxxxx\n"
            "#WWWWWWWWWWWWWWWWWWWxWWW\n"
            "#WmmmmmmmmmmmmmmmmmmxW~~\n"
            "#WmmmmmmmmmmmmmmmmmmxW~~\n"
            "#WmmmmmmmmmmmmmmmmmmxW~~\n"
            "#WmmmmmmmmmmmmmmmmmmxW~~\n"
            "#xxxxxxxxxxxxxxxxxxxxxxx\n"
            ".#######################\n");
  EXPECT_EQ(pattern(image, *frame, {278, 198, 304, 208}),
            "______________________x~x#\n"
            "______________________x~x#\n"
            "xxxxxxxxxxxxxxxxxxxxxxx~x#\n"
            "WWWWxWWWWWWWWWWWWWWWWWWWx#\n"
            "~~~~xWmmmmmmmmmmmmmmmmmmx#\n"
            "~~~~xWmmmmmmmmmmmmmmmmmmx#\n"
            "~~~~xWmmmmmmmmmmmmmmmmmmx#\n"
            "~~~~xWmmmmmmmmmmmmmmmmmmx#\n"
            "xxxxxxxxxxxxxxxxxxxxxxxxx#\n"
            "#########################.\n");
}

TEST(Kde2WindowTest, IsPalerWithoutTheFocus) {
  // What is tested: the title bar, the tail beside the content, the buttons and
  //   the lower edge without the focus.
  // Success criteria: the pixels of the original: shades of the window's color
  //   in place of the accent, no dots, the whole lower edge as dark as its
  //   ends; the buttons stay.
  // Why it matters: among overlapping windows it shows which one gets the keys.
  const auto frame = make_frame(WindowLook::titled);
  frame->set_title("");
  const test::Image active = drawn(*frame);
  frame->set_focus(false);
  const test::Image image = drawn(*frame);
  EXPECT_EQ(pattern(image, *frame, {-4, 18, 2, 26}),
            "#Wmx__\n"
            "#Wmx__\n"
            "#Wmx__\n"
            "#W#x__\n"
            "##~x__\n"
            "#W~x__\n"
            "#W~x__\n"
            "#W~x__\n");
  EXPECT_EQ(pattern(image, *frame, {200, -20, 251, 0}),
            "###################################################\n"
            "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWx\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~x\n"
            "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx\n");
  EXPECT_EQ(pattern(image, *frame, {-4, 198, 22, 208}),
            "#W~x______________________\n"
            "#W~x______________________\n"
            "#W~xxxxxxxxxxxxxxxxxxxxxxx\n"
            "#WWWWWWWWWWWWWWWWWWWxWWWWW\n"
            "#WmmmmmmmmmmmmmmmmmmxWmmmm\n"
            "#WmmmmmmmmmmmmmmmmmmxWmmmm\n"
            "#WmmmmmmmmmmmmmmmmmmxWmmmm\n"
            "#WmmmmmmmmmmmmmmmmmmxWmmmm\n"
            "#xxxxxxxxxxxxxxxxxxxxxxxxx\n"
            ".#########################\n");
  EXPECT_EQ(pattern(image, *frame, {278, 198, 304, 208}),
            "______________________x~x#\n"
            "______________________x~x#\n"
            "xxxxxxxxxxxxxxxxxxxxxxx~x#\n"
            "WWWWxWWWWWWWWWWWWWWWWWWWx#\n"
            "mmmmxWmmmmmmmmmmmmmmmmmmx#\n"
            "mmmmxWmmmmmmmmmmmmmmmmmmx#\n"
            "mmmmxWmmmmmmmmmmmmmmmmmmx#\n"
            "mmmmxWmmmmmmmmmmmmmmmmmmx#\n"
            "xxxxxxxxxxxxxxxxxxxxxxxxx#\n"
            "#########################.\n");
  const gfx::Rect buttons{251, -20, 304, 0};
  EXPECT_EQ(pattern(image, *frame, buttons), pattern(active, *frame, buttons));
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

TEST(Kde2WindowTest, WritesTheTitleBeforeTheDots) {
  // What is tested: the place and the color of the title, short and too long
  //   for its bar, with and without the focus, with a font of known width; the
  //   dots after it.
  // Success criteria: at the left end, white on the accent, gray without the
  //   focus; a long one is cut and stays before the buttons; the dots begin 5
  //   after it, 3 apart in every fourth row, each with a dark one to its lower
  //   right, as in the original.
  // Why it matters: the title is how one finds a window; dots under it would
  //   make it hard to read.
  const SevenWideText text;
  constexpr float bar_right = 250;
  const look::Palette palette = kde2look::kde2_palette(false);
  const gfx::extension::Caps caps;
  for (const bool focus : {true, false}) {
    for (const std::string& title :
         {std::string("KDE"), std::string(200, 'x')}) {
      SCOPED_TRACE(testing::Message() << focus << ' ' << title.size());
      const auto frame = make_frame(WindowLook::titled);
      frame->set_focus(focus);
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
        EXPECT_EQ(run.origin.x, 2);
        EXPECT_LT(end, bar_right);
        EXPECT_LT(run.origin.y, 0);
        EXPECT_GT(run.origin.y, -17 + 9);
        EXPECT_NEAR(run.color.g, focus ? 1 : 128.0F / 255, 0.01F);
      }
      EXPECT_EQ(runs, 1);
    }
  }
  // without a title they begin 5 after the edge of the bar
  const auto frame = make_frame(WindowLook::titled);
  frame->set_title("");
  EXPECT_EQ(pattern(drawn(*frame), *frame, {1, -18, 11, -9}),
            "aaaaaaaaaa\n"
            "aaaaaaaaaa\n"
            "aaGaaGaaGa\n"
            "aaaDaaDaaD\n"
            "aaaaaaaaaa\n"
            "aaaaaaaaaa\n"
            "aaGaaGaaGa\n"
            "aaaDaaDaaD\n"
            "aaaaaaaaaa\n");
}

TEST(Kde2WindowTest, ButtonsAnswerToAPress) {
  // What is tested: the three buttons at rest, under the mouse and pressed.
  // Success criteria: the mouse changes nothing; pressed the light and the dark
  //   line change places and the sign is gray and a pixel to the lower right,
  //   as in the original; the other buttons stay as they are.
  // Why it matters: it is the only answer to the click.
  const std::vector<Region> buttons{Region::minimize_button,
                                    Region::zoom_button, Region::close_button};
  for (const Region button : buttons) {
    SCOPED_TRACE(static_cast<int>(button));
    const auto frame = make_frame(WindowLook::titled);
    const test::Image rest = drawn(*frame);
    frame->set_hover(button);
    const gfx::Rect area = frame->button_rect(button);
    EXPECT_EQ(pattern(drawn(*frame), *frame, area),
              pattern(rest, *frame, area));
    frame->set_pressed(button, true);
    const test::Image held = drawn(*frame);
    if (button == Region::close_button) {
      EXPECT_EQ(pattern(held, *frame, area),
                "mmmmmmmmmmmmmmmW\n"
                "mxxxxxxxxxxxxxxW\n"
                "mxmmmmmmmmmmmWxW\n"
                "mxm~~~~~~~~~~WxW\n"
                "mxm~~~~~~~~~~WxW\n"
                "mxm~~~.~~~~.~WxW\n"
                "mxm~~...~~...WxW\n"
                "mxm~~~......~WxW\n"
                "mxm~~~~....~~WxW\n"
                "mxm~~~~....~~WxW\n"
                "mxm~~~......~WxW\n"
                "mxm~~...~~...WxW\n"
                "mxm~~~.~~~~.~WxW\n"
                "mxWWWWWWWWWWWWxW\n"
                "mxxxxxxxxxxxxxxW\n"
                "WWWWWWWWWWWWWWWW\n");
    } else {
      EXPECT_NE(pattern(held, *frame, area), pattern(rest, *frame, area));
    }
    for (const Region other : buttons) {
      if (other != button) {
        const gfx::Rect beside = frame->button_rect(other);
        EXPECT_EQ(pattern(held, *frame, beside), pattern(rest, *frame, beside));
      }
    }
  }
}

}  // namespace
