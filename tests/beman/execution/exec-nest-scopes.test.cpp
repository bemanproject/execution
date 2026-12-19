// tests/beman/execution/exec-nest-scopes.test.cpp                    -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <cctype>
#include <concepts>
#include <exception>
#include <functional>
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
#else
#include <beman/execution/detail/nest_scopes.hpp>
#include <beman/execution/detail/completion_signatures_of_t.hpp>
#include <beman/execution/detail/enter_scope_sender_in.hpp>
#include <beman/execution/detail/exit_scope_sender_in.hpp>
#include <beman/execution/detail/exit_scope_sender_of_t.hpp>
#include <beman/execution/detail/env_of_t.hpp>
#include <beman/execution/detail/just.hpp>
#include <beman/execution/detail/sender_in.hpp>
#include <beman/execution/detail/within.hpp>
#include <beman/execution/detail/then.hpp>
#include <beman/execution/detail/sync_wait.hpp>
#include <beman/execution/detail/env.hpp>
#endif

namespace {
namespace ex = test_std;

/// With no arguments, `nest_scopes` returns a no-op scope of the same type as `just(just())`.
void test_empty_scope() {
    // Arrange
    auto empty = ex::nest_scopes();

    // Act
    auto result = ex::sync_wait(ex::within(std::move(empty), ex::just()));

    // Assert
    static_assert(std::same_as<decltype(ex::nest_scopes()), decltype(ex::just(ex::just()))>);
    ASSERT(result.has_value());
}

/// A single scope is returned by value. Copying this sender can throw, but moving it cannot.
void test_single_scope_decay_copy() {
    // Arrange
    auto one = ex::just(std::string{}) | ex::then([](std::string) noexcept { return ex::just(); });

    // Act
    using lvalue = decltype(ex::nest_scopes(std::as_const(one)));
    using rvalue = decltype(ex::nest_scopes(std::move(one)));

    // Assert
    static_assert(std::same_as<lvalue, decltype(one)>);
    static_assert(std::same_as<rvalue, decltype(one)>);
    static_assert(!noexcept(ex::nest_scopes(std::as_const(one))));
    static_assert(noexcept(ex::nest_scopes(std::move(one))));
}

/// Binding the result to a reference extends its lifetime even for a temporary move-only scope.
void test_single_scope_lifetime() {
    // Arrange
    int  value      = 0;
    auto make_scope = [&] {
        return ex::just(std::make_unique<int>(42)) | ex::then([&](auto p) noexcept {
                   value = *p;
                   return ex::just();
               });
    };

    // Act
    auto&& nested = ex::nest_scopes(make_scope());
    ex::sync_wait(ex::within(std::move(nested), ex::just()));

    // Assert
    ASSERT(value == 42);
}

/// Nothrow entries produce a single valid, non-throwing exit sender.
void test_nothrow_entry_signatures() {
    // Arrange
    using env    = ex::env<>;
    using sender = decltype(ex::nest_scopes(ex::just(ex::just()), ex::just(ex::just())));

    // Act
    using exit = ex::exit_scope_sender_of_t<sender, env>;
    using sigs = ex::completion_signatures_of_t<sender, env>;

    // Assert
    static_assert(ex::enter_scope_sender_in<sender, env>);
    static_assert(ex::exit_scope_sender_in<exit, env>);
    static_assert(std::same_as<sigs, ex::completion_signatures<ex::set_value_t(exit)>>);
}

/// Returns an enter scope sender that appends `id` to `log` on entry and the corresponding lowercase letter on exit.
auto scope(std::string& log, char id) {
    return ex::just() | ex::then([&log, id]() noexcept {
               log += id;
               return ex::just() | ex::then([&log, id]() noexcept { log += std::tolower(id); });
           });
}

/// The returned exit sender is independent of the completed entry operation.
void test_separate_exit() {
    // Arrange
    std::string log;
    auto        nested = ex::nest_scopes(scope(log, 'A'), scope(log, 'B'));

    // Act
    auto result = ex::sync_wait(nested);
    ASSERT(result && log == "AB");
    ex::sync_wait(std::move(std::get<0>(*result)));

    // Assert
    ASSERT(log == "ABba");
}

/// An exit receiver whose copy constructor may throw and whose move constructor is non-throwing.
struct exit_receiver {
    using receiver_concept = ex::receiver_tag;
    bool& completed_;

