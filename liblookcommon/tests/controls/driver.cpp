// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/testing/text_systems.hpp>
#include <liblookcommon/themed_control_look.hpp>

#include <gtest/gtest.h>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/flat_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

using namespace ngui;
using look::ArrowDirection;
using look::BackgroundType;
using look::Border;
using look::BorderFlags;
using look::ControlState;
using look::ControlStateFlags;
using look::DrawContext;
using look::FrameType;
using look::Insets;
using look::KnobStyle;
using look::ListKind;
using look::LookInfo;
using look::Palette;
using lookcommon::ControlMeasures;
using lookcommon::LabelStyle;
using lookcommon::testing::SevenWideText;

constexpr gfx::Color red{1, 0, 0, 1};
constexpr gfx::Color white{1, 1, 1, 1};
constexpr gfx::Color panel{0.8F, 0.8F, 0.8F, 1};
constexpr gfx::Rect room{10, 10, 110, 40};

// The measures below at twice their size, as with a font twice the theme's.
float doubled(float length, const text::TextSystem& /*text*/) {
  return 2 * length;
}

constexpr ControlMeasures measures{.scaled = doubled,
                                   .button_side_inset = 5,
                                   .drop_down_room = 9,
                                   .mark_size = 6,
                                   .mark_room = 1,
                                   .switch_size = {20, 10},
                                   .switch_room = 3,
                                   .slider_thumb = {7, 11},
                                   .list_text_inset = 4,
                                   .scroll_bar_width = 16,
                                   .title_height = 22};

// A look that draws nothing itself but writes down what it is asked for.
class TestLook final : public lookcommon::ThemedControlLook {
 public:
  explicit TestLook(LabelStyle style = {},
                    const ControlMeasures& sizes = measures)
      : ThemedControlLook(sizes), style_(style) {}

  using ThemedControlLook::draw_slider_bar;

  // What label_style() was asked for last.
  mutable std::optional<gfx::Color> asked_color;
  mutable ControlStateFlags asked_flags;
  mutable bool asked_icon = false;
  // The names of the other methods called.
  mutable std::vector<std::string> calls;

