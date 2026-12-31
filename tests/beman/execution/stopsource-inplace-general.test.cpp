// src/beman/execution/tests/stopsource-inplace-general.test.cpp
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/stop_token.hpp>
#ifdef BEMAN_HAS_MODULES
import beman.execution;
import beman.execution.detail;
#else
#include <beman/stop_token.hpp>
#endif

TEST(stopsource_inplace_general) {
    // Reference: [stopsource.inplace.general]
    static_assert(::test_detail::stoppable_source<::test_std::inplace_stop_source>);
    ::test_std::inplace_stop_source source;
    static_assert(source.stop_possible());
    ::test::stop_source([] { return ::test_std::inplace_stop_source(); });
    ::test::stop_source_callback_list([] { return ::test_std::inplace_stop_source(); });
}
