// src/beman/execution/tests/exec-parallel-scheduler.test.cpp       -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <test/attribute_sender.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <atomic>
#include <concepts>
#include <condition_variable>
#include <cstddef>
#include <exception>
#include <limits>
#include <memory>
#include <mutex>
#include <numeric>
#include <optional>
#include <queue>
#include <span>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
import beman.execution.detail.query_parallel_scheduler_backend;
import beman.execution.detail.schedule_result_t;
import beman.execution.detail.thread_pool_backend;
#else
#include <beman/execution.hpp>
#include <beman/execution/detail/query_parallel_scheduler_backend.hpp>
#include <beman/execution/detail/thread_pool_backend.hpp>
#endif

namespace {
namespace replaceability = test_std::parallel_scheduler_replacement;

struct proxy : replaceability::receiver_proxy {
    auto set_value() noexcept -> void override {}
    auto set_error(::std::exception_ptr) noexcept -> void override {}
    auto set_stopped() noexcept -> void override {}
};

struct bulk_proxy : replaceability::bulk_item_receiver_proxy {
    auto set_value() noexcept -> void override {}
    auto set_error(::std::exception_ptr) noexcept -> void override {}
    auto set_stopped() noexcept -> void override {}
    auto execute(::std::size_t, ::std::size_t) noexcept -> void override {}
};

struct inline_pool_backend : test_std::detail::thread_pool_backend_base {
    static auto run_single(replaceability::bulk_item_receiver_proxy& proxy, std::size_t shape, bool one_by_one)
        -> void {
        alignas(single_bulk_task) std::byte storage[sizeof(single_bulk_task)];
        std::construct_at(reinterpret_cast<single_bulk_task*>(storage), proxy, shape, one_by_one)->exec(0);
    }