    explicit exit_receiver(bool& completed) noexcept : completed_(completed) {}
    exit_receiver(const exit_receiver& other) : completed_(other.completed_) {}
    exit_receiver(exit_receiver&&) noexcept = default;
    void set_value() && noexcept { completed_ = true; }
};

/// Connecting the exit sender is non-throwing only when constructing the receiver is non-throwing.
void test_exit_connect_noexcept() {
    // Arrange
    auto nested = ex::nest_scopes(ex::just(ex::just()), ex::just(ex::just()));
    auto first  = ex::sync_wait(nested);
    auto second = ex::sync_wait(nested);
    ASSERT(first && second);
    auto&         a                = std::get<0>(*first);
    auto&         b                = std::get<0>(*second);
    bool          first_completed  = false;
    bool          second_completed = false;
    exit_receiver lvalue{first_completed};
    exit_receiver rvalue{second_completed};

    // Act
    auto op1 = ex::connect(std::move(a), lvalue);
    auto op2 = ex::connect(std::move(b), std::move(rvalue));
    ex::start(op1);
    ex::start(op2);

    // Assert
    static_assert(!noexcept(ex::connect(std::move(a), lvalue)));
    static_assert(noexcept(ex::connect(std::move(b), std::move(rvalue))));
    ASSERT(first_completed && second_completed);
}

/// Work runs inside all three scopes.
void test_within_nested_scopes() {
    // Arrange
    std::string log;
    auto        nested = ex::nest_scopes(scope(log, 'A'), scope(log, 'B'), scope(log, 'C'));
    auto        work   = ex::just() | ex::then([&log]() noexcept {
                    log += '*';
                    return 42;
                         });

    // Act
    auto result = ex::sync_wait(ex::within(std::move(nested), std::move(work)));

    // Assert
    ASSERT(result && std::get<0>(*result) == 42);
    ASSERT(log == "ABC*cba");
}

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

/// Shared failures are advertised once, even when multiple entries can report them.
void test_failure_signatures() {
    // Arrange
    using env    = ex::env<>;
    using sender = decltype(ex::nest_scopes(failing_entry_sender{}, failing_entry_sender{}));

    // Act
    using exit = ex::exit_scope_sender_of_t<sender, env>;
    using sigs = ex::completion_signatures_of_t<sender, env>;

    // Assert
    static_assert(ex::enter_scope_sender_in<sender>);
    static_assert(
        std::same_as<sigs,
                     ex::completion_signatures<ex::set_value_t(exit), ex::set_error_t(int), ex::set_stopped_t()>>);
}

/// Records the final completion in `log` by appending 'V' for `set_value`, 'E' for `set_error(42)`, or 'S' for
/// `set_stopped`.
struct record_receiver {
    using receiver_concept = ex::receiver_tag;
    std::string& log;
    template <typename... Args>
    void set_value(Args&&...) && noexcept {
        log += 'V';
    }
    void set_error(int value) && noexcept {
        ASSERT(value == 42);
        log += 'E';
    }
    void set_error(std::exception_ptr) && noexcept { ASSERT_UNREACHABLE(); }
    void set_stopped() && noexcept { log += 'S'; }
};

/// Only the entered prefix is unwound, before reporting the original failure.
void test_rollback() {
    // Arrange
    std::string log;
    auto        run = [&](auto... entries) {
        log.clear();
        auto op = ex::connect(ex::nest_scopes(std::move(entries)...), record_receiver{log});
        ex::start(op);
        return log;
    };

    // Act & assert
    ASSERT(run(failing_entry_sender{false}, scope(log, 'B')) == "E");
    ASSERT(run(scope(log, 'A'), failing_entry_sender{false}, scope(log, 'C')) == "AaE");
    ASSERT(run(scope(log, 'A'), scope(log, 'B'), failing_entry_sender{false}) == "ABbaE");
    ASSERT(run(scope(log, 'A'), scope(log, 'B'), failing_entry_sender{true}) == "ABbaS");
}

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

/// Neither a later entry nor final failure can overtake a pending operation.
void test_deferred_rollback() {
    // Arrange
    std::string             log;
    manual_completion_event event;
    auto                    delayed = manual_completion_sender{event} //
                                      | ex::then([&]() noexcept {
                         log += 'B';
                         return manual_completion_sender{event} | ex::then([&]() noexcept { log += 'b'; });
                                        });
    auto sender = ex::nest_scopes(scope(log, 'A'), std::move(delayed), scope(log, 'C'), failing_entry_sender{false});
    auto op     = ex::connect(std::move(sender), record_receiver{log});

    // Act
    ex::start(op);
    ASSERT(log == "A");
    event.complete();
    ASSERT(log == "ABCc");
    event.complete();

    // Assert
    ASSERT(log == "ABCcbaE");
}

/// Normal completion also waits for each exit.
void test_deferred_exit() {
    // Arrange
    std::string             log;
    manual_completion_event event;
    auto                    sender = ex::nest_scopes(scope(log, 'A'), ex::just(manual_completion_sender{event}));
    auto                    op     = ex::connect(ex::within(std::move(sender), ex::just()), record_receiver{log});

    // Act
    ex::start(op);
    ASSERT(log == "A");
    event.complete();

    // Assert
    ASSERT(log == "AaV");
}

/// An enter scope sender that reports a caller-owned error by reference.
struct reference_error_sender {
    using sender_concept = ex::sender_tag;
    int& error_;

    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return ex::completion_signatures<ex::set_value_t(decltype(ex::just())), ex::set_error_t(int&)>{};
    }

