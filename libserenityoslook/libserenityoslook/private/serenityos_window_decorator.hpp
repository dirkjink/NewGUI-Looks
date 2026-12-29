// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace serenityoslook::details {

/// The window frame of the look SerenityOS: a raised edge around the window and
/// above the content a title bar in the accent, which gets lighter to the
/// right. Fine stripes fill it between the title and the buttons: minimize,
/// maximize and close. Without the focus the title bar is gray. In light colors
/// the window has a soft shadow.
///
/// A button the window's flags take away is left out. Floating windows have a
/// lower title bar without stripes; windows without a title bar (bordered,
/// modal) get the edge alone, windows without border nothing. The frame resizes
/// the window at every edge and corner.
class SerenityOsWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit SerenityOsWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return The title bar's width: the content's, but at
  /// least room for the buttons.
  [[nodiscard]] float bar_width() const;
  /// \return Whether the title bar has \a button.
  [[nodiscard]] bool is_enabled(Region button) const;
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  void draw_caption(ngui::look::DrawContext& context) const;
  /// Draws the title with its shadow.
  /// \param context What to draw with.
  /// \param room Where it has room.
  /// \param shadow The color of its shadow.
  /// \return Where it ends, or the left of \a room without a title.
  float draw_title(ngui::look::DrawContext& context,
                   const ngui::gfx::Rect& room,
                   const ngui::gfx::Color& shadow) const;
};

}  // namespace serenityoslook::details
