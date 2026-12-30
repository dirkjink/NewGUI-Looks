// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace lookcommon::testing::details {

/// Reads the arguments of the calls from a fuzz target's input; past its end,
/// every value is 0. How many bytes a value takes is part of the format of the
/// looks' corpora.
class FuzzInput {
 public:
  explicit FuzzInput(std::span<const std::uint8_t> data) : data_(data) {}

  [[nodiscard]] bool at_end() const { return data_.empty(); }

  std::uint8_t byte() {
    if (data_.empty()) {
      return 0;
    }
    const std::uint8_t byte = data_.front();
    data_ = data_.subspan(1);
    return byte;
  }

  std::uint32_t bits() {
    std::uint32_t bits = 0;
    for (int i = 0; i < 4; i++) {
      bits = (bits << 8) | byte();
    }
    return bits;
  }

  /// 0 to 1, in steps of 1/255.
  float unit() { return static_cast<float>(byte()) / 255.0F; }

  /// A coordinate in eighths of a point, -4096 to +4096: views have any size,
  /// also an empty or inverted one.
  float coordinate() { return static_cast<float>(word()) / 8.0F; }

  /// A length or coordinate of a window in quarter points, -8192 to +8192.
  float length() { return static_cast<float>(word()) / 4.0F; }

  ngui::gfx::Rect rect() {
    return {coordinate(), coordinate(), coordinate(), coordinate()};
  }

  ngui::gfx::Color color() { return {unit(), unit(), unit(), unit()}; }

  ngui::layout::Orientation orientation() {
    return byte() % 2 == 0 ? ngui::layout::Orientation::horizontal
                           : ngui::layout::Orientation::vertical;
  }

  /// Up to \a longest bytes as they come: labels and titles are UTF-8 from
  /// anywhere, valid or not. The text lies in the input.
  std::string_view text(std::size_t longest) {
    // Read before asking for the size: as arguments of one call, the compiler
    // may evaluate the two in any order.
    const std::size_t wanted = byte() % (longest + 1);
    const std::size_t length = std::min(wanted, data_.size());
    // The input is unsigned bytes, a text is char.
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
    const std::string_view text(reinterpret_cast<const char*>(data_.data()),
                                length);
    data_ = data_.subspan(length);
    return text;
  }

 private:
  std::int16_t word() {
    const int high = byte();
    return static_cast<std::int16_t>((high << 8) | byte());
  }

  std::span<const std::uint8_t> data_;
};

}  // namespace lookcommon::testing::details
