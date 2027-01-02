// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/jugendstil_look.hpp>
#include <libjugendstillook/jugendstil_tree.hpp>

#include <examples/flower_archive.hpp>
#include <gtest/gtest.h>
#include <liblookcommon/testing/controls.hpp>
#include <liblookcommon/testing/pixels.hpp>
#include <liblookcommon/testing/text_systems.hpp>
#include <libngui/app_defs.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/path.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/message.hpp>
#include <libngui/test/image.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/view.hpp>
#include <libngui/widgets/list_item.hpp>
#include <libngui/widgets/list_view.hpp>
#include <libngui/widgets/outline_list_view.hpp>
#include <libngui/widgets/scroll_bar.hpp>
#include <libngui/widgets/string_item.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace {
using namespace ngui;
using namespace jugendstillook;
using look::ControlState;
using look::ListKind;
using lookcommon::testing::draw_control;
using lookcommon::testing::is_near;
using widgets::OutlineListView;

std::vector<gfx::GlyphRunRecord> runs_of(View& view,
                                         const text::TextSystem& system) {
  gfx::Canvas canvas(view.bounds());
  const gfx::extension::Caps caps;
  const auto palette = jugendstil_palette(false);
  look::DrawContext ctx{.canvas = canvas,
                        .caps = caps,
                        .palette = palette,
                        .text = system,
                        .scale = 1};
  view.draw(ctx);
  std::vector<gfx::GlyphRunRecord> runs;
  const auto list = canvas.finish();
  for (const gfx::Op op : list->ops()) {
    if (op.code() == gfx::OpCode::draw_glyph_run) {
      runs.push_back(op.as<gfx::GlyphRunRecord>());
    }
  }
  return runs;
}

// Every glyph has an empty outline, as a color bitmap has.
class BitmapText final : public lookcommon::testing::SevenWideText {
 public:
  explicit BitmapText(bool blank) : blank_(blank) {}
  [[nodiscard]] text::ShapedText shape(std::string_view value,
                                       text::FontRole role) const override {
    auto shaped = SevenWideText::shape(value, role);
    shaped.text = std::string(value.size(), blank_ ? ' ' : 'x');
    for (std::uint32_t i = 0; i < value.size(); ++i) {
      shaped.clusters.push_back(i);
    }
    return shaped;
  }
  [[nodiscard]] std::optional<gfx::Path> glyph_outline(
      gfx::FontId /*font*/, std::uint32_t /*glyph*/,
      float /*size*/) const override {
    return gfx::Path{};
  }

 private:
  bool blank_;
};

class JugendstilTreeTest : public ::testing::Test {
 protected:
  void SetUp() override {
    auto& registry = look::LookRegistry::get_default();
    previous_ = registry.current()->info().id;
    if (!std::ranges::contains(registry.ids(), jugendstil_look_id)) {
      ASSERT_TRUE(register_jugendstil_look(registry));
    }
    ASSERT_TRUE(registry.set_current(jugendstil_look_id));
  }
  void TearDown() override {
    EXPECT_TRUE(look::LookRegistry::get_default().set_current(previous_));
  }

 private:
  std::string previous_;
};

TEST_F(JugendstilTreeTest, DrawsOrdinaryOutlineRows) {
  // What is tested: the look hooks used by an unmodified OutlineListView.
  // Success criteria: indentation moves the drawing and its hit area together.
  // The selection has a gold inner edge in both variants of the outline.
  // Why it matters: the look is also loaded as a plugin by existing apps.
  const auto look = create_jugendstil_look();
  const auto& text = text::TextSystem::get_default();
  for (const auto kind : {ListKind::outline, ListKind::sidebar_outline}) {
    const gfx::Rect row{0, 0, 280, 36};
    const auto root = look->outline_row(text, row, 0, kind);
    const auto nested = look->outline_row(text, row, 2, kind);
    EXPECT_GT(nested.latch.x0, root.latch.x0);
    EXPECT_GT(nested.latch.width(), nested.latch.height());
    EXPECT_LE(nested.latch.x1, nested.content_left);
    EXPECT_LT(nested.content_left, row.x1);
    const auto draw = [&](bool open) {
      return draw_control(
          *look, jugendstil_palette(false), row.width(), row.height(),
          [&](const look::ControlLook& style, look::DrawContext& ctx,
              gfx::Rect& area) {
            style.draw_list_row(ctx, area, {}, ControlState::activated, kind);
            style.draw_list_latch(ctx, nested.latch, {}, open, {}, kind);
          });
    };
    const auto folded = draw(false);
    EXPECT_NE(folded, draw(true));
    EXPECT_TRUE(is_near(folded.at(240, 16), 0x195444));
    EXPECT_GT(folded.at(240, 3).r, folded.at(240, 16).r);
  }
}

