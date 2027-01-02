// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/jugendstil_look.hpp>

#include <gtest/gtest.h>
#include <liblookcommon/testing/frames.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/font.hpp>
#include <libngui/text/font_text_system.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/window_defs.hpp>

#include <algorithm>
#include <memory>
#include <ranges>
#include <string_view>
#include <utility>
#include <vector>

namespace {
using namespace ngui;
using jugendstillook::create_jugendstil_look;
using jugendstillook::jugendstil_palette;
using jugendstillook::with_jugendstil_fonts;
using text::FontRole;

TEST(JugendstilFontTest, EmbedsFederantForWindowTitles) {
  // What is tested: the font file and the recorded title on a machine with
  //   only the six NewGUI fonts, at two application sizes.
  // Success criteria: one extra face, native German characters, a scaled
  //   title and the same face when a second window uses the system.
  // Why it matters: the plugin must work without installing a desktop font.
  const auto look = create_jugendstil_look();
  for (const float size : {12.0F, 16.0F}) {
    auto made = text::FontTextSystem::create_bundled(size);
    ASSERT_TRUE(made);
    const auto& system = **made;
    const auto count = system.fonts().size();
    ASSERT_FALSE(system.style("Federant", "Regular"));
    for (const bool dark : {false, true}) {
      const auto frame = lookcommon::testing::make_frame(*look, "Blütengröße",
                                                         WindowLook::titled);
      const auto runs = lookcommon::testing::runs_of(
          *frame, jugendstil_palette(dark), system);
      ASSERT_EQ(runs.size(), 1U);
      const auto style = system.style_of(runs.front().font);
      ASSERT_TRUE(style);
      const auto face = style.value_or(text::FontFamilyStyle{});
      EXPECT_EQ(face.family, "Federant");
      EXPECT_EQ(face.style, "Regular");
      EXPECT_FLOAT_EQ(runs.front().size_px, size * 1.5F);
      EXPECT_EQ(system.fonts().size(), count + 1);
      const auto german = system.shape(
          "ÄÖÜ äöü ß", text::FontSpec{.font = face.font, .size = size});
      EXPECT_EQ(german.font, face.font);
      EXPECT_TRUE(german.font_runs.empty());
      EXPECT_FALSE(std::ranges::contains(german.glyphs, 0U));
    }
  }
}

TEST(JugendstilFontTest, DrawsFederoLabelsAndRespectsViewFonts) {
  // What is tested: centered, explicitly aligned, point and icon labels
  //   with an ordinary unwrapped NewGUI text system.
  // Success criteria: all four use Federo. A view's own font keeps both
  //   its face and its size.
  // Why it matters: each form is used by a different kind of control.
  auto made = text::FontTextSystem::create_bundled(14);
  ASSERT_TRUE(made);
  const auto& system = **made;
  const auto count = system.fonts().size();
  ASSERT_FALSE(system.style("Federo", "Regular"));
  const auto look = create_jugendstil_look();
  const auto palette = jugendstil_palette(false);
  const auto base = palette.get(look::ColorRole::panel_background);
  const gfx::Rect room{0, 0, 230, 46};
  gfx::Canvas canvas(room);
  const gfx::extension::Caps caps;
  look::DrawContext ctx{.canvas = canvas,
                        .caps = caps,
                        .palette = palette,
                        .text = system,
                        .scale = 1};
  const auto align = look->default_label_alignment();
  const auto flags = look::ControlState::is_control;
  look->draw_label(ctx, "Seerose", room, base, flags);
  look->draw_label(ctx, "Klatschmohn", room, base, flags, align);
  look->draw_label(ctx, "Iris", base, flags, {20, 20});
  look->draw_label(ctx, "Blütenalbum", 0, room, base, flags, align);
  EXPECT_EQ(ctx.font, nullptr);
  auto custom = text::Font::fixed();
  custom.set_size(18);
  ctx.font = &custom;
  look->draw_label(ctx, "ABC", room, base, flags);
  EXPECT_EQ(ctx.font, &custom);

  const auto list = canvas.finish();
  std::vector<gfx::GlyphRunRecord> runs;
  for (const gfx::Op op : list->ops()) {
    if (op.code() == gfx::OpCode::draw_glyph_run) {
      runs.push_back(op.as<gfx::GlyphRunRecord>());
    }
  }
  ASSERT_EQ(runs.size(), 5U);
  EXPECT_EQ(system.fonts().size(), count + 1);
  const auto style = system.style("Federo", "Regular");
  ASSERT_TRUE(style);
  const auto face = style.value_or(text::FontFamilyStyle{});
  for (const auto& run : runs | std::views::take(4)) {
    EXPECT_EQ(run.font, face.font);
    EXPECT_FLOAT_EQ(run.size_px, 14);
  }
  EXPECT_EQ(runs.back().font, custom.spec().font);
  EXPECT_FLOAT_EQ(runs.back().size_px, 18);
}

TEST(JugendstilFontTest, FollowsTheSelectedLook) {
  // What is tested: the application text system across a change of look.
  // Success criteria: Federo for plain text and Federant for headings,
  //   consistent caret positions, fallback glyphs and unchanged fixed or
  //   explicit faces.
  // Why it matters: lists and editable fields measure outside draw_label().
  auto made = text::FontTextSystem::create_bundled(14);
  ASSERT_TRUE(made);
  const auto system = with_jugendstil_fonts(std::move(*made));
  ASSERT_TRUE(system);
  auto& registry = look::LookRegistry::get_default();
  const auto previous = registry.current();
  ASSERT_TRUE(previous);
  const auto before = system->role_font(FontRole::plain);
  const auto before_bold = system->role_font(FontRole::bold);
  const auto count = system->fonts().size();
  if (!std::ranges::contains(registry.ids(),
                             jugendstillook::jugendstil_look_id)) {
    ASSERT_TRUE(jugendstillook::register_jugendstil_look(registry));
  }
  ASSERT_TRUE(registry.set_current(jugendstillook::jugendstil_look_id));
  const auto plain = system->role_font(FontRole::plain);
  const auto bold = system->role_font(FontRole::bold);
  const auto fixed = system->role_font(FontRole::fixed);
  constexpr std::string_view word = "Blütengröße";
  const auto runs = system->shape(word, FontRole::plain);
  const auto title = system->shape(word, FontRole::bold);
  const auto german = system->shape("ÄÖÜ äöü ß €", FontRole::plain);
  const auto carets = system->caret_positions(word, FontRole::plain);
  const auto width = system->string_width(word, FontRole::plain);
  const auto mixed = system->shape("Mohn →", FontRole::plain);
  const auto earlier = system->shape(word, before);
  ASSERT_TRUE(registry.set_current(previous->info().id));
  const auto restored = system->role_font(FontRole::plain);
  EXPECT_EQ(system->fonts().size(), count + 2);
  const auto federo = system->style("Federo", "Regular");
  const auto federant = system->style("Federant", "Regular");
  ASSERT_TRUE(federo);
  ASSERT_TRUE(federant);
  EXPECT_EQ(plain.font, federo.value_or(text::FontFamilyStyle{}).font);
  EXPECT_EQ(bold.font, federant.value_or(text::FontFamilyStyle{}).font);
  EXPECT_FLOAT_EQ(plain.size, 14);
  EXPECT_FLOAT_EQ(bold.size, 14);
  EXPECT_NE(bold.font, plain.font);
  EXPECT_NE(fixed.font, plain.font);
  EXPECT_TRUE(
      system->style_of(fixed.font).value_or(text::FontFamilyStyle{}).fixed);
  EXPECT_EQ(runs.font, plain.font);
  EXPECT_EQ(title.font, bold.font);
  EXPECT_EQ(german.font, plain.font);
  EXPECT_TRUE(german.font_runs.empty());
  EXPECT_FALSE(std::ranges::contains(german.glyphs, 0U));
  EXPECT_FLOAT_EQ(runs.advance, width);
  ASSERT_FALSE(carets.empty());
  EXPECT_NEAR(carets.back(), width, 0.01F);
  EXPECT_FALSE(mixed.font_runs.empty());
  EXPECT_FALSE(std::ranges::contains(mixed.glyphs, 0U));
  EXPECT_EQ(earlier.font, before.font);
  EXPECT_EQ(restored.font, before.font);
  EXPECT_EQ(system->role_font(FontRole::bold).font, before_bold.font);
  EXPECT_NE(restored.font, plain.font);
}
}  // namespace
