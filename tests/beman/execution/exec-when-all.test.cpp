// src/beman/execution/tests/exec-when-all.test.cpp                 -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <test/lifetime.hpp>
#include <test/sender_env.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <exception>
#include <optional>
#include <stdexcept>
#include <utility>
#include <tuple>
#include <variant>
#endif
// #include <beman/execution/detail/suppress_push.hpp>
#ifdef BEMAN_HAS_MODULES
import beman.execution;
import beman.execution.detail.when_all;
#else
#include <beman/execution/detail/when_all.hpp>
#include <beman/execution/detail/stop_callback_for_t.hpp>
#include <beman/execution/detail/when_all_with_variant.hpp>
#include <beman/execution.hpp>
#endif

// ----------------------------------------------------------------------------

namespace {
struct arg_t {};

template <typename... C>
struct multi_sender {
    using sender_concept        = test_std::sender_tag;
    using completion_signatures = test_std::completion_signatures<C...>;
    template <typename, typename...>
    static consteval auto get_completion_signatures() -> completion_signatures {
        return {};
    }
};

template <int>
struct domain {};

template <typename D>
struct domain_sender {
    struct env {
        auto query(test_std::get_domain_t) const noexcept -> D { return {}; }
    };
    using sender_concept        = test_std::sender_tag;
    using completion_signatures = test_std::completion_signatures<test_std::set_value_t()>;
    template <typename, typename...>
    static consteval auto get_completion_signatures() -> completion_signatures {
        return {};
    }
    auto get_env() const noexcept -> env { return {}; }
};

template <typename D>
struct completion_domain_sender {
    struct env {
        auto query(test_std::get_completion_domain_t<test_std::set_value_t>) const noexcept -> D { return {}; }
    };
    using sender_concept        = test_std::sender_tag;
    using completion_signatures = test_std::completion_signatures<test_std::set_value_t()>;
    template <typename, typename...>
    static consteval auto get_completion_signatures() -> completion_signatures {
        return {};
    }
    auto get_env() const noexcept -> env { return {}; }
};

template <bool Expect, typename... S>
auto test_when_all_available(S&&... s) {
    static_assert(Expect == requires { test_std::when_all(std::forward<S>(s)...); });
}

auto test_when_all_breathing() -> void {
    auto s{test_std::when_all(test_std::just(), test_std::just(3, true), test_std::just(1.5))};
    static_assert(test_std::sender<decltype(s)>);
    test::check_type<test_std::completion_signatures<test_std::set_value_t(int, bool, double)>>(
        test_std::get_completion_signatures<decltype(s), test_std::env<>>());
    auto res{test_std::sync_wait(s)};
    ASSERT(res.has_value());
    ASSERT((*res == std::tuple{3, true, 1.5}));
}

struct await_cancel {
    using sender_concept        = test_std::sender_tag;
    using completion_signatures = test_std::completion_signatures<test_std::set_value_t(), test_std::set_stopped_t()>;
    template <typename, typename...>
    static consteval auto get_completion_signatures() -> completion_signatures {
        return {};
    }

    template <typename Receiver>
    struct state {
        using operation_state_concept = test_std::operation_state_tag;
        struct callback {
            Receiver* receiver;
            explicit callback(Receiver* rcvr) : receiver(rcvr) {}
            auto operator()() const noexcept -> void { test_std::set_stopped(std::move(*this->receiver)); }
        };

        using env           = decltype(test_std::get_env(std::declval<Receiver>()));
        using token         = test_std::stop_token_of_t<env>;
        using stop_callback = test_std::stop_callback_for_t<token, callback>;

        Receiver                     receiver;
        std::optional<stop_callback> cb{};
        auto                         start() & noexcept {
            cb.emplace(test_std::get_stop_token(test_std::get_env(this->receiver)), &this->receiver);
        }
    };

