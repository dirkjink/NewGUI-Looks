// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/look/control_look.hpp>

#include <memory>

namespace ctwmlook::details {

/// \return A new look ctwm, for the library and for the plugin.
[[nodiscard]] std::unique_ptr<ngui::look::ControlLook> make_ctwm_look();

}  // namespace ctwmlook::details
