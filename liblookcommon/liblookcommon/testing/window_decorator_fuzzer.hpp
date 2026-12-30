// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief fuzz_window_decorator(): a fuzz target's input as the state of a
/// look's window frame.

#include <libngui/look/control_look.hpp>

#include <cstdint>
#include <span>

namespace lookcommon::testing {

/// Gives the window frame of \a look the state a window hands it - any window
/// look, flags, content size, focus, title, pressed button and part under the
/// mouse -, draws it and checks its geometry.
///
/// The input is read as one state, then as points the frame is asked about. A
/// broken invariant, or a look without a window frame, ends the program with
/// std::abort().
/// \param look The look.
/// \param data The input, any bytes.
void fuzz_window_decorator(const ngui::look::ControlLook& look,
                           std::span<const std::uint8_t> data);

}  // namespace lookcommon::testing
