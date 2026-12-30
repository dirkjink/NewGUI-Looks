// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liboceandreamlook/private/ocean_dream_colors.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <string>
#include <vector>

namespace oceandreamlook::details {

/// The window frame of the look Ocean Dream (docs/ocean-dream-look.md,
/// "Window frame"): a border and a title bar as blue as the sea. That of the
/// window with the focus has sand at the left and behind the title, and waves
/// that run up on it. At the right are the buttons that minimize, maximize and
/// close.
///
/// A button the window's flags take away is left out, and the others
/// move up. Windows without a title bar (bordered, modal) get the frame alone,
/// windows without border nothing.
class OceanDreamWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit OceanDreamWindowDecorator(const ngui::text::TextSystem& text);

  [[nodiscard]] ngui::gfx::Rect bounds() const override;
  [[nodiscard]] std::vector<ngui::gfx::Rect> footprint() const override;
  [[nodiscard]] Region region_at(ngui::gfx::Point where) const override;
  [[nodiscard]] ngui::gfx::Rect button_rect(Region button) const override;
  [[nodiscard]] ngui::gfx::Rect title_bar_rect() const override;
  [[nodiscard]] ngui::gfx::Rect resize_rect() const override;
  [[nodiscard]] std::vector<ResizeArea> resize_areas() const override;

  void draw(ngui::look::DrawContext& context) override;

 protected:
  void state_changed(Change change) override;

 private:
  /// \return The window with its title bar.
  [[nodiscard]] ngui::gfx::Rect frame_rect() const;
  [[nodiscard]] bool has_title_bar() const;
  [[nodiscard]] bool has_border() const;
  /// \return How much of the title bar the buttons take.
  [[nodiscard]] float buttons_width() const;
  /// \return The title bar's width: the content's, but at least room for the
  /// buttons and a bit of the title.
  [[nodiscard]] float bar_width() const;
  [[nodiscard]] bool is_enabled(Region button) const;
  /// Draws the border, the title bar and the beach.
  /// \param canvas What to draw on.
  /// \param title How wide the title is.
  void draw_edge(ngui::gfx::Canvas& canvas, float title) const;
  /// Draws the line in the upper or the lower end of the title bar.
  /// \param canvas What to draw on.
  /// \param line Its place.
  /// \param title How wide the title is.
  /// \param light Whether it is the light one.
  void draw_line_above(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& line,
                       float title, bool light) const;
  /// Draws the beach in the edge below the content.
  /// \param canvas What to draw on.
  /// \param area The edge without its outer line, but with the one beside the
  /// content.
  /// \param title How wide the title is.
  void draw_shore_below(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& area,
                        float title) const;
  /// Draws a button.
  /// \param canvas What to draw on.
  /// \param button Which one.
  void draw_button(ngui::gfx::Canvas& canvas, Region button) const;
  /// \param system The text system.
  /// \param area The room for the title.
  /// \return The title, cut if there is no room for all of it.
  [[nodiscard]] std::string shown_title(const ngui::text::TextSystem& system,
                                        const ngui::gfx::Rect& area) const;
  /// Draws the title.
  /// \param context What to draw with.
  /// \param area The room for it.
  /// \param shown What of it to draw.
  void draw_title(ngui::look::DrawContext& context, const ngui::gfx::Rect& area,
                  const std::string& shown) const;
};

}  // namespace oceandreamlook::details
