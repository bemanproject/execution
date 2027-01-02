// src/beman/execution/tests/exec-connect.test.cpp                  -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <coroutine>
#include <stdexcept>
#include <type_traits>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
import beman.execution.detail;
#else
#include <beman/execution.hpp>
#endif

// ----------------------------------------------------------------------------

namespace {
enum class kind : unsigned char { plain, domain };
template <kind, test_std::receiver Receiver>
struct state {
    using operation_state_concept = test_std::operation_state_tag;
    int                           value{};
    std::remove_cvref_t<Receiver> receiver;

    template <typename R>
    state(int val, R&& r) : value(val), receiver(std::forward<R>(r)) {}
    state(const state&)                    = delete;
    state(state&&)                         = delete;
    ~state()                               = default;
    auto operator=(const state&) -> state& = delete;
    auto operator=(state&&) -> state&      = delete;
    auto start() noexcept -> void {}
};

struct sender {
    using sender_concept = test_std::sender_tag;
    int value{};

    template <typename Receiver>
    auto connect(Receiver&& receiver) -> state<kind::plain, Receiver> {
        return state<kind::plain, Receiver>(this->value, std::forward<Receiver>(receiver));
    }
};

struct rvalue_sender {
    using sender_concept = test_std::sender_tag;
    int value{};

    explicit rvalue_sender(int val) : value(val) {}
    rvalue_sender(const rvalue_sender&)                    = delete;
    rvalue_sender(rvalue_sender&&)                         = default;
    auto operator=(const rvalue_sender&) -> rvalue_sender& = delete;
    auto operator=(rvalue_sender&&) -> rvalue_sender&      = default;
    ~rvalue_sender()                                       = default;

    template <typename Receiver>
    auto connect(Receiver&& receiver) && -> state<kind::plain, Receiver> {
        return state<kind::plain, Receiver>(this->value, std::forward<Receiver>(receiver));
    }
};

struct env {
    int value{};
};

struct receiver {
    using receiver_concept = test_std::receiver_tag;
    int   value{};
    bool* set_stopped_called{};

    explicit receiver(int val, bool* called = {}) : value(val), set_stopped_called(called) {}
    receiver(receiver&&)                           = default;
    receiver(const receiver&)                      = delete;
    ~receiver()                                    = default;
    auto operator=(receiver&&) -> receiver&        = default;
    auto operator=(const receiver&) -> receiver&   = delete;
    auto operator==(const receiver&) const -> bool = default;

    auto get_env() const noexcept -> env { return {this->value + 2}; }
    auto set_stopped() && noexcept -> void {
        if (this->set_stopped_called) {
            *this->set_stopped_called = true;
        }
    }
};

struct domain_sender {
    using sender_concept = test_std::sender_tag;
    int value{};

    template <typename Receiver>
    auto connect(Receiver&& receiver) && -> state<kind::domain, Receiver> {
        return state<kind::domain, Receiver>(this->value, std::forward<Receiver>(receiver));
    }
};

struct domain {
    auto transform_sender(auto&&, auto&& sender, auto&&...) const noexcept -> domain_sender {
        return domain_sender{sender.value};
    }
};

struct domain_env {
    auto query(const test_std::get_domain_t&) const noexcept -> domain { return {}; }
};

struct domain_receiver {
    using receiver_concept = test_std::receiver_tag;
    int value{};

    explicit domain_receiver(int val) : value(val) {}
    domain_receiver(domain_receiver&&)                         = default;
    domain_receiver(const domain_receiver&)                    = delete;
    ~domain_receiver()                                         = default;
    auto operator=(domain_receiver&&) -> domain_receiver&      = default;
    auto operator=(const domain_receiver&) -> domain_receiver& = delete;

    auto operator==(const domain_receiver&) const -> bool = default;