  void draw_slider_bar(DrawContext& /*context*/, gfx::Rect /*rect*/,
                       const gfx::Color& /*base*/, gfx::Color left_fill_color,
                       gfx::Color right_fill_color, float slider_scale,
                       ControlStateFlags /*flags*/,
                       layout::Orientation /*orientation*/) const override {
    if (left_fill_color == red && right_fill_color == red &&
        slider_scale == 0) {
      calls.emplace_back("bar in one color");
    }
  }
  void draw_slider_thumb(DrawContext& /*context*/, gfx::Rect& rect,
                         const gfx::Color& /*base*/,
                         ControlStateFlags /*flags*/,
                         layout::Orientation /*orientation*/) const override {
    calls.emplace_back("thumb");
    rect.x0 += 1;
  }
  [[nodiscard]] LookInfo info() const override { return {}; }
  void draw_menu_bar_background(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                                const gfx::Color& /*base*/,
                                ControlStateFlags /*flags*/,
                                BorderFlags /*borders*/) const override {}
  void draw_menu_background(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                            const gfx::Color& /*base*/,
                            ControlStateFlags /*flags*/,
                            BorderFlags /*borders*/) const override {}
  void draw_menu_item_background(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                                 const gfx::Color& /*base*/,
                                 ControlStateFlags /*flags*/,
                                 BorderFlags /*borders*/) const override {}
  void draw_status_bar(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                       const gfx::Color& /*base*/,
                       const gfx::Color& /*bar_color*/,
                       float /*progress_position*/) const override {}
  void draw_check_box(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                      const gfx::Color& /*base*/,
                      ControlStateFlags /*flags*/) const override {}
  void draw_radio_button(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                         const gfx::Color& /*base*/,
                         ControlStateFlags /*flags*/) const override {}
  void draw_scroll_view_frame(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                              gfx::Rect /*vertical_scroll_bar_frame*/,
                              gfx::Rect /*horizontal_scroll_bar_frame*/,
                              const gfx::Color& /*base*/,
                              BorderStyle /*border_style*/,
                              ControlStateFlags /*flags*/,
                              BorderFlags /*borders*/) const override {}
  void draw_arrow_shape(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                        const gfx::Color& /*base*/,
                        ArrowDirection /*direction*/,
                        ControlStateFlags /*flags*/,
                        float /*tint*/) const override {}
  [[nodiscard]] gfx::Color slider_bar_color(
      const Palette& /*palette*/, const gfx::Color& /*base*/) const override {
    return {};
  }
  void draw_slider_hash_marks(
      DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
      std::int32_t /*count*/, HashMarkLocation /*location*/,
      ControlStateFlags /*flags*/,
      layout::Orientation /*orientation*/) const override {}
  void draw_active_tab(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                       const gfx::Color& /*base*/, ControlStateFlags /*flags*/,
                       BorderFlags /*borders*/, Border /*side*/,
                       std::int32_t /*index*/, std::int32_t /*selected*/,
                       std::int32_t /*first*/,
                       std::int32_t /*last*/) const override {}
  void draw_inactive_tab(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                         const gfx::Color& /*base*/,
                         ControlStateFlags /*flags*/, BorderFlags /*borders*/,
                         Border /*side*/, std::int32_t /*index*/,
                         std::int32_t /*selected*/, std::int32_t /*first*/,
                         std::int32_t /*last*/) const override {}
  void draw_splitter(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                     const gfx::Color& /*base*/,
                     layout::Orientation /*orientation*/,
                     ControlStateFlags /*flags*/,
                     BorderFlags /*borders*/) const override {}
  void draw_border(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                   const gfx::Color& /*base*/, BorderStyle /*border_style*/,
                   ControlStateFlags /*flags*/,
                   BorderFlags /*borders*/) const override {}
  void draw_raised_border(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                          const gfx::Color& /*base*/,
                          ControlStateFlags /*flags*/,
                          BorderFlags /*borders*/) const override {}
  void draw_group_frame(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                        const gfx::Color& /*base*/,
                        BorderFlags /*borders*/) const override {}
  void draw_text_control_border(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                                const gfx::Color& /*base*/,
                                ControlStateFlags /*flags*/,
                                BorderFlags /*borders*/) const override {}
  [[nodiscard]] Insets frame_insets(
      const text::TextSystem& /*text*/, FrameType /*frame_type*/,
      ControlStateFlags /*flags*/) const override {
    return {};
  }
  void draw_tab_frame(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                      const gfx::Color& /*base*/, ControlStateFlags /*flags*/,
                      BorderFlags /*borders*/, BorderStyle /*border_style*/,
                      Border /*side*/) const override {}
  void draw_scroll_bar_button(DrawContext& /*context*/, gfx::Rect /*rect*/,
                              const gfx::Color& /*base*/,
                              const gfx::Color& /*text*/,
                              ControlStateFlags /*flags*/,
                              ArrowDirection /*direction*/,
                              layout::Orientation /*orientation*/,
                              bool /*down*/) const override {}
  void draw_scroll_bar_thumb(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                             const gfx::Color& /*base*/,
                             ControlStateFlags /*flags*/,
                             layout::Orientation /*orientation*/,
                             KnobStyle /*knob_style*/) const override {}
  void draw_scroll_bar_border(
      DrawContext& /*context*/, gfx::Rect /*rect*/, const gfx::Color& /*base*/,
      ControlStateFlags /*flags*/,
      layout::Orientation /*orientation*/) const override {}
  void do_draw_button_frame(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                            const std::optional<gfx::Radii>& /*radii*/,
                            const gfx::Color& /*base*/,
                            const gfx::Color& /*background*/,
                            ControlStateFlags /*flags*/,
                            BorderFlags /*borders*/) const override {}
  void do_draw_button_background(
      DrawContext& /*context*/, gfx::Rect& /*rect*/,
      const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
      ControlStateFlags /*flags*/, BorderFlags /*borders*/,
      layout::Orientation /*orientation*/) const override {}
  void do_draw_button_with_pop_up_background(
      DrawContext& /*context*/, gfx::Rect& /*rect*/,
      const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
      ControlStateFlags /*flags*/, BorderFlags /*borders*/,
      layout::Orientation /*orientation*/) const override {}
  void do_draw_menu_field_frame(DrawContext& /*context*/, gfx::Rect& /*rect*/,
                                const std::optional<gfx::Radii>& /*radii*/,
                                const gfx::Color& /*base*/,
                                const gfx::Color& /*background*/,
                                ControlStateFlags /*flags*/,
                                BorderFlags /*borders*/) const override {}
  void do_draw_menu_field_background(
      DrawContext& /*context*/, gfx::Rect& /*rect*/,
      const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
      bool /*popup_indicator*/, ControlStateFlags /*flags*/) const override {}
  void do_draw_plain_menu_field_background(
      DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
      ControlStateFlags /*flags*/, BorderFlags /*borders*/) const override {}

