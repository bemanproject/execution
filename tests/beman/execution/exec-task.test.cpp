// tests/beman/execution/exec-task.test.cpp               -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <test/thread_pool.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <coroutine>
#include <cstddef>
#include <exception>
#include <functional>
#include <memory>
#include <memory_resource>
#include <new>
#include <stdexcept>
#include <system_error>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
import beman.execution.detail.simple_allocator;
#else
#include <beman/execution.hpp>
#include <beman/stop_token.hpp>
#endif
#include <test/lifetime.hpp>

// ----------------------------------------------------------------------------

namespace {
auto noop_task() -> test_std::task<> { co_return; }

auto value_task(bool& started) -> test_std::task<int> {
    started = true;
    co_return 42;
}

auto void_task(bool& completed) -> test_std::task<> {
    completed = true;
    co_return;
}

auto sender_awaiting_task() -> test_std::task<int> {
    const auto value = co_await test_std::just(21);
    co_return 2 * value;
}

auto nested_task() -> test_std::task<int> { co_return co_await sender_awaiting_task(); }

auto stopped_task(bool& reached_after_stop) -> test_std::task<> {
    co_await test_std::just_stopped();
    reached_after_stop = true;
}

auto nested_stopped_task(bool& reached_after_stop) -> test_std::task<> {
    co_await stopped_task(reached_after_stop);
    reached_after_stop = true;
}

#ifdef __cpp_exceptions
auto throwing_task() -> test_std::task<int> {
    throw std::runtime_error("task failure");
    co_return 0;
}
#endif

struct integer_error_environment {
    using error_types = test_std::completion_signatures<test_std::set_error_t(int)>;
};

auto integer_error_task() -> test_std::task<void, integer_error_environment> { co_yield test_std::with_error{17}; }

struct pmr_environment {
    using allocator_type = std::pmr::polymorphic_allocator<>;
};

struct counting_memory_resource final : std::pmr::memory_resource {
    std::size_t allocations{};
    std::size_t deallocations{};

  private:
    auto do_allocate(std::size_t bytes, std::size_t alignment) -> void* override {
        ++allocations;
        return ::operator new(bytes, std::align_val_t{alignment});
    }

    auto do_deallocate(void* pointer, std::size_t, std::size_t alignment) -> void override {
        ++deallocations;
        ::operator delete(pointer, std::align_val_t{alignment});
    }

    auto do_is_equal(const std::pmr::memory_resource& other) const noexcept -> bool override { return this == &other; }
};

auto pmr_allocator_task(std::allocator_arg_t, std::pmr::polymorphic_allocator<> alloc)
    -> test_std::task<int, pmr_environment> {
    auto frame_alloc = co_await test_std::read_env(test_std::get_allocator);
    static_assert(std::same_as<decltype(frame_alloc), std::pmr::polymorphic_allocator<>>);
    ASSERT(frame_alloc == alloc);
    co_return 42;
}

// the coroutine allocator type is unrelated to the task's allocator_type (std::allocator<std::byte>)
auto foreign_allocator_task(std::allocator_arg_t, std::pmr::polymorphic_allocator<>) -> test_std::task<int> {
    co_return 67;
}

auto scheduler_task() -> test_std::task<int> {
    const auto scheduler = co_await test_std::read_env(test_std::get_scheduler);
    static_assert(std::same_as<std::remove_cvref_t<decltype(scheduler)>, test_std::task_scheduler>);
    co_await test_std::schedule(scheduler);
    co_return 42;
}

struct error_code_env {
    using error_types = test_std::completion_signatures<test_std::set_error_t(std::error_code)>;
};

auto yield_error_code(std::errc ec) -> test_std::task<void, error_code_env> {
    co_yield test_std::with_error{std::make_error_code(ec)};
}

struct stop_token_env {
    test_std::inplace_stop_token token;

