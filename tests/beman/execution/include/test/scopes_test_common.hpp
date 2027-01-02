// tests/beman/execution/include/test/scopes_test_common.hpp -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDED_TEST_SCOPES_TEST_COMMON
#define INCLUDED_TEST_SCOPES_TEST_COMMON

#include <test/execution.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <cstdint>
#include <exception>
#include <functional>
#include <string>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
#else
#include <beman/execution/detail/completion_signatures.hpp>
#include <beman/execution/detail/connect.hpp>
#include <beman/execution/detail/env_of_t.hpp>
#include <beman/execution/detail/just.hpp>
#include <beman/execution/detail/operation_state.hpp>
#include <beman/execution/detail/receiver.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/set_error.hpp>
#include <beman/execution/detail/set_stopped.hpp>
#include <beman/execution/detail/set_value.hpp>
#endif

namespace test::scopes {
namespace ex = test_std;

/// The only receiver environment in which `conditional_exit` guarantees a non-throwing connection.
struct exit_env {};

/// An exit sender with environment-independent completion signatures whose `connect` is non-throwing only in
/// `exit_env`.
struct conditional_exit {
    using sender_concept = ex::sender_tag;

    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return ex::completion_signatures<ex::set_value_t()>{};
    }

    template <typename Receiver>
    auto connect(Receiver receiver) && noexcept(std::same_as<ex::env_of_t<Receiver>, exit_env>) {
        return ex::connect(ex::just(), std::move(receiver));
    }
};

/// An exit sender with the same connection requirements as `conditional_exit` that requires an environment to
/// determine its completion signatures.
struct dependent_exit : conditional_exit {
    template <typename, typename Env>
    static consteval auto get_completion_signatures() {
        return ex::completion_signatures<ex::set_value_t()>{};
    }
};

/// An exit receiver whose copy constructor may throw and whose move constructor is non-throwing.
struct exit_receiver {
    using receiver_concept = ex::receiver_tag;
    bool& completed_;

    explicit exit_receiver(bool& completed) noexcept : completed_(completed) {}
    exit_receiver(const exit_receiver& other) : completed_(other.completed_) {}
    exit_receiver(exit_receiver&&) noexcept = default;
    void set_value() && noexcept { completed_ = true; }
};

/// An enter scope sender that completes with `set_stopped()` if `stop` is true and `set_error(42)` otherwise.
struct failing_entry_sender {
    using sender_concept = ex::sender_tag;
    bool stop;

    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return ex::
            completion_signatures<ex::set_value_t(decltype(ex::just())), ex::set_error_t(int), ex::set_stopped_t()>{};
    }

    template <typename Receiver>
    struct operation {
        using operation_state_concept = ex::operation_state_tag;
        Receiver receiver;
        bool     stop;
        void     start() & noexcept {
            if (stop) {
                ex::set_stopped(std::move(receiver));
            } else {
                ex::set_error(std::move(receiver), 42);
            }
        }
    };
    template <typename Receiver>
    auto connect(Receiver receiver) && noexcept -> operation<Receiver> {
        return {std::move(receiver), stop};
    }
};

/// Records the final completion in `log` by appending 'V' for `set_value`, 'E' for `set_error(42)`, or 'S' for
/// `set_stopped`.
struct record_receiver {
    using receiver_concept = ex::receiver_tag;
    std::string& log;
    void         add_log(char c) noexcept {
        BEMAN_EXECUTION_TRY { log += c; }
        BEMAN_EXECUTION_CATCH(...) { ASSERT_UNREACHABLE(); }
    }
    template <typename... Args>
    void set_value(Args&&...) && noexcept {
        add_log('V');
    }
    void set_error(int value) && noexcept {
        ASSERT(value == 42);
        add_log('E');
    }
    void set_error(const std::exception_ptr&) && noexcept { ASSERT_UNREACHABLE(); }
    void set_stopped() && noexcept { add_log('S'); }
};

/// Lets a test trigger one completion callback at a time.
struct manual_completion_event {
    std::function<void()> callback_;

    /// Invokes the registered callback once, clearing the registration before the call.
    /// Requires a nonempty `callback_`.
    void complete() {
        ASSERT(callback_);
        std::exchange(callback_, nullptr)();
    }
};

/// A sender that completes with `set_value()` when the test calls `event_.complete()` after the operation starts.
struct manual_completion_sender {
    using sender_concept = ex::sender_tag;