TEST_F(JugendstilTreeTest, KeepsTheArchiveHierarchyAndSelection) {
  // What is tested: the example populated as a native outline.
  // Success criteria: initial folders, direct children, labels and selection
  // match the archive, including the entries hidden behind closed folders.
  // Why it matters: paths, badges and accessibility refer to the same data.
  const auto frame = example::flower_archive();
  auto* tree = dynamic_cast<OutlineListView*>(frame->find_view("archive"));
  ASSERT_NE(tree, nullptr);
  ASSERT_EQ(tree->full_list_count_items(), 28);
  EXPECT_EQ(tree->count_items(), 18);
  EXPECT_EQ(tree->current_selection(), 2);
  auto* root = tree->item_at(0);
  auto* meadow = tree->item_at(1);
  auto* poppy = tree->item_at(2);
  ASSERT_NE(poppy, nullptr);
  EXPECT_EQ(tree->superitem(poppy), meadow);
  EXPECT_EQ(tree->count_items_under(root, true), 3);
  EXPECT_EQ(tree->count_items_under(meadow, true), 2);
  EXPECT_EQ(poppy->accessible_name(), "Klatschmohn, Papaver rhoeas");
  tree->collapse(meadow);
  EXPECT_EQ(tree->count_items(), 16);
  EXPECT_EQ(tree->current_selection(), 1);
  tree->expand(meadow);
  EXPECT_EQ(tree->item_at(2), poppy);
  tree->collapse(root);
  EXPECT_EQ(tree->current_selection(), 0);
  tree->expand(root);
  EXPECT_EQ(tree->count_items(), 18);
  EXPECT_EQ(tree->full_list_item_at(2), poppy);
}

TEST_F(JugendstilTreeTest, SupportsMultipleSelectionAndBranchInvocation) {
  // What is tested: ownership, multiple selection, Escape and invoking a
  // branch. Success criteria: temporary text survives, multiple leaves can be
  // selected, and the default invocation toggles a branch without losing its
  // contents. Why it matters: applications retain normal NewGUI item and input
  // handling.
  auto tree = create_tree("botany", widgets::ListViewType::multiple_selection);
  ASSERT_TRUE(tree->add_item(create_tree_item({.label = "Flowers"})));
  for (const auto* name : {"Iris", "Poppy"}) {
    const std::string owned{name};
    ASSERT_TRUE(tree->add_item(create_tree_item({.label = owned, .level = 1})));
  }
  EXPECT_EQ(tree->item_at(2)->accessible_name(), "Poppy");
  tree->select(1);
  tree->select(2, true);
  EXPECT_EQ(tree->current_selection(1), 2);
  tree->key_down(std::string_view(&keys::escape, 1));
  EXPECT_EQ(tree->current_selection(), -1);
  tree->select(0);
  EXPECT_TRUE(tree->invoke());
  EXPECT_EQ(tree->count_items(), 1);
  EXPECT_TRUE(tree->invoke());
  EXPECT_EQ(tree->count_items(), 3);
  EXPECT_EQ(frame_tree(nullptr, ""), nullptr);
}