    auto query(const test_std::get_stop_token_t&) const noexcept -> test_std::inplace_stop_token { return token; }
    auto query(const test_std::get_scheduler_t&) const noexcept -> test_std::inline_scheduler { return {}; }
    auto query(const test_std::get_start_scheduler_t&) const noexcept -> test_std::inline_scheduler { return {}; }
};

struct stop_token_receiver {
    using receiver_concept = test_std::receiver_tag;

    test_std::inplace_stop_token token;
    bool*                        result;

    auto set_value(bool value) && noexcept -> void { *result = value; }
    auto set_error(auto&&) && noexcept -> void { ASSERT_UNREACHABLE("task completed with an unexpected error"); }
    auto set_stopped() && noexcept -> void { ASSERT_UNREACHABLE("task completed unexpectedly stopped"); }
    auto get_env() const noexcept -> stop_token_env { return {token}; }
};

auto stop_token_task() -> test_std::task<bool> {
    const auto token = co_await test_std::read_env(test_std::get_stop_token);
    co_return token.stop_requested();
}

struct no_error_env {
    using error_types = test_std::completion_signatures<>;
};

struct no_affinity {
    using start_scheduler_type = test_std::inline_scheduler;
};

auto test_task_interface() -> void {
    using int_task      = test_std::task<int>;
    using void_task     = test_std::task<>;
    using no_error_task = test_std::task<void, no_error_env>;

    static_assert(test_std::sender<int_task>);
    static_assert(!std::default_initializable<int_task>);
    static_assert(!std::copy_constructible<int_task>);
    static_assert(std::movable<int_task>);
    static_assert(std::same_as<test_std::completion_signatures_of_t<int_task>,
                               test_std::completion_signatures<test_std::set_value_t(int),
                                                               test_std::set_stopped_t(),
                                                               test_std::set_error_t(std::exception_ptr)>>);
    static_assert(std::same_as<test_std::completion_signatures_of_t<void_task>,
                               test_std::completion_signatures<test_std::set_value_t(),
                                                               test_std::set_stopped_t(),
                                                               test_std::set_error_t(std::exception_ptr)>>);
    static_assert(std::same_as<test_std::completion_signatures_of_t<no_error_task>,
                               test_std::completion_signatures<test_std::set_value_t(), test_std::set_stopped_t()>>);
}

auto test_task_is_lazy_and_completes_with_values() -> void {
    bool started{};
    auto task = value_task(started);
    ASSERT(!started);

    auto result = test_std::sync_wait(std::move(task));
    ASSERT(started);
    ASSERT(result.has_value());
    ASSERT(std::get<0>(*result) == 42);

    bool completed{};
    auto void_result = test_std::sync_wait(void_task(completed));
    ASSERT(completed);
    ASSERT(void_result.has_value());
}

auto test_task_awaits_senders_and_tasks() -> void {
    auto result = test_std::sync_wait(nested_task());
    ASSERT(result.has_value());
    ASSERT(std::get<0>(*result) == 42);

    auto scheduler_result = test_std::sync_wait(scheduler_task());
    ASSERT(scheduler_result.has_value());
    ASSERT(std::get<0>(*scheduler_result) == 42);
}

class counting_scheduler {
  private:
    struct attrs {
        auto query(test_std::get_completion_scheduler_t<test_std::set_value_t>) const noexcept -> counting_scheduler {
            return counting_scheduler{counter};
        }

        std::shared_ptr<std::size_t> counter;
    };

    template <test_std::receiver Receiver>
    struct state {
        using operation_state_concept = test_std::operation_state_tag;

        auto start() & noexcept -> void {
            ++*counter;
            test_std::set_value(std::move(receiver));
        }

        std::shared_ptr<std::size_t> counter;
        Receiver                     receiver;
    };

    struct sender {
        using sender_concept = test_std::sender_tag;

        template <typename...>
        static consteval auto get_completion_signatures() noexcept
            -> test_std::completion_signatures<test_std::set_value_t()> {
            return {};
        }

        auto get_env() const noexcept -> attrs { return {counter}; }

        template <test_std::receiver Receiver>
        auto connect(Receiver receiver) && noexcept -> state<Receiver> {
            return {std::move(counter), std::move(receiver)};
        }

