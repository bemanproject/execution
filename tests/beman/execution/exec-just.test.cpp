// src/beman/execution/tests/exec-just.test.cpp                     -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <test/completion_test.hpp>
#include <test/thread_pool.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <memory>
#include <memory_resource>
#include <string>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
import beman.execution.detail;
#else
#include <beman/execution/detail/call_result_t.hpp>
#include <beman/execution/detail/env.hpp>
#include <beman/execution/detail/just.hpp>
#include <beman/execution/detail/product_type.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/sender_in.hpp>
#include <beman/execution/detail/sync_wait.hpp>
#include <beman/execution/detail/suppress_push.hpp>
#endif

// ----------------------------------------------------------------------------

namespace {
struct not_movable {
    not_movable()                                      = default;
    not_movable(const not_movable&)                    = delete;
    not_movable(not_movable&&)                         = delete;
    ~not_movable()                                     = default;
    auto operator=(const not_movable&) -> not_movable& = delete;
    auto operator=(not_movable&&) -> not_movable&      = delete;
};
template <bool Expect, typename Completion, typename CPO, typename... T>
auto test_just_constraints(CPO const& cpo, T&&... args) -> void {
    static_assert(Expect == requires { cpo(::std::forward<T>(args)...); });
    if constexpr (requires { cpo(::std::forward<T>(args)...); }) {
        auto sender{cpo(::std::forward<T>(args)...)};

        static_assert(test_std::sender<decltype(cpo(::std::forward<T>(args)...))>);
        static_assert(test_std::sender_in<decltype(cpo(::std::forward<T>(args)...))>);
        static_assert(
            std::same_as<test_std::completion_signatures<Completion(std::remove_cvref_t<T>...)>,
                         decltype(beman::execution::get_completion_signatures<decltype(sender), test_std::env<>>())>);
    }
}

auto test_just_constraints() -> void {
    using Error   = test_std::set_error_t;
    using Stopped = test_std::set_stopped_t;
    using Value   = test_std::set_value_t;

    test_just_constraints<true, Value>(test_std::just);
    test_just_constraints<true, Value>(test_std::just, 0);
    test_just_constraints<false, Error>(test_std::just_error);
    test_just_constraints<true, Error>(test_std::just_error, 0);
    test_just_constraints<true, Stopped>(test_std::just_stopped);
    test_just_constraints<false, Stopped>(test_std::just_stopped, 0);

    static_assert(not std::movable<not_movable>);
    test_just_constraints<false, Value>(test_std::just, not_movable{});
    test_just_constraints<false, Value>(test_std::just, 0, not_movable{});
    test_just_constraints<false, Value>(test_std::just, 0, 0, not_movable{});
    test_just_constraints<false, Value>(test_std::just, 0, 0, not_movable{}, 0);
    test_just_constraints<false, Error>(test_std::just_error, not_movable{});
}

template <typename... T>
struct value_receiver {
    using receiver_concept = test_std::receiver_tag;
    bool*                                         called{};
    test_detail::product_type<std::decay_t<T>...> expect{};

    template <typename... A>
    auto set_value(A&&... a) && noexcept -> void {
        *this->called = true;
        [this, &a...]<std::size_t... I>(std::index_sequence<I...>) {
            ASSERT(((this->expect.template get<I>() == a) && ...));
        }(std::index_sequence_for<T...>{});
    }
};
template <typename... T>
value_receiver(bool*, T&&...) -> value_receiver<T...>;

template <typename T>
struct error_receiver {
    using receiver_concept = test_std::receiver_tag;

    bool*           called;
    std::decay_t<T> error;

    template <typename E>
    auto set_error(E&& e) && noexcept -> void {
        *this->called = true;
        ASSERT(error == e);
    }
};
template <typename E>
error_receiver(bool*, E&&) -> error_receiver<E>;

struct stopped_receiver {
    using receiver_concept = test_std::receiver_tag;

    bool* called;

