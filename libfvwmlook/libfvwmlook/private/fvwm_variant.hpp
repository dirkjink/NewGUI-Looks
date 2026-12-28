// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/look/control_look.hpp>

#include <memory>

namespace fvwmlook::details {

/// \return A new look fvwm, for the library and for the plugin.
[[nodiscard]] std::unique_ptr<ngui::look::ControlLook> make_fvwm_look();

}  // namespace fvwmlook::details