        std::shared_ptr<std::size_t> counter;
    };

  public:
    using scheduler_concept = test_std::scheduler_tag;

    counting_scheduler() : counter(std::make_shared<::std::size_t>(0uz)) {}

    explicit counting_scheduler(std::shared_ptr<std::size_t> counter) noexcept : counter(std::move(counter)) {}

    auto count() const noexcept -> std::size_t { return *counter; }

    auto schedule() const noexcept -> sender { return {counter}; }

    auto query(test_std::get_forward_progress_guarantee_t) const noexcept -> test_std::forward_progress_guarantee {
        return test_std::forward_progress_guarantee::weakly_parallel;
    }

    auto operator==(const counting_scheduler&) const noexcept -> bool = default;

  private:
    std::shared_ptr<std::size_t> counter;
};
static_assert(test_std::scheduler<counting_scheduler>);

auto test_task_scheduler_affinity() -> void {
    test::thread_pool pool;
    {
        const auto caller_thread = std::this_thread::get_id();
        auto       tsk           = [&]() -> test_std::task<> {
            ASSERT(std::this_thread::get_id() == caller_thread);
            co_await test_std::schedule(pool.get_scheduler());
            ASSERT(std::this_thread::get_id() == caller_thread);
        };
        test_std::sync_wait(tsk());
    }
    {
        struct env {
            using start_scheduler_type = counting_scheduler;
        };

        static auto inline_task = []() -> test_std::task<void, no_affinity> { co_return; };

        auto tsk = [&]() -> test_std::task<void, env> {
            auto sch = co_await test_std::read_env(test_std::get_start_scheduler);
            co_await test_std::just();
            ASSERT(sch.count() == 1uz);
            auto i = co_await test_std::then(test_std::just(), []() noexcept { return 42; });
            ASSERT(i == 42);
            ASSERT(sch.count() == 1uz);
            co_await test_std::schedule(pool.get_scheduler());
            ASSERT(sch.count() == 2uz);
            co_await test_std::affine(test_std::just());
            ASSERT(sch.count() == 2uz);
            co_await test_std::affine(test_std::when_all(test_std::just(), test_std::just()));
            ASSERT(sch.count() == 2uz);
            co_await test_std::affine(test_std::schedule(pool.get_scheduler()));
            ASSERT(sch.count() == 3uz);
            co_await test_std::affine(test_std::affine(test_std::schedule(pool.get_scheduler())));
            ASSERT(sch.count() == 4uz);
            co_await test_std::then(test_std::affine(test_std::just() | test_std::then([] {})), [] {});
            ASSERT(sch.count() == 4uz);
            co_await test_std::affine(test_std::when_all(test_std::just(), test_std::schedule(pool.get_scheduler())));
            ASSERT(sch.count() == 5uz);
            co_await test_std::bulk(test_std::just(), test_std::par, 1uz, [](std::size_t) {});
            ASSERT(sch.count() == 5uz);
            co_await inline_task();
            ASSERT(sch.count() == 6uz);
            co_await std::invoke([]() -> test_std::task<void, env> { co_return; });
            ASSERT(sch.count() == 6uz);
        };
        test_std::sync_wait(tsk());
    }
}

// A scheduler for a thread pool which a task can't get from its environment:
// it is either default-constructed or made from a scheduler of another type.
template <bool FromOtherScheduler>
struct own_pool_scheduler {
    using scheduler_concept = test_std::scheduler_tag;

    inline static test::thread_pool* pool{};

    own_pool_scheduler()
        requires(!FromOtherScheduler)
    = default;
    template <typename Other>
        requires(FromOtherScheduler && !std::same_as<Other, own_pool_scheduler>)
    explicit own_pool_scheduler(const Other&) noexcept {}

    struct env {
        auto query(test_std::get_completion_scheduler_t<test_std::set_value_t>) const noexcept -> own_pool_scheduler;
    };
    struct sender {
        using sender_concept = test_std::sender_tag;