    template <typename Receiver>
    auto connect(Receiver&& receiver) -> state<std::remove_cvref_t<Receiver>> {
        return {std::forward<Receiver>(receiver)};
    }
};

template <typename Sender, typename Tag, typename... T>
struct test_sender {
    using sender_concept        = test_std::sender_tag;
    using completion_signatures = test_std::completion_signatures<test_std::set_value_t(bool)>;
    template <typename, typename...>
    static consteval auto get_completion_signatures() -> completion_signatures {
        return {};
    }

    template <typename Result, typename Receiver>
    struct upstream {
        using receiver_concept = test_std::receiver_tag;
        const Result& expect;
        Receiver&     receiver;
        auto          set_error(auto&& error) && noexcept -> void {
            if constexpr (std::same_as<Tag, test_std::set_error_t> && 1u == std::tuple_size_v<Result>)
                if constexpr (std::same_as<std::decay_t<std::tuple_element_t<0, Result>>,
                                           std::decay_t<decltype(error)>>)
                    test_std::set_value(std::move(receiver), this->expect == std::tie(error));
                else
                    test_std::set_value(std::move(receiver), false);
            else
                test_std::set_value(std::move(receiver), false);
        }
        auto set_stopped() && noexcept -> void {
            test_std::set_value(std::move(receiver), std::same_as<Tag, test_std::set_stopped_t>);
        }
        auto set_value(auto&&... v) && noexcept -> void {
            if constexpr (std::same_as<Tag, test_std::set_value_t>)
                test_std::set_value(std::move(receiver), expect == std::tie(v...));
            else
                test_std::set_value(std::move(receiver), false);
        }
    };
    template <typename Result, typename Receiver>
    struct state {
        using operation_state_concept = test_std::operation_state_tag;
        Result                                                                                          expect;
        std::remove_cvref_t<Receiver>                                                                   receiver;
        decltype(test_std::connect(std::declval<Sender>(), std::declval<upstream<Result, Receiver>>())) inner_state;
        template <typename S, typename R>
        state(S&& sender, auto&& exp, R&& rcvr)
            : expect(exp),
              receiver(std::forward<R>(rcvr)),
              inner_state(test_std::connect(std::forward<S>(sender),
                                            upstream<Result, Receiver>{this->expect, this->receiver})) {}
        auto start() & noexcept -> void { test_std::start(this->inner_state); }
    };

    Sender           sender;
    std::tuple<T...> expect;

