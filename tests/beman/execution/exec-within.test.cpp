// src/beman/execution/tests/exec-within.test.cpp                     -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <test/completion_test.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <exception>
#include <stdexcept>
#include <string>
#include <tuple>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
#else
#include <beman/execution/detail/within.hpp>
#include <beman/execution/detail/completion_signatures_of_t.hpp>
#include <beman/execution/detail/run_loop.hpp>
#include <beman/execution/detail/schedule.hpp>
#include <beman/execution/detail/just.hpp>
#include <beman/execution/detail/then.hpp>
#include <beman/execution/detail/sync_wait.hpp>
#include <beman/execution/detail/enter_scope_sender_in.hpp>
#include <beman/execution/detail/exit_scope_sender_of_t.hpp>
#include <beman/execution/detail/exit_scope_sender_in.hpp>
#include <beman/execution/detail/sender_in.hpp>
#endif

// ----------------------------------------------------------------------------

/// Returns a scope that does nothing and completes immediately.
auto empty_scope() -> test_std::sender auto {
    auto r = test_std::just(test_std::just());
    static_assert(test_std::enter_scope_sender_in<decltype(r), test_std::env<>>);
    return r;
}

/// Returns a scope that sets `enter_executed` to true when entered and sets `exit_executed` to true when exited.
auto tracing_scope(bool& enter_executed, bool& exit_executed) -> test_std::sender auto {
    test_std::sender auto exit_sender =
        test_std::just() | test_std::then([&exit_executed]() noexcept { exit_executed = true; });
    test_std::sender auto r =
        test_std::just() | test_std::then([&enter_executed, exit_sender]() noexcept -> decltype(exit_sender) {
            enter_executed = true;
            return exit_sender;
        });
    static_assert(test_std::enter_scope_sender_in<decltype(r), test_std::env<>>);
    return r;
}

/// Checks that we can make a trivial invocation of `within` and that it behaves as expected.
auto test_trivial_invocation() -> void {
    // Arrange
    bool                  executed{false};
    test_std::sender auto scope = empty_scope();
    test_std::sender auto work  = test_std::just() | test_std::then([&executed]() noexcept { executed = true; });

    // Act
    test_std::sync_wait(test_std::within(std::move(scope), std::move(work)));

    // Assert
    ASSERT(executed);
}

/// Checks that `within` adds no error completion when moving and connecting the work sender cannot throw.
auto test_nothrow_work_setup_signatures() -> void {
    // Arrange
    using sender = decltype(test_std::within(empty_scope(), test_std::just()));

    // Act
    using signatures = test_std::completion_signatures_of_t<sender, test_std::env<>>;

    // Assert
    static_assert(std::same_as<signatures, test_std::completion_signatures<test_std::set_value_t()>>);
}

/// Checks that scope action is properly executed when using `within`.
auto test_scope_use() -> void {

    // Arrange
    bool                  executed{false};
    bool                  enter_executed{false};
    bool                  exit_executed{false};
    test_std::sender auto scope = tracing_scope(enter_executed, exit_executed);
    test_std::sender auto work  = test_std::just() | test_std::then([&executed]() noexcept { executed = true; });

    // Act
    test_std::sync_wait(test_std::within(std::move(scope), std::move(work)));

    // Assert
    ASSERT(executed);
    ASSERT(enter_executed);
    ASSERT(exit_executed);
}

/// Checks that the completion values of work is properly propagated when using `within`.
auto test_work_completes_with_value() -> void {

    // Arrange
    bool                  enter_executed{false};
    bool                  exit_executed{false};
    test_std::sender auto scope = tracing_scope(enter_executed, exit_executed);
    test_std::sender auto work  = test_std::just(13, 17, 19);

    // Act
    auto r = test_std::sync_wait(test_std::within(std::move(scope), std::move(work)));

    // Assert
    ASSERT(enter_executed);
    ASSERT(exit_executed);
    ASSERT(r.has_value());
    ASSERT((*r == std::tuple{13, 17, 19}));
}