        template <typename...>
        static consteval auto get_completion_signatures() noexcept
            -> test_std::completion_signatures<test_std::set_value_t()> {
            return {};
        }

        auto get_env() const noexcept -> env { return {}; }

        template <test_std::receiver Receiver>
        auto connect(Receiver receiver) && {
            return test_std::connect(pool->get_scheduler().schedule(), std::move(receiver));
        }
    };

    auto schedule() const noexcept -> sender { return {}; }
    auto query(test_std::get_forward_progress_guarantee_t) const noexcept -> test_std::forward_progress_guarantee {
        return test_std::forward_progress_guarantee::weakly_parallel;
    }
    auto operator==(const own_pool_scheduler&) const noexcept -> bool = default;
};

template <bool FromOtherScheduler>
auto own_pool_scheduler<FromOtherScheduler>::env::query(
    test_std::get_completion_scheduler_t<test_std::set_value_t>) const noexcept -> own_pool_scheduler {
    if constexpr (FromOtherScheduler) {
        return own_pool_scheduler(test_std::inline_scheduler{});
    } else {
        return own_pool_scheduler();
    }
}

template <bool FromOtherScheduler>
struct own_pool_env {
    using start_scheduler_type = own_pool_scheduler<FromOtherScheduler>;
};

template <bool FromOtherScheduler>
auto test_task_starts_on_own_scheduler(std::thread::id pool_thread) -> void {
    using env = own_pool_env<FromOtherScheduler>;
    static std::thread::id expected;
    expected = pool_thread;

    static auto child = []() -> test_std::task<bool, env> {
        const bool before = std::this_thread::get_id() == expected; // nothing has been awaited yet
        co_await test_std::just();
        co_return before&& std::this_thread::get_id() == expected;
    };

    // connected to a receiver
    auto [connected] = test_std::sync_wait(child()).value_or(std::tuple<bool>{false});
    ASSERT(connected);

    // awaited by a task with another scheduler
    auto parent = []() -> test_std::task<bool> {
        const auto id     = std::this_thread::get_id();
        const bool result = co_await child();
        ASSERT(std::this_thread::get_id() == id); // back on the parent's scheduler
        co_return result;
    };
    auto [awaited_by_sender] = test_std::sync_wait(parent()).value_or(std::tuple<bool>{false});
    ASSERT(awaited_by_sender);

    // awaited directly, i.e. without affine
    auto inline_parent        = []() -> test_std::task<bool, no_affinity> { co_return co_await child(); };
    auto [awaited_by_awaiter] = test_std::sync_wait(inline_parent()).value_or(std::tuple<bool>{false});
    ASSERT(awaited_by_awaiter);
}

auto test_task_start_scheduling() -> void {
    test::thread_pool pool;
    own_pool_scheduler<false>::pool = &pool;
    own_pool_scheduler<true>::pool  = &pool;

    auto [pool_thread] = test_std::sync_wait(test_std::schedule(pool.get_scheduler()) |
                                             test_std::then([] { return std::this_thread::get_id(); }))
                             .value_or(std::tuple<std::thread::id>{});
    ASSERT(pool_thread != std::this_thread::get_id());

    test_task_starts_on_own_scheduler<false>(pool_thread);
    test_task_starts_on_own_scheduler<true>(pool_thread);

    // no scheduling is needed if the task's scheduler is, or wraps, the start scheduler
    struct env {
        using start_scheduler_type = counting_scheduler;
    };
    counting_scheduler sched;
    test_std::sync_wait(test_std::write_env([]() -> test_std::task<void, env> { co_return; }(),
                                            test_std::prop{test_std::get_start_scheduler, sched}));
    ASSERT(sched.count() == 0uz);
    test_std::sync_wait(test_std::write_env([]() -> test_std::task<> { co_return; }(),
                                            test_std::prop{test_std::get_start_scheduler, sched}));
    ASSERT(sched.count() == 0uz);
}

auto test_task_stopped_completion() -> void {
    bool reached_after_stop{};
    auto result = test_std::sync_wait(nested_stopped_task(reached_after_stop));
    ASSERT(!result.has_value());
    ASSERT(!reached_after_stop);
}

#ifdef __cpp_exceptions
auto test_task_errors() -> void {
    bool caught{};
    try {
        test::use(test_std::sync_wait(throwing_task()));
    } catch (const std::runtime_error&) {
        caught = true;
    }
    ASSERT(caught);

    caught = false;
    try {
        auto t = integer_error_task();
        static_assert(
            std::same_as<decltype(t)::error_types, test_std::completion_signatures<test_std::set_error_t(int)>>);
        test::use(test_std::sync_wait(std::move(t)));
    } catch (int value) {
        ASSERT(value == 17);
        caught = true;
    }
    ASSERT(caught);

    auto result = test_std::sync_wait_with_variant(yield_error_code(std::errc::invalid_argument) |
                                                   test_std::upon_error([](auto ec) noexcept { return ec; }))
                      .value();
    ASSERT(std::holds_alternative<std::tuple<std::error_code>>(result));
    auto [ec] = std::get<std::tuple<std::error_code>>(result);
    ASSERT(ec == std::errc::invalid_argument);
}

auto test_task_connect_failed() -> void {
    static auto tsk    = []() -> test_std::task<void, no_error_env> { co_return; };
    bool        failed = false;
    try {
        test_std::sync_wait(tsk() |
                            test_std::write_env(test_std::prop{
                                test_std::get_scheduler_allocator,
                                std::pmr::polymorphic_allocator<>{
                                    std::pmr::null_memory_resource()}})); // failed to construct `task_scheduler`
    } catch (const std::bad_alloc&) {
        failed = true;
    }
    ASSERT(failed);
}
#endif // __cpp_exceptions

auto test_task_uses_pmr_allocator_arg() -> void {
    counting_memory_resource          resource;
    std::pmr::polymorphic_allocator<> allocator{&resource};

    auto task = pmr_allocator_task(std::allocator_arg, allocator) |
                test_std::write_env(test_std::prop{test_std::get_allocator, allocator});
    ASSERT(resource.allocations == 1uz);

    auto result = test_std::sync_wait(std::move(task));
    ASSERT(result.has_value());
    ASSERT(std::get<0>(*result) == 42);
    ASSERT(resource.deallocations == resource.allocations);
}

auto test_task_allocator_arg_unrelated_to_allocator_type() -> void {
    counting_memory_resource          resource;
    std::pmr::polymorphic_allocator<> allocator{&resource};

    auto task = foreign_allocator_task(std::allocator_arg, allocator);
    ASSERT(resource.allocations == 1uz);
    ASSERT(resource.deallocations == 0uz);

    auto result = test_std::sync_wait(std::move(task));
    ASSERT(result.has_value());
    ASSERT(std::get<0>(*result) == 67);
    ASSERT(resource.deallocations == 1uz);
}

auto test_task_propagates_stop_token() -> void {
    {
        test_std::inplace_stop_source source;
        ASSERT(source.request_stop());

        bool value{};
        auto operation = test_std::connect(stop_token_task(), stop_token_receiver{source.get_token(), &value});
        test_std::start(operation);
        ASSERT(value);
    }
    {
        test_std::stop_source source;
        ASSERT(source.request_stop());

        auto [value] =
            test_std::sync_wait(stop_token_task() |
                                test_std::write_env(test_std::prop{test_std::get_stop_token, source.get_token()}))
                .value_or(std::tuple<bool>{});
        ASSERT(value);
    }
    {
        auto [value] = test_std::sync_wait(stop_token_task()).value_or(std::tuple<bool>{});
        ASSERT(!value);
    }
}

auto test_lifetimes() -> void {
    test::lifetime(noop_task());
    test::lifetime([]() -> test_std::task<> { co_await noop_task(); }());
    test::lifetime([]() -> test_std::task<> { co_return; }());
    test::lifetime([]() -> test_std::task<> { co_await test_std::just(); }());
    test::lifetime([]() -> test_std::task<> { co_await test_std::just_stopped(); }());
#ifdef __cpp_exceptions
    test::lifetime([]() -> test_std::task<> { co_await test_std::just_error(42); }());
#endif
    test::lifetime([]() -> test_std::task<> {
        [[maybe_unused]] auto token{co_await test_std::read_env(test_std::get_stop_token)};
    }());
}

struct test_query_t : test_std::forwarding_query_t {
    template <typename Env>
    auto operator()(const Env& env) const noexcept -> decltype(env.query(*this)) {
        return env.query(*this);
    }
};
inline constexpr test_query_t test_query{};

struct test_own_env {
    template <typename ReceiverEnv>
        requires requires(const ReceiverEnv& parent) { test_query(parent); }
    explicit test_own_env(const ReceiverEnv& parent) : value(test_query(parent)) {}

