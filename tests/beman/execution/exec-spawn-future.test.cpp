// tests/beman/execution/exec-spawn-future.test.cpp                   -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <test/lifetime.hpp>
#include <test/sender_env.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <concepts>
#include <variant>
#include <utility>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
import beman.execution.detail;
#else
#include <beman/execution/detail/spawn_future.hpp>
#include <beman/execution/detail/spawn_get_allocator.hpp>
#include <beman/execution/detail/queryable.hpp>
#include <beman/execution/detail/sender.hpp>
#include <beman/execution/detail/scope_token.hpp>
#include <beman/execution/detail/receiver.hpp>
#include <beman/execution/detail/simple_allocator.hpp>
#include <beman/execution/detail/get_allocator.hpp>
#include <beman/execution/detail/get_stop_token.hpp>
#include <beman/execution/detail/join_env.hpp>
#include <beman/execution/detail/inplace_stop_source.hpp>
#include <beman/execution/detail/just.hpp>
#include <beman/execution/detail/then.hpp>
#include <beman/execution/detail/get_completion_signatures.hpp>
#include <beman/execution/detail/meta_contain_same.hpp>
#endif

// ----------------------------------------------------------------------------

namespace {
struct non_env {
    ~non_env() = delete;
};
static_assert(not test_detail::queryable<non_env>);

struct env {
    int  value{};
    auto operator==(const env&) const -> bool = default;
};
static_assert(test_detail::queryable<env>);

struct non_sender {};
static_assert(not test_std::sender<non_sender>);

template <typename... T>
struct sender {
    using sender_concept        = test_std::sender_tag;
    using completion_signatures = test_std::completion_signatures<test_std::set_value_t(T...)>;
    template <typename, typename...>
    static consteval auto get_completion_signatures() -> completion_signatures {
        return {};
    }

    struct state_base {
        virtual ~state_base()               = default;
        virtual auto complete(T...) -> void = 0;
    };
    template <test_std::receiver Rcvr>
    struct state : state_base {
        using operation_state_concept = test_std::operation_state_tag;
        std::remove_cvref_t<Rcvr> rcvr;
        state_base**              handle{};
        auto complete(T... a) -> void override { test_std::set_value(std::move(this->rcvr), a...); }
        state(auto&& r, state_base** h) : rcvr(std::forward<decltype(r)>(r)), handle(h) {}
        auto start() & noexcept { *this->handle = this; }
    };
    state_base** handle{nullptr};
    template <test_std::receiver Rcvr>
    auto connect(Rcvr&& rcvr) -> state<Rcvr> {
        return state<Rcvr>(std::forward<Rcvr>(rcvr), this->handle);
    }
};
static_assert(test_std::sender<sender<>>);
static_assert(test_std::sender<sender<int>>);
static_assert(test_std::sender<sender<int, bool>>);

template <bool Noexcept>
struct association {
    association() = default;

    association(std::size_t* count, bool associated) noexcept : count(count), associated(associated) {}

    association(const association&) = delete;

    association(association&& other) noexcept(Noexcept)
        : count(std::exchange(other.count, {})), associated(std::exchange(other.associated, {})) {}

    ~association() {
        if (associated) {
            --*count;
        }
    }

    auto operator=(association other) noexcept(Noexcept) -> association& {
        std::swap(this->count, other.count);
        std::swap(this->associated, other.associated);
        return *this;
    }

    auto try_associate() const noexcept -> association { return {this->count, this->count && bool(++*this->count)}; }

    explicit operator bool() const noexcept { return associated; }

    std::size_t* count      = nullptr;
    bool         associated = false;
};

template <bool Noexcept>
struct token {
    std::size_t* count{nullptr};

    auto try_associate() const noexcept -> association<Noexcept> {
        return {this->count, this->count && bool(++*this->count)};
    }

