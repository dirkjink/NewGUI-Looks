// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libicewmlook/icewm_look.hpp>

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
  auto frame = icewmlook::create_icewm_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("IceWM");
  return frame;
}

TEST(IceWMWindowTest, PutsItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: from the right end close, maximize and
  //   minimize, 20 x 20, side by side up to the frame; a frame of 4 around it
  //   all and a title bar of 20.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-4, -24, 304, 204}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -20, 300, 0}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{280, -20, 300, 0}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{260, -20, 280, 0}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{240, -20, 260, 0}));
  EXPECT_EQ(frame->region_at({250, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({270, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({290, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(IceWMWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be closed.
  // Success criteria: it has no such button, and maximize takes its place.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{280, -20, 300, 0}));
}

TEST(IceWMWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the frame of a dialog, 2 wide, but
  // no
  //   title bar and no buttons; a floating one has that frame and a title bar;
  //   one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-2, -2, 302, 202}));
  EXPECT_EQ(make_frame(WindowLook::floating)->bounds(),
            (gfx::Rect{-2, -22, 302, 202}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(IceWMWindowTest, ResizesByItsFrame) {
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
  EXPECT_EQ(region_at({-3, -23}), Region::left_top_corner);
  EXPECT_EQ(region_at({12, -22}), Region::left_top_corner);
  EXPECT_EQ(region_at({-3, -10}), Region::left_top_corner);
  EXPECT_EQ(region_at({150, -22}), Region::top_border);
  EXPECT_EQ(region_at({295, -22}), Region::right_top_corner);
  EXPECT_EQ(region_at({302, -10}), Region::right_top_corner);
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
constexpr std::uint32_t outside = 0x404040;
constexpr std::array<std::pair<char, std::uint32_t>, 8> names{
    {{'.', outside},
     {'#', 0x000000},
     {'W', 0xFFFFFF},
     {'F', 0xC1B9AF},
     {'k', 0xFFF7EA},
     {'K', 0x817B75},
     {'g', 0xC2C2C2},
     {'G', 0x818181}}};

// The rows of the title bar, as measured: with the focus, without it, and
// around the sign of a button under the mouse
using Rows = std::array<std::uint32_t, 20>;
constexpr Rows title_rows{0xFFFFFF, 0xFFFFFF, 0xFDFBFA, 0xFBF8F5, 0xF9F5F0,
                          0xF7F2EB, 0xF5EEE6, 0xF3EBE1, 0xF1E8DC, 0xEFE5D7,
                          0xEEE1D2, 0xECDECE, 0xEADBC9, 0xE8D8C4, 0xE6D5BF,
                          0xE4D1BA, 0xE2CEB5, 0xE0CBB0, 0xDEC8AB, 0xDDC5A7};
constexpr Rows dim_rows{0xFFFFFF, 0xFFFFFF, 0xFBFBFB, 0xF8F8F8, 0xF4F4F4,
                        0xF1F1F1, 0xEDEDED, 0xEAEAEA, 0xE6E6E6, 0xE3E3E3,
                        0xE0E0E0, 0xDDDDDD, 0xD9D9D9, 0xD6D6D6, 0xD2D2D2,
                        0xCFCFCF, 0xCBCBCB, 0xC8C8C8, 0xC4C4C4, 0xC2C2C2};
constexpr Rows hot_rows{0xFFFFFF, 0xFFFFFF, 0xFEFDFC, 0xFDFBFA, 0xFCFAF7,
                        0xFBF8F5, 0xFAF6F2, 0xF9F5F0, 0xF8F3EE, 0xF7F2EB,
                        0xF6F0E9, 0xF5EEE6, 0xF4EDE4, 0xF3EBE2, 0xF2EADF,
                        0xF1E8DD, 0xF0E6DA, 0xEFE5D8, 0xEEE3D5, 0xEEE2D3};
// Those of the box around the sign of a button, at rest and under the mouse
constexpr Rows box_rows{0xFFFFFF, 0xDDC5A7, 0xDDC5A7, 0xDFC8AC, 0xE1CCB1,
                        0xE3CFB7, 0xE5D3BD, 0xE7D7C2, 0xE9DAC7, 0xEBDECD,
                        0xEEE1D2, 0xF0E5D8, 0xF2E9DE, 0xF4ECE3, 0xF6F0E8,
                        0xF8F4EE, 0xFAF7F4, 0xFCFBF9, 0xFFFFFF, 0xDDC5A7};
constexpr Rows hot_box_rows{0xFFFFFF, 0xEEE2D3, 0xEEE2D3, 0xEFE3D5, 0xF0E5D8,
                            0xF1E7DB, 0xF2E9DE, 0xF3EBE0, 0xF4ECE3, 0xF5EEE6,
                            0xF6F0E8, 0xF7F2EB, 0xF8F4EE, 0xF9F5F1, 0xFAF7F3,
                            0xFBF9F6, 0xFCFBF9, 0xFDFDFC, 0xFFFFFF, 0xEEE2D3};

test::Image drawn(look::WindowDecorator& frame) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  const look::Palette palette = icewmlook::icewm_palette(false);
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

bool is_near(const test::Rgba8& pixel, std::uint32_t color) {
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

// The pixels of a button: '#' black, 't' gray, 'a' the color \a around has for
// the row, 'b' the one \a box has; '?' for any other color.
std::string shape(const test::Image& image, const look::WindowDecorator& frame,
                  Region button, const Rows& around, const Rows& box) {
  const auto left = static_cast<std::int32_t>(frame.button_rect(button).x0);
  std::string rows;
  for (std::int32_t y = 0; y < 20; y++) {
    const std::array<std::pair<char, std::uint32_t>, 4> colors{
        {{'#', 0x000000},
         {'t', 0x7F7F7F},
         {'a', around.at(static_cast<std::size_t>(y))},
         {'b', box.at(static_cast<std::size_t>(y))}}};
    for (std::int32_t x = 0; x < 20; x++) {
      const test::Rgba8 pixel = pixel_at(image, frame, left + x, y - 20);
      const auto* const name = std::ranges::find_if(
          colors,
          [&pixel](const auto& each) { return is_near(pixel, each.second); });
      rows += name == colors.end() ? '?' : name->first;
    }
    rows += '\n';
  }
  return rows;
}

// The pixels of \a area, counted from the content of \a frame, by the names of
// their colors; '?' for any other color.
std::string pattern(const test::Image& image,
                    const look::WindowDecorator& frame, const gfx::Rect& area) {
  std::string rows;
  const auto right = static_cast<std::int32_t>(area.x1);
  const auto bottom = static_cast<std::int32_t>(area.y1);
  for (auto y = static_cast<std::int32_t>(area.y0); y < bottom; y++) {
    for (auto x = static_cast<std::int32_t>(area.x0); x < right; x++) {
      const test::Rgba8 pixel = pixel_at(image, frame, x, y);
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

TEST(IceWMWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the corners of the frame of a window with the focus,
  //   rendered, and the rows of its title bar.
  // Success criteria: pixel by pixel the measured ones: the edges of a button
  // in
  //   the accent, 4 wide; a title bar that gets from white to sand; the content
  //   is left untouched.
  // Why it matters: the frame tells the active window, and drawing into the
  //   content would cover the application.
  const auto frame = make_frame(WindowLook::titled);
  frame->set_title("");
  const test::Image image = drawn(*frame);
  EXPECT_EQ(pattern(image, *frame, {-4, -24, 6, -18}),
            "kkkkkkkkkk\n"
            "kFFFFFFFFF\n"
            "kFFFFFFFFF\n"
            "kFFFFFFFFF\n"
            "kFFFWWWWWW\n"
            "kFFFWWWWWW\n");
  EXPECT_EQ(pattern(image, *frame, {294, -24, 304, -20}),
            "kkkkkkkkk#\n"
            "FFFFFFFFK#\n"
            "FFFFFFFFK#\n"
            "FFFFFFFFK#\n");
  EXPECT_EQ(pattern(image, *frame, {294, 194, 304, 204}),
            "______FFK#\n"
            "______FFK#\n"
            "______FFK#\n"
            "______FFK#\n"
            "______FFK#\n"
            "______FFK#\n"
            "FFFFFFFFK#\n"
            "FFFFFFFFK#\n"
            "KKKKKKKKK#\n"
            "##########\n");
  EXPECT_EQ(pattern(image, *frame, {-4, 194, 6, 204}),
            "kFFF______\n"
            "kFFF______\n"
            "kFFF______\n"
            "kFFF______\n"
            "kFFF______\n"
            "kFFF______\n"
            "kFFFFFFFFF\n"
            "kFFFFFFFFF\n"
            "kKKKKKKKKK\n"
            "##########\n");
  for (std::int32_t row = 0; row < 20; row++) {
    for (const std::int32_t x : {0, 120, 239}) {
      EXPECT_TRUE(is_near(pixel_at(image, *frame, x, row - 20),
                          title_rows.at(static_cast<std::size_t>(row))))
          << x << ", " << row;
    }
  }
}

TEST(IceWMWindowTest, IsGrayWithoutTheFocus) {
  // What is tested: the frame, the title bar and a button without the focus.
  // Success criteria: the measured pixels: grays in the place of the tan; the
  //   signs stay black.
  // Why it matters: among overlapping windows it shows which one gets the keys.
  const auto frame = make_frame(WindowLook::titled);
  frame->set_title("");
  frame->set_focus(false);
  const test::Image image = drawn(*frame);
  EXPECT_EQ(pattern(image, *frame, {-4, -24, 6, -18}),
            "WWWWWWWWWW\n"
            "Wggggggggg\n"
            "Wggggggggg\n"
            "Wggggggggg\n"
            "WgggWWWWWW\n"
            "WgggWWWWWW\n");
  EXPECT_EQ(pattern(image, *frame, {294, 194, 304, 204}),
            "______ggG#\n"
            "______ggG#\n"
            "______ggG#\n"
            "______ggG#\n"
            "______ggG#\n"
            "______ggG#\n"
            "ggggggggG#\n"
            "ggggggggG#\n"
            "GGGGGGGGG#\n"
            "##########\n");
  for (std::int32_t row = 0; row < 20; row++) {
    EXPECT_TRUE(is_near(pixel_at(image, *frame, 120, row - 20),
                        dim_rows.at(static_cast<std::size_t>(row))))
        << row;
  }
  // the bar of the sign that minimizes
  EXPECT_TRUE(is_near(pixel_at(image, *frame, 246, -6), 0x000000));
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

TEST(IceWMWindowTest, WritesTheTitleAtTheLeft) {
  // What is tested: the place and the color of the title, short and too long
  //   for its bar, with and without the focus, in light and in dark colors,
  //   with a font of known width.
  // Success criteria: 4 from the frame; black, in dark colors white and gray
  //   without the focus; a long one is cut and ends before the buttons.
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
       {Case{.dark = false, .focus = true, .shade = 0},
        Case{.dark = false, .focus = false, .shade = 0},
        Case{.dark = true, .focus = true, .shade = 1},
        Case{.dark = true, .focus = false, .shade = 140.0F / 255}}) {
    const look::Palette palette = icewmlook::icewm_palette(check.dark);
    for (const std::string& title :
         {std::string("IceWM"), std::string(200, 'x')}) {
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
        EXPECT_EQ(run.origin.x, 4);
        EXPECT_LE(end, 236);
        EXPECT_LT(run.origin.y, -3);
        EXPECT_GT(run.origin.y, -20 + 9);
        EXPECT_NEAR(run.color.g, check.shade, 0.01F);
      }
      EXPECT_EQ(runs, 1);
    }
  }
}

TEST(IceWMWindowTest, ButtonsAnswerToTheMouse) {
  // What is tested: the three buttons at rest, under the mouse and pressed.
  // Success criteria: at rest and under the mouse the measured pixels of each:
  // a
  //   box that gets lighter where the title bar gets darker, around a sign,
  //   without the one pixel that is a shade off beside the original's cross;
  //   under the mouse all of it is paler and the sign gray; pressed the box is
  //   flat inside; the other buttons stay as they are.
  // Why it matters: it is the only answer to the click, the sign is what tells
  //   the buttons apart.
  struct Button {
    Region region;
    std::string rest;
    std::string hover;
  };
  const std::vector<Button> buttons{{.region = Region::minimize_button,
                                     .rest = "aaaaaaaaaaaaaaaaaaaa\n"
                                             "aabbbbbbbbbbbbbbbbaa\n"
                                             "abbbbbbbbbbbbbbbbbba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "aaaaaaaaaaaaaaaaaaaa\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abbaaa########aaabba\n"
                                             "abbaaa########aaabba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abbbbbbbbbbbbbbbbbba\n"
                                             "aabbbbbbbbbbbbbbbbaa\n"
                                             "aaaaaaaaaaaaaaaaaaaa\n",
                                     .hover = "aaaaaaaaaaaaaaaaaaaa\n"
                                              "aabbbbbbbbbbbbbbbbaa\n"
                                              "abbbbbbbbbbbbbbbbbba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "aaaaaaaaaaaaaaaaaaaa\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbaaattttttttaaabba\n"
                                              "abbaaattttttttaaabba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbbbbbbbbbbbbbbbbba\n"
                                              "aabbbbbbbbbbbbbbbbaa\n"
                                              "aaaaaaaaaaaaaaaaaaaa\n"},
                                    {.region = Region::zoom_button,
                                     .rest = "aaaaaaaaaaaaaaaaaaaa\n"
                                             "aabbbbbbbbbbbbbbbbaa\n"
                                             "abbbbbbbbbbbbbbbbbba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abba############abba\n"
                                             "abba############abba\n"
                                             "abba#aaaaaaaaaa#abba\n"
                                             "abba#aaaaaaaaaa#abba\n"
                                             "abba#aaaaaaaaaa#abba\n"
                                             "abba#aaaaaaaaaa#abba\n"
                                             "aaaa#aaaaaaaaaa#aaaa\n"
                                             "abba#aaaaaaaaaa#abba\n"
                                             "abba#aaaaaaaaaa#abba\n"
                                             "abba#aaaaaaaaaa#abba\n"
                                             "abba#aaaaaaaaaa#abba\n"
                                             "abba############abba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abbbbbbbbbbbbbbbbbba\n"
                                             "aabbbbbbbbbbbbbbbbaa\n"
                                             "aaaaaaaaaaaaaaaaaaaa\n",
                                     .hover = "aaaaaaaaaaaaaaaaaaaa\n"
                                              "aabbbbbbbbbbbbbbbbaa\n"
                                              "abbbbbbbbbbbbbbbbbba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbattttttttttttabba\n"
                                              "abbattttttttttttabba\n"
                                              "abbataaaaaaaaaatabba\n"
                                              "abbataaaaaaaaaatabba\n"
                                              "abbataaaaaaaaaatabba\n"
                                              "abbataaaaaaaaaatabba\n"
                                              "aaaataaaaaaaaaataaaa\n"
                                              "abbataaaaaaaaaatabba\n"
                                              "abbataaaaaaaaaatabba\n"
                                              "abbataaaaaaaaaatabba\n"
                                              "abbataaaaaaaaaatabba\n"
                                              "abbattttttttttttabba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbbbbbbbbbbbbbbbbba\n"
                                              "aabbbbbbbbbbbbbbbbaa\n"
                                              "aaaaaaaaaaaaaaaaaaaa\n"},
                                    {.region = Region::close_button,
                                     .rest = "aaaaaaaaaaaaaaaaaaaa\n"
                                             "aabbbbbbbbbbbbbbbbaa\n"
                                             "abbbbbbbbbbbbbbbbbba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abbaa##aaaaaa##aabba\n"
                                             "abbaa###aaaa###aabba\n"
                                             "abbaaa###aa###aaabba\n"
                                             "abbaaaa######aaaabba\n"
                                             "abbaaaaa####aaaaabba\n"
                                             "aaaaaaaa####aaaaaaaa\n"
                                             "abbaaaa######aaaabba\n"
                                             "abbaaa###aa###aaabba\n"
                                             "abbaa###aaaa###aabba\n"
                                             "abbaa##aaaaaa##aabba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abbaaaaaaaaaaaaaabba\n"
                                             "abbbbbbbbbbbbbbbbbba\n"
                                             "aabbbbbbbbbbbbbbbbaa\n"
                                             "aaaaaaaaaaaaaaaaaaaa\n",
                                     .hover = "aaaaaaaaaaaaaaaaaaaa\n"
                                              "aabbbbbbbbbbbbbbbbaa\n"
                                              "abbbbbbbbbbbbbbbbbba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbaattaaaaaattaabba\n"
                                              "abbaatttaaaatttaabba\n"
                                              "abbaaatttaatttaaabba\n"
                                              "abbaaaattttttaaaabba\n"
                                              "abbaaaaattttaaaaabba\n"
                                              "aaaaaaaattttaaaaaaaa\n"
                                              "abbaaaattttttaaaabba\n"
                                              "abbaaatttaatttaaabba\n"
                                              "abbaatttaaaatttaabba\n"
                                              "abbaattaaaaaattaabba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbaaaaaaaaaaaaaabba\n"
                                              "abbbbbbbbbbbbbbbbbba\n"
                                              "aabbbbbbbbbbbbbbbbaa\n"
                                              "aaaaaaaaaaaaaaaaaaaa\n"}};
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    EXPECT_EQ(shape(drawn(*frame), *frame, button.region, title_rows, box_rows),
              button.rest);
    frame->set_hover(button.region);
    EXPECT_EQ(
        shape(drawn(*frame), *frame, button.region, hot_rows, hot_box_rows),
        button.hover);
    frame->set_pressed(button.region, true);
    const test::Image held = drawn(*frame);
    const auto left =
        static_cast<std::int32_t>(frame->button_rect(button.region).x0);
    for (const std::int32_t row : {3, 9, 16}) {
      EXPECT_TRUE(is_near(pixel_at(held, *frame, left + 3, row - 20), 0xF0E6DA))
          << row;
    }
    EXPECT_TRUE(is_near(pixel_at(held, *frame, left + 9, 14 - 20), 0x7F7F7F) ||
                button.region != Region::minimize_button);
    for (const Button& other : buttons) {
      if (other.region != button.region) {
        EXPECT_EQ(shape(held, *frame, other.region, title_rows, box_rows),
                  other.rest);
      }
    }
  }
}

}  // namespace