    template <typename S>
    test_sender(S&& c, const std::tuple<Tag, T...>& value) : sender(std::forward<S>(c)) {
        std::apply([this](auto&&, auto&&... v) { this->expect = std::tie(v...); }, value);
    }
    template <typename Receiver>
    auto connect(Receiver&& receiver) && {
        return state<std::tuple<T...>, Receiver>(
            ::std::move(this->sender), this->expect, std::forward<Receiver>(receiver));
    }
};
template <typename Sender, typename Tag, typename... T>
test_sender(Sender, std::tuple<Tag, T...>) -> test_sender<std::remove_cvref_t<Sender>, Tag, T...>;

template <typename>
struct add_value_sig;
template <typename... S>
struct add_value_sig<test_std::completion_signatures<S...>> {
    using type = test_std::completion_signatures<S..., test_std::set_value_t(int)>;
};

template <typename Sender>
struct add_value {
    using sender_concept = test_std::sender_tag;
    template <typename, typename... E>
    static consteval auto get_completion_signatures() noexcept {
        using signatures = decltype(test_std::get_completion_signatures<Sender, E...>());
        return typename add_value_sig<signatures>::type{};
    }
    Sender sender;
    template <typename Receiver>
    auto connect(Receiver&& receiver) && {
        return test_std::connect(std::move(this->sender), std::forward<Receiver>(receiver));
    }
    template <typename Receiver>
    auto connect(Receiver&& receiver) const& {
        return test_std::connect(std::move(this->sender), std::forward<Receiver>(receiver));
    }
};
template <typename Sender>
add_value(Sender) -> add_value<Sender>;

template <typename Result, test_std::sender... Sender>
auto test_when_all_results(Result&& res, Sender&&... sender) -> void {
    auto [result]{test_std::sync_wait(test_sender(test_std::when_all(std::forward<Sender>(sender)...), res))
                      .value_or(std::tuple<bool>{false})};
    ASSERT(result);
}

auto test_when_all() -> void {
    test_when_all_available<false>();
    test_when_all_available<true>(test_std::just());
    test_when_all_available<true>(test_std::just(0), test_std::just('a', true), test_std::just(3.5));
    test_when_all_available<false>(test_std::just(), test_std::just(), int());
    test_when_all_available<true>(multi_sender<test_std::set_value_t(), test_std::set_stopped_t()>());
    test_when_all_available<true>(multi_sender<test_std::set_value_t(), test_std::set_error_t(int)>());
    test_when_all_available<true>(multi_sender<test_std::set_value_t(), test_std::set_value_t(int)>());
    static_assert(test_std::sender_in<decltype(test_std::when_all(
                      multi_sender<test_std::set_stopped_t(), test_std::set_value_t(int)>{}))>);
    static_assert(test_std::sender_in<decltype(test_std::when_all(
                      multi_sender<test_std::set_value_t(), test_std::set_error_t(int)>{}))>);
    static_assert(!test_std::sender_in<decltype(test_std::when_all(
                      multi_sender<test_std::set_value_t(), test_std::set_value_t(int)>{}))>);
    test_when_all_available<true>(multi_sender<test_std::set_error_t(int)>());
    test_when_all_available<true>(test_std::just_error(42));
    test_when_all_available<true>(test_std::just_stopped());
    test_when_all_available<true>(test_std::just(42), test_std::just_error(17));
    test_when_all_available<true>(multi_sender<>());
    test_when_all_available<true>(domain_sender<domain<0>>(), domain_sender<domain<0>>());
    test_when_all_available<true>(domain_sender<domain<0>>(), domain_sender<domain<1>>());

    test_when_all_breathing();

    test_when_all_results(std::tuple{test_std::set_value, 'a', true, 3.5},
                          test_std::just(),
                          test_std::just('a'),
                          test_std::just(true, 3.5));
    test_when_all_results(std::tuple{test_std::set_value, 17}, test_std::just() | test_std::then([] { return 17; }));
    test_when_all_results(std::tuple{test_std::set_value, 17},
                          test_std::just() | test_std::then([]() noexcept { return 17; }));
    test_when_all_results(std::tuple{test_std::set_error, 17}, add_value{test_std::just_error(17)});
    test_when_all_results(std::tuple{test_std::set_error, 17},
                          test_std::just(),
                          add_value{test_std::just_error(17)},
                          test_std::just(true, 3.5));
    test_when_all_results(std::tuple{test_std::set_error, 17},
                          await_cancel(),
                          add_value{test_std::just_error(17)},
                          test_std::just(true, 3.5));
    test_when_all_results(std::tuple{test_std::set_stopped},
                          test_std::just(),
                          add_value{test_std::just_stopped()},
                          test_std::just(true, 3.5));
    test_when_all_results(std::tuple{test_std::set_stopped},
                          await_cancel(),
                          add_value{test_std::just_stopped()},
                          test_std::just(true, 3.5));

    test_std::sync_wait(test_std::read_env(test_std::get_stop_token));
    test_std::sync_wait(
        test_std::when_all(test_std::read_env(test_std::get_stop_token) | test_std::then([](auto&&) {})));
}

auto test_when_all_attrs() -> void {
    [[maybe_unused]] auto s =
        test_std::when_all(completion_domain_sender<domain<0>>{}, completion_domain_sender<domain<0>>{});
    static_assert(std::same_as<decltype(test_std::get_completion_domain<test_std::set_value_t>(test_std::get_env(s))),
                               domain<0>>);
}

auto test_when_all_with_variant() -> void {
    auto s{test_std::when_all_with_variant(test_std::just(17), test_std::just('a', true))};
    auto res{test_std::sync_wait(s)};
    ASSERT(res);
    auto&& [v0, v1]{*res};
    test::use(v0, v1);
    std::visit(
        [](auto t) {
            auto [i]{t};
            ASSERT(i == 17);
        },
        v0);
    std::visit(
        [](auto t) {
            auto [c, b]{t};
            ASSERT(c == 'a');
            ASSERT(b == true);
        },
        v1);
}

auto test_when_all_attributes() {
    test::sender_env s{42};
    test::test_sender_env<true>(42, test::test_forwardable_attr{}, s);
    test::test_sender_env<true>(84, test::test_non_forwardable_attr{}, s);
    //-dk:TODO test::test_sender_env<true>(42, test::test_forwardable_attr{}, test_std::when_all(s));
    test::test_sender_env<false>(84, test::test_non_forwardable_attr{}, test_std::when_all(s));
    test::test_sender_env<false>(42, test::test_forwardable_attr{}, test_std::when_all(s, s));
    test::test_sender_env<false>(84, test::test_non_forwardable_attr{}, test_std::when_all(s, s));
    test::test_sender_env<false>(42, test::test_forwardable_attr{}, test_std::when_all(s, s, s));
    test::test_sender_env<false>(84, test::test_non_forwardable_attr{}, test_std::when_all(s, s, s));
}

template <typename... C>
struct dependent_multi_sender {
    using sender_concept = test_std::sender_tag;
    template <typename, typename Env>
    static consteval auto get_completion_signatures() -> test_std::completion_signatures<C...> {
        return {};
    }
};

struct error_only_receiver {
    using receiver_concept = test_std::receiver_tag;
    int* error{};
    auto set_error(int e) && noexcept -> void { *this->error = e; }
    auto get_env() const noexcept -> test_std::env<> { return {}; }
};

struct stopped_only_receiver {
    using receiver_concept = test_std::receiver_tag;
    bool* stopped{};
    auto  set_stopped() && noexcept -> void { *this->stopped = true; }
    auto  get_env() const noexcept -> test_std::env<> { return {}; }
};

auto test_when_all_no_value_completions() -> void {
    {
        [[maybe_unused]] auto s = test_std::when_all(test_std::just_error(42));
        static_assert(test_std::sender_in<decltype(s), test_std::env<>>);
        test::check_type<test_std::completion_signatures<test_std::set_error_t(int)>>(
            test_std::get_completion_signatures<decltype(s), test_std::env<>>());
    }
    {
        [[maybe_unused]] auto s = test_std::when_all(test_std::just_stopped());
        static_assert(test_std::sender_in<decltype(s), test_std::env<>>);
        test::check_type<test_std::completion_signatures<test_std::set_stopped_t()>>(
            test_std::get_completion_signatures<decltype(s), test_std::env<>>());
    }
    {
        [[maybe_unused]] auto s = test_std::when_all(test_std::just(42), test_std::just_error(17));
        static_assert(test_std::sender_in<decltype(s), test_std::env<>>);
        test::check_type<test_std::completion_signatures<test_std::set_error_t(int)>>(
            test_std::get_completion_signatures<decltype(s), test_std::env<>>());
    }
    {
        [[maybe_unused]] auto s = test_std::when_all(test_std::just(42), test_std::just_stopped());
        static_assert(test_std::sender_in<decltype(s), test_std::env<>>);
        test::check_type<test_std::completion_signatures<test_std::set_stopped_t()>>(
            test_std::get_completion_signatures<decltype(s), test_std::env<>>());
    }
    {
        [[maybe_unused]] auto s = test_std::when_all(multi_sender<>{});
        static_assert(test_std::sender_in<decltype(s), test_std::env<>>);
        test::check_type<test_std::completion_signatures<>>(
            test_std::get_completion_signatures<decltype(s), test_std::env<>>());
    }
    {
        [[maybe_unused]] auto s_zero = test_std::when_all(dependent_multi_sender<test_std::set_error_t(int)>{});
        static_assert(test_std::sender_in<decltype(s_zero), test_std::env<>>);
        test::check_type<test_std::completion_signatures<test_std::set_error_t(int)>>(
            test_std::get_completion_signatures<decltype(s_zero), test_std::env<>>());

        [[maybe_unused]] auto s_two =
            test_std::when_all(dependent_multi_sender<test_std::set_value_t(), test_std::set_value_t(int)>{});
        static_assert(!test_std::sender_in<decltype(s_two), test_std::env<>>);
    }

    test_when_all_results(std::tuple{test_std::set_error, 17}, test_std::just_error(17));
    test_when_all_results(std::tuple{test_std::set_stopped}, test_std::just_stopped());
    test_when_all_results(std::tuple{test_std::set_error, 17}, test_std::just(42), test_std::just_error(17));
    test_when_all_results(
        std::tuple{test_std::set_error, 17}, await_cancel(), test_std::just_error(17), test_std::just(true, 3.5));
    test_when_all_results(std::tuple{test_std::set_stopped}, test_std::just(42), test_std::just_stopped());
    test_when_all_results(
        std::tuple{test_std::set_stopped}, await_cancel(), test_std::just_stopped(), test_std::just(true, 3.5));

    {
        int  err{};
        auto op = test_std::connect(test_std::when_all(test_std::just_error(42)), error_only_receiver{&err});
        test_std::start(op);
        ASSERT(err == 42);
    }
    {
        bool stopped{false};
        auto op = test_std::connect(test_std::when_all(test_std::just_stopped()), stopped_only_receiver{&stopped});
        test_std::start(op);
        ASSERT(stopped);
    }
}

struct throwing_move_x {
    throwing_move_x() = default;
    throwing_move_x(throwing_move_x&&) noexcept(false) {} // NOLINT(bugprone-unsafe-to-allow-exceptions)
};

struct copy_throws {
    copy_throws() = default;
    copy_throws(const copy_throws&) noexcept(false) {}
    copy_throws(copy_throws&&) noexcept = default;
};

#ifdef __cpp_exceptions
struct throwing_on_copy_obj {
    int value{};
    throwing_on_copy_obj() = default;
    explicit throwing_on_copy_obj(int v) noexcept : value(v) {}
    throwing_on_copy_obj(const throwing_on_copy_obj&) { throw std::runtime_error("decay-copy failed"); }
    throwing_on_copy_obj(throwing_on_copy_obj&&) noexcept = default;
};

template <typename CompletionTag>
struct emit_const_lvalue_sender {
    using sender_concept        = test_std::sender_tag;
    using completion_signatures = test_std::completion_signatures<CompletionTag(const throwing_on_copy_obj&)>;
    throwing_on_copy_obj obj{42};