    template <test_std::sender Sender>
    auto wrap(Sender&& sender) const -> Sender {
        return std::forward<Sender>(sender);
    }
};
static_assert(test_std::scope_token<token<true>>);
static_assert(not test_std::scope_token<token<false>>);

struct throws {
    throws() = default;
    // NOLINTBEGIN(bugprone-exception-escape,bugprone-unsafe-to-allow-exceptions)
    throws(throws&&) noexcept(false) { BEMAN_EXECUTION_THROW(test::exception{42}); }
    // NOLINTEND(bugprone-exception-escape,bugprone-unsafe-to-allow-exceptions)
};
static_assert(!std::is_nothrow_constructible_v<std::decay_t<throws>, throws>);

template <bool Expect, typename Env = ::env, typename Sender, typename Token>
auto test_spawn_future_interface(Sender&& sndr, Token&& tok) -> void {
    if constexpr (!std::same_as<std::remove_cvref_t<Env>, non_env>) {
        static_assert(Expect ==
                      requires { test_std::spawn_future(std::forward<Sender>(sndr), std::forward<Token>(tok)); });
    }
    static_assert(Expect == requires(const Env& e) {
        test_std::spawn_future(std::forward<Sender>(sndr), std::forward<Token>(tok), e);
    });
}

template <typename Completions>
struct state_base : test_detail::spawn_future_state_base<Completions> {
    bool called{false};
    auto complete() noexcept -> void override { this->called = true; }
};
auto test_state_base() {
    static_assert(
        noexcept(std::declval<test_detail::spawn_future_state_base<test_std::completion_signatures<>>&>().complete()));
    using state0_t = state_base<test_std::completion_signatures<>>;
    [[maybe_unused]] state0_t b0;
    static_assert(std::same_as<std::variant<std::monostate>, state0_t::result_t>);
    static_assert(std::same_as<state0_t::result_t, decltype(b0.result)>);

    using state1_t = state_base<test_std::completion_signatures<test_std::set_value_t(int)>>;
    [[maybe_unused]] state1_t b1;
    static_assert(
        std::same_as<std::variant<std::monostate, std::tuple<test_std::set_value_t, int>>, state1_t::result_t>);
    static_assert(std::same_as<state1_t::result_t, decltype(b1.result)>);

    using state2_t = state_base<test_std::completion_signatures<test_std::set_value_t(throws)>>;
    [[maybe_unused]] state2_t b2;
    static_assert(std::same_as<std::variant<std::monostate,
                                            std::tuple<test_std::set_error_t, std::exception_ptr>,
                                            std::tuple<test_std::set_value_t, throws>>,
                               typename state2_t::result_t>);
    static_assert(std::same_as<state2_t::result_t, decltype(b2.result)>);

    using state3_t = state_base<
        test_std::completion_signatures<test_std::set_value_t(throws), test_std::set_error_t(std::exception_ptr)>>;
    [[maybe_unused]] state3_t b3;
    static_assert(std::same_as<std::variant<std::monostate,
                                            std::tuple<test_std::set_error_t, std::exception_ptr>,
                                            std::tuple<test_std::set_value_t, throws>>,
                               typename state3_t::result_t>);
    static_assert(std::same_as<state3_t::result_t, decltype(b3.result)>);

    using state4_t = state_base<
        test_std::completion_signatures<test_std::set_value_t(throws), test_std::set_value_t(const throws&)>>;
    [[maybe_unused]] state4_t b4;
    static_assert(std::same_as<std::variant<std::monostate,
                                            std::tuple<test_std::set_error_t, std::exception_ptr>,
                                            std::tuple<test_std::set_value_t, throws>>,
                               typename state4_t::result_t>);
    static_assert(std::same_as<state4_t::result_t, decltype(b4.result)>);

    using state5_t = state_base<test_std::completion_signatures<test_std::set_stopped_t()>>;
    [[maybe_unused]] state5_t b5;
    static_assert(
        std::same_as<std::variant<std::monostate, std::tuple<test_std::set_stopped_t>>, typename state5_t::result_t>);
    static_assert(std::same_as<state5_t::result_t, decltype(b5.result)>);
}

auto test_receiver() {
    {
        using c_t = test_std::completion_signatures<test_std::set_stopped_t()>;
        state_base<c_t> state{};
        ASSERT(state.called == false);
        ASSERT(std::holds_alternative<std::monostate>(state.result));
        static_assert(test_std::receiver<test_detail::spawn_future_receiver<c_t>>);
        [[maybe_unused]] test_detail::spawn_future_receiver<c_t> r0{&state};
        [](auto&& r) { static_assert(not requires { r.set_stopped(); }); }(r0);
        static_assert(noexcept(std::move(r0).set_stopped()));
        std::move(r0).set_stopped();
        ASSERT(state.called == true);
        ASSERT((std::holds_alternative<std::tuple<test_std::set_stopped_t>>(state.result)));
    }

    {
        using c_t = test_std::completion_signatures<test_std::set_error_t(int)>;
        state_base<c_t> state{};
        ASSERT(state.called == false);
        ASSERT(std::holds_alternative<std::monostate>(state.result));
        static_assert(test_std::receiver<test_detail::spawn_future_receiver<c_t>>);
        [[maybe_unused]] test_detail::spawn_future_receiver<c_t> r0{&state};
        [](auto&& r) { static_assert(not requires { r.set_error(17); }); }(r0);
        static_assert(noexcept(std::move(r0).set_error(17)));
        std::move(r0).set_error(17);
        ASSERT(state.called == true);
        ASSERT((std::holds_alternative<std::tuple<test_std::set_error_t, int>>(state.result)));
#ifndef _MSC_VER //-dk:TODO enable test for MSVC++
        ASSERT((std::get<1>(std::get<std::tuple<test_std::set_error_t, int>>(state.result)) == 17));
#endif
    }

    {
        using c_t = test_std::completion_signatures<test_std::set_value_t(int, bool, char)>;
        state_base<c_t> state{};
        ASSERT(state.called == false);
        ASSERT(std::holds_alternative<std::monostate>(state.result));
        static_assert(test_std::receiver<test_detail::spawn_future_receiver<c_t>>);
        [[maybe_unused]] test_detail::spawn_future_receiver<c_t> r0{&state};
        [](auto&& r) { static_assert(not requires { r.set_value(17, true, 'x'); }); }(r0);
        static_assert(noexcept(std::move(r0).set_value(17, true, 'x')));
        std::move(r0).set_value(17, true, 'x');
        ASSERT(state.called == true);
        ASSERT((std::holds_alternative<std::tuple<test_std::set_value_t, int, bool, char>>(state.result)));
#ifndef _MSC_VER //-dk:TODO enable test for MSVC++
        ASSERT((std::get<1>(std::get<std::tuple<test_std::set_value_t, int, bool, char>>(state.result)) == 17));
        ASSERT((std::get<2>(std::get<std::tuple<test_std::set_value_t, int, bool, char>>(state.result)) == true));
        ASSERT((std::get<3>(std::get<std::tuple<test_std::set_value_t, int, bool, char>>(state.result)) == 'x'));
#endif
    }

#ifdef __cpp_exceptions
    {
        using c_t = test_std::completion_signatures<test_std::set_value_t(int, throws, char)>;
        state_base<c_t> state{};
        ASSERT(state.called == false);
        ASSERT(std::holds_alternative<std::monostate>(state.result));
        static_assert(test_std::receiver<test_detail::spawn_future_receiver<c_t>>);
        [[maybe_unused]] test_detail::spawn_future_receiver<c_t> r0{&state};
        [](auto&& r) { static_assert(not requires { r.set_value(17, throws(), 'x'); }); }(r0);
        static_assert(noexcept(std::move(r0).set_value(17, throws(), 'x')));
        std::move(r0).set_value(17, throws(), 'x');
        ASSERT(state.called == true);
        ASSERT((std::holds_alternative<std::tuple<test_std::set_error_t, std::exception_ptr>>(state.result)));
#ifndef _MSC_VER //-dk:TODO enable test for MSVC++
        try {
            std::rethrow_exception(
                std::get<1>(std::get<std::tuple<test_std::set_error_t, std::exception_ptr>>(state.result)));
            ASSERT_UNREACHABLE("not reached");
        } catch (const test::exception<int>& ex) {
            ASSERT(ex.val == 42);
        } catch (...) {
            ASSERT_UNREACHABLE("not reached");
        }
#endif
    }
#endif // __cpp_exceptions
}

struct allocator {
    using value_type = int;
    int value{};

