// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief What the window frames of every look have to do, checked the same way
/// for all of them. A check adds a failure to the running test for everything
/// that is wrong.

#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/window_defs.hpp>

#include <optional>
#include <vector>

namespace lookcommon::testing {

/// Checks that a bordered window has a frame but neither title bar nor close
/// button, and that a window of 300 x 200 without border has no frame.
/// \param look The look.
/// \param flags The flags of the bordered window.
void check_frames_without_title(const ngui::look::ControlLook& look,
                                ngui::WindowFlags flags = {});

/// Where the buttons of a frame are, by their middles.
struct ButtonRow {
  ngui::gfx::Point minimize{};  ///< The middle of the button that minimizes.
  ngui::gfx::Point zoom{};      ///< The middle of the one that maximizes.
  ngui::gfx::Point close{};     ///< The middle of the one that closes.
  ngui::gfx::Rect title_bar{};  ///< The title bar.
  ngui::gfx::Point
      title_text{};  ///< A point of the title bar, for region_at().
};

/// Checks where the title bar and the buttons of a titled window of 300 x 200
/// are, and that each answers to a click in its middle, the content to none.
/// \param look The look.
/// \param row Where they must be, counted from the content.
void check_button_row(const ngui::look::ControlLook& look,
                      const ButtonRow& row);

/// Checks that a frame has seven areas to resize it and its corner at the right
/// below, all in its bounds and in none of its buttons, and none for a window
/// of fixed size.
/// \param look The look.
void check_seven_resize_areas(const ngui::look::ControlLook& look);

/// A point of a frame and what dragging it resizes.
struct ResizePoint {
  ngui::gfx::Point where{};  ///< The point, counted from the content.
  /// The edge or corner; none if the point resizes nothing.
  ngui::look::WindowDecorator::Region region =
      ngui::look::WindowDecorator::Region::none;
};

/// Checks the areas that resize a titled window of 300 x 200 and one smaller
/// than its frame's corners: they lie in the frame's bounds and not in the
/// content or the buttons, and the points resize what they must. A window of
/// fixed size has none.
/// \param look The look.
/// \param points The points, in the frame of the window of 300 x 200.
/// \param title_inset For a look whose title bar resizes nothing: how far in
/// from its edges the areas must stay out of it. The areas may then reach under
/// the buttons, which NewGUI prefers: a point on a button resizes nothing.
void check_resize_areas(
    const ngui::look::ControlLook& look, const std::vector<ResizePoint>& points,
    const std::optional<ngui::gfx::Size>& title_inset = std::nullopt);

}  // namespace lookcommon::testing