    auto get_env() const noexcept -> domain_env { return {}; }
};

struct awaiter {
    auto await_ready() -> bool { return {}; }
    auto await_suspend(auto) -> bool { return {}; }
    auto await_resume() -> int { return {}; }
};

struct transformed {
    auto as_awaitable(auto&&) -> awaiter { return {}; }
};

struct noop_receiver {
    using receiver_concept = test_std::receiver_tag;
    static auto set_value(const auto&...) noexcept -> void {}
    static auto set_error(const auto&) noexcept -> void {}
    static auto set_stopped() noexcept -> void {}
};

auto test_connect_awaitable_promise() -> void {
    using connect_awaitable_promise = test_detail::operation_state_task<receiver>::promise_type;

    bool     set_stopped_called{false};
    receiver r{17, &set_stopped_called};
    static_assert(noexcept(connect_awaitable_promise(0, r)));
    test_detail::connect_awaitable_promise<receiver> promise(0, r);
    static_assert(std::same_as<awaiter, ::std::remove_cvref_t<decltype(promise.await_transform(awaiter{}))>>);
    static_assert(std::same_as<awaiter, ::std::remove_cvref_t<decltype(promise.await_transform(transformed{}))>>);

    static_assert(noexcept(promise.initial_suspend()));
    static_assert(std::same_as<std::suspend_always, decltype(promise.initial_suspend())>);
    static_assert(noexcept(promise.final_suspend()));
    static_assert(std::same_as<std::suspend_always, decltype(promise.final_suspend())>);
    static_assert(noexcept(promise.unhandled_exception()));
    static_assert(std::same_as<void, decltype(promise.unhandled_exception())>);
    static_assert(noexcept(promise.return_void()));
    static_assert(std::same_as<void, decltype(promise.return_void())>);

    static_assert(noexcept(std::as_const(promise).get_env()));
    static_assert(std::same_as<env, decltype(promise.get_env())>);
    ASSERT(19 == promise.get_env().value);

    static_assert(noexcept(promise.unhandled_stopped()));
    static_assert(std::same_as<std::coroutine_handle<>, decltype(promise.unhandled_stopped())>);
    ASSERT(set_stopped_called == false);
    auto handle{promise.unhandled_stopped()};
    ASSERT(set_stopped_called == true && handle == std::noop_coroutine());

    static_assert(noexcept(promise.get_return_object()));
    static_assert(std::same_as<test_detail::operation_state_task<receiver>, decltype(promise.get_return_object())>);

    test::use(promise);
}

auto test_operation_state_task() -> void {
    using state_t = test_detail::operation_state_task<receiver>;
    static_assert(std::same_as<::beman::execution::operation_state_tag, state_t::operation_state_concept>);
    static_assert(std::same_as<test_detail::connect_awaitable_promise<receiver>, state_t::promise_type>);
    static_assert(noexcept(state_t(std::coroutine_handle<>{})));
    state_t state(::std::coroutine_handle<>{});
    static_assert(noexcept(state.start()));
}

auto test_suspend_complete() -> void {
    static_assert(noexcept(test_detail::suspend_complete([](int) {}, 17)));
    int  iv{};
    bool bv{};
    int  ip{17};
    bool bp{true};
    auto awaiter{test_detail::suspend_complete(
        [&](int i, bool b) {
            iv = i;
            bv = b;
        },
        ip,
        bp)};

    static_assert(noexcept(awaiter.await_ready()));
    static_assert(false == awaiter.await_ready());
    static_assert(noexcept(awaiter.await_suspend(std::noop_coroutine())));
    static_assert(std::same_as<void, decltype(awaiter.await_suspend(std::noop_coroutine()))>);
    ASSERT(iv == 0);
    ASSERT(bv == false);
    awaiter.await_suspend(std::noop_coroutine());
    ASSERT(iv == 17);
    ASSERT(bv == true);

    static_assert(noexcept(awaiter.await_resume()));
    static_assert(std::same_as<void, decltype(awaiter.await_resume())>);
}

auto test_connect_awaitable() -> void {
    struct local_awaiter {
        ::std::coroutine_handle<>& handle;
        int&                       result;

        auto await_ready() -> bool { return {}; }
        auto await_suspend(::std::coroutine_handle<> h) -> void { this->handle = h; }
        auto await_resume() {
            switch (result) {
            default:
                return result;
            case 0:
                BEMAN_EXECUTION_THROW(::std::runtime_error("exception"));
            }
        }
    };

    struct void_awaiter {
        ::std::coroutine_handle<>& handle;

        auto await_ready() -> bool { return {}; }
        auto await_suspend(::std::coroutine_handle<> h) -> void { this->handle = h; }
        auto await_resume() -> void {}
    };

    struct local_receiver {
        using receiver_concept = test_std::receiver_tag;

        int&  iv;
        bool& bv;
        auto  set_value() && noexcept -> void { this->bv = true; }
        auto  set_value(int value) && noexcept -> void {
            this->iv = value;
            this->bv = true;
        }
        auto set_error([[maybe_unused]] const ::std::exception_ptr& error) && noexcept -> void {
#ifdef __cpp_exceptions
            try {
                std::rethrow_exception(error);
            } catch (const std::runtime_error&) {
                this->bv = true;
            } catch (...) {
                this->bv = false;
            }
#endif
        }
        auto set_stopped() && noexcept -> void {}
    };

    {
        ::std::coroutine_handle<> handle{};
        int                       result{};
        int                       iv{};
        bool                      bv{};

        auto op1{test_detail::connect_awaitable(local_awaiter{handle, result}, local_receiver{iv, bv})};
        ASSERT(handle == std::coroutine_handle<>());
        op1.start();
        ASSERT(handle != std::coroutine_handle<>());
        ASSERT(iv == 0 && bv == false);
        result = 42;
        test::use(result);
        handle.resume();
        ASSERT(iv == 42 && bv == true);
    }
#ifdef __cpp_exceptions
    {
        ::std::coroutine_handle<> handle{};
        int                       result{};
        int                       iv{};
        bool                      bv{};

        auto op1{test_detail::connect_awaitable(local_awaiter{handle, result}, local_receiver{iv, bv})};
        ASSERT(handle == std::coroutine_handle<>());
        op1.start();
        ASSERT(handle != std::coroutine_handle<>());
        ASSERT(iv == 0 && bv == false);
        result = 0;
        test::use(result);
        handle.resume();
        ASSERT(iv == 0 && bv == true);
    }
#endif // __cpp_exceptions

    {
        ::std::coroutine_handle<> handle{};
        int                       iv{};
        bool                      bv{};

        auto op1{test_detail::connect_awaitable(void_awaiter{handle}, local_receiver{iv, bv})};
        ASSERT(handle == std::coroutine_handle<>());
        op1.start();
        ASSERT(handle != std::coroutine_handle<>());
        ASSERT(iv == 0 && bv == false);
        handle.resume();
        ASSERT(iv == 0 && bv == true);
    }
}

auto test_connect_with_awaiter() -> void {
    struct local_awaiter {
        ::std::coroutine_handle<>& handle;
        auto                       await_ready() -> bool { return {}; }
        auto                       await_suspend(std::coroutine_handle<> h) -> void { this->handle = h; }
        auto                       await_resume() -> int { return 17; }
    };
    struct local_receiver {
        using receiver_concept = test_std::receiver_tag;
        bool& result;
        auto  set_value(int i) && noexcept -> void { this->result = i == 17; }
        auto  set_error(const std::exception_ptr&) && noexcept -> void {}
        auto  set_stopped() && noexcept -> void {}
    };

    std::coroutine_handle<> handle{};
    bool                    result{};
    auto                    op{test_std::connect(local_awaiter{handle}, local_receiver{result})};
    ASSERT(handle == std::coroutine_handle{});
    test_std::start(op);
    ASSERT(handle != std::coroutine_handle{});
    ASSERT(result == false);
    handle.resume();
    ASSERT(result == true);
}

auto test_connect_noexcept() -> void {
    static_assert(noexcept(test_std::connect(test_std::just(1), noop_receiver{})));
    static_assert(
        noexcept(test_std::connect(test_std::then(test_std::just(1), [](int) noexcept {}), noop_receiver{})));
    static_assert(noexcept(test_std::connect(test_std::into_variant(test_std::just(1)), noop_receiver{})));
    static_assert(
        noexcept(test_std::connect(test_std::when_all(test_std::just(1), test_std::just(2)), noop_receiver{})));
    static_assert(noexcept(test_std::connect(test_std::let_value(test_std::just(), test_std::just), noop_receiver{})));
    static_assert(noexcept(test_std::connect(test_std::just(1), noop_receiver{})));
}

#ifdef __cpp_exceptions
struct connect_failed_sender {
    using sender_concept = test_std::sender_tag;

