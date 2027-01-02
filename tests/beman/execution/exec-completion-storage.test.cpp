// src/beman/execution/tests/exec-within.test.cpp                     -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <test/completion_test.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <stdexcept>
#include <system_error>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
import beman.execution.detail.completion_storage;
#else
#include <beman/execution/detail/completion_storage.hpp>
#endif

// ----------------------------------------------------------------------------

namespace {
/// Receiver that invokes a function when any of the receiver's completion signals are called.
template <typename Func>
struct func_receiver {
    using receiver_concept = test_std::receiver_tag;

    explicit func_receiver(Func f) noexcept : func(std::move(f)) {}
    func_receiver(const func_receiver&) = delete;
    func_receiver(func_receiver&&)      = default;
    template <typename... Args>
    // NOLINTBEGIN(bugprone-exception-escape)
    void set_value(Args&&... args) noexcept {
        std::move(func)(test_std::set_value_t{}, ::std::forward<Args>(args)...);
    }
    // NOLINTEND(bugprone-exception-escape)

    template <typename E>
    void set_error(E&& e) noexcept {
        std::move(func)(test_std::set_error_t{}, ::std::forward<E>(e));
    }

    void set_stopped() noexcept { std::move(func)(test_std::set_stopped_t{}); }

    Func func;
};

/// Checks that we can store a trivial `set_value` completion, with no values.
auto test_store_trivial_set_value() -> void {
    // Arrange
    using sigs_t    = test_std::completion_signatures<test_std::set_value_t()>;
    using storage_t = test_detail::completion_storage<sigs_t>;
    storage_t sut;
    bool      executed{false};
    auto      recv = func_receiver{[&](auto tag, auto&&... args) noexcept {
        ASSERT((std::same_as<decltype(tag), test_std::set_value_t>));
        ASSERT(sizeof...(args) == 0);
        executed = true;
    }};

    // Act
    sut.store(test_std::set_value_t{});
    std::move(sut).complete(std::move(recv));

    // Assert
    ASSERT(executed);
}

/// Checks that we can store a trivial `set_error` completion, with a simple integer error code.
auto test_store_trivial_set_error() -> void {
    // Arrange
    using sigs_t    = test_std::completion_signatures<test_std::set_error_t(int)>;
    using storage_t = test_detail::completion_storage<sigs_t>;
    storage_t sut;
    bool      executed{false};
    auto      recv = func_receiver{[&](auto tag, int ec) noexcept {
        ASSERT((std::same_as<decltype(tag), test_std::set_error_t>));
        ASSERT(ec == -1);
        executed = true;
    }};

    // Act
    sut.store(test_std::set_error_t{}, -1);
    std::move(sut).complete(std::move(recv));

    // Assert
    ASSERT(executed);
}

/// Checks that we can store a trivial `set_stopped` completion.
auto test_store_trivial_set_stopped() -> void {
    // Arrange
    using sigs_t    = test_std::completion_signatures<test_std::set_stopped_t()>;
    using storage_t = test_detail::completion_storage<sigs_t>;
    storage_t sut;
    bool      executed{false};
    auto      recv = func_receiver{[&](auto tag) noexcept {
        ASSERT((std::same_as<decltype(tag), test_std::set_stopped_t>));
        executed = true;
    }};

    // Act
    sut.store(test_std::set_stopped_t{});
    std::move(sut).complete(std::move(recv));

    // Assert
    ASSERT(executed);
}

/// Checks that we can store data for a complex completion signature.
auto test_store_with_complex_signatures() -> void {
    // Arrange
    using sigs_t    = test_std::completion_signatures<test_std::set_value_t(),
                                                      test_std::set_value_t(int, int, int),
                                                      test_std::set_value_t(double, double, double),
                                                      test_std::set_value_t(float, float, float),
                                                      test_std::set_value_t(short, short, short),
                                                      test_std::set_value_t(char*, char*, char*),
                                                      test_std::set_error_t(int),
                                                      test_std::set_error_t(std::error_code),
                                                      test_std::set_error_t(std::exception_ptr),
                                                      test_std::set_stopped_t()>;
    using storage_t = test_detail::completion_storage<sigs_t>;
    storage_t sut;
    bool      executed{false};
    // NOLINTBEGIN(performance-unnecessary-value-param)
    auto      recv = func_receiver{[&](auto tag, auto... args) noexcept {
        ASSERT((std::same_as<decltype(tag), test_std::set_value_t>));
        if constexpr (std::is_same_v<std::tuple<decltype(args)...>, std::tuple<double, double, double>>) {
            auto [x, y, z] = std::forward_as_tuple(args...);
            ASSERT(x == 3.14);
            ASSERT(y == 2.71);
            ASSERT(z == 1.61);
        } else {
            ASSERT_UNREACHABLE("unexpected result type");
        }
        executed = true;
    }};
    // NOLINTEND(performance-unnecessary-value-param)

    // Act
    sut.store(test_std::set_value_t{}, 3.14, 2.71, 1.61);
    std::move(sut).complete(std::move(recv));

    // Assert
    ASSERT(executed);
    auto max_size = std::max(sizeof(double), sizeof(char*));
    max_size      = std::max(max_size, sizeof(std::error_code));
    max_size      = std::max(max_size, sizeof(std::exception_ptr));
    ASSERT(sizeof(sut) <= 3 * max_size + 4 * sizeof(void*)); // should be able to store the largest completion
                                                             // signature, plus some overhead for the variant.
}

/// Type that throws on move after a certain number of moves.
struct throw_on_move {
    int x;
    int iteration{1};

