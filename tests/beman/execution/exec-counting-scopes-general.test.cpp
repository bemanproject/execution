// tests/beman/execution/exec-counting-scopes-general.test.cpp        -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <beman/execution/detail/common.hpp>
#include <test/execution.hpp>
#include <test/lifetime.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <tuple>
#include <type_traits>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
import beman.execution.detail;
#else
#include <beman/execution/detail/counting_scope.hpp>
#include <beman/execution/detail/inline_scheduler.hpp>
#include <beman/execution/detail/prop.hpp>
#endif

// ----------------------------------------------------------------------------

namespace {
auto test_scope_join() -> void {
    using scope_join_sender =
        std::invoke_result_t<test_detail::counting_scope_join_t, test_detail::counting_scope_base*>;
    static_assert(not test_std::sender_in<scope_join_sender, test_std::env<>>);
    using env_which_has_start_scheduler =
        decltype(test_std::prop{test_std::get_start_scheduler, test_std::inline_scheduler{}});
    static_assert(test_std::sender_in<scope_join_sender, env_which_has_start_scheduler>);
}

auto test_scope_state_type() -> void {
    using type = test_detail::counting_scope_base::state_t;

    test::use(type::unused);
    test::use(type::open);
    test::use(type::closed);
    test::use(type::open_and_joining);
    test::use(type::closed_and_joining);
    test::use(type::unused_and_closed);
    test::use(type::joined);
}

auto test_scope_lifetime() -> void {
    test_std::counting_scope scope;
    test::lifetime(scope.join());
}

auto test_association() -> void {
    struct scope : test_detail::counting_scope_base {
        struct token : test_detail::counting_scope_base::token_base {
            explicit token(test_detail::counting_scope_base& t) : test_detail::counting_scope_base::token_base(&t) {}
        };
        struct node : test_detail::counting_scope_base::node {
            auto complete() noexcept -> void override { flag = true; }
            auto complete_inline() noexcept -> void override { flag = true; }
            bool flag{};
        };
    };

    scope::node node;

    // Test that the node gets invoked when the scope gets joined.
    {
        ASSERT(false == node.flag);
        test_detail::counting_scope_base scope;
        scope.start_node(&node);
        ASSERT(true == std::exchange(node.flag, false));
    }

    // Test that a joined scope doesn't hand out valid associations.
    {
        ASSERT(false == node.flag);
        test_detail::counting_scope_base scope;
        scope.start_node(&node);
        ASSERT(true == std::exchange(node.flag, false));
        auto assoc1{scope::token(scope).try_associate()};
        ASSERT(!static_cast<bool>(assoc1));
        auto assoc2{assoc1.try_associate()};
        ASSERT(!static_cast<bool>(assoc2));
        auto assoc3{std::move(assoc2)};
        ASSERT(!static_cast<bool>(assoc2)); // NOLINT(bugprone-use-after-move)
    }

    // Test that a scope hands out valid associations before it is joined.
    {
        ASSERT(false == node.flag);
        test_detail::counting_scope_base scope;
        auto                             assoc1{scope::token(scope).try_associate()};
        ASSERT(static_cast<bool>(assoc1));
        auto assoc2{assoc1.try_associate()};
        ASSERT(static_cast<bool>(assoc2));
        scope.start_node(&node);
        ASSERT(static_cast<bool>(assoc2));
        auto assoc3{assoc2.try_associate()};
        ASSERT(static_cast<bool>(assoc3));
        auto assoc4{std::move(assoc3)};
        ASSERT(!static_cast<bool>(assoc3)); // NOLINT(bugprone-use-after-move)
        ASSERT(static_cast<bool>(assoc4));
        scope.close();
    }
    ASSERT(true == std::exchange(node.flag, false));
}
} // namespace

// ----------------------------------------------------------------------------

TEST(exec_counting_scopes_general) {
    test_scope_join();
    test_scope_state_type();
    test_scope_lifetime();
    test_association();
}
