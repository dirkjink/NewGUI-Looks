// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libxfcelook/xfce_look.hpp>

#include <gtest/gtest.h>
#include <liblookcommon/testing/frames.hpp>
#include <liblookcommon/testing/pixels.hpp>
#include <liblookcommon/testing/text_systems.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/test/image.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/window_defs.hpp>

#include <array>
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
using lookcommon::testing::color;
using lookcommon::testing::draw_frame;
using lookcommon::testing::SevenWideText;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  return lookcommon::testing::make_frame(*xfcelook::create_xfce_look(), "Xfce",
                                         window_look, flags);
}

TEST(XfceWindowTest, PutsItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: from the right end close, maximize and
  //   minimize, 17 x 17, 19 from each other, 6 from the window's edge and 3
  //   from the upper one; a frame of 6 and a bar of 22.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-6, -22, 306, 206}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{283, -19, 300, -2}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{264, -19, 281, -2}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{245, -19, 262, -2}));
  EXPECT_EQ(frame->region_at({254, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({272, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({293, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(XfceWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be closed.
  // Success criteria: it has no such button, and maximize takes its place.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{283, -19, 300, -2}));
}

TEST(XfceWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the frame but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-6, -6, 306, 206}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(XfceWindowTest, ResizesByItsFrame) {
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
  EXPECT_EQ(region_at({-3, -20}), Region::left_top_corner);
  EXPECT_EQ(region_at({12, -20}), Region::left_top_corner);
  EXPECT_EQ(region_at({-3, -10}), Region::left_top_corner);
  EXPECT_EQ(region_at({150, -20}), Region::top_border);
  EXPECT_EQ(region_at({295, -20}), Region::right_top_corner);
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
     {'p', 0xEAE7E4},
     {'m', 0xD5D1CD},
     {'d', 0xAAA29A},
     {'F', 0x606080},
     {'L', 0x7D7DA6},
     {'D', 0x464656},
     {'G', 0xBFBDBB},
     {'l', 0xF7F6F6},
     {'g', 0x878482}}};

test::Image drawn(look::WindowDecorator& frame) {
  return draw_frame(frame, xfcelook::xfce_palette(false), color(0x808080));
}

// The pixels of \a area, counted from the content of \a frame, by the names of
// their colors; '?' for any other color.
std::string pattern(const test::Image& image,
                    const look::WindowDecorator& frame, const gfx::Rect& area) {
  return lookcommon::testing::pattern(image, frame, area, names, outside);
}

TEST(XfceWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the four corners of the frame of a window with the focus,
  //   rendered, with the ends of the tab, the close button and the line above
  //   the content.
  // Success criteria: pixel by pixel the measured ones: a black line with
  //   stepped corners, a light edge above and at the left and a double dark one
  //   below and at the right; a tab in the accent from 12 pixels beside the
  //   edge to 5 before the buttons, whose lower corners are round; a piece of
  //   15 in the accent at both lower corners; the content is left untouched.
  // Why it matters: the frame tells the active window, and drawing into the
  //   content would cover the application.
  const auto frame = make_frame(WindowLook::titled);
  frame->set_title("");
  const test::Image image = drawn(*frame);
  EXPECT_EQ(pattern(image, *frame, {-6, -22, 16, 0}),
            ".....#################\n"
            "...##WWWWWWWFLLLLLLLLL\n"
            "..#WWpppppppDFFFFFFFFF\n"
            ".#WpppppppppDFFFFFFFFF\n"
            ".#WpppppppppDFFFFFFFFF\n"
            "#WppppppppppDFFFFFFFFF\n"
            "#WppppppppppDFFFFFFFFF\n"
            "#WppppppppppDFFFFFFFFF\n"
            "#WppppppppppDFFFFFFFFF\n"
            "#WppppppppppDFFFFFFFFF\n"
            "#WppppppppppDFFFFFFFFF\n"
            "#WppppppppppDFFFFFFFFF\n"
            "#WppppppppppDFFFFFFFFF\n"
            "#WppppppppppDFFFFFFFFF\n"
            "#WppppppppppDFFFFFFFFF\n"
            "#WppppppppppDFFFFFFFFF\n"
            "#WpppppppppppDFFFFFFFF\n"
            "#WpppppppppppDFFFFFFFF\n"
            "#WppppppppppppDFFFFFFF\n"
            "#WpppppppppppppDDFFFFF\n"
            "#WpppppppppppppppDDDDD\n"
            "#Wpppppmmmmmmmmmmmmmmm\n");
  EXPECT_EQ(pattern(image, *frame, {282, -22, 306, 0}),
            "###################.....\n"
            "WWWWWWWWWWWWWWWWWWW##...\n"
            "pppppppppppppppppppWp#..\n"
            "ppppppppppppppppppppmd#.\n"
            "ppppppppppppppppppppmd#.\n"
            "pppppppppppppppppppppmd#\n"
            "pppppppppppppppppppppmd#\n"
            "ppppp##ppppp##pppppppmd#\n"
            "ppppp###ppp###pppppppmd#\n"
            "pppppd###p###dpppppppmd#\n"
            "pppppmd#####dmpppppppmd#\n"
            "ppppppmd###dmppppppppmd#\n"
            "ppppppp#####pppppppppmd#\n"
            "pppppp###d###ppppppppmd#\n"
            "ppppp###dmd###pppppppmd#\n"
            "ppppp##dmpmd##pppppppmd#\n"
            "pppppddmpppmddpppppppmd#\n"
            "pppppmmpppppmmpppppppmd#\n"
            "pppppppppppppppppppppmd#\n"
            "pppppppppppppppppppppmd#\n"
            "pppppppppppppppppppppmd#\n"
            "mmmmmmmmmmmmmmmmmppppmd#\n");
  EXPECT_EQ(pattern(image, *frame, {-6, 190, 10, 206}),
            "#FDDDD__________\n"
            "#LFFFD__________\n"
            "#LFFFD__________\n"
            "#LFFFD__________\n"
            "#LFFFD__________\n"
            "#LFFFD__________\n"
            "#LFFFD__________\n"
            "#LFFFD__________\n"
            "#LFFFD__________\n"
            "#LFFFD__________\n"
            "#LFFFFDDDDDDDDDD\n"
            ".#LFFFFFFFFFFFFD\n"
            ".#LFFFFFFFFFFFFD\n"
            "..#DDFFFFFFFFFFD\n"
            "...##DDDDDDDDDDD\n"
            ".....###########\n");
  EXPECT_EQ(pattern(image, *frame, {286, 190, 306, 206}),
            "______________DDDDD#\n"
            "______________DFFFD#\n"
            "______________DFFFD#\n"
            "______________DFFFD#\n"
            "______________DFFFD#\n"
            "______________DFFFD#\n"
            "______________DFFFD#\n"
            "______________DFFFD#\n"
            "______________DFFFD#\n"
            "______________DFFFD#\n"
            "ppppDDDDDDDDDDFFFFD#\n"
            "ppppDFFFFFFFFFFFFD#.\n"
            "ppppDFFFFFFFFFFFFD#.\n"
            "mmmmDFFFFFFFFFFDD#..\n"
            "ddddDDDDDDDDDDD##...\n"
            "###############.....\n");
  // the end of the tab, 5 before the first button
  EXPECT_EQ(pattern(image, *frame, {236, -21, 245, -18}),
            "LLLFWWWWW\n"
            "FFFDppppp\n"
            "FFFDppppp\n");
}

TEST(XfceWindowTest, IsPalerWithoutTheFocus) {
  // What is tested: the same corners and the tab without the focus.
  // Success criteria: the measured pixels: the tab and the pieces have the
  //   color of what is pressed, the signs are gray with one shade below them,
  //   the black line stays.
  // Why it matters: among overlapping windows it shows which one gets the keys.
  const auto frame = make_frame(WindowLook::titled);
  frame->set_title("");
  frame->set_focus(false);
  const test::Image image = drawn(*frame);
  EXPECT_EQ(pattern(image, *frame, {282, -22, 306, 0}),
            "###################.....\n"
            "WWWWWWWWWWWWWWWWWWW##...\n"
            "pppppppppppppppppppWp#..\n"
            "ppppppppppppppppppppmd#.\n"
            "ppppppppppppppppppppmd#.\n"
            "pppppppppppppppppppppmd#\n"
            "pppppppppppppppppppppmd#\n"
            "pppppddpppppddpppppppmd#\n"
            "pppppdddpppdddpppppppmd#\n"
            "pppppmdddpdddmpppppppmd#\n"
            "ppppppmdddddmppppppppmd#\n"
            "pppppppmdddmpppppppppmd#\n"
            "pppppppdddddpppppppppmd#\n"
            "ppppppdddmdddppppppppmd#\n"
            "pppppdddmpmdddpppppppmd#\n"
            "pppppddmpppmddpppppppmd#\n"
            "pppppmmpppppmmpppppppmd#\n"
            "pppppppppppppppppppppmd#\n"
            "pppppppppppppppppppppmd#\n"
            "pppppppppppppppppppppmd#\n"
            "pppppppppppppppppppppmd#\n"
            "mmmmmmmmmmmmmmmmmppppmd#\n");
  EXPECT_EQ(pattern(image, *frame, {-6, 190, 10, 206}),
            "#Ggggg__________\n"
            "#lGGGg__________\n"
            "#lGGGg__________\n"
            "#lGGGg__________\n"
            "#lGGGg__________\n"
            "#lGGGg__________\n"
            "#lGGGg__________\n"
            "#lGGGg__________\n"
            "#lGGGg__________\n"
            "#lGGGg__________\n"
            "#lGGGGgggggggggg\n"
            ".#lGGGGGGGGGGGGg\n"
            ".#lGGGGGGGGGGGGg\n"
            "..#ggGGGGGGGGGGg\n"
            "...##ggggggggggg\n"
            ".....###########\n");
  EXPECT_EQ(pattern(image, *frame, {286, 190, 306, 206}),
            "______________ggggg#\n"
            "______________gGGGg#\n"
            "______________gGGGg#\n"
            "______________gGGGg#\n"
            "______________gGGGg#\n"
            "______________gGGGg#\n"
            "______________gGGGg#\n"
            "______________gGGGg#\n"
            "______________gGGGg#\n"
            "______________gGGGg#\n"
            "ppppggggggggggGGGGg#\n"
            "ppppgGGGGGGGGGGGGg#.\n"
            "ppppgGGGGGGGGGGGGg#.\n"
            "mmmmgGGGGGGGGGGgg#..\n"
            "ddddggggggggggg##...\n"
            "###############.....\n");
  EXPECT_EQ(pattern(image, *frame, {5, -21, 13, -18}),
            "WGllllll\n"
            "pgGGGGGG\n"
            "pgGGGGGG\n");
}

TEST(XfceWindowTest, WritesTheTitleInTheMiddleOfTheTab) {
  // What is tested: the place and the color of the title, short and too long
  //   for the tab, with and without the focus, with a font of known width.
  // Success criteria: white on the accent, black on the gray; as far from one
  //   end of the tab as from the other, within 1; a long one is cut and stays
  //   in the tab.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  // the tab begins 12 right of the frame and ends 5 left of the buttons
  constexpr float tab_left = 6;
  constexpr float tab_right = 240;
  const look::Palette palette = xfcelook::xfce_palette(false);
  const gfx::extension::Caps caps;
  for (const bool focus : {true, false}) {
    for (const std::string& title :
         {std::string("Xfce"), std::string(200, 'x')}) {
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
        EXPECT_NEAR(run.origin.x - tab_left, tab_right - end, 1);
        EXPECT_GT(run.origin.x, tab_left + 5);
        EXPECT_LT(end, tab_right - 5);
        EXPECT_LT(run.origin.y, 0);
        EXPECT_GT(run.origin.y, -22 + 11);
        EXPECT_EQ(run.color.g, focus ? 1 : 0);
      }
      EXPECT_EQ(runs, 1);
    }
  }
}

TEST(XfceWindowTest, ButtonsAnswerToAPress) {
  // What is tested: the three buttons at rest, under the mouse and pressed.
  // Success criteria: the measured pixels: a black sign with two shades below
  //   it and no box; the mouse changes nothing; pressed a sunk box around it,
  //   and the other buttons stay as they are.
  // Why it matters: the box is the only answer to the click, the sign is what
  //   tells the buttons apart.
  struct Button {
    Region region;
    std::string rest;
    std::string pressed;
  };
  const std::vector<Button> buttons{{.region = Region::minimize_button,
                                     .rest = "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n"
                                             "pppppp#####pppppp\n"
                                             "pppppp#####pppppp\n"
                                             "pppppp##p##pppppp\n"
                                             "pppppp#####pppppp\n"
                                             "pppppp#####pppppp\n"
                                             "ppppppdddddpppppp\n"
                                             "ppppppmmmmmpppppp\n"
                                             "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n",
                                     .pressed = "ddddddddddddddddp\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmmmm#####mmmmmW\n"
                                                "dmmmmm#####mmmmmW\n"
                                                "dmmmmm##m##mmmmmW\n"
                                                "dmmmmm#####mmmmmW\n"
                                                "dmmmmm#####mmmmmW\n"
                                                "dmmmmmdddddmmmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "pWWWWWWWWWWWWWWWW\n"},
                                    {.region = Region::zoom_button,
                                     .rest = "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n"
                                             "pppp#########pppp\n"
                                             "pppp#########pppp\n"
                                             "pppp##ddddd##pppp\n"
                                             "pppp##mmmmm##pppp\n"
                                             "pppp##ppppp##pppp\n"
                                             "pppp##ppppp##pppp\n"
                                             "pppp##ppppp##pppp\n"
                                             "pppp#########pppp\n"
                                             "pppp#########pppp\n"
                                             "ppppdddddddddpppp\n"
                                             "ppppmmmmmmmmmpppp\n"
                                             "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n",
                                     .pressed = "ddddddddddddddddp\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmm#########mmmW\n"
                                                "dmmm#########mmmW\n"
                                                "dmmm##ddddd##mmmW\n"
                                                "dmmm##mmmmm##mmmW\n"
                                                "dmmm##mmmmm##mmmW\n"
                                                "dmmm##mmmmm##mmmW\n"
                                                "dmmm##mmmmm##mmmW\n"
                                                "dmmm#########mmmW\n"
                                                "dmmm#########mmmW\n"
                                                "dmmmdddddddddmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "pWWWWWWWWWWWWWWWW\n"},
                                    {.region = Region::close_button,
                                     .rest = "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n"
                                             "pppp##ppppp##pppp\n"
                                             "pppp###ppp###pppp\n"
                                             "ppppd###p###dpppp\n"
                                             "ppppmd#####dmpppp\n"
                                             "pppppmd###dmppppp\n"
                                             "pppppp#####pppppp\n"
                                             "ppppp###d###ppppp\n"
                                             "pppp###dmd###pppp\n"
                                             "pppp##dmpmd##pppp\n"
                                             "ppppddmpppmddpppp\n"
                                             "ppppmmpppppmmpppp\n"
                                             "ppppppppppppppppp\n"
                                             "ppppppppppppppppp\n",
                                     .pressed = "ddddddddddddddddp\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmm##mmmmm##mmmW\n"
                                                "dmmm###mmm###mmmW\n"
                                                "dmmmd###m###dmmmW\n"
                                                "dmmmmd#####dmmmmW\n"
                                                "dmmmmmd###dmmmmmW\n"
                                                "dmmmmm#####mmmmmW\n"
                                                "dmmmm###d###mmmmW\n"
                                                "dmmm###dmd###mmmW\n"
                                                "dmmm##dmmmd##mmmW\n"
                                                "dmmmddmmmmmddmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "dmmmmmmmmmmmmmmmW\n"
                                                "pWWWWWWWWWWWWWWWW\n"}};
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect area = frame->button_rect(button.region);
    EXPECT_EQ(pattern(drawn(*frame), *frame, area), button.rest);
    frame->set_hover(button.region);
    EXPECT_EQ(pattern(drawn(*frame), *frame, area), button.rest);
    frame->set_pressed(button.region, true);
    const test::Image held = drawn(*frame);
    EXPECT_EQ(pattern(held, *frame, area), button.pressed);
    for (const Button& other : buttons) {
      if (other.region != button.region) {
        EXPECT_EQ(pattern(held, *frame, frame->button_rect(other.region)),
                  other.rest);
      }
    }
  }
}

}  // namespace
