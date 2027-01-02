// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libjugendstillook/jugendstil_tree.hpp>

#include <libngui/view.hpp>

#include <array>
#include <memory>
#include <utility>

namespace jugendstillook::example {

inline std::unique_ptr<ngui::View> flower_archive() {
  constexpr auto entries = std::to_array<TreeEntry>({
      {.label = "Naturstudien", .level = 0},
      {.label = "Wiesenblumen", .level = 1},
      {.label = "Klatschmohn",
       .level = 2,
       .detail = "Papaver rhoeas",
       .flower = TreeFlower::poppy},
      {.label = "Kornblume",
       .level = 2,
       .detail = "Centaurea cyanus",
       .flower = TreeFlower::cornflower},
      {.label = "Am Teich", .level = 1},
      {.label = "Schwertlilie",
       .level = 2,
       .detail = "Iris germanica",
       .flower = TreeFlower::iris},
      {.label = "Weiße Seerose",
       .level = 2,
       .detail = "Nymphaea alba",
       .flower = TreeFlower::water_lily},
      {.label = "Sommergarten", .level = 1, .expanded = false},
      {.label = "Sonnenblume",
       .level = 2,
       .detail = "Helianthus annuus",
       .flower = TreeFlower::sunflower},
      {.label = "Rosa Seerose",
       .level = 2,
       .detail = "Farbstudie",
       .flower = TreeFlower::water_lily},
      {.label = "Ornamente", .level = 0},
      {.label = "Bordüren", .level = 1},
      {.label = "Klatschmohn mit einer liegenden Blüte, einer offenen Blüte "
                "und einer geschlossenen Knospe",
       .level = 2,
       .detail = "Breite Bordüre",
       .flower = TreeFlower::poppy},
      {.label = "Schwertlilien am Wasser",
       .level = 2,
       .detail = "Wandfries",
       .flower = TreeFlower::iris},
      {.label = "Kornblumen im Ährenkranz",
       .level = 2,
       .detail = "Zierleiste",
       .flower = TreeFlower::cornflower},
      {.label = "Tapeten", .level = 1},
      {.label = "Elfenbein mit feinen Ranken", .level = 2},
      {.label = "Seerosen auf tiefgrünem Grund",
       .level = 2,
       .flower = TreeFlower::water_lily},
      {.label = "Eckornamente", .level = 1, .expanded = false},
      {.label = "Sonnenblume mit zwei Knospen",
       .level = 2,
       .flower = TreeFlower::sunflower},
      {.label = "Geschwungener Blattzweig", .level = 2},
      {.label = "Druckvorlagen", .level = 0, .expanded = false},
      {.label = "Briefpapier", .level = 1, .expanded = false},
      {.label = "Kornblumen im Frühsommer",
       .level = 2,
       .flower = TreeFlower::cornflower},
      {.label = "Mohnknospe mit Goldrand",
       .level = 2,
       .flower = TreeFlower::poppy},
      {.label = "Bucheinbände", .level = 1, .expanded = false},
      {.label = "Sonnenblume im Oval",
       .level = 2,
       .flower = TreeFlower::sunflower},
      {.label = "Schwertlilie mit goldenen Ranken",
       .level = 2,
       .flower = TreeFlower::iris},
  });
  auto tree = create_tree("archive");
  for (const auto& entry : entries) {
    tree->add_item(create_tree_item(entry));
  }
  tree->select(2);
  return frame_tree(std::move(tree), "Blütenarchiv");
}

}  // namespace jugendstillook::example
