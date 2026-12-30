// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libsawfishlook/private/sawfish_colors.hpp>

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

namespace sawfishlook::details {

/// The window frame of the look Sawfish (docs/sawfish-look.md, "Window
/// frame"): two dark lines around the window, silver between them and the
/// content, and a title bar whose color ends in arcs behind the title. At its
/// right end are round buttons that minimize, maximize and close.
///
/// A button the window's flags take away is left out, and the others move up.
/// Windows without a title bar (bordered, modal) get the frame alone, windows
/// without border nothing.
class SawfishWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit SawfishWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return How many buttons the title bar has.
  [[nodiscard]] int button_count() const;
  /// \return The title bar's width: the content's, but at least room for the
  /// buttons and the arcs.
  [[nodiscard]] float bar_width() const;
  [[nodiscard]] bool is_enabled(Region button) const;
  /// Draws the lines and the silver around the content.
  /// \param context What to draw with.
  void draw_edge(ngui::look::DrawContext& context) const;
  /// Draws the title bar with its buttons and the title.
  /// \param context What to draw with.
  void draw_title_bar(ngui::look::DrawContext& context) const;
  /// Draws the color of the title down the left side of the window.
  /// \param context What to draw with.
  /// \param color The surface behind the title.
  void draw_tail(ngui::look::DrawContext& context, const Face& color) const;
  /// Draws the shade at the right end of the title bar.
  /// \param context What to draw with.
  void draw_shade(ngui::look::DrawContext& context) const;
  /// Draws the arcs in which the color of the title ends.
  /// \param canvas The canvas to draw on.
  /// \param rect Their place, on the color.
  /// \param silver The surface they are parts of.
  static void draw_arcs(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
                        const Face& silver);
  /// Draws a button.
  /// \param context What to draw with.
  /// \param button Which one.
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  /// Draws the title.
  /// \param context What to draw with.
  /// \param shown The title, as much as there is room for.
  /// \param area Its place.
  void draw_title(ngui::look::DrawContext& context, const std::string& shown,
                  const ngui::gfx::Rect& area) const;
};

}  // namespace sawfishlook::details
