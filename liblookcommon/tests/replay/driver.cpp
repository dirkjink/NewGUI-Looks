// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>

// libFuzzer's entry point; the name is fixed by libFuzzer.
// NOLINTNEXTLINE(readability-identifier-naming)
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* bytes,
                                      std::size_t byte_count) {
  // Stands for a look's fuzz target in the tests of lookcommon::fuzz_main:
  // the input "broken" ends the program with an error, as a broken invariant
  // does, every other one is fine. No std::abort(): before CMake 3.30, CTest
  // counts a crash as a failure in spite of WILL_FAIL.
  const std::span<const std::uint8_t> data(bytes, byte_count);
  if (!data.empty() && data.front() == 'b') {
    std::_Exit(3);
  }
  return 0;
}
