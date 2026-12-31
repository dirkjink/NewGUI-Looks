// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libriscoslook/risc_os_look.hpp>

#include <gtest/gtest.h>
#include <liblookcommon/testing/look_checks.hpp>

namespace {

TEST(RiscOsPluginTest, LoadsIntoARegistry) {
  // What is tested: LookRegistry::load_plugin() with the plugin this package
  //   builds.
  // Success criteria: it loads with the id "risc-os", and the look
  // found
  //   under it has the name and version of create_risc_os_look()'s.
  // Why it matters: the loader refuses a plugin with another build key or
  //   interface version or without its exported functions; that must show here
  //   and not in the application that is to use the look.
  lookcommon::testing::check_plugin(LIBRISCOSLOOK_TEST_PLUGIN,
                                    riscoslook::risc_os_look_id,
                                    *riscoslook::create_risc_os_look());
}

}  // namespace
