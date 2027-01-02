// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/jugendstil_look.hpp>
#include <libjugendstillook/jugendstil_tree.hpp>

#include <examples/flower_archive.hpp>
#include <gtest/gtest.h>
#include <liblookcommon/testing/controls.hpp>
#include <liblookcommon/testing/pixels.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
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
#include <memory>
#include <string>
#include <string_view>

namespace {
using namespace ngui;
using namespace jugendstillook;
using look::ControlState;
using look::ListKind;
using lookcommon::testing::draw_control;
using lookcommon::testing::is_near;
using widgets::OutlineListView;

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
}  // namespace