    struct op_state {
        using operation_state_concept = test_std::operation_state_tag;

        static auto start() noexcept -> void {}
    };

    template <typename...>
    static consteval auto get_completion_signatures() noexcept
        -> test_std::completion_signatures<test_std::set_value_t()> {
        return {};
    }

    [[noreturn]] auto connect(const auto&) const -> op_state { BEMAN_EXECUTION_THROW(test::exception(ec)); }

    int ec{};
};

static_assert(test_std::sender<connect_failed_sender>);

struct throw_on_copy {
    inline static bool armed{false};
    int                value{};
    explicit throw_on_copy(int v) noexcept : value(v) {}
    throw_on_copy(const throw_on_copy& other) : value(other.value) {
        if (armed) {
            BEMAN_EXECUTION_THROW(test::exception(value));
        }
    }
    // NOLINTBEGIN(bugprone-exception-escape,performance-noexcept-move-constructor)
    throw_on_copy(throw_on_copy&& other) : value(other.value) {
        if (armed) {
            BEMAN_EXECUTION_THROW(test::exception(value));
        }
    }
    // NOLINTEND(bugprone-exception-escape,performance-noexcept-move-constructor)
    auto operator=(const throw_on_copy&) -> throw_on_copy& = default;
    auto operator=(throw_on_copy&&) -> throw_on_copy&      = default;
    ~throw_on_copy()                                       = default;
};

struct throwing_domain {
    template <typename Tag, typename Sndr, typename Env>
    auto transform_sender(Tag, Sndr&& sndr, const Env&) const -> std::remove_cvref_t<Sndr> {
        if (throw_on_copy::armed) {
            BEMAN_EXECUTION_THROW(test::exception(17));
        }
        return std::forward<Sndr>(sndr);
    }
};
struct throwing_domain_env {
    auto query(const test_std::get_domain_t&) const noexcept -> throwing_domain { return {}; }
};
struct throwing_domain_receiver {
    using receiver_concept = test_std::receiver_tag;
    auto        get_env() const noexcept -> throwing_domain_env { return {}; }
    static auto set_value(const auto&...) noexcept -> void {}
    static auto set_error(const auto&) noexcept -> void {}
    static auto set_stopped() noexcept -> void {}
};

template <typename Sndr, typename Rcvr = noop_receiver>
auto expect_connect_throws(Sndr&& sndr, int expected, Rcvr rcvr = {}) -> void {
    static_assert(not noexcept(test_std::connect(std::forward<Sndr>(sndr), std::move(rcvr))));
    bool caught{false};
    throw_on_copy::armed = true;
    try {
        auto op{test_std::connect(std::forward<Sndr>(sndr), std::move(rcvr))};
        test::use(op);
    } catch (const test::exception<int>& i) {
        ASSERT(i == expected);
        caught = true;
    }
    throw_on_copy::armed = false;
    ASSERT(caught);
}

auto test_connect_exception_propagation() -> void {
    // the sender's own connect throws, directly or as a child connected by an adaptor
    expect_connect_throws(connect_failed_sender{42}, 42);
    expect_connect_throws(test_std::then(connect_failed_sender{67}, []() noexcept { ASSERT_UNREACHABLE(); }), 67);
    expect_connect_throws(test_std::into_variant(connect_failed_sender{1}), 1);
    expect_connect_throws(test_std::when_all(test_std::just(), connect_failed_sender{2}), 2);
    expect_connect_throws(test_std::let_value(connect_failed_sender{3}, test_std::just), 3);
    expect_connect_throws(test_std::continues_on(connect_failed_sender{4}, test_std::inline_scheduler{}), 4);
    expect_connect_throws(test_std::write_env(connect_failed_sender{5}, test_std::env<>{}), 5);
    expect_connect_throws(
        test_std::stopped_as_optional(test_std::then(connect_failed_sender{6}, []() noexcept { return 0; })), 6);
    expect_connect_throws(test_std::stopped_as_error(connect_failed_sender{7}, 0), 7);

    // the operation state copies (lvalue sender) or moves (rvalue sender) data with a throwing copy/move
    {
        auto sndr{test_std::just(throw_on_copy{8})};
        expect_connect_throws(sndr, 8);
        expect_connect_throws(std::move(sndr), 8);
    }
    {
        // NOLINTBEGIN(bugprone-exception-escape)
        auto sndr{test_std::then(test_std::just(), [t = throw_on_copy{9}]() noexcept { test::use(t); })};
        expect_connect_throws(sndr, 9);
        expect_connect_throws(std::move(sndr), 9);
        // NOLINTEND(bugprone-exception-escape)
    }
    {
        // NOLINTBEGIN(bugprone-exception-escape)
        auto sndr{test_std::let_value(test_std::just(), [t = throw_on_copy{10}]() noexcept {
            test::use(t);
            return test_std::just();
        })};
        // NOLINTEND(bugprone-exception-escape)
        expect_connect_throws(sndr, 10);
        expect_connect_throws(std::move(sndr), 10);
    }
    expect_connect_throws(test_std::when_all(test_std::just(), test_std::just(throw_on_copy{11})), 11);

    // transform_sender of the algorithm itself copies the throwing data
    expect_connect_throws(test_std::stopped_as_error(test_std::just(), throw_on_copy{12}), 12);

    // transform_sender of the receiver's domain throws even though the sender's connect does not
    expect_connect_throws(test_std::just(), 17, throwing_domain_receiver{});
}
#endif
} // namespace

