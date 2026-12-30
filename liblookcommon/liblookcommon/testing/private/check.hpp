// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdlib>

namespace lookcommon::testing::details {

/// Ends the run when an invariant of the code under test breaks: an abort is
/// a finding for libFuzzer and a failed test in the regression run.
/// \param holds Whether the invariant holds.
inline void check(bool holds) {
  if (!holds) {
    std::abort();
  }
}

}  // namespace lookcommon::testing::details
