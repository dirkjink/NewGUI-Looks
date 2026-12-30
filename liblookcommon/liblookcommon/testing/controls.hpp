// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief Drawing the controls of a look into an image, for its tests.

#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/test/image.hpp>
#include <libngui/test/look_calls.hpp>

#include <functional>
#include <vector>

namespace lookcommon::testing {

/// Draws something with a look; the rectangle is the whole area at first.
using Drawing = std::function<void(const ngui::look::ControlLook&,
                                   ngui::look::DrawContext&, ngui::gfx::Rect&)>;

/// What a drawing leaves on the window's background, rendered by Skia at scale
/// 1 with the default text system. A failure to render fails the test.
/// \param look The look to draw with.
/// \param palette The colors; panel_background is the background.
/// \param width The width of the area in pixels.
/// \param height The height of the area in pixels.
/// \param draw The drawing.
/// \return The image; empty if it could not be rendered.
ngui::test::Image draw_control(const ngui::look::ControlLook& look,
                               const ngui::look::Palette& palette, float width,
                               float height, const Drawing& draw);

/// A button's frame and background, without a base color.
/// \param flags The button's state.
/// \return The drawing.
Drawing button_drawing(ngui::look::ControlStateFlags flags);

/// A check box or radio button.
/// \param radio Whether it is a radio button.
/// \param flags Its state.
/// \return The drawing.
Drawing mark_drawing(bool radio, ngui::look::ControlStateFlags flags);

/// Every call the test kit knows for a look, the added ones last.
/// \param look The look, which has to outlive the calls.
/// \return The calls.
std::vector<ngui::test::LookCall> every_call(
    const ngui::look::ControlLook& look);

}  // namespace lookcommon::testing