/// Sender with multiple value completion alternatives, but always completes with the int,int alternative.
struct sender_with_multiple_completions {
    using sender_concept        = test_std::sender_tag;
    using completion_signatures = test_std::completion_signatures<test_std::set_value_t(int, int),
                                                                  test_std::set_value_t(int, double),
                                                                  test_std::set_value_t(int, std::string),
                                                                  test_std::set_error_t(std::exception_ptr),
                                                                  test_std::set_stopped_t()>;
    template <typename, typename...>
    static consteval auto get_completion_signatures() -> completion_signatures {
        return {};
    }

    template <test_std::receiver Receiver>
    auto connect(Receiver&& rcvr) && noexcept {
        return test_std::connect(test_std::just(13, 17), std::forward<Receiver>(rcvr));
    }
};

/// Receiver that accepts all completions, but fails if the wrong completion is called.
struct int_int_receiver {
    using receiver_concept = test_std::receiver_tag;
    auto set_value(int x, int y) && noexcept -> void {
        ASSERT(x == 13);
        ASSERT(y == 17);
    }
    template <typename... Args>
    auto set_value(Args&&...) && noexcept -> void {
        ASSERT(!"generic set_value should not be called");
    }
    template <typename E>
    auto set_error(E&&) && noexcept -> void {
        ASSERT(!"set_error should not be called");
    }
    auto set_stopped() && noexcept -> void { ASSERT(!"set_stopped should not be called"); }
};

/// If the work has multiple value completion alternatives, check that the completion selection works appropriately.
auto test_work_with_multiple_values_alternatives() -> void {

    // Arrange
    bool                  enter_executed{false};
    bool                  exit_executed{false};
    test_std::sender auto scope = tracing_scope(enter_executed, exit_executed);
    test_std::sender auto work  = sender_with_multiple_completions{};

    // Act & assert
    test_std::sender auto s  = test_std::within(std::move(scope), std::move(work));
    auto                  op = test_std::connect(std::move(s), int_int_receiver{});
    test_std::start(op);

    // Assert
    ASSERT(enter_executed);
    ASSERT(exit_executed);
}

/// Checks that if the work completes with an error, the error is propagated and the exit scope is executed.
auto test_work_completes_with_error() -> void {

    // Arrange
    bool                  enter_executed{false};
    bool                  exit_executed{false};
    int                   result{0};
    test_std::sender auto scope = tracing_scope(enter_executed, exit_executed);
    test_std::sender auto work  = test_std::just_error(19);

    // Act
    test_std::sync_wait(test_std::within(std::move(scope), std::move(work)) |
                        test_std::upon_error([&result](int x) noexcept { result = x; }));

    // Assert
    ASSERT(enter_executed);
    ASSERT(exit_executed);
    ASSERT(result == 19);
}

/// Checks that if the work completes with stopped, the completion is propagated and the exit scope is executed.
auto test_work_completes_with_stopped() -> void {

    // Arrange
    bool                  enter_executed{false};
    bool                  exit_executed{false};
    bool                  work_stopped{false};
    test_std::sender auto scope = tracing_scope(enter_executed, exit_executed);
    test_std::sender auto work  = test_std::just_stopped();

    // Act
    test_std::sync_wait(test_std::within(std::move(scope), std::move(work)) |
                        test_std::upon_stopped([&work_stopped]() noexcept { work_stopped = true; }));

    // Assert
    ASSERT(enter_executed);
    ASSERT(exit_executed);
    ASSERT(work_stopped);
}

