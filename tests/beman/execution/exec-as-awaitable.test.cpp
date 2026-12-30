// tests/beman/execution/exec-as-awaitable.test.cpp                   -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <cstddef>
#include <exception>
#include <variant>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
import beman.execution.detail;
#else
#include <beman/execution/detail/awaitable_sender.hpp>
#include <beman/execution/detail/sender_awaitable.hpp>
#include <beman/execution/detail/single_sender.hpp>
#include <beman/execution.hpp>
#endif

namespace {
struct env {};
template <typename... Sigs>
struct single_sender {
    using sender_concept = test_std::sender_tag;
    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return test_std::completion_signatures<Sigs...>();
    }

    template <typename R>
    struct state {
        using operation_state_concept = test_std::operation_state_tag;
        auto start() noexcept -> void {}
    };

    template <typename R>
    auto connect(R&& r) -> state<R> {
        return state<R>{};
    }
};
static_assert(test_detail::single_sender<single_sender<test_std::set_value_t(int)>, env>);
static_assert(!test_detail::single_sender<single_sender<test_std::set_value_t(), test_std::set_value_t(int)>, env>);

template <typename P>
concept has_unhandled_stopped = requires(P p) {
    { p.unhandled_stopped() } -> std::same_as<std::coroutine_handle<>>;
};

struct promise {
    auto unhandled_stopped() noexcept -> std::coroutine_handle<> { return std::noop_coroutine(); }
};
struct non_promise {};

static_assert(has_unhandled_stopped<promise>);
static_assert(!has_unhandled_stopped<non_promise>);

auto test_sender_awaitable() -> void {
    promise                                                                           p;
    test_detail::sender_awaitable<single_sender<test_std::set_value_t(int)>, promise> sa(
        single_sender<test_std::set_value_t(int)>{}, p);
}

auto test_awaitable_sender() -> void {
    static_assert(test_detail::awaitable_sender<single_sender<test_std::set_value_t(int)>, promise>);
    static_assert(
        !test_detail::awaitable_sender<single_sender<test_std::set_value_t(), test_std::set_value_t(int)>, promise>);
    static_assert(!test_detail::awaitable_sender<single_sender<test_std::set_value_t(int)>, non_promise>);
}

auto test_as_awaitable() -> void {
    promise p;
    auto    sa = test_std::as_awaitable(single_sender<test_std::set_value_t(int)>{}, p);
}
} // namespace

TEST(exec_as_awaitable) {
    test_sender_awaitable();
    test_awaitable_sender();
    test_as_awaitable();
}
