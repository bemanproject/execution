// src/beman/execution/tests/exec-snd-concepts.test.cpp             -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <test/execution.hpp>
#include <beman/execution/detail/common.hpp>
#ifdef BEMAN_HAS_IMPORT_STD
import std;
#else
#include <tuple>
#endif
#ifdef BEMAN_HAS_MODULES
import beman.execution;
import beman.execution.detail;
#else
#include <beman/execution.hpp>
#include <beman/execution/detail/is_constant.hpp>
#include <beman/execution/detail/is_dependent_sender_helper.hpp>
#include <beman/execution/detail/sender_in_of.hpp>
#include <beman/execution/detail/sender_in_of_impl.hpp>
#include <beman/execution/detail/sender_of.hpp>
#endif

// ----------------------------------------------------------------------------

namespace {
struct non_sender {};

struct own_sender_t : test_std::sender_tag {};

struct std_sender {
    using sender_concept = test_std::sender_tag;
};
struct own_sender {
    using sender_concept = own_sender_t;
};

struct tag_t {};
struct tagged_sender {
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
    tag_t tag;
    int   data;
};
struct tagged_sender1 {
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
    tag_t tag;
    int   data;
    int   child1;
};
struct tagged_sender2 {
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
    tag_t tag;
    int   data;
    int   child1;
    int   child2;
};
struct tagged_sender3 {
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
    tag_t tag;
    int   data;
    int   child1;
    int   child2;
    int   child3;
};
struct tagged_sender4 {
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
    tag_t tag;
    int   data;
    int   child1;
    int   child2;
    int   child3;
    int   child4;
};
struct product_sender0 : test_detail::product_type<tag_t, int> {
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
};
struct product_sender1 : test_detail::product_type<tag_t, int, int> {
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
};
struct product_sender2 : test_detail::product_type<tag_t, int, int, int> {
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
};
struct product_sender3 : test_detail::product_type<tag_t, int, int, int, int> {
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
};
struct product_sender4 : test_detail::product_type<tag_t, int, int, int, int, int> {
    using sender_concept      = test_std::sender_tag;
    using is_basic_sender_tag = void;
};

// -------------------------------------------------------------------------

auto test_valid_completion_signatures() {
    static_assert(not test_detail::valid_completion_signatures<int>);
    static_assert(test_detail::valid_completion_signatures<test_std::completion_signatures<>>);
    static_assert(
        test_detail::valid_completion_signatures<test_std::completion_signatures<test_std::set_error_t(int)>>);
}

auto test_is_sender() -> void {
    static_assert(not test_detail::is_sender<non_sender>);
    static_assert(not test_detail::is_sender<const std_sender&&>);
    static_assert(not test_detail::is_sender<const std_sender&>);
    static_assert(not test_detail::is_sender<std_sender&>);
    static_assert(test_detail::is_sender<const std_sender>);
    static_assert(test_detail::is_sender<std_sender>);
    static_assert(test_detail::is_sender<own_sender>);
}

auto test_enable_sender() -> void {
    static_assert(not test_detail::enable_sender<non_sender>);
    static_assert(not test_detail::enable_sender<const std_sender&&>);
    static_assert(not test_detail::enable_sender<const std_sender&>);
    static_assert(not test_detail::enable_sender<std_sender&>);
    static_assert(test_detail::enable_sender<const std_sender>);
    static_assert(test_detail::enable_sender<std_sender>);
    static_assert(test_detail::enable_sender<own_sender>);
}

auto test_sender() -> void {
    static_assert(not test_std::sender<non_sender>);
    static_assert(test_std::sender<const std_sender&&>);
    static_assert(test_std::sender<const std_sender&>);
    static_assert(test_std::sender<std_sender&>);
    static_assert(test_std::sender<const std_sender>);
    static_assert(test_std::sender<std_sender>);
    static_assert(test_std::sender<own_sender>);
}

struct sender_in {
    using sender_concept = test_std::sender_tag;
    template <typename, typename...>
    static consteval auto get_completion_signatures() -> test_std::completion_signatures<> {
        return {};
    }
};

auto test_sender_in() -> void {
    struct non_queryable {
        non_queryable()                                        = default;
        non_queryable(non_queryable&&)                         = default;
        non_queryable(const non_queryable&)                    = default;
        ~non_queryable()                                       = delete;
        auto operator=(non_queryable&&) -> non_queryable&      = default;
        auto operator=(const non_queryable&) -> non_queryable& = default;
    };
    struct queryable {};
    struct non_sender_in {};
    static_assert(test_std::sender<sender_in>);
    static_assert(not test_std::sender_in<non_sender_in>);
    static_assert(not test_std::sender_in<sender_in, non_queryable>);
    static_assert(test_std::sender_in<sender_in>);
    static_assert(test_std::sender_in<sender_in, queryable>);

    test_std::run_loop              loop;
    test_std::prop                  env_has_allocator{test_std::get_allocator, std::allocator<std::byte>{}};
    [[maybe_unused]] test_std::prop env_has_start_scheduler{test_std::get_start_scheduler, loop.get_scheduler()};

    auto sndr = test_std::just() |
                test_std::let_value([] { return test_std::read_env(test_std::get_allocator) | test_std::affine; });
    static_assert(!test_std::sender_in<decltype(sndr), test_std::env<>>);
    static_assert(test_std::sender_in<decltype(sndr), decltype(env_has_allocator)>);
    auto [al] = test_std::sync_wait(sndr | test_std::write_env(env_has_allocator))
                    .value_or(std::tuple<std::allocator<std::byte>>{});
    static_assert(std::same_as<decltype(al), std::allocator<std::byte>>);

    [[maybe_unused]] auto sndr2 = test_std::when_all(test_std::read_env(test_std::get_allocator),
                                                     test_std::read_env(test_std::get_start_scheduler));
    static_assert(!test_std::sender_in<decltype(sndr2), test_std::env<>>);
    static_assert(!test_std::sender_in<decltype(test_std::starts_on(loop.get_scheduler(), sndr2)), test_std::env<>>);
    static_assert(!test_std::sender_in<decltype(sndr2), decltype(env_has_allocator)>);
    static_assert(test_std::sender_in<decltype(sndr2 | test_std::write_env(env_has_start_scheduler)),
                                      decltype(env_has_allocator)>);
    static_assert(!test_std::sender_in<decltype(sndr2), decltype(env_has_start_scheduler)>);
    static_assert(test_std::sender_in<decltype(sndr2 | test_std::write_env(env_has_allocator)),
                                      decltype(env_has_start_scheduler)>);

    [[maybe_unused]] auto sndr3 =
        test_std::read_env(test_std::get_allocator) | test_std::bulk(test_std::par, 1, [](int, auto&) noexcept {});
    static_assert(!test_std::sender_in<decltype(sndr3), test_std::env<>>);
    static_assert(test_std::sender_in<decltype(sndr3), decltype(env_has_allocator)>);

    [[maybe_unused]] auto sndr4 =
        test_std::read_env(test_std::get_allocator) | test_std::continues_on(loop.get_scheduler());
    static_assert(!test_std::sender_in<decltype(sndr4), test_std::env<>>);
    static_assert(test_std::sender_in<decltype(sndr4), decltype(env_has_allocator)>);

    [[maybe_unused]] auto sndr5 =
        test_std::starts_on(loop.get_scheduler(), test_std::read_env(test_std::get_allocator));
    static_assert(!test_std::sender_in<decltype(sndr5), test_std::env<>>);
    static_assert(test_std::sender_in<decltype(sndr5), decltype(env_has_allocator)>);
}

auto test_tag_of_t() -> void {
    // auto&& [tag, data, ...children] = tagged_sender();
    static_assert(std::same_as<tag_t, test_std::tag_of_t<tagged_sender>>);
    static_assert(std::same_as<tag_t, test_std::tag_of_t<tagged_sender1>>);
    static_assert(std::same_as<tag_t, test_std::tag_of_t<tagged_sender2>>);
    static_assert(std::same_as<tag_t, test_std::tag_of_t<tagged_sender3>>);
    static_assert(std::same_as<tag_t, test_std::tag_of_t<tagged_sender4>>);

    static_assert(std::same_as<tag_t, test_std::tag_of_t<product_sender0>>);
    static_assert(std::same_as<tag_t, test_std::tag_of_t<product_sender1>>);
    static_assert(std::same_as<tag_t, test_std::tag_of_t<product_sender2>>);
    static_assert(std::same_as<tag_t, test_std::tag_of_t<product_sender3>>);
    static_assert(std::same_as<tag_t, test_std::tag_of_t<product_sender4>>);
}

auto test_sender_for() -> void {
    static_assert(test_std::sender<tagged_sender>);
    static_assert(test_detail::sender_for<tagged_sender, tag_t>);
    static_assert(test_std::sender<tagged_sender1>);
    static_assert(test_detail::sender_for<tagged_sender1, tag_t>);

    static_assert(test_std::sender<std_sender>);
    static_assert(not test_detail::sender_for<std_sender, tag_t>);
}

auto test_sender_to() -> void {
    struct int_receiver {
        using receiver_concept = test_std::receiver_tag;
        static auto set_value(int) noexcept -> void {}
    };

    static_assert(test_std::sender_to<decltype(test_std::just(1)), int_receiver>);
    static_assert(not test_std::sender_to<decltype(test_std::just()), int_receiver>);
}

struct arg_t {};

template <typename... T>
struct sender_in_of {
    using sender_concept = test_std::sender_tag;
    template <typename, typename... E>
    static consteval auto get_completion_signatures() {
        return test_std::completion_signatures<test_std::set_value_t(T..., E...),
                                               test_std::set_error_t(arg_t),
                                               test_std::set_stopped_t()>{};
    }
};

struct non_sender_in_of {
    using sender_concept = test_std::sender_tag;
    template <typename, typename...>
    static consteval auto get_completion_signatures() {
        return test_std::completion_signatures<test_std::set_value_t(), test_std::set_value_t(int)>{};
    }
};

auto test_sender_in_of_impl() -> void {
    static_assert(test_std::sender_in<sender_in_of<>, arg_t>);
    static_assert(test_std::sender_in<sender_in_of<>>);
    static_assert(test_detail::sender_in_of_impl<sender_in_of<>, test_std::set_value_t()>);
    static_assert(!test_detail::sender_in_of_impl<sender_in_of<>, test_std::set_value_t(), arg_t>);
    static_assert(test_detail::sender_in_of_impl<sender_in_of<>, test_std::set_value_t(arg_t), arg_t>);
    static_assert(test_detail::sender_in_of_impl<sender_in_of<int, bool>, test_std::set_value_t(int, bool)>);
    static_assert(
        test_detail::sender_in_of_impl<sender_in_of<int, bool>, test_std::set_value_t(int, bool, arg_t), arg_t>);

    static_assert(!test_detail::sender_in_of_impl<non_sender_in_of, test_std::set_value_t()>);
    static_assert(!test_detail::sender_in_of_impl<non_sender_in_of, test_std::set_value_t(int)>);
}

auto test_sender_in_of() -> void {
    static_assert(test_detail::sender_in_of<sender_in_of<>, arg_t, arg_t>);
    static_assert(test_detail::sender_in_of<sender_in_of<int>, arg_t, int, arg_t>);
    static_assert(test_detail::sender_in_of<sender_in_of<int, bool>, arg_t, int, bool, arg_t>);
    static_assert(!test_detail::sender_in_of<non_sender_in_of, arg_t>);
    static_assert(!test_detail::sender_in_of<non_sender_in_of, arg_t, int>);
}

auto test_sender_of() -> void {
    static_assert(test_detail::sender_of<sender_in_of<>>);
    static_assert(test_detail::sender_of<sender_in_of<int>, int>);
    static_assert(test_detail::sender_of<sender_in_of<int, bool>, int, bool>);
    static_assert(!test_detail::sender_of<sender_in_of<int, bool>, bool, int>);
}

template <bool Dependent>
struct dependent {
    using sender_concept = test_std::sender_tag;
    template <typename, typename... E>
    static consteval auto get_completion_signatures() {
        if constexpr (Dependent && 0u == sizeof...(E)) {
            BEMAN_EXECUTION_THROW(::beman::execution::dependent_sender_error{});
        }
        return test_std::completion_signatures<test_std::set_value_t()>{};
    }
};

auto test_is_dependent_sender_helper() -> void {
    static_assert(!::beman::execution::detail::is_dependent_sender_helper<dependent<false>>());
#ifdef BEMAN_EXECUTION_HAS_CONSTEXPR_EXCEPTIONS
    static_assert(::beman::execution::detail::is_dependent_sender_helper<dependent<true>>());
#endif
}

struct constant_value {
    static constexpr auto value() -> int { return 17; }
};
[[maybe_unused]] inline int runtime_global_value{17};
struct throwing_value {
    static constexpr auto value() -> int {
#ifdef __cpp_exceptions
        throw std::logic_error("not a constant expression");
#else
        return runtime_global_value;
#endif
    }
};
struct runtime_value {
    static auto value() -> int { return 17; }
};
struct no_value {};

template <typename T>
concept has_constant_value = test_detail::is_constant<T::value()>;

auto test_is_constant() -> void {
    // any constant expression works, whatever its type or value:
    static_assert(test_detail::is_constant<0>);
    static_assert(test_detail::is_constant<false>);
    static_assert(test_detail::is_constant<'c'>);
    static_assert(test_detail::is_constant<nullptr>);

    // used inside a concept, it detects whether an expression is a constant expression:
    static_assert(has_constant_value<constant_value>);
    static_assert(!has_constant_value<throwing_value>); // throw during constant evaluation
    static_assert(!has_constant_value<runtime_value>);  // not constexpr
    static_assert(!has_constant_value<no_value>);       // ill-formed expression
}
} // namespace

TEST(exec_snd_concepts) {
    BEMAN_EXECUTION_TRY {
        test_valid_completion_signatures();
        test_is_sender();
        test_enable_sender();
        test_sender();
        test_sender_in();
        test_tag_of_t();
        test_sender_for();
        test_sender_to();
        test_sender_in_of_impl();
        test_sender_in_of();
        test_sender_of();
        test_is_dependent_sender_helper();
        test_is_constant();
    }
    BEMAN_EXECUTION_CATCH(...) { ASSERT_UNREACHABLE(); }
}
