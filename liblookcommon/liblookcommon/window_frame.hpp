// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief What the window frames of the looks share: where the frame, its
/// buttons and the areas that resize are. How a frame looks stays in the look.

#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <span>
#include <string>
#include <vector>

namespace lookcommon {

/// Which buttons a title bar has.
struct FrameButtons {
  /// The buttons there are, in the order in which they are placed and hit.
  std::span<const ngui::look::WindowDecorator::Region> order;
  /// Whether a window that cannot be resized has no zoom button either.
  bool zoom_needs_resizing = false;
  /// Whether the small title bar of floating windows only has the button that
  /// closes.
  bool small_only_closes = false;
};

/// A window frame around the content, which resizes the window itself.
///
/// Titled, document and floating windows have a title bar, all but those
/// without border a frame. A look says with edges() and bar_width() how large
/// they are, places its buttons and draws. What else differs, it overrides.
class WindowFrame : public ngui::look::WindowDecorator {
 public:
  /// The whole frame, unless something lies outside it.
  /// \return frame_rect().
  [[nodiscard]] ngui::gfx::Rect bounds() const override;
  /// The frame's four sides around the content.
  /// \return Its parts; none for a window without border.
  [[nodiscard]] std::vector<ngui::gfx::Rect> footprint() const override;
  /// What a point of the frame does: the buttons come first, then the corner
  /// that resizes, then the title bar.
  /// \param where The point, in content coordinates.
  /// \return The region; the other edges are in resize_areas().
  [[nodiscard]] Region region_at(ngui::gfx::Point where) const override;
  /// The right bottom corner of the frame, as large as the edges are wide.
  /// \return The corner, empty if the window cannot be resized.
  [[nodiscard]] ngui::gfx::Rect resize_rect() const override;

 protected:
  /// A frame.
  /// \param text The text system to measure with.
  /// \param buttons The buttons of its title bar, whose order has to outlive
  /// it.
  WindowFrame(const ngui::text::TextSystem& text, const FrameButtons& buttons);

  /// How wide the frame is in the window's present state.
  /// \return The distance of each side from the content, at the top with the
  /// title bar. Only asked for windows with a border.
  [[nodiscard]] virtual ngui::gfx::Insets edges() const = 0;
  /// How wide the title bar is.
  /// \return The content's width, but at least room for the buttons.
  [[nodiscard]] virtual float bar_width() const = 0;
  /// Whether the title bar has a button.
  /// \param button The button.
  /// \return Whether it is there.
  [[nodiscard]] virtual bool is_enabled(Region button) const;

  /// Nothing to do: the geometry follows from the state as it is asked for.
  /// \param change What changed.
  void state_changed(Change change) override;

  /// Whether the window has a title bar.
  /// \return Whether it has.
  [[nodiscard]] bool has_title_bar() const;
  /// Whether the window has a frame.
  /// \return Whether it has.
  [[nodiscard]] bool has_border() const;
  /// The window with its frame, without a shadow.
  /// \return The place, in content coordinates.
  [[nodiscard]] ngui::gfx::Rect frame_rect() const;
  /// How many buttons the title bar has.
  /// \return Their number.
  [[nodiscard]] int button_count() const;
  /// How many buttons are placed before one.
  /// \param button A button.
  /// \return The number of buttons before it that are there.
  [[nodiscard]] int place_of(Region button) const;
  /// The title, shortened at its end if it is too long.
  /// \param text The text system to measure with.
  /// \param role The font of the title.
  /// \param width The room there is.
  /// \return What fits.
  [[nodiscard]] std::string fitted_title(const ngui::text::TextSystem& text,
                                         ngui::text::FontRole role,
                                         float width) const;