/// Checks that if the enter scope completes with error, the work isn't executed and the error is propagated.
#ifdef __cpp_exceptions
auto test_scope_enter_completes_with_error() -> void {

    // Arrange
    bool                  enter_executed{false};
    bool                  exit_executed{false};
    bool                  work_executed{false};
    test_std::sender auto exit_sender =
        test_std::just() | test_std::then([&exit_executed]() noexcept { exit_executed = true; });
    test_std::sender auto scope =
        test_std::just() | test_std::then([&enter_executed, exit_sender]() -> decltype(exit_sender) {
            enter_executed = true;
            throw 13; // simulate error in enter scope
            return exit_sender;
        });
    test_std::sender auto work =
        test_std::just() | test_std::then([&work_executed]() noexcept { work_executed = true; });

    // Act & assert
    try {
        test_std::sync_wait(test_std::within(std::move(scope), std::move(work)));
        ASSERT(!"Expected exception to be thrown");
    } catch (int e) {
        ASSERT(e == 13);
    }

    // Assert
    ASSERT(enter_executed);
    ASSERT(!work_executed);
    ASSERT(!exit_executed);
}
#endif // __cpp_exceptions

/// Sender that can complete with value or stopped, but always completes with stopped.
struct sender_completing_with_stopped {
    using sender_concept        = test_std::sender_tag;
    using completion_signatures = test_std::completion_signatures<test_std::set_value_t(), test_std::set_stopped_t()>;
    template <typename, typename...>
    static consteval auto get_completion_signatures() -> completion_signatures {
        return {};
    }

    template <test_std::receiver Receiver>
    auto connect(Receiver&& rcvr) && noexcept {
        return test_std::connect(test_std::just_stopped(), std::forward<Receiver>(rcvr));
    }
};

/// Checks that if the enter scope completes with stopped, the work isn't executed and the stopped is propagated.
auto test_scope_enter_completes_with_stopped() -> void {

    // Arrange
    bool                  exit_executed{false};
    bool                  work_executed{false};
    bool                  work_stopped{false};
    test_std::sender auto exit_sender =
        test_std::just() | test_std::then([&exit_executed]() noexcept { exit_executed = true; });
    test_std::sender auto scope =
        sender_completing_with_stopped{} |
        test_std::then([exit_sender]() noexcept -> decltype(exit_sender) { return exit_sender; });
    test_std::sender auto work =
        test_std::just() | test_std::then([&work_executed]() noexcept { work_executed = true; });

    // Act
    test_std::sync_wait(test_std::within(std::move(scope), std::move(work)) |
                        test_std::upon_stopped([&work_stopped]() noexcept { work_stopped = true; }));

    // Assert
    ASSERT(!work_executed);
    ASSERT(!exit_executed);
    ASSERT(work_stopped);
}

namespace {
#ifdef __cpp_exceptions
/// The step that fails while preparing to run the work sender after scope entry.
enum class setup_failure { move, connect };

/// A work sender that throws at the selected step when the failure flag is set.
template <setup_failure Failure>
struct failing_work {
    using sender_concept = test_std::sender_tag;
    bool& fail;

    explicit failing_work(bool& flag) noexcept : fail(flag) {}
    failing_work(const failing_work&) noexcept = default;
    failing_work(failing_work&& other) noexcept(Failure != setup_failure::move) : fail(other.fail) {
        if constexpr (Failure == setup_failure::move) {
            if (fail)
                throw setup_failure::move;
        }
    }

    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return test_std::completion_signatures<test_std::set_value_t()>{};
    }

    template <typename Receiver>
    auto connect(Receiver receiver) && noexcept(Failure != setup_failure::connect) {
        if constexpr (Failure == setup_failure::connect) {
            if (fail)
                throw setup_failure::connect;
        }
        return test_std::connect(test_std::just(), std::move(receiver));
    }
};

/// Copying the lvalue into the data is non-throwing, but moving that data into the sender can throw.
auto test_within_construction_failure() -> void {
    // Arrange
    auto                              scope  = empty_scope();
    auto                              simple = test_std::just();
    bool                              fail   = true;
    failing_work<setup_failure::move> work{fail};

    // Act & assert
    static_assert(noexcept(test_std::within(scope, simple)));
    static_assert(!noexcept(test_std::within(scope, work)));
    try {
        (void)test_std::within(scope, work);
        ASSERT(!"Expected sender construction to throw");
    } catch (setup_failure failure) {
        ASSERT(failure == setup_failure::move);
    }
}