 private:
  [[nodiscard]] LabelStyle label_style(
      const Palette& /*palette*/, const gfx::Color& /*base*/,
      ControlStateFlags flags, const std::optional<gfx::Color>& text_color,
      bool has_icon) const override {
    asked_color = text_color;
    asked_flags = flags;
    asked_icon = has_icon;
    return style_;
  }

  LabelStyle style_;
};

// What a drawing records, as bytes to compare.
auto recorded(const std::function<void(DrawContext&)>& draw) {
  const SevenWideText text;
  const gfx::extension::Caps caps;
  const Palette palette;
  gfx::Canvas canvas({0, 0, 120, 50});
  DrawContext context{.canvas = canvas,
                      .caps = caps,
                      .palette = palette,
                      .text = text,
                      .scale = 1};
  draw(context);
  return canvas.finish()->serialize();
}

// The four ways to draw a label, moved by an offset. The last one has an icon.
using LabelCall =
    std::function<void(const look::ControlLook&, DrawContext&, float,
                       ControlStateFlags, const gfx::Color*)>;

std::vector<LabelCall> label_calls() {
  constexpr layout::Alignment centered{layout::HorizontalAlignment::center,
                                       layout::VerticalAlignment::middle};
  return {
      [](const look::ControlLook& look, DrawContext& context, float by,
         ControlStateFlags flags, const gfx::Color* color) {
        look.draw_label(context, "Label", room.offset_by_copy(by, by), panel,
                        flags, color);
      },
      [centered](const look::ControlLook& look, DrawContext& context, float by,
                 ControlStateFlags flags, const gfx::Color* color) {
        look.draw_label(context, "Label", room.offset_by_copy(by, by), panel,
                        flags, centered, color);
      },
      [](const look::ControlLook& look, DrawContext& context, float by,
         ControlStateFlags flags, const gfx::Color* color) {
        look.draw_label(context, "Label", panel, flags,
                        gfx::Point{10 + by, 20 + by}, color);
      },
      [centered](const look::ControlLook& look, DrawContext& context, float by,
                 ControlStateFlags flags, const gfx::Color* color) {
        look.draw_label(context, "Label", gfx::ImageHandle{1},
                        room.offset_by_copy(by, by), panel, flags, centered,
                        color);
      }};
}

TEST(ThemedControlLookTest, DrawsLabelsInTheirStyle) {
  // What is tested: all four draw_label() of a disabled control with a style
  //   that has a color and an offset, and with one without a color.
  // Success criteria: the same drawing as the flat look's for an enabled
  //   control, in that color and moved by the offset; without a color the flat
  //   look's own.
  // Why it matters: the color of a disabled label is the theme's. If the flat
  //   look learned that the control is disabled, it would pale it once more.
  const auto flat = look::create_flat_look();
  const TestLook moved({.color = red, .offset = 2});
  const TestLook plain;
  for (const LabelCall& call : label_calls()) {
    EXPECT_EQ(recorded([&](DrawContext& context) {
                call(moved, context, 0, ControlState::disabled, nullptr);
              }),
              recorded([&](DrawContext& context) {
                call(*flat, context, 2, {}, &red);
              }));
    EXPECT_EQ(recorded([&](DrawContext& context) {
                call(plain, context, 0, ControlState::disabled, &red);
              }),
              recorded([&](DrawContext& context) {
                call(*flat, context, 0, {}, nullptr);
              }));
  }
}

TEST(ThemedControlLookTest, DrawsWhatIsBelowALabelFirst) {
  // What is tested: all four draw_label() with a style that has a color below
  //   the label.
  // Success criteria: the label in that color a pixel further to the right and
  //   down, then the label itself; beside an icon the text alone is below.
  // Why it matters: this makes disabled labels look engraved. In the other
  //   order the light copy would cover the label, and an icon would be there
  //   twice.
  const auto flat = look::create_flat_look();
  const TestLook engraved({.color = red, .offset = 1, .below = white});
  const std::vector<LabelCall> calls = label_calls();
  for (const LabelCall& call : calls) {
    const bool has_icon = &call == &calls.back();
    const LabelCall& below = has_icon ? calls[1] : call;
    EXPECT_EQ(recorded([&](DrawContext& context) {
                call(engraved, context, 0, {}, nullptr);
              }),
              recorded([&](DrawContext& context) {
                below(*flat, context, 2, {}, &white);
                call(*flat, context, 1, {}, &red);
              }));
  }
}