TEST(exec_connect) {
    BEMAN_EXECUTION_TRY {
        static_assert(std::same_as<const test_std::connect_t, decltype(test_std::connect)>);

        static_assert(test_std::operation_state<state<kind::plain, receiver>>);
        static_assert(test_std::sender<sender>);
        static_assert(test_std::sender<rvalue_sender>);
        static_assert(test_std::receiver<receiver>);

        {
            static_assert(
                std::same_as<state<kind::plain, receiver>, decltype(test_std::connect(sender{43}, receiver(17)))>);
            auto op{test_std::connect(sender{43}, receiver(17))};
            ASSERT(op.value == 43);
            ASSERT(op.receiver == receiver(17));
        }

        {
            static_assert(std::same_as<state<kind::plain, receiver>,
                                       decltype(test_std::connect(rvalue_sender(42), receiver(17)))>);
            auto op{test_std::connect(rvalue_sender(42), receiver(17))};
            ASSERT(op.value == 42);
            ASSERT(op.receiver == receiver(17));
        }

        {
            static_assert(std::same_as<domain, decltype(test_std::get_domain(domain_env()))>);
            static_assert(std::same_as<domain_env, decltype(test_std::get_env(domain_receiver(17)))>);
            static_assert(
                std::same_as<domain_sender,
                             decltype(domain().transform_sender(test_std::set_value, sender{42}, domain_env()))>);
            static_assert(std::same_as<domain_sender, decltype(test_std::transform_sender(sender{42}, domain_env()))>);

            static_assert(std::same_as<state<kind::domain, domain_receiver>,
                                       decltype(test_std::connect(sender{42}, domain_receiver(17)))>);
            auto op{test_std::connect(sender{42}, domain_receiver(17))};
            ASSERT(op.value == 42);
            ASSERT(op.receiver == domain_receiver(17));
        }

        test_connect_awaitable_promise();
        test_operation_state_task();
        test_suspend_complete();
        test_connect_awaitable();
        test_connect_with_awaiter();
        test_connect_noexcept();
#ifdef __cpp_exceptions
        test_connect_exception_propagation();
#endif
    }
    BEMAN_EXECUTION_CATCH(...) { ASSERT_UNREACHABLE(); }
}