    auto set_stopped() && noexcept -> void { *this->called = true; }
};

template <typename... T>
auto test_just_value(T&&... value) -> void {
    bool called{false};
    static_assert(test_std::receiver<decltype(value_receiver{&called, value...})>);
    auto op{test_std::connect(test_std::just(value...), value_receiver{&called, value...})};
    static_assert(test_std::operation_state<decltype(op)>);

    ASSERT(not called);
    test_std::start(op);
    ASSERT(called);
}

template <typename E>
auto test_just_error(E&& error) -> void {
    bool called{false};
    static_assert(test_std::receiver<decltype(error_receiver{&called, error})>);
    auto op{test_std::connect(test_std::just_error(error), error_receiver{&called, error})};
    static_assert(test_std::operation_state<decltype(op)>);

    ASSERT(not called);
    test_std::start(op);
    ASSERT(called);
}

auto test_just_stopped() -> void {
    bool called{false};
    static_assert(test_std::receiver<decltype(stopped_receiver{&called})>);
    auto op{test_std::connect(test_std::just_stopped(), stopped_receiver{&called})};
    static_assert(test_std::operation_state<decltype(op)>);

    ASSERT(not called);
    test_std::start(op);
    ASSERT(called);
}

struct error {
    int  value{};
    auto operator==(const error&) const -> bool = default;
};

auto test_just() -> void {
    test_just_value();
    test_just_value(1);
    test_just_value(1, 2);
    test_just_value(1, 2, 3);

    test_just_error(1);
    test_just_error(error{42});

    test_just_stopped();
}

auto test_just_attrs() -> void {
    test::thread_pool pool;
    struct test_domain : test_std::default_domain {};
    struct test_env {
        auto        query(test_std::get_start_scheduler_t) const noexcept { return sch; }
        static auto query(test_std::get_domain_t) noexcept { return test_domain{}; }

        test::thread_pool::scheduler sch;
    };
    test_env              env{pool.get_scheduler()};
    [[maybe_unused]] auto domain1 =
        test_std::get_completion_domain<test_std::set_value_t>(test_std::get_env(test_std::just()), env);
    [[maybe_unused]] auto domain2 =
        test_std::get_completion_domain<test_std::set_error_t>(test_std::get_env(test_std::just_error(0)), env);
    [[maybe_unused]] auto domain3 =
        test_std::get_completion_domain<test_std::set_stopped_t>(test_std::get_env(test_std::just_stopped()), env);
    static_assert(std::same_as<decltype(domain1), test_domain>);
    static_assert(std::same_as<decltype(domain2), test_domain>);
    static_assert(std::same_as<decltype(domain3), test_domain>);

    auto sch1 = test_std::get_completion_scheduler<test_std::set_value_t>(test_std::get_env(test_std::just()), env);
    auto sch2 =
        test_std::get_completion_scheduler<test_std::set_error_t>(test_std::get_env(test_std::just_error(0)), env);
    auto sch3 =
        test_std::get_completion_scheduler<test_std::set_stopped_t>(test_std::get_env(test_std::just_stopped()), env);
    ASSERT(pool.get_scheduler() == sch1 && sch1 == sch2 && sch2 == sch3);
}

struct memory_env {
    std::pmr::polymorphic_allocator<> allocator;
    auto                              query(const test_std::get_allocator_t&) const noexcept { return allocator; }
};
struct memory_receiver {
    using receiver_concept = test_std::receiver_tag;
    std::pmr::polymorphic_allocator<> allocator;
    auto                              get_env() const noexcept { return memory_env{this->allocator}; }

    auto set_error(auto&&) && noexcept -> void {}
    auto set_stopped() && noexcept -> void {}
    auto set_value(auto&&...) && noexcept -> void {}
};
struct counting_resource : std::pmr::memory_resource {
    std::size_t count{};

  private:
    auto do_allocate(std::size_t size, std::size_t) -> void* override {
        ++this->count;
        return operator new(size);
    }
    auto do_deallocate(void* p, std::size_t, std::size_t) -> void override { operator delete(p); }
    auto do_is_equal(const std::pmr::memory_resource& other) const noexcept -> bool override { return this == &other; }
};
auto test_just_allocator() -> void {
    std::pmr::string str("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
    auto             sender{test_std::just(str)};
    static_assert(test_std::sender<decltype(sender)>);
    counting_resource resource;
    memory_receiver   receiver{&resource};

    ASSERT(resource.count == 0u);
    auto copy(std::make_obj_using_allocator<std::pmr::string>(std::pmr::polymorphic_allocator<>(&resource), str));
    test::use(copy);
    auto old_count = resource.count;
    ASSERT(old_count > 0u);

    auto env{test_std::get_env(receiver)};
    auto alloc{test_std::get_allocator(env)};
    test::use(alloc);

    ASSERT(resource.count == old_count);
    auto state{test_std::connect(std::move(sender), memory_receiver{&resource})};
    test::use(state);
    ASSERT(resource.count > old_count);
}

auto test_completion_signatures() -> void {
    test_std::sync_wait(test::completion_test(test_std::just()));
    test_std::sync_wait(test::completion_test(test_std::just(1, 2, 3)));
    test_std::sync_wait(test::completion_test(test_std::just_error(1)));
    test_std::sync_wait(test::completion_test(test_std::just_stopped()));
}
} // namespace

TEST(exec_just) {

    using type = decltype(test_std::get_completion_signatures<decltype(test_std::just()), test_std::env<>>());

    static_assert(std::same_as<test_std::completion_signatures<test_std::set_value_t()>, type>);
    BEMAN_EXECUTION_TRY {
        test_just_constraints();
        test_just();
        test_just_attrs();
        test_completion_signatures();
        test_just_allocator();
    }
    BEMAN_EXECUTION_CATCH(...) {
        // NOLINTNEXTLINE(cert-dcl03-c,hicpp-static-assert,misc-static-assert)
        ASSERT(nullptr == "the just tests shouldn't throw");
    }
}
