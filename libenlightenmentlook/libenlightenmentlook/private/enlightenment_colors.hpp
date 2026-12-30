// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <liblookcommon/shadow.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

namespace enlightenmentlook::details {

using lookcommon::draw_shadow;
using lookcommon::hex;
using lookcommon::over;
using lookcommon::Shade;
using lookcommon::Shadow;

/// The accent colors of the theme's two variants, used unless the system has
/// another one: gray in the light variant, blue in the dark one.
inline constexpr Shade accents{.light = hex(0x778899), .dark = hex(0x3399FF)};

/// \param one An opaque color.
/// \param other Another one.
/// \return Their contrast as WCAG 2 defines it, 1 to 21.
[[nodiscard]] float contrast(const ngui::gfx::Color& one,
                             const ngui::gfx::Color& other);

/// The color of text and signs on the accent and on what the mouse holds.
inline constexpr Shade strong_text{.light = hex(0xE0E0E0),
                                   .dark = hex(0xFFFFFF)};

/// \param palette The palette drawn with.
/// \param accent An accent color.
/// \return The color of text on it: strong_text, but dark on an accent too
/// light for it.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::look::Palette& palette,
                                       const ngui::gfx::Color& accent);

/// The shadow of a window with the focus.
inline constexpr Shadow active_shadow{
    .drop = 7, .blur = 13, .spread = 0, .opacity = 0.523F};
/// The shadow of a window without the focus.
inline constexpr Shadow inactive_shadow{
    .drop = 7, .blur = 14, .spread = 0, .opacity = 0.263F};
/// The shadow of a menu.
inline constexpr Shadow menu_shadow{
    .drop = 11, .blur = 16, .spread = 4, .opacity = 0.146F};
/// The shadow of a group.
inline constexpr Shadow group_shadow{
    .drop = 4, .blur = 8, .spread = -1, .opacity = 0.31F};
/// The shadow of a button, of one the mouse holds, and of a disabled one.
inline constexpr Shadow button_shadow{
    .drop = 2, .blur = 7.5F, .spread = -0.5F, .opacity = 0.207F};
inline constexpr Shadow held_shadow{
    .drop = 1, .blur = 1.5F, .spread = -0.5F, .opacity = 0.497F};
inline constexpr Shadow disabled_shadow{
    .drop = 1, .blur = 2, .spread = -1, .opacity = 0.21F};

}  // namespace enlightenmentlook::details
