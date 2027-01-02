// tests/beman/execution/exec-nest-scopes.test.cpp                    -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <test/scopes_test_common.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <cctype>
#include <concepts>
#include <exception>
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

namespace ex = test_std;
using namespace test::scopes;

namespace {
void add_to_log(std::string& log, char id) {
    BEMAN_EXECUTION_TRY { log += id; }
    BEMAN_EXECUTION_CATCH(...) { ASSERT_UNREACHABLE("unexpected exception"); }
}
/// With no arguments, `nest_scopes` returns a no-op scope of the same type as `just(just())`.
void test_empty_scope() {
    // Arrange
    auto empty = ex::nest_scopes();

    // Act
    auto result = ex::sync_wait(ex::within(empty, ex::just()));

    // Assert
    static_assert(std::same_as<decltype(ex::nest_scopes()), decltype(ex::just(ex::just()))>);
    ASSERT(result.has_value());
}

/// A single scope is returned by value. Copying this sender can throw, but moving it cannot.
void test_single_scope_decay_copy() {
    // Arrange
    auto one = ex::just(std::string{}) | ex::then([](const std::string&) noexcept { return ex::just(); });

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
               add_to_log(log, id);
               return ex::just() |
                      ex::then([&log, id]() noexcept { add_to_log(log, static_cast<char>(std::tolower(id))); });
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
                    add_to_log(log, '*');
                    return 42;
                         });

    // Act
    auto result = ex::sync_wait(ex::within(nested, work));

    // Assert
    ASSERT(result && std::get<0>(*result) == 42);
    ASSERT(log == "ABC*cba");
}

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

/// Neither a later entry nor final failure can overtake a pending operation.
void test_deferred_rollback() {
    // Arrange
    std::string             log;
    manual_completion_event event;
    auto                    delayed = manual_completion_sender{event} //
                                      | ex::then([&]() noexcept {
                         add_to_log(log, 'B');
                         return manual_completion_sender{event} | ex::then([&]() noexcept { add_to_log(log, 'b'); });
                                        });
    auto sender = ex::nest_scopes(scope(log, 'A'), delayed, scope(log, 'C'), failing_entry_sender{false});
    auto op     = ex::connect(sender, record_receiver{log});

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
    auto                    op     = ex::connect(ex::within(sender, ex::just()), record_receiver{log});

    // Act
    ex::start(op);
    ASSERT(log == "A");
    event.complete();

    // Assert
    ASSERT(log == "AaV");
}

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
        void  set_error(const std::exception_ptr&) && noexcept { ASSERT_UNREACHABLE(); }
    };
    auto op = ex::connect(nested, error_receiver{received});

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
    auto        exit  = ex::just() | ex::then([&]() noexcept { add_to_log(log, 'a'); });
    auto        first = ex::just() | ex::then([exit]() noexcept -> const auto& { return exit; });

    // Act
    auto result = ex::sync_wait(ex::nest_scopes(first, scope(log, 'B')));
    ASSERT(result);
    ex::sync_wait(std::move(std::get<0>(*result)));

    // Assert
    ASSERT(log == "Bba");
}

