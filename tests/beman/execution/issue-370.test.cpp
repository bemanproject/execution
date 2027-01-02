// tests/beman/execution/issue-370.test.cpp                           -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <coroutine>
#include <memory>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
#else
#include <beman/execution.hpp>
#endif

// NOLINTBEGIN(misc-use-internal-linkage)
// namespace {
struct noop {
    explicit noop(const auto&...) noexcept {}
    auto operator()() const noexcept -> void {}
};

struct test_stop_source {
    struct token {
        template <typename>
        using callback_type = noop;
        static constexpr auto stop_possible() noexcept -> bool { return false; }
        static constexpr auto stop_requested() noexcept -> bool { return false; }
        friend auto           operator==(const token&, const token&) noexcept -> bool = default;
        std::shared_ptr<int>  value;
    };

    test_stop_source() : value(std::make_shared<int>(67)) {}

    test_stop_source(const test_stop_source&) = delete;

    ~test_stop_source() { *value = -1; }

    auto get_token() const noexcept -> token { return token{value}; }

    static constexpr auto stop_possible() noexcept -> bool { return false; }

    static constexpr auto stop_requested() noexcept -> bool { return false; }

    static constexpr auto request_stop() -> bool { return false; }

    std::shared_ptr<int> value;
};

static_assert(test_std::unstoppable_token<test_stop_source::token>);

template <typename Fn>
class scope_guard {
  public:
    explicit scope_guard(Fn fn) noexcept : fn_(std::move(fn)) {}

    scope_guard(const scope_guard&) = delete;

    auto operator=(const scope_guard&) -> scope_guard& = delete;

    ~scope_guard() { fn_(); }

  private:
    Fn fn_;
};

struct test_env {
    using stop_source_type = test_stop_source;
};

auto test_dangling_stop_token() -> test_std::task<void, test_env> {
    auto        stop_token = co_await test_std::read_env(test_std::get_stop_token);
    scope_guard guard{[stop_token]() noexcept { ASSERT(*stop_token.value == 67); }};
    co_await test_std::just_stopped(); // ensure that `guard` is in the coroutine-state.
}

struct no_affinity {
    using start_scheduler_type = test_std::inline_scheduler;
};

auto nested() -> test_std::task<void, no_affinity> { co_await test_dangling_stop_token(); }
//} // namespace
// NOLINTEND(misc-use-internal-linkage)

TEST(issue_370) {
    BEMAN_EXECUTION_TRY {
        auto result = test_std::sync_wait(test_dangling_stop_token());
        ASSERT(!result.has_value());
        result = test_std::sync_wait(nested());
        ASSERT(!result.has_value());
    }
    BEMAN_EXECUTION_CATCH(...) { ASSERT_UNREACHABLE(); }
}