/// Accepts the work setup error exactly once, after the exit sender has run.
struct setup_error_receiver {
    using receiver_concept = test_std::receiver_tag;
    int&                exits;
    std::exception_ptr& error;

    void set_value() && noexcept { ASSERT(!"Expected a setup error"); }
    void set_error(std::exception_ptr e) && noexcept {
        ASSERT(exits == 1);
        ASSERT(!error);
        error = std::move(e);
    }
};

/// An enter sender that fails synchronously before an operation can be started.
struct failing_scope {
    using sender_concept = test_std::sender_tag;

    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return test_std::completion_signatures<test_std::set_value_t(decltype(test_std::just()))>{};
    }

    template <typename Receiver>
    auto connect(Receiver receiver) && -> decltype(test_std::connect(empty_scope(), std::move(receiver))) {
        throw setup_failure::connect;
    }
};

/// Initial connection is non-throwing only if both connecting the scope and storing the work sender are.
auto test_initial_connect_noexcept() -> void {
    // Arrange
    bool               fail          = false;
    auto               simple        = test_std::within(empty_scope(), test_std::just());
    auto               scope_failure = test_std::within(failing_scope{}, test_std::just());
    auto               move_failure  = test_std::within(empty_scope(), failing_work<setup_failure::move>{fail});
    auto               later_failure = test_std::within(empty_scope(), failing_work<setup_failure::connect>{fail});
    int                exits         = 0;
    std::exception_ptr error;

    // Act & assert
    static_assert(noexcept(test_std::connect(std::move(simple), setup_error_receiver{exits, error})));
    static_assert(!noexcept(test_std::connect(std::move(scope_failure), setup_error_receiver{exits, error})));
    static_assert(!noexcept(std::move(move_failure).connect(setup_error_receiver{exits, error})));
    static_assert(noexcept(test_std::connect(std::move(later_failure), setup_error_receiver{exits, error})));
}

/// Before start, both failures propagate to the caller of connect without completing the receiver.
auto test_initial_connect_failure() -> void {
    // Arrange
    bool fail          = false;
    bool entered       = false;
    bool exited        = false;
    auto scope_failure = test_std::within(failing_scope{}, test_std::just());
    auto move_failure  = test_std::within(tracing_scope(entered, exited), failing_work<setup_failure::move>{fail});
    int  exits         = 0;
    std::exception_ptr error;

    // Act
    fail       = true;
    auto check = [&](auto& sender, setup_failure expected) {
        try {
            // Bypass transform_sender so the work sender first moves when within constructs its state.
            (void)std::move(sender).connect(setup_error_receiver{exits, error});
            ASSERT(!"Expected connect to throw");
        } catch (setup_failure failure) {
            ASSERT(failure == expected);
        }
    };
    check(scope_failure, setup_failure::connect);
    check(move_failure, setup_failure::move);

    // Assert
    ASSERT(!entered && !exited && !error);
}

/// Checks that a failure to move or connect the work sender is reported only after asynchronous scope exit.
template <setup_failure Failure>
auto test_work_setup_failure() -> void {
    // Arrange
    test_std::run_loop loop;
    bool               entered{false};
    int                exits{0};
    std::exception_ptr error;

    auto exit  = test_std::schedule(loop.get_scheduler()) | test_std::then([&]() noexcept { ++exits; });
    auto scope = test_std::just() | test_std::then([&entered, exit]() noexcept {
                     entered = true;
                     return exit;
                 });
    auto work  = failing_work<Failure>{entered};

    // Act
    auto sender      = test_std::within(std::move(scope), std::move(work));
    using signatures = test_std::completion_signatures_of_t<decltype(sender), test_std::env<>>;
    auto op          = test_std::connect(std::move(sender), setup_error_receiver{exits, error});
    test_std::start(op);
    const bool pending = entered && exits == 0 && !error;
    loop.finish();
    loop.run();

    // Assert
    static_assert(
        std::same_as<
            signatures,
            test_std::completion_signatures<test_std::set_value_t(), test_std::set_error_t(std::exception_ptr)>>);
    ASSERT(pending);
    ASSERT(exits == 1);
    ASSERT(error);
    try {
        std::rethrow_exception(error);
    } catch (setup_failure failure) {
        ASSERT(failure == Failure);
    }
}
#endif