    template <typename, typename...>
    static consteval auto get_completion_signatures() -> completion_signatures {
        return {};
    }

    template <typename Receiver>
    struct state {
        using operation_state_concept = test_std::operation_state_tag;
        Receiver             receiver;
        throwing_on_copy_obj obj;
        auto start() & noexcept -> void { CompletionTag{}(std::move(this->receiver), std::as_const(this->obj)); }
    };

    template <typename Receiver>
    auto connect(Receiver&& receiver) && noexcept -> state<std::remove_cvref_t<Receiver>> {
        return {std::forward<Receiver>(receiver), std::move(this->obj)};
    }
};

struct eptr_capture_receiver {
    using receiver_concept = test_std::receiver_tag;
    bool*               got_value{};
    std::exception_ptr* captured{};

    auto set_value(auto&&...) && noexcept -> void { *this->got_value = true; }
    auto set_error(std::exception_ptr ep) && noexcept -> void { *this->captured = std::move(ep); }
    auto set_error(auto&&) && noexcept -> void {}
    auto set_stopped() && noexcept -> void {}
    auto get_env() const noexcept -> test_std::env<> { return {}; }
};
#endif

auto test_when_all_exception_signatures() -> void {
    {
        [[maybe_unused]] auto s = test_std::when_all(test_std::just(throwing_move_x{}));
        test::check_type<test_std::completion_signatures<test_std::set_value_t(throwing_move_x),
                                                         test_std::set_error_t(std::exception_ptr)>>(
            test_std::get_completion_signatures<decltype(s), test_std::env<>>());
    }
    {
        [[maybe_unused]] auto s = test_std::when_all(test_std::just(42), test_std::just(throwing_move_x{}));
        test::check_type<test_std::completion_signatures<test_std::set_value_t(int, throwing_move_x),
                                                         test_std::set_error_t(std::exception_ptr)>>(
            test_std::get_completion_signatures<decltype(s), test_std::env<>>());
    }
    {
        [[maybe_unused]] auto s = test_std::when_all(test_std::just_error(throwing_move_x{}));
        test::check_type<test_std::completion_signatures<test_std::set_error_t(throwing_move_x),
                                                         test_std::set_error_t(std::exception_ptr)>>(
            test_std::get_completion_signatures<decltype(s), test_std::env<>>());
    }
    {
        [[maybe_unused]] auto s = test_std::when_all(
            multi_sender<test_std::set_value_t(throwing_move_x), test_std::set_error_t(std::exception_ptr)>{});
        test::check_type<test_std::completion_signatures<test_std::set_value_t(throwing_move_x),
                                                         test_std::set_error_t(std::exception_ptr)>>(
            test_std::get_completion_signatures<decltype(s), test_std::env<>>());
    }
    {
        [[maybe_unused]] auto s = test_std::when_all(multi_sender<test_std::set_value_t(const copy_throws&)>{});
        test::check_type<test_std::completion_signatures<test_std::set_value_t(copy_throws),
                                                         test_std::set_error_t(std::exception_ptr)>>(
            test_std::get_completion_signatures<decltype(s), test_std::env<>>());
    }
    {
        [[maybe_unused]] auto s = test_std::when_all(test_std::just(42));
        test::check_type<test_std::completion_signatures<test_std::set_value_t(int)>>(
            test_std::get_completion_signatures<decltype(s), test_std::env<>>());
    }

#ifdef __cpp_exceptions
    {
        bool               got_value{false};
        std::exception_ptr captured{};
        auto op = test_std::connect(test_std::when_all(emit_const_lvalue_sender<test_std::set_value_t>{}),
                                    eptr_capture_receiver{&got_value, &captured});
        test_std::start(op);
        ASSERT(!got_value);
        ASSERT(captured != nullptr);
        bool caught{false};
        try {
            std::rethrow_exception(captured);
        } catch (const std::runtime_error&) {
            caught = true;
        }
        ASSERT(caught);
    }
    {
        bool               got_value{false};
        std::exception_ptr captured{};
        auto               op =
            test_std::connect(test_std::when_all(await_cancel(), emit_const_lvalue_sender<test_std::set_value_t>{}),
                              eptr_capture_receiver{&got_value, &captured});
        test_std::start(op);
        ASSERT(!got_value);
        ASSERT(captured != nullptr);
        bool caught{false};
        try {
            std::rethrow_exception(captured);
        } catch (const std::runtime_error&) {
            caught = true;
        }
        ASSERT(caught);
    }
    {
        bool               got_value{false};
        std::exception_ptr captured{};
        auto op = test_std::connect(test_std::when_all(emit_const_lvalue_sender<test_std::set_error_t>{}),
                                    eptr_capture_receiver{&got_value, &captured});
        test_std::start(op);
        ASSERT(!got_value);
        ASSERT(captured != nullptr);
        bool caught{false};
        try {
            std::rethrow_exception(captured);
        } catch (const std::runtime_error&) {
            caught = true;
        }
        ASSERT(caught);
    }
#endif
}

struct fwd_query_tag {
    constexpr auto query(test_std::forwarding_query_t) const noexcept -> bool { return true; }
    template <typename Env>
        requires requires(const fwd_query_tag& q, const Env& env) { env.query(q); }
    constexpr auto operator()(const Env& env) const noexcept(noexcept(env.query(*this))) -> decltype(auto) {
        return env.query(*this);
    }
};

struct non_fwd_query_tag {
    template <typename Env>
        requires requires(const non_fwd_query_tag& q, const Env& env) { env.query(q); }
    constexpr auto operator()(const Env& env) const noexcept(noexcept(env.query(*this))) -> decltype(auto) {
        return env.query(*this);
    }
};

struct custom_query_env {
    int                          fwd_val{42};
    int                          non_fwd_val{99};
    test_std::inplace_stop_token token{};