  private:
    auto submit(task_base* task, std::size_t count) noexcept -> void override {
        for (std::size_t i = 0; i < count; ++i) {
            auto* next = task->next;
            task->exec();
            task = next;
        }
    }
};

auto test_thread_pool_bulk_boundaries() -> void {
    struct tracking_proxy : replaceability::bulk_item_receiver_proxy {
        std::size_t end         = 0;
        bool        completed   = false;
        bool        unit_ranges = false;

        auto execute(std::size_t begin, std::size_t next) noexcept -> void override {
            ASSERT(begin == end);
            ASSERT(next > begin);
            ASSERT(!unit_ranges || next - begin == 1);
            end = next;
        }
        auto set_value() noexcept -> void override { completed = true; }
        auto set_error(std::exception_ptr) noexcept -> void override { ASSERT_UNREACHABLE(); }
        auto set_stopped() noexcept -> void override { ASSERT_UNREACHABLE(); }
    };

    tracking_proxy single;
    single.unit_ranges = true;
    inline_pool_backend::run_single(single, 4, true);
    ASSERT(single.completed && single.end == 4);

    tracking_proxy                      large;
    inline_pool_backend                 pool;
    alignas(std::max_align_t) std::byte storage[256];
    pool.schedule_bulk_chunked((std::numeric_limits<std::size_t>::max)(), large, storage);
    ASSERT(large.completed && large.end == (std::numeric_limits<std::size_t>::max)());
}

struct backend : replaceability::parallel_scheduler_backend {
    auto schedule(replaceability::receiver_proxy&, ::std::span<::std::byte>) noexcept -> void override {}
    auto schedule_bulk_chunked(::std::size_t,
                               replaceability::bulk_item_receiver_proxy&,
                               ::std::span<::std::byte>) noexcept -> void override {}
    auto schedule_bulk_unchunked(::std::size_t,
                                 replaceability::bulk_item_receiver_proxy&,
                                 ::std::span<::std::byte>) noexcept -> void override {}
};

auto test_parallel_scheduler_synopsis() -> void {
    static_assert(!::std::default_initializable<test_std::parallel_scheduler>);
    static_assert(::std::copy_constructible<test_std::parallel_scheduler>);
    static_assert(::std::move_constructible<test_std::parallel_scheduler>);
    static_assert(test_std::scheduler<test_std::parallel_scheduler>);

    static_assert(::std::same_as<decltype(test_std::get_parallel_scheduler()), test_std::parallel_scheduler>);
    static_assert(::std::same_as<test_std::schedule_result_t<test_std::parallel_scheduler>,
                                 test_std::parallel_scheduler::sender>);
    static_assert(test_std::sender<test_std::parallel_scheduler::sender>);
    static_assert(::std::same_as<decltype(test_std::get_completion_signatures<test_std::parallel_scheduler::sender>()),
                                 test_std::completion_signatures<test_std::set_value_t(),
                                                                 test_std::set_error_t(::std::exception_ptr),
                                                                 test_std::set_stopped_t()>>);

    static_assert(
        noexcept(test_std::get_forward_progress_guarantee(::std::declval<const test_std::parallel_scheduler&>())));
    static_assert(::std::same_as<decltype(test_std::get_forward_progress_guarantee(
                                     ::std::declval<const test_std::parallel_scheduler&>())),
                                 test_std::forward_progress_guarantee>);
}

auto test_replaceability_synopsis() -> void {
    static_assert(::std::is_abstract_v<replaceability::receiver_proxy>);
    static_assert(::std::is_abstract_v<replaceability::bulk_item_receiver_proxy>);
    static_assert(::std::is_abstract_v<replaceability::parallel_scheduler_backend>);
    static_assert(::std::derived_from<bulk_proxy, replaceability::receiver_proxy>);
    static_assert(::std::derived_from<backend, replaceability::parallel_scheduler_backend>);
    static_assert(::std::same_as<decltype(::std::declval<proxy&>().template try_query<int>(0)), ::std::optional<int>>);
    static_assert(::std::same_as<decltype(replaceability::query_parallel_scheduler_backend()),
                                 ::std::shared_ptr<replaceability::parallel_scheduler_backend>>);
}

auto test_parallel_scheduler_schedule() -> void {
    auto sch = test_std::get_parallel_scheduler();
    {
        int i = 0;
        test_std::sync_wait(test_std::schedule(sch) | test_std::then([&i]() noexcept { i = 114514; }));
        ASSERT(i == 114514);
    }
    {
        static constexpr auto square = [](int i) noexcept { return i * i; };
        auto                  work = test_std::when_all(test_std::on(sch, test_std::just(0) | test_std::then(square)),
                                                        test_std::on(sch, test_std::just(1) | test_std::then(square)),
                                                        test_std::on(sch, test_std::just(2) | test_std::then(square)));

        if (auto result = test_std::sync_wait(std::move(work))) {
            auto [i, j, k] = result.value();
            ASSERT(i == 0 && j == 1 && k == 4);
        }
    }
    {
        bool invoked = false;
        test_std::sync_wait(test_std::schedule(sch) |
                            test_std::bulk(test_std::par, 0uz, [&invoked](std::size_t) noexcept { invoked = true; }));
        ASSERT(not invoked);
        test_std::sync_wait(
            test_std::schedule(sch) |
            test_std::bulk(test_std::unseq, 0uz, [&invoked](std::size_t) noexcept { invoked = true; }));
        ASSERT(not invoked);
        test_std::sync_wait(test_std::schedule(sch) |
                            test_std::bulk_chunked(test_std::par, 0uz, [&invoked](std::size_t, std::size_t) noexcept {
                                invoked = true;
                            }));
        ASSERT(not invoked);
        test_std::sync_wait(
            test_std::schedule(sch) |
            test_std::bulk_unchunked(test_std::par, 0uz, [&invoked](std::size_t) noexcept { invoked = true; }));
        ASSERT(not invoked);
    }
    {
        for (auto size : {1uz, 4uz, 8uz, 16uz, 32uz}) {
            std::vector<int> vec(size);
            std::iota(vec.begin(), vec.end(), 0); // NOLINT(boost-use-ranges)

            test_std::sync_wait(
                test_std::schedule(sch) |
                test_std::bulk(test_std::par, vec.size(), [&vec](std::size_t i) noexcept { vec[i] = 2 * vec[i]; }));
            for (std::size_t i = 0; i < vec.size(); ++i) {
                ASSERT(vec[i] == 2 * static_cast<int>(i));
            }

            test_std::sync_wait(
                test_std::schedule(sch) |
                test_std::bulk(test_std::seq, vec.size(), [&vec](std::size_t i) noexcept { ++vec[i]; }));
            for (std::size_t i = 0; i < vec.size(); ++i) {
                ASSERT(vec[i] == 2 * static_cast<int>(i) + 1);
            }
        }

        for (auto size : {1uz, 4uz, 8uz, 16uz, 32uz}) {
            std::vector<int> vec(size);
            std::iota(vec.begin(), vec.end(), 0); // NOLINT(boost-use-ranges)

            test_std::sync_wait(test_std::schedule(sch) |
                                test_std::bulk_unchunked(test_std::par, vec.size(), [&vec](std::size_t i) noexcept {
                                    vec[i] = 2 * vec[i];
                                }));
            for (std::size_t i = 0; i < vec.size(); ++i) {
                ASSERT(vec[i] == 2 * static_cast<int>(i));
            }

            test_std::sync_wait(
                test_std::schedule(sch) |
                test_std::bulk_unchunked(test_std::seq, vec.size(), [&vec](std::size_t i) noexcept { ++vec[i]; }));
            for (std::size_t i = 0; i < vec.size(); ++i) {
                ASSERT(vec[i] == 2 * static_cast<int>(i) + 1);
            }
        }
    }
    {
        auto sndr = test_std::schedule(sch) | test_std::then([] { return std::make_unique<int>(114); }) |
                    test_std::bulk(test_std::par, 1, [](int i, std::unique_ptr<int>& ptr) noexcept {
                        ASSERT(ptr && *ptr == 114);
                        ASSERT(i == 0);
                    });
        if (auto result = test_std::sync_wait(std::move(sndr))) {
            auto [ptr] = std::move(*result);
            ASSERT(ptr && *ptr == 114);
        }
    }
    {
        if (auto result = test_std::sync_wait(
                test_std::schedule(sch) | test_std::then([] { return std::vector{1, 2, 3, 4}; }) |
                test_std::bulk(
                    test_std::par, 4uz, [](std::size_t i, std::vector<int>& vec) noexcept { vec[i] *= 2; }))) {
            auto [vec] = std::move(*result);
            ASSERT((vec == std::vector{2, 4, 6, 8}));
        }
    }
    {
        auto sndr      = test_std::schedule(sch) | test_std::continues_on(test_std::inline_scheduler{});
        auto attrs     = test_std::get_env(sndr);
        auto compl_sch = test_std::get_completion_scheduler<test_std::set_value_t>(attrs, test_std::env{});
        ASSERT(compl_sch == sch);
        using psched_domain = decltype(test_std::get_completion_domain<>(sch));
        using compl_domain  = decltype(test_std::get_completion_domain<>(attrs, test_std::env{}));
        static_assert(std::same_as<psched_domain, compl_domain>);
    }
    {
        auto sndr      = test_std::starts_on(test_std::inline_scheduler{}, test_std::schedule(sch));
        auto attrs     = test_std::get_env(sndr);
        auto compl_sch = test_std::get_completion_scheduler<test_std::set_value_t>(attrs, test_std::env{});
        ASSERT(compl_sch == sch);
        using psched_domain = decltype(test_std::get_completion_domain<>(sch));
        using compl_domain  = decltype(test_std::get_completion_domain<>(attrs, test_std::env{}));
        static_assert(std::same_as<psched_domain, compl_domain>);
    }
    {
        struct task_env {
            using start_scheduler_type = test_std::inline_scheduler;
        };
        static auto child  = []() -> test_std::task<int> { co_return 42; };
        static auto parent = []() -> test_std::task<int, task_env> { co_return co_await child(); };
        if (auto result = test_std::sync_wait(test_std::starts_on(sch, parent()))) {
            auto [i] = *result;
            ASSERT(i == 42);
        }
    }
}

#ifdef __cpp_exceptions
auto test_parallel_scheduler_exception_propagation() -> void {
    auto sch = test_std::get_parallel_scheduler();
    try {
        test_std::sync_wait(test_std::schedule(sch) |
                            test_std::then([] { BEMAN_EXECUTION_THROW(test::exception{114}); }));
    } catch (const test::exception<int>& e) {
        ASSERT(e == 114);
    }
    try {
        test_std::sync_wait(test_std::schedule(sch) | test_std::bulk(test_std::par, 4, [](int i) {
                                if (i == 2) {
                                    BEMAN_EXECUTION_THROW(test::exception{514});
                                }
                            }));
    } catch (const test::exception<int>& e) {
        ASSERT(e == 514);
    }
    try {
        test_std::sync_wait(test_std::schedule(sch) | test_std::bulk(test_std::seq, 3, [](int i) {
                                if (i == 1) {
                                    BEMAN_EXECUTION_THROW(test::exception{114514});
                                }
                            }));
    } catch (const test::exception<int>& e) {
        ASSERT(e == 114514);
    }
}
#endif // __cpp_exceptions

using test::attribute_sender;
using test::completion_domain_t;
using test::error_domain;
using test::has_completion_scheduler;
using test::stopped_domain;
using test::value_domain;

// The bulk of the parallel scheduler hands a value completion of its child to the backend,
// which may complete with an error or with stopped instead.
auto test_parallel_bulk_completion_attributes() -> void {
    test_std::run_loop value_loop, error_loop, stopped_loop;
    const auto         value_scheduler = value_loop.get_scheduler();
    const auto         env             = test_std::env<>{};
    const auto child  = attribute_sender<>{value_scheduler, error_loop.get_scheduler(), stopped_loop.get_scheduler()};
    const auto domain = test_std::get_completion_domain<test_std::set_value_t>(test_std::get_parallel_scheduler());

    const auto check = [&](const auto& sndr) {
        using sender_t = std::remove_cvref_t<decltype(sndr)>;
        ASSERT(test_std::get_completion_scheduler<test_std::set_value_t>(test_std::get_env(sndr), env) ==
               value_scheduler);
        static_assert(std::same_as<completion_domain_t<test_std::set_value_t, sender_t>, value_domain>);

        static_assert(!has_completion_scheduler<test_std::set_error_t, sender_t, test_std::env<>>);
        static_assert(std::same_as<completion_domain_t<test_std::set_error_t, sender_t>,
                                   test_std::indeterminate_domain<value_domain, error_domain>>);
        static_assert(!has_completion_scheduler<test_std::set_stopped_t, sender_t, test_std::env<>>);
        static_assert(std::same_as<completion_domain_t<test_std::set_stopped_t, sender_t>,
                                   test_std::indeterminate_domain<value_domain, stopped_domain>>);
    };

    check(domain.transform_sender(
        test_std::set_value, child | test_std::bulk_chunked(test_std::par, 4, [](int, int, int&) noexcept {}), env));
    check(domain.transform_sender(
        test_std::set_value, child | test_std::bulk_unchunked(test_std::par, 4, [](int, int&) noexcept {}), env));
}

} // namespace

#if !BEMAN_EXECUTION_WITH_DEFAULT_PARALLEL_SCHEDULER_BACKEND
namespace beman::execution::parallel_scheduler_replacement {
auto query_parallel_scheduler_backend() -> std::shared_ptr<parallel_scheduler_backend> {
    static auto backend = std::make_shared<::test_detail::thread_pool_backend>();
    return backend;
}
} // namespace beman::execution::parallel_scheduler_replacement
#endif // BEMAN_EXECUTION_WITH_DEFAULT_PARALLEL_SCHEDULER_BACKEND

TEST(exec_parallel_scheduler) {
    BEMAN_EXECUTION_TRY {
        test_thread_pool_bulk_boundaries();
        test_parallel_scheduler_synopsis();
        test_replaceability_synopsis();
        test_parallel_scheduler_schedule();
        test_parallel_bulk_completion_attributes();
#ifdef __cpp_exceptions
        test_parallel_scheduler_exception_propagation();
#endif
    }
    BEMAN_EXECUTION_CATCH(...) { ASSERT_UNREACHABLE(); }
}