/// The only receiver environment in which `conditional_exit` guarantees a non-throwing connection.
struct exit_env {};

/// An exit sender with environment-independent completion signatures whose `connect` is non-throwing only in
/// `exit_env`.
struct conditional_exit {
    using sender_concept = test_std::sender_tag;

    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return test_std::completion_signatures<test_std::set_value_t()>{};
    }

    template <typename Receiver>
    auto connect(Receiver receiver) && noexcept(std::same_as<test_std::env_of_t<Receiver>, exit_env>) {
        return test_std::connect(test_std::just(), std::move(receiver));
    }
};

/// An exit sender with the same connection requirements as `conditional_exit` that requires an environment to
/// determine its completion signatures.
struct dependent_exit : conditional_exit {
    template <typename, typename Env>
    static consteval auto get_completion_signatures() {
        return test_std::completion_signatures<test_std::set_value_t()>{};
    }
};

/// The type of a `within` sender whose scope yields `Exit` and whose work completes immediately with no values.
template <typename Exit>
using within_scope = decltype(test_std::within(test_std::just(Exit{}), test_std::just()));

/// True if `Sender` accepts a direct completion signature query for `Env`, without falling back to an environment-free
/// query.
template <typename Sender, typename Env>
concept has_signatures_in = requires { Sender::template get_completion_signatures<Sender, Env>(); };

/// Checks that an enter sender can yield an exit sender that is invalid in the enter environment and that `within`
/// checks the exit sender in the environment where it will run.
auto test_exit_validation() -> void {
    // Arrange
    using env   = test_std::env<>;
    using scope = decltype(test_std::just(conditional_exit{}));

    // Act
    using exit         = test_std::exit_scope_sender_of_t<scope, env>;
    using operation    = within_scope<exit>;
    using dependent    = within_scope<dependent_exit>;
    using with_value   = within_scope<decltype(test_std::just(1))>;
    using with_error   = within_scope<decltype(test_std::just_error(1))>;
    using with_stopped = within_scope<decltype(test_std::just_stopped())>;

    // Assert
    static_assert(!test_std::sender_in<with_value, env>);
    static_assert(!test_std::sender_in<with_error, env>);
    static_assert(!test_std::sender_in<with_stopped, env>);

    static_assert(!test_std::sender_in<dependent>);
    static_assert(test_std::sender_in<dependent, exit_env>);

    static_assert(test_std::enter_scope_sender_in<scope, env>);
    static_assert(!test_std::exit_scope_sender_in<exit, env>);
    static_assert(test_std::exit_scope_sender_in<exit, exit_env>);

    // Query the sender directly because sender_in can fall back to the environment-free overload.
    static_assert(test_std::sender_in<operation>);
    static_assert(!has_signatures_in<operation, env>);
    static_assert(has_signatures_in<operation, exit_env>);
}

/// Checks that `within` runs the exit sender even when the enter operation yields a reference to an object it owns.
auto test_exit_by_reference() -> void {
    // Arrange
    bool exited = false;
    auto exit   = test_std::just() | test_std::then([&]() noexcept { exited = true; });
    // The returned reference points into the enter operation.
    auto scope = test_std::just() | test_std::then([exit]() noexcept -> const auto& { return exit; });
    auto work  = test_std::just();

    // Act
    using result = test_std::exit_scope_sender_of_t<decltype(scope)>;
    test_std::sync_wait(test_std::within(std::move(scope), std::move(work)));

    // Assert
    static_assert(std::same_as<result, const decltype(exit)&>);
    ASSERT(exited);
}

struct immovable_result {
    immovable_result()                   = default;
    immovable_result(immovable_result&&) = delete;
};

template <typename... Sigs>
struct signature_only_work {
    using sender_concept = test_std::sender_tag;
    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return test_std::completion_signatures<Sigs...>{};
    }
};

