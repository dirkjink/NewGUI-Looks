// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libdeepinlook/deepin_look.hpp>

#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>

namespace {

TEST(DeepinPluginTest, LoadsIntoARegistry) {
  // What is tested: LookRegistry::load_plugin() with the plugin this package
  //   builds.
  // Success criteria: it loads with the id "deepin", and the look found
  //   under it has the name and version of create_deepin_look()'s.
  // Why it matters: the loader refuses a plugin with another build key or
  //   interface version or without its exported functions; that must show here
  //   and not in the application that is to use the look.
  ngui::look::LookRegistry registry;
  const auto id = registry.load_plugin(LIBDEEPINLOOK_TEST_PLUGIN);
  ASSERT_TRUE(id.has_value()) << id.error().message;
  EXPECT_EQ(*id, deepinlook::deepin_look_id);

  const auto found =
      registry.find(deepinlook::deepin_look_id, ngui::gfx::extension::Caps{});
  ASSERT_TRUE(found.has_value());
  const auto linked = deepinlook::create_deepin_look();
  EXPECT_EQ((*found)->info().display_name, linked->info().display_name);
  EXPECT_EQ((*found)->info().version, linked->info().version);
}

}  // namespace