TEST(ThemedControlLookTest, AsksForTheStyleOfALabel) {
  // What is tested: what label_style() gets from the four draw_label(), with
  //   and without a color.
  // Success criteria: the control's state with ControlState::disabled, the
  //   color if there is one, and whether there is an icon.
  // Why it matters: only from these can a look tell a disabled label from
  //   others, and that of a button from that of a check box, which comes
  //   without a color.
  const std::vector<LabelCall> calls = label_calls();
  for (const LabelCall& call : calls) {
    const TestLook look;
    recorded([&](DrawContext& context) {
      call(look, context, 0, ControlState::disabled, &red);
    });
    EXPECT_EQ(look.asked_flags, ControlStateFlags(ControlState::disabled));
    EXPECT_EQ(look.asked_color, red);
    EXPECT_EQ(look.asked_icon, &call == &calls.back());
    recorded(
        [&](DrawContext& context) { call(look, context, 0, {}, nullptr); });
    EXPECT_EQ(look.asked_color, std::nullopt);
  }
}

TEST(ThemedControlLookTest, GivesTheMeasuresOfTheTheme) {
  // What is tested: every method that answers from ControlMeasures, with a
  //   scale of two.
  // Success criteria: the measures doubled, but the room around marks and
  //   switches, scroll bars and column titles as they are; the thumb of a
  //   vertical slider turned; outlines and other backgrounds as in the flat
  //   look; a height that is no number gives the theme's.
  // Why it matters: windows are laid out by these numbers. One that does not
  //   grow with the font cuts off its label.
  const SevenWideText text;
  const auto flat = look::create_flat_look();
  const TestLook look;
  const Insets button =
      look.background_insets(text, BackgroundType::button, {});
  EXPECT_EQ(button.left, 10);
  EXPECT_EQ(button.right, 10);
  const Insets pop_up =
      look.background_insets(text, BackgroundType::button_with_pop_up, {});
  EXPECT_EQ(pop_up.left, 10);
  EXPECT_EQ(pop_up.right, 18);
  EXPECT_EQ(look.background_insets(text, BackgroundType::menu_bar, {}),
            flat->background_insets(text, BackgroundType::menu_bar, {}));

  using layout::Orientation;
  EXPECT_EQ(look.slider_thumb_size(text, Orientation::horizontal),
            (gfx::Size{14, 22}));
  EXPECT_EQ(look.slider_thumb_size(text, Orientation::vertical),
            (gfx::Size{22, 14}));
  EXPECT_EQ(look.switch_size(text), (gfx::Size{46, 26}));
  EXPECT_EQ(look.scroll_bar_width(text, Orientation::vertical), 15);

  EXPECT_EQ(look.list_row_text_inset(text, ListKind::list), 8);
  EXPECT_EQ(look.list_row_text_inset(text, ListKind::sidebar_list), 8);
  EXPECT_EQ(look.list_row_text_inset(text, ListKind::outline),
            flat->list_row_text_inset(text, ListKind::outline));
  EXPECT_EQ(look.column_title_height(18), 22);
  EXPECT_EQ(look.column_title_height(30), 30);
  EXPECT_EQ(look.column_title_height(std::numeric_limits<float>::infinity()),
            22);
  EXPECT_EQ(look.column_title_height(std::nanf("")), 22);
}

TEST(ThemedControlLookTest, CentersCheckBoxesBesideTheirLabels) {
  // What is tested: mark_focus_insets() for a font 14 high, with a box of 12
  //   and with one higher than the label.
  // Success criteria: half of what the label's 21 pixels leave, rounded down,
  //   above and below; never less than the theme's room.
  // Why it matters: a box that is not centered stands beside its label
  //   crookedly, and without the room its focus ring is cut off.
  const SevenWideText text;
  EXPECT_EQ(TestLook().mark_focus_insets(text),
            (Insets{.left = 1, .top = 4, .right = 1, .bottom = 4}));
  ControlMeasures large = measures;
  large.mark_size = 30;
  EXPECT_EQ(TestLook({}, large).mark_focus_insets(text),
            (Insets{.left = 1, .top = 1, .right = 1, .bottom = 1}));
}