    constexpr auto query(fwd_query_tag) const noexcept -> int { return this->fwd_val; }
    constexpr auto query(non_fwd_query_tag) const noexcept -> int { return this->non_fwd_val; }
    constexpr auto query(test_std::get_stop_token_t) const noexcept -> test_std::never_stop_token { return {}; }
};

struct forwarding_stop_env {
    int                          fwd_val{42};
    int                          non_fwd_val{99};
    test_std::inplace_stop_token token{};

    constexpr auto query(fwd_query_tag) const noexcept -> int { return this->fwd_val; }
    constexpr auto query(non_fwd_query_tag) const noexcept -> int { return this->non_fwd_val; }
    constexpr auto query(test_std::get_stop_token_t) const noexcept -> test_std::inplace_stop_token {
        return this->token;
    }
};

template <typename Env>
concept has_fwd_query = requires(const Env& env) { env.query(fwd_query_tag{}); };

template <typename Env>
concept has_non_fwd_query = requires(const Env& env) { env.query(non_fwd_query_tag{}); };

struct inspect_child_env_sender {
    using sender_concept        = test_std::sender_tag;
    using completion_signatures = test_std::completion_signatures<test_std::set_value_t()>;

    bool* saw_fwd{};
    int*  fwd_value{};
    bool* saw_non_fwd{};
    bool* saw_stop_requested{};

