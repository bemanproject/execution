// src/beman/execution/tests/exec-stopped-as-error.test.cpp             -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <test/sender_env.hpp>
#include <test/optional_sender.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <optional>
#include <system_error>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
import beman.execution.detail;
#else
#include <beman/execution/detail/just.hpp>
#include <beman/execution/detail/receiver.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/stopped_as_error.hpp>
#include <beman/execution/detail/sync_wait.hpp>
#endif

// ----------------------------------------------------------------------------
namespace {

auto test_stopped_as_error_signatures() -> void {
    test_std::sender auto sndr1 = test_std::just(42) | test_std::stopped_as_error(-1);
    using sigs_of_sndr1         = test_std::completion_signatures_of_t<decltype(sndr1), test_detail::sync_wait_env>;
    static_assert(std::same_as<sigs_of_sndr1, test_std::completion_signatures<test_std::set_value_t(int)>>);
    auto [i] = test_std::sync_wait(sndr1).value_or(std::tuple<int>{0});
    ASSERT(i == 42);

    test_std::sender auto sndr2 = test_std::stopped_as_error(test::optional_sender<int>{}, 114514);
    using sigs_of_sndr2         = test_std::completion_signatures_of_t<decltype(sndr2), test_detail::sync_wait_env>;
    static_assert(
        std::same_as<sigs_of_sndr2,
                     test_std::completion_signatures<test_std::set_error_t(int), test_std::set_value_t(int)>>);
#ifdef __cpp_exceptions
    try {
        test_std::sync_wait(sndr2);
    } catch (int e) {
        ASSERT(e == 114514);
    }
#endif
}

#ifdef __cpp_exceptions
auto test_stopped_as_std_error_code() -> void {
    try {
        auto snd = test_std::stopped_as_error(test::optional_sender<int>{},
                                              std::make_error_code(std::errc::operation_canceled));
        test_std::sync_wait(snd);
    } catch (const std::system_error& e) {
        ASSERT(e.code() == std::errc::operation_canceled);
    }
}
#endif // __cpp_exceptions

auto test_stopped_as_error_attributes() {
    test::sender_env s{42};
    test::test_sender_env<true>(42, test::test_forwardable_attr{}, s);
    test::test_sender_env<true>(84, test::test_non_forwardable_attr{}, s);
    //-dk:TODO test::test_sender_env<true>(42, test::test_forwardable_attr{}, test_std::stopped_as_error(s));
    test::test_sender_env<false>(84, test::test_non_forwardable_attr{}, test_std::stopped_as_error(s));
}
} // namespace
// ----------------------------------------------------------------------------

TEST(exec_stopped_as_error) {
    BEMAN_EXECUTION_TRY {
        test_stopped_as_error_signatures();
#ifdef __cpp_exceptions
        test_stopped_as_std_error_code();
#endif
        test_stopped_as_error_attributes();
    }
    BEMAN_EXECUTION_CATCH(...) { assert(nullptr == "unexpected exception"); }
}