    auto allocate(std::size_t n) -> int* { return new int[n]; }
    auto deallocate(int* p, std::size_t) -> void { delete[] p; }

    auto operator==(const allocator&) const -> bool = default;
};
static_assert(test_detail::simple_allocator<allocator>);

struct alloc_env {
    int  value{};
    auto operator==(const alloc_env&) const -> bool = default;

    auto query(const test_std::get_allocator_t&) const noexcept -> allocator { return allocator{this->value}; }
};

struct alloc_sender {
    using sender_concept = test_std::sender_tag;
    int value{};

    auto get_env() const noexcept -> alloc_env { return alloc_env{this->value}; }
};
static_assert(test_std::sender<alloc_sender>);

auto test_get_allocator() {
    {
        alloc_env ae{87};
        auto [alloc, ev] = test_detail::spawn_get_allocator(sender<>{}, ae);
        static_assert(std::same_as<decltype(alloc), allocator>);
        ASSERT(alloc == allocator{87});
        static_assert(std::same_as<decltype(ev), alloc_env>);
        ASSERT(ev == alloc_env{87});
    }
    {
        auto [alloc, ev] = test_detail::spawn_get_allocator(alloc_sender{53}, env{42});
        static_assert(std::same_as<decltype(alloc), allocator>);
        ASSERT(alloc == allocator{53});
        ASSERT(test_std::get_allocator(ev) == allocator{53});
    }
    {
        test_std::inplace_stop_source source;
        auto [alloc, ev] = test_detail::spawn_get_allocator(
            alloc_sender{53}, test_std::prop(test_std::get_stop_token, source.get_token()));
        static_assert(std::same_as<decltype(alloc), allocator>);
        ASSERT(alloc == allocator{53});
        ASSERT(test_std::get_allocator(ev) == allocator{53});
        ASSERT(test_std::get_stop_token(ev) == source.get_token());
    }
    {
        test_std::inplace_stop_source source;
        auto [alloc, ev] = test_detail::spawn_get_allocator(
            alloc_sender{53},
            test_detail::join_env(test_std::prop(test_std::get_allocator, allocator{101}),
                                  test_std::prop(test_std::get_stop_token, source.get_token())));
        static_assert(std::same_as<decltype(alloc), allocator>);
        ASSERT(alloc == allocator{101});
        ASSERT(test_std::get_allocator(ev) == allocator{101});
        ASSERT(test_std::get_stop_token(ev) == source.get_token());
    }
    {
        auto [alloc, ev] = test_detail::spawn_get_allocator(sender<>{}, env{42});
        static_assert(std::same_as<decltype(alloc), std::allocator<void>>);
        static_assert(std::same_as<decltype(ev), env>);
        ASSERT(ev == env{42});
    }
}

struct rcvr {
    using receiver_concept = test_std::receiver_tag;