    template <typename, typename...>
    static consteval auto get_completion_signatures() -> completion_signatures {
        return {};
    }

    template <typename Receiver>
    struct state {
        using operation_state_concept = test_std::operation_state_tag;
        Receiver receiver;
        bool*    saw_fwd{};
        int*     fwd_value{};
        bool*    saw_non_fwd{};
        bool*    saw_stop_requested{};

        auto start() & noexcept -> void {
            const auto& env = test_std::get_env(this->receiver);
            using env_t     = decltype(env);
            static_assert(has_fwd_query<env_t>);
            static_assert(!has_non_fwd_query<env_t>);
            static_assert(std::same_as<test_std::inplace_stop_token, test_std::stop_token_of_t<env_t>>);
            *this->saw_fwd            = true;
            *this->fwd_value          = env.query(fwd_query_tag{});
            *this->saw_non_fwd        = has_non_fwd_query<env_t>;
            *this->saw_stop_requested = test_std::get_stop_token(env).stop_requested();
            test_std::set_value(std::move(this->receiver));
        }
    };

    template <typename Receiver>
    auto connect(Receiver&& receiver) && noexcept -> state<std::remove_cvref_t<Receiver>> {
        return {std::forward<Receiver>(receiver),
                this->saw_fwd,
                this->fwd_value,
                this->saw_non_fwd,
                this->saw_stop_requested};
    }
};

template <bool ByRef>
struct env_outer_receiver {
    using receiver_concept = test_std::receiver_tag;
    forwarding_stop_env env{};
    bool*               completed{};

