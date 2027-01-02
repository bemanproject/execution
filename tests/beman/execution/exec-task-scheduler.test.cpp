// tests/beman/execution/exec-task-scheduler.test.cpp               -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <algorithm>
#include <concepts>
#include <cstddef>
#include <memory>
#include <memory_resource>
#include <new>
#include <numeric>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
#else
#include <beman/execution/detail/bulk.hpp>
#include <beman/execution/detail/connect.hpp>
#include <beman/execution/detail/get_completion_domain.hpp>
#include <beman/execution/detail/get_forward_progress_guarantee.hpp>
#include <beman/execution/detail/inline_scheduler.hpp>
#include <beman/execution/detail/schedule.hpp>
#include <beman/execution/detail/scheduler.hpp>
#include <beman/execution/detail/start.hpp>
#include <beman/execution/detail/sync_wait.hpp>
#include <beman/execution/detail/task_scheduler.hpp>
#include <beman/execution/detail/then.hpp>
#endif

// ----------------------------------------------------------------------------

namespace {

struct async_scheduler {
    using scheduler_concept = test_std::scheduler_tag;

    auto query(::beman::execution::get_forward_progress_guarantee_t) const noexcept
        -> ::beman::execution::forward_progress_guarantee {
        return ::beman::execution::forward_progress_guarantee::weakly_parallel;
    }
    int id{};

    template <typename Rcvr>
    struct operation {
        using operation_state_concept = test_std::operation_state_tag;
        Rcvr rcvr;

        auto start() & noexcept -> void {
            ::std::thread([receiver = ::std::move(rcvr)]() mutable noexcept {
                test_std::set_value(::std::move(receiver));
            }).detach();
        }
    };

    struct sender {
        using sender_concept        = test_std::sender_tag;
        using completion_signatures = test_std::completion_signatures<test_std::set_value_t()>;

        template <typename...>
        static consteval auto get_completion_signatures() noexcept -> completion_signatures {
            return {};
        }
        static auto get_env() noexcept -> test_std::env<> { return {}; }

        template <typename Rcvr>
        auto connect(Rcvr rcvr) const -> operation<Rcvr> {
            return {::std::move(rcvr)};
        }
    };

    static auto schedule() noexcept -> sender { return {}; }
    auto        operator==(const async_scheduler&) const noexcept -> bool = default;
};

struct stopped_receiver_env {
    test_std::inplace_stop_token token;

    auto query(const test_std::get_stop_token_t&) const noexcept -> test_std::inplace_stop_token { return token; }
};

struct stopped_receiver {
    using receiver_concept = test_std::receiver_tag;

    test_std::inplace_stop_token token;
    bool*                        stopped;

    auto set_value() && noexcept -> void { ASSERT_UNREACHABLE("scheduler completed with an unexpected value"); }
    auto set_error(auto&&) && noexcept -> void { ASSERT_UNREACHABLE("scheduler completed with an unexpected error"); }
    auto set_stopped() && noexcept -> void { *stopped = true; }
    auto get_env() const noexcept -> stopped_receiver_env { return {token}; }
};

template <typename Sender>
concept connectable_as_lvalue =
    requires(Sender sender, stopped_receiver receiver) { sender.connect(std::move(receiver)); };

auto test_task_scheduler_interface() -> void {
    using schedule_sender = decltype(test_std::schedule(std::declval<test_std::task_scheduler>()));

    static_assert(!::std::default_initializable<test_std::task_scheduler>);
    static_assert(::std::copy_constructible<test_std::task_scheduler>);
    static_assert(test_std::scheduler<test_std::task_scheduler>);
    static_assert(::std::uses_allocator_v<test_std::task_scheduler, ::std::allocator<int>>);
    static_assert(
        requires(schedule_sender sender, stopped_receiver receiver) { std::move(sender).connect(receiver); });
    static_assert(!connectable_as_lvalue<schedule_sender>);

    const test_std::inline_scheduler base{};
    const test_std::task_scheduler   scheduler{base};
    const test_std::task_scheduler   same{base};

    ASSERT(scheduler == base);
    ASSERT(base == scheduler);
    ASSERT(scheduler == same);
    ASSERT(scheduler != test_std::task_scheduler{async_scheduler{1}});
    ASSERT(test_std::get_forward_progress_guarantee(scheduler) ==
           test_std::forward_progress_guarantee::weakly_parallel);
    static_assert(
        ::std::same_as<decltype(test_std::get_completion_domain<test_std::set_value_t>(scheduler)),
                       test_std::get_completion_domain_t<test_std::set_value_t>::domain_of<test_std::task_scheduler>>);

    auto sender = test_std::schedule(scheduler);
    ASSERT(test_std::get_completion_scheduler<test_std::set_value_t>(test_std::get_env(sender)) == scheduler);
}

auto test_task_scheduler_schedule_and_bulk() -> void {
    const test_std::task_scheduler scheduler{test_std::inline_scheduler{}};
    int                            value{};
    test_std::sync_wait(test_std::schedule(scheduler) | test_std::then([&] { value = 42; }));
    ASSERT(value == 42);

    std::vector<int> values(8uz);
    std::iota(values.begin(), values.end(), 0); // NOLINT(boost-use-ranges)
    test_std::sync_wait(test_std::schedule(scheduler) |
                        test_std::bulk(test_std::par, values.size(), [&values](std::size_t i) { values[i] *= 2; }));
    for (std::size_t i = 0; i != values.size(); ++i) {
        ASSERT(values[i] == static_cast<int>(2uz * i));
    }

    test_std::sync_wait(
        test_std::schedule(scheduler) |
        test_std::bulk_unchunked(test_std::par, values.size(), [&values](std::size_t i) { ++values[i]; }));
    for (std::size_t i = 0; i != values.size(); ++i) {
        ASSERT(values[i] == static_cast<int>(2uz * i + 1uz));
    }

    const auto caller = ::std::this_thread::get_id();
    auto       worker = caller;
    test_std::sync_wait(test_std::schedule(test_std::task_scheduler{async_scheduler{}}) |
                        test_std::then([&] { worker = ::std::this_thread::get_id(); }));
    ASSERT(worker != caller);
}

inline constexpr std::size_t large_state_size = 512uz;

struct tracking_memory_resource : std::pmr::memory_resource {
    std::size_t alloc_count{};
    std::size_t dealloc_count{};
    std::size_t fail_after{static_cast<std::size_t>(-1)};