/// A move-only exit sender runs before the outer scope exits.
void test_move_only_exit() {
    // Arrange
    std::string log;
    auto        second =
        ex::just(ex::just(std::make_unique<char>('b')) | ex::then([&](auto id) noexcept { add_to_log(log, *id); }));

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

/// Rollback preserves the reference to a move-only entry error.
void test_noncopyable_error_reference() {
    // Arrange
    std::unique_ptr<int> error;
    auto                 entry = test::scopes::reference_error_sender{error};
    test::use(entry);

    // Act
    using sender = decltype(ex::nest_scopes(ex::just(ex::just()), entry));

    // Assert
    static_assert(ex::enter_scope_sender_in<decltype(entry), ex::env<>>);
    using exit     = ex::exit_scope_sender_of_t<sender, ex::env<>>;
    using expected = ex::completion_signatures<ex::set_value_t(exit), ex::set_error_t(std::unique_ptr<int>&)>;
    static_assert(std::same_as<ex::completion_signatures_of_t<sender, ex::env<>>, expected>);
}

/// Check each owned exit in the receiver environment.
void test_environment() {
    // Arrange
    using valid       = exit_env;
    using conditional = decltype(ex::nest_scopes(ex::just(ex::just()), ex::just(conditional_exit{})));
    using nested      = decltype(ex::nest_scopes(ex::just(ex::just()), ex::just(dependent_exit{})));

    // Act
    using exit = ex::exit_scope_sender_of_t<nested, valid>;

    // Assert
    static_assert(ex::exit_scope_sender_in<exit, valid>);
    static_assert(!ex::sender_in<nested, ex::env<>>);
    static_assert(!ex::sender_in<nested>);
    static_assert(ex::sender_in<conditional>);
    static_assert(ex::sender_in<conditional, valid>);
    static_assert(!ex::sender_in<conditional, ex::env<>>);
    static_assert(!ex::sender_in<decltype(ex::nest_scopes(ex::just(ex::just(1)), ex::just(ex::just()))), valid>);
}

#ifdef __cpp_exceptions
/// Moving a later scope into the operation state can fail before the first scope is entered.
void test_throwing_scope_move() {
    // Arrange
    bool        fail = false;
    std::string log;
    auto        nested = ex::nest_scopes(scope(log, 'A'), throwing_scope_sender<transfer_failure::move>{fail});
    fail               = true;
    test::use(fail);

    // Act
    try {
        static_cast<void>(ex::connect(std::move(nested), record_receiver{log}));
        ASSERT_UNREACHABLE();
    } catch (const test::exception<transfer_failure>& error) {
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
    test::use(fail);

    // Act
    try {
        static_cast<void>(ex::connect(nested, record_receiver{log}));
        ASSERT_UNREACHABLE();
    } catch (const test::exception<transfer_failure>& error) {
        ASSERT(error == transfer_failure::copy);
    }

    // Assert
    static_assert(!noexcept(ex::connect(nested, record_receiver{log})));
    static_assert(noexcept(ex::connect(std::move(nested), record_receiver{log})));
    ASSERT(log.empty());
}

/// The first connection alone contributes to the connection exception specification for nothrow-movable scopes.
void test_connect_signatures() {
    // Arrange
    std::string log;
    auto        first = ex::nest_scopes(throwing_entry<17>{}, ex::just(ex::just()));
    auto        later = ex::nest_scopes(ex::just(ex::just()), throwing_entry<17>{});
    test::use(first, later);

    // Act
    using env  = ex::env<>;
    using exit = ex::exit_scope_sender_of_t<decltype(later), env>;
    using sigs = ex::completion_signatures_of_t<decltype(later), env>;

    // Assert
    static_assert(!noexcept(ex::connect(first, record_receiver{log})));
    static_assert(noexcept(ex::connect(later, record_receiver{log})));
    static_assert(
        std::same_as<sigs, ex::completion_signatures<ex::set_value_t(exit), ex::set_error_t(std::exception_ptr)>>);
}

/// Failure to connect the first scope escapes connect without starting later entries.
void test_initial_connect_failure() {
    // Arrange
    std::string log;
    auto        nested = ex::nest_scopes(throwing_entry<17>{}, scope(log, 'B'));

    // Act
    try {
        static_cast<void>(ex::connect(nested, record_receiver{log}));
        ASSERT_UNREACHABLE();
    } catch (const test::exception<int>& error) {
        ASSERT(error == 17);
    }

    // Assert
    ASSERT(log.empty());
}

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
    } catch (const test::exception<int>& error) {
        ASSERT(error == 17);
    }

    // Assert
    ASSERT(log == "ABba");
}
#endif
} // namespace

TEST(exec_nest_scopes) {
    BEMAN_EXECUTION_TRY {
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
        test_noncopyable_error_reference();
        test_environment();
#ifdef __cpp_exceptions
        test_throwing_scope_move();
        test_throwing_scope_copy();
        test_connect_signatures();
        test_initial_connect_failure();
        test_exception_rollback<throwing_entry<17>>();
        test_exception_rollback<storage_failure>();
#endif
    }
    BEMAN_EXECUTION_CATCH(...) { ASSERT_UNREACHABLE(); }
}