TEST_F(JugendstilTreeTest, PaintsRealRowsAndBotanicalMotifs) {
  // What is tested: drawing three levels of the outline on both palettes.
  // Success criteria: the selected poppy and its parent share one stem,
  // and a different palette or selection changes the drawing.
  // Why it matters: the picture must follow application data and font size.
  const auto look = create_jugendstil_look();
  auto tree = create_tree("flowers");
  tree->resize_to(380, 140);
  ASSERT_TRUE(tree->add_item(create_tree_item({.label = "Nature"})));
  ASSERT_TRUE(
      tree->add_item(create_tree_item({.label = "Meadow", .level = 1})));
  ASSERT_TRUE(tree->add_item(create_tree_item({.label = "Poppy",
                                               .level = 2,
                                               .detail = "Papaver rhoeas",
                                               .flower = TreeFlower::poppy})));
  tree->frame_resized(380, 140);
  const auto unit =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 17;
  const auto frame = tree->item_frame(2);
  const auto middle = static_cast<int>((frame.y0 + frame.y1) / 2);
  EXPECT_EQ(frame.height(), std::ceil(36 * unit));
  const auto draw = [&](bool dark) {
    return draw_control(*look, jugendstil_palette(dark), 380, 140,
                        [&](const look::ControlLook&, look::DrawContext& ctx,
                            gfx::Rect&) { tree->draw(ctx); });
  };
  const auto plain = draw(false);
  EXPECT_TRUE(is_near(plain.at(345, middle), 0xFFF9E9));
  tree->select(2);
  const auto selected = draw(false);
  EXPECT_TRUE(is_near(selected.at(345, middle), 0x195444));
  EXPECT_FALSE(plain == selected);
  EXPECT_FALSE(selected == draw(true));
  const auto step = std::min(34 * unit, 380 * .085F);
  const auto parent = static_cast<int>(std::round((21 * unit) + step));
  const auto stem = static_cast<int>(frame.y0) + 1;
  EXPECT_GT(
      std::max(selected.at(parent, stem).r, selected.at(parent - 1, stem).r),
      60);
  const auto flower = static_cast<int>((55 * unit) + (2 * step));
  const auto red = selected.at(flower + 4, middle);
  EXPECT_GT(red.r, red.g);
}

TEST_F(JugendstilTreeTest, SwitchesBackToAnOrdinaryOutline) {
  // What is tested: changing looks on a populated tree in a running host.
  // Success criteria: Flat measures the rows as ordinary string items.
  // Returning to Jugendstil restores the original size and selection.
  // Why it matters: the same sidebar must work with other look plugins.
  auto& registry = look::LookRegistry::get_default();
  auto frame = example::flower_archive();
  auto* tree = dynamic_cast<OutlineListView*>(frame->find_view("archive"));
  ASSERT_NE(tree, nullptr);
  tree->resize_to(750, 300);
  tree->frame_resized(750, 300);
  const auto original = tree->item_frame(2);
  ASSERT_TRUE(registry.set_current("flat"));
  tree->frame_resized(750, 300);
  OutlineListView ordinary("plain");
  ordinary.resize_to(750, 300);
  ASSERT_TRUE(
      ordinary.add_item(std::make_unique<widgets::StringItem>("Klatschmohn")));
  ordinary.frame_resized(750, 300);
  EXPECT_EQ(tree->item_frame(2).height(), ordinary.item_frame(0).height());
  EXPECT_NE(tree->item_frame(2).height(), original.height());
  ASSERT_TRUE(registry.set_current(jugendstil_look_id));
  tree->frame_resized(750, 300);
  EXPECT_EQ(tree->item_frame(2), original);
  EXPECT_EQ(tree->current_selection(), 2);
}

TEST_F(JugendstilTreeTest, ReflowsDetailsWhenResized) {
  // What is tested: the same rows measured at two viewport widths.
  // Success criteria: only the row with a detail grows at narrow widths.
  // Its entire new height belongs to that row. Returning to the original
  // width restores its old geometry and the selection persists.
  // Why it matters: a second line must not steal a click from the next row.
  auto frame = example::flower_archive();
  auto* tree = dynamic_cast<OutlineListView*>(frame->find_view("archive"));
  ASSERT_NE(tree, nullptr);
  const auto resize = [&](float width) {
    tree->resize_to(width, 280);
    tree->frame_resized(width, 280);
  };
  resize(750);
  const auto parent = tree->item_frame(1);
  const auto poppy = tree->item_frame(2);
  resize(220);
  EXPECT_EQ(tree->item_frame(1).height(), parent.height());
  const auto stacked = tree->item_frame(2);
  EXPECT_GT(stacked.height(), poppy.height());
  EXPECT_EQ(tree->index_of({140, stacked.y1 - 1}), 2);
  EXPECT_EQ(tree->index_of({140, stacked.y1 + 1}), 3);
  resize(750);
  EXPECT_EQ(tree->item_frame(2), poppy);
  EXPECT_EQ(tree->current_selection(), 2);
}

