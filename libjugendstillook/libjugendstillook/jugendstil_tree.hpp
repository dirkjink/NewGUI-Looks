// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief An outline list with botanical entries and an optional ornamental
/// frame.

#include <libjugendstillook/export.hpp>

#include <libngui/view.hpp>
#include <libngui/widgets/list_view.hpp>
#include <libngui/widgets/outline_list_view.hpp>
#include <libngui/widgets/string_item.hpp>

#include <cstdint>
#include <memory>
#include <string_view>

namespace jugendstillook {

/// The motif next to a leaf. Parents show an open or closed folder.
enum class TreeFlower : std::uint8_t {
  leaf,        ///< A green leaf, used by default.
  poppy,       ///< Red poppy.
  iris,        ///< Violet iris.
  water_lily,  ///< Pale pink water lily.
  cornflower,  ///< Blue cornflower.
  sunflower    ///< Yellow sunflower.
};

/// A row in the outline. The item factory copies both strings.
struct TreeEntry {
  std::string_view label;   ///< The name at the left.
  std::uint32_t level = 0;  ///< Zero for a root, one more for each child.
  // Keep the field optional for aggregate initialization with
  // -Wmissing-field-initializers.
  // NOLINTNEXTLINE(readability-redundant-member-init)
  std::string_view detail = {};  ///< Optional secondary text at the right.
  TreeFlower flower = TreeFlower::leaf;  ///< Leaf icon.
  bool expanded = true;  ///< Initial state if this entry has children.
};

/// Creates a native outline list with curved branches, folders and counts.
/// Add entries with create_tree_item(). The normal selection, messaging and
/// accessibility APIs of OutlineListView apply. Other looks draw a plain
/// outline list.
/// \param name View name used for lookup and scripting.
/// \param type Single or multiple selection.
/// \return The list. It can stand alone or be passed to frame_tree().
[[nodiscard]] LIBJUGENDSTILLOOK_EXPORT
    std::unique_ptr<ngui::widgets::OutlineListView>
    create_tree(std::string_view name,
                ngui::widgets::ListViewType type =
                    ngui::widgets::ListViewType::single_selection);

/// Creates one row. An icon set on the returned item takes priority over a
/// leaf motif. The list infers folders and counts from the hierarchy.
/// \param entry Label, level, detail, motif and initial expansion.
/// \return An item for OutlineListView::add_item() or add_list().
[[nodiscard]] LIBJUGENDSTILLOOK_EXPORT
    std::unique_ptr<ngui::widgets::StringItem>
    create_tree_item(TreeEntry entry);

/// Adds the floral title, two scroll bars, clear-selection button and
/// return-to-origin button from the TreeView design.
/// \param tree The list to take over, usually from create_tree().
/// \param title The heading and accessible name of the tree, copied.
/// \return A resizable view, or nullptr for a null list. The list remains
/// available under its original name.
[[nodiscard]] LIBJUGENDSTILLOOK_EXPORT std::unique_ptr<ngui::View> frame_tree(
    std::unique_ptr<ngui::widgets::OutlineListView> tree,
    std::string_view title);

}  // namespace jugendstillook