TEST(ThemedControlLookTest, DrawsTheOtherSliderPartsWithItsOwn) {
  // What is tested: draw_slider_bar() with one color, both
  //   draw_slider_triangle(), and both draw_scroll_bar_background().
  // Success criteria: the bar with two colors gets the one twice, the triangle
  //   is the thumb and uses up the same room, and the background of scroll
  //   bars draws nothing.
  // Why it matters: a look only draws the one bar and the one thumb. If the
  //   others did not lead there, sliders with a triangle would stay without.
  const TestLook look;
  constexpr auto level = layout::Orientation::horizontal;
  gfx::Rect rect = room;
  recorded([&](DrawContext& context) {
    look.draw_slider_bar(context, rect, panel, red, {}, level);
    look.draw_slider_triangle(context, rect, panel, {}, level);
    look.draw_slider_triangle(context, rect, panel, red, {}, level);
  });
  EXPECT_EQ(look.calls,
            (std::vector<std::string>{"bar in one color", "thumb", "thumb"}));
  EXPECT_EQ(rect.x0, room.x0 + 2);

  gfx::Rect other = room;
  EXPECT_EQ(recorded([&](DrawContext& context) {
              look.draw_scroll_bar_background(context, rect, other, panel, {},
                                              level);
            }),
            recorded([](DrawContext& /*context*/) {}));
  EXPECT_EQ(other, room);
}

TEST(ThemedControlLookTest, MarksSelectedRowsOnly) {
  // What is tested: draw_list_row() for a selected row, one under the mouse,
  //   and selected ones without area and with an edge that is no number.
  // Success criteria: the first is filled with the palette's color; the others
  //   draw nothing, and the canvas has nothing to discard.
  // Why it matters: rows have any size while a window is laid out. NewGUI's own
  //   method does not check them.
  const TestLook look;
  const auto drawn = [&](gfx::Rect row, ControlState state) {
    return recorded([&](DrawContext& context) {
      look.draw_list_row(context, row, panel, state, ListKind::list);
      EXPECT_EQ(context.canvas.discarded_operations(), 0U);
    });
  };
  const auto nothing = recorded([](DrawContext& /*context*/) {});
  EXPECT_EQ(drawn(room, ControlState::activated),
            recorded([](DrawContext& context) {
              context.canvas.fill_rect(
                  room, {.color = context.palette.get(
                             look::ColorRole::list_selected_background)});
            }));
  EXPECT_EQ(drawn(room, ControlState::hover), nothing);
  EXPECT_EQ(drawn({5, 5, 5, 5}, ControlState::activated), nothing);
  EXPECT_EQ(drawn({std::nanf(""), 0, 9, 9}, ControlState::activated), nothing);
}

TEST(ThemedControlLookTest, DecidesWhatNearlyAllThemesDo) {
  // What is tested: the methods without measures that a look need not
  //   override.
  // Success criteria: the flat look's layout of labels; rows drawn by the look,
  //   without dividers, bold titles or highlighted labels; lists and pages in
  //   the palette's colors; plain group titles.
  // Why it matters: a look that says nothing gets these. A change here changes
  //   all looks at once.
  const SevenWideText text;
  const auto flat = look::create_flat_look();
  const TestLook look;
  EXPECT_EQ(look.default_label_alignment(), flat->default_label_alignment());
  EXPECT_EQ(look.default_label_spacing(text),
            flat->default_label_spacing(text));
  EXPECT_EQ(look.default_item_spacing(text), flat->default_item_spacing(text));
  EXPECT_TRUE(look.list_rows_by_look());
  EXPECT_FALSE(look.bold_sorted_column_title());
  EXPECT_FALSE(look.column_row_dividers());
  EXPECT_FALSE(look.highlights_menu_field_label());
  EXPECT_EQ(look.group_label_font_role(), text::FontRole::plain);
  Palette palette;
  palette.set(look::ColorRole::list_background, white);
  palette.set(look::ColorRole::panel_background, panel);
  EXPECT_EQ(look.list_background(palette, ListKind::sidebar_list), white);
  EXPECT_EQ(look.tab_background(palette), panel);
}

TEST(TextViewHeightTest, HoldsALineOfThePlainFont) {
  // What is tested: text_view_height() for a font of 11 and 3 pixels.
  // Success criteria: both, a pixel for rounding and one above and below: 17.
  // Why it matters: text fields center their text by this height; the last row
  //   of its letters would be cut off if it were too low.
  EXPECT_EQ(lookcommon::text_view_height(SevenWideText()), 17);
}

}  // namespace