  private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
#ifdef __cpp_exceptions
        if (alloc_count >= fail_after) {
            throw std::bad_alloc{};
        }
#endif
        ++alloc_count;
        return std::pmr::new_delete_resource()->allocate(bytes, alignment);
    }

    void do_deallocate(void* p, std::size_t bytes, std::size_t alignment) override {
        ++dealloc_count;
        std::pmr::new_delete_resource()->deallocate(p, bytes, alignment);
    }

    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override { return this == &other; }
};

template <int Errc, std::size_t StateSize>
struct test_scheduler {
    using scheduler_concept = test_std::scheduler_tag;

    int* alive{};

    struct sender {
        using sender_concept = test_std::sender_tag;

        int* alive{};

        struct attrs {
            int* alive{};

            auto query(test_std::get_completion_scheduler_t<test_std::set_value_t>) const noexcept -> test_scheduler {
                return test_scheduler{alive};
            }
        };

        struct state {
            using operation_state_concept = test_std::operation_state_tag;

            explicit state(int* a) noexcept : alive(a) {
                if (alive) {
                    ++(*alive);
                }
            }

            state(const state&)                    = delete;
            auto operator=(const state&) -> state& = delete;

            ~state() {
                if (alive) {
                    --(*alive);
                }
            }

            static auto start() noexcept -> void {}

            int*      alive{};
            std::byte padding[StateSize]{};
        };

        template <typename...>
        static consteval auto get_completion_signatures() noexcept {
            return test_std::completion_signatures<test_std::set_value_t()>{};
        }

        auto get_env() const noexcept -> attrs { return attrs{alive}; }

        auto connect(const auto&) const -> state {
#ifdef __cpp_exceptions
            if constexpr (Errc != 0) {
                BEMAN_EXECUTION_THROW(test::exception(Errc));
            }
#endif
            return state{alive};
        }
    };

    static constexpr auto query(test_std::get_forward_progress_guarantee_t) noexcept {
        return test_std::forward_progress_guarantee::weakly_parallel;
    }

    auto schedule() const noexcept -> sender { return sender{alive}; }

    friend auto operator==(const test_scheduler&, const test_scheduler&) noexcept -> bool = default;
};

struct noop_receiver {
    using receiver_concept = test_std::receiver_tag;
    static auto set_value() noexcept -> void {}
};

static_assert(test_std::receiver<noop_receiver>);

auto test_task_scheduler_stops_before_scheduling() -> void {
    test_std::inplace_stop_source source;
    ASSERT(source.request_stop());

    {
        bool stopped{};
        auto operation = test_std::connect(test_std::schedule(test_std::task_scheduler{test_std::inline_scheduler{}}),
                                           stopped_receiver{source.get_token(), &stopped});
        test_std::start(operation);
        ASSERT(stopped);
    }

    {
        int                      alive = 0;
        tracking_memory_resource mr{};
        {
            test_std::task_scheduler sch{test_scheduler<0, large_state_size>{&alive},
                                         std::pmr::polymorphic_allocator<>{&mr}};
            const auto               base_allocs = mr.alloc_count;
            bool                     stopped{};
            auto                     operation =
                test_std::connect(test_std::schedule(sch), stopped_receiver{source.get_token(), &stopped});
            ASSERT(alive == 1);
            ASSERT(mr.alloc_count == base_allocs + 1uz);
            ASSERT(mr.dealloc_count == 0uz);
            test_std::start(operation);
            ASSERT(stopped);
            ASSERT(alive == 0);
            ASSERT(mr.dealloc_count == 1uz);
        }
        ASSERT(mr.dealloc_count == mr.alloc_count);
    }
}