TEST_F(JugendstilTreeTest, FitsTheScrollBarsToTheVisibleTree) {
  // What is tested: the framed example's two native scroll bars after a resize.
  // Success criteria: the widest label, including its detail, is reachable
  // even where the scroll bar is longer than the viewport.
  // Why it matters: a decorative margin must not cut off the last word.
  auto frame = example::flower_archive();
  auto* tree = dynamic_cast<OutlineListView*>(frame->find_view("archive"));
  ASSERT_NE(tree, nullptr);
  frame->resize_to(490, 310);
  frame->layout(true);
  auto* horizontal =
      dynamic_cast<widgets::ScrollBar*>(frame->find_view("tree_horizontal"));
  auto* vertical =
      dynamic_cast<widgets::ScrollBar*>(frame->find_view("tree_vertical"));
  ASSERT_NE(horizontal, nullptr);
  ASSERT_NE(vertical, nullptr);
  ASSERT_NE(frame->find_view("tree_clear"), nullptr);
  ASSERT_NE(frame->find_view("tree_home"), nullptr);
  EXPECT_GT(horizontal->bounds().width(), tree->bounds().width());
  tree->frame_resized(tree->bounds().width(), tree->bounds().height());
  const auto* longest = tree->full_list_item_at(12);
  ASSERT_NE(longest, nullptr);
  const auto unit =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 17;
  const auto needed = longest->width() + (79 * unit) +
                      (2 * std::min(tree->bounds().width() * .085F, 34 * unit));
  float width = 0;
  float height = 0;
  tree->get_preferred_size(&width, &height);
  EXPECT_GE(width - horizontal->bounds().width() + tree->bounds().width() + .5F,
            needed);
  EXPECT_GT(height, tree->bounds().height());
  EXPECT_GT(vertical->bounds().height(), 0);
  EXPECT_GT(vertical->frame().x0, tree->frame().x1);
  EXPECT_GT(horizontal->frame().y0, tree->frame().y1);
}

TEST_F(JugendstilTreeTest, LetsGoOfAListTakenOut) {
  // What is tested: taking the list out of its frame, destroyed or kept.
  // Success criteria: layout, drawing and both buttons' messages work without
  // the list. A list that is kept retains its place and selection.
  // Why it matters: the list is public, and a stale pointer to it would make
  // the next layout use freed memory.
  for (const bool keep : {false, true}) {
    const auto frame = example::flower_archive();
    frame->resize_to(490, 310);
    frame->layout(true);
    auto* tree = dynamic_cast<OutlineListView*>(frame->find_view("archive"));
    ASSERT_NE(tree, nullptr);
    auto taken = tree->remove_self();
    ASSERT_NE(taken, nullptr);
    const auto place = taken->frame();
    if (!keep) {
      taken.reset();
    }
    for (const auto* name : {"tree_horizontal", "tree_vertical"}) {
      const auto* bar =
          dynamic_cast<widgets::ScrollBar*>(frame->find_view(name));
      ASSERT_NE(bar, nullptr);
      EXPECT_EQ(bar->target(), nullptr);
    }
    frame->resize_to(600, 400);
    frame->layout(true);
    (void)runs_of(*frame, text::TextSystem::get_default());
    for (const auto code : {four_char_code("JCLR"), four_char_code("JTOP")}) {
      Message message(code);
      frame->message_received(&message);
    }
    if (keep) {
      EXPECT_EQ(taken->frame(), place);
      EXPECT_EQ(tree->current_selection(), 2);
    }
  }
}

