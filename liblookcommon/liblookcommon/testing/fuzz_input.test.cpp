// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/testing/private/fuzz_input.hpp>

#include <libngui/gfx/rect.hpp>

#include <array>
#include <cstdint>

namespace {

using lookcommon::testing::details::FuzzInput;

}  // namespace

int main() {
  // What is tested: the numbers FuzzInput reads: a coordinate, a length, bits
  //   and a rectangle, in the order of the bytes.
  // Success criteria: two bytes each, the high one first and signed, in
  //   eighths and quarters; four bytes of bits; the sides in the order left,
  //   top, right, bottom.
  // Why it matters: this is the format of the looks' corpora. Read otherwise,
  //   an input that once found a fault would no longer lead to it.
  constexpr std::array<std::uint8_t, 16> numbers{
      0x00, 0x08, 0xFF, 0xFC, 1, 2, 3, 4, 0, 8, 0, 16, 0, 24, 0, 32};
  FuzzInput input(numbers);
  if (input.coordinate() != 1 || input.length() != -1 ||
      input.bits() != 0x01020304U ||
      input.rect() != ngui::gfx::Rect{1, 2, 3, 4} || !input.at_end()) {
    return 1;
  }

  // What is tested: a text that says it is longer than the input, and values
  //   past the end.
  // Success criteria: the text ends with the input; then every value is 0.
  // Why it matters: libFuzzer cuts inputs anywhere; the driver itself must not
  //   read beyond them.
  constexpr std::array<std::uint8_t, 3> cut{32, 'a', 'b'};
  FuzzInput rest(cut);
  if (rest.text(32) != "ab" || !rest.at_end() || rest.byte() != 0 ||
      rest.bits() != 0 || !rest.text(32).empty()) {
    return 2;
  }
  return 0;
}
