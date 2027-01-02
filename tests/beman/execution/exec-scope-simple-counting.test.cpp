// tests/beman/execution/exec-scope-simple-counting.test.cpp          -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <tuple>
#include <type_traits>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
#else
#include <beman/execution/detail/simple_counting_scope.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/get_start_scheduler.hpp>
#include <beman/execution/detail/just.hpp>
#include <beman/execution/detail/spawn.hpp>
#include <beman/execution/detail/sync_wait.hpp>
#include <beman/execution/detail/then.hpp>
#include <beman/execution/detail/inline_scheduler.hpp>
#endif

// ----------------------------------------------------------------------------

namespace {

auto general() -> void {
    using scope = test_std::simple_counting_scope;
    using token = scope::token;

    // static_assert(requires(token const& tok){ { tok.wrap(test_std::just(10)) } noexcept; });

    static_assert(!std::is_move_constructible_v<scope>);
    static_assert(!std::is_copy_constructible_v<scope>);
    static_assert(requires(scope sc) {
        { sc.get_token() } noexcept -> std::same_as<token>;
    });
    static_assert(requires(scope sc) {
        { sc.close() } noexcept -> std::same_as<void>;
    });
    static_assert(requires(scope sc) {
        { sc.join() } noexcept;
    });
}

struct join_receiver {
    using receiver_concept = test_std::receiver_tag;

    struct env {
        auto query(const test_std::get_start_scheduler_t&) const noexcept -> test_std::inline_scheduler { return {}; }
    };

    bool& called;
    auto  set_value() && noexcept { this->called = true; }
    auto  get_env() const noexcept -> env { return {}; }
};

auto ctor() -> void {
    {
        test_std::simple_counting_scope scope;
    }
    {
        test_std::simple_counting_scope scope;
        scope.close();
    }
    {
        test_std::simple_counting_scope scope;
        scope.join();
    }
}

auto mem() -> void {
    {

        test_std::simple_counting_scope        scope;
        test_std::simple_counting_scope::token token{scope.get_token()};

        ASSERT(true == static_cast<bool>(token.try_associate()));
        scope.close();
        ASSERT(false == static_cast<bool>(token.try_associate()));

        test_std::sync_wait(scope.join());
    }
    {
        bool                            called{false};
        test_std::simple_counting_scope scope;
        const auto                      tok{scope.get_token()};
        std::optional                   assoc{tok.try_associate()};
        ASSERT(true == static_cast<bool>(*assoc));
        ASSERT(called == false);
        auto state(test_std::connect(scope.join(), join_receiver{called}));
        ASSERT(called == false);
        test_std::start(state);
        ASSERT(called == false);
        assoc.reset();
        ASSERT(called == true);
    }
}
auto token() -> void {
    test_std::simple_counting_scope scope;
    const auto                      tok{scope.get_token()};
    auto                            sndr{tok.wrap(test_std::just(10))};
    static_assert(std::same_as<decltype(sndr), decltype(test_std::just(10))>);

    std::optional assoc{tok.try_associate()};
    ASSERT(true == static_cast<bool>(*assoc));
    bool called{false};
    auto state(test_std::connect(scope.join(), join_receiver{called}));
    test_std::start(state);
    ASSERT(false == called);
    scope.close();
    ASSERT(false == called);
    ASSERT(false == static_cast<bool>(tok.try_associate()));
    ASSERT(false == called);
    assoc.reset();
    ASSERT(true == called);
}

auto spawn() -> void {
    constexpr std::size_t           expected = 10;
    std::size_t                     counter  = 0;
    test_std::simple_counting_scope scope;
    for (std::size_t i = 0; i < expected; ++i) {
        test_std::spawn(test_std::just() | test_std::then([&counter]() noexcept { ++counter; }), scope.get_token());
    }
    test_std::sync_wait(scope.join());
    ASSERT(counter == expected);
}

} // namespace

TEST(exec_scope_simple_counting) {
    BEMAN_EXECUTION_TRY {
        general();
        ctor();
        mem();
        token();
        spawn();
    }
    BEMAN_EXECUTION_CATCH(...) { ASSERT_UNREACHABLE(); }
}
