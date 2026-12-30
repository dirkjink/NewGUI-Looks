// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/testing/control_look_fuzzer.hpp>
#include <liblookcommon/testing/window_decorator_fuzzer.hpp>

#include <gtest/gtest.h>
#include <libngui/look/flat_look.hpp>
#include <libngui/look/palette.hpp>

#include <cstdint>
#include <random>
#include <vector>

namespace {

using lookcommon::testing::ControlLookFuzzer;
using ngui::look::Palette;

// \a first, then 400 bytes that are the same in every run.
std::vector<std::uint8_t> input_of(std::uint8_t first) {
  std::minstd_rand numbers(first + 1U);
  std::vector<std::uint8_t> input{first};
  for (int i = 0; i < 400; i++) {
    input.push_back(static_cast<std::uint8_t>(numbers() >> 8U));
  }
  return input;
}

TEST(ControlLookFuzzerTest, AcceptsNewGuisFlatLook) {
  // What is tested: ControlLookFuzzer with NewGUI's flat look: the empty input
  //   and one for each first byte, so for every method with both palettes.
  // Success criteria: no invariant breaks.
  // Why it matters: the looks draw their labels with the flat look; a driver
  //   that rejected it would report faults that are none of theirs.
  const ControlLookFuzzer fuzzer(ngui::look::create_flat_look(),
                                 Palette::light(), Palette::dark(),
                                 {.spacing = 1, .lines = 2});
  fuzzer.run({});
  for (int first = 0; first < 256; first++) {
    fuzzer.run(input_of(static_cast<std::uint8_t>(first)));
  }
}

TEST(ControlLookFuzzerDeathTest, AbortsWhenAnInvariantBreaks) {
  // What is tested: a call that draws hash marks (method 39) under a limit
  //   that allows none.
  // Success criteria: the program aborts.
  // Why it matters: an abort is the only sign libFuzzer and the regression run
  //   have; a driver that went on would let every fault pass.
  const ControlLookFuzzer fuzzer(ngui::look::create_flat_look(),
                                 Palette::light(), Palette::dark(),
                                 {.spacing = 1, .lines = 0});
  // the rectangle {0, 0, 128, 16}, color, state, borders, horizontal, five
  // marks, on both sides
  const std::vector<std::uint8_t> marks{39, 0, 0, 0, 0, 4, 0, 0, 128, 0, 0, 0,
                                        0,  0, 0, 0, 0, 0, 0, 0, 0,   0, 5, 3};
  EXPECT_DEATH(fuzzer.run(marks), "");
}

TEST(WindowDecoratorFuzzerTest, AcceptsNewGuisFlatLook) {
  // What is tested: fuzz_window_decorator() with the window frame of NewGUI's
  //   flat look: the empty input and one for each window look.
  // Success criteria: no invariant breaks.
  // Why it matters: what the driver demands of a frame is NewGUI's contract;
  //   NewGUI's own frame has to meet it.
  const auto look = ngui::look::create_flat_look();
  lookcommon::testing::fuzz_window_decorator(*look, {});
  for (std::uint8_t first = 0; first < 60; first++) {
    lookcommon::testing::fuzz_window_decorator(*look, input_of(first));
  }
}

}  // namespace