    template <typename Receiver>
    struct operation {
        using operation_state_concept = ex::operation_state_tag;
        Receiver receiver_;
        int&     error_;
        void     start() & noexcept { ex::set_error(std::move(receiver_), error_); }
    };

    template <typename Receiver>
    auto connect(Receiver receiver) && noexcept -> operation<Receiver> {
        return {std::move(receiver), error_};
    }
};

/// Rollback preserves the identity of an error delivered by reference until the last exit completes.
void test_error_by_reference() {
    // Arrange
    int                     error    = 42;
    int*                    received = nullptr;
    manual_completion_event event;
    auto nested = ex::nest_scopes(ex::just(manual_completion_sender{event}), reference_error_sender{error});
    using exit  = ex::exit_scope_sender_of_t<decltype(nested), ex::env<>>;
    using sigs  = ex::completion_signatures_of_t<decltype(nested), ex::env<>>;
    struct error_receiver {
        using receiver_concept = ex::receiver_tag;
        int*& received_;
        void  set_value(exit) && noexcept { ASSERT_UNREACHABLE(); }
        void  set_error(int& error) && noexcept { received_ = &error; }
        void  set_error(std::exception_ptr) && noexcept { ASSERT_UNREACHABLE(); }
    };
    auto op = ex::connect(std::move(nested), error_receiver{received});

    // Act
    ex::start(op);
    ASSERT(received == nullptr);
    event.complete();

    // Assert
    static_assert(std::same_as<sigs, ex::completion_signatures<ex::set_value_t(exit), ex::set_error_t(int&)>>);
    ASSERT(received == &error);
}

/// An exit sender returned by reference remains usable after the entry operation is destroyed.
void test_exit_by_reference() {
    // Arrange
    std::string log;
    auto        exit  = ex::just() | ex::then([&]() noexcept { log += 'a'; });
    auto        first = ex::just() | ex::then([exit]() noexcept -> const auto& { return exit; });

    // Act
    auto result = ex::sync_wait(ex::nest_scopes(std::move(first), scope(log, 'B')));
    ASSERT(result);
    ex::sync_wait(std::move(std::get<0>(*result)));

    // Assert
    ASSERT(log == "Bba");
}

/// A move-only exit sender runs before the outer scope exits.
void test_move_only_exit() {
    // Arrange
    std::string log;
    auto second = ex::just(ex::just(std::make_unique<char>('b')) | ex::then([&](auto id) noexcept { log += *id; }));

    // Act
    auto result = ex::sync_wait(ex::nest_scopes(scope(log, 'A'), std::move(second)));
    ASSERT(result);
    ex::sync_wait(std::move(std::get<0>(*result)));

    // Assert
    ASSERT(log == "Aba");
}

