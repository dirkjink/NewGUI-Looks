// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwaimealook/waimea_look.hpp>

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
  auto frame = waimealook::create_waimea_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size(size);
  frame->set_focus(true);
  frame->set_title("Waimea");
  return frame;
}

TEST(WaimeaWindowTest, HasItsButtonsAtBothEnds) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: one at the left, which minimizes here, and
  //   at the right that which maximizes and that which closes; one pixel of
  //   line at the sides, 19 above and 5 below.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-1, -19, 301, 205}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -18, 300, -1}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{1, -17, 16, -2}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{269, -17, 284, -2}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{284, -17, 299, -2}));
  EXPECT_EQ(frame->region_at({8, -9}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({276, -9}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({291, -9}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -9}), Region::title_bar);
  EXPECT_EQ(frame->region_at({100, 10}), Region::none);
}

TEST(WaimeaWindowTest, LeavesOutAMissingButton) {
  // What is tested: a window that cannot be closed, one that cannot be
  //   minimized, and one that cannot be resized.
  // Success criteria: it has no such button, one that cannot be resized none
  //   that maximizes, and that which maximizes moves to the end if it is alone
  //   there.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{284, -17, 299, -2}));
  EXPECT_EQ(open->region_at({276, -9}), Region::title_bar);
  const auto shown =
      make_frame(WindowLook::titled, WindowFlag::not_minimizable);
  EXPECT_TRUE(shown->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(shown->region_at({8, -9}), Region::title_bar);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::close_button),
            (gfx::Rect{284, -17, 299, -2}));
}

