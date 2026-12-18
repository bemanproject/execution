// src/beman/execution/tests/exec-getcomplsigs.test.cpp             -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <coroutine>
#include <exception>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
#else
#include <beman/execution.hpp>
#endif

// ----------------------------------------------------------------------------

namespace {
struct arg {};
using signatures = test_std::completion_signatures<test_std::set_value_t(arg)>;
struct env {};

struct other_arg {};
using other_signatures = test_std::completion_signatures<test_std::set_value_t(other_arg)>;
struct other_env {};

template <typename>
struct no_signatures_sender {
    using sender_concept = test_std::sender_tag;
};

struct sender_with_typedef {
    using sender_concept        = test_std::sender_tag;
    using completion_signatures = signatures;
};

struct sender_from_domain {
    using sender_concept = test_std::sender_tag;
    template <typename...>
    static consteval auto get_completion_signatures() noexcept {
        return signatures();
    }
};

struct sender_with_get_completion_signatures {
    using sender_concept = test_std::sender_tag;
    template <typename, typename... Env>
    static consteval auto get_completion_signatures() noexcept {
        if constexpr ((std::same_as<other_env, Env> && ... && true)) {
            return other_signatures{};
        } else {
            return signatures{};
        }
    }
};

struct domain {
    auto transform_sender(auto&&, auto&&...) const noexcept -> sender_from_domain { return {}; }
};

struct env_with_domain {
    auto query(const test_std::get_domain_t&) const noexcept -> domain { return {}; }
};

template <typename T>
auto test_get_completion_signatures() {
    static_assert(test_std::sender<no_signatures_sender<T>>);
    //-dk:TODO static_assert(not requires { test_std::get_completion_signatures<no_signatures_sender<T>, env>(); });

    static_assert(test_std::sender<sender_with_typedef>);
    //-dk:TODO static_assert(not test_std::sender_in<sender_with_typedef, env>);

    static_assert(test_std::sender<sender_with_get_completion_signatures>);
    static_assert(requires {
        {
            test_std::get_completion_signatures<sender_with_get_completion_signatures, env>()
        } -> std::same_as<signatures>;
    });
    static_assert(requires {
        {
            test_std::get_completion_signatures<sender_with_get_completion_signatures, other_env>()
        } -> std::same_as<other_signatures>;
    });

    static_assert(std::same_as<domain, decltype(test_std::get_domain(env_with_domain{}))>);
    static_assert(std::same_as<sender_from_domain,
                               decltype(test_std::transform_sender(no_signatures_sender<int>{}, env_with_domain{}))>);
    static_assert(std::same_as<signatures,
                               decltype(test_std::get_completion_signatures<sender_from_domain, env_with_domain>())>);
    static_assert(requires {
        {
            test_std::get_completion_signatures<sender_with_get_completion_signatures, env_with_domain>()
        } -> std::same_as<signatures>;
    });

    //-dk:TODO do get_completion_signatures tests for awaitables
}

template <typename S, typename... Env>
concept can_get_completion_signatures = requires { test_std::get_completion_signatures<S, Env...>(); };

struct invalid_env_complsigs_sender {
    using sender_concept = test_std::sender_tag;

    template <typename>
    static consteval auto get_completion_signatures() {
        return test_std::completion_signatures<test_std::set_value_t(int)>{};
    }

    template <typename, typename>
    static consteval auto get_completion_signatures() {
        return 42;
    }
};

struct invalid_complsigs_awaitable {
    using sender_concept = test_std::sender_tag;

    template <typename>
    static consteval auto get_completion_signatures() {
        return 42;
    }

    auto await_ready() noexcept -> bool { return true; }
    auto await_suspend(std::coroutine_handle<>) noexcept -> void {}
    auto await_resume() noexcept -> int { return 0; }
};

struct lvalue_rvalue_awaitable {
    auto await_ready() noexcept -> bool { return true; }
    auto await_suspend(std::coroutine_handle<>) noexcept -> void {}
    auto await_resume() & noexcept -> int { return 0; }
    auto await_resume() && noexcept -> long { return 0; }
};

struct lvalue_only_awaitable {
    auto await_ready() noexcept -> bool { return true; }
    auto await_suspend(std::coroutine_handle<>) noexcept -> void {}
    auto await_resume() & noexcept -> int { return 0; }
};

struct long_awaitable {
    auto await_ready() noexcept -> bool { return true; }
    auto await_suspend(std::coroutine_handle<>) noexcept -> void {}
    auto await_resume() noexcept -> long { return 0; }
};

struct query_int {
    using forwarding_query = void;
};

struct env_with_int {
    int  value{};
    auto query(const query_int&) const noexcept -> int { return value; }
};

struct env_dependent_as_awaitable {
    template <typename Promise>
    auto as_awaitable(Promise&) const noexcept {
        if constexpr (requires(const Promise& p) {
                          { p.get_env().query(query_int{}) } -> std::same_as<int>;
                      }) {
            return lvalue_only_awaitable{};
        } else {
            return long_awaitable{};
        }
    }
};

auto test_issue_378() -> void {
    static_assert(test_std::sender<invalid_env_complsigs_sender>);
    static_assert(test_std::sender_in<invalid_env_complsigs_sender>);
    static_assert(not test_std::sender_in<invalid_env_complsigs_sender, test_std::env<>>);

    static_assert(test_std::sender<invalid_complsigs_awaitable>);
    static_assert(not test_std::sender_in<invalid_complsigs_awaitable>);
    static_assert(not test_std::sender_in<invalid_complsigs_awaitable, test_std::env<>>);
}

auto test_issue_381() -> void {
    using expected_int = test_std::completion_signatures<test_std::set_value_t(int),
                                                         test_std::set_error_t(std::exception_ptr),
                                                         test_std::set_stopped_t()>;

    static_assert(
        std::same_as<decltype(test_std::get_completion_signatures<lvalue_rvalue_awaitable>()), expected_int>);
    static_assert(
        std::same_as<decltype(test_std::get_completion_signatures<lvalue_rvalue_awaitable, test_std::env<>>()),
                     expected_int>);

    static_assert(std::same_as<decltype(test_std::get_completion_signatures<lvalue_only_awaitable>()), expected_int>);
    static_assert(std::same_as<decltype(test_std::get_completion_signatures<lvalue_only_awaitable, test_std::env<>>()),
                               expected_int>);

    using expected_long = test_std::completion_signatures<test_std::set_value_t(long),
                                                          test_std::set_error_t(std::exception_ptr),
                                                          test_std::set_stopped_t()>;

    static_assert(
        std::same_as<decltype(test_std::get_completion_signatures<env_dependent_as_awaitable, test_std::env<>>()),
                     expected_long>);
    static_assert(
        std::same_as<decltype(test_std::get_completion_signatures<env_dependent_as_awaitable, env_with_int>()),
                     expected_int>);
}

auto test_issue_382() -> void {
    using just_sender = decltype(test_std::just(42));
    static_assert(can_get_completion_signatures<just_sender>);
    static_assert(can_get_completion_signatures<just_sender, test_std::env<>>);
    static_assert(not can_get_completion_signatures<just_sender, test_std::env<>, test_std::env<>>);
}

} // namespace

TEST(exec_getcomplsigs) {
    test_get_completion_signatures<int>();
    test_issue_378();
    test_issue_381();
    test_issue_382();
}