    int value;
};

struct test_env {
    template <typename ReceiverEnv>
    using env_type = test_own_env;

    explicit test_env(const test_own_env& own) noexcept : value(own.value) {}

    auto query(test_query_t) const noexcept -> int { return value; }

    int value;
};

auto test_task_env() -> void {
    static auto tsk = []() -> test_std::task<int, test_env> { co_return co_await test_std::read_env(test_query); };
    auto [result] =
        test_std::sync_wait(tsk() | test_std::write_env(test_std::prop{test_query, 67})).value_or(std::tuple<int>{});
    ASSERT(result == 67);
}

auto test_error_convertible() -> void {
    struct env {
        using error_types = test_std::completion_signatures<test_std::set_error_t(long)>;
    };
    static auto tsk = []() -> test_std::task<void, env> {
        co_yield test_std::with_error(-7); // int -> long
    };
    long result = 0;
    test_std::sync_wait(tsk() | test_std::upon_error([&result](long l) noexcept { result = l; }));
    ASSERT(result == -7L);
}

auto test_lvalue_reference() -> void {
    {
        static int  dummy_int  = 0;
        static int  lvalue_int = 67;
        static auto tsk        = []() -> test_std::task<int&> { co_return lvalue_int; };
        auto [rw]              = test_std::sync_wait(tsk() | test_std::then([](int& i) noexcept {
                                            return std::ref(i); // Avoid decay-copying
                                                     }))
                                     .value_or(std::tuple<int&>{dummy_int});
        static_assert(std::same_as<decltype(rw), std::reference_wrapper<int>>);
        ASSERT(rw == 67);
        ASSERT(&rw.get() == &lvalue_int);
    }
    {
        static auto dummy_uptr  = std::make_unique<int>(0);
        static auto lvalue_uptr = std::make_unique<int>(42);
        static auto tsk         = []() -> test_std::task<std::unique_ptr<int>&> { co_return lvalue_uptr; };
        auto [rw]               = test_std::sync_wait(tsk() | test_std::then([](std::unique_ptr<int>& p) noexcept {
                                            return std::ref(p); // Avoid decay-copying
                                                      }))
                                      .value_or(std::tuple<std::unique_ptr<int>&>{dummy_uptr});
        static_assert(std::same_as<decltype(rw), std::reference_wrapper<std::unique_ptr<int>>>);
        ASSERT(rw.get() == lvalue_uptr);
        ASSERT(&rw.get() == &lvalue_uptr);
    }
}
} // namespace

TEST(exec_task) {
    BEMAN_EXECUTION_TRY {
        test_task_interface();
        test_task_is_lazy_and_completes_with_values();
        test_task_awaits_senders_and_tasks();
        test_task_scheduler_affinity();
        test_task_start_scheduling();
        test_task_stopped_completion();
#ifdef __cpp_exceptions
        test_task_errors();
        test_task_connect_failed();
#endif
        test_task_uses_pmr_allocator_arg();
        test_task_allocator_arg_unrelated_to_allocator_type();
        test_task_propagates_stop_token();
        test_task_env();
        test_error_convertible();
        test_lifetimes();
        test_lvalue_reference();
    }
    BEMAN_EXECUTION_CATCH(...) { ASSERT_UNREACHABLE(); }
}