TEST(WaimeaWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar, without a border, and one that
  //   cannot be resized.
  // Success criteria: a bordered window has a line on three sides and the edge
  //   below, but no title bar and no buttons; a window that cannot be resized
  //   has the frame of the others, as measured; one without border has none at
  //   all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-1, -1, 301, 205}));
  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            (gfx::Rect{-1, -19, 301, 205}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(WaimeaWindowTest, ResizesByItsGrips) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: as measured: the golden grips at the ends of the edge
  // below
  //   resize in both directions; the edge between them and the lines at the
  //   sides do nothing, the line above moves the window; the areas lie
  //   in the frame's bounds and in none of the buttons or the content; none for
  //   a fixed window.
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
  for (const float x : {-0.5F, 12.0F, 25.0F}) {
    EXPECT_EQ(region_at({x, 202}), Region::left_bottom_corner);
    EXPECT_EQ(region_at({300 - x, 202}), Region::right_bottom_corner);
  }
  EXPECT_TRUE(frame->resize_rect().contains({290, 202}));
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
  for (const gfx::Point where :
       {gfx::Point{-0.5F, 100}, gfx::Point{300.5F, 100}, gfx::Point{150, 202},
        gfx::Point{28, 202}, gfx::Point{272, 202}}) {
    EXPECT_EQ(region_at(where), Region::none);
    EXPECT_EQ(frame->region_at(where), Region::none);
    EXPECT_EQ(fixed->region_at(where), Region::none);
  }
  EXPECT_EQ(frame->region_at({150, -18.5F}), Region::title_bar);
  EXPECT_EQ(make_frame(WindowLook::bordered)->region_at({150, -0.5F}),
            Region::top_border);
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

// With the focus as measured, and without it as measured over the blue of the
// original's desktop: these surfaces are translucent there
const std::vector<Place> active_places{{.x = 150, .y = -19, .color = 0x000000},
                                       {.x = -1, .y = -10, .color = 0x000000},
                                       {.x = 300, .y = -10, .color = 0x000000},
                                       {.x = 150, .y = -1, .color = 0x000000},
                                       {.x = -1, .y = 60, .color = 0x000000},
                                       {.x = 300, .y = 149, .color = 0x000000},
                                       {.x = 150, .y = 150, .color = 0x000000},
                                       {.x = 150, .y = 154, .color = 0x000000},
                                       {.x = 25, .y = 150, .color = 0x000000},
                                       {.x = 274, .y = 150, .color = 0x000000},
                                       {.x = 299, .y = -18, .color = 0x5060A1},
                                       {.x = 200, .y = -18, .color = 0x6775AB},
                                       {.x = 150, .y = -10, .color = 0x949DBE},
                                       {.x = 100, .y = -4, .color = 0xBABECE},
                                       {.x = 30, .y = -16, .color = 0x98A0C0},
                                       {.x = 1, .y = -2, .color = 0xDADBDD},
                                       {.x = 0, .y = -18, .color = 0x979FC0},
                                       {.x = 299, .y = -2, .color = 0x939CBE},
                                       {.x = 230, .y = -3, .color = 0x9FA6C3},
                                       {.x = 0, .y = 151, .color = 0xE1CA72},
                                       {.x = 24, .y = 153, .color = 0xEBD781},
                                       {.x = 12, .y = 152, .color = 0xE6D079},
                                       {.x = 26, .y = 153, .color = 0x5B6D63},
                                       {.x = 150, .y = 152, .color = 0x768F7E},
                                       {.x = 273, .y = 151, .color = 0x91B199},
                                       {.x = 275, .y = 153, .color = 0xCDB052},
                                       {.x = 299, .y = 151, .color = 0xFFF1A1},
                                       {.x = 287, .y = 152, .color = 0xE6D079}};
const std::vector<Place> inactive_places{
    {.x = 150, .y = -19, .color = 0x000000},
    {.x = -1, .y = -10, .color = 0x000000},
    {.x = 300, .y = -10, .color = 0x000000},
    {.x = 150, .y = -1, .color = 0x000000},
    {.x = -1, .y = 60, .color = 0x000000},
    {.x = 300, .y = 149, .color = 0x000000},
    {.x = 150, .y = 150, .color = 0x000000},
    {.x = 150, .y = 154, .color = 0x000000},
    {.x = 25, .y = 150, .color = 0x000000},
    {.x = 274, .y = 150, .color = 0x000000},
    {.x = 299, .y = -18, .color = 0x4A5BA0},
    {.x = 200, .y = -18, .color = 0x4F5E9D},
    {.x = 150, .y = -10, .color = 0x586396},
    {.x = 100, .y = -4, .color = 0x5F6891},
    {.x = 30, .y = -16, .color = 0x586395},
    {.x = 1, .y = -2, .color = 0x656C8C},
    {.x = 0, .y = -18, .color = 0x586496},
    {.x = 299, .y = -2, .color = 0x586397},
    {.x = 230, .y = -3, .color = 0x596595},
    {.x = 0, .y = 151, .color = 0x8A8880},
    {.x = 24, .y = 153, .color = 0x8C8C86},
    {.x = 12, .y = 152, .color = 0x8B8A83},
    {.x = 26, .y = 153, .color = 0x4C5D7F},
    {.x = 150, .y = 152, .color = 0x526485},
    {.x = 273, .y = 151, .color = 0x596B8C},
    {.x = 275, .y = 153, .color = 0x857F75},
    {.x = 299, .y = 151, .color = 0x919490},
    {.x = 287, .y = 152, .color = 0x8B8A83}};

test::Image drawn(
    look::WindowDecorator& frame,
    const look::Palette& palette = waimealook::waimea_palette(false),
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
  constexpr int tolerance = 4;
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
  constexpr std::int32_t size = 9;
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

TEST(WaimeaWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window of 300 x 150 with and without the
  //   focus, rendered, at places of its lines, its title bar and its edges.
  // Success criteria: the measured colors: a title bar that gets from blue at
  // the
  //   upper right to silver at the lower left, and below an edge in green with
  //   golden grips between lines; darker without the focus; the content is
  //   left untouched.
  // Why it matters: the frame tells the active window, and drawing into the
  //   content would cover the application.
  for (const bool focus : {true, false}) {
    const auto frame = make_frame(WindowLook::titled, {}, {300, 150});
    frame->set_title("");
    frame->set_focus(focus);
    const test::Image image = drawn(*frame);
    for (const Place& place : focus ? active_places : inactive_places) {
      const test::Rgba8 there = pixel_at(image, *frame, place.x, place.y);
      EXPECT_TRUE(is_near(there, place.color))
          << focus << ", " << place.x << ", " << place.y << ": "
          << static_cast<int>(there.r) << ' ' << static_cast<int>(there.g)
          << ' ' << static_cast<int>(there.b);
    }
    for (const auto& [x, y] : {std::pair{0, 0}, std::pair{299, 0},
                               std::pair{0, 149}, std::pair{299, 149}}) {
      EXPECT_TRUE(is_near(pixel_at(image, *frame, x, y), outside));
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

// Expects \a shadow to be black, one pixel to the right of \a shown and below.
void expect_shadow(const gfx::GlyphRunRecord& shadow,
                   const gfx::GlyphRunRecord& shown) {
  EXPECT_EQ(shadow.origin,
            (gfx::Point{shown.origin.x + 1, shown.origin.y + 1}));
  EXPECT_EQ(shadow.color.g, 0);
}

TEST(WaimeaWindowTest, WritesTheTitleOnItsColor) {
  // What is tested: the place and the color of the title, short, empty and too
  //   long for its bar, with and without the focus, in light and in dark
  //   colors, with a font of known width.
  // Success criteria: at the right, six pixels before the buttons; white with a
  //   black shadow one pixel to the right and down with the focus, dark or, in
  //   dark colors, gray without it; a long one is cut after the button at the
  //   left.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  for (const bool dark : {false, true}) {
    const look::Palette palette = waimealook::waimea_palette(dark);
    for (const bool focus : {true, false}) {
      for (const std::string& title :
           {std::string("Waimea"), std::string(200, 'x'), std::string()}) {
        SCOPED_TRACE(testing::Message()
                     << dark << ' ' << focus << ' ' << title.size());
        const auto frame = make_frame(WindowLook::titled);
        frame->set_focus(focus);
        frame->set_title(title);
        const std::vector<gfx::GlyphRunRecord> runs =
            runs_of(*frame, palette, text);
        const std::size_t written = focus ? 2 : 1;
        ASSERT_EQ(runs.size(), title.empty() ? 0U : written);
        if (runs.empty()) {
          continue;
        }
        const gfx::GlyphRunRecord& shown = runs.back();
        const float end =
            shown.origin.x + (7 * static_cast<float>(shown.glyph_count));
        EXPECT_NEAR(end, 263, 0.01F);
        EXPECT_GE(shown.origin.x, 20);
        EXPECT_LT(shown.origin.y, -4);
        EXPECT_GT(shown.origin.y, -16 + 9);
        const float inactive = dark ? 184.0F / 255 : 34.0F / 255;
        EXPECT_NEAR(shown.color.g, focus ? 1.0F : inactive, 0.01F);
        if (focus) {
          expect_shadow(runs.front(), shown);
        }
      }
    }
  }
}

TEST(WaimeaWindowTest, ButtonsAnswerToAPress) {
  // What is tested: the three buttons at rest, under the mouse and pressed, and
  //   those of a window without the focus.
  // Success criteria: the measured signs in black, on the title bar alone, also
  //   without the focus; pressed the sign has the dark green of the edge below;
  //   the mouse alone changes nothing.
  // Why it matters: it is the only answer to the click, and the sign is what
  //   tells the buttons apart.
  struct Button {
    Region region = Region::none;
    std::string sign;
  };
  const std::vector<Button> buttons{{.region = Region::close_button,
                                     .sign = "#.......#\n"
                                             ".#.....#.\n"
                                             "..#...#..\n"
                                             "...#.#...\n"
                                             "....#....\n"
                                             "...#.#...\n"
                                             "..#...#..\n"
                                             ".#.....#.\n"
                                             "#.......#\n"},
                                    {.region = Region::minimize_button,
                                     .sign = ".........\n"
                                             "#########\n"
                                             "#.......#\n"
                                             "#########\n"
                                             ".........\n"
                                             ".........\n"
                                             ".........\n"
                                             ".........\n"
                                             ".........\n"},
                                    {.region = Region::zoom_button,
                                     .sign = "#########\n"
                                             "#########\n"
                                             "#.......#\n"
                                             "#.......#\n"
                                             "#.......#\n"
                                             "#.......#\n"
                                             "#.......#\n"
                                             "#.......#\n"
                                             "#########\n"}};
  constexpr std::uint32_t black = 0x000000;
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    const test::Image rest = drawn(*frame);
    EXPECT_EQ(sign(rest, *frame, button.region, black), button.sign);
    frame->set_hover(button.region);
    const test::Image hovered = drawn(*frame);
    for (std::int32_t y = 0; y < rest.height(); y++) {
      for (std::int32_t x = 0; x < rest.width(); x++) {
        ASSERT_EQ(hovered.at(x, y), rest.at(x, y));
      }
    }
    frame->set_pressed(button.region, true);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, 0x506058),
              button.sign);
    const auto behind = make_frame(WindowLook::titled);
    behind->set_focus(false);
    EXPECT_EQ(sign(drawn(*behind), *behind, button.region, black), button.sign);
  }
}

}  // namespace