/// An enter scope sender with fixed completion signatures that connects only in `environment`.
struct restricted_entry_sender {
    using sender_concept = ex::sender_tag;
    struct environment {};

    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return ex::completion_signatures<ex::set_value_t(decltype(ex::just()))>{};
    }

    template <typename Receiver>
        requires std::same_as<ex::env_of_t<Receiver>, environment>
    auto connect(Receiver receiver) && noexcept {
        return ex::connect(ex::just(ex::just()), std::move(receiver));
    }
};

/// Without an environment, a deferred connection must be treated as potentially throwing.
void test_environment_free_signatures() {
    // Arrange
    using sender = decltype(ex::nest_scopes(ex::just(ex::just()), restricted_entry_sender{}));
    using exit   = ex::exit_scope_sender_of_t<sender, restricted_entry_sender::environment>;

    // Act
    using unknown = ex::completion_signatures_of_t<sender>;
    using known   = ex::completion_signatures_of_t<sender, restricted_entry_sender::environment>;

    // Assert
    static_assert(
        std::same_as<unknown, ex::completion_signatures<ex::set_value_t(exit), ex::set_error_t(std::exception_ptr)>>);
    static_assert(std::same_as<known, ex::completion_signatures<ex::set_value_t(exit)>>);
}

/// An exit sender that requires an environment to determine its completion signatures and guarantees a non-throwing
/// connection only in `environment`.
struct conditional_exit_sender {
    using sender_concept = ex::sender_tag;
    struct environment {};
    template <typename, typename Env>
    static consteval auto get_completion_signatures() {
        return ex::completion_signatures<ex::set_value_t()>{};
    }
    template <typename Receiver>
    auto connect(Receiver receiver) && noexcept(std::same_as<ex::env_of_t<Receiver>, environment>) {
        return ex::connect(ex::just(), std::move(receiver));
    }
};

/// Check each owned exit in the receiver environment.
void test_environment() {
    // Arrange
    using valid  = conditional_exit_sender::environment;
    using nested = decltype(ex::nest_scopes(ex::just(ex::just()), ex::just(conditional_exit_sender{})));

    // Act
    using exit = ex::exit_scope_sender_of_t<nested, valid>;

    // Assert
    static_assert(ex::exit_scope_sender_in<exit, valid>);
    static_assert(!ex::sender_in<nested, ex::env<>>);
    static_assert(!ex::sender_in<nested>);
    static_assert(!ex::sender_in<decltype(ex::nest_scopes(ex::just(ex::just(1)), ex::just(ex::just()))), valid>);
}

#ifdef __cpp_exceptions
/// Identifies the operation that failed while constructing an entry sender.
enum class transfer_failure { copy, move };

/// A no-op scope that can fail on copy or move once the test enables failure.
template <transfer_failure Failure>
struct throwing_scope_sender {
    using sender_concept = ex::sender_tag;
    bool& fail_;

    explicit throwing_scope_sender(bool& fail) noexcept : fail_(fail) {}
    throwing_scope_sender(const throwing_scope_sender& other) noexcept(Failure != transfer_failure::copy)
        : fail_(other.fail_) {
        if constexpr (Failure == transfer_failure::copy) {
            if (fail_)
                throw Failure;
        }
    }
    throwing_scope_sender(throwing_scope_sender&& other) noexcept(Failure != transfer_failure::move)
        : fail_(other.fail_) {
        if constexpr (Failure == transfer_failure::move) {
            if (fail_)
                throw Failure;
        }
    }

    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return ex::completion_signatures<ex::set_value_t(decltype(ex::just()))>{};
    }

    template <typename Receiver>
    auto connect(Receiver receiver) && noexcept {
        return ex::connect(ex::just(ex::just()), std::move(receiver));
    }
};

/// Moving a later scope into the operation state can fail before the first scope is entered.
void test_throwing_scope_move() {
    // Arrange
    bool        fail = false;
    std::string log;
    auto        nested = ex::nest_scopes(scope(log, 'A'), throwing_scope_sender<transfer_failure::move>{fail});
    fail               = true;

    // Act
    try {
        static_cast<void>(ex::connect(std::move(nested), record_receiver{log}));
        ASSERT_UNREACHABLE();
    } catch (transfer_failure error) {
        ASSERT(error == transfer_failure::move);
    }

    // Assert
    static_assert(!noexcept(ex::connect(std::move(nested), record_receiver{log})));
    ASSERT(log.empty());
}