    manual_completion_event& event_;

    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return ex::completion_signatures<ex::set_value_t()>{};
    }

    template <typename Receiver>
    struct operation {
        using operation_state_concept = ex::operation_state_tag;
        Receiver                 receiver_;
        manual_completion_event& event_;
        void                     start() & noexcept {
            ASSERT(!event_.callback_);
            event_.callback_ = [this]() noexcept { ex::set_value(std::move(receiver_)); };
        }
    };
    template <typename Receiver>
    auto connect(Receiver receiver) && noexcept -> operation<Receiver> {
        return {std::move(receiver), event_};
    }
};

/// An enter scope sender that reports a caller-owned error by reference.
template <typename Error>
struct reference_error_sender {
    using sender_concept = ex::sender_tag;
    Error& error_;

    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return ex::completion_signatures<ex::set_value_t(decltype(ex::just())), ex::set_error_t(Error&)>{};
    }

    template <typename Receiver>
    struct operation {
        using operation_state_concept = ex::operation_state_tag;
        Receiver receiver_;
        Error&   error_;
        void     start() & noexcept { ex::set_error(std::move(receiver_), error_); }
    };

    template <typename Receiver>
    auto connect(Receiver receiver) && noexcept -> operation<Receiver> {
        return {std::move(receiver), error_};
    }
};

#ifdef __cpp_exceptions
/// Identifies the operation that failed while constructing an entry sender.
enum class transfer_failure : ::std::uint8_t { copy, move };

/// A no-op scope that can fail on copy or move once the test enables failure.
template <transfer_failure Failure>
struct throwing_scope_sender {
    using sender_concept = ex::sender_tag;
    bool& fail_;

    // NOLINTBEGIN(bugprone-exception-escape)
    explicit throwing_scope_sender(bool& fail) noexcept : fail_(fail) {}
    throwing_scope_sender(const throwing_scope_sender& other) noexcept(Failure != transfer_failure::copy)
        : fail_(other.fail_) {
        if constexpr (Failure == transfer_failure::copy) {
            if (fail_)
                BEMAN_EXECUTION_THROW(test::exception{Failure});
        }
    }
    // NOLINTEND(bugprone-exception-escape)
    // NOLINTBEGIN(bugprone-exception-escape)
    throwing_scope_sender(throwing_scope_sender&& other) noexcept(Failure != transfer_failure::move)
        : fail_(other.fail_) {
        if constexpr (Failure == transfer_failure::move) {
            if (fail_)
                BEMAN_EXECUTION_THROW(test::exception{Failure});
        }
    }
    // NOLINTEND(bugprone-exception-escape)

    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return ex::completion_signatures<ex::set_value_t(decltype(ex::just()))>{};
    }

    template <typename Receiver>
    auto connect(Receiver receiver) && noexcept {
        return ex::connect(ex::just(ex::just()), std::move(receiver));
    }
};

/// An enter scope sender whose connection always throws `Error`.
template <auto Error>
struct throwing_entry {
    using sender_concept = ex::sender_tag;
    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return ex::completion_signatures<ex::set_value_t(decltype(ex::just()))>{};
    }
    template <typename Receiver>
    auto connect(Receiver receiver) && -> decltype(ex::connect(ex::just(ex::just()), std::move(receiver))) {
        BEMAN_EXECUTION_THROW(test::exception{Error});
    }
};

/// An error whose move constructor throws.
struct throwing_error {
    throwing_error(const throwing_error&) = default;
    throwing_error()                      = default;
    // NOLINTBEGIN(bugprone-unsafe-to-allow-exceptions)
    throwing_error(throwing_error&&) noexcept(false) { BEMAN_EXECUTION_THROW(test::exception{17}); }
    // NOLINTEND(bugprone-unsafe-to-allow-exceptions)
};

/// An enter scope sender that completes with `set_error(throwing_error{})`.
struct storage_failure {
    using sender_concept = ex::sender_tag;
    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return ex::completion_signatures<ex::set_value_t(decltype(ex::just())), ex::set_error_t(throwing_error)>{};
    }
    template <typename Receiver>
    struct operation {
        using operation_state_concept = ex::operation_state_tag;
        Receiver receiver;
        void     start() & noexcept { ex::set_error(std::move(receiver), throwing_error{}); }
    };
    template <typename Receiver>
    auto connect(Receiver receiver) && noexcept -> operation<Receiver> {
        return {std::move(receiver)};
    }
};
#endif
} // namespace test::scopes

#endif // INCLUDED_TEST_SCOPES_TEST_COMMON
