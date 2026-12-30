// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmistlook/mist_look.hpp>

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
  auto frame = mistlook::create_mist_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Mist");
  return frame;
}

TEST(MistWindowTest, PutsItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: from the right end close, maximize and
  //   minimize, 17 x 17, 19 from each other, 2 from the window's edge and 1
  //   from the upper one; a frame of 1, 5 below, and a bar of 19.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-1, -19, 301, 205}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{282, -18, 299, -1}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{263, -18, 280, -1}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{244, -18, 261, -1}));
  EXPECT_EQ(frame->region_at({254, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({272, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({293, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(MistWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be closed.
  // Success criteria: it has no such button, and maximize takes its place.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{282, -18, 299, -1}));
}

TEST(MistWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the frame but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-1, -1, 301, 205}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(MistWindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one, of a very narrow one without a title bar and of one
  //   that is not resizable.
  // Success criteria: every point of the frame resizes, by the corner within 20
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
  // Without buttons, the frame is as narrow as the content: narrower than the
  // bar below it is high.
  const auto narrow = make_frame(WindowLook::bordered);
  narrow->set_content_size({0, 9});
  EXPECT_FALSE(narrow->resize_areas().empty());
  for (const look::WindowDecorator::ResizeArea& area : narrow->resize_areas()) {
    EXPECT_TRUE(area.rect.is_empty() || narrow->bounds().contains(area.rect));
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
  EXPECT_EQ(region_at({-0.5F, -18}), Region::left_top_corner);
  EXPECT_EQ(region_at({12, -18}), Region::left_top_corner);
  EXPECT_EQ(region_at({-0.5F, -10}), Region::left_top_corner);
  EXPECT_EQ(region_at({150, -18}), Region::top_border);
  EXPECT_EQ(region_at({295, -18.5F}), Region::right_top_corner);
  EXPECT_EQ(region_at({260, -18.5F}), Region::top_border);
  EXPECT_EQ(region_at({-0.5F, 100}), Region::left_border);
  EXPECT_EQ(region_at({300.5F, 100}), Region::right_border);
  EXPECT_EQ(region_at({150, 203}), Region::bottom_border);
  EXPECT_EQ(region_at({-0.5F, 195}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({290, 201}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({300.5F, 203}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({300.5F, 190}), Region::right_bottom_corner);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
}

// The names of the measured colors in the patterns below; '_' is the content,
// which the frame must leave as it was, '.' what is outside the window.
constexpr std::uint32_t outside = 0x808080;
constexpr std::array<std::pair<char, std::uint32_t>, 14> names{
    {{'.', outside},
     {'#', 0x000000},
     {'W', 0xFFFFFF},
     {'p', 0xEAEAEA},
     {'t', 0x888888},
     {'F', 0x4A5E7D},
     {'l', 0x6E7E97},
     {'L', 0x8B98AC},
     {'k', 0x3B4B64},
     {'m', 0x586579},
     {'K', 0x2F3C50},
     {'V', 0x808EA4},
     {'v', 0x99A4B6},
     {'w', 0x758192}}};

test::Image drawn(look::WindowDecorator& frame) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  const look::Palette palette = mistlook::mist_palette(false);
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
  constexpr int tolerance = 2;
  const auto channel = [color](unsigned shift) {
    return static_cast<int>((color >> shift) & 0xFFU);
  };
  return std::abs(pixel.r - channel(16)) <= tolerance &&
         std::abs(pixel.g - channel(8)) <= tolerance &&
         std::abs(pixel.b - channel(0)) <= tolerance;
}

// The pixels of \a area, counted from the content of \a frame, by the names of
// their colors; '?' for any other color.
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
      if (name == names.end()) {
        rows += '?';
      } else {
        rows += in_content && name->second == outside ? '_' : name->first;
      }
    }
    rows += '\n';
  }
  return rows;
}

TEST(MistWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the corners of the frame of a window with the focus,
  //   rendered, without a title.
  // Success criteria: the pixels of the original: black lines around the window
  //   and on both sides of the content; the title bar in the accent with a line
  //   of light above and at the left and one of shade below and at the right;
  //   the content is left untouched.
  // Why it matters: the frame tells the active window, and drawing into the
  //   content would cover the application.
  const auto frame = make_frame(WindowLook::titled);
  frame->set_title("");
  const test::Image image = drawn(*frame);
  // the first columns of the bar, before the original's button for the menu
  EXPECT_EQ(pattern(image, *frame, {-1, -19, 3, 0}),
            "####\n"
            "#Lll\n"
            "#lFF\n"
            "#lFF\n"
            "#lFF\n"
            "#lFF\n"
            "#lFF\n"
            "#lFF\n"
            "#lFF\n"
            "#lFF\n"
            "#lFF\n"
            "#lFF\n"
            "#lFF\n"
            "#lFF\n"
            "#lFF\n"
            "#lFF\n"
            "#lFF\n"
            "#mkk\n"
            "####\n");
  EXPECT_EQ(pattern(image, *frame, {297, -19, 301, 0}),
            "####\n"
            "llm#\n"
            "FFk#\n"
            "FFk#\n"
            "FFk#\n"
            "FFk#\n"
            "FFk#\n"
            "FFk#\n"
            "FFk#\n"
            "FFk#\n"
            "FFk#\n"
            "FFk#\n"
            "FFk#\n"
            "FFk#\n"
            "FFk#\n"
            "FFk#\n"
            "FFk#\n"
            "kkK#\n"
            "####\n");
  EXPECT_EQ(pattern(image, *frame, {-1, 200, 3, 205}),
            "####\n"
            "#ppp\n"
            "#ppp\n"
            "#ppp\n"
            "####\n");
  EXPECT_EQ(pattern(image, *frame, {297, 200, 301, 205}),
            "####\n"
            "ppp#\n"
            "ppp#\n"
            "ppp#\n"
            "####\n");
  EXPECT_EQ(pattern(image, *frame, {-1, 198, 2, 200}), "#__\n#__\n");
  EXPECT_EQ(pattern(image, *frame, {298, 198, 301, 200}), "__#\n__#\n");
}

TEST(MistWindowTest, IsPlainWithoutTheFocus) {
  // What is tested: the frame and the buttons of a window without the focus.
  // Success criteria: the pixels of the original: a black line around a border
  //   and a title bar in the color of windows, without any other line; the
  //   signs are gray.
  // Why it matters: among overlapping windows it shows which one gets the keys.
  const auto frame = make_frame(WindowLook::titled);
  frame->set_title("");
  frame->set_focus(false);
  const test::Image image = drawn(*frame);
  EXPECT_EQ(pattern(image, *frame, {-1, -19, 5, 0}),
            "######\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n");
  EXPECT_EQ(pattern(image, *frame, {239, -19, 301, 0}),
            "##############################################################\n"
            "ppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppp#\n"
            "ppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppp#\n"
            "ppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppp#\n"
            "ppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppp#\n"
            "pppppppppppppppppppppppppppptttttttttppppppppppttpppppttppppp#\n"
            "pppppppppppppppppppppppppppptttttttttpppppppppptttppptttppppp#\n"
            "pppppppppppppppppppppppppppptppppppptppppppppppptttptttpppppp#\n"
            "pppppppppppppppppppppppppppptppppppptpppppppppppptttttppppppp#\n"
            "pppppppppppppppppppppppppppptppppppptppppppppppppptttpppppppp#\n"
            "pppppppppppppppppppppppppppptppppppptpppppppppppptttttppppppp#\n"
            "pppppppppppppppppppppppppppptppppppptppppppppppptttptttpppppp#\n"
            "ppppppppptttttttttpppppppppptppppppptpppppppppptttppptttppppp#\n"
            "ppppppppptttttttttpppppppppptttttttttppppppppppttpppppttppppp#\n"
            "ppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppp#\n"
            "ppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppp#\n"
            "ppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppp#\n"
            "ppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppp#\n"
            "ppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppp#\n");
  EXPECT_EQ(pattern(image, *frame, {-1, 200, 5, 205}),
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "#ppppp\n"
            "######\n");
  EXPECT_EQ(pattern(image, *frame, {297, 200, 301, 205}),
            "ppp#\n"
            "ppp#\n"
            "ppp#\n"
            "ppp#\n"
            "####\n");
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

TEST(MistWindowTest, WritesTheTitleAtTheLeft) {
  // What is tested: the place and the color of the title, short and too long
  //   for the bar, with and without the focus, with a font of known width.
  // Success criteria: white on the accent, black without the focus; 5 from the
  //   window's edge; a long one is cut and ends before the buttons.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  constexpr float first_button = 244;
  const look::Palette palette = mistlook::mist_palette(false);
  const gfx::extension::Caps caps;
  for (const bool focus : {true, false}) {
    for (const std::string& title :
         {std::string("Mist"), std::string(200, 'x')}) {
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
        EXPECT_FLOAT_EQ(run.origin.x, 4);
        EXPECT_LT(end, first_button);
        EXPECT_LT(run.origin.y, 0);
        EXPECT_GT(run.origin.y, -17 + 9);
        EXPECT_NEAR(run.color.g, focus ? 1 : 0, 0.01F);
      }
      EXPECT_EQ(runs, 1);
    }
  }
}

TEST(MistWindowTest, ButtonsAnswerToTheMouse) {
  // What is tested: the three buttons at rest, under the mouse and pressed.
  // Success criteria: the pixels of the original: white signs; under the mouse
  //   the button is lighter over the whole height of the bar; pressed its sign
  //   turns gray; the other buttons stay as they are.
  // Why it matters: it is the only answer to the click, the sign is what tells
  //   the buttons apart.
  struct Button {
    Region region;
    std::string rest;
    std::string hover;
    std::string pressed;
  };
  const std::vector<Button> buttons{{.region = Region::minimize_button,
                                     .rest = "lllllllllllllllll\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFWWWWWWWWWFFFF\n"
                                             "FFFFWWWWWWWWWFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "kkkkkkkkkkkkkkkkk\n",
                                     .hover = "vvvvvvvvvvvvvvvvv\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVWWWWWWWWWVVVV\n"
                                              "VVVVWWWWWWWWWVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "wwwwwwwwwwwwwwwww\n",
                                     .pressed = "lllllllllllllllll\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFtttttttttFFFF\n"
                                                "FFFFtttttttttFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "kkkkkkkkkkkkkkkkk\n"},
                                    {.region = Region::zoom_button,
                                     .rest = "lllllllllllllllll\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFWWWWWWWWWFFFF\n"
                                             "FFFFWWWWWWWWWFFFF\n"
                                             "FFFFWFFFFFFFWFFFF\n"
                                             "FFFFWFFFFFFFWFFFF\n"
                                             "FFFFWFFFFFFFWFFFF\n"
                                             "FFFFWFFFFFFFWFFFF\n"
                                             "FFFFWFFFFFFFWFFFF\n"
                                             "FFFFWFFFFFFFWFFFF\n"
                                             "FFFFWWWWWWWWWFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "kkkkkkkkkkkkkkkkk\n",
                                     .hover = "vvvvvvvvvvvvvvvvv\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVWWWWWWWWWVVVV\n"
                                              "VVVVWWWWWWWWWVVVV\n"
                                              "VVVVWVVVVVVVWVVVV\n"
                                              "VVVVWVVVVVVVWVVVV\n"
                                              "VVVVWVVVVVVVWVVVV\n"
                                              "VVVVWVVVVVVVWVVVV\n"
                                              "VVVVWVVVVVVVWVVVV\n"
                                              "VVVVWVVVVVVVWVVVV\n"
                                              "VVVVWWWWWWWWWVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "wwwwwwwwwwwwwwwww\n",
                                     .pressed = "lllllllllllllllll\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFtttttttttFFFF\n"
                                                "FFFFtttttttttFFFF\n"
                                                "FFFFtFFFFFFFtFFFF\n"
                                                "FFFFtFFFFFFFtFFFF\n"
                                                "FFFFtFFFFFFFtFFFF\n"
                                                "FFFFtFFFFFFFtFFFF\n"
                                                "FFFFtFFFFFFFtFFFF\n"
                                                "FFFFtFFFFFFFtFFFF\n"
                                                "FFFFtttttttttFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "kkkkkkkkkkkkkkkkk\n"},
                                    {.region = Region::close_button,
                                     .rest = "lllllllllllllllll\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFWWFFFFFWWFFFF\n"
                                             "FFFFWWWFFFWWWFFFF\n"
                                             "FFFFFWWWFWWWFFFFF\n"
                                             "FFFFFFWWWWWFFFFFF\n"
                                             "FFFFFFFWWWFFFFFFF\n"
                                             "FFFFFFWWWWWFFFFFF\n"
                                             "FFFFFWWWFWWWFFFFF\n"
                                             "FFFFWWWFFFWWWFFFF\n"
                                             "FFFFWWFFFFFWWFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "FFFFFFFFFFFFFFFFF\n"
                                             "kkkkkkkkkkkkkkkkk\n",
                                     .hover = "vvvvvvvvvvvvvvvvv\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVWWVVVVVWWVVVV\n"
                                              "VVVVWWWVVVWWWVVVV\n"
                                              "VVVVVWWWVWWWVVVVV\n"
                                              "VVVVVVWWWWWVVVVVV\n"
                                              "VVVVVVVWWWVVVVVVV\n"
                                              "VVVVVVWWWWWVVVVVV\n"
                                              "VVVVVWWWVWWWVVVVV\n"
                                              "VVVVWWWVVVWWWVVVV\n"
                                              "VVVVWWVVVVVWWVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "VVVVVVVVVVVVVVVVV\n"
                                              "wwwwwwwwwwwwwwwww\n",
                                     .pressed = "lllllllllllllllll\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFttFFFFFttFFFF\n"
                                                "FFFFtttFFFtttFFFF\n"
                                                "FFFFFtttFtttFFFFF\n"
                                                "FFFFFFtttttFFFFFF\n"
                                                "FFFFFFFtttFFFFFFF\n"
                                                "FFFFFFtttttFFFFFF\n"
                                                "FFFFFtttFtttFFFFF\n"
                                                "FFFFtttFFFtttFFFF\n"
                                                "FFFFttFFFFFttFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "FFFFFFFFFFFFFFFFF\n"
                                                "kkkkkkkkkkkkkkkkk\n"}};
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    const auto check = [&](const std::string& expected) {
      const test::Image image = drawn(*frame);
      for (const Button& each : buttons) {
        EXPECT_EQ(pattern(image, *frame, frame->button_rect(each.region)),
                  each.region == button.region ? expected : each.rest);
      }
    };
    check(button.rest);
    frame->set_hover(button.region);
    check(button.hover);
    frame->set_pressed(button.region, true);
    check(button.pressed);
  }
}

}  // namespace
