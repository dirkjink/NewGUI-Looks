// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief Text systems with made-up fonts, for the looks' tests: the default
/// text system of a test has no font.

#include <libngui/text/text_system.hpp>

#include <cstddef>
#include <string>
#include <string_view>

namespace lookcommon::testing {

/// Shapes each text as one glyph, so that its color is recorded.
class OneGlyphText : public ngui::text::TextSystem {
 public:
  /// Its size.
  /// \return The same for every role.
  [[nodiscard]] float font_size(ngui::text::FontRole /*role*/) const override {
    return 14;
  }
  /// Its ascent and descent.
  /// \return The same for every role.
  [[nodiscard]] ngui::text::FontHeight height(
      ngui::text::FontRole /*role*/) const override {
    return {.ascent = 11, .descent = 3, .leading = 0};
  }
  /// How wide a text is.
  /// \return The width in pixels.
  [[nodiscard]] float string_width(
      std::string_view /*text*/, ngui::text::FontRole /*role*/) const override {
    return 10;
  }
  /// A text cut to a width.
  /// \param text The text.
  /// \return The text.
  [[nodiscard]] std::string truncate(
      std::string_view text, float /*width*/,
      ngui::text::TruncationMode /*mode*/,
      ngui::text::FontRole /*role*/) const override {
    return std::string(text);
  }
  /// The glyphs of a text.
  /// \return The glyphs, all with the number 1.
  [[nodiscard]] ngui::text::ShapedText shape(
      std::string_view /*text*/, ngui::text::FontRole /*role*/) const override {
    ngui::text::ShapedText shaped;
    shaped.font = 1;
    shaped.size_px = 14;
    shaped.glyphs.push_back(1);
    shaped.positions.emplace_back(0.0F, 0.0F);
    shaped.advance = 10;
    return shaped;
  }
};

/// A font whose letters are all 7 wide.
class SevenWideText : public ngui::text::TextSystem {
 public:
  /// Its size.
  /// \return The same for every role.
  [[nodiscard]] float font_size(ngui::text::FontRole /*role*/) const override {
    return 12;
  }
  /// Its ascent and descent.
  /// \return The same for every role.
  [[nodiscard]] ngui::text::FontHeight height(
      ngui::text::FontRole /*role*/) const override {
    return {.ascent = 11, .descent = 3, .leading = 0};
  }
  /// How wide a text is.
  /// \param text The text.
  /// \return The width in pixels.
  [[nodiscard]] float string_width(
      std::string_view text, ngui::text::FontRole /*role*/) const override {
    return 7 * static_cast<float>(text.size());
  }
  /// A text cut to a width.
  /// \param text The text.
  /// \param width The width in pixels.
  /// \return The text.
  [[nodiscard]] std::string truncate(
      std::string_view text, float width, ngui::text::TruncationMode /*mode*/,
      ngui::text::FontRole /*role*/) const override {
    return std::string(text.substr(0, static_cast<std::size_t>(width / 7)));
  }
  /// The glyphs of a text.
  /// \param text The text.
  /// \param role The role, which changes nothing.
  /// \return The glyphs, all with the number 1.
  [[nodiscard]] ngui::text::ShapedText shape(
      std::string_view text, ngui::text::FontRole role) const override {
    ngui::text::ShapedText shaped;
    shaped.font = 1;
    shaped.size_px = font_size(role);
    for (std::size_t i = 0; i < text.size(); i++) {
      shaped.glyphs.push_back(1);
      shaped.positions.emplace_back(7 * static_cast<float>(i), 0.0F);
    }
    shaped.advance = string_width(text, role);
    return shaped;
  }
};

}  // namespace lookcommon::testing
