// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnextsteplook/nextstep_look.hpp>

#include <gtest/gtest.h>
#include <liblookcommon/testing/look_checks.hpp>

namespace {

TEST(NextstepPluginTest, LoadsIntoARegistry) {
  // What is tested: LookRegistry::load_plugin() with the plugin this package
  //   builds.
  // Success criteria: it loads with the id "nextstep", and the look found
  //   under it has the name and version of create_nextstep_look()'s.
  // Why it matters: the loader refuses a plugin with another build key or
  //   interface version or without its exported functions; that must show here
  //   and not in the application that is to use the look.
  lookcommon::testing::check_plugin(LIBNEXTSTEPLOOK_TEST_PLUGIN,
                                    nextsteplook::nextstep_look_id,
                                    *nextsteplook::create_nextstep_look());
}

}  // namespace