    auto set_value() && noexcept -> void { *this->completed = true; }
    auto set_error(auto&&) && noexcept -> void {}
    auto set_stopped() && noexcept -> void {}
    auto get_env() const noexcept -> std::conditional_t<ByRef, const forwarding_stop_env&, forwarding_stop_env> {
        return this->env;
    }
};

auto test_when_all_env_forwarding() -> void {
    static_assert(test_std::forwarding_query(fwd_query_tag{}));
    static_assert(!test_std::forwarding_query(non_fwd_query_tag{}));
    static_assert(has_fwd_query<custom_query_env>);
    static_assert(has_non_fwd_query<custom_query_env>);

    using child_env_val  = test_detail::when_all_env<custom_query_env>;
    using child_env_cref = test_detail::when_all_env<const custom_query_env&>;
    static_assert(has_fwd_query<child_env_val>);
    static_assert(!has_non_fwd_query<child_env_val>);
    static_assert(has_fwd_query<child_env_cref>);
    static_assert(!has_non_fwd_query<child_env_cref>);
    static_assert(
        std::same_as<test_std::inplace_stop_token, decltype(test_std::get_stop_token(std::declval<child_env_val>()))>);
    static_assert(std::same_as<test_std::inplace_stop_token,
                               decltype(test_std::get_stop_token(std::declval<child_env_cref>()))>);

    static_assert(
        test_std::sender_in<decltype(test_std::when_all(test_std::read_env(fwd_query_tag{}))), custom_query_env>);
    static_assert(
        !test_std::sender_in<decltype(test_std::when_all(test_std::read_env(non_fwd_query_tag{}))), custom_query_env>);

    for (bool pre_stop : {false, true}) {
        test_std::inplace_stop_source outer_stop;
        if (pre_stop) {
            outer_stop.request_stop();
        }
        bool saw_fwd{false};
        int  fwd_value{};
        bool saw_non_fwd{true};
        bool saw_stop_requested{false};
        bool completed{false};
        auto op = test_std::connect(
            test_std::when_all(inspect_child_env_sender{&saw_fwd, &fwd_value, &saw_non_fwd, &saw_stop_requested}),
            env_outer_receiver<false>{forwarding_stop_env{42, 99, outer_stop.get_token()}, &completed});
        test_std::start(op);
        ASSERT(completed);
        ASSERT(saw_fwd);
        ASSERT(fwd_value == 42);
        ASSERT(!saw_non_fwd);
        ASSERT(saw_stop_requested == pre_stop);
    }

    {
        test_std::inplace_stop_source outer_stop;
        bool                          saw_fwd{false};
        int                           fwd_value{};
        bool                          saw_non_fwd{true};
        bool                          saw_stop_requested{false};
        bool                          completed{false};
        auto                          op = test_std::connect(
            test_std::when_all(inspect_child_env_sender{&saw_fwd, &fwd_value, &saw_non_fwd, &saw_stop_requested}),
            env_outer_receiver<true>{forwarding_stop_env{77, 99, outer_stop.get_token()}, &completed});
        test_std::start(op);
        ASSERT(completed);
        ASSERT(saw_fwd);
        ASSERT(fwd_value == 77);
        ASSERT(!saw_non_fwd);
        ASSERT(!saw_stop_requested);
    }
}
} // namespace

// ----------------------------------------------------------------------------

TEST(exec_when_all) {
    BEMAN_EXECUTION_TRY {
        static_assert(std::same_as<const test_std::when_all_t, decltype(test_std::when_all)>);
        static_assert(
            std::same_as<const test_std::when_all_with_variant_t, decltype(test_std::when_all_with_variant)>);

        test_when_all();
        test_when_all_attrs();
        test_when_all_with_variant();
        test_when_all_no_value_completions();
        test_when_all_exception_signatures();
        test_when_all_env_forwarding();

        test_when_all_attributes();

        test::lifetime(test_std::when_all(
            test_std::just(42), std::invoke([]() -> test_std::task<> { co_await test_std::just_stopped(); })));
        test::lifetime([](const auto& sched) { return test_std::when_all(test_std::schedule(sched)); });
    }
    BEMAN_EXECUTION_CATCH(...) { ASSERT_UNREACHABLE(); }
}
