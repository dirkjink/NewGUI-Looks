// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libraleighlook/raleigh_look.hpp>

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
  auto frame = raleighlook::create_raleigh_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Raleigh");
  return frame;
}

TEST(RaleighWindowTest, PutsItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: from the right end close, maximize and
  //   minimize, 16 x 16, 18 from each other, 3 from the window's edge and 1
  //   from the upper one; a frame of 4 and a bar of 19.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-4, -19, 304, 204}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{285, -18, 301, -2}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{267, -18, 283, -2}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{249, -18, 265, -2}));
  EXPECT_EQ(frame->region_at({254, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({272, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({293, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(RaleighWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be closed.
  // Success criteria: it has no such button, and maximize takes its place.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{285, -18, 301, -2}));
}

TEST(RaleighWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the frame but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-4, -4, 304, 204}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(RaleighWindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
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
  EXPECT_EQ(region_at({295, -18.5F}), Region::right_top_corner);
  EXPECT_EQ(region_at({260, -18.5F}), Region::top_border);
  EXPECT_EQ(region_at({-1, 100}), Region::left_border);
  EXPECT_EQ(region_at({303, 100}), Region::right_border);
  EXPECT_EQ(region_at({150, 203}), Region::bottom_border);
  EXPECT_EQ(region_at({-1, 195}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({290, 201}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({303, 203}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({301, 190}), Region::right_bottom_corner);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
}

// The names of the measured colors in the patterns below; '_' is the content,
// which the frame must leave as it was, '.' what is outside the window.
constexpr std::uint32_t outside = 0x808080;
constexpr std::array<std::pair<char, std::uint32_t>, 12> names{
    {{'.', outside},
     {'#', 0x000000},
     {'W', 0xFFFFFF},
     {'p', 0xDCDAD5},
     {'d', 0x9E9A91},
     {'F', 0x4B6983},
     {'f', 0x435E76},
     {'D', 0x1E2A34},
     {'c', 0x6E6D6A},
     {'l', 0x9A9995},
     {'r', 0xB0AFAB},
     {'s', 0xC6C4C0}}};

test::Image drawn(look::WindowDecorator& frame) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  const look::Palette palette = raleighlook::raleigh_palette(false);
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

TEST(RaleighWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the corners of the frame of a window with the focus,
  //   rendered, with both ends of the title's box.
  // Success criteria: pixel by pixel the measured ones: a black line; in it a
  //   white one above and at the left and a dark one below and at the right; a
  //   box in the accent, 15 high, with a darker line and rows in turns a bit
  //   darker, which ends 2 pixels before the buttons; the content is left
  //   untouched.
  // Why it matters: the frame tells the active window, and drawing into the
  //   content would cover the application.
  const auto frame = make_frame(WindowLook::titled);
  frame->set_title("");
  const test::Image image = drawn(*frame);
  EXPECT_EQ(pattern(image, *frame, {-4, -19, 12, 0}),
            "################\n"
            "#WWWWWWWWWWWWWWW\n"
            "#WpcDDDDDDDDDDDD\n"
            "#WpDffffffffffff\n"
            "#WpDFFFFFFFFFFFF\n"
            "#WpDffffffffffff\n"
            "#WpDFFFFFFFFFFFF\n"
            "#WpDffffffffffff\n"
            "#WpDFFFFFFFFFFFF\n"
            "#WpDffffffffffff\n"
            "#WpDFFFFFFFFFFFF\n"
            "#WpDffffffffffff\n"
            "#WpDFFFFFFFFFFFF\n"
            "#WpDffffffffffff\n"
            "#WpDFFFFFFFFFFFF\n"
            "#WpDffffffffffff\n"
            "#WpcDDDDDDDDDDDD\n"
            "#Wpppppppppppppp\n"
            "#Wpppppppppppppp\n");
  EXPECT_EQ(pattern(image, *frame, {242, -19, 249, 0}),
            "#######\n"
            "WWWWWWW\n"
            "DDDDcpp\n"
            "ffffDpp\n"
            "FFFFDpp\n"
            "ffffDpp\n"
            "FFFFDpp\n"
            "ffffDpp\n"
            "FFFFDpp\n"
            "ffffDpp\n"
            "FFFFDpp\n"
            "ffffDpp\n"
            "FFFFDpp\n"
            "ffffDpp\n"
            "FFFFDpp\n"
            "ffffDpp\n"
            "DDDDcpp\n"
            "ppppppp\n"
            "ppppppp\n");
  EXPECT_EQ(pattern(image, *frame, {294, 194, 304, 204}),
            "______ppd#\n"
            "______ppd#\n"
            "______ppd#\n"
            "______ppd#\n"
            "______ppd#\n"
            "______ppd#\n"
            "ppppppppd#\n"
            "ppppppppd#\n"
            "ddddddddd#\n"
            "##########\n");
  EXPECT_EQ(pattern(image, *frame, {-4, 194, 6, 204}),
            "#Wpp______\n"
            "#Wpp______\n"
            "#Wpp______\n"
            "#Wpp______\n"
            "#Wpp______\n"
            "#Wpp______\n"
            "#Wpppppppp\n"
            "#Wpppppppp\n"
            "#pdddddddd\n"
            "##########\n");
  // beside the last button
  EXPECT_EQ(pattern(image, *frame, {301, -19, 304, -16}),
            "###\n"
            "Wp#\n"
            "pd#\n");
}

TEST(RaleighWindowTest, IsPalerWithoutTheFocus) {
  // What is tested: the box of the title, the border and the signs without the
  //   focus.
  // Success criteria: the measured pixels: the box has shades of the window's
  //   color; the border and the black signs stay.
  // Why it matters: among overlapping windows it shows which one gets the keys.
  const auto frame = make_frame(WindowLook::titled);
  frame->set_title("");
  const test::Image active = drawn(*frame);
  frame->set_focus(false);
  const test::Image image = drawn(*frame);
  EXPECT_EQ(pattern(image, *frame, {-4, -19, 12, 0}),
            "################\n"
            "#WWWWWWWWWWWWWWW\n"
            "#Wprllllllllllll\n"
            "#Wplrrrrrrrrrrrr\n"
            "#Wplssssssssssss\n"
            "#Wplrrrrrrrrrrrr\n"
            "#Wplssssssssssss\n"
            "#Wplrrrrrrrrrrrr\n"
            "#Wplssssssssssss\n"
            "#Wplrrrrrrrrrrrr\n"
            "#Wplssssssssssss\n"
            "#Wplrrrrrrrrrrrr\n"
            "#Wplssssssssssss\n"
            "#Wplrrrrrrrrrrrr\n"
            "#Wplssssssssssss\n"
            "#Wplrrrrrrrrrrrr\n"
            "#Wprllllllllllll\n"
            "#Wpppppppppppppp\n"
            "#Wpppppppppppppp\n");
  EXPECT_EQ(pattern(image, *frame, {242, -19, 249, 0}),
            "#######\n"
            "WWWWWWW\n"
            "llllrpp\n"
            "rrrrlpp\n"
            "sssslpp\n"
            "rrrrlpp\n"
            "sssslpp\n"
            "rrrrlpp\n"
            "sssslpp\n"
            "rrrrlpp\n"
            "sssslpp\n"
            "rrrrlpp\n"
            "sssslpp\n"
            "rrrrlpp\n"
            "sssslpp\n"
            "rrrrlpp\n"
            "llllrpp\n"
            "ppppppp\n"
            "ppppppp\n");
  for (const gfx::Rect& area :
       {gfx::Rect{249, -19, 304, 0}, gfx::Rect{-4, 194, 304, 204}}) {
    EXPECT_EQ(pattern(image, *frame, area), pattern(active, *frame, area));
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

TEST(RaleighWindowTest, WritesTheTitleInTheMiddleOfItsBox) {
  // What is tested: the place and the color of the title, short and too long
  //   for its box, with and without the focus, with a font of known width.
  // Success criteria: white on the accent, dark gray without the focus; as far
  //   from one end of the box as from the other, within 1; a long one is cut
  //   and stays in the box.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  // the box begins 3 right of the frame's edge and ends 2 left of the buttons
  constexpr float box_left = -1;
  constexpr float box_right = 247;
  const look::Palette palette = raleighlook::raleigh_palette(false);
  const gfx::extension::Caps caps;
  for (const bool focus : {true, false}) {
    for (const std::string& title :
         {std::string("Raleigh"), std::string(200, 'x')}) {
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
        EXPECT_NEAR(run.origin.x - box_left, box_right - end, 1);
        EXPECT_GT(run.origin.x, box_left + 2);
        EXPECT_LT(end, box_right - 2);
        EXPECT_LT(run.origin.y, 0);
        EXPECT_GT(run.origin.y, -17 + 9);
        EXPECT_NEAR(run.color.g, focus ? 1 : 77.0F / 255, 0.01F);
      }
      EXPECT_EQ(runs, 1);
    }
  }
}

TEST(RaleighWindowTest, ButtonsAnswerToAPress) {
  // What is tested: the three buttons at rest, under the mouse and pressed.
  // Success criteria: the measured black pixels of each sign, and no box; the
  //   mouse changes nothing; pressed a sunk and darker box around the sign, and
  //   the other buttons stay as they are.
  // Why it matters: the box is the only answer to the click, the sign is what
  //   tells the buttons apart.
  struct Button {
    Region region;
    std::string sign;
  };
  const std::vector<Button> buttons{{.region = Region::minimize_button,
                                     .sign = "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "...##########...\n"
                                             "...##########...\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"},
                                    {.region = Region::zoom_button,
                                     .sign = "................\n"
                                             "................\n"
                                             "................\n"
                                             "...##########...\n"
                                             "...##########...\n"
                                             "...#........#...\n"
                                             "...#........#...\n"
                                             "...#........#...\n"
                                             "...#........#...\n"
                                             "...#........#...\n"
                                             "...#........#...\n"
                                             "...#........#...\n"
                                             "...##########...\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"},
                                    {.region = Region::close_button,
                                     .sign = "................\n"
                                             "................\n"
                                             "................\n"
                                             "...##......##...\n"
                                             "...###....###...\n"
                                             "....###..###....\n"
                                             ".....######.....\n"
                                             "......####......\n"
                                             "......####......\n"
                                             ".....######.....\n"
                                             "....###..###....\n"
                                             "...###....###...\n"
                                             "...##......##...\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"}};
  // what is black, and '.' for the rest
  const auto black_of = [](std::string rows) {
    std::ranges::replace_if(
        rows, [](char each) { return each != '#' && each != '\n'; }, '.');
    return rows;
  };
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect area = frame->button_rect(button.region);
    const gfx::Rect upper{area.x0, area.y0 + 1, area.x1, area.y0 + 3};
    const gfx::Rect lower{area.x0, area.y1 - 1, area.x1, area.y1};
    const std::string rest = pattern(drawn(*frame), *frame, area);
    EXPECT_EQ(black_of(rest), button.sign);
    EXPECT_EQ(pattern(drawn(*frame), *frame, upper),
              "pppppppppppppppp\npppppppppppppppp\n");
    frame->set_hover(button.region);
    EXPECT_EQ(pattern(drawn(*frame), *frame, area), rest);
    std::vector<std::string> others;
    others.reserve(buttons.size());
    for (const Button& other : buttons) {
      others.push_back(
          pattern(drawn(*frame), *frame, frame->button_rect(other.region)));
    }
    frame->set_pressed(button.region, true);
    const test::Image held = drawn(*frame);
    EXPECT_EQ(black_of(pattern(held, *frame, area)), button.sign);
    EXPECT_EQ(pattern(held, *frame, upper),
              "dssssssssssssssW\ndssssssssssssssW\n");
    EXPECT_EQ(pattern(held, *frame, lower), "pWWWWWWWWWWWWWWW\n");
    for (std::size_t i = 0; i < buttons.size(); i++) {
      if (buttons.at(i).region != button.region) {
        EXPECT_EQ(
            pattern(held, *frame, frame->button_rect(buttons.at(i).region)),
            others.at(i));
      }
    }
  }
}

}  // namespace