TEST_F(JugendstilTreeTest, DrawsEntriesInAnOrdinaryList) {
  // What is tested: an entry and a StringItem in a plain OutlineListView.
  // Success criteria: both have the same row and the same baseline.
  // Why it matters: the factory promises items for any outline list.
  const lookcommon::testing::SevenWideText system;
  std::vector<gfx::Rect> rows;
  std::vector<float> baselines;
  for (const bool entry : {false, true}) {
    OutlineListView list("plain");
    list.resize_to(300, 200);
    ASSERT_TRUE(list.add_item(
        entry ? create_tree_item({.label = "Iris", .detail = "Iris sibirica"})
              : std::make_unique<widgets::StringItem>("Iris")));
    list.item_at(0)->update(&list, system, nullptr);
    const auto runs = runs_of(list, system);
    ASSERT_EQ(runs.size(), 1U);
    rows.push_back(list.item_frame(0));
    baselines.push_back(runs.front().origin.y);
  }
  EXPECT_EQ(rows[0], rows[1]);
  EXPECT_EQ(baselines[0], baselines[1]);
  EXPECT_GT(baselines[1], rows[1].y0 + 5);
}

TEST_F(JugendstilTreeTest, TogglesABranchThatSkipsALevel) {
  // What is tested: invoking a folder whose only child is two levels deeper.
  // Success criteria: each invocation closes or opens the branch.
  // Why it matters: the row shows a folder, so Enter must work on it.
  auto tree = create_tree("sparse");
  ASSERT_TRUE(tree->add_item(create_tree_item({.label = "Flowers"})));
  ASSERT_TRUE(tree->add_item(create_tree_item({.label = "Iris", .level = 2})));
  tree->select(0);
  EXPECT_TRUE(tree->invoke());
  EXPECT_EQ(tree->count_items(), 1);
  EXPECT_TRUE(tree->invoke());
  EXPECT_EQ(tree->count_items(), 2);
}

TEST_F(JugendstilTreeTest, KeepsShiftAndWheelHorizontal) {
  // What is tested: Shift and the wheel up to and beyond both ends.
  // Success criteria: the horizontal bar reaches each end and the vertical
  // bar never moves.
  // Why it matters: one notch too many must not lose the reader's row.
  auto frame = example::flower_archive();
  frame->resize_to(300, 210);
  frame->layout(true);
  auto* tree = dynamic_cast<OutlineListView*>(frame->find_view("archive"));
  ASSERT_NE(tree, nullptr);
  tree->frame_resized(tree->bounds().width(), tree->bounds().height());
  auto* across = tree->scroll_bar(layout::Orientation::horizontal);
  auto* down = tree->scroll_bar(layout::Orientation::vertical);
  ASSERT_NE(across, nullptr);
  ASSERT_NE(down, nullptr);
  ASSERT_GT(across->range().max, 0);
  ASSERT_GT(down->range().max, 20);
  down->set_value(10);
  for (const float notch : {1.0F, -1.0F}) {
    for (int i = 0; i < 100; ++i) {
      Message wheel(msg_mouse_wheel_changed);
      ASSERT_TRUE(wheel.add_float("be:wheel_delta_y", notch));
      ASSERT_TRUE(add_modifiers(wheel, Modifier::shift));
      tree->message_received(&wheel);
    }
    EXPECT_EQ(across->value(), notch > 0 ? across->range().max : 0);
    EXPECT_EQ(down->value(), 10);
  }
}

TEST_F(JugendstilTreeTest, DrawsBitmapGlyphsInDetails) {
  // What is tested: a detail whose glyphs have empty outlines.
  // Success criteria: visible characters are drawn as a glyph run beside the
  // label's; spaces alone still take the slanted path.
  // Why it matters: an emoji has no outline and would vanish from the row.
  for (const bool blank : {false, true}) {
    const BitmapText system(blank);
    auto tree = create_tree("emoji");
    tree->resize_to(500, 60);
    ASSERT_TRUE(
        tree->add_item(create_tree_item({.label = "Mohn", .detail = "abc"})));
    tree->item_at(0)->update(tree.get(), system, nullptr);
    EXPECT_EQ(runs_of(*tree, system).size(), blank ? 1U : 2U);
  }
}
}  // namespace