  /// The frame's four sides around the content.
  /// \param right Where the right one begins.
  /// \return Its parts; none for a window without border.
  [[nodiscard]] std::vector<ngui::gfx::Rect> sides(float right) const;
  /// How far a corner that resizes reaches along the edges.
  /// \param wanted The length in a large window.
  /// \param least The least length in a small one.
  /// \param parts Into how many parts a corner and the rest divide a side, at
  /// the least.
  /// \return The length.
  [[nodiscard]] float corner_within(float wanted, float least,
                                    float parts = 2) const;
  /// The areas that resize along all edges of the frame: a strip along each
  /// one, and corners of two arms each.
  /// \param grip How far they reach into the frame from each side.
  /// \param corner How long the arms of the corners are.
  /// \param outside How far they reach out of the frame.
  /// \return The areas; none if the window cannot be resized.
  [[nodiscard]] std::vector<ResizeArea> resize_strips(
      const ngui::gfx::Insets& grip, float corner, float outside = 0) const;

 private:
  FrameButtons buttons_;
};

/// How a frame resizes in the shadow around it.
struct ShadowGrip {
  float corner = 0;   ///< How long the corners are.
  float outside = 0;  ///< How far the areas reach into the shadow.
  float inside = 0;   ///< How far they reach into the frame.
};

/// A window frame without visible edges, or with a mere line, which resizes the
/// window in the shadow around it.
class ShadowFrame : public WindowFrame {
 public:
  /// The title bar and the areas that resize: the shadow itself is no part of
  /// the window.
  /// \return The parts; none for a window without border.
  [[nodiscard]] std::vector<ngui::gfx::Rect> footprint() const override;
  /// The title bar.
  /// \return Its place, as wide as the frame; empty if there is none.
  [[nodiscard]] ngui::gfx::Rect title_bar_rect() const override;
  /// The right bottom corner, from inside the content into the shadow.
  /// \return The corner, empty if the window cannot be resized.
  [[nodiscard]] ngui::gfx::Rect resize_rect() const override;
  /// Strips along the edges and the other three corners.
  /// \return The areas; none if the window cannot be resized.
  [[nodiscard]] std::vector<ResizeArea> resize_areas() const override;

 protected:
  /// A frame.
  /// \param text The text system to measure with.
  /// \param buttons The buttons of its title bar, whose order has to outlive
  /// it.
  /// \param grip Where it resizes.
  ShadowFrame(const ngui::text::TextSystem& text, const FrameButtons& buttons,
              const ShadowGrip& grip);

 private:
  ShadowGrip grip_;
};

/// How a frame resizes whose edges can be too thin to take hold of.
struct ThinGrip {
  float edge;    ///< How wide the frame is.
  float line;    ///< How wide it is around bordered windows.
  float width;   ///< How wide the areas that resize are, at the least.
  float corner;  ///< How long the corners are.
};

/// A window frame that is a mere line around bordered windows. Where it is
/// thinner than what one can take hold of, it resizes outside it as well.
class ThinFrame : public WindowFrame {
 public:
  /// The frame with the areas that resize outside it.
  /// \return The place.
  [[nodiscard]] ngui::gfx::Rect bounds() const override;
  /// The frame's four sides and the areas that resize.
  /// \return The parts; none for a window without border.
  [[nodiscard]] std::vector<ngui::gfx::Rect> footprint() const override;
  /// The right bottom corner of the frame and what is outside it.
  /// \return The corner, empty if the window cannot be resized.
  [[nodiscard]] ngui::gfx::Rect resize_rect() const override;
  /// Strips along the edges, and corners of two arms each.
  /// \return The areas; none if the window cannot be resized.
  [[nodiscard]] std::vector<ResizeArea> resize_areas() const override;

 protected:
  /// A frame.
  /// \param text The text system to measure with.
  /// \param buttons The buttons of its title bar, whose order has to outlive
  /// it.
  /// \param grip Where it resizes.
  ThinFrame(const ngui::text::TextSystem& text, const FrameButtons& buttons,
            const ThinGrip& grip);

  /// How wide the frame is at the sides in the window's present state.
  /// \return The width.
  [[nodiscard]] float edge() const;
  /// How far down the upper edge resizes.
  /// \return The distance from the frame's top, edge() unless overridden.
  [[nodiscard]] virtual float top_grip() const;

 private:
  ThinGrip grip_;
};

}  // namespace lookcommon
