// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/look/control_look.hpp>
#include <libngui/text/text_system.hpp>

namespace jugendstillook::details {

inline constexpr ngui::look::LookFont federant{.family = "Federant",
                                               .style = "Regular"};
inline constexpr ngui::look::LookFont federo{.family = "Federo",
                                             .style = "Regular"};

[[nodiscard]] ngui::text::FontSpec body_font(
    const ngui::text::TextSystem& system);

[[nodiscard]] ngui::text::FontSpec title_font(
    const ngui::text::TextSystem& system);

}  // namespace jugendstillook::details