    auto set_value(auto&&...) && noexcept -> void {}
    auto set_error(auto&&) && noexcept -> void {}
    auto set_stopped() && noexcept -> void {}
};
static_assert(test_std::receiver<rcvr>);

auto test_spawn_future() {
    {
        std::size_t              count{};
        sender<int>::state_base* handle{};
        int                      result{};
        ASSERT(count == 0u);
        ASSERT(handle == nullptr);
        ASSERT(result == 0);

        auto sndr{test_std::spawn_future(
            sender<int>{&handle} | test_std::then([](int v) { return v; }), token<true>{&count}, env{})};
        ASSERT(count == 1u);
        ASSERT(handle != nullptr);
        ASSERT(result == 0);

        {
            auto state(test_std::connect(std::move(sndr) | test_std::then([&result](int v) { result = v; }), rcvr{}));
            ASSERT(result == 0);

            test_std::start(state);
            ASSERT(count == 1u);
            ASSERT(result == 0);

            handle->complete(42);
            ASSERT(result == 42);
            ASSERT(count == 1u);
        }
        ASSERT(count == 0u);
    }
    {
        std::size_t              count{};
        sender<int>::state_base* handle{};
        int                      result{};
        ASSERT(count == 0u);
        ASSERT(handle == nullptr);
        ASSERT(result == 0);

        auto sndr{test_std::spawn_future(
            sender<int>{&handle} | test_std::then([](int v) { return v; }), token<true>{&count}, env{})};
        ASSERT(count == 1u);
        ASSERT(handle != nullptr);
        ASSERT(result == 0);

        {
            auto state(test_std::connect(std::move(sndr) | test_std::then([&result](int v) { result = v; }), rcvr{}));
            ASSERT(result == 0);

            handle->complete(42);
            ASSERT(result == 0);

            test_std::start(state);

            ASSERT(result == 42);
            ASSERT(count == 1u);
        }
        ASSERT(count == 0u);
    }
    {
        std::size_t              count{};
        sender<int>::state_base* handle{};
        int                      result{};
        ASSERT(count == 0u);
        ASSERT(handle == nullptr);
        ASSERT(result == 0);

        {
            auto sndr{test_std::spawn_future(
                sender<int>{&handle} | test_std::then([](int v) { return v; }), token<true>{&count}, env{})};
            ASSERT(count == 1u);
            ASSERT(handle != nullptr);
            ASSERT(result == 0);
        }
        ASSERT(count == 1u);
        handle->complete(17);
        ASSERT(count == 0u);
        ASSERT(result == 0);
    }
    {
        std::size_t              count{};
        sender<int>::state_base* handle{};
        int                      result{};
        ASSERT(count == 0u);
        ASSERT(handle == nullptr);
        ASSERT(result == 0);

        {
            auto sndr{test_std::spawn_future(
                sender<int>{&handle} | test_std::then([](int v) { return v; }), token<true>{&count}, env{})};
            ASSERT(count == 1u);
            ASSERT(handle != nullptr);
            ASSERT(result == 0);
#if 0
            //-dk:TODO restore this test
            using type = typename test_detail::completion_signatures_for<decltype(sndr), test_std::env<>>;
            static_assert(std::same_as<test_std::completion_signatures<test_std::set_stopped_t(), test_std::set_value_t(int), test_std::set_error_t(std::exception_ptr)>, type>);
            static_assert(std::same_as<
                test_std::completion_signatures<test_std::set_stopped_t(), test_std::set_value_t(int), test_std::set_error_t(std::exception_ptr)>,
                decltype(test_std::get_completion_signatures(sndr, test_std::env<>{}))
            >);
#endif
            using exp_type  = test_std::completion_signatures<test_std::set_stopped_t(),
                                                              test_std::set_value_t(int),
                                                              test_std::set_error_t(std::exception_ptr)>;
            using comp_type = decltype(test_std::get_completion_signatures<decltype(sndr), test_std::env<>>());
            static_assert(test_detail::meta::contain_same<exp_type, comp_type>);

            handle->complete(17);
            ASSERT(result == 0);
        }
        ASSERT(count == 0u);
        ASSERT(result == 0);
    }
}

auto test_spawn_future_attributes() {
    test::sender_env s{42};
    test::test_sender_env<true>(42, test::test_forwardable_attr{}, s);
    test::test_sender_env<true>(84, test::test_non_forwardable_attr{}, s);
    //-dk:TODO test::test_sender_env<true>(42, test::test_forwardable_attr{}, test_std::spawn_future(s,
    // token<true>{}));
    test::test_sender_env<false>(84, test::test_non_forwardable_attr{}, test_std::spawn_future(s, token<true>{}));
}
auto test_spawn_future_lifetime() {
    test_std::counting_scope scope;
    test::lifetime(test_std::spawn_future(test_std::just(), scope.get_token()));
    test_std::sync_wait(scope.join());
}
} // namespace

TEST(exec_spawn_future) {
    BEMAN_EXECUTION_TRY {
        static_assert(std::same_as<const test_std::spawn_future_t, decltype(test_std::spawn_future)>);
        test_spawn_future_interface<true>(sender{}, token<true>{});
        test_spawn_future_interface<false>(non_sender{}, token<true>{});
        test_spawn_future_interface<false>(sender{}, token<false>{});

        test_spawn_future_interface<false, non_env>(sender{}, token<true>{});

        token<true> lvalue{};
        test_spawn_future_interface<true>(sender{}, lvalue);
        test_spawn_future_interface<true>(sender{}, std::as_const(lvalue));

        test_state_base();
        test_receiver();

        test_get_allocator();

        test_spawn_future();
        test_spawn_future_attributes();
        test_spawn_future_lifetime();
    }
    BEMAN_EXECUTION_CATCH(...) { ASSERT_UNREACHABLE("unexpected exception caught"); }
}