/// Checks that `within` rejects ambiguous completions and immovable values.
auto test_work_storage_constraints() -> void {
    // Arrange
    using ambiguous_work = signature_only_work<test_std::set_value_t(int), test_std::set_value_t(int&&)>;
    using immovable_work = signature_only_work<test_std::set_value_t(immovable_result)>;

    // Act
    using ambiguous = decltype(test_std::within(empty_scope(), ambiguous_work{}));
    using immovable = decltype(test_std::within(empty_scope(), immovable_work{}));

    // Assert
    static_assert(!test_std::sender_in<ambiguous, test_std::env<>>);
    static_assert(!test_std::sender_in<immovable, test_std::env<>>);
}

/// The object is owned by the caller and outlives asynchronous exit.
auto test_work_by_reference() -> void {
    // Arrange
    immovable_result  result;
    immovable_result* received = nullptr;
    auto              work = test_std::just() | test_std::then([&]() noexcept -> immovable_result& { return result; });

    // Act
    auto sender      = test_std::within(empty_scope(), std::move(work));
    using signatures = test_std::completion_signatures_of_t<decltype(sender), test_std::env<>>;
    test_std::sync_wait(std::move(sender) |
                        test_std::then([&](immovable_result& value) noexcept { received = &value; }));

    // Assert
    static_assert(std::same_as<signatures, test_std::completion_signatures<test_std::set_value_t(immovable_result&)>>);
    ASSERT(received == &result);
}

#ifdef __cpp_exceptions
enum class storage_failure { store_result, move_into_exit_state };

/// The first move stores the result. The second moves the stored completion into the exit state.
template <storage_failure Failure>
struct throwing_result {
    bool stored{false};
    throwing_result() noexcept = default;
    throwing_result(throwing_result&& other) : stored(true) {
        const auto step = other.stored ? storage_failure::move_into_exit_state : storage_failure::store_result;
        if (step == Failure)
            throw step;
    }
};

/// Checks that `within` exits the scope before reporting the exception thrown at the step selected by `Failure`.
template <storage_failure Failure>
auto test_work_storage_failure() -> void {
    // Arrange
    bool entered                 = false;
    bool exited                  = false;
    bool caught_expected_failure = false;
    auto work = test_std::just() | test_std::then([]() noexcept { return throwing_result<Failure>{}; });

    // Act
    auto sender      = test_std::within(tracing_scope(entered, exited), std::move(work));
    using signatures = test_std::completion_signatures_of_t<decltype(sender), test_std::env<>>;
    try {
        test_std::sync_wait(std::move(sender));
    } catch (storage_failure failure) {
        caught_expected_failure = failure == Failure;
    }

    // Assert
    static_assert(std::same_as<signatures,
                               test_std::completion_signatures<test_std::set_value_t(throwing_result<Failure>),
                                                               test_std::set_error_t(std::exception_ptr)>>);
    ASSERT(entered && exited);
    ASSERT(caught_expected_failure);
}
#endif
} // namespace

TEST(exec_within) {
    test_work_storage_constraints();
    test_work_by_reference();
    test_exit_validation();
    test_exit_by_reference();
    static_assert(std::same_as<const test_std::within_t, decltype(test_std::within)>);

    test_trivial_invocation();
    test_nothrow_work_setup_signatures();
    test_scope_use();
    test_work_completes_with_value();
    test_work_with_multiple_values_alternatives();
    test_work_completes_with_error();
    test_work_completes_with_stopped();
#ifdef __cpp_exceptions
    test_work_storage_failure<storage_failure::store_result>();
    test_work_storage_failure<storage_failure::move_into_exit_state>();
    test_within_construction_failure();
    test_initial_connect_noexcept();
    test_initial_connect_failure();
    test_scope_enter_completes_with_error();
    test_work_setup_failure<setup_failure::move>();
    test_work_setup_failure<setup_failure::connect>();
#endif
    test_scope_enter_completes_with_stopped();
}