/// Connecting an lvalue sender propagates a scope copy failure before entering any scope.
void test_throwing_scope_copy() {
    // Arrange
    bool        fail = false;
    std::string log;
    auto        nested = ex::nest_scopes(scope(log, 'A'), throwing_scope_sender<transfer_failure::copy>{fail});
    fail               = true;

    // Act
    try {
        static_cast<void>(ex::connect(nested, record_receiver{log}));
        ASSERT_UNREACHABLE();
    } catch (transfer_failure error) {
        ASSERT(error == transfer_failure::copy);
    }

    // Assert
    static_assert(!noexcept(ex::connect(nested, record_receiver{log})));
    static_assert(noexcept(ex::connect(std::move(nested), record_receiver{log})));
    ASSERT(log.empty());
}

/// Connection failure before the first entry propagates to the caller. Later failures trigger rollback.
struct throwing_entry {
    using sender_concept = ex::sender_tag;
    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return ex::completion_signatures<ex::set_value_t(decltype(ex::just()))>{};
    }
    template <typename Receiver>
    auto connect(Receiver receiver) && -> decltype(ex::connect(ex::just(ex::just()), std::move(receiver))) {
        throw 17;
    }
};

/// The first connection alone contributes to the connection exception specification for nothrow-movable scopes.
void test_connect_signatures() {
    // Arrange
    std::string log;
    auto        first = ex::nest_scopes(throwing_entry{}, ex::just(ex::just()));
    auto        later = ex::nest_scopes(ex::just(ex::just()), throwing_entry{});

    // Act
    using env  = ex::env<>;
    using exit = ex::exit_scope_sender_of_t<decltype(later), env>;
    using sigs = ex::completion_signatures_of_t<decltype(later), env>;

    // Assert
    static_assert(!noexcept(ex::connect(std::move(first), record_receiver{log})));
    static_assert(noexcept(ex::connect(std::move(later), record_receiver{log})));
    static_assert(
        std::same_as<sigs, ex::completion_signatures<ex::set_value_t(exit), ex::set_error_t(std::exception_ptr)>>);
}

/// Failure to connect the first scope escapes connect without starting later entries.
void test_initial_connect_failure() {
    // Arrange
    std::string log;
    auto        nested = ex::nest_scopes(throwing_entry{}, scope(log, 'B'));

    // Act
    try {
        static_cast<void>(ex::connect(std::move(nested), record_receiver{log}));
        ASSERT_UNREACHABLE();
    } catch (int error) {
        ASSERT(error == 17);
    }

    // Assert
    ASSERT(log.empty());
}

/// An error whose move into completion storage fails.
struct throwing_error {
    throwing_error(const throwing_error&) = default;
    throwing_error()                      = default;
    throwing_error(throwing_error&&) { throw 17; }
};

/// Delivers the error directly so its first move occurs in rollback.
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

/// Setup and storage exceptions must reach the caller after cleanup.
template <typename Failure>
void test_exception_rollback() {
    // Arrange
    std::string log;
    auto        sender = ex::nest_scopes(scope(log, 'A'), scope(log, 'B'), Failure{});

    // Act
    try {
        ex::sync_wait(std::move(sender));
        ASSERT_UNREACHABLE();
    } catch (int error) {
        ASSERT(error == 17);
    }

    // Assert
    ASSERT(log == "ABba");
}
#endif
} // namespace

TEST(exec_nest_scopes) {
    test_empty_scope();
    test_single_scope_decay_copy();
    test_single_scope_lifetime();
    test_nothrow_entry_signatures();
    test_separate_exit();
    test_exit_connect_noexcept();
    test_within_nested_scopes();
    test_failure_signatures();
    test_rollback();
    test_deferred_rollback();
    test_deferred_exit();
    test_error_by_reference();
    test_exit_by_reference();
    test_move_only_exit();
    test_environment_free_signatures();
    test_environment();
#ifdef __cpp_exceptions
    test_throwing_scope_move();
    test_throwing_scope_copy();
    test_connect_signatures();
    test_initial_connect_failure();
    test_exception_rollback<throwing_entry>();
    test_exception_rollback<storage_failure>();
#endif
}