auto test_task_scheduler_destroy_without_start() -> void {
    {
        int                      alive = 0;
        tracking_memory_resource mr{};
        {
            test_std::task_scheduler sch{test_scheduler<0, 1uz>{&alive}, std::pmr::polymorphic_allocator<>{&mr}};
            const auto               base_allocs = mr.alloc_count;
            {
                auto _ = test_std::connect(test_std::schedule(sch), noop_receiver{});
                ASSERT(alive == 1);
                ASSERT(mr.alloc_count == base_allocs);
            }
            ASSERT(alive == 0);
        }
        ASSERT(mr.dealloc_count == mr.alloc_count);
    }

    {
        int                      alive = 0;
        tracking_memory_resource mr{};
        {
            test_std::task_scheduler sch{test_scheduler<0, large_state_size>{&alive},
                                         std::pmr::polymorphic_allocator<>{&mr}};
            const auto               base_allocs = mr.alloc_count;
            {
                auto _ = test_std::connect(test_std::schedule(sch), noop_receiver{});
                ASSERT(alive == 1);
                ASSERT(mr.alloc_count == base_allocs + 1uz);
                ASSERT(mr.dealloc_count == 0uz);
            }
            ASSERT(alive == 0);
            ASSERT(mr.dealloc_count == 1uz);
        }
        ASSERT(mr.dealloc_count == mr.alloc_count);
    }
}

#ifdef __cpp_exceptions
// Test the case where calling connect on the underlying scheduler's schedule sender throws an exception
auto test_task_scheduler_schedule_sender_connect_failed() -> void {
    {
        int                      alive = 0;
        test_std::task_scheduler sch{test_scheduler<67, 1uz>{&alive}};
        auto                     sndr = sch.schedule();
        int                      i    = 0;
        BEMAN_EXECUTION_TRY { auto _ = test_std::connect(std::move(sndr), noop_receiver{}); }
        BEMAN_EXECUTION_CATCH(const test::exception<int>& e) { i = e.val; }
        ASSERT(i == 67);
        ASSERT(alive == 0);
    }

    {
        int                      alive = 0;
        tracking_memory_resource mr{};
        {
            test_std::task_scheduler sch{test_scheduler<67, large_state_size>{&alive},
                                         std::pmr::polymorphic_allocator<>{&mr}};
            const auto               base_allocs = mr.alloc_count;
            auto                     sndr        = sch.schedule();
            int                      i           = 0;
            BEMAN_EXECUTION_TRY { auto _ = test_std::connect(std::move(sndr), noop_receiver{}); }
            BEMAN_EXECUTION_CATCH(const test::exception<int>& e) { i = e.val; }
            ASSERT(i == 67);
            ASSERT(alive == 0);
            ASSERT(mr.alloc_count == base_allocs + 1uz);
            ASSERT(mr.dealloc_count == 1uz);
        }
        ASSERT(mr.dealloc_count == mr.alloc_count);
    }
}

// Test the case where the operation state of the underlying scheduler's schedule sender is so large that dynamic
// allocation fails
auto test_task_scheduler_schedule_op_state_allocation_failed() -> void {
    int                      alive = 0;
    tracking_memory_resource mr{};
    {
        test_std::task_scheduler sch{test_scheduler<0, large_state_size>{&alive},
                                     std::pmr::polymorphic_allocator<>{&mr}};
        const auto               base_allocs = mr.alloc_count;
        mr.fail_after                        = base_allocs;
        auto sndr                            = sch.schedule();
        bool failed                          = false;
        BEMAN_EXECUTION_TRY { auto _ = test_std::connect(std::move(sndr), noop_receiver{}); }
        BEMAN_EXECUTION_CATCH(const std::bad_alloc&) { failed = true; }
        ASSERT(failed);
        ASSERT(alive == 0);
        ASSERT(mr.alloc_count == base_allocs);
    }
    ASSERT(mr.dealloc_count == mr.alloc_count);
}
#endif

} // namespace

TEST(exec_task_scheduler) {
    BEMAN_EXECUTION_TRY {
        test_task_scheduler_interface();
        test_task_scheduler_schedule_and_bulk();
        test_task_scheduler_stops_before_scheduling();
        test_task_scheduler_destroy_without_start();
#ifdef __cpp_exceptions
        test_task_scheduler_schedule_sender_connect_failed();
        test_task_scheduler_schedule_op_state_allocation_failed();
#endif
    }
    BEMAN_EXECUTION_CATCH(...) { ASSERT_UNREACHABLE(); }
}
