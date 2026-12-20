// tests/beman/execution/exec-enter-scopes.test.cpp                    -*-C++-*-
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
#include <beman/execution/detail/enter_scopes.hpp>
#include <beman/execution/detail/nest_scopes.hpp>
#include <beman/execution/detail/read_env.hpp>
#include <beman/execution/detail/get_stop_token.hpp>
#include <beman/execution/detail/completion_signatures_of_t.hpp>
#include <beman/execution/detail/enter_scope_sender_in.hpp>
#include <beman/execution/detail/exit_scope_sender_in.hpp>
#include <beman/execution/detail/exit_scope_sender_of_t.hpp>
#include <beman/execution/detail/env_of_t.hpp>
#include <beman/execution/detail/forwarding_query.hpp>
#include <beman/execution/detail/just.hpp>
#include <beman/execution/detail/let.hpp>
#include <beman/execution/detail/sender_in.hpp>
#include <beman/execution/detail/stop_token_of_t.hpp>
#include <beman/execution/detail/within.hpp>
#include <beman/execution/detail/then.hpp>
#include <beman/execution/detail/sync_wait.hpp>
#include <beman/execution/detail/env.hpp>
#endif

namespace {
namespace ex = test_std;

/// With no arguments, `enter_scopes` returns a no-op scope of the same type as `just(just())`.
void test_empty_scope() {
    // Arrange
    auto empty = ex::enter_scopes();

    // Act
    auto result = ex::sync_wait(ex::within(std::move(empty), ex::just()));

    // Assert
    static_assert(std::same_as<decltype(ex::enter_scopes()), decltype(ex::just(ex::just()))>);
    ASSERT(result.has_value());
}

/// A single scope is returned by value. Copying this sender can throw, but moving it cannot.
void test_single_scope_decay_copy() {
    // Arrange
    auto one = ex::just(std::string{}) | ex::then([](std::string) noexcept { return ex::just(); });

    // Act
    using lvalue = decltype(ex::enter_scopes(std::as_const(one)));
    using rvalue = decltype(ex::enter_scopes(std::move(one)));

    // Assert
    static_assert(std::same_as<lvalue, decltype(one)>);
    static_assert(std::same_as<rvalue, decltype(one)>);
    static_assert(!noexcept(ex::enter_scopes(std::as_const(one))));
    static_assert(noexcept(ex::enter_scopes(std::move(one))));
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
    auto&& combined = ex::enter_scopes(make_scope());
    ex::sync_wait(ex::within(std::move(combined), ex::just()));

    // Assert
    ASSERT(value == 42);
}

/// Nothrow entries produce a single valid, non-throwing exit sender.
void test_nothrow_entry_signatures() {
    // Arrange
    using env    = ex::env<>;
    using sender = decltype(ex::enter_scopes(ex::just(ex::just()), ex::just(ex::just())));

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
    auto        combined = ex::enter_scopes(scope(log, 'A'), scope(log, 'B'));

    // Act
    auto result = ex::sync_wait(combined);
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
    auto combined = ex::enter_scopes(ex::just(ex::just()), ex::just(ex::just()));
    auto first    = ex::sync_wait(combined);
    auto second   = ex::sync_wait(combined);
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
void test_within_combined_scopes() {
    // Arrange
    std::string log;
    auto        combined = ex::nest_scopes(scope(log, 'A'), ex::enter_scopes(scope(log, 'B'), scope(log, 'C')));
    auto        work     = ex::just() | ex::then([&log]() noexcept {
                    log += '*';
                    return 42;
                           });

    // Act
    auto result = ex::sync_wait(ex::within(std::move(combined), std::move(work)));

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
    using sender = decltype(ex::enter_scopes(failing_entry_sender{}, failing_entry_sender{}));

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

/// All successfully entered scopes exit before the receiver observes the failure.
void test_rollback() {
    // Arrange
    std::string log;
    auto        run = [&](auto... entries) {
        log.clear();
        auto op = ex::connect(ex::enter_scopes(std::move(entries)...), record_receiver{log});
        ex::start(op);
        return log;
    };

    // Act & assert
    ASSERT(run(failing_entry_sender{false}, failing_entry_sender{false}) == "E");
    ASSERT(run(failing_entry_sender{false}, scope(log, 'B')) == "BbE");
    ASSERT(run(scope(log, 'A'), failing_entry_sender{false}, scope(log, 'C')) == "ACcaE");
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

/// An exit sender returned by reference remains usable after the entry operation is destroyed.
void test_exit_by_reference() {
    // Arrange
    std::string log;
    auto        exit  = ex::just() | ex::then([&]() noexcept { log += 'a'; });
    auto        first = ex::just() | ex::then([exit]() noexcept -> const auto& { return exit; });

    // Act
    auto result = ex::sync_wait(ex::enter_scopes(std::move(first), scope(log, 'B')));
    ASSERT(result);
    ex::sync_wait(std::move(std::get<0>(*result)));

    // Assert
    ASSERT(log == "Bba");
}

/// The combined exit owns a move-only child.
void test_move_only_exit() {
    // Arrange
    std::string log;
    auto second = ex::just(ex::just(std::make_unique<char>('b')) | ex::then([&](auto id) noexcept { log += *id; }));

    // Act
    auto result = ex::sync_wait(ex::enter_scopes(scope(log, 'A'), std::move(second)));
    ASSERT(result);
    ex::sync_wait(std::move(std::get<0>(*result)));

    // Assert
    ASSERT(log == "Aba");
}

/// Entries can overlap, as can exits. The body waits for all entries and the final receiver waits for all exits.
void test_concurrent_scopes() {
    // Arrange
    std::string             log;
    manual_completion_event a, b, x, y;
    auto                    delayed = [](manual_completion_event& entry, manual_completion_event& exit) {
        return manual_completion_sender{entry} |
               ex::then([&exit]() noexcept { return manual_completion_sender{exit}; });
    };
    auto entries = ex::enter_scopes(delayed(a, x), delayed(b, y));
    auto body    = ex::just() | ex::then([&]() noexcept { log += '*'; });
    auto op      = ex::connect(ex::within(std::move(entries), std::move(body)), record_receiver{log});

    // Act
    ex::start(op);
    ASSERT(a.callback_ && b.callback_);
    b.complete();
    ASSERT(log.empty() && !x.callback_ && !y.callback_);
    a.complete();
    ASSERT(log == "*" && x.callback_ && y.callback_);
    x.complete();
    ASSERT(log == "*");
    y.complete();

    // Assert
    ASSERT(log == "*V");
}

/// A late success is included in rollback. Both exits start before either completes.
void test_concurrent_rollback(bool stop) {
    // Arrange
    std::string             log;
    manual_completion_event late, x, y;
    auto delayed = manual_completion_sender{late} | ex::then([&]() noexcept { return manual_completion_sender{y}; });
    auto entries =
        ex::enter_scopes(ex::just(manual_completion_sender{x}), failing_entry_sender{stop}, std::move(delayed));
    auto op = ex::connect(std::move(entries), record_receiver{log});

    // Act
    ex::start(op);
    ASSERT(log.empty() && !x.callback_ && !y.callback_);
    late.complete();
    ASSERT(log.empty() && x.callback_ && y.callback_);
    y.complete();
    ASSERT(log.empty());
    x.complete();

    // Assert
    ASSERT(log == (stop ? "S" : "E"));
}

/// An entry that reports stopped or an error when the test completes `event`.
auto delayed_failure(manual_completion_event& event, bool stop) {
    return manual_completion_sender{event} | ex::let_value([stop]() noexcept { return failing_entry_sender{stop}; });
}

/// Rollback waits for every pending entry and exits each scope that succeeds after the failure.
void test_failure_with_multiple_pending_entries() {
    // Arrange
    std::string             log;
    manual_completion_event first, second, failure;
    auto                    delayed = [&](manual_completion_event& event, char id) {
        return manual_completion_sender{event} |
               ex::then([&log, id]() noexcept { return ex::just() | ex::then([&log, id]() noexcept { log += id; }); });
    };
    auto entries = ex::enter_scopes(delayed(first, 'a'), delayed_failure(failure, false), delayed(second, 'b'));
    auto op      = ex::connect(std::move(entries), record_receiver{log});

    // Act
    ex::start(op);
    ASSERT(first.callback_ && second.callback_ && failure.callback_);
    failure.complete();
    ASSERT(log.empty());
    second.complete();
    ASSERT(log.empty());
    first.complete();

    // Assert
    ASSERT(log == "abE" || log == "baE"); // codespell:ignore bae
}

/// An entry error takes precedence over a stopped entry in either completion order, after rollback.
void test_entry_error_takes_precedence_over_stopped(bool stop_first) {
    // Arrange
    std::string             log;
    manual_completion_event error, stopped, exit;
    auto                    entries = ex::enter_scopes(
        delayed_failure(error, false), delayed_failure(stopped, true), ex::just(manual_completion_sender{exit}));
    auto op = ex::connect(std::move(entries), record_receiver{log});

    // Act
    ex::start(op);
    ASSERT(error.callback_ && stopped.callback_);
    (stop_first ? stopped : error).complete();
    ASSERT(log.empty() && !exit.callback_);
    (stop_first ? error : stopped).complete();
    ASSERT(log.empty() && exit.callback_);
    exit.complete();

    // Assert
    ASSERT(log == "E");
}

/// A failed entry requests stop for other entries. This stop request does not cancel rollback.
void test_entry_failure_requests_stop_for_entries_only() {
    // Arrange
    std::string log;
    auto        entry   = ex::read_env(ex::get_stop_token) | ex::then([&](auto token) noexcept {
                     ASSERT(token.stop_requested());
                     return ex::read_env(ex::get_stop_token) | ex::then([&](auto exit_token) noexcept {
                                ASSERT(exit_token.stop_possible() && !exit_token.stop_requested());
                                log += 'x';
                            });
                          });
    auto        entries = ex::enter_scopes(failing_entry_sender{false}, std::move(entry));
    auto        op      = ex::connect(std::move(entries), record_receiver{log});

    // Act
    ex::start(op);

    // Assert
    ASSERT(log == "xE");
}

/// The entry's exit type depends on the stop token supplied to the entry, even with an empty outer environment.
void test_entry_selects_exit_in_child_environment() {
    // Arrange
    using env  = ex::env<>;
    auto entry = ex::read_env(ex::get_stop_token) | ex::then([](auto token) noexcept {
                     if constexpr (std::same_as<decltype(token), ex::stop_token_of_t<env>>)
                         return ex::just(1);
                     else
                         return ex::just();
                 });

    // Act
    using direct_exit   = ex::exit_scope_sender_of_t<decltype(entry), env>;
    using combined      = decltype(ex::enter_scopes(entry, ex::just(ex::just())));
    using combined_exit = ex::exit_scope_sender_of_t<combined, env>;

    // Assert
    static_assert(!ex::exit_scope_sender_in<direct_exit, env>);
    static_assert(!ex::sender_in<combined>);
    static_assert(ex::enter_scope_sender_in<combined, env>);
    static_assert(ex::exit_scope_sender_in<combined_exit, env>);
}

/// An exit whose connection is non-throwing only with both the caller's property and a child stop token.
struct conditional_exit_sender {
    using sender_concept = ex::sender_tag;
    struct property : ex::forwarding_query_t {};
    struct environment {
        auto query(property) const noexcept -> bool { return true; }
    };

    template <typename, typename Env>
    static consteval auto get_completion_signatures() {
        return ex::completion_signatures<ex::set_value_t()>{};
    }

    // MSVC 19.52 appears to accept an environment without property when the dependent
    // requires-expression is written directly in connect's noexcept specification.
    template <typename Env>
    static constexpr bool can_connect_nothrow = requires(const Env& env) {
        env.query(property{});
    } && !std::same_as<ex::stop_token_of_t<Env>, ex::stop_token_of_t<ex::env<>>>;

    template <typename Receiver>
    auto connect(Receiver receiver) && noexcept(can_connect_nothrow<ex::env_of_t<Receiver>>) {
        return ex::connect(ex::just(), std::move(receiver));
    }
};

/// Each exit must be non-throwing to connect in the environment in which it will run.
void test_exit_requires_nothrow_connection_in_child_environment() {
    // Arrange
    using env      = conditional_exit_sender::environment;
    using combined = decltype(ex::enter_scopes(ex::just(ex::just()), ex::just(conditional_exit_sender{})));

    // Act
    using exit = ex::exit_scope_sender_of_t<combined, env>;

    // Assert
    static_assert(!ex::exit_scope_sender_in<conditional_exit_sender, env>);
    static_assert(ex::exit_scope_sender_in<exit, env>);
    static_assert(!ex::sender_in<combined, ex::env<>>);
    static_assert(!ex::sender_in<combined>);
}

/// Entries must produce exactly one exit that completes with no values.
void test_invalid_scopes() {
    // Arrange
    auto valid = ex::just(ex::just());

    // Act
    using missing = decltype(ex::enter_scopes(valid, ex::just()));
    using invalid = decltype(ex::enter_scopes(valid, ex::just(ex::just(1))));

    // Assert
    static_assert(!ex::sender_in<missing, ex::env<>>);
    static_assert(!ex::sender_in<invalid, ex::env<>>);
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

/// `enter_scopes` reports the original error value even if the referenced object changes during rollback.
void test_reference_error() {
    // Arrange
    int                     error = 42;
    std::string             log;
    manual_completion_event event;
    auto entries = ex::enter_scopes(ex::just(manual_completion_sender{event}), reference_error_sender{error});
    using exit   = ex::exit_scope_sender_of_t<decltype(entries), ex::env<>>;
    using sigs   = ex::completion_signatures_of_t<decltype(entries), ex::env<>>;
    auto op      = ex::connect(std::move(entries), record_receiver{log});

    // Act
    ex::start(op);
    ASSERT(log.empty());
    error = 0;
    event.complete();

    // Assert
    static_assert(std::same_as<sigs, ex::completion_signatures<ex::set_value_t(exit), ex::set_error_t(int)>>);
    ASSERT(log == "E");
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

/// Connecting an rvalue sender propagates a scope move failure before entering any scope.
void test_throwing_scope_move() {
    // Arrange
    bool        fail = false;
    std::string log;
    auto        entries = ex::enter_scopes(scope(log, 'A'), throwing_scope_sender<transfer_failure::move>{fail});
    fail                = true;

    // Act
    try {
        static_cast<void>(ex::connect(std::move(entries), record_receiver{log}));
        ASSERT_UNREACHABLE();
    } catch (transfer_failure error) {
        ASSERT(error == transfer_failure::move);
    }

    // Assert
    static_assert(!noexcept(ex::connect(std::move(entries), record_receiver{log})));
    ASSERT(log.empty());
}

/// Connecting an lvalue sender propagates a scope copy failure before entering any scope.
void test_throwing_scope_copy() {
    // Arrange
    bool        fail = false;
    std::string log;
    auto        entries = ex::enter_scopes(scope(log, 'A'), throwing_scope_sender<transfer_failure::copy>{fail});
    fail                = true;

    // Act
    try {
        static_cast<void>(ex::connect(entries, record_receiver{log}));
        ASSERT_UNREACHABLE();
    } catch (transfer_failure error) {
        ASSERT(error == transfer_failure::copy);
    }

    // Assert
    static_assert(!noexcept(ex::connect(entries, record_receiver{log})));
    static_assert(noexcept(ex::connect(std::move(entries), record_receiver{log})));
    ASSERT(log.empty());
}

/// An enter scope sender whose connection always throws 17.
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

/// A throwing connection in any position makes connect potentially throwing without adding an error completion.
void test_connect_signatures() {
    // Arrange
    std::string log;
    auto        first = ex::enter_scopes(throwing_entry{}, ex::just(ex::just()));
    auto        later = ex::enter_scopes(ex::just(ex::just()), throwing_entry{});

    // Act
    using env  = ex::env<>;
    using exit = ex::exit_scope_sender_of_t<decltype(later), env>;
    using sigs = ex::completion_signatures_of_t<decltype(later), env>;

    // Assert
    static_assert(!noexcept(ex::connect(std::move(first), record_receiver{log})));
    static_assert(!noexcept(ex::connect(std::move(later), record_receiver{log})));
    static_assert(std::same_as<sigs, ex::completion_signatures<ex::set_value_t(exit)>>);
    static_assert(std::same_as<sigs, ex::completion_signatures_of_t<decltype(first), env>>);
}

/// Failure to connect either scope propagates to the caller before any scope is entered.
void test_connect_failure() {
    // Arrange
    std::string log;
    auto        check = [&](auto entries) {
        // Act
        try {
            static_cast<void>(ex::connect(std::move(entries), record_receiver{log}));
            ASSERT_UNREACHABLE();
        } catch (int error) {
            ASSERT(error == 17);
        }

        // Assert
        ASSERT(log.empty());
    };

    check(ex::enter_scopes(throwing_entry{}, scope(log, 'B')));
    check(ex::enter_scopes(scope(log, 'A'), throwing_entry{}));
}

/// An error whose move constructor throws.
struct throwing_error {
    throwing_error(const throwing_error&) = default;
    throwing_error()                      = default;
    throwing_error(throwing_error&&) { throw 17; }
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

/// Storage exceptions must reach the caller after cleanup.
void test_exception_rollback() {
    // Arrange
    std::string log;
    auto        sender = ex::enter_scopes(scope(log, 'A'), scope(log, 'B'), storage_failure{});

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

TEST(exec_enter_scopes) {
    test_empty_scope();
    test_single_scope_decay_copy();
    test_single_scope_lifetime();
    test_nothrow_entry_signatures();
    test_separate_exit();
    test_exit_connect_noexcept();
    test_within_combined_scopes();
    test_failure_signatures();
    test_rollback();
    test_exit_by_reference();
    test_move_only_exit();
    test_concurrent_scopes();
    test_concurrent_rollback(false);
    test_concurrent_rollback(true);
    test_failure_with_multiple_pending_entries();
    test_entry_error_takes_precedence_over_stopped(false);
    test_entry_error_takes_precedence_over_stopped(true);
    test_entry_failure_requests_stop_for_entries_only();
    test_entry_selects_exit_in_child_environment();
    test_exit_requires_nothrow_connection_in_child_environment();
    test_invalid_scopes();
    test_reference_error();
#ifdef __cpp_exceptions
    test_throwing_scope_move();
    test_throwing_scope_copy();
    test_connect_signatures();
    test_connect_failure();
    test_exception_rollback();
#endif
}
