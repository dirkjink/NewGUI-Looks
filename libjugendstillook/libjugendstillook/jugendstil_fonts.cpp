// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/private/jugendstil_fonts.hpp>

#include <libjugendstillook/jugendstil_look.hpp>
#include <libjugendstillook/private/federant_data.hpp>
#include <libjugendstillook/private/federo_data.hpp>
#include <libjugendstillook/private/jugendstil_control_look.hpp>

#include <liblookcommon/themed_control_look.hpp>
#include <libngui/application.hpp>
#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/path.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/text/text_system.hpp>

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace jugendstillook::details {
namespace {

struct EmbeddedFont {
  ngui::look::LookFont name;
  std::span<const unsigned char> data;
};

constexpr EmbeddedFont body{.name = federo, .data = federo_data};
constexpr EmbeddedFont heading{.name = federant, .data = federant_data};

// A FontId belongs to one text system. A second window can be the first to
// add the face after style() misses, so look again if add_font() failed.
std::optional<text::FontFamilyStyle> face(const text::TextSystem& system,
                                          const EmbeddedFont& font) {
  if (auto present = system.style(font.name.family, font.name.style)) {
    return present;
  }
  const auto loaded = system.add_font(std::as_bytes(font.data));
  if (loaded) {
    return *loaded;
  }
  if (loaded.error().code == ngui::ErrorCode::already_exists) {
    return system.style(font.name.family, font.name.style);
  }
  return std::nullopt;
}

// The version 29 look interface only resolves role names against the six
// built-in faces. Reuse the host's shaping, caret, bidi and fallback logic,
// selecting Federo for ordinary text and Federant for headings.
// A label with its own view font always bypasses the substitution.
class JugendstilText final : public text::TextSystem {
 public:
  explicit JugendstilText(std::unique_ptr<text::TextSystem> system)
      : owner_(std::move(system)), source_(owner_.get()) {}

  JugendstilText(const text::TextSystem& system, gfx::FontId label_font)
      : source_(&system), label_font_(label_font) {}

  [[nodiscard]] text::FontSpec role_font(text::FontRole role) const override {
    auto font = source_->role_font(role);
    if (role == text::FontRole::fixed) {
      return font;
    }
    if (label_font_) {
      if (role == text::FontRole::plain) {
        font.font = *label_font_;
      }
      return font;
    }
    const auto look = ngui::look::LookRegistry::get_default().current();
    if (look && look->info().id == jugendstil_look_id &&
        ngui::Application::system_fonts() != ngui::SystemFonts::on) {
      const auto& chosen = role == text::FontRole::bold ? heading : body;
      if (const auto style = face(*source_, chosen)) {
        font.font = style->font;
      }
    }
    return font;
  }

  [[nodiscard]] float font_size(text::FontRole role) const override {
    return source_->font_size(role);
  }
  [[nodiscard]] text::FontHeight height(text::FontRole role) const override {
    return source_->height(role_font(role));
  }
  [[nodiscard]] float string_width(std::string_view label,
                                   text::FontRole role) const override {
    return source_->string_width(label, role_font(role));
  }
  [[nodiscard]] std::string truncate(std::string_view label, float width,
                                     text::TruncationMode mode,
                                     text::FontRole role) const override {
    return source_->truncate(label, width, mode, role_font(role));
  }
  [[nodiscard]] text::ShapedText shape(std::string_view label,
                                       text::FontRole role) const override {
    return source_->shape(label, role_font(role));
  }

  [[nodiscard]] std::vector<text::TextBoundaryFlags> boundaries(
      std::string_view value) const override {
    return source_->boundaries(value);
  }
  [[nodiscard]] std::unique_ptr<text::ParagraphOrder> order_paragraph(
      std::string_view value) const override {
    return source_->order_paragraph(value);
  }
  [[nodiscard]] std::vector<text::FontFamilyStyle> styles() const override {
    return source_->styles();
  }
  [[nodiscard]] std::optional<text::FontFamilyStyle> style(
      std::string_view family, std::string_view name) const override {
    return source_->style(family, name);
  }
  [[nodiscard]] std::optional<text::FontFamilyStyle> style_of(
      gfx::FontId font) const override {
    return source_->style_of(font);
  }
  [[nodiscard]] std::optional<gfx::Path> glyph_outline(
      gfx::FontId font, std::uint32_t glyph, float size) const override {
    return source_->glyph_outline(font, glyph, size);
  }
  [[nodiscard]] std::vector<text::FontFile> fonts() const override {
    return source_->fonts();
  }
  [[nodiscard]] std::optional<std::vector<text::CodePointRange>> code_points(
      gfx::FontId font) const override {
    return source_->code_points(font);
  }
  [[nodiscard]] std::expected<text::FontFamilyStyle, ngui::Error> add_font(
      const std::filesystem::path& file, std::uint32_t index) const override {
    return source_->add_font(file, index);
  }
  [[nodiscard]] std::expected<text::FontFamilyStyle, ngui::Error> add_font(
      std::span<const std::byte> bytes, std::uint32_t index) const override {
    return source_->add_font(bytes, index);
  }
  [[nodiscard]] std::expected<void, ngui::Error> remove_font(
      std::string_view family, std::string_view name) const override {
    return source_->remove_font(family, name);
  }

 private:
  [[nodiscard]] text::FontHeight do_height(
      const text::FontSpec& font) const override {
    return source_->height(font);
  }
  [[nodiscard]] float do_string_width(
      std::string_view label, const text::FontSpec& font) const override {
    return source_->string_width(label, font);
  }
  [[nodiscard]] std::string do_truncate(
      std::string_view label, float width, text::TruncationMode mode,
      const text::FontSpec& font) const override {
    return source_->truncate(label, width, mode, font);
  }
  [[nodiscard]] text::ShapedText do_shape(
      std::string_view label, const text::FontSpec& font) const override {
    return source_->shape(label, font);
  }
  [[nodiscard]] text::ShapedText do_shape_run(
      std::string_view label, const text::FontSpec& font,
      text::TextDirection direction) const override {
    return source_->shape_run(label, font, direction);
  }
  [[nodiscard]] gfx::Rect do_font_bounds(
      const text::FontSpec& font) const override {
    return source_->font_bounds(font);
  }

  // A text system for the whole application owns its source. For a single
  // label, the drawing context lends its source for the duration of draw().
  std::unique_ptr<text::TextSystem> owner_;
  const text::TextSystem* source_;
  std::optional<gfx::FontId> label_font_;
};

template <typename Draw>
void draw_with_font(DrawContext& context, const Draw& draw) {
  // A font selected by the application belongs to that view.
  if (context.font == nullptr &&
      ngui::Application::system_fonts() != ngui::SystemFonts::on) {
    if (const auto style = face(context.text, body);
        style &&
        style->font != context.text.role_font(text::FontRole::plain).font) {
      const JugendstilText text(context.text, style->font);
      DrawContext local{.canvas = context.canvas,
                        .caps = context.caps,
                        .palette = context.palette,
                        .text = text,
                        .scale = context.scale,
                        .materials = context.materials};
      draw(local);
      return;
    }
  }
  draw(context);
}

}  // namespace

text::FontRole JugendstilControlLook::group_label_font_role() const {
  return text::FontRole::bold;
}

text::FontRole JugendstilControlLook::column_title_font_role() const {
  return text::FontRole::bold;
}

text::FontSpec body_font(const text::TextSystem& system) {
  auto font = system.role_font(text::FontRole::plain);
  if (ngui::Application::system_fonts() != ngui::SystemFonts::on) {
    if (const auto style = face(system, body)) {
      font.font = style->font;
    }
  }
  return font;
}

text::FontSpec title_font(const text::TextSystem& system) {
  auto font = system.role_font(text::FontRole::bold);
  if (ngui::Application::system_fonts() != ngui::SystemFonts::on) {
    if (const auto style = face(system, heading)) {
      font.font = style->font;
      font.size = system.font_size(text::FontRole::plain) * 1.5F;
      return font;
    }
  }
  font.size *= 1.16F;
  return font;
}

void JugendstilControlLook::draw_label(DrawContext& context,
                                       std::string_view label, gfx::Rect rect,
                                       const gfx::Color& base,
                                       ControlStateFlags flags,
                                       const gfx::Color* text_color) const {
  draw_label(context, label, rect, base, flags, default_label_alignment(),
             text_color);
}

void JugendstilControlLook::draw_label(DrawContext& context,
                                       std::string_view label, gfx::Rect rect,
                                       const gfx::Color& base,
                                       ControlStateFlags flags,
                                       const layout::Alignment& alignment,
                                       const gfx::Color* text_color) const {
  draw_label(context, label, gfx::ImageHandle{}, rect, base, flags, alignment,
             text_color);
}

void JugendstilControlLook::draw_label(DrawContext& context,
                                       std::string_view label,
                                       const gfx::Color& base,
                                       ControlStateFlags flags,
                                       const gfx::Point& where,
                                       const gfx::Color* text_color) const {
  draw_with_font(context, [&](DrawContext& local) {
    ThemedControlLook::draw_label(local, label, base, flags, where, text_color);
  });
}

void JugendstilControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  draw_with_font(context, [&](DrawContext& local) {
    ThemedControlLook::draw_label(local, label, icon, rect, base, flags,
                                  alignment, text_color);
  });
}
}  // namespace jugendstillook::details

namespace jugendstillook {

std::unique_ptr<ngui::text::TextSystem> with_jugendstil_fonts(
    std::unique_ptr<ngui::text::TextSystem> system) {
  if (!system) {
    return nullptr;
  }
  return std::make_unique<details::JugendstilText>(std::move(system));
}

}  // namespace jugendstillook
