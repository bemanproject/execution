// tests/beman/execution/issue-313.test.cpp                           -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <coroutine>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
#else
#include <beman/execution.hpp>
#endif

namespace ex = beman::execution;

namespace {
ex::task<void> func() {
    ex::simple_counting_scope scope;
    co_await scope.join();
}
} // namespace

int main() {
    BEMAN_EXECUTION_TRY { ex::sync_wait(func()); }
    BEMAN_EXECUTION_CATCH(...) { ASSERT_UNREACHABLE(); }
}