    // NOLINTBEGIN(bugprone-easily-swappable-parameters)
    explicit throw_on_move(int xx, int i = 1) : x(xx), iteration(i) {}
    // NOLINTEND(bugprone-easily-swappable-parameters)
    // NOLINTBEGIN(bugprone-exception-escape,performance-noexcept-move-constructor)
    throw_on_move(throw_on_move&& other) : x(other.x), iteration(other.iteration) {
        if (--iteration <= 0) {
            BEMAN_EXECUTION_THROW(std::runtime_error("throw_on_move"));
        }
    }
    // NOLINTEND(bugprone-exception-escape,performance-noexcept-move-constructor)
    throw_on_move(const throw_on_move&) = delete;
};

#ifdef __cpp_exceptions
/// Checks that when we throw when storing the completion, we store a `set_error` completion with the current
/// exception.
auto test_throw_on_move_when_storing() -> void {
    // Arrange
    using sigs_t    = test_std::completion_signatures<test_std::set_value_t(throw_on_move),
                                                      test_std::set_error_t(std::exception_ptr)>;
    using storage_t = test_detail::completion_storage<sigs_t>;
    storage_t sut;
    bool      executed{false};
    // NOLINTBEGIN(performance-unnecessary-value-param)
    auto      recv = func_receiver{[&](auto tag, auto data) noexcept {
        ASSERT((std::same_as<decltype(tag), test_std::set_error_t>));
        if constexpr (std::is_same_v<std::remove_cvref_t<decltype(data)>, std::exception_ptr>) {
            try {
                std::rethrow_exception(data);
                ASSERT_UNREACHABLE("expected exception to be thrown");
            } catch (const std::runtime_error& e) {
                ASSERT(std::string(e.what()) == "throw_on_move");
            }
        } else {
            ASSERT_UNREACHABLE("unexpected result type");
        }
        executed = true;
    }};
    // NOLINTEND(performance-unnecessary-value-param)

    // Act
    sut.store(test_std::set_value_t{}, throw_on_move{42});
    std::move(sut).complete(std::move(recv));

    // Assert
    ASSERT(executed);
}

/// Checks that when we throw when completing, we send a `set_error` completion with the current exception.
auto test_throw_on_move_when_completing() -> void {
    // Arrange
    using sigs_t    = test_std::completion_signatures<test_std::set_value_t(throw_on_move),
                                                      test_std::set_error_t(std::exception_ptr)>;
    using storage_t = test_detail::completion_storage<sigs_t>;
    storage_t sut;
    bool      executed{false};
    // NOLINTBEGIN(performance-unnecessary-value-param)
    auto      recv = func_receiver{[&](auto tag, auto data) noexcept {
        ASSERT((std::same_as<decltype(tag), test_std::set_error_t>));
        if constexpr (std::is_same_v<std::remove_cvref_t<decltype(data)>, std::exception_ptr>) {
            try {
                std::rethrow_exception(data);
                ASSERT_UNREACHABLE("expected exception to be thrown");
            } catch (const std::runtime_error& e) {
                ASSERT(std::string(e.what()) == "throw_on_move");
            }
        } else {
            ASSERT_UNREACHABLE("unexpected result type");
        }
        executed = true;
    }};
    // NOLINTEND(performance-unnecessary-value-param)

    // Act
    sut.store(test_std::set_value_t{}, throw_on_move{42, 2}); // will throw on the second move
    std::move(sut).complete(std::move(recv));

    // Assert
    ASSERT(executed);
}
#endif // __cpp_exceptions

/// Checks that storage moves without throwing and advertises a storage failure exactly once.
auto test_throw_on_move_signatures() -> void {
    using error     = test_std::set_error_t(throw_on_move);
    using exception = test_std::set_error_t(std::exception_ptr);
    using expected  = test_std::completion_signatures<error, exception>;
    using storage   = test_detail::completion_storage<test_std::completion_signatures<error>>;
    static_assert(std::same_as<storage::completion_signatures, expected>);
    static_assert(std::same_as<test_detail::completion_storage<expected>::completion_signatures, expected>);
    static_assert(std::is_nothrow_move_constructible_v<storage>);
}
} // namespace

TEST(exec_completion_storage) {
    test_store_trivial_set_value();
    test_store_trivial_set_error();
    test_store_trivial_set_stopped();
    test_store_with_complex_signatures();
    test_throw_on_move_signatures();
#ifdef __cpp_exceptions
    test_throw_on_move_when_storing();
    test_throw_on_move_when_completing();
#endif
}
